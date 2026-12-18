#pragma once

#include <functional>
#include <string>
#include <vector>

#include "ConfigValue.h"
#include "brightness/BrightnessCurve.h"
#include "display/Layout.h"

// The app's fields of the device configuration, which IoT Support serves (docs/design.md, "The
// configuration"). A field that is missing, of the wrong type or out of range takes its default, so
// the firmware runs before IoT Support's schema has the field. The layout and the curve are taken
// whole or not at all: one refused part of either, a panel's rotation or a point's lux, and the
// whole of it takes its default, since half a layout lights the wrong LEDs.
struct DeviceSettings {
    // Hears each field that is present but refused, as a sentence that names it.
    using Rejected = std::function<void(const std::string& message)>;

    // layout: panelWidth and panelHeight 1 to 64, panelsAcross and panelsDown at least 1, and
    // panels, in the chain's order, each with its column and row from 0, its rotation 0, 90, 180 or
    // 270, and serpentine. By default one 8x8 panel at column 0, row 0, unturned, not serpentine.
    Layout layout;
    // luxSensor: whether the LDR is fitted. Without it, the factor is fixedBrightness.
    bool lux_sensor = true;
    // brightnessCurve: at least one point, each a lux above 0 and a factor 0 to 1, no two at the
    // same lux; sorted by lux here.
    std::vector<CurvePoint> brightness_curve = {{1, 0.15}, {100, 0.35}, {1000, 0.6}};
    double brightness_smoothing_seconds = 10;  // brightnessSmoothingSeconds, 0 to 300
    double fixed_brightness = 0.4;             // fixedBrightness, 0 to 1
    int current_budget_ma = 600;               // currentBudgetMa, 100 to 10000

    // The defaults, with every field the configuration has right in its place.
    static DeviceSettings parse(const ConfigValue& configuration, const Rejected& rejected = {});
};
