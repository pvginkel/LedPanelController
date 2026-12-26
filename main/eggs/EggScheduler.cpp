#include "EggScheduler.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace {

constexpr double MS_PER_MINUTE = 60 * 1000;

}  // namespace

void EggScheduler::configure(const EggSettings& settings, int64_t now_ms) {
    _settings = settings;
    _choices.clear();

    for (const auto& name : settings.sets) {
        const auto set = find_egg_set(name);
        if (!set) {
            continue;
        }

        for (const auto animation : set->animations) {
            const auto known = std::any_of(_choices.begin(), _choices.end(),
                                           [animation](const Choice& choice) { return choice.animation == animation; });
            if (!known) {
                _choices.push_back({animation, set});
            }
        }
    }

    // The console's play or a button's plans the next at its end.
    if (!_play.has_value()) {
        plan(now_ms);
    }
}

EggScheduler::Change EggScheduler::update(int64_t now_ms) {
    if (_play.has_value()) {
        if (_play->ends_at.has_value() && now_ms >= *_play->ends_at) {
            end(now_ms);
            return Change::ENDED;
        }
        return Change::NONE;
    }

    if (!_next_at.has_value() || now_ms < *_next_at) {
        return Change::NONE;
    }

    const auto& choice = choose();
    start(*choice.animation, choice.set, now_ms, get_end_of_play(now_ms));

    return Change::STARTED;
}

void EggScheduler::play(const Animation& animation, int64_t now_ms) {
    start(animation, find_set_of(animation), now_ms, std::nullopt);
}

void EggScheduler::play_for_duration(const Animation& animation, int64_t now_ms) {
    start(animation, find_set_of(animation), now_ms, get_end_of_play(now_ms));
}

bool EggScheduler::stop(int64_t now_ms) {
    if (!_play.has_value()) {
        return false;
    }

    end(now_ms);
    return true;
}

int EggScheduler::get_frame(int64_t now_ms) const { return frame_at(*_play->animation, now_ms - _play->started_at); }

std::optional<int64_t> EggScheduler::get_next_change_at(int64_t now_ms) const {
    if (!_play.has_value()) {
        return _next_at;
    }

    const auto next_frame = _play->started_at + next_frame_at(*_play->animation, now_ms - _play->started_at);

    return _play->ends_at.has_value() ? std::min(next_frame, *_play->ends_at) : next_frame;
}

void EggScheduler::start(const Animation& animation, const EggSet* set, int64_t now_ms,
                         std::optional<int64_t> ends_at) {
    _play = Play{&animation, set, now_ms, ends_at};
    _last = &animation;
    _next_at.reset();
}

int64_t EggScheduler::get_end_of_play(int64_t now_ms) const {
    return now_ms + std::llround(_settings.duration_seconds * 1000);
}

void EggScheduler::end(int64_t now_ms) {
    _play.reset();
    plan(now_ms);
}

void EggScheduler::plan(int64_t from_ms) {
    _next_at.reset();

    if (!_settings.enabled || _choices.empty()) {
        return;
    }

    // From 0 to 1, both ends included, so that both ends of the interval can be drawn.
    const auto fraction = _random() / (double)std::numeric_limits<uint32_t>::max();

    const auto start_ms = _settings.interval_start_minutes * MS_PER_MINUTE;
    const auto end_ms = _settings.interval_end_minutes * MS_PER_MINUTE;

    _next_at = from_ms + std::llround(start_ms + (end_ms - start_ms) * fraction);
}

const EggScheduler::Choice& EggScheduler::choose() {
    if (_choices.size() == 1) {
        return _choices[0];
    }

    // Every choice but the last play's: when that one is not among them, a console's or a button's
    // play of another set's, all of them.
    std::vector<const Choice*> candidates;
    for (const auto& choice : _choices) {
        if (choice.animation != _last) {
            candidates.push_back(&choice);
        }
    }

    return *candidates[random_index(candidates.size())];
}

size_t EggScheduler::random_index(size_t count) {
    // The random number's share of the count: unbiased enough for a few animations, and 0 and the
    // highest number reach the first and the last.
    return (size_t)(((uint64_t)_random() * count) >> 32);
}
