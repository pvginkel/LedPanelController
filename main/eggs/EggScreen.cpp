#include "EggScreen.h"

namespace {

// Where the art starts along an axis of this size.
int offset(int size) { return size >= ART_SIZE ? (size - ART_SIZE) / 2 : 0; }

}  // namespace

Screen egg_screen(const Animation& animation, int frame, int width, int height) {
    auto screen = Screen::blank(width, height);

    const auto& rows = animation.frames[frame];
    const auto left = offset(width);
    const auto top = offset(height);

    for (int y = 0; y < ART_SIZE && top + y < height; y++) {
        for (int x = 0; x < ART_SIZE && left + x < width; x++) {
            screen.pixels[(size_t)(top + y) * width + left + x] = egg_pixel(rows[y][x]);
        }
    }

    return screen;
}
