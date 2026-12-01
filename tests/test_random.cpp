#include <gtest/gtest.h>

#include <battlesim/Random.h>

using battlesim::Random;

TEST(Random, SameSeedGivesSameSequence) {
    Random a(123);
    Random b(123);
    for (int i = 0; i < 1000; ++i) {
        ASSERT_EQ(a.uniform01(), b.uniform01());
    }
}

TEST(Random, DifferentSeedsDiffer) {
    Random a(1);
    Random b(2);
    int equal = 0;
    for (int i = 0; i < 100; ++i) equal += a.uniform01() == b.uniform01() ? 1 : 0;
    EXPECT_LT(equal, 5);
}

TEST(Random, KnownValueIsPortable) {
    // std::mt19937 output is fixed by the standard (10000th value of seed 5489 is
    // 4123659995), and uniform01 is hand-written, so this holds on every compiler.
    Random r(5489);
    for (int i = 0; i < 9999; ++i) (void)r.uniform01();
    EXPECT_FLOAT_EQ(r.uniform01(), static_cast<float>(4123659995u >> 8) / 16777216.f);
}

TEST(Random, RangesAndChance) {
    Random r(7);
    for (int i = 0; i < 10000; ++i) {
        const float u = r.uniform01();
        ASSERT_GE(u, 0.f);
        ASSERT_LT(u, 1.f);
        const float v = r.uniform(-5.f, 5.f);
        ASSERT_GE(v, -5.f);
        ASSERT_LT(v, 5.f);
        ASSERT_FALSE(r.chance(0.f));
        ASSERT_TRUE(r.chance(1.f));
    }
}

TEST(Random, ChanceMatchesProbability) {
    Random r(99);
    int hits = 0;
    constexpr int kTrials = 100000;
    for (int i = 0; i < kTrials; ++i) hits += r.chance(0.85f) ? 1 : 0;
    EXPECT_NEAR(static_cast<double>(hits) / kTrials, 0.85, 0.01);
}
