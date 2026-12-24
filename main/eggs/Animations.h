#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string_view>

#include "display/Screen.h"

// The easter eggs' art (docs/easter-eggs.md and docs/easter-eggs-winter-stories.md, which hold it as
// it was approved): short animations that now and then play over the published screen
// (docs/design.md, "The easter eggs"). A frame is the grid itself, ART_SIZE rows of ART_SIZE palette
// keys, so that it reads as its doc has it and compares with it by eye.

// The art's width and height, in pixels.
constexpr int ART_SIZE = 8;

// The key of a pixel that is off: not a dim background colour, but no light at all.
constexpr char OFF_KEY = '.';

// One frame: its rows from the top, each a string of ART_SIZE palette keys from the left.
using Frame = std::array<const char*, ART_SIZE>;

// One colour of the palette: its key in the grids, and its colour at full scale.
struct PaletteColour {
    char key;
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

// One animation: its frames play in order, each for frame_ms, and wrap from the last to the first.
struct Animation {
    // Its name on the console and in the log: "booty-shake".
    const char* name;
    int frame_ms;
    std::span<const Frame> frames;
};

// A set of animations, which the configuration's easterEggs.sets enables by its name.
struct EggSet {
    const char* name;
    std::span<const Animation* const> animations;
};

// How long a frame of each shows: 5 frames a second.
constexpr int BOOTY_SHAKE_FRAME_MS = 200;
constexpr int SANTA_HEAD_FRAME_MS = 200;
constexpr int SNOWMAN_FRAME_MS = 200;
constexpr int CAT_FRAME_MS = 200;
constexpr int MOUSE_FRAME_MS = 200;
constexpr int FISH_FRAME_MS = 200;
constexpr int GHOST_FRAME_MS = 200;

extern const Animation BOOTY_SHAKE;
extern const Animation SANTA_HEAD;
extern const Animation SNOWMAN;
extern const Animation CAT;
extern const Animation MOUSE;
extern const Animation FISH;
extern const Animation GHOST;

// Every set, in the order the console lists them.
extern const std::span<const EggSet> EGG_SETS;

// The palette, without the off key.
extern const std::span<const PaletteColour> EGG_PALETTE;

// A pixel of the art as the screen has it: its palette colour at brightness 255, or every channel
// and the brightness 0 for the off key. A key the palette lacks is off too; the tests see that the
// art has none.
Rgba egg_pixel(char key);

// The set of that name, or none.
const EggSet* find_egg_set(std::string_view name);

// The animation of that name, in whichever set, or none.
const Animation* find_animation(std::string_view name);

// The first set that holds the animation, or none.
const EggSet* find_set_of(const Animation& animation);

// The frame that shows elapsed_ms after the animation started, wrapping from the last frame to the
// first.
int frame_at(const Animation& animation, int64_t elapsed_ms);

// How long after the animation started the frame after the one at elapsed_ms shows.
int64_t next_frame_at(const Animation& animation, int64_t elapsed_ms);
