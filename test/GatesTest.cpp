// The gates on the brightness line in the log and on the lux Home Assistant hears
// (docs/design.md, "The calibration log line" and "Home Assistant").

#include <gtest/gtest.h>

#include "brightness/BrightnessLogGate.h"
#include "brightness/LuxPublishGate.h"

namespace {

TEST(BrightnessLogGateTest, TheFirstLineGoesOut) {
    BrightnessLogGate gate;

    EXPECT_TRUE(gate.check(0, std::nullopt, 0.15, 0.15));
}

TEST(BrightnessLogGateTest, OnceAMinuteWithoutAChange) {
    BrightnessLogGate gate;
    gate.check(0, 50.0, 0.3, 0.3);

    EXPECT_FALSE(gate.check(30000, 50.0, 0.3, 0.3));
    EXPECT_FALSE(gate.check(59999, 50.0, 0.3, 0.3));
    EXPECT_TRUE(gate.check(60000, 50.0, 0.3, 0.3));
    EXPECT_FALSE(gate.check(60001, 50.0, 0.3, 0.3));
    EXPECT_TRUE(gate.check(120000, 50.0, 0.3, 0.3));
}

TEST(BrightnessLogGateTest, ALuxChangeOf10PercentGoesOut) {
    BrightnessLogGate gate;
    gate.check(0, 50.0, 0.3, 0.3);

    EXPECT_FALSE(gate.check(10000, 54.0, 0.3, 0.3));
    EXPECT_TRUE(gate.check(10000, 56.0, 0.3, 0.3));
    // Measured from the line's lux, down as well as up.
    EXPECT_FALSE(gate.check(20000, 51.0, 0.3, 0.3));
    EXPECT_TRUE(gate.check(20000, 50.0, 0.3, 0.3));
}

TEST(BrightnessLogGateTest, ALuxChangeUnder1LuxStaysHome) {
    BrightnessLogGate gate;
    gate.check(0, 0.5, 0.15, 0.15);

    // Far over 10 %, but the dark's noise.
    EXPECT_FALSE(gate.check(10000, 1.2, 0.15, 0.15));
    EXPECT_TRUE(gate.check(10000, 1.5, 0.15, 0.15));
}

TEST(BrightnessLogGateTest, AFactorChangeGoesOut) {
    BrightnessLogGate gate;
    gate.check(0, 50.0, 0.3, 0.3);

    EXPECT_FALSE(gate.check(10000, 50.0, 0.3, 0.309));
    EXPECT_TRUE(gate.check(10000, 50.0, 0.3, 0.31));
    EXPECT_TRUE(gate.check(20000, 50.0, 0.32, 0.31));
}

TEST(BrightnessLogGateTest, NotWithin5Seconds) {
    BrightnessLogGate gate;
    gate.check(0, 50.0, 0.3, 0.3);

    EXPECT_FALSE(gate.check(4999, 500.0, 0.6, 0.6));
    EXPECT_TRUE(gate.check(5000, 500.0, 0.6, 0.6));
}

TEST(BrightnessLogGateTest, TheFirstReadingGoesOut) {
    BrightnessLogGate gate;
    gate.check(0, std::nullopt, 0.15, 0.15);

    EXPECT_TRUE(gate.check(5000, 0.0, 0.15, 0.15));
}

TEST(LuxPublishGateTest, NothingWithoutAReading) {
    LuxPublishGate gate;

    EXPECT_FALSE(gate.check(0));
    EXPECT_FALSE(gate.get_latest().has_value());
}

TEST(LuxPublishGateTest, TheFirstReadingGoesOut) {
    LuxPublishGate gate;
    gate.reading(12);

    EXPECT_TRUE(gate.check(0));
    EXPECT_FALSE(gate.check(0));
}

TEST(LuxPublishGateTest, AChangeOf5PercentGoesOut) {
    LuxPublishGate gate;
    gate.reading(100);
    gate.check(0);

    gate.reading(104);
    EXPECT_FALSE(gate.check(10000));
    gate.reading(94);
    EXPECT_TRUE(gate.check(10000));
}

TEST(LuxPublishGateTest, AChangeUnder1LuxStaysHome) {
    LuxPublishGate gate;
    gate.reading(2);
    gate.check(0);

    gate.reading(2.9);
    EXPECT_FALSE(gate.check(10000));
    gate.reading(3);
    EXPECT_TRUE(gate.check(10000));
}

TEST(LuxPublishGateTest, AChangeWithin5SecondsWaits) {
    LuxPublishGate gate;
    gate.reading(100);
    gate.check(0);

    gate.reading(200);
    EXPECT_FALSE(gate.check(1000));
    EXPECT_FALSE(gate.check(4999));
    EXPECT_TRUE(gate.check(5000));
}

TEST(LuxPublishGateTest, AStateSentForAnotherReasonCounts) {
    LuxPublishGate gate;
    gate.reading(100);
    gate.published(0);

    EXPECT_FALSE(gate.check(10000));

    gate.reading(200);
    gate.published(10000);
    EXPECT_FALSE(gate.check(20000));
}

}  // namespace
