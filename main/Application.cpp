#include "Application.h"

#include <algorithm>
#include <cctype>
#include <cinttypes>
#include <cmath>

#include "board/BoardConfig.h"
#include "brightness/BrightnessCurve.h"
#include "display/Patterns.h"
#include "eggs/EggScreen.h"
#include "esp_app_desc.h"
#include "esp_random.h"
#include "strformat.h"
#include "support.h"

LOG_TAG(Application);

// esp-mdm's HTTPS calls run on the app task, from its queue: the access token, the device
// configuration, the coredump upload and the OTA check. esp-mdm's defaults give the main task
// 6 KB for the same work in a firmware that runs its queue there.
static constexpr uint32_t APP_TASK_STACK_SIZE = 8192;
static constexpr UBaseType_t APP_TASK_PRIORITY = 2;

static constexpr uint32_t LOOP_DELAY_MS = 10;

// How often the smoothing steps, and the frame renders when the factor moved: 20 times a second
// keeps a fade smooth to the eye.
static constexpr int64_t STEP_INTERVAL_MS = 50;

// The LDR's report: the mean of a second's samples.
static constexpr uint32_t LDR_REPORT_INTERVAL_MS = 1000;

// The current cap's line: when the cap starts to act, no sooner than 5 s after the last line, and
// once a minute while it keeps acting.
static constexpr int64_t CAP_LOG_MIN_INTERVAL_MS = 5 * 1000;
static constexpr int64_t CAP_LOG_EVERY_MS = 60 * 1000;

// The device configuration's JSON as the pure logic reads it.
static ConfigValue to_config_value(const cJSON* item) {
    if (!item || cJSON_IsNull(item)) {
        return ConfigValue::missing();
    }
    if (cJSON_IsNumber(item)) {
        return ConfigValue::number(item->valuedouble);
    }
    if (cJSON_IsBool(item)) {
        return ConfigValue::boolean(cJSON_IsTrue(item));
    }
    if (cJSON_IsString(item) && item->valuestring) {
        return ConfigValue::string(item->valuestring);
    }
    if (cJSON_IsObject(item)) {
        auto value = ConfigValue::object({});
        for (auto child = item->child; child; child = child->next) {
            value.add(child->string ? child->string : "", to_config_value(child));
        }
        return value;
    }
    if (cJSON_IsArray(item)) {
        auto value = ConfigValue::array({});
        for (auto child = item->child; child; child = child->next) {
            value.push(to_config_value(child));
        }
        return value;
    }
    return ConfigValue::other();
}

static const char* get_pattern_name(Application::Pattern pattern) {
    switch (pattern) {
        case Application::Pattern::ORIENTATION:
            return "orientation";
        case Application::Pattern::WHITE:
            return "white";
        default:
            return "off";
    }
}

Application::Application()
    : _ldr(&get_queue(), LDR_DIVIDER_RESISTOR, LDR_RESISTANCE_AT_10_LUX, LDR_GAMMA),
      _eggs([]() { return esp_random(); }) {}

