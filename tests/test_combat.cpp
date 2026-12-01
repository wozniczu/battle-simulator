#include <gtest/gtest.h>

#include <battlesim/Battle.h>
#include <battlesim/Units.h>

using namespace battlesim;

TEST(Combat, DamageIsReducedByDefense) {
    Infantry inf(0, Team::Blue, {100.f, 100.f}); // defense 0.2, 70 hp
    inf.takeDamage(10.f);
    EXPECT_FLOAT_EQ(inf.health(), 70.f - 8.f);
    EXPECT_TRUE(inf.isAlive());

    Archer archer(1, Team::Red, {200.f, 100.f}); // defense 0.1, 50 hp
    archer.takeDamage(10.f);
    EXPECT_FLOAT_EQ(archer.health(), 41.f);
}

TEST(Combat, LethalDamageKillsAndClampsHealth) {
    Cavalry cav(0, Team::Blue, {100.f, 100.f}); // 80 hp, defense 0.1
    cav.takeDamage(1000.f);
    EXPECT_FALSE(cav.isAlive());
    EXPECT_FLOAT_EQ(cav.health(), 0.f);

    cav.takeDamage(10.f); // dead units ignore further damage
    EXPECT_FLOAT_EQ(cav.health(), 0.f);
}

TEST(Combat, NegativeDamageIsIgnored) {
    Infantry inf(0, Team::Blue, {100.f, 100.f});
    inf.takeDamage(-50.f);
    EXPECT_FLOAT_EQ(inf.health(), inf.maxHealth());
}

TEST(Combat, StatsMatchOriginalGame) {
    EXPECT_FLOAT_EQ(statsFor(UnitType::Infantry).maxHealth, 70.f);
    EXPECT_FLOAT_EQ(statsFor(UnitType::Infantry).damage, 15.f);
    EXPECT_FLOAT_EQ(statsFor(UnitType::Archer).attackRange, 300.f);
    EXPECT_FLOAT_EQ(statsFor(UnitType::Cavalry).speed, 2.f);
    EXPECT_FLOAT_EQ(statsFor(UnitType::Cavalry).damage, 30.f);
}

TEST(Combat, MeleeAttackStartsCooldown) {
    Battle battle({1400.f, 800.f}, 1);
    const UnitId a = battle.addUnit(UnitType::Infantry, Team::Blue, {500.f, 400.f});
    const UnitId b = battle.addUnit(UnitType::Infantry, Team::Red, {520.f, 400.f}); // in range (25)
    battle.step();
    // Both attacked (hit or miss) and now wait 1 / attackSpeed = 0.5 s.
    EXPECT_FLOAT_EQ(battle.unit(a).attackCooldown(), 0.5f);
    EXPECT_FLOAT_EQ(battle.unit(b).attackCooldown(), 0.5f);
}

TEST(Combat, MeleeDuelEndsWithOneSurvivor) {
    Battle battle({1400.f, 800.f}, 3);
    battle.addUnit(UnitType::Cavalry, Team::Blue, {600.f, 400.f});
    battle.addUnit(UnitType::Infantry, Team::Red, {800.f, 400.f});
    for (int i = 0; i < 60 * 120 && !battle.isFinished(); ++i) battle.step();
    ASSERT_TRUE(battle.isFinished());
    EXPECT_NE(battle.outcome(), Outcome::Draw);
    EXPECT_EQ(battle.aliveCount(Team::Blue) + battle.aliveCount(Team::Red), 1u);
}

TEST(Combat, InfantryFormationRaisesDefense) {
    Battle battle({1400.f, 800.f}, 1);
    const UnitId self = battle.addUnit(UnitType::Infantry, Team::Blue, {300.f, 400.f});
    battle.addUnit(UnitType::Infantry, Team::Blue, {315.f, 400.f});
    battle.addUnit(UnitType::Infantry, Team::Blue, {300.f, 415.f});
    battle.addUnit(UnitType::Archer, Team::Blue, {285.f, 400.f}); // not infantry: no bonus
    battle.addUnit(UnitType::Infantry, Team::Red, {1200.f, 400.f});
    battle.step(); // the bonus is computed at the start of the unit's update
    EXPECT_FLOAT_EQ(battle.unit(self).defense(), 0.2f + 2 * Infantry::kBonusPerAlly);
}

TEST(Combat, FormationBonusIsCapped) {
    Battle battle({1400.f, 800.f}, 1);
    const UnitId self = battle.addUnit(UnitType::Infantry, Team::Blue, {300.f, 400.f});
    for (int i = 0; i < 8; ++i) {
        battle.addUnit(UnitType::Infantry, Team::Blue, {295.f + static_cast<float>(i) * 1.5f, 410.f});
    }
    battle.addUnit(UnitType::Infantry, Team::Red, {1200.f, 400.f});
    battle.step();
    EXPECT_FLOAT_EQ(battle.unit(self).defense(), 0.2f + Infantry::kMaxDefenseBonus);
}

TEST(Combat, ArcherShootsArrowsThatDamageEnemies) {
    Battle battle({1400.f, 800.f}, 5);
    battle.addUnit(UnitType::Archer, Team::Blue, {100.f, 400.f});
    const UnitId target = battle.addUnit(UnitType::Infantry, Team::Red, {350.f, 400.f}); // 250 px away

    bool sawArrow = false;
    for (int i = 0; i < 60 * 10 && battle.unit(target).health() == battle.unit(target).maxHealth(); ++i) {
        battle.step();
        sawArrow = sawArrow || !battle.arrows().empty();
        for (const Arrow& a : battle.arrows()) EXPECT_EQ(a.team, Team::Blue);
    }
    EXPECT_TRUE(sawArrow);
    EXPECT_LT(battle.unit(target).health(), battle.unit(target).maxHealth());
}

TEST(Combat, ArrowsDoNotOutliveTheArena) {
    // Long battle with many archers: arrows that miss must be discarded at the edge,
    // so the number in flight stays bounded.
    BattleConfig cfg;
    cfg.blue = {0, 40, 0};
    cfg.red = {0, 40, 0};
    cfg.seed = 9;
    Battle battle(cfg);
    for (int i = 0; i < 60 * 60 && !battle.isFinished(); ++i) {
        battle.step();
        ASSERT_LT(battle.arrows().size(), 400u);
        for (const Arrow& a : battle.arrows()) {
            ASSERT_GE(a.position.x, 0.f);
            ASSERT_LE(a.position.x, battle.arena().width);
        }
    }
}
