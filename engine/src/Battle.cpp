#include "battlesim/Battle.h"

#include <algorithm>
#include <cmath>

#include "battlesim/Units.h"

namespace battlesim {

namespace {
constexpr float kTwoPi = 6.28318530718f;
// Reference arena of the original game; deployment zones are defined in it.
constexpr float kRefWidth = 1400.f;
constexpr float kRefHeight = 800.f;
} // namespace

Battle::Battle(Arena arena, std::uint32_t seed, float gridCellSize)
    : arena_(arena), rng_(seed), blueGrid_(arena, gridCellSize), redGrid_(arena, gridCellSize) {}

Battle::Battle(const BattleConfig& config)
    : Battle(config.arena, config.seed, config.gridCellSize) {
    units_.reserve(static_cast<std::size_t>(config.blue.total() + config.red.total()));
    deploy(config.blue, Team::Blue);
    deploy(config.red, Team::Red);
    updateOutcome();
}

Battle::~Battle() = default;

void Battle::deploy(const ArmyConfig& army, Team team) {
    const float sx = arena_.width / kRefWidth;
    const float sy = arena_.height / kRefHeight;
    const float xMin = (team == Team::Blue ? 50.f : 1000.f) * sx;
    const float xMax = (team == Team::Blue ? 400.f : 1350.f) * sx;
    const float yMin = 100.f * sy;
    const float yMax = 700.f * sy;

    auto spawn = [&](UnitType type, int count) {
        for (int i = 0; i < count; ++i) {
            const float x = rng_.uniform(xMin, xMax);
            const float y = rng_.uniform(yMin, yMax);
            addUnit(type, team, {x, y});
        }
    };
    spawn(UnitType::Infantry, army.infantry);
    spawn(UnitType::Archer, army.archers);
    spawn(UnitType::Cavalry, army.cavalry);
}

UnitId Battle::addUnit(UnitType type, Team team, Vec2 position) {
    const auto id = static_cast<UnitId>(units_.size());
    position = clampToArena(position, statsFor(type).size * 0.5f, arena_);
    units_.push_back(makeUnit(type, id, team, position));
    gridFor(team).insert(id, position);
    updateOutcome();
    return id;
}

void Battle::step(float dt) {
    if (isFinished() || !(dt > 0.f)) return;
    dt_ = dt;

    for (auto& u : units_) {
        u->update(*this); // dead units return immediately
    }
    updateArrows();
    removeDeadFromGrid();

    elapsed_ += static_cast<double>(dt);
    ++steps_;
    updateOutcome();
}

std::size_t Battle::aliveCount(Team team) const {
    return static_cast<std::size_t>(std::count_if(units_.begin(), units_.end(), [team](const auto& u) {
        return u->isAlive() && u->team() == team;
    }));
}

void Battle::updateOutcome() {
    const bool blue = aliveCount(Team::Blue) > 0;
    const bool red = aliveCount(Team::Red) > 0;
    if (blue && red) {
        outcome_ = Outcome::Ongoing;
    } else if (blue) {
        outcome_ = Outcome::BlueWins;
    } else if (red) {
        outcome_ = Outcome::RedWins;
    } else {
        outcome_ = units_.empty() ? Outcome::Ongoing : Outcome::Draw;
    }
}

void Battle::removeDeadFromGrid() {
    for (const auto& u : units_) {
        if (!u->isAlive()) gridFor(u->team()).remove(u->id());
    }
}

// ---- UnitContext --------------------------------------------------------------------

Unit* Battle::findNearestEnemy(const Unit& self) {
    const auto found = gridFor(opponent(self.team())).findNearest(
        self.position(), [&](UnitId id) { return units_[id]->isAlive(); });
    return found ? units_[*found].get() : nullptr;
}

const std::vector<const Unit*>& Battle::unitsInRadius(Vec2 center, float radius) {
    idBuffer_.clear();
    auto collect = [&](UnitId id, Vec2) {
        if (units_[id]->isAlive()) idBuffer_.push_back(id);
    };
    blueGrid_.forEachInRadius(center, radius, collect);
    redGrid_.forEachInRadius(center, radius, collect);
    std::sort(idBuffer_.begin(), idBuffer_.end()); // id order, like a linear scan
    queryBuffer_.clear();
    for (UnitId id : idBuffer_) queryBuffer_.push_back(units_[id].get());
    return queryBuffer_;
}

void Battle::moveUnit(Unit& unit, Vec2 displacement) {
    const Vec2 start = unit.position();
    Vec2 target = start + displacement;
    const float minDist = 2.f * Unit::kCollisionRadius;

    // Push the unit out of every neighbour it would overlap (same rule as the
    // original game, but only neighbours from the grid are considered).
    const auto& neighbours = unitsInRadius(target, 2.f * minDist);
    for (const Unit* other : neighbours) {
        if (other == &unit) continue;
        Vec2 diff = target - other->position();
        const float d = diff.length();
        if (d < minDist) {
            if (d > 0.f) {
                target = other->position() + diff / d * minDist;
            } else {
                const float angle = rng_.uniform01() * kTwoPi;
                target = other->position() + Vec2{std::cos(angle), std::sin(angle)} * minDist;
            }
        }
    }

    target = clampToArena(target, unit.size() * 0.5f, arena_);
    unit.setPosition(target);
    unit.setVelocity((target - start) / dt_);
    gridFor(unit.team()).move(unit.id(), target);
}

void Battle::spawnArrow(const Unit& shooter, Vec2 target) {
    Vec2 dir = target - shooter.position();
    const float len = dir.length();
    if (len <= 0.f) return;
    arrows_.push_back(Arrow{shooter.position(), dir / len, Archer::kArrowSpeed, shooter.damage(),
                            shooter.team()});
}

void Battle::updateArrows() {
    const float scale = dt_ * Unit::kReferenceTickRate;
    for (Arrow& a : arrows_) {
        a.position += a.direction * (a.speed * scale);
        if (a.position.x < 0.f || a.position.y < 0.f || a.position.x > arena_.width ||
            a.position.y > arena_.height) {
            a.active = false;
            continue;
        }
        // Hit the enemy with the lowest id within the hit radius.
        Unit* hit = nullptr;
        const float r2 = Arrow::kHitRadius * Arrow::kHitRadius;
        gridFor(opponent(a.team)).forEachInRadius(a.position, Arrow::kHitRadius, [&](UnitId id, Vec2 pos) {
            Unit* u = units_[id].get();
            if (u->isAlive() && distanceSquared(pos, a.position) < r2 &&
                (!hit || id < hit->id())) {
                hit = u;
            }
        });
        if (hit) {
            hit->takeDamage(a.damage);
            a.active = false;
        }
    }
    arrows_.erase(std::remove_if(arrows_.begin(), arrows_.end(), [](const Arrow& a) { return !a.active; }),
                  arrows_.end());
}

// ---- Types.h helpers ----------------------------------------------------------------

std::string_view toString(Team t) { return t == Team::Blue ? "Blue" : "Red"; }

std::string_view toString(UnitType t) {
    switch (t) {
        case UnitType::Infantry: return "Infantry";
        case UnitType::Archer: return "Archer";
        case UnitType::Cavalry: return "Cavalry";
    }
    return "?";
}

std::string_view toString(Outcome o) {
    switch (o) {
        case Outcome::Ongoing: return "Ongoing";
        case Outcome::BlueWins: return "Blue wins";
        case Outcome::RedWins: return "Red wins";
        case Outcome::Draw: return "Draw";
    }
    return "?";
}

} // namespace battlesim
