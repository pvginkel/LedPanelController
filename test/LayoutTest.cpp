// Layout: the panels' grid, its validation, and the LED of every screen pixel through the chain, for
// each rotation with and without serpentine rows (docs/design.md, "The layout").

#include <gtest/gtest.h>

#include <algorithm>
#include <numeric>
#include <utility>
#include <vector>

#include "display/Layout.h"

namespace {

Layout single(int rotation, bool serpentine) {
    Layout layout;
    layout.panels = {{0, 0, rotation, serpentine}};
    return layout;
}

// Where LED number led shows on the screen, as x, y.
std::pair<int, int> where(const Layout& layout, int led) {
    const auto leds = layout.map_pixels();
    const auto it = std::find(leds.begin(), leds.end(), led);
    EXPECT_NE(it, leds.end()) << "LED " << led << " shows no pixel";
    const auto pixel = (int)(it - leds.begin());
    return {pixel % layout.width(), pixel / layout.width()};
}

using Position = std::pair<int, int>;

// Every LED of the chain shows one pixel of the screen, and every pixel has one LED.
void expect_one_to_one(const Layout& layout) {
    auto leds = layout.map_pixels();
    ASSERT_EQ(leds.size(), (size_t)layout.pixel_count());

    std::sort(leds.begin(), leds.end());
    std::vector<uint16_t> expected(leds.size());
    std::iota(expected.begin(), expected.end(), 0);
    EXPECT_EQ(leds, expected);
}

TEST(LayoutTest, TheDefaultIsOne8x8Panel) {
    const Layout layout;

    EXPECT_EQ(layout.width(), 8);
    EXPECT_EQ(layout.height(), 8);
    EXPECT_EQ(layout.pixel_count(), 64);
    EXPECT_FALSE(layout.validate().has_value());
    EXPECT_EQ(layout.describe(), "8x8 panels, 1 across by 1 down: screen 8x8, 64 LEDs");
}

TEST(LayoutTest, Unturned) {
    const auto layout = single(0, false);
    expect_one_to_one(layout);

    // LED 0 is the top-left, and the rows run left to right.
    EXPECT_EQ(where(layout, 0), Position(0, 0));
    EXPECT_EQ(where(layout, 7), Position(7, 0));
    EXPECT_EQ(where(layout, 8), Position(0, 1));
    EXPECT_EQ(where(layout, 15), Position(7, 1));
    EXPECT_EQ(where(layout, 63), Position(7, 7));
}

TEST(LayoutTest, UnturnedSerpentine) {
    const auto layout = single(0, true);
    expect_one_to_one(layout);

    EXPECT_EQ(where(layout, 0), Position(0, 0));
    EXPECT_EQ(where(layout, 7), Position(7, 0));
    // The second row runs back, right to left, and the third left to right again.
    EXPECT_EQ(where(layout, 8), Position(7, 1));
    EXPECT_EQ(where(layout, 15), Position(0, 1));
    EXPECT_EQ(where(layout, 16), Position(0, 2));
    EXPECT_EQ(where(layout, 63), Position(0, 7));
}

TEST(LayoutTest, Turned90) {
    const auto layout = single(90, false);
    expect_one_to_one(layout);

    // Turned clockwise: LED 0 at the top-right, and the panel's rows run down the screen, from the
    // right-hand column to the left.
    EXPECT_EQ(where(layout, 0), Position(7, 0));
    EXPECT_EQ(where(layout, 1), Position(7, 1));
    EXPECT_EQ(where(layout, 7), Position(7, 7));
    EXPECT_EQ(where(layout, 8), Position(6, 0));
    EXPECT_EQ(where(layout, 63), Position(0, 7));
}

TEST(LayoutTest, Turned90Serpentine) {
    const auto layout = single(90, true);
    expect_one_to_one(layout);

    EXPECT_EQ(where(layout, 0), Position(7, 0));
    EXPECT_EQ(where(layout, 7), Position(7, 7));
    // The panel's second row comes back up the next column.
    EXPECT_EQ(where(layout, 8), Position(6, 7));
    EXPECT_EQ(where(layout, 15), Position(6, 0));
    EXPECT_EQ(where(layout, 16), Position(5, 0));
    EXPECT_EQ(where(layout, 63), Position(0, 0));
}

TEST(LayoutTest, Turned180) {
    const auto layout = single(180, false);
    expect_one_to_one(layout);

    // Upside down: LED 0 at the bottom-right, and the rows run right to left.
    EXPECT_EQ(where(layout, 0), Position(7, 7));
    EXPECT_EQ(where(layout, 7), Position(0, 7));
    EXPECT_EQ(where(layout, 8), Position(7, 6));
    EXPECT_EQ(where(layout, 63), Position(0, 0));
}

TEST(LayoutTest, Turned180Serpentine) {
    const auto layout = single(180, true);
    expect_one_to_one(layout);

    EXPECT_EQ(where(layout, 0), Position(7, 7));
    EXPECT_EQ(where(layout, 7), Position(0, 7));
    EXPECT_EQ(where(layout, 8), Position(0, 6));
    EXPECT_EQ(where(layout, 15), Position(7, 6));
    EXPECT_EQ(where(layout, 63), Position(7, 0));
}

TEST(LayoutTest, Turned270) {
    const auto layout = single(270, false);
    expect_one_to_one(layout);

    // Turned anticlockwise: LED 0 at the bottom-left, and the panel's rows run up the screen, from
    // the left-hand column to the right.
    EXPECT_EQ(where(layout, 0), Position(0, 7));
    EXPECT_EQ(where(layout, 1), Position(0, 6));
    EXPECT_EQ(where(layout, 7), Position(0, 0));
    EXPECT_EQ(where(layout, 8), Position(1, 7));
    EXPECT_EQ(where(layout, 63), Position(7, 0));
}

TEST(LayoutTest, Turned270Serpentine) {
    const auto layout = single(270, true);
    expect_one_to_one(layout);

    EXPECT_EQ(where(layout, 0), Position(0, 7));
    EXPECT_EQ(where(layout, 7), Position(0, 0));
    EXPECT_EQ(where(layout, 8), Position(1, 0));
    EXPECT_EQ(where(layout, 15), Position(1, 7));
    EXPECT_EQ(where(layout, 63), Position(7, 7));
}

TEST(LayoutTest, ANonSquarePanelTurns180) {
    Layout layout;
    layout.panel_width = 8;
    layout.panel_height = 4;
    layout.panels = {{0, 0, 180, true}};

    EXPECT_FALSE(layout.validate().has_value());
    expect_one_to_one(layout);

    EXPECT_EQ(where(layout, 0), Position(7, 3));
    EXPECT_EQ(where(layout, 8), Position(0, 2));
    EXPECT_EQ(where(layout, 31), Position(7, 0));
}

TEST(LayoutTest, A4x1ChainInOrder) {
    Layout layout;
    layout.panels_across = 4;
    layout.panels = {{0, 0, 0, true}, {1, 0, 0, true}, {2, 0, 0, true}, {3, 0, 0, true}};

    ASSERT_FALSE(layout.validate().has_value());
    EXPECT_EQ(layout.width(), 32);
    EXPECT_EQ(layout.height(), 8);
    expect_one_to_one(layout);

    // Each panel takes on where the one before it ends, and serpentine within itself.
    EXPECT_EQ(where(layout, 0), Position(0, 0));
    EXPECT_EQ(where(layout, 8), Position(7, 1));
    EXPECT_EQ(where(layout, 63), Position(0, 7));
    EXPECT_EQ(where(layout, 64), Position(8, 0));
    EXPECT_EQ(where(layout, 72), Position(15, 1));
    EXPECT_EQ(where(layout, 192), Position(24, 0));
    EXPECT_EQ(where(layout, 255), Position(24, 7));
}

TEST(LayoutTest, A4x1ChainFromTheRight) {
    Layout layout;
    layout.panels_across = 4;
    layout.panels = {{3, 0, 0, false}, {2, 0, 0, false}, {1, 0, 0, false}, {0, 0, 0, false}};

    ASSERT_FALSE(layout.validate().has_value());
    expect_one_to_one(layout);

    // The chain starts at the right-hand panel.
    EXPECT_EQ(where(layout, 0), Position(24, 0));
    EXPECT_EQ(where(layout, 63), Position(31, 7));
    EXPECT_EQ(where(layout, 64), Position(16, 0));
    EXPECT_EQ(where(layout, 255), Position(7, 7));
}

TEST(LayoutTest, A2x2ChainThatComesBack) {
    // The chain runs along the top, then back along the bottom with the panels upside down, as a
    // short wire between the second and the third panel lays them.
    Layout layout;
    layout.panels_across = 2;
    layout.panels_down = 2;
    layout.panels = {{0, 0, 0, false}, {1, 0, 0, false}, {1, 1, 180, false}, {0, 1, 180, false}};

    ASSERT_FALSE(layout.validate().has_value());
    EXPECT_EQ(layout.width(), 16);
    EXPECT_EQ(layout.height(), 16);
    expect_one_to_one(layout);

    EXPECT_EQ(where(layout, 0), Position(0, 0));
    EXPECT_EQ(where(layout, 64), Position(8, 0));
    EXPECT_EQ(where(layout, 127), Position(15, 7));
    EXPECT_EQ(where(layout, 128), Position(15, 15));
    EXPECT_EQ(where(layout, 135), Position(8, 15));
    EXPECT_EQ(where(layout, 192), Position(7, 15));
    EXPECT_EQ(where(layout, 255), Position(0, 8));
}

TEST(LayoutTest, A2x2ChainOfTurnedSerpentinePanels) {
    // Down the left column and up the right, each panel turned, which only square panels take.
    Layout layout;
    layout.panels_across = 2;
    layout.panels_down = 2;
    layout.panels = {{0, 0, 90, true}, {0, 1, 90, false}, {1, 1, 270, true}, {1, 0, 270, false}};

    ASSERT_FALSE(layout.validate().has_value());
    expect_one_to_one(layout);

    EXPECT_EQ(where(layout, 0), Position(7, 0));
    EXPECT_EQ(where(layout, 8), Position(6, 7));
    EXPECT_EQ(where(layout, 64), Position(7, 8));
    EXPECT_EQ(where(layout, 72), Position(6, 8));
    EXPECT_EQ(where(layout, 128), Position(8, 15));
    EXPECT_EQ(where(layout, 136), Position(9, 8));
    EXPECT_EQ(where(layout, 192), Position(8, 7));
    EXPECT_EQ(where(layout, 200), Position(9, 7));
}

TEST(LayoutTest, TooFewPanelsAreRefused) {
    Layout layout;
    layout.panels_across = 2;
    layout.panels_down = 2;
    layout.panels = {{0, 0, 0, false}, {1, 0, 0, false}, {0, 1, 0, false}};

    EXPECT_EQ(layout.validate(), "has 3 panels, where 2 across by 2 down need 4");
}

TEST(LayoutTest, TooManyPanelsAreRefused) {
    Layout layout;
    layout.panels = {{0, 0, 0, false}, {0, 0, 0, false}};

    EXPECT_EQ(layout.validate(), "has 2 panels, where 1 across by 1 down need 1");
}

TEST(LayoutTest, TwoPanelsInOneCellAreRefused) {
    Layout layout;
    layout.panels_across = 2;
    layout.panels = {{1, 0, 0, false}, {1, 0, 0, false}};

    EXPECT_EQ(layout.validate(), "places panel 1 at column 1, row 0, where an earlier panel is");
}

TEST(LayoutTest, APanelOutsideTheGridIsRefused) {
    Layout layout;
    layout.panels_across = 2;
    layout.panels = {{0, 0, 0, false}, {0, 1, 0, false}};

    EXPECT_EQ(layout.validate(), "places panel 1 at column 0, row 1, outside 2 across by 1 down");
}

TEST(LayoutTest, ATurnedPanelThatIsNotSquareIsRefused) {
    Layout layout;
    layout.panel_height = 4;
    layout.panels = {{0, 0, 270, false}};

    EXPECT_EQ(layout.validate(), "turns panel 0 by 270 degrees, which only a square panel takes, not 8x4");
}

TEST(LayoutTest, AScreenOverThePayloadsBoundIsRefused) {
    Layout layout;
    layout.panels_across = 8;
    layout.panels.clear();
    for (int column = 0; column < 8; column++) {
        layout.panels.push_back({column, 0, 0, false});
    }

    EXPECT_EQ(layout.validate(), "makes a screen of 64x8, 512 pixels, over the 480 a screen payload fits");

    // Smaller panels bring the same chain within it.
    layout.panel_width = 7;
    EXPECT_FALSE(layout.validate().has_value());
}

TEST(LayoutTest, TheBoundItselfIsTaken) {
    Layout layout;
    layout.panel_width = 60;

    EXPECT_FALSE(layout.validate().has_value());

    layout.panel_width = 61;
    EXPECT_EQ(layout.validate(), "makes a screen of 61x8, 488 pixels, over the 480 a screen payload fits");
}

}  // namespace
