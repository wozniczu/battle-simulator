#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "battlesim/Arrow.h"
#include "battlesim/Random.h"
#include "battlesim/SpatialGrid.h"
#include "battlesim/Types.h"
#include "battlesim/Unit.h"
#include "battlesim/UnitContext.h"

namespace battlesim {

/// Number of units of each type in one army.
struct ArmyConfig {
    int infantry = 0; ///< Number of infantrymen
    int archers = 0;  ///< Number of archers
    int cavalry = 0;  ///< Number of cavalrymen

    /// Size of the whole army.
    [[nodiscard]] constexpr int total() const { return infantry + archers + cavalry; }
};

/// Everything needed to set up a reproducible battle.
struct BattleConfig {
    static constexpr float kDefaultCellSize = 200.f; ///< tuned with `battle_cli --benchmark`

    ArmyConfig blue;                       ///< Left army
    ArmyConfig red;                        ///< Right army
    std::uint32_t seed = 0;                ///< Seed of the battle's random generator
    Arena arena{};                         ///< Battlefield size
    float gridCellSize = kDefaultCellSize; ///< Spatial grid cell; >= arena size = brute force
};

/**
 * @brief The simulation: owns the units, arrows, spatial index and random generator.
 *
 * Has no dependency on any graphics library. Front-ends (CLI, SFML GUI) create a
 * Battle, call step() in a loop and read its state through the const accessors.
 *
 * Units are updated sequentially in id order (all Blue units first, then Red, as in
 * the original game); each sees the positions already updated in the same step. Given
 * the same config (including the seed) and the same sequence of `dt` values, the
 * battle evolves identically.
 */
class Battle final : private UnitContext {
public:
    /// Default simulation step: one reference tick.
    static constexpr float kDefaultTimeStep = 1.f / Unit::kReferenceTickRate;

    /**
     * @brief Creates a battle and deploys both armies at random positions.
     *
     * Blue is spread over x in [50, 400), Red over x in [1000, 1350), both over
     * y in [100, 700) (coordinates of a 1400x800 arena, scaled to the configured one).
     */
    explicit Battle(const BattleConfig& config);

    /// Creates an empty battle; add units with addUnit() (handy for tests).
    Battle(Arena arena, std::uint32_t seed,
           float gridCellSize = BattleConfig::kDefaultCellSize);

    ~Battle() override;
    Battle(const Battle&) = delete;
    Battle& operator=(const Battle&) = delete;

    /// Adds a unit at @p position (clamped to the arena) and returns its id.
    UnitId addUnit(UnitType type, Team team, Vec2 position);

    /**
     * @brief Advances the simulation by @p dt seconds.
     *
     * Updates every living unit, moves arrows and resolves hits, then re-evaluates the
     * outcome. Does nothing once the battle is finished or when @p dt <= 0.
     */
    void step(float dt = kDefaultTimeStep);

    /// Current result; Ongoing until one army (or both) is wiped out.
    [[nodiscard]] Outcome outcome() const { return outcome_; }
    /// True once outcome() is no longer Ongoing.
    [[nodiscard]] bool isFinished() const { return outcome_ != Outcome::Ongoing; }

    /// Number of units ever added (dead ones included); ids are 0..unitCount()-1.
    [[nodiscard]] std::size_t unitCount() const { return units_.size(); }
    /// Read-only access to a unit. @pre id < unitCount()
    [[nodiscard]] const Unit& unit(UnitId id) const { return *units_.at(id); }
    /// Number of living units of @p team.
    [[nodiscard]] std::size_t aliveCount(Team team) const;
    /// Arrows currently in flight.
    [[nodiscard]] const std::vector<Arrow>& arrows() const { return arrows_; }

    /// Calls `fn(const Unit&)` for every unit (alive or dead) in id order.
    template <typename Fn>
    void forEachUnit(Fn&& fn) const {
        for (const auto& u : units_) fn(static_cast<const Unit&>(*u));
    }

    [[nodiscard]] const Arena& arena() const override { return arena_; }
    /// Simulated time, s.
    [[nodiscard]] double elapsedTime() const { return elapsed_; }
    /// Number of step() calls that advanced the simulation.
    [[nodiscard]] std::uint64_t stepCount() const { return steps_; }
    /// Spatial index of the living units of @p team.
    [[nodiscard]] const SpatialGrid& grid(Team team) const { return gridFor(team); }

private:
    // UnitContext
    [[nodiscard]] float dt() const override { return dt_; }
    Random& rng() override { return rng_; }
    Unit* findNearestEnemy(const Unit& self) override;
    const std::vector<const Unit*>& unitsInRadius(Vec2 center, float radius) override;
    void moveUnit(Unit& unit, Vec2 displacement) override;
    void spawnArrow(const Unit& shooter, Vec2 target) override;

    void deploy(const ArmyConfig& army, Team team);
    void updateArrows();
    void removeDeadFromGrid();
    void updateOutcome();
    [[nodiscard]] SpatialGrid& gridFor(Team t) { return t == Team::Blue ? blueGrid_ : redGrid_; }
    [[nodiscard]] const SpatialGrid& gridFor(Team t) const { return t == Team::Blue ? blueGrid_ : redGrid_; }

    Arena arena_;
    Random rng_;
    SpatialGrid blueGrid_; ///< one grid per team: enemy searches skip allies entirely
    SpatialGrid redGrid_;
    std::vector<std::unique_ptr<Unit>> units_;
    std::vector<Arrow> arrows_;
    std::vector<const Unit*> queryBuffer_;
    std::vector<UnitId> idBuffer_;
    Outcome outcome_ = Outcome::Ongoing;
    float dt_ = kDefaultTimeStep;
    double elapsed_ = 0.0;
    std::uint64_t steps_ = 0;
};

} // namespace battlesim
