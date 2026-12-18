#pragma once

#include <cstdint>
#include <optional>

// When the brightness line goes to the log, for the agent that calibrates the curve from the log in
// Elasticsearch: at the first chance, once a minute, and on a meaningful change, no sooner than 5 s
// after the last line. A change is a lux 10 % and at least 1 lx away from the line's, or a target or
// applied factor 0.01 away from it.
class BrightnessLogGate {
public:
    static constexpr int64_t EVERY_MS = 60 * 1000;
    static constexpr int64_t MIN_INTERVAL_MS = 5 * 1000;
    static constexpr double LUX_CHANGE = 0.10;
    static constexpr double LUX_CHANGE_MIN = 1.0;
    static constexpr double FACTOR_CHANGE = 0.01;

private:
    bool _logged{};
    int64_t _logged_at{};
    std::optional<double> _lux;
    double _target{};
    double _applied{};

public:
    // Whether the line goes out now. When it does, its values are the ones the next change is
    // measured from. A lux of none is a device without the sensor, or one without a reading yet.
    bool check(int64_t now_ms, std::optional<double> lux, double target, double applied);
};
