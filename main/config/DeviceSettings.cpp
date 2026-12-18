#include "DeviceSettings.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <sstream>

namespace {

// A number field's range, and whether it takes a whole number only.
struct Rule {
    double min;
    double max;
    bool integer;
    // The lux of a curve's point is above 0, without 0.
    bool above_min = false;
};

constexpr double NO_MAX = std::numeric_limits<double>::infinity();

// The panels across and down, and a panel's column and row: no grid of more cells than
// MAX_SCREEN_PIXELS fits, since every panel has a pixel at least.
constexpr Rule WIDTH_RULE = {1, 64, true};
constexpr Rule PANELS_RULE = {1, MAX_SCREEN_PIXELS, true};
constexpr Rule PLACE_RULE = {0, MAX_SCREEN_PIXELS - 1, true};
constexpr Rule ROTATION_RULE = {0, 270, true};

constexpr Rule LUX_RULE = {0, NO_MAX, false, true};
constexpr Rule FACTOR_RULE = {0, 1, false};

constexpr Rule SMOOTHING_RULE = {0, 300, false};
constexpr Rule FIXED_BRIGHTNESS_RULE = {0, 1, false};
constexpr Rule CURRENT_BUDGET_RULE = {100, 10000, true};

// Why the value is refused, as the rest of a sentence that starts with the field's name, or none
// when it is taken. A missing value is neither: its caller sees to that.
std::optional<std::string> check_number(const ConfigValue& value, const Rule& rule) {
    if (value.kind() != ConfigValue::Kind::NUMBER) {
        return "is not a number";
    }

    const auto number = value.as_number();

    std::ostringstream why;

    if (rule.integer && std::trunc(number) != number) {
        why << "is " << number << ", not an integer";
        return why.str();
    }

    if (rule.above_min) {
        if (!(number > rule.min)) {
            why << "is " << number << ", not above " << rule.min;
            return why.str();
        }
    } else if (!(number >= rule.min && number <= rule.max)) {
        why << "is " << number << ", out of its range " << rule.min << " to " << rule.max;
        return why.str();
    }

    return std::nullopt;
}

std::optional<std::string> check_bool(const ConfigValue& value) {
    if (value.kind() != ConfigValue::Kind::BOOL) {
        return "is not true or false";
    }
    return std::nullopt;
}

// Reads a whole number field of an object into the field, when the object has it. The refusal is a
// sentence that starts with the field's path.
std::optional<std::string> read_int(const ConfigValue& object, const std::string& path, const char* name,
                                    const Rule& rule, int& field) {
    const auto& value = object.get(name);
    if (value.is_missing()) {
        return std::nullopt;
    }

    if (const auto why = check_number(value, rule)) {
        return path + name + " " + *why;
    }

    field = (int)value.as_number();
    return std::nullopt;
}

std::optional<std::string> read_panel(const ConfigValue& value, const std::string& path, PanelPlacement& panel) {
    if (value.kind() != ConfigValue::Kind::OBJECT) {
        return path + " is not an object";
    }

    const auto prefix = path + ".";

    if (auto why = read_int(value, prefix, "column", PLACE_RULE, panel.column)) {
        return why;
    }
    if (auto why = read_int(value, prefix, "row", PLACE_RULE, panel.row)) {
        return why;
    }
    if (auto why = read_int(value, prefix, "rotation", ROTATION_RULE, panel.rotation)) {
        return why;
    }
    if (panel.rotation % 90 != 0) {
        std::ostringstream why;
        why << prefix << "rotation is " << panel.rotation << ", not 0, 90, 180 or 270";
        return why.str();
    }

    const auto& serpentine = value.get("serpentine");
    if (!serpentine.is_missing()) {
        if (const auto why = check_bool(serpentine)) {
            return prefix + "serpentine " + *why;
        }
        panel.serpentine = serpentine.as_bool();
    }

    return std::nullopt;
}

// The configuration's layout, or why it is refused, as a sentence that starts with "layout".
std::optional<std::string> read_layout(const ConfigValue& value, Layout& layout) {
    if (value.kind() != ConfigValue::Kind::OBJECT) {
        return "layout is not an object";
    }

    if (auto why = read_int(value, "layout.", "panelWidth", WIDTH_RULE, layout.panel_width)) {
        return why;
    }
    if (auto why = read_int(value, "layout.", "panelHeight", WIDTH_RULE, layout.panel_height)) {
        return why;
    }
    if (auto why = read_int(value, "layout.", "panelsAcross", PANELS_RULE, layout.panels_across)) {
        return why;
    }
    if (auto why = read_int(value, "layout.", "panelsDown", PANELS_RULE, layout.panels_down)) {
        return why;
    }

    const auto& panels = value.get("panels");
    if (!panels.is_missing()) {
        if (panels.kind() != ConfigValue::Kind::ARRAY) {
            return "layout.panels is not an array";
        }

        layout.panels.clear();

        for (size_t i = 0; i < panels.items().size(); i++) {
            PanelPlacement panel;
            if (auto why = read_panel(panels.items()[i], "layout.panels[" + std::to_string(i) + "]", panel)) {
                return why;
            }
            layout.panels.push_back(panel);
        }
    }

    if (const auto why = layout.validate()) {
        return "layout " + *why;
    }

    return std::nullopt;
}

// The configuration's curve, sorted, or why it is refused, as a sentence that starts with
// "brightnessCurve".
std::optional<std::string> read_curve(const ConfigValue& value, std::vector<CurvePoint>& curve) {
    if (value.kind() != ConfigValue::Kind::ARRAY) {
        return "brightnessCurve is not an array";
    }
    if (value.items().empty()) {
        return "brightnessCurve has no points";
    }

    curve.clear();

    for (size_t i = 0; i < value.items().size(); i++) {
        const auto& item = value.items()[i];
        const auto path = "brightnessCurve[" + std::to_string(i) + "]";

        if (item.kind() != ConfigValue::Kind::OBJECT) {
            return path + " is not an object";
        }

        // A point has no default lux or factor: the two make it.
        const auto& lux = item.get("lux");
        if (lux.is_missing()) {
            return path + ".lux is missing";
        }
        if (const auto why = check_number(lux, LUX_RULE)) {
            return path + ".lux " + *why;
        }

        const auto& factor = item.get("factor");
        if (factor.is_missing()) {
            return path + ".factor is missing";
        }
        if (const auto why = check_number(factor, FACTOR_RULE)) {
            return path + ".factor " + *why;
        }

        curve.push_back({lux.as_number(), factor.as_number()});
    }

    std::stable_sort(curve.begin(), curve.end(), [](const auto& a, const auto& b) { return a.lux < b.lux; });

    for (size_t i = 1; i < curve.size(); i++) {
        if (curve[i].lux == curve[i - 1].lux) {
            std::ostringstream why;
            why << "brightnessCurve has two points at " << curve[i].lux << " lx";
            return why.str();
        }
    }

    return std::nullopt;
}

// Reads a top-level number field into the field, when the configuration has a valid one, after
// reporting why it is refused when it has one that is not.
template <typename T>
void read_field(const ConfigValue& configuration, const DeviceSettings::Rejected& rejected, const char* name,
                const Rule& rule, T& field) {
    const auto& value = configuration.get(name);
    if (value.is_missing()) {
        return;
    }

    if (const auto why = check_number(value, rule)) {
        if (rejected) {
            std::ostringstream message;
            message << name << " " << *why << "; taking the default " << field;
            rejected(message.str());
        }
        return;
    }

    field = (T)value.as_number();
}

}  // namespace

