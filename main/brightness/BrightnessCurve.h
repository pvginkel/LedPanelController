#pragma once

#include <string>
#include <vector>

// One point of the configuration's brightnessCurve: at this lux, the room's factor is this.
struct CurvePoint {
    double lux;
    double factor;

    bool operator==(const CurvePoint&) const = default;
};

// The room's factor at a lux: interpolated over the logarithm of the lux between the points around
// it, and flat beyond both ends, so the highest point is the brightest the device gets. A lux of 0
// or less, which the LDR reads in the dark, takes the first point. The curve is sorted by lux, with
// no two points at the same lux, and has at least one point: DeviceSettings sees to that.
double curve_factor(const std::vector<CurvePoint>& curve, double lux);

// The curve in a few words, for the log and the console: "1 lx 0.15, 100 lx 0.35, 1000 lx 0.6".
std::string describe_curve(const std::vector<CurvePoint>& curve);
