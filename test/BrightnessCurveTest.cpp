// The brightness curve: the room's factor at a lux, interpolated over the logarithm of the lux and
// flat beyond both ends (docs/design.md, "The brightness").

#include <gtest/gtest.h>

#include <vector>

#include "brightness/BrightnessCurve.h"

namespace {

const std::vector<CurvePoint> CURVE = {{1, 0.15}, {100, 0.35}, {1000, 0.6}};

TEST(BrightnessCurveTest, ThePointsThemselves) {
    EXPECT_DOUBLE_EQ(curve_factor(CURVE, 1), 0.15);
    EXPECT_DOUBLE_EQ(curve_factor(CURVE, 100), 0.35);
    EXPECT_DOUBLE_EQ(curve_factor(CURVE, 1000), 0.6);
}

TEST(BrightnessCurveTest, BetweenPointsOverTheLogarithm) {
    // 10 lx is halfway from 1 to 100 lx on a logarithmic scale.
    EXPECT_NEAR(curve_factor(CURVE, 10), 0.25, 1e-12);
    // And 316 lx, about, halfway from 100 to 1000.
    EXPECT_NEAR(curve_factor(CURVE, 316.227766016838), 0.475, 1e-12);
    // A quarter of the way from 1 to 100.
    EXPECT_NEAR(curve_factor(CURVE, 3.16227766016838), 0.2, 1e-12);
}

TEST(BrightnessCurveTest, RisesWithTheLux) {
    auto previous = curve_factor(CURVE, 0.5);
    for (double lux = 0.6; lux < 2000; lux *= 1.1) {
        const auto factor = curve_factor(CURVE, lux);
        EXPECT_GE(factor, previous) << lux;
        previous = factor;
    }
}

TEST(BrightnessCurveTest, FlatBelowTheFirstPoint) {
    EXPECT_DOUBLE_EQ(curve_factor(CURVE, 0.5), 0.15);
    EXPECT_DOUBLE_EQ(curve_factor(CURVE, 0.001), 0.15);
}

TEST(BrightnessCurveTest, TheDarkTakesTheFirstPoint) {
    // The LDR reads 0 lx in the dark, where the logarithm has no value.
    EXPECT_DOUBLE_EQ(curve_factor(CURVE, 0), 0.15);
    EXPECT_DOUBLE_EQ(curve_factor(CURVE, -1), 0.15);
}

TEST(BrightnessCurveTest, FlatAboveTheLastPoint) {
    EXPECT_DOUBLE_EQ(curve_factor(CURVE, 1001), 0.6);
    EXPECT_DOUBLE_EQ(curve_factor(CURVE, 100000), 0.6);
}

TEST(BrightnessCurveTest, OnePointIsFlat) {
    const std::vector<CurvePoint> curve = {{50, 0.3}};

    EXPECT_DOUBLE_EQ(curve_factor(curve, 0), 0.3);
    EXPECT_DOUBLE_EQ(curve_factor(curve, 50), 0.3);
    EXPECT_DOUBLE_EQ(curve_factor(curve, 5000), 0.3);
}

TEST(BrightnessCurveTest, ACurveMayFall) {
    const std::vector<CurvePoint> curve = {{1, 0.5}, {100, 0.1}};

    EXPECT_NEAR(curve_factor(curve, 10), 0.3, 1e-12);
}

TEST(BrightnessCurveTest, Described) { EXPECT_EQ(describe_curve(CURVE), "1 lx 0.15, 100 lx 0.35, 1000 lx 0.6"); }

}  // namespace