DeviceSettings DeviceSettings::parse(const ConfigValue& configuration, const Rejected& rejected) {
    DeviceSettings settings;

    const auto reject = [&rejected](const std::string& message) {
        if (rejected) {
            rejected(message);
        }
    };

    const auto& layout = configuration.get("layout");
    if (!layout.is_missing()) {
        Layout parsed;
        if (const auto why = read_layout(layout, parsed)) {
            reject(*why + "; taking the default layout, one 8x8 panel");
        } else {
            settings.layout = parsed;
        }
    }

    const auto& lux_sensor = configuration.get("luxSensor");
    if (!lux_sensor.is_missing()) {
        if (const auto why = check_bool(lux_sensor)) {
            reject("luxSensor " + *why + "; taking the default true");
        } else {
            settings.lux_sensor = lux_sensor.as_bool();
        }
    }

    const auto& curve = configuration.get("brightnessCurve");
    if (!curve.is_missing()) {
        std::vector<CurvePoint> parsed;
        if (const auto why = read_curve(curve, parsed)) {
            reject(*why + "; taking the default curve, " + describe_curve(settings.brightness_curve));
        } else {
            settings.brightness_curve = parsed;
        }
    }

    read_field(configuration, rejected, "brightnessSmoothingSeconds", SMOOTHING_RULE,
               settings.brightness_smoothing_seconds);
    read_field(configuration, rejected, "fixedBrightness", FIXED_BRIGHTNESS_RULE, settings.fixed_brightness);
    read_field(configuration, rejected, "currentBudgetMa", CURRENT_BUDGET_RULE, settings.current_budget_ma);

    return settings;
}
