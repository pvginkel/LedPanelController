#include "Animations.h"

namespace {

// docs/easter-eggs.md's palette, by key. Its index 0, off, is OFF_KEY.
constexpr PaletteColour PALETTE[] = {
    {'R', 255, 20, 24},    // Suit red
    {'W', 255, 250, 240},  // White
    {'S', 255, 170, 110},  // Skin
    {'G', 20, 220, 70},    // Mitten green
    {'Y', 255, 190, 20},   // Buckle yellow
    {'B', 150, 85, 30},    // Boot brown
    {'M', 200, 30, 50},    // Mouth
};

// A stick-figure Santa swinging his hips: his head and boots stay put while his hips swing two
// pixels out to each side, and his arms rise as the hips reach the end of each swing.
constexpr Frame BOOTY_SHAKE_FRAMES[] = {
    {
        "...RW...",
        "...S....",
        "GRRWRRG.",
        "...R....",
        "..RYR...",
        "..R.R...",
        "..R.R...",
        "..B.B...",
    },
    {
        "..WR....",
        "G..S..G.",
        ".RRWRR..",
        "...R....",
        "...RYR..",
        "...R.R..",
        "..R.R...",
        "..B.B...",
    },
    {
        "G.WR..G.",
        ".R.S.R..",
        "..RWR...",
        "....R...",
        "....RYR.",
        "....R.R.",
        "...R.R..",
        "..B.B...",
    },
    {
        "..WR....",
        "G..S..G.",
        ".RRWRR..",
        "...R....",
        "...RYR..",
        "...R.R..",
        "..R.R...",
        "..B.B...",
    },
    {
        "..WR....",
        "...S....",
        "GRRWRRG.",
        "...R....",
        "..RYR...",
        "..R.R...",
        "..R.R...",
        "..B.B...",
    },
    {
        "...RW...",
        "G..S..G.",
        ".RRWRR..",
        "...R....",
        ".RYR....",
        ".R.R....",
        "..R.R...",
        "..B.B...",
    },
    {
        "G..RW.G.",
        ".R.S.R..",
        "..RWR...",
        "..R.....",
        "RYR.....",
        "R.R.....",
        ".R.R....",
        "..B.B...",
    },
    {
        "...RW...",
        "G..S..G.",
        ".RRWRR..",
        "...R....",
        ".RYR....",
        ".R.R....",
        "..R.R...",
        "..B.B...",
    },
};

// A Santa head swaying a pixel left and right and bobbing a row, its pom-pom trailing behind.
constexpr Frame SANTA_HEAD_FRAMES[] = {
    {
        "..RRW...",
        ".RRRR...",
        "WWWWWW..",
        "S.SS.S..",
        "WSSSSW..",
        "WWMMWW..",
        ".WWWW...",
        "........",
    },
    {
        "........",
        "...RW...",
        "..RRRR..",
        ".WWWWWW.",
        ".S.SS.S.",
        ".WSSSSW.",
        ".WWMMWW.",
        "..WWWW..",
    },
    {
        "...WRR..",
        "...RRRR.",
        "..WWWWWW",
        "..S.SS.S",
        "..WSSSSW",
        "..WWMMWW",
        "...WWWW.",
        "........",
    },
    {
        "........",
        "...WR...",
        "..RRRR..",
        ".WWWWWW.",
        ".S.SS.S.",
        ".WSSSSW.",
        ".WWMMWW.",
        "..WWWW..",
    },
};

constexpr const Animation* CHRISTMAS_ANIMATIONS[] = {&BOOTY_SHAKE, &SANTA_HEAD};

constexpr EggSet SETS[] = {
    {"christmas", CHRISTMAS_ANIMATIONS},
};

}  // namespace

constexpr Animation BOOTY_SHAKE = {"booty-shake", BOOTY_SHAKE_FRAME_MS, BOOTY_SHAKE_FRAMES};
constexpr Animation SANTA_HEAD = {"santa-head", SANTA_HEAD_FRAME_MS, SANTA_HEAD_FRAMES};

const std::span<const EggSet> EGG_SETS = SETS;
const std::span<const PaletteColour> EGG_PALETTE = PALETTE;

Rgba egg_pixel(char key) {
    for (const auto& colour : PALETTE) {
        if (colour.key == key) {
            return {colour.r, colour.g, colour.b, 255};
        }
    }

    return {0, 0, 0, 0};
}

const EggSet* find_egg_set(std::string_view name) {
    for (const auto& set : SETS) {
        if (name == set.name) {
            return &set;
        }
    }

    return nullptr;
}

const Animation* find_animation(std::string_view name) {
    for (const auto& set : SETS) {
        for (const auto animation : set.animations) {
            if (name == animation->name) {
                return animation;
            }
        }
    }

    return nullptr;
}

const EggSet* find_set_of(const Animation& animation) {
    for (const auto& set : SETS) {
        for (const auto candidate : set.animations) {
            if (candidate == &animation) {
                return &set;
            }
        }
    }

    return nullptr;
}

int frame_at(const Animation& animation, int64_t elapsed_ms) {
    return (int)(elapsed_ms / animation.frame_ms % (int64_t)animation.frames.size());
}

int64_t next_frame_at(const Animation& animation, int64_t elapsed_ms) {
    return (elapsed_ms / animation.frame_ms + 1) * animation.frame_ms;
}
