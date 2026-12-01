#pragma once

#include <cstdint>
#include <string_view>

#include "battlesim/Vec2.h"

namespace battlesim {

/// Side of the conflict. Blue starts on the left, Red on the right.
enum class Team : std::uint8_t { Blue, Red };

/// Kind of unit; used instead of `dynamic_cast` and by renderers to pick a sprite.
enum class UnitType : std::uint8_t { Infantry, Archer, Cavalry };

/// Result of a battle.
enum class Outcome : std::uint8_t { Ongoing, BlueWins, RedWins, Draw };

/// Index of a unit inside a Battle (stable for the lifetime of the battle).
using UnitId = std::uint32_t;

/// Rectangular battlefield [0, width] x [0, height].
struct Arena {
    float width = 1400.f;  ///< Width in pixels
    float height = 800.f;  ///< Height in pixels
};

/**
 * @brief Clamps @p p so that a square of half-edge @p halfExtent centred on it stays
 *        inside @p arena.
 */
constexpr Vec2 clampToArena(Vec2 p, float halfExtent, const Arena& arena) {
    const float maxX = arena.width - halfExtent;
    const float maxY = arena.height - halfExtent;
    if (p.x > maxX) p.x = maxX;
    if (p.x < halfExtent) p.x = halfExtent;
    if (p.y > maxY) p.y = maxY;
    if (p.y < halfExtent) p.y = halfExtent;
    return p;
}

/// The other team.
constexpr Team opponent(Team t) { return t == Team::Blue ? Team::Red : Team::Blue; }

/// Human-readable names (for logs and the CLI).
std::string_view toString(Team t);
std::string_view toString(UnitType t);
std::string_view toString(Outcome o);

} // namespace battlesim
