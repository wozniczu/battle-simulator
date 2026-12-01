#pragma once

#include "battlesim/Types.h"
#include "battlesim/Vec2.h"

namespace battlesim {

/**
 * @brief Projectile shot by an Archer.
 *
 * Plain simulation data owned by Battle (so arrows keep flying even if the archer
 * dies). The renderer draws it as a short line rotated along #direction.
 */
struct Arrow {
    /// Distance from an enemy's centre at which the arrow hits.
    static constexpr float kHitRadius = 20.f;

    Vec2 position;     ///< Current position
    Vec2 direction;    ///< Unit-length flight direction
    float speed;       ///< px per reference tick (1/60 s)
    float damage;      ///< Damage dealt on hit (before the target's defense)
    Team team;         ///< Team of the shooter; arrows never hit allies
    bool active = true; ///< False once it hit something or left the arena
};

} // namespace battlesim
