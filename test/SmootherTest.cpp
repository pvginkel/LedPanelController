// The smoother: the room's factor on its way to its target, an exponential smoothing stepped on the
// time that passed (docs/design.md, "The brightness").

#include <gtest/gtest.h>

#include <cmath>

#include "brightness/Smoother.h"

namespace {

TEST(SmootherTest, TheFirstTargetIsTakenAtOnce) {
    Smoother smoother(10);

    EXPECT_FALSE(smoother.has_value());

    smoother.set_target(0.3, 1000);

    EXPECT_TRUE(smoother.has_value());
    EXPECT_DOUBLE_EQ(smoother.get_value(), 0.3);
    EXPECT_DOUBLE_EQ(smoother.step(1000), 0.3);
}

TEST(SmootherTest, OneTimeConstantGoes63PercentOfTheWay) {
    Smoother smoother(10);
    smoother.set_target(0.2, 0);
    smoother.set_target(0.6, 0);

    EXPECT_NEAR(smoother.step(10000), 0.2 + 0.4 * (1 - std::exp(-1.0)), 1e-12);
}

TEST(SmootherTest, ManySmallStepsGoAsFarAsOneLongOne) {
    Smoother small(10);
    small.set_target(0.2, 0);
    small.set_target(0.6, 0);

    for (int64_t now = 50; now <= 5000; now += 50) {
        small.step(now);
    }

    Smoother large(10);
    large.set_target(0.2, 0);
    large.set_target(0.6, 0);

    EXPECT_NEAR(small.get_value(), large.step(5000), 1e-12);
}

TEST(SmootherTest, NoTimeNoStep) {
    Smoother smoother(10);
    smoother.set_target(0.2, 0);
    smoother.set_target(0.6, 0);

    EXPECT_DOUBLE_EQ(smoother.step(0), 0.2);
    // A clock that went back moves nothing either.
    EXPECT_DOUBLE_EQ(smoother.step(-100), 0.2);
}

TEST(SmootherTest, APassingShadowBarelyMovesIt) {
    Smoother smoother(10);
    smoother.set_target(0.5, 0);

    // A second of shadow, then the light again.
    smoother.set_target(0.15, 0);
    smoother.set_target(0.5, 1000);

    EXPECT_GT(smoother.get_value(), 0.46);
    EXPECT_LT(smoother.get_value(), 0.5);
}

TEST(SmootherTest, ANewTargetTakesOnFromWhereTheOldOneGot) {
    Smoother smoother(10);
    smoother.set_target(0.2, 0);
    smoother.set_target(0.6, 0);

    // At 10 s the factor is at 0.453; from there it heads back down.
    smoother.set_target(0.2, 10000);
    const auto at_change = smoother.get_value();
    EXPECT_NEAR(at_change, 0.2 + 0.4 * (1 - std::exp(-1.0)), 1e-12);

    EXPECT_NEAR(smoother.step(20000), 0.2 + (at_change - 0.2) * std::exp(-1.0), 1e-12);
}

TEST(SmootherTest, ItArrives) {
    Smoother smoother(10);
    smoother.set_target(0.2, 0);
    smoother.set_target(0.6, 0);

    // Ten time constants are far closer than the snap.
    EXPECT_DOUBLE_EQ(smoother.step(100000), 0.6);
}

TEST(SmootherTest, NoTimeConstantTakesTheTargetAtOnce) {
    Smoother smoother(0);
    smoother.set_target(0.2, 0);
    smoother.set_target(0.6, 0);

    EXPECT_DOUBLE_EQ(smoother.step(0), 0.6);
}

TEST(SmootherTest, TheTimeConstantChanges) {
    Smoother smoother;
    smoother.set_time_constant(1);
    smoother.set_target(0, 0);
    smoother.set_target(1, 0);

    EXPECT_NEAR(smoother.step(1000), 1 - std::exp(-1.0), 1e-12);
    EXPECT_DOUBLE_EQ(smoother.get_target(), 1);
}

}  // namespace
