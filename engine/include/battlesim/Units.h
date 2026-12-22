#pragma once

#include <memory>

#include "battlesim/Unit.h"

namespace battlesim {

/**
 * @brief Infantry: sturdy melee unit that fights better in formation.
 *
 * Every allied infantryman within kFormationRadius adds 5% defense (up to
 * kMaxDefenseBonus). When allies are nearby but the unit has drifted away from their
 * centre, its movement is blended towards the formation.
 */
class Infantry final : public Unit {
public:
    static constexpr float kFormationRadius = 20.f;  ///< Radius for the defense bonus
    static constexpr float kBonusPerAlly = 0.05f;    ///< Defense per nearby ally
    static constexpr float kMaxDefenseBonus = 0.3f;  ///< Cap of the formation bonus

    /// Base statistics of the type.
    static const UnitStats& baseStats();

    /// Creates an infantryman; see Unit for the parameters.
    Infantry(UnitId id, Team team, Vec2 position);

private:
    void onUpdate(UnitContext& ctx) override;
    [[nodiscard]] float formationDefenseBonus(UnitContext& ctx) const;
    [[nodiscard]] Vec2 formationMove(UnitContext& ctx, Vec2 move) const;
};

/**
 * @brief Archer: fragile ranged unit that keeps its distance and shoots arrows.
 *
 * Retreats when the nearest enemy is closer than 50% of its range, approaches when
 * it is further than 80%, and shoots whenever the enemy is in range. A missed roll
 * means no arrow is fired.
 */
class Archer final : public Unit {
public:
    static constexpr float kArrowSpeed = 20.f; ///< px per reference tick

    /// Base statistics of the type.
    static const UnitStats& baseStats();

    /// Creates an archer; see Unit for the parameters.
    Archer(UnitId id, Team team, Vec2 position);

private:
    void onUpdate(UnitContext& ctx) override;
};

/**
 * @brief Cavalry: fast, hard-hitting unit that charges and circles its target.
 *
 * Out of melee range but within kChargeTriggerRange it charges 300 px past the enemy
 * at kChargeSpeed, then waits kChargeCooldown seconds before the next charge. A charge
 * blocked by another unit ends early. In melee range it attacks while circling the enemy at kCirclingRadius.
 */
class Cavalry final : public Unit {
public:
    static constexpr float kChargeSpeed = 3.f;          ///< px per reference tick
    static constexpr float kChargeCooldown = 3.f;       ///< s between charges
    static constexpr float kChargeOvershoot = 300.f;    ///< Charge goes this far past the target
    static constexpr float kChargeTriggerRange = 300.f; ///< Max distance to start a charge
    static constexpr float kChargeArrivalDistance = 5.f; ///< Charge ends this close to its target
    static constexpr float kChargeBlockedFraction = 0.1f; ///< Covering less than this part of a step ends the charge
    static constexpr float kCirclingRadius = 150.f;     ///< Radius of circling in melee
    static constexpr float kCirclingAngularSpeed = 0.02f; ///< rad per reference tick

    /// Base statistics of the type.
    static const UnitStats& baseStats();

    /// Creates a cavalryman; see Unit for the parameters.
    Cavalry(UnitId id, Team team, Vec2 position);

    /// True while a charge is in progress.
    [[nodiscard]] bool isCharging() const { return charging_; }
    /// Seconds until the next charge is allowed.
    [[nodiscard]] float chargeCooldown() const { return chargeCooldown_; }

private:
    void onUpdate(UnitContext& ctx) override;
    void startCharge(UnitContext& ctx, Vec2 target);
    void updateCharge(UnitContext& ctx);
    void endCharge();

    bool charging_ = false;
    float chargeCooldown_ = 0.f;
    Vec2 chargeTarget_{};
    float circlingAngle_; ///< Current angle on the circle around the enemy, rad
};

/// Base statistics for any unit type.
const UnitStats& statsFor(UnitType type);

/// Factory used by Battle: creates a unit of the requested type.
std::unique_ptr<Unit> makeUnit(UnitType type, UnitId id, Team team, Vec2 position);

} // namespace battlesim
