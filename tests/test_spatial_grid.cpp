#include <gtest/gtest.h>

#include <algorithm>
#include <limits>
#include <vector>

#include <battlesim/Random.h>
#include <battlesim/SpatialGrid.h>

using battlesim::Arena;
using battlesim::SpatialGrid;
using battlesim::UnitId;
using battlesim::Vec2;

namespace {

std::vector<Vec2> randomPoints(int n, Arena arena, std::uint32_t seed) {
    battlesim::Random rng(seed);
    std::vector<Vec2> pts;
    for (int i = 0; i < n; ++i) pts.push_back({rng.uniform(0.f, arena.width), rng.uniform(0.f, arena.height)});
    return pts;
}

} // namespace

TEST(SpatialGrid, InsertMoveRemove) {
    SpatialGrid grid({1000.f, 1000.f}, 100.f);
    EXPECT_EQ(grid.cellCount(), 100u);
    grid.insert(0, {10.f, 10.f});
    grid.insert(5, {950.f, 950.f});
    EXPECT_EQ(grid.size(), 2u);
    EXPECT_TRUE(grid.contains(5));
    EXPECT_FALSE(grid.contains(3));

    grid.move(0, {500.f, 500.f}); // crosses cells
    int found = 0;
    grid.forEachInRadius({500.f, 500.f}, 1.f, [&](UnitId id, Vec2 pos) {
        EXPECT_EQ(id, 0u);
        EXPECT_EQ(pos, Vec2(500.f, 500.f));
        ++found;
    });
    EXPECT_EQ(found, 1);

    grid.remove(0);
    grid.remove(0); // no-op
    EXPECT_EQ(grid.size(), 1u);
    EXPECT_FALSE(grid.contains(0));
    EXPECT_THROW(grid.insert(5, {1.f, 1.f}), std::logic_error);
    EXPECT_THROW(grid.move(0, {1.f, 1.f}), std::logic_error);
    EXPECT_THROW(SpatialGrid({10.f, 10.f}, 0.f), std::invalid_argument);
}

TEST(SpatialGrid, PointsOutsideArenaAreClampedToEdgeCells) {
    SpatialGrid grid({100.f, 100.f}, 10.f);
    grid.insert(1, {-50.f, 500.f});
    int found = 0;
    grid.forEachInRadius({-50.f, 500.f}, 1.f, [&](UnitId, Vec2) { ++found; });
    EXPECT_EQ(found, 1);
}

class SpatialGridVsBruteForce : public ::testing::TestWithParam<float> {};

TEST_P(SpatialGridVsBruteForce, RadiusQueryMatches) {
    const Arena arena{1400.f, 800.f};
    const auto pts = randomPoints(800, arena, 1);
    SpatialGrid grid(arena, GetParam());
    for (UnitId i = 0; i < pts.size(); ++i) grid.insert(i, pts[i]);

    const auto queries = randomPoints(50, arena, 2);
    for (const Vec2 q : queries) {
        for (float r : {5.f, 20.f, 75.f, 300.f}) {
            std::vector<UnitId> expected;
            for (UnitId i = 0; i < pts.size(); ++i) {
                if (battlesim::distanceSquared(pts[i], q) <= r * r) expected.push_back(i);
            }
            std::vector<UnitId> actual;
            grid.forEachInRadius(q, r, [&](UnitId id, Vec2) { actual.push_back(id); });
            std::sort(actual.begin(), actual.end());
            ASSERT_EQ(actual, expected);
        }
    }
}

TEST_P(SpatialGridVsBruteForce, NearestMatchesWithPredicate) {
    const Arena arena{1400.f, 800.f};
    const auto pts = randomPoints(600, arena, 3);
    SpatialGrid grid(arena, GetParam());
    for (UnitId i = 0; i < pts.size(); ++i) grid.insert(i, pts[i]);

    auto odd = [](UnitId id) { return id % 2 == 1; };
    for (const Vec2 q : randomPoints(100, arena, 4)) {
        UnitId expected = 0;
        float best = std::numeric_limits<float>::max();
        for (UnitId i = 0; i < pts.size(); ++i) {
            const float d2 = battlesim::distanceSquared(pts[i], q);
            if (odd(i) && d2 < best) {
                best = d2;
                expected = i;
            }
        }
        float d2 = 0.f;
        const auto actual = grid.findNearest(q, odd, &d2);
        ASSERT_TRUE(actual.has_value());
        ASSERT_EQ(*actual, expected);
        ASSERT_FLOAT_EQ(d2, best);
    }
}

INSTANTIATE_TEST_SUITE_P(CellSizes, SpatialGridVsBruteForce, ::testing::Values(7.f, 50.f, 200.f, 5000.f));

TEST(SpatialGrid, NearestReturnsNulloptWhenNothingMatches) {
    SpatialGrid grid({100.f, 100.f}, 10.f);
    EXPECT_FALSE(grid.findNearest({1.f, 1.f}, [](UnitId) { return true; }).has_value());
    grid.insert(0, {50.f, 50.f});
    EXPECT_FALSE(grid.findNearest({1.f, 1.f}, [](UnitId) { return false; }).has_value());
}

TEST(SpatialGrid, NearestTieGoesToLowerId) {
    SpatialGrid grid({100.f, 100.f}, 10.f);
    grid.insert(7, {60.f, 50.f});
    grid.insert(3, {40.f, 50.f});
    const auto id = grid.findNearest({50.f, 50.f}, [](UnitId) { return true; });
    ASSERT_TRUE(id.has_value());
    EXPECT_EQ(*id, 3u);
}
