// The screen payload: its size against the layout's, and its pixels' hex digits
// (docs/design.md, "The screen topic").

#include <gtest/gtest.h>

#include <string>

#include "display/Screen.h"

namespace {

ScreenFields fields(double width, double height, const std::string& pixels) { return {width, height, pixels}; }

TEST(ScreenTest, APayloadOfTheLayoutsSizeIsTaken) {
    const auto parsed = parse_screen(fields(2, 1, "1FBD59FF1fbd5966"), 2, 1);

    ASSERT_TRUE(parsed.screen.has_value()) << parsed.refusal;
    EXPECT_EQ(parsed.screen->width, 2);
    EXPECT_EQ(parsed.screen->height, 1);
    EXPECT_EQ(parsed.screen->pixels, (std::vector<Rgba>{{0x1f, 0xbd, 0x59, 0xff}, {0x1f, 0xbd, 0x59, 0x66}}));
}

TEST(ScreenTest, PixelsRunRowByRowFromTheTopLeft) {
    const auto parsed = parse_screen(fields(2, 2, "01000000020000000300000004000000"), 2, 2);

    ASSERT_TRUE(parsed.screen.has_value()) << parsed.refusal;
    EXPECT_EQ(parsed.screen->pixels[0].r, 1);
    EXPECT_EQ(parsed.screen->pixels[1].r, 2);
    EXPECT_EQ(parsed.screen->pixels[2].r, 3);
    EXPECT_EQ(parsed.screen->pixels[3].r, 4);
}

TEST(ScreenTest, AnotherSizeIsIgnored) {
    const auto parsed = parse_screen(fields(16, 8, std::string(16 * 8 * 8, '0')), 8, 8);

    EXPECT_FALSE(parsed.screen.has_value());
    EXPECT_EQ(parsed.refusal, "it is 16x8, where the layout's screen is 8x8");
}

TEST(ScreenTest, AFractionalSizeIsIgnored) {
    const auto parsed = parse_screen(fields(8.5, 8, std::string(8 * 8 * 8, '0')), 8, 8);

    EXPECT_EQ(parsed.refusal, "it is 8.5x8, where the layout's screen is 8x8");
}

TEST(ScreenTest, MissingFieldsAreIgnored) {
    EXPECT_EQ(parse_screen({std::nullopt, 8, "00"}, 8, 8).refusal, "width is missing or not a number");
    EXPECT_EQ(parse_screen({8, std::nullopt, "00"}, 8, 8).refusal, "height is missing or not a number");
    EXPECT_EQ(parse_screen({8, 8, std::nullopt}, 8, 8).refusal, "pixels is missing or not a string");
}

TEST(ScreenTest, TheWrongLengthIsIgnored) {
    EXPECT_EQ(parse_screen(fields(2, 1, "1FBD59FF1FBD59"), 2, 1).refusal,
              "pixels has 14 characters, where 2x1 needs 16 hex digits");
    EXPECT_EQ(parse_screen(fields(2, 1, ""), 2, 1).refusal, "pixels has 0 characters, where 2x1 needs 16 hex digits");
    EXPECT_EQ(parse_screen(fields(1, 1, "1FBD59FF00"), 1, 1).refusal,
              "pixels has 10 characters, where 1x1 needs 8 hex digits");
}

TEST(ScreenTest, ANonHexDigitIsIgnored) {
    EXPECT_EQ(parse_screen(fields(2, 1, "1FBD59FF1FBG5966"), 2, 1).refusal,
              "pixels has 'G' at character 11 (pixel 1), not a hex digit");
    EXPECT_EQ(parse_screen(fields(2, 1, "x1BD59FF1FBD5966"), 2, 1).refusal,
              "pixels has 'x' at character 0 (pixel 0), not a hex digit");
    EXPECT_EQ(parse_screen(fields(1, 1, "1FBD59F "), 1, 1).refusal,
              "pixels has ' ' at character 7 (pixel 0), not a hex digit");
    EXPECT_EQ(parse_screen(fields(1, 1, std::string("1FBD59F\n")), 1, 1).refusal,
              "pixels has the byte 10 at character 7 (pixel 0), not a hex digit");
}

TEST(ScreenTest, BlankIsEveryPixelOff) {
    const auto screen = Screen::blank(3, 2);

    EXPECT_EQ(screen.pixels.size(), 6u);
    EXPECT_EQ(screen.count_lit(), 0);
    for (const auto& pixel : screen.pixels) {
        EXPECT_EQ(pixel, (Rgba{0, 0, 0, 0}));
    }
}

TEST(ScreenTest, LitPixelsHaveAChannelAndABrightness) {
    const Screen screen{4, 1, {{255, 0, 0, 255}, {255, 0, 0, 0}, {0, 0, 0, 255}, {0, 0, 1, 1}}};

    EXPECT_EQ(screen.count_lit(), 2);
}

}  // namespace
