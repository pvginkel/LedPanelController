#pragma once

#include <cstdint>
#include <optional>

// The room's factor on its way to its target: an exponential smoothing with a time constant,
// stepped on the time that passed, so that a passing shadow does not flicker the screen. After one
// time constant the factor has gone 63 % of the way, after three 95 %. A time constant of 0 takes
// the target at once.
class Smoother {
    // Closer to the target than this, the factor is the target: far below what a channel shows, and
    // it lets the renderer rest once the factor has arrived.
    static constexpr double SNAP = 0.0005;

    double _time_constant_ms;
    std::optional<double> _value;
    double _target{};
    int64_t _stepped_at{};

public:
    explicit Smoother(double time_constant_seconds = 0) : _time_constant_ms(time_constant_seconds * 1000) {}

    void set_time_constant(double seconds) { _time_constant_ms = seconds * 1000; }

    // A new target. The first is the factor at once: there is nothing to smooth from.
    void set_target(double target, int64_t now_ms);

    // Moves the factor towards the target by the time since the last step, and returns it.
    // Only after the first target.
    double step(int64_t now_ms);

    bool has_value() const { return _value.has_value(); }
    double get_value() const { return *_value; }
    double get_target() const { return _target; }
};
