#include "Screen.h"

#include <sstream>

namespace {

int hex_digit(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}

ScreenParse refuse(const std::string& why) { return {std::nullopt, why}; }

}  // namespace

Screen Screen::blank(int width, int height) {
    return {width, height, std::vector<Rgba>((size_t)width * height, Rgba{0, 0, 0, 0})};
}

int Screen::count_lit() const {
    int lit = 0;
    for (const auto& pixel : pixels) {
        if (pixel.a && (pixel.r || pixel.g || pixel.b)) {
            lit++;
        }
    }
    return lit;
}

ScreenParse parse_screen(const ScreenFields& fields, int width, int height) {
    if (!fields.width.has_value()) {
        return refuse("width is missing or not a number");
    }
    if (!fields.height.has_value()) {
        return refuse("height is missing or not a number");
    }

    if (*fields.width != width || *fields.height != height) {
        std::ostringstream why;
        why << "it is " << *fields.width << "x" << *fields.height << ", where the layout's screen is " << width << "x"
            << height;
        return refuse(why.str());
    }

    if (!fields.pixels.has_value()) {
        return refuse("pixels is missing or not a string");
    }

    const auto& pixels = *fields.pixels;
    const auto digits = (size_t)width * height * 8;

    if (pixels.length() != digits) {
        std::ostringstream why;
        why << "pixels has " << pixels.length() << " characters, where " << width << "x" << height << " needs "
            << digits << " hex digits";
        return refuse(why.str());
    }

    Screen screen{width, height, {}};
    screen.pixels.reserve((size_t)width * height);

    uint8_t channels[4];

    for (size_t i = 0; i < digits; i += 2) {
        const auto high = hex_digit(pixels[i]);
        const auto low = hex_digit(pixels[i + 1]);

        if (high < 0 || low < 0) {
            const auto at = high < 0 ? i : i + 1;
            const auto c = (unsigned char)pixels[at];

            std::ostringstream why;
            why << "pixels has ";
            if (c >= 0x20 && c < 0x7f) {
                why << "'" << (char)c << "'";
            } else {
                why << "the byte " << (int)c;
            }
            why << " at character " << at << " (pixel " << at / 8 << "), not a hex digit";
            return refuse(why.str());
        }

        channels[(i / 2) % 4] = (uint8_t)(high * 16 + low);

        if ((i / 2) % 4 == 3) {
            screen.pixels.push_back({channels[0], channels[1], channels[2], channels[3]});
        }
    }

    return {std::move(screen), {}};
}
