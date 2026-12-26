#pragma once

#include <cstdint>
#include <functional>
#include <optional>
#include <utility>
#include <vector>

#include "Animations.h"
#include "config/DeviceSettings.h"

// When the easter eggs play, and which (docs/design.md, "The easter eggs"). One plays at a time.
//
// With the eggs enabled and an animation in the enabled sets, the first play is planned a uniformly
// random time from intervalStartMinutes to intervalEndMinutes after configure(), and each next one as
// far after the end of the play before. A play shows an animation chosen at random from the enabled
// sets', never the one of the play before while there is another to choose, loops it, and ends when
// durationSeconds are up, mid-loop or not.
//
// The console's play is the operator's: it shows the animation it names, whatever the configuration,
// until stop(), in the place of the play under way or planned. Its end plans the next as any play's
// does.
//
// A Home Assistant button's play is the same, but ends when durationSeconds are up, as the schedule's
// does.
//
// The caller has the clock, every call taking the time in ms, and the random source: esp_random()
// on the device, a script in the tests.
class EggScheduler {
public:
    // A uniformly random 32-bit number.
    using Random = std::function<uint32_t()>;

    struct Play {
        const Animation* animation;
        // The set it was chosen from; for the console's and a button's, the set that holds it.
        const EggSet* set;
        int64_t started_at;
        // When its time is up: none for the console's, which plays until stop().
        std::optional<int64_t> ends_at;

        bool is_from_console() const { return !ends_at.has_value(); }
    };

    // What update() did, for the log.
    enum class Change { NONE, STARTED, ENDED };

private:
    struct Choice {
        const Animation* animation;
        const EggSet* set;
    };

    Random _random;
    EggSettings _settings;
    // The enabled sets' animations, each once, with the set it comes from.
    std::vector<Choice> _choices;
    std::optional<Play> _play;
    std::optional<int64_t> _next_at;
    // The animation of the play before, which the next does not repeat.
    const Animation* _last{};

public:
    explicit EggScheduler(Random random) : _random(std::move(random)) {}

    // Takes the configuration, and plans the first play from now, unless the console's plays.
    void configure(const EggSettings& settings, int64_t now_ms);

    // Ends the play whose time is up and plans the next, or starts the play that is due. One of the
    // two at most: the next play is a minute away at least.
    Change update(int64_t now_ms);

    // The console's play of the animation, from now until stop().
    void play(const Animation& animation, int64_t now_ms);

    // A button's play of the animation, from now until durationSeconds are up.
    void play_for_duration(const Animation& animation, int64_t now_ms);

    // Ends the play under way, whatever started it, and plans the next from now. False when none
    // plays.
    bool stop(int64_t now_ms);

    const std::optional<Play>& get_play() const { return _play; }
    std::optional<int64_t> get_next_at() const { return _next_at; }

    // Whether the enabled sets hold an animation, so that a play can be planned.
    bool has_choices() const { return !_choices.empty(); }

    // The frame of the play under way at now. Only while one plays.
    int get_frame(int64_t now_ms) const;

    // When what shows or the schedule changes next: the play's next frame or its end, or the next
    // play's start. None when nothing plays and none is planned.
    std::optional<int64_t> get_next_change_at(int64_t now_ms) const;

private:
    void start(const Animation& animation, const EggSet* set, int64_t now_ms, std::optional<int64_t> ends_at);
    // When a play that starts now has had its durationSeconds.
    int64_t get_end_of_play(int64_t now_ms) const;
    void end(int64_t now_ms);
    void plan(int64_t from_ms);
    const Choice& choose();
    // A uniformly random number from 0 to count - 1.
    size_t random_index(size_t count);
};
