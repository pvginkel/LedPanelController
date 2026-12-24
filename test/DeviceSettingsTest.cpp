// DeviceSettings: the app's fields of the device configuration, each with its default and range, and
// the layout and the curve taken whole or not at all (docs/design.md, "The configuration").

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "config/DeviceSettings.h"

namespace {

using V = ConfigValue;

// What parse makes of a device configuration.
struct Parsed {
    DeviceSettings settings;
    std::vector<std::string> rejected;
};

Parsed parse(const ConfigValue& configuration) {
    Parsed parsed;

    parsed.settings = DeviceSettings::parse(
        configuration, [&parsed](const std::string& message) { parsed.rejected.push_back(message); });

    return parsed;
}

ConfigValue panel(int column, int row, int rotation = 0, bool serpentine = false) {
    return V::object({
        {"column", V::number(column)},
        {"row", V::number(row)},
        {"rotation", V::number(rotation)},
        {"serpentine", V::boolean(serpentine)},
    });
}

ConfigValue point(double lux, double factor) {
    return V::object({{"lux", V::number(lux)}, {"factor", V::number(factor)}});
}

// A configuration with the layout given, the rest absent.
ConfigValue with_layout(const ConfigValue& layout) { return V::object({{"layout", layout}}); }

// A configuration with the curve given, the rest absent.
ConfigValue with_curve(const ConfigValue& curve) { return V::object({{"brightnessCurve", curve}}); }

const std::vector<CurvePoint> DEFAULT_CURVE = {{1, 0.15}, {100, 0.35}, {1000, 0.6}};

void expect_defaults(const DeviceSettings& settings) {
    EXPECT_EQ(settings.layout, Layout{});
    EXPECT_TRUE(settings.lux_sensor);
    EXPECT_EQ(settings.brightness_curve, DEFAULT_CURVE);
    EXPECT_DOUBLE_EQ(settings.brightness_smoothing_seconds, 10);
    EXPECT_DOUBLE_EQ(settings.fixed_brightness, 0.4);
    EXPECT_EQ(settings.current_budget_ma, 600);
    EXPECT_EQ(settings.easter_eggs, EggSettings{});
}

// The 2x2 layout of LayoutTest's A2x2ChainThatComesBack, as the configuration has it.
ConfigValue two_by_two() {
    return V::object({
        {"panelWidth", V::number(8)},
        {"panelHeight", V::number(8)},
        {"panelsAcross", V::number(2)},
        {"panelsDown", V::number(2)},
        {"panels", V::array({panel(0, 0), panel(1, 0), panel(1, 1, 180), panel(0, 1, 180)})},
    });
}

// The rejection of a layout, which always ends the same.
std::string layout_refused(const std::string& why) { return why + "; taking the default layout, one 8x8 panel"; }

// A configuration with the easter eggs given, the rest absent.
ConfigValue with_eggs(const ConfigValue& eggs) { return V::object({{"easterEggs", eggs}}); }

ConfigValue strings(const std::vector<std::string>& values) {
    std::vector<ConfigValue> items;
    for (const auto& value : values) {
        items.push_back(V::string(value));
    }
    return V::array(items);
}

std::string curve_refused(const std::string& why) {
    return why + "; taking the default curve, 1 lx 0.15, 100 lx 0.35, 1000 lx 0.6";
}

TEST(DeviceSettingsTest, MissingFieldsTakeTheirDefaults) {
    const auto parsed = parse(V::object({}));

    expect_defaults(parsed.settings);
    EXPECT_TRUE(parsed.rejected.empty());
}

TEST(DeviceSettingsTest, TheBaseClassesFieldsAreNoneOfItsBusiness) {
    const auto parsed = parse(V::object({
        {"deviceName", V::string("Bench panel")},
        {"deviceEntityId", V::string("bench_panel")},
        {"enableOTA", V::boolean(true)},
    }));

    expect_defaults(parsed.settings);
    EXPECT_TRUE(parsed.rejected.empty());
}

TEST(DeviceSettingsTest, ValidFieldsAreTaken) {
    const auto parsed = parse(V::object({
        {"layout", two_by_two()},
        {"luxSensor", V::boolean(false)},
        {"brightnessCurve", V::array({point(5, 0.1), point(500, 0.5)})},
        {"brightnessSmoothingSeconds", V::number(2.5)},
        {"fixedBrightness", V::number(0.25)},
        {"currentBudgetMa", V::number(800)},
    }));

    const auto& settings = parsed.settings;

    EXPECT_EQ(settings.layout.panels_across, 2);
    EXPECT_EQ(settings.layout.panels_down, 2);
    ASSERT_EQ(settings.layout.panels.size(), 4u);
    EXPECT_EQ(settings.layout.panels[2], (PanelPlacement{1, 1, 180, false}));
    EXPECT_FALSE(settings.lux_sensor);
    EXPECT_EQ(settings.brightness_curve, (std::vector<CurvePoint>{{5, 0.1}, {500, 0.5}}));
    EXPECT_DOUBLE_EQ(settings.brightness_smoothing_seconds, 2.5);
    EXPECT_DOUBLE_EQ(settings.fixed_brightness, 0.25);
    EXPECT_EQ(settings.current_budget_ma, 800);
    EXPECT_TRUE(parsed.rejected.empty());
}

TEST(DeviceSettingsTest, TheEndsOfTheRangesAreTaken) {
    auto parsed = parse(V::object({
        {"brightnessSmoothingSeconds", V::number(0)},
        {"fixedBrightness", V::number(0)},
        {"currentBudgetMa", V::number(100)},
    }));

    EXPECT_DOUBLE_EQ(parsed.settings.brightness_smoothing_seconds, 0);
    EXPECT_DOUBLE_EQ(parsed.settings.fixed_brightness, 0);
    EXPECT_EQ(parsed.settings.current_budget_ma, 100);
    EXPECT_TRUE(parsed.rejected.empty());

    parsed = parse(V::object({
        {"brightnessSmoothingSeconds", V::number(300)},
        {"fixedBrightness", V::number(1)},
        {"currentBudgetMa", V::number(10000)},
    }));

    EXPECT_DOUBLE_EQ(parsed.settings.brightness_smoothing_seconds, 300);
    EXPECT_DOUBLE_EQ(parsed.settings.fixed_brightness, 1);
    EXPECT_EQ(parsed.settings.current_budget_ma, 10000);
    EXPECT_TRUE(parsed.rejected.empty());
}

TEST(DeviceSettingsTest, NullIsMissing) {
    const auto parsed = parse(V::object({{"layout", V::missing()}, {"currentBudgetMa", V::missing()}}));

    expect_defaults(parsed.settings);
    EXPECT_TRUE(parsed.rejected.empty());
}

TEST(DeviceSettingsTest, FieldsOfTheWrongTypeTakeTheirDefaults) {
    const auto parsed = parse(V::object({
        {"layout", V::number(1)},
        {"luxSensor", V::number(1)},
        {"brightnessCurve", V::object({})},
        {"brightnessSmoothingSeconds", V::other()},
        {"fixedBrightness", V::boolean(true)},
        {"currentBudgetMa", V::other()},
    }));

    expect_defaults(parsed.settings);
    EXPECT_EQ(parsed.rejected, (std::vector<std::string>{
                                   layout_refused("layout is not an object"),
                                   "luxSensor is not true or false; taking the default true",
                                   curve_refused("brightnessCurve is not an array"),
                                   "brightnessSmoothingSeconds is not a number; taking the default 10",
                                   "fixedBrightness is not a number; taking the default 0.4",
                                   "currentBudgetMa is not a number; taking the default 600",
                               }));
}

TEST(DeviceSettingsTest, FieldsOutOfTheirRangeTakeTheirDefaults) {
    const auto parsed = parse(V::object({
        {"brightnessSmoothingSeconds", V::number(301)},
        {"fixedBrightness", V::number(-0.1)},
        {"currentBudgetMa", V::number(99)},
    }));

    expect_defaults(parsed.settings);
    EXPECT_EQ(parsed.rejected,
              (std::vector<std::string>{
                  "brightnessSmoothingSeconds is 301, out of its range 0 to 300; taking the default 10",
                  "fixedBrightness is -0.1, out of its range 0 to 1; taking the default 0.4",
                  "currentBudgetMa is 99, out of its range 100 to 10000; taking the default 600",
              }));
}

TEST(DeviceSettingsTest, AFractionalBudgetTakesItsDefault) {
    const auto parsed = parse(V::object({{"currentBudgetMa", V::number(600.5)}}));

    EXPECT_EQ(parsed.settings.current_budget_ma, 600);
    EXPECT_EQ(parsed.rejected,
              (std::vector<std::string>{"currentBudgetMa is 600.5, not an integer; taking the default 600"}));
}

TEST(DeviceSettingsTest, ARefusedFieldLeavesTheOthersAlone) {
    const auto parsed = parse(V::object({
        {"layout", two_by_two()},
        {"fixedBrightness", V::number(2)},
        {"currentBudgetMa", V::number(1000)},
    }));

    EXPECT_EQ(parsed.settings.layout.pixel_count(), 256);
    EXPECT_DOUBLE_EQ(parsed.settings.fixed_brightness, 0.4);
    EXPECT_EQ(parsed.settings.current_budget_ma, 1000);
    EXPECT_EQ(parsed.rejected.size(), 1u);
}

TEST(DeviceSettingsTest, ALayoutsMissingFieldsTakeTheirDefaults) {
    // A 16x8 panel alone, its placement all defaults.
    const auto parsed = parse(with_layout(V::object({
        {"panelWidth", V::number(16)},
        {"panels", V::array({V::object({})})},
    })));

    EXPECT_EQ(parsed.settings.layout.width(), 16);
    EXPECT_EQ(parsed.settings.layout.height(), 8);
    EXPECT_EQ(parsed.settings.layout.panels, (std::vector<PanelPlacement>{{0, 0, 0, false}}));
    EXPECT_TRUE(parsed.rejected.empty());
}

TEST(DeviceSettingsTest, ARefusedLayoutFieldRefusesTheWholeLayout) {
    struct Case {
        const char* name;
        ConfigValue value;
        const char* why;
    };

    const Case cases[] = {
        {"panelWidth", V::number(65), "layout.panelWidth is 65, out of its range 1 to 64"},
        {"panelWidth", V::number(0), "layout.panelWidth is 0, out of its range 1 to 64"},
        {"panelHeight", V::number(7.5), "layout.panelHeight is 7.5, not an integer"},
        {"panelsAcross", V::number(0), "layout.panelsAcross is 0, out of its range 1 to 480"},
        {"panelsDown", V::other(), "layout.panelsDown is not a number"},
        {"panels", V::object({}), "layout.panels is not an array"},
    };

    for (const auto& c : cases) {
        // The rest of the 2x2 layout is valid, and none of it is taken.
        auto layout = V::object({{c.name, c.value}});
        for (const auto* name : {"panelWidth", "panelHeight", "panelsAcross", "panelsDown", "panels"}) {
            if (layout.get(name).is_missing()) {
                layout.add(name, two_by_two().get(name));
            }
        }

        const auto parsed = parse(with_layout(layout));

        EXPECT_EQ(parsed.settings.layout, Layout{}) << c.why;
        EXPECT_EQ(parsed.rejected, (std::vector<std::string>{layout_refused(c.why)}));
    }
}

TEST(DeviceSettingsTest, ARefusedPanelRefusesTheWholeLayout) {
    struct Case {
        ConfigValue panel;
        const char* why;
    };

    const Case cases[] = {
        {V::number(0), "layout.panels[1] is not an object"},
        {V::object({{"column", V::number(-1)}}), "layout.panels[1].column is -1, out of its range 0 to 479"},
        {V::object({{"row", V::number(0.5)}}), "layout.panels[1].row is 0.5, not an integer"},
        {V::object({{"rotation", V::number(45)}}), "layout.panels[1].rotation is 45, not 0, 90, 180 or 270"},
        {V::object({{"rotation", V::number(360)}}), "layout.panels[1].rotation is 360, out of its range 0 to 270"},
        {V::object({{"rotation", V::number(-90)}}), "layout.panels[1].rotation is -90, out of its range 0 to 270"},
        {V::object({{"serpentine", V::number(1)}}), "layout.panels[1].serpentine is not true or false"},
    };

    for (const auto& c : cases) {
        const auto parsed = parse(with_layout(V::object({
            {"panelsAcross", V::number(2)},
            {"panels", V::array({panel(0, 0), c.panel})},
        })));

        EXPECT_EQ(parsed.settings.layout, Layout{}) << c.why;
        EXPECT_EQ(parsed.rejected, (std::vector<std::string>{layout_refused(c.why)}));
    }
}

TEST(DeviceSettingsTest, AnInvalidLayoutFallsBackToOnePanel) {
    struct Case {
        ConfigValue layout;
        const char* why;
    };

    const Case cases[] = {
        // Two across, one panel.
        {V::object({{"panelsAcross", V::number(2)}}), "layout has 1 panel, where 2 across by 1 down need 2"},
        // An empty chain.
        {V::object({{"panels", V::array({})}}), "layout has 0 panels, where 1 across by 1 down need 1"},
        // Two panels in one cell, so one cell has none.
        {V::object({{"panelsAcross", V::number(2)}, {"panels", V::array({panel(0, 0), panel(0, 0)})}}),
         "layout places panel 1 at column 0, row 0, where an earlier panel is"},
        // A panel outside the grid.
        {V::object({{"panelsAcross", V::number(2)}, {"panels", V::array({panel(0, 0), panel(2, 0)})}}),
         "layout places panel 1 at column 2, row 0, outside 2 across by 1 down"},
        // A non-square panel turned a quarter.
        {V::object({{"panelHeight", V::number(16)}, {"panels", V::array({panel(0, 0, 90)})}}),
         "layout turns panel 0 by 90 degrees, which only a square panel takes, not 8x16"},
        // Eight 8x8 panels: 512 pixels.
        {V::object({{"panelsDown", V::number(8)},
                    {"panels", V::array({panel(0, 0), panel(0, 1), panel(0, 2), panel(0, 3), panel(0, 4), panel(0, 5),
                                         panel(0, 6), panel(0, 7)})}}),
         "layout makes a screen of 8x64, 512 pixels, over the 480 a screen payload fits"},
    };

    for (const auto& c : cases) {
        const auto parsed = parse(with_layout(c.layout));

        EXPECT_EQ(parsed.settings.layout, Layout{}) << c.why;
        EXPECT_EQ(parsed.rejected, (std::vector<std::string>{layout_refused(c.why)}));
    }
}

TEST(DeviceSettingsTest, TheCurveIsSortedByLux) {
    const auto parsed = parse(with_curve(V::array({point(1000, 0.6), point(0.5, 0.05), point(50, 0.3)})));

    EXPECT_EQ(parsed.settings.brightness_curve, (std::vector<CurvePoint>{{0.5, 0.05}, {50, 0.3}, {1000, 0.6}}));
    EXPECT_TRUE(parsed.rejected.empty());
}

TEST(DeviceSettingsTest, ACurveOfOnePointIsTaken) {
    const auto parsed = parse(with_curve(V::array({point(10, 0.2)})));

    EXPECT_EQ(parsed.settings.brightness_curve, (std::vector<CurvePoint>{{10, 0.2}}));
    EXPECT_TRUE(parsed.rejected.empty());
}

TEST(DeviceSettingsTest, AnInvalidCurveFallsBackWhole) {
    struct Case {
        ConfigValue curve;
        const char* why;
    };

    const Case cases[] = {
        {V::array({}), "brightnessCurve has no points"},
        {V::array({point(1, 0.1), V::number(3)}), "brightnessCurve[1] is not an object"},
        {V::array({point(1, 0.1), point(0, 0.2)}), "brightnessCurve[1].lux is 0, not above 0"},
        {V::array({point(-5, 0.2)}), "brightnessCurve[0].lux is -5, not above 0"},
        {V::array({point(1, 1.5)}), "brightnessCurve[0].factor is 1.5, out of its range 0 to 1"},
        {V::array({V::object({{"factor", V::number(0.2)}})}), "brightnessCurve[0].lux is missing"},
        {V::array({V::object({{"lux", V::number(2)}})}), "brightnessCurve[0].factor is missing"},
        {V::array({V::object({{"lux", V::other()}, {"factor", V::number(0.2)}})}),
         "brightnessCurve[0].lux is not a number"},
        {V::array({point(100, 0.1), point(10, 0.2), point(100, 0.3)}), "brightnessCurve has two points at 100 lx"},
    };

    for (const auto& c : cases) {
        const auto parsed = parse(with_curve(c.curve));

        EXPECT_EQ(parsed.settings.brightness_curve, DEFAULT_CURVE) << c.why;
        EXPECT_EQ(parsed.rejected, (std::vector<std::string>{curve_refused(c.why)}));
    }
}

TEST(DeviceSettingsTest, TheEasterEggsAreOffByDefault) {
    const auto& eggs = parse(V::object({})).settings.easter_eggs;

    EXPECT_FALSE(eggs.enabled);
    EXPECT_DOUBLE_EQ(eggs.duration_seconds, 30);
    EXPECT_DOUBLE_EQ(eggs.interval_start_minutes, 20);
    EXPECT_DOUBLE_EQ(eggs.interval_end_minutes, 30);
    EXPECT_TRUE(eggs.sets.empty());
}

TEST(DeviceSettingsTest, ValidEasterEggsAreTaken) {
    const auto parsed = parse(with_eggs(V::object({
        {"enabled", V::boolean(true)},
        {"durationSeconds", V::number(12.5)},
        {"intervalStartMinutes", V::number(1.5)},
        {"intervalEndMinutes", V::number(2.25)},
        {"sets", strings({"christmas"})},
    })));

    const auto& eggs = parsed.settings.easter_eggs;

    EXPECT_TRUE(eggs.enabled);
    EXPECT_DOUBLE_EQ(eggs.duration_seconds, 12.5);
    EXPECT_DOUBLE_EQ(eggs.interval_start_minutes, 1.5);
    EXPECT_DOUBLE_EQ(eggs.interval_end_minutes, 2.25);
    EXPECT_EQ(eggs.sets, (std::vector<std::string>{"christmas"}));
    EXPECT_TRUE(parsed.rejected.empty());
}

TEST(DeviceSettingsTest, EverySetIsKnown) {
    const auto parsed = parse(with_eggs(V::object({{"sets", strings({"winter", "stories", "christmas"})}})));

    EXPECT_EQ(parsed.settings.easter_eggs.sets, (std::vector<std::string>{"winter", "stories", "christmas"}));
    EXPECT_TRUE(parsed.rejected.empty());
}

TEST(DeviceSettingsTest, AnEmptyEasterEggsTakesTheDefaults) {
    const auto parsed = parse(with_eggs(V::object({})));

    EXPECT_EQ(parsed.settings.easter_eggs, EggSettings{});
    EXPECT_TRUE(parsed.rejected.empty());
}

TEST(DeviceSettingsTest, TheEndsOfTheEasterEggsRangesAreTaken) {
    auto parsed = parse(with_eggs(V::object({
        {"durationSeconds", V::number(1)},
        {"intervalStartMinutes", V::number(1)},
        {"intervalEndMinutes", V::number(1)},
    })));

    EXPECT_DOUBLE_EQ(parsed.settings.easter_eggs.duration_seconds, 1);
    EXPECT_DOUBLE_EQ(parsed.settings.easter_eggs.interval_start_minutes, 1);
    EXPECT_DOUBLE_EQ(parsed.settings.easter_eggs.interval_end_minutes, 1);
    EXPECT_TRUE(parsed.rejected.empty());

    parsed = parse(with_eggs(V::object({
        {"durationSeconds", V::number(3600)},
        {"intervalStartMinutes", V::number(1440)},
        {"intervalEndMinutes", V::number(1440)},
    })));

    EXPECT_DOUBLE_EQ(parsed.settings.easter_eggs.duration_seconds, 3600);
    EXPECT_DOUBLE_EQ(parsed.settings.easter_eggs.interval_start_minutes, 1440);
    EXPECT_DOUBLE_EQ(parsed.settings.easter_eggs.interval_end_minutes, 1440);
    EXPECT_TRUE(parsed.rejected.empty());
}

TEST(DeviceSettingsTest, EasterEggsThatIsNotAnObjectTakesTheDefaults) {
    const auto parsed = parse(with_eggs(V::array({V::boolean(true)})));

    EXPECT_EQ(parsed.settings.easter_eggs, EggSettings{});
    EXPECT_EQ(parsed.rejected,
              (std::vector<std::string>{"easterEggs is not an object; taking the defaults, which leave the eggs off"}));
}

TEST(DeviceSettingsTest, EasterEggsFieldsOfTheWrongTypeTakeTheirDefaults) {
    const auto parsed = parse(with_eggs(V::object({
        {"enabled", V::string("true")},
        {"durationSeconds", V::string("30")},
        {"intervalStartMinutes", V::boolean(true)},
        {"intervalEndMinutes", V::other()},
        {"sets", V::string("christmas")},
    })));

    EXPECT_EQ(parsed.settings.easter_eggs, EggSettings{});
    EXPECT_EQ(parsed.rejected, (std::vector<std::string>{
                                   "easterEggs.enabled is not true or false; taking the default false",
                                   "easterEggs.durationSeconds is not a number; taking the default 30",
                                   "easterEggs.intervalStartMinutes is not a number; taking the default 20",
                                   "easterEggs.intervalEndMinutes is not a number; taking the default 30",
                                   "easterEggs.sets is not an array; taking the default, no sets",
                               }));
}

TEST(DeviceSettingsTest, EasterEggsFieldsOutOfTheirRangeTakeTheirDefaults) {
    struct Case {
        const char* name;
        double value;
        const char* why;
    };

    const Case cases[] = {
        {"durationSeconds", 0.5,
         "easterEggs.durationSeconds is 0.5, out of its range 1 to 3600; taking the default 30"},
        {"durationSeconds", 3601,
         "easterEggs.durationSeconds is 3601, out of its range 1 to 3600; taking the default 30"},
        {"intervalStartMinutes", 0,
         "easterEggs.intervalStartMinutes is 0, out of its range 1 to 1440; taking the default 20"},
        {"intervalEndMinutes", 1441,
         "easterEggs.intervalEndMinutes is 1441, out of its range 1 to 1440; taking the default 30"},
    };

    for (const auto& c : cases) {
        // Enabled, which stays, as a refused field leaves the others alone.
        const auto parsed = parse(with_eggs(V::object({{"enabled", V::boolean(true)}, {c.name, V::number(c.value)}})));

        EXPECT_TRUE(parsed.settings.easter_eggs.enabled) << c.why;
        EXPECT_DOUBLE_EQ(parsed.settings.easter_eggs.duration_seconds, 30) << c.why;
        EXPECT_DOUBLE_EQ(parsed.settings.easter_eggs.interval_start_minutes, 20) << c.why;
        EXPECT_DOUBLE_EQ(parsed.settings.easter_eggs.interval_end_minutes, 30) << c.why;
        EXPECT_EQ(parsed.rejected, (std::vector<std::string>{c.why}));
    }
}

TEST(DeviceSettingsTest, AnIntervalThatEndsBeforeItStartsTakesBothDefaults) {
    const auto parsed = parse(with_eggs(V::object({
        {"durationSeconds", V::number(10)},
        {"intervalStartMinutes", V::number(15)},
        {"intervalEndMinutes", V::number(10)},
    })));

    EXPECT_DOUBLE_EQ(parsed.settings.easter_eggs.duration_seconds, 10);
    EXPECT_DOUBLE_EQ(parsed.settings.easter_eggs.interval_start_minutes, 20);
    EXPECT_DOUBLE_EQ(parsed.settings.easter_eggs.interval_end_minutes, 30);
    EXPECT_EQ(parsed.rejected,
              (std::vector<std::string>{"easterEggs.intervalEndMinutes is 10, below intervalStartMinutes 15; taking "
                                        "the defaults 20 and 30"}));
}

TEST(DeviceSettingsTest, AnIntervalThatStartsWhereItEndsIsTaken) {
    const auto parsed = parse(with_eggs(V::object({
        {"intervalStartMinutes", V::number(45.5)},
        {"intervalEndMinutes", V::number(45.5)},
    })));

    EXPECT_DOUBLE_EQ(parsed.settings.easter_eggs.interval_start_minutes, 45.5);
    EXPECT_DOUBLE_EQ(parsed.settings.easter_eggs.interval_end_minutes, 45.5);
    EXPECT_TRUE(parsed.rejected.empty());
}

TEST(DeviceSettingsTest, TheIntervalsEndsArePairedWithTheOthersDefault) {
    // A start alone, past the default end: the pair is refused.
    auto parsed = parse(with_eggs(V::object({{"intervalStartMinutes", V::number(40)}})));

    EXPECT_DOUBLE_EQ(parsed.settings.easter_eggs.interval_start_minutes, 20);
    EXPECT_DOUBLE_EQ(parsed.settings.easter_eggs.interval_end_minutes, 30);
    EXPECT_EQ(parsed.rejected,
              (std::vector<std::string>{"easterEggs.intervalEndMinutes is 30, below intervalStartMinutes 40; taking "
                                        "the defaults 20 and 30"}));

    // An end alone, after the default start: taken.
    parsed = parse(with_eggs(V::object({{"intervalEndMinutes", V::number(60)}})));

    EXPECT_DOUBLE_EQ(parsed.settings.easter_eggs.interval_start_minutes, 20);
    EXPECT_DOUBLE_EQ(parsed.settings.easter_eggs.interval_end_minutes, 60);
    EXPECT_TRUE(parsed.rejected.empty());

    // A refused end takes its default, which is then below the start.
    parsed = parse(with_eggs(V::object({
        {"intervalStartMinutes", V::number(40)},
        {"intervalEndMinutes", V::number(2000)},
    })));

    EXPECT_DOUBLE_EQ(parsed.settings.easter_eggs.interval_start_minutes, 20);
    EXPECT_DOUBLE_EQ(parsed.settings.easter_eggs.interval_end_minutes, 30);
    EXPECT_EQ(parsed.rejected,
              (std::vector<std::string>{
                  "easterEggs.intervalEndMinutes is 2000, out of its range 1 to 1440; taking the default 30",
                  "easterEggs.intervalEndMinutes is 30, below intervalStartMinutes 40; taking the defaults 20 and 30",
              }));
}

TEST(DeviceSettingsTest, ASetThatIsNotAStringOrNotKnownIsSkipped) {
    const auto parsed = parse(with_eggs(V::object({
        {"enabled", V::boolean(true)},
        {"sets",
         V::array({V::string("easter"), V::number(1), V::string("christmas"), V::missing(), V::string("Christmas")})},
    })));

    EXPECT_TRUE(parsed.settings.easter_eggs.enabled);
    EXPECT_EQ(parsed.settings.easter_eggs.sets, (std::vector<std::string>{"christmas"}));
    EXPECT_EQ(parsed.rejected, (std::vector<std::string>{
                                   "easterEggs.sets[0] is \"easter\", not a known set; skipping it",
                                   "easterEggs.sets[1] is not a string; skipping it",
                                   "easterEggs.sets[3] is not a string; skipping it",
                                   "easterEggs.sets[4] is \"Christmas\", not a known set; skipping it",
                               }));
}

TEST(DeviceSettingsTest, ASetNamedTwiceIsTakenOnce) {
    const auto parsed = parse(with_eggs(V::object({{"sets", strings({"christmas", "christmas"})}})));

    EXPECT_EQ(parsed.settings.easter_eggs.sets, (std::vector<std::string>{"christmas"}));
    EXPECT_EQ(parsed.rejected, (std::vector<std::string>{"easterEggs.sets[1] is \"christmas\" again; skipping it"}));
}

TEST(DeviceSettingsTest, EmptySetsAreTaken) {
    const auto parsed = parse(with_eggs(V::object({{"enabled", V::boolean(true)}, {"sets", V::array({})}})));

    EXPECT_TRUE(parsed.settings.easter_eggs.enabled);
    EXPECT_TRUE(parsed.settings.easter_eggs.sets.empty());
    EXPECT_TRUE(parsed.rejected.empty());
}

TEST(DeviceSettingsTest, TheEasterEggsDescribeThemselvesWithTheConfigurationsNames) {
    EXPECT_EQ(describe_eggs(EggSettings{}),
              "enabled false, durationSeconds 30, intervalStartMinutes 20, intervalEndMinutes 30, sets none");
    EXPECT_EQ(describe_eggs(EggSettings{true, 12.5, 1.5, 2, {"christmas"}}),
              "enabled true, durationSeconds 12.5, intervalStartMinutes 1.5, intervalEndMinutes 2, sets christmas");
}

}  // namespace
