#include "Console.h"

#include <cinttypes>
#include <cstdio>
#include <cstring>
#include <functional>
#include <memory>
#include <optional>

#include "Signal.h"
#include "esp_app_desc.h"
#include "esp_console.h"
#include "esp_heap_caps.h"
#include "support.h"

LOG_TAG(Console);

static constexpr char PROMPT[] = "panel> ";

// How long a command waits for the app task. Its HTTPS calls at boot hold it for seconds.
static constexpr uint32_t APP_TASK_TIMEOUT_MS = 10000;

static esp_err_t add_command(const char* name, const char* help, esp_console_cmd_func_t func) {
    const esp_console_cmd_t command = {.command = name, .help = help, .func = func};

    return esp_console_cmd_register(&command);
}

static esp_err_t add_command(const char* name, const char* hint, const char* help,
                             esp_console_cmd_func_with_context_t func, void* context) {
    const esp_console_cmd_t command = {
        .command = name,
        .help = help,
        .hint = hint,
        .func_w_context = func,
        .context = context,
    };

    return esp_console_cmd_register(&command);
}

// Runs func on the app task and waits for it, so that what the command prints comes before the
// prompt. False when the app task did not get to it in time: func then still runs later, so it
// shares what it writes rather than borrowing the caller's stack.
static bool run_on_app_task(Application* application, const std::function<void()>& func) {
    const auto done = std::make_shared<Signal>();

    application->get_queue().enqueue([func, done]() {
        func();
        done->signal();
    });

    if (!done->wait(pdMS_TO_TICKS(APP_TASK_TIMEOUT_MS))) {
        printf("The app task did not answer within %" PRIu32 " s\n", APP_TASK_TIMEOUT_MS / 1000);
        return false;
    }

    return true;
}

static int version_command(int argc, char** argv) {
    const auto description = esp_app_get_description();

    printf("%s %s\n", description->project_name, description->version);
    printf("ESP-IDF %s, built %s %s\n", description->idf_ver, description->date, description->time);
    printf("Up %" PRId64 " s\n", esp_get_millis() / 1000);

    return 0;
}

static int heap_command(int argc, char** argv) {
    printf("Internal: %zu free, %zu at least, %zu largest block\n", heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
           heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL), heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
    printf("PSRAM: %zu free, %zu at least, %zu largest block\n", heap_caps_get_free_size(MALLOC_CAP_SPIRAM),
           heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM), heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM));

    return 0;
}

static const char* pattern_name(Application::Pattern pattern) {
    switch (pattern) {
        case Application::Pattern::ORIENTATION:
            return "orientation";
        case Application::Pattern::WHITE:
            return "white";
        default:
            return "off";
    }
}

static void print_status(const Application::Status& status) {
    const auto& layout = status.layout;

    printf("Layout: %s\n", layout.describe().c_str());
    for (size_t i = 0; i < layout.panels.size(); i++) {
        const auto& panel = layout.panels[i];
        printf("  Panel %zu: column %d, row %d, rotation %d, %s\n", i, panel.column, panel.row, panel.rotation,
               panel.serpentine ? "serpentine" : "not serpentine");
    }

    if (status.screen_topic.empty()) {
        printf("Screen topic: none yet, MQTT is not up\n");
    } else {
        printf("Screen topic: %s\n", status.screen_topic.c_str());
    }

    if (status.screens) {
        printf("Screen: %" PRIu32 " received since boot, the last %" PRId64 " s ago; %d of %d pixels lit\n",
               status.screens, status.screen_age_ms / 1000, status.screen_lit, layout.pixel_count());
    } else {
        printf("Screen: none received since boot, so it is blank\n");
    }

    if (status.pattern != Application::Pattern::NONE) {
        printf("Pattern: %s, over the screen until pattern off\n", pattern_name(status.pattern));
    }

    if (!status.lux_sensor) {
        printf("Lux: no sensor, so the factor is fixedBrightness\n");
    } else if (status.lux.has_value()) {
        printf("Lux: %.1f\n", *status.lux);
    } else {
        printf("Lux: no reading yet\n");
    }

    printf("Factor: target %.3f, applied %.3f, smoothing %g s\n", status.target_factor, status.applied_factor,
           status.smoothing_seconds);

    if (!status.frame.has_value()) {
        printf("Last frame: none yet\n");
    } else if (status.frame->is_capped()) {
        printf("Last frame: %.0f mA estimated, over the %d mA budget: capped by %.3f to %.0f mA\n",
               status.frame->estimated_ma, status.current_budget_ma, status.frame->cap_scale, status.frame->capped_ma);
    } else {
        printf("Last frame: %.0f mA estimated, within the %d mA budget: cap scale 1\n", status.frame->estimated_ma,
               status.current_budget_ma);
    }
}

