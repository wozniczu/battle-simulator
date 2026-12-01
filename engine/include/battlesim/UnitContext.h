#pragma once

#include <vector>

#include "battlesim/Types.h"
#include "battlesim/Vec2.h"

namespace battlesim {

class Random;
class Unit;

/**
 * @brief What a unit may see and do during its update.
 *
 * Implemented by Battle. Units depend on this narrow interface instead of on the
 * whole battle, which keeps unit logic easy to read and to test.
 */
class UnitContext {
public:
    virtual ~UnitContext() = default;

    /// Duration of the current step, s.
    [[nodiscard]] virtual float dt() const = 0;
    /// The battle's single random generator.
    virtual Random& rng() = 0;
    /// Battlefield bounds.
    [[nodiscard]] virtual const Arena& arena() const = 0;

    /// Closest living unit of the other team, or nullptr if none is left.
    virtual Unit* findNearestEnemy(const Unit& self) = 0;

    /**
     * @brief Living units within @p radius of @p center (inclusive), in id order.
     *
     * The returned reference points to an internal buffer that stays valid until the
     * next call.
     */
    virtual const std::vector<const Unit*>& unitsInRadius(Vec2 center, float radius) = 0;

    /**
     * @brief Moves @p unit by @p displacement, resolving collisions with nearby units
     *        and clamping to the arena. Updates the unit's velocity.
     */
    virtual void moveUnit(Unit& unit, Vec2 displacement) = 0;

    /// Spawns an arrow from @p shooter flying towards @p target.
    virtual void spawnArrow(const Unit& shooter, Vec2 target) = 0;

protected:
    /// @name Only implementations (Battle) create or copy contexts
    ///@{
    UnitContext() = default;
    UnitContext(const UnitContext&) = default;
    UnitContext& operator=(const UnitContext&) = default;
    ///@}
};

} // namespace battlesim
