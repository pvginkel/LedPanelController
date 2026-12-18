#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// One pixel as the screen topic publishes it: red, green and blue, and a brightness from 0 to 255
// that scales the three.
struct Rgba {
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;

    bool operator==(const Rgba&) const = default;
};

// A screen: its pixels row by row from the top left.
struct Screen {
    int width{};
    int height{};
    std::vector<Rgba> pixels;

    bool operator==(const Screen&) const = default;

    // Every pixel off, as an empty payload has it.
    static Screen blank(int width, int height);

    // The pixels that show anything: a channel and the brightness above 0.
    int count_lit() const;
};

// The screen payload's fields, as the Application takes them from its JSON,
// {"width": 8, "height": 8, "pixels": "1FBD59FF1FBD5966…"}: none where the payload has no such
// field, or one of another type.
struct ScreenFields {
    std::optional<double> width;
    std::optional<double> height;
    std::optional<std::string> pixels;
};

// The screen the fields describe, or why it is ignored.
struct ScreenParse {
    std::optional<Screen> screen;
    // The rest of a sentence that starts "Screen ignored: ".
    std::string refusal;
};

// The screen of the payload's fields, which has to be the layout's size: pixels has eight hex digits
// per pixel, red, green, blue and the brightness, either case.
ScreenParse parse_screen(const ScreenFields& fields, int width, int height);
