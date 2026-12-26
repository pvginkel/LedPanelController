// The easter eggs' schedule: the plan within the interval, the play's duration, no repeat, the
// console's play, a button's play, and nothing planned when there is nothing to play (docs/design.md,
// "The easter eggs").

#include <gtest/gtest.h>

#include <cstdint>
#include <deque>
#include <limits>

#include "eggs/EggScheduler.h"

namespace {

constexpr uint32_t LOWEST = 0;
constexpr uint32_t HIGHEST = std::numeric_limits<uint32_t>::max();

constexpr int64_t MINUTE = 60 * 1000;

// The defaults, enabled, with the christmas set: 30 s plays, 20 to 30 minutes apart.
EggSettings christmas() { return {true, 30, 20, 30, {"christmas"}}; }

class EggSchedulerTest : public testing::Test {
protected:
    // The random numbers the scheduler draws, in order, and LOWEST once they run out.
    std::deque<uint32_t> random;
    int draws = 0;

    EggScheduler scheduler{[this]() {
        draws++;
        if (random.empty()) {
            return LOWEST;
        }
        const auto value = random.front();
        random.pop_front();
        return value;
    }};

    // Runs the schedule up to the next play's start, which it checks is due then.
    const EggScheduler::Play& start_next() {
        const auto at = *scheduler.get_next_at();

        EXPECT_EQ(scheduler.update(at - 1), EggScheduler::Change::NONE);
        EXPECT_EQ(scheduler.update(at), EggScheduler::Change::STARTED);

        return *scheduler.get_play();
    }
};

TEST_F(EggSchedulerTest, TheFirstPlayIsPlannedAtTheIntervalsStartAtTheLowest) {
    random = {LOWEST};
    scheduler.configure(christmas(), 1000);

    EXPECT_EQ(scheduler.get_next_at(), 1000 + 20 * MINUTE);
    EXPECT_FALSE(scheduler.get_play().has_value());
}

TEST_F(EggSchedulerTest, TheFirstPlayIsPlannedAtTheIntervalsEndAtTheHighest) {
    random = {HIGHEST};
    scheduler.configure(christmas(), 1000);

    EXPECT_EQ(scheduler.get_next_at(), 1000 + 30 * MINUTE);
}

TEST_F(EggSchedulerTest, TheFirstPlayIsPlannedWithinTheInterval) {
    random = {HIGHEST / 2};
    scheduler.configure(christmas(), 0);

    EXPECT_EQ(scheduler.get_next_at(), 25 * MINUTE);
}

TEST_F(EggSchedulerTest, AFractionalIntervalIsTaken) {
    auto settings = christmas();
    settings.interval_start_minutes = 1.5;
    settings.interval_end_minutes = 1.5;

    random = {HIGHEST};
    scheduler.configure(settings, 0);

    EXPECT_EQ(scheduler.get_next_at(), 90 * 1000);
}

TEST_F(EggSchedulerTest, APlayStartsWhenDueAndLastsItsDuration) {
    scheduler.configure(christmas(), 0);

    const auto play = start_next();

    EXPECT_EQ(play.started_at, 20 * MINUTE);
    EXPECT_EQ(play.ends_at, 20 * MINUTE + 30 * 1000);
    EXPECT_FALSE(play.is_from_console());
    EXPECT_EQ(play.set, find_egg_set("christmas"));
    EXPECT_FALSE(scheduler.get_next_at().has_value());

    EXPECT_EQ(scheduler.update(*play.ends_at - 1), EggScheduler::Change::NONE);
    EXPECT_TRUE(scheduler.get_play().has_value());
    EXPECT_EQ(scheduler.update(*play.ends_at), EggScheduler::Change::ENDED);
    EXPECT_FALSE(scheduler.get_play().has_value());
}

TEST_F(EggSchedulerTest, APlayThatStartsLateLastsItsWholeDuration) {
    scheduler.configure(christmas(), 0);

    EXPECT_EQ(scheduler.update(20 * MINUTE + 5000), EggScheduler::Change::STARTED);
    EXPECT_EQ(scheduler.get_play()->started_at, 20 * MINUTE + 5000);
    EXPECT_EQ(scheduler.get_play()->ends_at, 20 * MINUTE + 35 * 1000);
}

TEST_F(EggSchedulerTest, APlayEndsMidLoop) {
    auto settings = christmas();
    settings.duration_seconds = 1.1;
    scheduler.configure(settings, 0);

    const auto play = start_next();

    EXPECT_EQ(*play.ends_at - play.started_at, 1100);
    // 1.1 s of 200 ms frames: the sixth frame shows when the time is up.
    EXPECT_EQ(scheduler.get_frame(*play.ends_at - 1), 5);
    EXPECT_EQ(scheduler.update(*play.ends_at), EggScheduler::Change::ENDED);
}

TEST_F(EggSchedulerTest, TheNextPlayIsCountedFromTheEndOfTheLast) {
    scheduler.configure(christmas(), 0);
    const auto play = start_next();

    random = {HIGHEST};
    scheduler.update(*play.ends_at);

    EXPECT_EQ(scheduler.get_next_at(), *play.ends_at + 30 * MINUTE);

    const auto next = start_next();

    EXPECT_EQ(next.started_at, *play.ends_at + 30 * MINUTE);
}

TEST_F(EggSchedulerTest, ThePlaysLoopTheirFrames) {
    scheduler.configure(christmas(), 0);
    const auto play = start_next();
    const auto count = (int)play.animation->frames.size();

    EXPECT_EQ(scheduler.get_frame(play.started_at), 0);
    EXPECT_EQ(scheduler.get_frame(play.started_at + 199), 0);
    EXPECT_EQ(scheduler.get_frame(play.started_at + 200), 1);
    EXPECT_EQ(scheduler.get_frame(play.started_at + count * 200 - 1), count - 1);
    EXPECT_EQ(scheduler.get_frame(play.started_at + count * 200), 0);
}

TEST_F(EggSchedulerTest, TheNextChangeIsTheNextFrameTheEndOrTheNextPlay) {
    EXPECT_FALSE(scheduler.get_next_change_at(0).has_value());

    auto settings = christmas();
    settings.duration_seconds = 1.1;
    scheduler.configure(settings, 0);

    EXPECT_EQ(scheduler.get_next_change_at(0), 20 * MINUTE);

    const auto play = start_next();

    EXPECT_EQ(scheduler.get_next_change_at(play.started_at), play.started_at + 200);
    EXPECT_EQ(scheduler.get_next_change_at(play.started_at + 199), play.started_at + 200);
    EXPECT_EQ(scheduler.get_next_change_at(play.started_at + 200), play.started_at + 400);
    // The play ends before the frame after 1000 to 1200 ms would change.
    EXPECT_EQ(scheduler.get_next_change_at(play.started_at + 1000), play.started_at + 1100);
}

TEST_F(EggSchedulerTest, APlayIsNeverTheSameAsThePlayBefore) {
    scheduler.configure(christmas(), 0);

    // Whatever the draw, the play after a booty shake is the Santa head, and the one after that the
    // booty shake again.
    random = {LOWEST};
    const auto* last = start_next().animation;
    EXPECT_EQ(last, &BOOTY_SHAKE);

    for (const auto draw : {LOWEST, HIGHEST, HIGHEST / 2, LOWEST, HIGHEST}) {
        // The end's plan draws first, then the choice.
        random = {LOWEST, draw};
        scheduler.update(*scheduler.get_play()->ends_at);
        const auto* animation = start_next().animation;

        EXPECT_NE(animation, last);
        last = animation;
    }
}

TEST_F(EggSchedulerTest, TheChoiceIsAtRandom) {
    scheduler.configure(christmas(), 0);

    random = {HIGHEST};
    EXPECT_EQ(start_next().animation, &SANTA_HEAD);
}

TEST_F(EggSchedulerTest, NothingIsPlannedWhenDisabled) {
    auto settings = christmas();
    settings.enabled = false;
    scheduler.configure(settings, 0);

    EXPECT_FALSE(scheduler.get_next_at().has_value());
    EXPECT_TRUE(scheduler.has_choices());
    EXPECT_EQ(scheduler.update(24 * 60 * MINUTE), EggScheduler::Change::NONE);
    EXPECT_FALSE(scheduler.get_play().has_value());
    EXPECT_EQ(draws, 0);
}

TEST_F(EggSchedulerTest, NothingIsPlannedWithNothingToPlay) {
    auto settings = christmas();
    settings.sets = {};
    scheduler.configure(settings, 0);

    EXPECT_FALSE(scheduler.has_choices());
    EXPECT_FALSE(scheduler.get_next_at().has_value());
    EXPECT_EQ(scheduler.update(24 * 60 * MINUTE), EggScheduler::Change::NONE);
    EXPECT_EQ(draws, 0);

    // A set the firmware does not have, which the configuration would have refused, holds nothing.
    settings.sets = {"easter"};
    scheduler.configure(settings, 0);

    EXPECT_FALSE(scheduler.has_choices());
    EXPECT_FALSE(scheduler.get_next_at().has_value());
}

TEST_F(EggSchedulerTest, TheConsolesPlayLoopsUntilStopped) {
    auto settings = christmas();
    settings.enabled = false;
    scheduler.configure(settings, 0);

    scheduler.play(SANTA_HEAD, 5000);

    const auto& play = scheduler.get_play();
    ASSERT_TRUE(play.has_value());
    EXPECT_EQ(play->animation, &SANTA_HEAD);
    EXPECT_EQ(play->set, find_egg_set("christmas"));
    EXPECT_TRUE(play->is_from_console());

    EXPECT_EQ(scheduler.update(5000 + 24 * 60 * MINUTE), EggScheduler::Change::NONE);
    EXPECT_EQ(scheduler.get_frame(5000 + 800), 0);
    EXPECT_EQ(scheduler.get_frame(5000 + 1000), 1);
    EXPECT_EQ(scheduler.get_next_change_at(5000 + 1000), 5000 + 1200);

    EXPECT_TRUE(scheduler.stop(6000));
    EXPECT_FALSE(scheduler.get_play().has_value());
    // Disabled: nothing comes after it.
    EXPECT_FALSE(scheduler.get_next_at().has_value());
}

TEST_F(EggSchedulerTest, TheConsolesPlayTakesThePlaceOfTheScheduledOne) {
    scheduler.configure(christmas(), 0);
    random = {LOWEST};
    const auto scheduled = start_next();

    scheduler.play(SANTA_HEAD, scheduled.started_at + 1000);

    EXPECT_TRUE(scheduler.get_play()->is_from_console());
    EXPECT_EQ(scheduler.update(*scheduled.ends_at), EggScheduler::Change::NONE);
    EXPECT_EQ(scheduler.get_play()->animation, &SANTA_HEAD);
    EXPECT_FALSE(scheduler.get_next_at().has_value());
}

TEST_F(EggSchedulerTest, TheConsolesPlayTakesThePlaceOfThePlannedOne) {
    scheduler.configure(christmas(), 0);

    scheduler.play(BOOTY_SHAKE, MINUTE);

    EXPECT_FALSE(scheduler.get_next_at().has_value());
    EXPECT_EQ(scheduler.update(30 * MINUTE), EggScheduler::Change::NONE);
    EXPECT_TRUE(scheduler.get_play()->is_from_console());
}

TEST_F(EggSchedulerTest, StoppingTheConsolesPlayPlansTheNext) {
    scheduler.configure(christmas(), 0);
    scheduler.play(BOOTY_SHAKE, MINUTE);

    random = {HIGHEST};
    EXPECT_TRUE(scheduler.stop(2 * MINUTE));

    EXPECT_EQ(scheduler.get_next_at(), 32 * MINUTE);

    // The console's play was the play before, so it is not the next.
    random = {LOWEST};
    EXPECT_EQ(start_next().animation, &SANTA_HEAD);
}

TEST_F(EggSchedulerTest, StoppingAScheduledPlayPlansTheNextFromNow) {
    scheduler.configure(christmas(), 0);
    const auto play = start_next();

    random = {LOWEST};
    EXPECT_TRUE(scheduler.stop(play.started_at + 1000));

    EXPECT_FALSE(scheduler.get_play().has_value());
    EXPECT_EQ(scheduler.get_next_at(), play.started_at + 1000 + 20 * MINUTE);
}

TEST_F(EggSchedulerTest, StoppingWithNothingPlayingLeavesThePlan) {
    scheduler.configure(christmas(), 0);
    const auto planned = scheduler.get_next_at();

    EXPECT_FALSE(scheduler.stop(MINUTE));
    EXPECT_EQ(scheduler.get_next_at(), planned);
}

TEST_F(EggSchedulerTest, TheConfigurationLeavesTheConsolesPlayAlone) {
    scheduler.play(SANTA_HEAD, 0);
    scheduler.configure(christmas(), 1000);

    EXPECT_EQ(scheduler.get_play()->animation, &SANTA_HEAD);
    EXPECT_FALSE(scheduler.get_next_at().has_value());
}

TEST_F(EggSchedulerTest, AButtonsPlayEndsAfterTheDurationAndPlansTheNext) {
    auto settings = christmas();
    settings.duration_seconds = 45;
    scheduler.configure(settings, 0);

    // Of a set that is not enabled, and before the planned play is due.
    scheduler.play_for_duration(SNOWMAN, MINUTE);

    const auto play = *scheduler.get_play();
    EXPECT_EQ(play.animation, &SNOWMAN);
    EXPECT_EQ(play.set, find_egg_set("winter"));
    EXPECT_FALSE(play.is_from_console());
    EXPECT_EQ(play.ends_at, MINUTE + 45 * 1000);
    EXPECT_FALSE(scheduler.get_next_at().has_value());

    EXPECT_EQ(scheduler.update(*play.ends_at - 1), EggScheduler::Change::NONE);
    EXPECT_TRUE(scheduler.get_play().has_value());

    random = {LOWEST};
    EXPECT_EQ(scheduler.update(*play.ends_at), EggScheduler::Change::ENDED);
    EXPECT_FALSE(scheduler.get_play().has_value());
    EXPECT_EQ(scheduler.get_next_at(), *play.ends_at + 20 * MINUTE);
}

TEST_F(EggSchedulerTest, ASecondPressReplacesTheFirstForItsWholeDuration) {
    scheduler.configure(christmas(), 0);

    scheduler.play_for_duration(CAT, 1000);
    scheduler.play_for_duration(GHOST, 21 * 1000);

    EXPECT_EQ(scheduler.get_play()->animation, &GHOST);
    EXPECT_EQ(scheduler.get_frame(21 * 1000), 0);

    // The first's time is up: the second plays on.
    EXPECT_EQ(scheduler.update(31 * 1000), EggScheduler::Change::NONE);
    EXPECT_EQ(scheduler.update(51 * 1000 - 1), EggScheduler::Change::NONE);
    EXPECT_EQ(scheduler.get_play()->animation, &GHOST);
    EXPECT_EQ(scheduler.update(51 * 1000), EggScheduler::Change::ENDED);

    // The same button pressed again starts its animation over.
    scheduler.play_for_duration(FISH, 60 * 1000);
    scheduler.play_for_duration(FISH, 70 * 1000);

    EXPECT_EQ(scheduler.get_frame(70 * 1000), 0);
    EXPECT_EQ(scheduler.get_play()->ends_at, 100 * 1000);
}

TEST_F(EggSchedulerTest, AButtonsPlayWorksWithTheEggsDisabled) {
    auto settings = christmas();
    settings.enabled = false;
    settings.sets = {};
    scheduler.configure(settings, 0);

    scheduler.play_for_duration(MOUSE, 5000);

    EXPECT_EQ(scheduler.get_play()->animation, &MOUSE);
    EXPECT_EQ(scheduler.update(35 * 1000 - 1), EggScheduler::Change::NONE);
    EXPECT_EQ(scheduler.update(35 * 1000), EggScheduler::Change::ENDED);

    // Nothing comes after it.
    EXPECT_FALSE(scheduler.get_next_at().has_value());
    EXPECT_EQ(scheduler.update(24 * 60 * MINUTE), EggScheduler::Change::NONE);
    EXPECT_EQ(draws, 0);
}

TEST_F(EggSchedulerTest, AButtonsPlayAndTheConsolesReplaceEachOther) {
    scheduler.configure(christmas(), 0);

    scheduler.play(BOOTY_SHAKE, 0);
    scheduler.play_for_duration(CAT, 1000);

    EXPECT_FALSE(scheduler.get_play()->is_from_console());
    EXPECT_EQ(scheduler.get_play()->ends_at, 31 * 1000);

    // The console's has no end, also after a button's.
    scheduler.play(BOOTY_SHAKE, 2000);

    EXPECT_TRUE(scheduler.get_play()->is_from_console());
    EXPECT_FALSE(scheduler.get_play()->ends_at.has_value());
    EXPECT_EQ(scheduler.update(24 * 60 * MINUTE), EggScheduler::Change::NONE);
    EXPECT_EQ(scheduler.get_play()->animation, &BOOTY_SHAKE);
}

}  // namespace
