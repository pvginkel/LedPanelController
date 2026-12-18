#include "BrightnessLogGate.h"

#include <algorithm>
#include <cmath>

bool BrightnessLogGate::check(int64_t now_ms, std::optional<double> lux, double target, double applied) {
    bool log;

    if (!_logged || now_ms - _logged_at >= EVERY_MS) {
        log = true;
    } else if (now_ms - _logged_at < MIN_INTERVAL_MS) {
        log = false;
    } else if (lux.has_value() != _lux.has_value()) {
        log = true;
    } else if (lux.has_value() && std::abs(*lux - *_lux) >= std::max(*_lux * LUX_CHANGE, LUX_CHANGE_MIN)) {
        log = true;
    } else {
        log = std::abs(target - _target) >= FACTOR_CHANGE || std::abs(applied - _applied) >= FACTOR_CHANGE;
    }

    if (log) {
        _logged = true;
        _logged_at = now_ms;
        _lux = lux;
        _target = target;
        _applied = applied;
    }

    return log;
}
