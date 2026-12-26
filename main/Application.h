#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "ApplicationBase.h"
#include "LDR.h"
#include "board/LedStrip.h"
#include "brightness/BrightnessLogGate.h"
#include "brightness/LuxPublishGate.h"
#include "brightness/Smoother.h"
#include "config/DeviceSettings.h"
#include "display/Renderer.h"
#include "display/Screen.h"
#include "eggs/EggScheduler.h"

// The firmware's app on esp-mdm (docs/design.md). One task, the app task, runs esp-mdm's queue: it
// is the only task that touches the app's state, and every other task hands it a closure through
// get_queue(): the MQTT client the screen, the LDR its lux, the console its commands.
//
// A frame goes one way, whatever brings it: the screen, an easter egg over it, or the console's
// pattern over both, rendered at the room's factor, capped to the current budget and mapped onto the
// chain (display/Renderer.h), and sent to the strip when its LEDs changed. The room's factor is the
// curve's at the LDR's lux, smoothed, or fixedBrightness without the sensor.
//
// An easter egg (eggs/) plays now and then on its schedule, from its button in Home Assistant, or
// from the console's egg command, and holds over the published screen while it plays: the screens that
// come meanwhile are kept, and the latest shows when it ends. Its frames run on its own clock, under a
// pattern as well.
//
// Home Assistant sees the device through esp-mqtt-support's discovery: the lux, when the sensor is
// fitted, on the device's state topic, a Restart button, and a button for each easter egg.
class Application : public ApplicationBase {
public:
    // The console's patterns, which hold over the published screen and an easter egg.
    enum class Pattern { NONE, ORIENTATION, WHITE };

    struct EggStatus {
        EggSettings settings;
        // Whether the enabled sets hold an animation to play.
        bool has_choices;
        // The play under way, and how long it has played.
        std::optional<EggScheduler::Play> play;
        int64_t played_ms;
        // How long until the next play, when one is planned.
        std::optional<int64_t> next_in_ms;
    };

    struct Status {
        Layout layout;
        // Empty until MQTT is up.
        std::string screen_topic;
        // Screens received since boot, empty payloads included, and when the last came.
        uint32_t screens;
        int64_t screen_age_ms;
        int screen_lit;
        Pattern pattern;
        bool lux_sensor;
        std::optional<double> lux;
        double target_factor;
        double applied_factor;
        double smoothing_seconds;
        int current_budget_ma;
        // The last frame's, none before the first.
        std::optional<FrameStats> frame;
        EggStatus eggs;
    };

private:
    DeviceSettings _settings;
    // Set once the configuration has loaded: the layout is known from then on.
    bool _configured{};
    // Set at do_ready: the state may go to Home Assistant from then on.
    bool _ready{};
    std::vector<uint16_t> _led_of_pixel;
    LedStrip _strip;
    LDR _ldr;
    std::optional<double> _lux;
    Smoother _smoother;
    double _target_factor{};
    double _applied_factor{};
    BrightnessLogGate _brightness_log_gate;
    LuxPublishGate _lux_publish_gate;
    std::string _screen_topic;
    // The published screen, blank until the first comes.
    Screen _screen;
    uint32_t _screens{};
    int64_t _screen_at{};
    Pattern _pattern = Pattern::NONE;
    Screen _pattern_screen;
    EggScheduler _eggs;
    // The easter egg's frame that shows, and its screen, made again when another frame is due.
    struct EggFrame {
        const Animation* animation;
        int index;

        bool operator==(const EggFrame&) const = default;
    };
    std::optional<EggFrame> _egg_frame;
    Screen _egg_screen;
    // When the egg's next frame shows, its play ends or the next play starts: the step runs then, as
    // well as every STEP_INTERVAL_MS.
    int64_t _egg_due_at = INT64_MAX;
    // The LEDs as the strip has them, and the next frame's, rendered alongside so that the two
    // compare.
    std::vector<uint8_t> _leds;
    std::vector<uint8_t> _next_leds;
    std::optional<FrameStats> _frame;
    // The next step renders whatever the factor: the screen or the pattern changed.
    bool _dirty = true;
    double _rendered_factor{};
    int64_t _step_at{};
    std::optional<int64_t> _cap_logged_at;
    bool _was_capped{};

public:
    Application();

    // For the console. On the app task only.
    Status get_status();
    void set_pattern(Pattern pattern);
    // The console's easter egg: the animation from now until stop_egg(), whatever the
    // configuration.
    void play_egg(const Animation& animation);
    // Ends the egg that plays, whatever started it, and plans the next. False when none plays.
    bool stop_egg();

protected:
    void do_begin() override;
    void do_configuration_loaded(cJSON* data) override;
    void do_ready() override;
    void do_process() override;

private:
    void run();
    void begin_lux_sensor();
    void on_lux(float lux);
    void on_screen(const std::string& payload);
    void step(int64_t now);
    void update_eggs(int64_t now);
    void update_egg_frame(int64_t now);
    // A Home Assistant button's easter egg: the animation from now for durationSeconds, whether or
    // not the eggs are enabled.
    void press_egg(const Animation& animation);
    void show_started_egg(int64_t now);
    void log_egg_started(const EggScheduler::Play& play);
    void log_egg_ended(const EggScheduler::Play& play, bool stopped, int64_t now);
    std::string describe_next_egg(int64_t now);
    const Screen& get_shown_screen() const;
    void render_frame(int64_t now);
    void update_pattern_screen();
    void publish_discovery();
    void send_state();
};
