#pragma once

#include <cstdint>
#include <optional>

// When Home Assistant hears the lux: on a change of 5 % of the lux it last heard, and at least 1 lx,
// so that the dark's noise of a tenth of a lux stays home; no sooner than 5 s after the last; and
// whenever the app sends its state for its own reasons, as at do_ready. A change that comes within
// the 5 s goes out when they are up.
class LuxPublishGate {
public:
    static constexpr double CHANGE = 0.05;
    static constexpr double CHANGE_MIN = 1.0;
    static constexpr int64_t MIN_INTERVAL_MS = 5 * 1000;

private:
    std::optional<double> _latest;
    std::optional<double> _published;
    int64_t _published_at{};

public:
    // A reading from the sensor.
    void reading(double lux) { _latest = lux; }

    // The latest reading, which is what the state has whenever it goes out.
    std::optional<double> get_latest() const { return _latest; }

    // Whether the state goes out now for the lux. When it does, its lux is the one the next change
    // is measured from.
    bool check(int64_t now_ms);

    // The state went out for another reason, with the latest reading.
    void published(int64_t now_ms);
};
