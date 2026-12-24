// The easter eggs' art as docs/easter-eggs.md and docs/easter-eggs-winter-stories.md have it: the
// frames, the palette, the sets, and the frames' timing with its wrap (docs/design.md, "The easter
// eggs").

#include <gtest/gtest.h>

#include <cstring>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

#include "eggs/Animations.h"

namespace {

// A frame's rows as strings, which compare by their keys.
std::vector<std::string> rows(const Frame& frame) { return {frame.begin(), frame.end()}; }

TEST(EggAnimationsTest, EveryFrameIsEightRowsOfEightKeysOfThePalette) {
    for (const auto& set : EGG_SETS) {
        for (const auto animation : set.animations) {
            for (size_t f = 0; f < animation->frames.size(); f++) {
                const auto& frame = animation->frames[f];

                for (int y = 0; y < ART_SIZE; y++) {
                    const auto where = std::string(animation->name) + " frame " + std::to_string(f + 1) + " row " +
                                       std::to_string(y + 1);

                    ASSERT_EQ(std::strlen(frame[y]), (size_t)ART_SIZE) << where;

                    for (int x = 0; x < ART_SIZE; x++) {
                        const auto key = frame[y][x];
                        bool known = key == OFF_KEY;
                        for (const auto& colour : EGG_PALETTE) {
                            known = known || colour.key == key;
                        }
                        EXPECT_TRUE(known) << where << " has '" << key << "', which the palette lacks";
                    }
                }
            }
        }
    }
}

TEST(EggAnimationsTest, ThePaletteIsTheDocsAtFullScaleAndBrightness) {
    // docs/easter-eggs.md
    EXPECT_EQ(egg_pixel('R'), (Rgba{255, 20, 24, 255}));
    EXPECT_EQ(egg_pixel('W'), (Rgba{255, 250, 240, 255}));
    EXPECT_EQ(egg_pixel('S'), (Rgba{255, 170, 110, 255}));
    EXPECT_EQ(egg_pixel('G'), (Rgba{20, 220, 70, 255}));
    EXPECT_EQ(egg_pixel('Y'), (Rgba{255, 190, 20, 255}));
    EXPECT_EQ(egg_pixel('B'), (Rgba{150, 85, 30, 255}));
    EXPECT_EQ(egg_pixel('M'), (Rgba{200, 30, 50, 255}));
    // docs/easter-eggs-winter-stories.md
    EXPECT_EQ(egg_pixel('O'), (Rgba{255, 110, 10, 255}));
    EXPECT_EQ(egg_pixel('D'), (Rgba{150, 50, 5, 255}));
    EXPECT_EQ(egg_pixel('E'), (Rgba{90, 255, 60, 255}));
    EXPECT_EQ(egg_pixel('P'), (Rgba{255, 90, 130, 255}));
    EXPECT_EQ(egg_pixel('L'), (Rgba{30, 110, 255, 255}));
    EXPECT_EQ(egg_pixel('C'), (Rgba{90, 210, 255, 255}));
    EXPECT_EQ(egg_pixel('N'), (Rgba{125, 130, 150, 255}));
    EXPECT_EQ(egg_pixel('1'), (Rgba{28, 30, 36, 255}));
    EXPECT_EQ(egg_pixel('2'), (Rgba{70, 74, 86, 255}));
    EXPECT_EQ(egg_pixel('3'), (Rgba{140, 146, 165, 255}));
    EXPECT_EQ(EGG_PALETTE.size(), 17u);
}

TEST(EggAnimationsTest, OffIsNoLightAtAll) { EXPECT_EQ(egg_pixel('.'), (Rgba{0, 0, 0, 0})); }

TEST(EggAnimationsTest, TheFrameCounts) {
    EXPECT_EQ(BOOTY_SHAKE.frames.size(), 8u);
    EXPECT_EQ(SANTA_HEAD.frames.size(), 4u);
    EXPECT_EQ(SNOWMAN.frames.size(), 30u);
    EXPECT_EQ(CAT.frames.size(), 30u);
    EXPECT_EQ(MOUSE.frames.size(), 30u);
    EXPECT_EQ(FISH.frames.size(), 30u);
    EXPECT_EQ(GHOST.frames.size(), 31u);
}

// The grids of the doc's section that starts with the heading, up to the next section.
std::vector<std::vector<std::string>> doc_grids(const std::string& doc, const std::string& heading) {
    std::vector<std::vector<std::string>> grids;

    const auto start = doc.find("\n" + heading);
    if (start == std::string::npos) {
        return grids;
    }
    const auto end = doc.find("\n## ", start + 1);
    std::istringstream section(doc.substr(start, end == std::string::npos ? std::string::npos : end - start));

    std::string line;
    std::vector<std::string>* grid = nullptr;
    while (std::getline(section, line)) {
        if (line.rfind("```", 0) == 0) {
            grid = grid ? nullptr : &grids.emplace_back();
        } else if (grid) {
            grid->push_back(line);
        }
    }

    return grids;
}

TEST(EggAnimationsTest, TheFramesAreTheDocsGrids) {
    // The docs, the art as it was approved: the firmware's frames are their grids, every frame, key
    // for key.
    struct Section {
        const Animation* animation;
        const char* path;
        const char* heading;
    };
    const Section sections[] = {
        {&BOOTY_SHAKE, EASTER_EGGS_DOC, "## Booty shake"}, {&SANTA_HEAD, EASTER_EGGS_DOC, "## Santa head"},
        {&SNOWMAN, WINTER_STORIES_DOC, "## Snowman"},      {&CAT, WINTER_STORIES_DOC, "## Cat"},
        {&MOUSE, WINTER_STORIES_DOC, "## Mouse"},          {&FISH, WINTER_STORIES_DOC, "## Fish"},
        {&GHOST, WINTER_STORIES_DOC, "## Ghost"},
    };

    for (const auto& [animation, path, heading] : sections) {
        std::ifstream file(path);
        ASSERT_TRUE(file) << path;
        std::stringstream doc;
        doc << file.rdbuf();

        const auto grids = doc_grids(doc.str(), heading);

        ASSERT_EQ(grids.size(), animation->frames.size()) << heading;
        for (size_t f = 0; f < grids.size(); f++) {
            EXPECT_EQ(rows(animation->frames[f]), grids[f]) << animation->name << " frame " << f + 1;
        }
    }
}

TEST(EggAnimationsTest, EachFrameShows200Ms) {
    EXPECT_EQ(BOOTY_SHAKE.frame_ms, 200);
    EXPECT_EQ(SANTA_HEAD.frame_ms, 200);
    EXPECT_EQ(BOOTY_SHAKE.frame_ms, BOOTY_SHAKE_FRAME_MS);
    EXPECT_EQ(SANTA_HEAD.frame_ms, SANTA_HEAD_FRAME_MS);

    for (const auto animation : {&SNOWMAN, &CAT, &MOUSE, &FISH, &GHOST}) {
        EXPECT_EQ(animation->frame_ms, 200) << animation->name;
    }
}

TEST(EggAnimationsTest, ChristmasHoldsBoth) {
    const auto set = find_egg_set("christmas");

    ASSERT_NE(set, nullptr);
    ASSERT_EQ(set->animations.size(), 2u);
    EXPECT_EQ(set->animations[0], &BOOTY_SHAKE);
    EXPECT_EQ(set->animations[1], &SANTA_HEAD);
    EXPECT_EQ(find_set_of(BOOTY_SHAKE), set);
    EXPECT_EQ(find_set_of(SANTA_HEAD), set);
    EXPECT_EQ(find_egg_set("Christmas"), nullptr);
    EXPECT_EQ(find_egg_set(""), nullptr);
}

TEST(EggAnimationsTest, WinterHoldsTheSnowmanAndStoriesTheOtherFour) {
    const auto winter = find_egg_set("winter");
    ASSERT_NE(winter, nullptr);
    ASSERT_EQ(winter->animations.size(), 1u);
    EXPECT_EQ(winter->animations[0], &SNOWMAN);
    EXPECT_EQ(find_set_of(SNOWMAN), winter);

    const auto stories = find_egg_set("stories");
    ASSERT_NE(stories, nullptr);
    const Animation* const expected[] = {&CAT, &MOUSE, &FISH, &GHOST};
    ASSERT_EQ(stories->animations.size(), std::size(expected));
    for (size_t i = 0; i < std::size(expected); i++) {
        EXPECT_EQ(stories->animations[i], expected[i]);
        EXPECT_EQ(find_set_of(*expected[i]), stories);
    }
}

TEST(EggAnimationsTest, AnimationsGoByTheirConsoleNames) {
    EXPECT_EQ(find_animation("booty-shake"), &BOOTY_SHAKE);
    EXPECT_EQ(find_animation("santa-head"), &SANTA_HEAD);
    EXPECT_EQ(find_animation("snowman"), &SNOWMAN);
    EXPECT_EQ(find_animation("cat"), &CAT);
    EXPECT_EQ(find_animation("mouse"), &MOUSE);
    EXPECT_EQ(find_animation("fish"), &FISH);
    EXPECT_EQ(find_animation("ghost"), &GHOST);
    EXPECT_EQ(find_animation("booty"), nullptr);
    EXPECT_EQ(find_animation("off"), nullptr);
}

TEST(EggAnimationsTest, TheFramesPlayInOrder) {
    EXPECT_EQ(frame_at(BOOTY_SHAKE, 0), 0);
    EXPECT_EQ(frame_at(BOOTY_SHAKE, 199), 0);
    EXPECT_EQ(frame_at(BOOTY_SHAKE, 200), 1);
    EXPECT_EQ(frame_at(BOOTY_SHAKE, 1400), 7);
    EXPECT_EQ(frame_at(BOOTY_SHAKE, 1599), 7);

    EXPECT_EQ(next_frame_at(BOOTY_SHAKE, 0), 200);
    EXPECT_EQ(next_frame_at(BOOTY_SHAKE, 199), 200);
    EXPECT_EQ(next_frame_at(BOOTY_SHAKE, 200), 400);
}

TEST(EggAnimationsTest, TheLastFrameWrapsToTheFirst) {
    EXPECT_EQ(frame_at(BOOTY_SHAKE, 1600), 0);
    EXPECT_EQ(frame_at(BOOTY_SHAKE, 1800), 1);
    EXPECT_EQ(next_frame_at(BOOTY_SHAKE, 1500), 1600);

    EXPECT_EQ(frame_at(SANTA_HEAD, 799), 3);
    EXPECT_EQ(frame_at(SANTA_HEAD, 800), 0);
    EXPECT_EQ(frame_at(SANTA_HEAD, 10 * 800 + 600), 3);
}

TEST(EggAnimationsTest, EveryFrameShowsAsLongThroughTheWrap) {
    // Three loops, millisecond by millisecond: each frame, the wrap's included, shows for its
    // frame time, and they come in order.
    for (const auto animation : {&BOOTY_SHAKE, &SANTA_HEAD, &SNOWMAN, &CAT, &MOUSE, &FISH, &GHOST}) {
        const auto count = (int)animation->frames.size();
        const auto loop_ms = (int64_t)count * animation->frame_ms;

        std::vector<int> frames;
        std::vector<int64_t> changes;
        for (int64_t ms = 0; ms < 3 * loop_ms; ms++) {
            const auto frame = frame_at(*animation, ms);
            if (frames.empty() || frame != frames.back()) {
                frames.push_back(frame);
                changes.push_back(ms);
            }
        }

        ASSERT_EQ(frames.size(), (size_t)(3 * count)) << animation->name;
        for (size_t i = 0; i < frames.size(); i++) {
            EXPECT_EQ(frames[i], (int)(i % count)) << animation->name;
            EXPECT_EQ(changes[i], (int64_t)i * animation->frame_ms) << animation->name;
        }
    }
}

}  // namespace
