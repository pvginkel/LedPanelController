// An easter egg's frame on the layout's screen: centred on each axis the art fits, cropped from the
// top left on one it does not, and upright (docs/design.md, "The easter eggs").

#include <gtest/gtest.h>

#include <string>

#include "eggs/EggScreen.h"

namespace {

constexpr Rgba OFF = {0, 0, 0, 0};
constexpr Rgba RED = {255, 20, 24, 255};
constexpr Rgba WHITE = {255, 250, 240, 255};
constexpr Rgba YELLOW = {255, 190, 20, 255};

Rgba at(const Screen& screen, int x, int y) { return screen.pixels[(size_t)y * screen.width + x]; }

// Every pixel of the screen: the frame's from left, top on, as far as the screen goes, and off
// around it.
void expect_placed(const Animation& animation, int frame, int width, int height, int left, int top) {
    const auto screen = egg_screen(animation, frame, width, height);
    const auto& rows = animation.frames[frame];

    ASSERT_EQ(screen.width, width);
    ASSERT_EQ(screen.height, height);
    ASSERT_EQ(screen.pixels.size(), (size_t)width * height);

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            const auto ax = x - left;
            const auto ay = y - top;
            const auto in_art = ax >= 0 && ax < ART_SIZE && ay >= 0 && ay < ART_SIZE;
            const auto expected = in_art ? egg_pixel(rows[ay][ax]) : OFF;

            EXPECT_EQ(at(screen, x, y), expected) << animation.name << " frame " << frame + 1 << " on " << width << "x"
                                                  << height << " at " << x << ", " << y;
        }
    }
}

TEST(EggScreenTest, AnEightByEightScreenIsTheArt) {
    for (int frame = 0; frame < (int)BOOTY_SHAKE.frames.size(); frame++) {
        expect_placed(BOOTY_SHAKE, frame, 8, 8, 0, 0);
    }
    for (int frame = 0; frame < (int)SANTA_HEAD.frames.size(); frame++) {
        expect_placed(SANTA_HEAD, frame, 8, 8, 0, 0);
    }
}

TEST(EggScreenTest, TheArtsKeysAreTheirColours) {
    const auto screen = egg_screen(BOOTY_SHAKE, 0, 8, 8);

    // "...RW..." and "GRRWRRG.", the first frame's first and third rows.
    EXPECT_EQ(at(screen, 0, 0), OFF);
    EXPECT_EQ(at(screen, 3, 0), RED);
    EXPECT_EQ(at(screen, 4, 0), WHITE);
    EXPECT_EQ(at(screen, 0, 2), (Rgba{20, 220, 70, 255}));
    EXPECT_EQ(at(screen, 7, 2), OFF);
    EXPECT_EQ(at(screen, 3, 4), YELLOW);
}

TEST(EggScreenTest, ALargerScreenHasTheArtCentred) {
    // Four 8x8 panels in a row: centred across, the full height.
    expect_placed(BOOTY_SHAKE, 2, 32, 8, 12, 0);
    // Four in a square.
    expect_placed(SANTA_HEAD, 0, 16, 16, 4, 4);
    // An odd margin rounds down: 3 across gives 1 left and 2 right, 1 down gives none above.
    expect_placed(BOOTY_SHAKE, 6, 11, 9, 1, 0);
    expect_placed(SANTA_HEAD, 2, 11, 9, 1, 0);
}

TEST(EggScreenTest, ASmallerScreenHasTheArtsTopLeft) {
    expect_placed(BOOTY_SHAKE, 0, 4, 4, 0, 0);
    expect_placed(SANTA_HEAD, 1, 4, 4, 0, 0);
    // Each axis on its own: cropped across, centred down.
    expect_placed(BOOTY_SHAKE, 3, 6, 10, 0, 1);
    expect_placed(SANTA_HEAD, 3, 6, 10, 0, 1);
}

TEST(EggScreenTest, BootyShakeFrame3HasTheHipsAtTheRightAndThePomPomLeftOfTheHat) {
    const auto screen = egg_screen(BOOTY_SHAKE, 2, 8, 8);

    // The hips, the buckle's row and the one under it: lit in the right half only.
    for (int y = 4; y <= 5; y++) {
        for (int x = 0; x < 4; x++) {
            EXPECT_EQ(at(screen, x, y), OFF) << x << ", " << y;
        }
    }
    EXPECT_EQ(at(screen, 5, 4), YELLOW);

    // The hat, on the top row: the white pom-pom, and the red hat right of it.
    EXPECT_EQ(at(screen, 2, 0), WHITE);
    EXPECT_EQ(at(screen, 3, 0), RED);
}

TEST(EggScreenTest, SantaHeadFrame1TouchesTheLeftEdgeAndTheTopWithThePomPomOnTheRight) {
    const auto screen = egg_screen(SANTA_HEAD, 0, 8, 8);

    int left_lit = 0;
    int top_lit = 0;
    for (int i = 0; i < 8; i++) {
        left_lit += at(screen, 0, i) != OFF;
        top_lit += at(screen, i, 0) != OFF;
    }
    EXPECT_GT(left_lit, 0);
    EXPECT_GT(top_lit, 0);

    // The top row's lit pixels: the red hat, and the white pom-pom at its right end.
    int rightmost = -1;
    for (int x = 0; x < 8; x++) {
        if (at(screen, x, 0) != OFF) {
            rightmost = x;
        }
    }
    ASSERT_EQ(rightmost, 4);
    EXPECT_EQ(at(screen, 4, 0), WHITE);
    EXPECT_EQ(at(screen, 2, 0), RED);
    EXPECT_EQ(at(screen, 3, 0), RED);
}

}  // namespace
