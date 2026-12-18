#include "Smoother.h"

#include <cmath>

void Smoother::set_target(double target, int64_t now_ms) {
    if (!_value.has_value()) {
        _value = target;
        _stepped_at = now_ms;
    } else {
        // The factor goes as far as the old target took it until now.
        step(now_ms);
    }

    _target = target;
}

double Smoother::step(int64_t now_ms) {
    const auto elapsed_ms = now_ms - _stepped_at;
    _stepped_at = now_ms;

    if (!(_time_constant_ms > 0)) {
        _value = _target;
    } else if (elapsed_ms > 0) {
        _value = *_value + (_target - *_value) * (1 - std::exp(-(double)elapsed_ms / _time_constant_ms));
    }

    if (std::abs(_target - *_value) < SNAP) {
        _value = _target;
    }

    return *_value;
}
