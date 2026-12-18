#include "Patterns.h"

namespace {

constexpr int FADE_FROM = 255;
constexpr int FADE_TO = 64;

// The fade's value at step i of the count after the corner, 1 to count.
uint8_t fade(int i, int count) {
    if (count <= 1) {
        return FADE_FROM;
    }
    return (uint8_t)(FADE_FROM - (FADE_FROM - FADE_TO) * (i - 1) / (count - 1));
}

}  // namespace

Screen orientation_pattern(int width, int height) {
    auto screen = Screen::blank(width, height);

    screen.pixels[0] = {255, 0, 0, 255};

    for (int x = 1; x < width; x++) {
        screen.pixels[x] = {0, fade(x, width - 1), 0, 255};
    }

    for (int y = 1; y < height; y++) {
        screen.pixels[(size_t)y * width] = {0, 0, fade(y, height - 1), 255};
    }

    return screen;
}

Screen white_pattern(int width, int height) {
    return {width, height, std::vector<Rgba>((size_t)width * height, Rgba{255, 255, 255, 255})};
}
