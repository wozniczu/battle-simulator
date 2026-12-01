#include <gtest/gtest.h>

#include <battlesim/Types.h>
#include <battlesim/Vec2.h>

using battlesim::Vec2;

TEST(Vec2, Arithmetic) {
    const Vec2 a{1.f, 2.f};
    const Vec2 b{3.f, -4.f};
    EXPECT_EQ(a + b, Vec2(4.f, -2.f));
    EXPECT_EQ(a - b, Vec2(-2.f, 6.f));
    EXPECT_EQ(a * 2.f, Vec2(2.f, 4.f));
    EXPECT_EQ(2.f * a, Vec2(2.f, 4.f));
    EXPECT_EQ(b / 2.f, Vec2(1.5f, -2.f));
    EXPECT_EQ(-a, Vec2(-1.f, -2.f));

    Vec2 c = a;
    c += b;
    c *= 0.5f;
    EXPECT_EQ(c, Vec2(2.f, -1.f));
}

TEST(Vec2, LengthAndDistance) {
    EXPECT_FLOAT_EQ(Vec2(3.f, 4.f).length(), 5.f);
    EXPECT_FLOAT_EQ(Vec2(3.f, 4.f).lengthSquared(), 25.f);
    EXPECT_FLOAT_EQ(battlesim::distance({1.f, 1.f}, {4.f, 5.f}), 5.f);
    EXPECT_FLOAT_EQ(battlesim::distanceSquared({1.f, 1.f}, {4.f, 5.f}), 25.f);
}

TEST(Vec2, ClampToArena) {
    const battlesim::Arena arena{100.f, 50.f};
    EXPECT_EQ(battlesim::clampToArena({-10.f, 60.f}, 5.f, arena), Vec2(5.f, 45.f));
    EXPECT_EQ(battlesim::clampToArena({50.f, 25.f}, 5.f, arena), Vec2(50.f, 25.f));
}
