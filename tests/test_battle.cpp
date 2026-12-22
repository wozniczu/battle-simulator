#include <gtest/gtest.h>

#include <battlesim/Battle.h>

using namespace battlesim;

namespace {

BattleConfig standardConfig(std::uint32_t seed) {
    BattleConfig cfg;
    cfg.blue = {10, 10, 10};
    cfg.red = {10, 10, 10};
    cfg.seed = seed;
    return cfg;
}

void expectSameState(const Battle& a, const Battle& b) {
    ASSERT_EQ(a.unitCount(), b.unitCount());
    for (UnitId id = 0; id < a.unitCount(); ++id) {
        ASSERT_EQ(a.unit(id).position(), b.unit(id).position()) << "unit " << id;
        ASSERT_EQ(a.unit(id).health(), b.unit(id).health()) << "unit " << id;
        ASSERT_EQ(a.unit(id).isAlive(), b.unit(id).isAlive()) << "unit " << id;
    }
    ASSERT_EQ(a.arrows().size(), b.arrows().size());
    ASSERT_EQ(a.outcome(), b.outcome());
}

} // namespace

TEST(Battle, DeploysArmiesInTheirZones) {
    const Battle battle(standardConfig(1));
    EXPECT_EQ(battle.unitCount(), 60u);
    EXPECT_EQ(battle.aliveCount(Team::Blue), 30u);
    EXPECT_EQ(battle.aliveCount(Team::Red), 30u);
    battle.forEachUnit([](const Unit& u) {
        if (u.team() == Team::Blue) {
            EXPECT_GE(u.position().x, 50.f);
            EXPECT_LT(u.position().x, 400.f);
        } else {
            EXPECT_GE(u.position().x, 1000.f);
            EXPECT_LT(u.position().x, 1350.f);
        }
        EXPECT_GE(u.position().y, 100.f);
        EXPECT_LT(u.position().y, 700.f);
    });
}

TEST(Battle, SameSeedGivesIdenticalBattle) {
    Battle a(standardConfig(2024));
    Battle b(standardConfig(2024));
    for (int i = 0; i < 60 * 20; ++i) {
        a.step();
        b.step();
    }
    expectSameState(a, b);
}

TEST(Battle, DifferentSeedsGiveDifferentBattles) {
    const Battle a(standardConfig(1));
    const Battle b(standardConfig(2));
    EXPECT_NE(a.unit(0).position(), b.unit(0).position());
}

TEST(Battle, SpatialGridGivesSameResultAsBruteForce) {
    BattleConfig grid = standardConfig(77);
    grid.blue = {30, 30, 30};
    grid.red = {30, 30, 30};
    BattleConfig brute = grid;
    brute.gridCellSize = 100000.f; // a single cell: every query scans all units
    Battle a(grid);
    Battle b(brute);
    for (int i = 0; i < 60 * 15; ++i) {
        a.step();
        b.step();
    }
    expectSameState(a, b);
}

TEST(Battle, RunsToCompletion) {
    Battle battle(standardConfig(42));
    while (!battle.isFinished() && battle.elapsedTime() < 600.0) battle.step();
    ASSERT_TRUE(battle.isFinished());
    switch (battle.outcome()) {
        case Outcome::BlueWins:
            EXPECT_GT(battle.aliveCount(Team::Blue), 0u);
            EXPECT_EQ(battle.aliveCount(Team::Red), 0u);
            break;
        case Outcome::RedWins:
            EXPECT_EQ(battle.aliveCount(Team::Blue), 0u);
            EXPECT_GT(battle.aliveCount(Team::Red), 0u);
            break;
        default:
            EXPECT_EQ(battle.aliveCount(Team::Blue) + battle.aliveCount(Team::Red), 0u);
    }
    // Further steps change nothing.
    const auto steps = battle.stepCount();
    battle.step();
    EXPECT_EQ(battle.stepCount(), steps);
}

TEST(Battle, CavalryDuelsAlwaysFinish) {
    for (std::uint32_t seed = 1; seed <= 200; ++seed) {
        BattleConfig cfg;
        cfg.blue = cfg.red = {0, 0, 1};
        cfg.seed = seed;
        Battle battle(cfg);
        while (!battle.isFinished() && battle.elapsedTime() < 120.0) battle.step();
        ASSERT_TRUE(battle.isFinished()) << "seed " << seed;
    }
}

TEST(Battle, EqualArmiesHaveSimilarChances) {
    constexpr int kBattles = 400;
    int blueWins = 0;
    for (std::uint32_t seed = 1; seed <= kBattles; ++seed) {
        BattleConfig cfg;
        cfg.blue = cfg.red = {0, 0, 10};
        cfg.seed = seed;
        Battle battle(cfg);
        while (!battle.isFinished() && battle.elapsedTime() < 120.0) battle.step();
        blueWins += battle.outcome() == Outcome::BlueWins ? 1 : 0;
    }
    // Four standard deviations of a fair coin: +/- 40 wins.
    EXPECT_NEAR(blueWins, kBattles / 2, 40);
}

TEST(Battle, OutcomeOfOneSidedOrEmptyBattles) {
    Battle empty({1400.f, 800.f}, 0);
    EXPECT_EQ(empty.outcome(), Outcome::Ongoing);

    BattleConfig onlyBlue;
    onlyBlue.blue = {1, 0, 0};
    EXPECT_EQ(Battle(onlyBlue).outcome(), Outcome::BlueWins);

    BattleConfig onlyRed;
    onlyRed.red = {0, 2, 0};
    EXPECT_EQ(Battle(onlyRed).outcome(), Outcome::RedWins);
}

TEST(Battle, NonPositiveDtIsIgnored) {
    Battle battle(standardConfig(1));
    const Vec2 before = battle.unit(0).position();
    battle.step(0.f);
    battle.step(-1.f);
    EXPECT_EQ(battle.stepCount(), 0u);
    EXPECT_EQ(battle.unit(0).position(), before);
}

TEST(Battle, DeadUnitsLeaveTheSpatialIndex) {
    Battle battle(standardConfig(42));
    while (!battle.isFinished()) battle.step();
    EXPECT_EQ(battle.grid(Team::Blue).size(), battle.aliveCount(Team::Blue));
    EXPECT_EQ(battle.grid(Team::Red).size(), battle.aliveCount(Team::Red));
}
