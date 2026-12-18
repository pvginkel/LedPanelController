// The renderer: the brightness with its gamma, the current cap, and the pixels onto the chain
// (docs/design.md, "The brightness" and "The current cap").

#include <gtest/gtest.h>

#include <cmath>
#include <numeric>
#include <vector>

#include "display/Layout.h"
#include "display/Patterns.h"
#include "display/Renderer.h"

namespace {

// The chain in the screen's own order.
std::vector<uint16_t> identity(size_t count) {
    std::vector<uint16_t> leds(count);
    std::iota(leds.begin(), leds.end(), 0);
    return leds;
}

// Renders one pixel alone, with no cap to speak of, and returns its LED's channels.
std::vector<uint8_t> one(Rgba pixel, double factor) {
    std::vector<uint8_t> leds;
    render({pixel}, factor, 10000, identity(1), leds);
    return leds;
}

TEST(RendererTest, FullBrightnessAtFullFactorPassesTheChannels) {
    EXPECT_EQ(one({255, 128, 7, 255}, 1), (std::vector<uint8_t>{255, 128, 7}));
}

TEST(RendererTest, TheGammaIsOnTheBrightnessProduct) {
    // Half the factor: 0.5^2.2 = 0.2176 of the light, so it looks half as bright.
    EXPECT_EQ(one({255, 100, 0, 255}, 0.5), (std::vector<uint8_t>{55, 22, 0}));
    // Half the published brightness is the same as half the factor.
    EXPECT_EQ(one({255, 100, 0, 128}, 1), one({255, 100, 0, 255}, 128 / 255.0));
    // The two multiply before the power.
    EXPECT_EQ(one({255, 255, 255, 128}, 0.5)[0], (uint8_t)std::lround(255 * std::pow(128 / 255.0 * 0.5, GAMMA)));
}

TEST(RendererTest, TheChannelsKeepTheirRatios) {
    // The gamma is on the brightness, not each channel: a colour stays the colour it was published.
    const auto leds = one({200, 100, 50, 255}, 0.6);
    const auto scale = std::pow(0.6, GAMMA);

    EXPECT_EQ(leds, (std::vector<uint8_t>{(uint8_t)std::lround(200 * scale), (uint8_t)std::lround(100 * scale),
                                          (uint8_t)std::lround(50 * scale)}));
}

TEST(RendererTest, NoBrightnessOrNoFactorIsOff) {
    EXPECT_EQ(one({255, 255, 255, 0}, 1), (std::vector<uint8_t>{0, 0, 0}));
    EXPECT_EQ(one({255, 255, 255, 255}, 0), (std::vector<uint8_t>{0, 0, 0}));
}

TEST(RendererTest, ADimFactorRoundsAwayTheDimmestChannels) {
    // At the default curve's darkest, 0.15, a full channel is 4 and one under 33 is nothing.
    EXPECT_EQ(one({255, 33, 32, 255}, 0.15), (std::vector<uint8_t>{4, 1, 0}));
}

TEST(RendererTest, PixelsGoToTheirLeds) {
    Layout layout;
    layout.panels = {{0, 0, 180, false}};

    auto screen = Screen::blank(8, 8);
    screen.pixels[0] = {255, 0, 0, 255};
    screen.pixels[1] = {0, 255, 0, 255};

    std::vector<uint8_t> leds;
    render(screen.pixels, 1, 10000, layout.map_pixels(), leds);

    ASSERT_EQ(leds.size(), 64u * 3);
    // Upside down, the top-left pixel is the last LED and its neighbour the one before.
    EXPECT_EQ(std::vector<uint8_t>(leds.begin() + 63 * 3, leds.end()), (std::vector<uint8_t>{255, 0, 0}));
    EXPECT_EQ(std::vector<uint8_t>(leds.begin() + 62 * 3, leds.begin() + 63 * 3), (std::vector<uint8_t>{0, 255, 0}));
    EXPECT_EQ(std::accumulate(leds.begin(), leds.end(), 0), 510);
}

TEST(RendererTest, ABlankFrameDrawsTheIdleCurrent) {
    std::vector<uint8_t> leds;
    const auto stats = render(Screen::blank(8, 8).pixels, 1, 600, identity(64), leds);

    EXPECT_NEAR(stats.estimated_ma, 70.4, 1e-9);
    EXPECT_FALSE(stats.is_capped());
}

TEST(RendererTest, AFewLitPixelsKeepTheirFullBrightness) {
    // Four pixels at full white, at full factor: 4 × 24 mA and 70.4 mA idle, 166.4 mA of the 600.
    auto screen = Screen::blank(8, 8);
    for (int i = 0; i < 4; i++) {
        screen.pixels[i * 9] = {255, 255, 255, 255};
    }

    std::vector<uint8_t> leds;
    const auto stats = render(screen.pixels, 1, 600, identity(64), leds);

    EXPECT_NEAR(stats.estimated_ma, 166.4, 1e-9);
    EXPECT_FALSE(stats.is_capped());
    EXPECT_DOUBLE_EQ(stats.cap_scale, 1);
    EXPECT_NEAR(stats.capped_ma, 166.4, 1e-9);
    EXPECT_EQ(leds[0], 255);
    EXPECT_EQ(leds[9 * 3 + 1], 255);
}

TEST(RendererTest, AFullWhiteFrameIsCappedWithinTheBudget) {
    // 64 LEDs at full white: 1536 mA of channels and 70.4 mA idle.
    const auto screen = white_pattern(8, 8);

    std::vector<uint8_t> leds;
    const auto stats = render(screen.pixels, 1, 600, identity(64), leds);

    EXPECT_NEAR(stats.estimated_ma, 1606.4, 1e-9);
    EXPECT_TRUE(stats.is_capped());
    EXPECT_NEAR(stats.cap_scale, (600.0 - 70.4) / 1536, 1e-12);
    EXPECT_LE(stats.capped_ma, 600);
    // 255 × 0.3448 = 87.9, rounded down.
    for (const auto channel : leds) {
        EXPECT_EQ(channel, 87);
    }
}

TEST(RendererTest, TheCapActsAfterTheBrightness) {
    // At a factor of 0.4, full white is 255 × 0.133 = 34 a channel: 64 × 3 × 34 / 255 × 8 mA is
    // 204.8 mA, and 275.2 mA with the idle, within 600.
    const auto screen = white_pattern(8, 8);

    std::vector<uint8_t> leds;
    const auto stats = render(screen.pixels, 0.4, 600, identity(64), leds);

    EXPECT_EQ(leds[0], 34);
    EXPECT_NEAR(stats.estimated_ma, 70.4 + 64 * 3 * 34 / 255.0 * 8, 1e-9);
    EXPECT_FALSE(stats.is_capped());
}

TEST(RendererTest, TheCapScalesEveryChannelAlike) {
    // Half the frame full red, half dim blue: the cap keeps the frame's look, only darker.
    auto screen = Screen::blank(8, 8);
    for (int i = 0; i < 32; i++) {
        screen.pixels[i] = {255, 0, 0, 255};
        screen.pixels[32 + i] = {0, 0, 100, 255};
    }

    std::vector<uint8_t> leds;
    const auto stats = render(screen.pixels, 1, 300, identity(64), leds);

    ASSERT_TRUE(stats.is_capped());
    EXPECT_EQ(leds[0], (uint8_t)std::floor(255 * stats.cap_scale));
    EXPECT_EQ(leds[32 * 3 + 2], (uint8_t)std::floor(100 * stats.cap_scale));
    EXPECT_LE(stats.capped_ma, 300);
}

TEST(RendererTest, AChainWhoseIdleDrawPassesTheBudgetShowsNothing) {
    // 480 LEDs idle draw 528 mA, over a budget of 400.
    const auto screen = white_pattern(60, 8);

    std::vector<uint8_t> leds;
    const auto stats = render(screen.pixels, 1, 400, identity(480), leds);

    EXPECT_DOUBLE_EQ(stats.cap_scale, 0);
    EXPECT_NEAR(stats.capped_ma, 528, 1e-9);
    EXPECT_EQ(std::accumulate(leds.begin(), leds.end(), 0), 0);
}

TEST(PatternsTest, OrientationHasARedCornerAndFades) {
    const auto screen = orientation_pattern(8, 4);

    ASSERT_EQ(screen.pixels.size(), 32u);
    EXPECT_EQ(screen.pixels[0], (Rgba{255, 0, 0, 255}));

    // The top row green, fading to the right from 255 to 64.
    EXPECT_EQ(screen.pixels[1], (Rgba{0, 255, 0, 255}));
    EXPECT_EQ(screen.pixels[7], (Rgba{0, 64, 0, 255}));
    for (int x = 2; x < 8; x++) {
        EXPECT_LT(screen.pixels[x].g, screen.pixels[x - 1].g);
    }

    // The left column blue, fading downwards.
    EXPECT_EQ(screen.pixels[8], (Rgba{0, 0, 255, 255}));
    EXPECT_EQ(screen.pixels[24], (Rgba{0, 0, 64, 255}));
    EXPECT_LT(screen.pixels[24].b, screen.pixels[16].b);

    // And nothing else.
    EXPECT_EQ(screen.count_lit(), 8 + 3);
}

TEST(PatternsTest, OrientationOnAScreenOneHigh) {
    const auto screen = orientation_pattern(4, 1);

    EXPECT_EQ(screen.pixels[0], (Rgba{255, 0, 0, 255}));
    EXPECT_EQ(screen.pixels[3], (Rgba{0, 64, 0, 255}));
}

TEST(PatternsTest, OrientationOnTwoPixels) {
    const auto screen = orientation_pattern(2, 1);

    EXPECT_EQ(screen.pixels[1], (Rgba{0, 255, 0, 255}));
}

TEST(PatternsTest, WhiteIsFullWhiteAtFullBrightness) {
    const auto screen = white_pattern(16, 16);

    EXPECT_EQ(screen.count_lit(), 256);
    EXPECT_EQ(screen.pixels[255], (Rgba{255, 255, 255, 255}));
}

}  // namespace
