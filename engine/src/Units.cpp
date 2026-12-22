#include "battlesim/Units.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "battlesim/Random.h"
#include "battlesim/UnitContext.h"

namespace battlesim {

namespace {

/// Normalises @p v in place and stores its old length; returns false for a zero vector.
bool normalize(Vec2& v, float& length) {
    length = v.length();
    if (length > 0.f) {
        v /= length;
        return true;
    }
    return false;
}

constexpr float kPi = 3.14159265359f;

// Footprints match the sprites of the original game (1024 px textures scaled by
// 0.054 / 0.05 / 0.07), so units stop at the same distance from the arena edges.
constexpr UnitStats kInfantryStats{70.f, 15.f, 0.8f, 25.f, 2.0f, 0.85f, 0.2f, 55.3f};
constexpr UnitStats kArcherStats{50.f, 10.f, 0.7f, 300.f, 1.0f, 0.95f, 0.1f, 51.2f};
constexpr UnitStats kCavalryStats{80.f, 30.f, 2.0f, 35.f, 1.8f, 0.95f, 0.1f, 71.7f};

} // namespace

// ---- Infantry -----------------------------------------------------------------------

const UnitStats& Infantry::baseStats() { return kInfantryStats; }

Infantry::Infantry(UnitId id, Team team, Vec2 position)
    : Unit(id, UnitType::Infantry, team, position, kInfantryStats) {}

float Infantry::formationDefenseBonus(UnitContext& ctx) const {
    int nearbyInfantry = 0;
    for (const Unit* u : ctx.unitsInRadius(position(), kFormationRadius)) {
        if (u != this && u->team() == team() && u->type() == UnitType::Infantry) {
            ++nearbyInfantry;
        }
    }
    return std::min(static_cast<float>(nearbyInfantry) * kBonusPerAlly, kMaxDefenseBonus);
}

Vec2 Infantry::formationMove(UnitContext& ctx, Vec2 move) const {
    Vec2 average{};
    int allies = 0;
    for (const Unit* u : ctx.unitsInRadius(position(), kFormationRadius * 2.f)) {
        if (u != this && u->team() == team() && u->type() == UnitType::Infantry) {
            average += u->position();
            ++allies;
        }
    }
    if (allies == 0) return move;

    average /= static_cast<float>(allies);
    Vec2 toFormation = average - position();
    float length = 0.f;
    if (toFormation.length() > kFormationRadius && normalize(toFormation, length)) {
        // Blend the move towards the enemy with the move towards the formation
        // (same formula as the original game).
        return (move + toFormation) * 0.5f * speed();
    }
    return move;
}

void Infantry::onUpdate(UnitContext& ctx) {
    setDefense(baseStats().defense + formationDefenseBonus(ctx));

    Unit* enemy = ctx.findNearestEnemy(*this);
    if (!enemy) return;

    Vec2 move{};
    const float dist = distanceTo(enemy->position());
    if (dist <= attackRange()) {
        if (canAttack()) {
            if (tryHit(ctx.rng())) enemy->takeDamage(damage());
            resetAttackCooldown();
        }
    } else {
        Vec2 dir = enemy->position() - position();
        float length = 0.f;
        if (normalize(dir, length)) move = dir * speed();
    }

    move = formationMove(ctx, move);
    ctx.moveUnit(*this, move * tickScale(ctx));
    faceTowards(enemy->position().x - position().x);
}

// ---- Archer -------------------------------------------------------------------------

const UnitStats& Archer::baseStats() { return kArcherStats; }

Archer::Archer(UnitId id, Team team, Vec2 position)
    : Unit(id, UnitType::Archer, team, position, kArcherStats) {}

void Archer::onUpdate(UnitContext& ctx) {
    Unit* enemy = ctx.findNearestEnemy(*this);
    if (!enemy) return;

    const Vec2 target = enemy->position();
    Vec2 move{};
    Vec2 dir = target - position();
    float length = 0.f;
    if (normalize(dir, length)) {
        if (length < attackRange() * 0.5f) {
            move = -dir * speed();          // too close: back off
        } else if (length > attackRange() * 0.8f) {
            move = dir * speed();           // too far: approach
        }
        if (length <= attackRange() && canAttack()) {
            if (tryHit(ctx.rng())) ctx.spawnArrow(*this, target);
            resetAttackCooldown();
        }
    }

    ctx.moveUnit(*this, move * tickScale(ctx));
    faceTowards(enemy->position().x - position().x);
}

// ---- Cavalry ------------------------------------------------------------------------

const UnitStats& Cavalry::baseStats() { return kCavalryStats; }

Cavalry::Cavalry(UnitId id, Team team, Vec2 position)
    : Unit(id, UnitType::Cavalry, team, position, kCavalryStats),
      // Both teams start circling on the far side of their target. A common start angle
      // would send one team through the enemy and the other back, favouring one side.
      circlingAngle_(team == Team::Blue ? 0.f : kPi) {}

void Cavalry::startCharge(UnitContext& ctx, Vec2 target) {
    if (chargeCooldown_ > 0.f || charging_) return;
    charging_ = true;
    chargeTarget_ = target;
    Vec2 dir = target - position();
    float length = 0.f;
    if (normalize(dir, length)) {
        chargeTarget_ = clampToArena(target + dir * kChargeOvershoot, size() * 0.5f, ctx.arena());
    }
}

void Cavalry::endCharge() {
    charging_ = false;
    chargeCooldown_ = kChargeCooldown;
}

void Cavalry::updateCharge(UnitContext& ctx) {
    if (chargeCooldown_ > 0.f) chargeCooldown_ -= ctx.dt();
    if (charging_ && distanceTo(chargeTarget_) <= kChargeArrivalDistance) endCharge();
}

void Cavalry::onUpdate(UnitContext& ctx) {
    updateCharge(ctx);

    Unit* enemy = ctx.findNearestEnemy(*this);
    if (!enemy) return;

    Vec2 move{};
    float length = 0.f;
    const bool riding = charging_; // a charge started below moves from the next step on
    if (riding) {
        Vec2 dir = chargeTarget_ - position();
        // Never ride past the target, however long the step is.
        if (normalize(dir, length)) move = dir * std::min(kChargeSpeed, length / tickScale(ctx));
    } else {
        Vec2 dir = enemy->position() - position();
        if (normalize(dir, length)) {
            const float dist = length;
            if (dist <= attackRange()) {
                if (canAttack()) {
                    if (tryHit(ctx.rng())) enemy->takeDamage(damage());
                    resetAttackCooldown();
                }
                // Circle around the enemy.
                circlingAngle_ += kCirclingAngularSpeed * tickScale(ctx);
                const Vec2 circlePoint = clampToArena(
                    enemy->position() + Vec2{std::cos(circlingAngle_), std::sin(circlingAngle_)} *
                                            kCirclingRadius,
                    size() * 0.5f, ctx.arena());
                Vec2 toCircle = circlePoint - position();
                if (normalize(toCircle, length)) move = toCircle * speed();
            } else if (dist <= kChargeTriggerRange && chargeCooldown_ <= 0.f) {
                startCharge(ctx, enemy->position());
            } else {
                move = dir * speed();
            }
        }
    }

    const Vec2 before = position();
    ctx.moveUnit(*this, move * tickScale(ctx));
    // Another unit is in the way: stop charging and fight. Without this, two riders
    // charging at each other would push against one another forever.
    if (riding && distance(position(), before) < kChargeBlockedFraction * move.length() * tickScale(ctx)) {
        endCharge();
    }
    const float dx = position().x - before.x;
    if (dx != 0.f) setFacingRight(dx > 0.f); // cavalry faces where it rides
}

// ---- factory ------------------------------------------------------------------------

const UnitStats& statsFor(UnitType type) {
    switch (type) {
        case UnitType::Infantry: return kInfantryStats;
        case UnitType::Archer: return kArcherStats;
        case UnitType::Cavalry: return kCavalryStats;
    }
    throw std::invalid_argument("statsFor: unknown UnitType");
}

std::unique_ptr<Unit> makeUnit(UnitType type, UnitId id, Team team, Vec2 position) {
    switch (type) {
        case UnitType::Infantry: return std::make_unique<Infantry>(id, team, position);
        case UnitType::Archer: return std::make_unique<Archer>(id, team, position);
        case UnitType::Cavalry: return std::make_unique<Cavalry>(id, team, position);
    }
    throw std::invalid_argument("makeUnit: unknown UnitType");
}

} // namespace battlesim