// status: prints the layout, the screen topic and what came on it, the lux, the factor and the
// last frame's current.
static int status_command(void* context, int argc, char** argv) {
    const auto application = (Application*)context;

    if (argc != 1) {
        printf("Usage: status\n");
        return 1;
    }

    const auto status = std::make_shared<Application::Status>();

    if (!run_on_app_task(application, [application, status]() { *status = application->get_status(); })) {
        return 1;
    }

    print_status(*status);

    return 0;
}

// pattern <orientation|white|off>: shows a pattern over the published screen, or takes it away, and
// prints the status after.
static int pattern_command(void* context, int argc, char** argv) {
    const auto application = (Application*)context;

    std::optional<Application::Pattern> pattern;
    if (argc == 2 && strcmp(argv[1], "orientation") == 0) {
        pattern = Application::Pattern::ORIENTATION;
    } else if (argc == 2 && strcmp(argv[1], "white") == 0) {
        pattern = Application::Pattern::WHITE;
    } else if (argc == 2 && strcmp(argv[1], "off") == 0) {
        pattern = Application::Pattern::NONE;
    } else {
        printf("Usage: pattern <orientation|white|off>\n");
        return 1;
    }

    const auto status = std::make_shared<Application::Status>();

    if (!run_on_app_task(application, [application, pattern, status]() {
            application->set_pattern(*pattern);
            *status = application->get_status();
        })) {
        return 1;
    }

    print_status(*status);

    return 0;
}

esp_err_t Console::begin() {
    esp_console_repl_config_t repl_config = ESP_CONSOLE_REPL_CONFIG_DEFAULT();
    repl_config.prompt = PROMPT;

    const esp_console_dev_usb_serial_jtag_config_t device_config = ESP_CONSOLE_DEV_USB_SERIAL_JTAG_CONFIG_DEFAULT();

    esp_console_repl_t* repl;
    ESP_ERROR_RETURN(esp_console_new_repl_usb_serial_jtag(&device_config, &repl_config, &repl));

    ESP_ERROR_RETURN(esp_console_register_help_command());
    ESP_ERROR_RETURN(
        add_command("version", "Print the firmware version, the ESP-IDF version and the uptime", version_command));
    ESP_ERROR_RETURN(add_command("heap", "Print the free internal RAM and PSRAM", heap_command));

    // The bench's hooks. A hook reaches the app through _application, on the app task.
    ESP_ERROR_RETURN(add_command("status", nullptr,
                                 "Print the layout, the screen topic and the screens received, the lux, the target "
                                 "and applied factor, and the last frame's estimated current and cap",
                                 status_command, _application));
    ESP_ERROR_RETURN(add_command("pattern", "<orientation|white|off>",
                                 "Show a pattern over the published screen until pattern off. orientation: the "
                                 "top-left pixel red, the top row fading green to the right, the left column fading "
                                 "blue downwards. white: full white at brightness 255, through the factor and the "
                                 "current cap",
                                 pattern_command, _application));

    ESP_ERROR_RETURN(esp_console_start_repl(repl));

    ESP_LOGI(TAG, "Console started");

    return ESP_OK;
}
