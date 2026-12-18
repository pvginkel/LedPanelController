#include "LuxPublishGate.h"

#include <algorithm>
#include <cmath>

bool LuxPublishGate::check(int64_t now_ms) {
    if (!_latest.has_value()) {
        return false;
    }

    if (_published.has_value()) {
        if (now_ms - _published_at < MIN_INTERVAL_MS) {
            return false;
        }
        if (std::abs(*_latest - *_published) < std::max(*_published * CHANGE, CHANGE_MIN)) {
            return false;
        }
    }

    published(now_ms);

    return true;
}

void LuxPublishGate::published(int64_t now_ms) {
    _published = _latest;
    _published_at = now_ms;
}
