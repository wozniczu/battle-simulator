#include "battlesim/SpatialGrid.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace battlesim {

SpatialGrid::SpatialGrid(Arena arena, float cellSize)
    : cellSize_(cellSize), invCellSize_(0.f), cols_(1), rows_(1) {
    if (!(cellSize > 0.f)) {
        throw std::invalid_argument("SpatialGrid: cellSize must be > 0");
    }
    invCellSize_ = 1.f / cellSize_;
    cols_ = std::max(1, static_cast<int>(std::ceil(arena.width * invCellSize_)));
    rows_ = std::max(1, static_cast<int>(std::ceil(arena.height * invCellSize_)));
    cells_.resize(static_cast<std::size_t>(cols_) * static_cast<std::size_t>(rows_));
}

int SpatialGrid::cellX(float x) const {
    return std::clamp(static_cast<int>(std::floor(x * invCellSize_)), 0, cols_ - 1);
}

int SpatialGrid::cellY(float y) const {
    return std::clamp(static_cast<int>(std::floor(y * invCellSize_)), 0, rows_ - 1);
}

std::size_t SpatialGrid::cellIndex(Vec2 p) const {
    return static_cast<std::size_t>(cellY(p.y)) * static_cast<std::size_t>(cols_) +
           static_cast<std::size_t>(cellX(p.x));
}

void SpatialGrid::ensureCapacity(UnitId id) {
    if (id >= cellOf_.size()) {
        cellOf_.resize(static_cast<std::size_t>(id) + 1, kAbsent);
        slotOf_.resize(static_cast<std::size_t>(id) + 1, kAbsent);
    }
}

bool SpatialGrid::contains(UnitId id) const {
    return id < cellOf_.size() && cellOf_[id] != kAbsent;
}

void SpatialGrid::insert(UnitId id, Vec2 pos) {
    ensureCapacity(id);
    if (cellOf_[id] != kAbsent) {
        throw std::logic_error("SpatialGrid::insert: id already present");
    }
    const std::size_t c = cellIndex(pos);
    cellOf_[id] = static_cast<std::int32_t>(c);
    slotOf_[id] = static_cast<std::int32_t>(cells_[c].size());
    cells_[c].push_back({id, pos});
    ++size_;
}

void SpatialGrid::unlink(UnitId id) {
    auto& cell = cells_[static_cast<std::size_t>(cellOf_[id])];
    const auto slot = static_cast<std::size_t>(slotOf_[id]);
    // Swap-and-pop keeps removal O(1).
    if (slot + 1 != cell.size()) {
        cell[slot] = cell.back();
        slotOf_[cell[slot].id] = static_cast<std::int32_t>(slot);
    }
    cell.pop_back();
    cellOf_[id] = kAbsent;
    slotOf_[id] = kAbsent;
}

void SpatialGrid::move(UnitId id, Vec2 pos) {
    if (!contains(id)) {
        throw std::logic_error("SpatialGrid::move: unknown id");
    }
    const std::size_t newCell = cellIndex(pos);
    if (static_cast<std::size_t>(cellOf_[id]) == newCell) {
        cells_[newCell][static_cast<std::size_t>(slotOf_[id])].pos = pos;
        return;
    }
    unlink(id);
    cellOf_[id] = static_cast<std::int32_t>(newCell);
    slotOf_[id] = static_cast<std::int32_t>(cells_[newCell].size());
    cells_[newCell].push_back({id, pos});
}

void SpatialGrid::remove(UnitId id) {
    if (!contains(id)) return;
    unlink(id);
    --size_;
}

} // namespace battlesim
