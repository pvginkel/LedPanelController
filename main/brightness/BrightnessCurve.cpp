#include "BrightnessCurve.h"

#include <cmath>
#include <sstream>

double curve_factor(const std::vector<CurvePoint>& curve, double lux) {
    if (!(lux > curve.front().lux)) {
        return curve.front().factor;
    }
    if (lux >= curve.back().lux) {
        return curve.back().factor;
    }

    size_t upper = 1;
    while (curve[upper].lux <= lux) {
        upper++;
    }

    const auto& from = curve[upper - 1];
    const auto& to = curve[upper];

    const auto t = (std::log(lux) - std::log(from.lux)) / (std::log(to.lux) - std::log(from.lux));

    return from.factor + t * (to.factor - from.factor);
}

std::string describe_curve(const std::vector<CurvePoint>& curve) {
    std::ostringstream description;
    for (size_t i = 0; i < curve.size(); i++) {
        description << (i ? ", " : "") << curve[i].lux << " lx " << curve[i].factor;
    }
    return description.str();
}
