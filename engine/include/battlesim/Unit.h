#pragma once

#include "battlesim/Types.h"
#include "battlesim/Vec2.h"

namespace battlesim {

class Random;
class UnitContext;

/**
 * @brief Static combat parameters of a unit type.
 *
 * Movement speeds are expressed in pixels per *reference tick* (1/60 s), exactly as
 * in the original game; Unit::tickScale() converts them for an arbitrary `dt`.
 */
struct UnitStats {
    float maxHealth;    ///< Starting health
    float damage;       ///< Damage per successful hit (before the target's defense)
    float speed;        ///< Movement speed, px per reference tick
    float attackRange;  ///< Distance at which the unit can attack
    float attackSpeed;  ///< Attacks per second
    float hitChance;    ///< Probability [0, 1] that an attack lands
    float defense;      ///< Fraction [0, 1) of incoming damage that is blocked
    float size;         ///< Edge of the unit's square footprint, px (used for arena bounds)
};

/**
 * @brief Abstract base of all units in the simulation.
 *
 * A unit holds only simulation state; it knows nothing about textures or windows.
 * Behaviour is implemented by subclasses in onUpdate(), which interacts with the rest
 * of the battle exclusively through UnitContext (nearest-enemy queries, movement with
 * collision resolution, spawning arrows, randomness).
 *
 * Positions are unit centres. Only Battle may change a unit's position, so its
 * spatial index always stays in sync.
 */
class Unit {
public:
    /// Radius used for unit-vs-unit collision resolution.
    static constexpr float kCollisionRadius = 10.f;
    /// The original game advanced exactly one tick per 1/60 s.
    static constexpr float kReferenceTickRate = 60.f;

    virtual ~Unit() = default;
    Unit(const Unit&) = delete;
    Unit& operator=(const Unit&) = delete;
    Unit(Unit&&) = delete;
    Unit& operator=(Unit&&) = delete;

    /**
     * @brief Advances the unit by one simulation step.
     *
     * Ticks the attack cooldown and delegates to onUpdate(). Dead units do nothing.
     */
    void update(UnitContext& ctx);

    /**
     * @brief Applies damage reduced by the current defense.
     *
     * Health is clamped at 0; reaching 0 kills the unit.
     * @param rawDamage Damage before defense (negative values are ignored).
     */
    void takeDamage(float rawDamage);

    /// @name Read-only state (identity, position, current and base statistics)
    ///@{
    [[nodiscard]] UnitId id() const { return id_; }
    [[nodiscard]] UnitType type() const { return type_; }
    [[nodiscard]] Team team() const { return team_; }
    [[nodiscard]] Vec2 position() const { return position_; }
    /// Displacement of the last step divided by its duration, px/s.
    [[nodiscard]] Vec2 velocity() const { return velocity_; }
    [[nodiscard]] bool isAlive() const { return alive_; }
    [[nodiscard]] float health() const { return health_; }
    [[nodiscard]] float maxHealth() const { return stats_.maxHealth; }
    [[nodiscard]] float damage() const { return stats_.damage; }
    [[nodiscard]] float speed() const { return stats_.speed; }
    [[nodiscard]] float attackRange() const { return stats_.attackRange; }
    [[nodiscard]] float attackSpeed() const { return stats_.attackSpeed; }
    [[nodiscard]] float hitChance() const { return stats_.hitChance; }
    /// Current defense (may include situational bonuses, e.g. infantry formation).
    [[nodiscard]] float defense() const { return defense_; }
    [[nodiscard]] float size() const { return stats_.size; }
    /// Remaining time until the next attack is allowed, s.
    [[nodiscard]] float attackCooldown() const { return attackCooldown_; }
    /// Which way the unit looks; renderers mirror the sprite accordingly.
    [[nodiscard]] bool facingRight() const { return facingRight_; }
    /// Distance from this unit's centre to @p p.
    [[nodiscard]] float distanceTo(Vec2 p) const { return distance(position_, p); }
    ///@}

protected:
    /// Creates a living unit with full health at @p position.
    Unit(UnitId id, UnitType type, Team team, Vec2 position, const UnitStats& stats);

    /// Type-specific behaviour; called only for living units.
    virtual void onUpdate(UnitContext& ctx) = 0;

    /// True when the attack cooldown has elapsed.
    [[nodiscard]] bool canAttack() const { return attackCooldown_ <= 0.f; }
    /// Starts the cooldown: the next attack is possible after 1 / attackSpeed seconds.
    void resetAttackCooldown() { attackCooldown_ = 1.f / stats_.attackSpeed; }
    /// Rolls hitChance using the battle's generator.
    [[nodiscard]] bool tryHit(Random& rng) const;
    /// Overrides the current defense (e.g. base + formation bonus).
    void setDefense(float d) { defense_ = d; }
    /// Turns the unit right for @p dx >= 0, left otherwise.
    void faceTowards(float dx) { facingRight_ = dx >= 0.f; }
    /// Sets the facing direction explicitly.
    void setFacingRight(bool right) { facingRight_ = right; }
    /// Converts "per reference tick" quantities to the current step: dt * 60.
    [[nodiscard]] static float tickScale(const UnitContext& ctx);

private:
    friend class Battle; // the only code allowed to move units (keeps the grid in sync)
    void setPosition(Vec2 p) { position_ = p; }
    void setVelocity(Vec2 v) { velocity_ = v; }

    UnitId id_;
    UnitType type_;
    Team team_;
    UnitStats stats_;
    Vec2 position_;
    Vec2 velocity_{};
    float health_;
    float defense_;
    float attackCooldown_ = 0.f;
    bool alive_ = true;
    bool facingRight_;
};

} // namespace battlesim
