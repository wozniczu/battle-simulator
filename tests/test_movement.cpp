#include <gtest/gtest.h>

#include <battlesim/Battle.h>
#include <battlesim/Units.h>

using namespace battlesim;

namespace {
constexpr Arena kArena{1400.f, 800.f};
}

TEST(Movement, InfantryAdvancesTowardsEnemyAtItsSpeed) {
    Battle battle(kArena, 1);
    const UnitId inf = battle.addUnit(UnitType::Infantry, Team::Blue, {200.f, 400.f});
    battle.addUnit(UnitType::Infantry, Team::Red, {1200.f, 400.f});
    battle.step(); // one reference tick
    EXPECT_NEAR(battle.unit(inf).position().x, 200.f + 0.8f, 1e-4f);
    EXPECT_NEAR(battle.unit(inf).position().y, 400.f, 1e-4f);
    EXPECT_TRUE(battle.unit(inf).facingRight());
    EXPECT_NEAR(battle.unit(inf).velocity().x, 0.8f * 60.f, 1e-2f); // px/s
}

TEST(Movement, DisplacementScalesWithDt) {
    Battle slow(kArena, 1);
    Battle fast(kArena, 1);
    for (Battle* b : {&slow, &fast}) {
        b->addUnit(UnitType::Cavalry, Team::Blue, {100.f, 400.f});
        b->addUnit(UnitType::Infantry, Team::Red, {1300.f, 400.f});
    }
    slow.step(1.f / 60.f);
    fast.step(1.f / 30.f);
    const float dSlow = slow.unit(0).position().x - 100.f;
    const float dFast = fast.unit(0).position().x - 100.f;
    EXPECT_NEAR(dSlow, 2.f, 1e-4f);
    EXPECT_NEAR(dFast, 2.f * dSlow, 1e-4f);
}

TEST(Movement, ArcherKeepsDistance) {
    Battle battle(kArena, 1);
    const UnitId archer = battle.addUnit(UnitType::Archer, Team::Blue, {600.f, 400.f});
    battle.addUnit(UnitType::Infantry, Team::Red, {700.f, 400.f}); // 100 < 0.5 * range
    battle.step();
    EXPECT_LT(battle.unit(archer).position().x, 600.f); // retreats
    EXPECT_TRUE(battle.unit(archer).facingRight());      // but keeps looking at the enemy
}

TEST(Movement, CavalryChargesWhenEnemyIsNear) {
    Battle battle(kArena, 1);
    const UnitId cav = battle.addUnit(UnitType::Cavalry, Team::Blue, {500.f, 400.f});
    battle.addUnit(UnitType::Infantry, Team::Red, {700.f, 400.f}); // 200 px: charge range
    battle.step();
    const auto& c = static_cast<const Cavalry&>(battle.unit(cav));
    ASSERT_TRUE(c.isCharging());
    const float before = c.position().x;
    battle.step();
    EXPECT_NEAR(c.position().x - before, Cavalry::kChargeSpeed, 1e-3f);
}

TEST(Movement, BlockedChargeEnds) {
    // Two riders charging head-on stop each other; they must fight instead of pushing.
    Battle battle(kArena, 1);
    const UnitId a = battle.addUnit(UnitType::Cavalry, Team::Blue, {600.f, 400.f});
    const UnitId b = battle.addUnit(UnitType::Cavalry, Team::Red, {800.f, 400.f});
    battle.step();
    ASSERT_TRUE(static_cast<const Cavalry&>(battle.unit(a)).isCharging());
    for (int i = 0; i < 60 * 3; ++i) battle.step();
    EXPECT_FALSE(static_cast<const Cavalry&>(battle.unit(a)).isCharging());
    EXPECT_FALSE(static_cast<const Cavalry&>(battle.unit(b)).isCharging());
}

TEST(Movement, ChargeStopsAtItsTargetWithLongSteps) {
    Battle battle(kArena, 1);
    const UnitId cav = battle.addUnit(UnitType::Cavalry, Team::Blue, {200.f, 400.f});
    battle.addUnit(UnitType::Infantry, Team::Red, {400.f, 500.f});
    const auto& c = static_cast<const Cavalry&>(battle.unit(cav));
    battle.step(0.5f); // 90 px of charge per step, far more than kChargeArrivalDistance
    ASSERT_TRUE(c.isCharging());
    for (int i = 0; i < 10; ++i) battle.step(0.5f);
    EXPECT_FALSE(c.isCharging());
}

TEST(Movement, UnitsStayInsideArena) {
    Battle battle(kArena, 1);
    const UnitId outside = battle.addUnit(UnitType::Infantry, Team::Blue, {-100.f, 5000.f});
    battle.addUnit(UnitType::Archer, Team::Red, {1390.f, 10.f});
    const float half = statsFor(UnitType::Infantry).size / 2.f;
    EXPECT_FLOAT_EQ(battle.unit(outside).position().x, half);
    EXPECT_FLOAT_EQ(battle.unit(outside).position().y, kArena.height - half);

    for (int i = 0; i < 600; ++i) battle.step();
    battle.forEachUnit([&](const Unit& u) {
        const float h = u.size() / 2.f;
        EXPECT_GE(u.position().x, h);
        EXPECT_LE(u.position().x, kArena.width - h);
        EXPECT_GE(u.position().y, h);
        EXPECT_LE(u.position().y, kArena.height - h);
    });
}

TEST(Movement, OverlappingUnitsArePushedApart) {
    Battle battle(kArena, 1);
    const UnitId a = battle.addUnit(UnitType::Archer, Team::Blue, {400.f, 400.f});
    const UnitId b = battle.addUnit(UnitType::Archer, Team::Blue, {400.f, 400.f}); // same spot
    battle.addUnit(UnitType::Infantry, Team::Red, {1300.f, 400.f});
    battle.step();
    const float d = distance(battle.unit(a).position(), battle.unit(b).position());
    EXPECT_GE(d, 2.f * Unit::kCollisionRadius - 1e-3f);
}