void Application::do_begin() {
    ApplicationBase::do_begin();

    get_mqtt_connection().on_publish_discovery([this]() { publish_discovery(); });

    // Before the network: a WS2812B keeps the last frame it latched through a restart of the ESP32,
    // so the panels would show the old screen, at the old brightness, until the new one comes. A
    // restart for a new configuration blanks the screen until the retained screen is back.
    ESP_ERROR_CHECK(_strip.begin());

    ESP_LOGI(TAG, "Starting the app task");

    const auto created = xTaskCreate([](void* arg) { ((Application*)arg)->run(); }, "app", APP_TASK_STACK_SIZE, this,
                                     APP_TASK_PRIORITY, nullptr);
    ESP_ERROR_CHECK(created == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
}

void Application::run() {
    while (true) {
        process();

        vTaskDelay(pdMS_TO_TICKS(LOOP_DELAY_MS));
    }
}

void Application::do_configuration_loaded(cJSON* data) {
    ApplicationBase::do_configuration_loaded(data);

    _settings = DeviceSettings::parse(to_config_value(data), [](const std::string& message) {
        ESP_LOGW(TAG, "Device configuration: %s", message.c_str());
    });

    const auto& layout = _settings.layout;

    _led_of_pixel = layout.map_pixels();
    _screen = Screen::blank(layout.width(), layout.height());
    _smoother.set_time_constant(_settings.brightness_smoothing_seconds);
    update_pattern_screen();

    ESP_LOGI(TAG,
             "Device configuration loaded: layout %s, luxSensor %s, brightnessCurve %s, "
             "brightnessSmoothingSeconds %g, fixedBrightness %g, currentBudgetMa %d",
             layout.describe().c_str(), _settings.lux_sensor ? "true" : "false",
             describe_curve(_settings.brightness_curve).c_str(), _settings.brightness_smoothing_seconds,
             _settings.fixed_brightness, _settings.current_budget_ma);

    // The first play is planned from here, the app's start as far as the eggs go.
    const auto now = esp_get_millis();
    _eggs.configure(_settings.easter_eggs, now);

    // Enabled with nothing to play, an empty sets for one, is most likely a slip, so it warns.
    if (_settings.easter_eggs.enabled && !_eggs.has_choices()) {
        ESP_LOGW(TAG, "Easter eggs: %s; %s", describe_eggs(_settings.easter_eggs).c_str(),
                 describe_next_egg(now).c_str());
    } else {
        ESP_LOGI(TAG, "Easter eggs: %s; %s", describe_eggs(_settings.easter_eggs).c_str(),
                 describe_next_egg(now).c_str());
    }

    // The layout's screen is the egg's from here: its frame is placed again.
    _egg_frame.reset();
    update_egg_frame(now);

    if (_settings.lux_sensor) {
        begin_lux_sensor();
    }

    _configured = true;
    _dirty = true;
}

void Application::begin_lux_sensor() {
    _ldr.on_lux_changed([this](float lux) { on_lux(lux); });

    const auto err = _ldr.begin(LDR_GPIO, LDR_REPORT_INTERVAL_MS);
    if (err != ESP_OK) {
        // The screen shows at fixedBrightness rather than not at all, and Home Assistant gets no
        // sensor that would never read.
        ESP_LOGE(TAG, "Brightness: the LDR did not start (%s), so the factor is fixedBrightness %.3f",
                 esp_err_to_name(err), _settings.fixed_brightness);

        _settings.lux_sensor = false;
        return;
    }

    // The LDR logs its every report, once a second, at INFO. The brightness line carries the lux at a
    // pace the log sink takes.
    esp_log_level_set("LDR", ESP_LOG_WARN);
}

void Application::do_ready() {
    ApplicationBase::do_ready();

    // MQTT is connected only from here, and a lost connection restarts the device, so the
    // subscription is made once a boot. The retained screen comes as soon as it is in.
    _screen_topic = get_mqtt_connection().get_device_topic_prefix() + "screen";
    get_mqtt_connection().subscribe(_screen_topic, [this](const std::string& payload) { on_screen(payload); });

    ESP_LOGI(TAG, "Screen topic: %s", _screen_topic.c_str());

    // HA's entities are unavailable until the state topic says the device is online. This is the
    // first point on the app task with MQTT connected: on_connected_changed runs on the MQTT event
    // task, which must not publish (esp-mqtt-support's back-pressure).
    _ready = true;
    send_state();

    ESP_LOGI(TAG, "Ready, firmware %s", esp_app_get_description()->version);
}

void Application::do_process() {
    ApplicationBase::do_process();

    if (!_configured) {
        return;
    }

    // The step comes every STEP_INTERVAL_MS, and also when an easter egg's next frame is due. On the
    // step alone, a frame would show up to a step late, so that a 200 ms frame lasted anywhere from
    // 150 to 250 ms, a stutter to the eye; this way it shows within a loop's pass, LOOP_DELAY_MS, of
    // its time. The wrap from the last frame to the first is a frame like any other.
    const auto now = esp_get_millis();
    if (now < _step_at && now < _egg_due_at) {
        return;
    }
    _step_at = now + STEP_INTERVAL_MS;

    step(now);
}

void Application::step(int64_t now) {
    if (!_settings.lux_sensor) {
        _target_factor = _settings.fixed_brightness;
        _applied_factor = _target_factor;
    } else if (!_smoother.has_value()) {
        // No reading yet: the curve's first point, its darkest, as the dark reads.
        _target_factor = curve_factor(_settings.brightness_curve, 0);
        _applied_factor = _target_factor;
    } else {
        _target_factor = _smoother.get_target();
        _applied_factor = _smoother.step(now);
    }

    // The calibration's line: the agent that calibrates the curve greps the log for it
    // (docs/design.md, "The calibration log line"). Keep its words.
    if (_brightness_log_gate.check(now, _lux, _target_factor, _applied_factor)) {
        if (_lux.has_value()) {
            ESP_LOGI(TAG, "Brightness: lux %.1f, target %.3f, applied %.3f", *_lux, _target_factor, _applied_factor);
        } else {
            ESP_LOGI(TAG, "Brightness: lux none, target %.3f, applied %.3f (%s)", _target_factor, _applied_factor,
                     _settings.lux_sensor ? "no reading yet" : "no sensor: fixedBrightness");
        }
    }

    if (_ready && _settings.lux_sensor && _lux_publish_gate.check(now)) {
        send_state();
    }

    update_eggs(now);

    if (_dirty || _applied_factor != _rendered_factor) {
        render_frame(now);
    }
}

void Application::update_eggs(int64_t now) {
    const auto before = _eggs.get_play();

    switch (_eggs.update(now)) {
        case EggScheduler::Change::STARTED:
            log_egg_started(*_eggs.get_play());
            break;
        case EggScheduler::Change::ENDED:
            log_egg_ended(*before, false, now);
            break;
        default:
            break;
    }

    update_egg_frame(now);
}

void Application::update_egg_frame(int64_t now) {
    std::optional<EggFrame> frame;
    if (const auto& play = _eggs.get_play()) {
        frame = EggFrame{play->animation, _eggs.get_frame(now)};
    }

    // Under a pattern as well: the frame shows the moment the pattern goes.
    if (frame != _egg_frame) {
        _egg_frame = frame;
        if (frame.has_value()) {
            _egg_screen =
                egg_screen(*frame->animation, frame->index, _settings.layout.width(), _settings.layout.height());
        }
        _dirty = true;
    }

    _egg_due_at = _eggs.get_next_change_at(now).value_or(INT64_MAX);
}

void Application::log_egg_started(const EggScheduler::Play& play) {
    const auto set = play.set ? play.set->name : "unknown";

    if (play.is_from_console()) {
        ESP_LOGI(TAG, "Easter egg: %s, of the %s set, from the console, until egg off", play.animation->name, set);
    } else {
        ESP_LOGI(TAG, "Easter egg: %s, of the %s set, for %g s", play.animation->name, set,
                 (*play.ends_at - play.started_at) / 1000.0);
    }
}

void Application::log_egg_ended(const EggScheduler::Play& play, bool stopped, int64_t now) {
    ESP_LOGI(TAG, "Easter egg: %s ended%s; %s", play.animation->name, stopped ? ", by egg off from the console" : "",
             describe_next_egg(now).c_str());
}

std::string Application::describe_next_egg(int64_t now) {
    const auto next_at = _eggs.get_next_at();
    if (next_at.has_value()) {
        return strformat("the next plays in %.1f min", (*next_at - now) / 60000.0);
    }
    if (_eggs.get_play().has_value()) {
        return "the next is planned when this one ends";
    }
    if (!_settings.easter_eggs.enabled) {
        return "none is planned: the eggs are disabled";
    }
    return "none is planned: the enabled sets hold no animation";
}

void Application::on_lux(float lux) {
    // mv_to_lux reads 0 in the dark, where the curve takes its first point.
    _lux = std::max((double)lux, 0.0);

    _smoother.set_target(curve_factor(_settings.brightness_curve, *_lux), esp_get_millis());
    _lux_publish_gate.reading(*_lux);
}

void Application::on_screen(const std::string& payload) {
    const auto width = _settings.layout.width();
    const auto height = _settings.layout.height();

    if (payload.empty()) {
        _screen = Screen::blank(width, height);
        _screens++;
        _screen_at = esp_get_millis();
        _dirty = true;

        ESP_LOGI(TAG, "Screen blanked: the payload is empty");
        return;
    }

    const auto json = cJSON_ParseWithLength(payload.c_str(), payload.length());
    if (!json) {
        ESP_LOGW(TAG, "Screen ignored: the payload is not JSON");
        return;
    }
    DEFER(cJSON_Delete(json));

    if (!cJSON_IsObject(json)) {
        ESP_LOGW(TAG, "Screen ignored: the payload is not a JSON object");
        return;
    }

    ScreenFields fields;

    const auto width_item = cJSON_GetObjectItemCaseSensitive(json, "width");
    if (cJSON_IsNumber(width_item)) {
        fields.width = width_item->valuedouble;
    }
    const auto height_item = cJSON_GetObjectItemCaseSensitive(json, "height");
    if (cJSON_IsNumber(height_item)) {
        fields.height = height_item->valuedouble;
    }
    const auto pixels_item = cJSON_GetObjectItemCaseSensitive(json, "pixels");
    if (cJSON_IsString(pixels_item) && pixels_item->valuestring) {
        fields.pixels = pixels_item->valuestring;
    }

    auto parsed = parse_screen(fields, width, height);
    if (!parsed.screen.has_value()) {
        ESP_LOGW(TAG, "Screen ignored: %s", parsed.refusal.c_str());
        return;
    }

    _screen = std::move(*parsed.screen);
    _screens++;
    _screen_at = esp_get_millis();
    _dirty = true;

    // A publisher may send a screen a second: the first is logged, the rest are counted, for the
    // console's status.
    if (_screens == 1) {
        ESP_LOGI(TAG, "Screen: the first since boot, %d of %d pixels lit", _screen.count_lit(), width * height);
    } else {
        ESP_LOGD(TAG, "Screen: %d of %d pixels lit", _screen.count_lit(), width * height);
    }
}

// The console's pattern over the easter egg over the published screen.
const Screen& Application::get_shown_screen() const {
    if (_pattern != Pattern::NONE) {
        return _pattern_screen;
    }
    if (_egg_frame.has_value()) {
        return _egg_screen;
    }
    return _screen;
}

void Application::render_frame(int64_t now) {
    const auto& screen = get_shown_screen();

    const auto frame = render(screen.pixels, _applied_factor, _settings.current_budget_ma, _led_of_pixel, _next_leds);

    _frame = frame;
    _rendered_factor = _applied_factor;
    _dirty = false;

    if (frame.is_capped()) {
        const auto since = _cap_logged_at.has_value() ? now - *_cap_logged_at : INT64_MAX;

        if (since >= CAP_LOG_EVERY_MS || (!_was_capped && since >= CAP_LOG_MIN_INTERVAL_MS)) {
            _cap_logged_at = now;

            ESP_LOGI(TAG,
                     "Current cap: the frame's %.0f mA pass the %d mA budget, so its channels are scaled by %.3f, "
                     "to %.0f mA",
                     frame.estimated_ma, _settings.current_budget_ma, frame.cap_scale, frame.capped_ma);
        }
    }
    _was_capped = frame.is_capped();

    if (_next_leds == _leds) {
        return;
    }

    const auto err = _strip.show(_next_leds);
    if (err != ESP_OK) {
        // The next frame tries again: _leds still has what the strip had.
        ESP_LOGW(TAG, "The strip did not take the frame: %s", esp_err_to_name(err));
        return;
    }

    std::swap(_leds, _next_leds);
}

void Application::update_pattern_screen() {
    const auto width = _settings.layout.width();
    const auto height = _settings.layout.height();

    switch (_pattern) {
        case Pattern::ORIENTATION:
            _pattern_screen = orientation_pattern(width, height);
            break;
        case Pattern::WHITE:
            _pattern_screen = white_pattern(width, height);
            break;
        default:
            _pattern_screen = {};
            break;
    }
}

void Application::set_pattern(Pattern pattern) {
    _pattern = pattern;
    update_pattern_screen();

    if (pattern == Pattern::NONE) {
        ESP_LOGI(TAG, "Pattern off, from the console: the published screen is back");
    } else {
        ESP_LOGI(TAG, "Pattern %s, from the console: it holds over the published screen until pattern off",
                 get_pattern_name(pattern));
    }

    // At once, so that the console's status has the pattern's frame.
    if (_configured) {
        render_frame(esp_get_millis());
    } else {
        _dirty = true;
    }
}

void Application::play_egg(const Animation& animation) {
    const auto now = esp_get_millis();

    _eggs.play(animation, now);
    show_started_egg(now);
}

void Application::press_egg(const Animation& animation) {
    const auto now = esp_get_millis();

    _eggs.play_for_duration(animation, now);
    show_started_egg(now);
}

void Application::show_started_egg(int64_t now) {
    log_egg_started(*_eggs.get_play());

    update_egg_frame(now);

    // At once, so that the console's answer has the egg's frame.
    if (_configured) {
        render_frame(now);
    }
}

bool Application::stop_egg() {
    const auto now = esp_get_millis();
    const auto before = _eggs.get_play();

    if (!_eggs.stop(now)) {
        return false;
    }

    log_egg_ended(*before, true, now);

    update_egg_frame(now);

    if (_configured) {
        render_frame(now);
    }

    return true;
}

Application::Status Application::get_status() {
    const auto now = esp_get_millis();
    const auto& play = _eggs.get_play();
    const auto next_at = _eggs.get_next_at();

    return {
        .layout = _settings.layout,
        .screen_topic = _screen_topic,
        .screens = _screens,
        .screen_age_ms = esp_get_millis() - _screen_at,
        .screen_lit = _screen.count_lit(),
        .pattern = _pattern,
        .lux_sensor = _settings.lux_sensor,
        .lux = _lux,
        .target_factor = _target_factor,
        .applied_factor = _applied_factor,
        .smoothing_seconds = _settings.brightness_smoothing_seconds,
        .current_budget_ma = _settings.current_budget_ma,
        .frame = _frame,
        .eggs =
            {
                .settings = _settings.easter_eggs,
                .has_choices = _eggs.has_choices(),
                .play = play,
                .played_ms = play.has_value() ? now - play->started_at : 0,
                .next_in_ms = next_at.has_value() ? std::optional(*next_at - now) : std::nullopt,
            },
    };
}

// An animation's button in Home Assistant, from its name: "Santa head" for "santa-head".
static std::string egg_button_label(const Animation& animation) {
    std::string label = animation.name;
    std::replace(label.begin(), label.end(), '-', ' ');
    label[0] = (char)std::toupper((unsigned char)label[0]);
    return label;
}

// The button's object id, "egg_santa_head".
static std::string egg_button_object_id(const Animation& animation) {
    auto object_id = std::string("egg_") + animation.name;
    std::replace(object_id.begin(), object_id.end(), '-', '_');
    return object_id;
}

void Application::publish_discovery() {
    get_mqtt_connection().publish_button_discovery(
        MQTTDiscovery{
            .name = "Restart",
            .object_id = "restart",
            .entity_category = "config",
            .device_class = "restart",
        },
        []() {
            ESP_LOGI(TAG, "Restart, from Home Assistant");

            esp_restart();
        });

    for (const auto& set : EGG_SETS) {
        for (const auto animation : set.animations) {
            const auto label = egg_button_label(*animation);
            const auto object_id = egg_button_object_id(*animation);

            get_mqtt_connection().publish_button_discovery(
                MQTTDiscovery{
                    .name = label.c_str(),
                    .object_id = object_id.c_str(),
                },
                [this, animation]() {
                    ESP_LOGI(TAG, "Easter egg: %s, from its button in Home Assistant", animation->name);

                    press_egg(*animation);
                });
        }
    }

    // Without the sensor there is none: esp-mqtt-support prunes the discovery an earlier boot left.
    if (_settings.lux_sensor) {
        get_mqtt_connection().publish_sensor_discovery(
            MQTTDiscovery{
                .name = "Illuminance",
                .object_id = "illuminance",
                .device_class = "illuminance",
            },
            MQTTSensorDiscovery{
                .state_class = "measurement",
                .unit_of_measurement = "lx",
                .value_template = "{{ value_json.lux }}",
            });
    }
}

void Application::send_state() {
    auto& mqtt_connection = get_mqtt_connection();
    if (!mqtt_connection.is_connected()) {
        return;
    }

    const auto state = cJSON_CreateObject();
    ESP_ASSERT_CHECK(state);
    DEFER(cJSON_Delete(state));

    // The state has null before the first reading, which HA's MQTT sensor shows as unknown.
    if (_settings.lux_sensor) {
        const auto lux = _lux_publish_gate.get_latest();
        if (lux.has_value()) {
            cJSON_AddNumberToObject(state, "lux", std::round(*lux * 10) / 10);
        } else {
            cJSON_AddNullToObject(state, "lux");
        }
    }

    mqtt_connection.send_state(state);

    _lux_publish_gate.published(esp_get_millis());
}
