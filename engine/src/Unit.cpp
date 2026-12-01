#include "battlesim/Unit.h"

#include "battlesim/Random.h"
#include "battlesim/UnitContext.h"

namespace battlesim {

Unit::Unit(UnitId id, UnitType type, Team team, Vec2 position, const UnitStats& stats)
    : id_(id),
      type_(type),
      team_(team),
      stats_(stats),
      position_(position),
      health_(stats.maxHealth),
      defense_(stats.defense),
      facingRight_(team == Team::Blue) {}

void Unit::update(UnitContext& ctx) {
    if (!alive_) return;
    if (attackCooldown_ > 0.f) {
        attackCooldown_ -= ctx.dt();
    }
    onUpdate(ctx);
}

void Unit::takeDamage(float rawDamage) {
    if (!alive_ || rawDamage <= 0.f) return;
    health_ -= rawDamage * (1.f - defense_);
    if (health_ <= 0.f) {
        health_ = 0.f;
        alive_ = false;
    }
}

bool Unit::tryHit(Random& rng) const { return rng.chance(stats_.hitChance); }

float Unit::tickScale(const UnitContext& ctx) { return ctx.dt() * kReferenceTickRate; }

} // namespace battlesim
