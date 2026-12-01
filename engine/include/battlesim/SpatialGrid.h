#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <vector>

#include "battlesim/Types.h"
#include "battlesim/Vec2.h"

namespace battlesim {

/**
 * @brief Uniform grid that buckets points (unit positions) by cell.
 *
 * Replaces the original "every unit against every unit" scans. Radius queries visit
 * only the cells overlapping the query circle, and nearest-neighbour queries search
 * outward ring by ring and stop as soon as no closer cell can exist.
 *
 * All operations are deterministic: iteration order depends only on the sequence of
 * insert/move/remove calls. Ties in findNearest() are broken by the smaller id, which
 * matches a linear scan in id order.
 *
 * A cell size at least as large as the arena degenerates to a single cell, i.e. to a
 * brute-force O(n) scan per query; the benchmark uses this as its baseline.
 */
class SpatialGrid {
public:
    /**
     * @param arena    Area covered by the grid (points outside are clamped to edge cells).
     * @param cellSize Edge length of a square cell, in pixels (> 0).
     */
    SpatialGrid(Arena arena, float cellSize);

    /// Adds point @p id at @p pos. @pre @p id is not in the grid.
    void insert(UnitId id, Vec2 pos);
    /// Moves point @p id to @p pos (O(1); relinks only when the cell changes).
    void move(UnitId id, Vec2 pos);
    /// Removes point @p id. No-op when it is not in the grid.
    void remove(UnitId id);
    /// True if @p id is currently stored.
    [[nodiscard]] bool contains(UnitId id) const;

    /// Number of points stored.
    [[nodiscard]] std::size_t size() const { return size_; }
    /// Cell edge length.
    [[nodiscard]] float cellSize() const { return cellSize_; }
    /// Number of cells (columns * rows).
    [[nodiscard]] std::size_t cellCount() const { return cells_.size(); }

    /**
     * @brief Calls `fn(UnitId, Vec2)` for every point within @p radius of @p center
     *        (inclusive).
     */
    template <typename Fn>
    void forEachInRadius(Vec2 center, float radius, Fn&& fn) const;

    /**
     * @brief Finds the point closest to @p center for which `pred(UnitId)` is true.
     * @param center Query point.
     * @param pred   Filter; only ids for which it returns true are considered.
     * @param[out] outDistanceSq Squared distance to the result (optional).
     * @return The id, or std::nullopt if no point satisfies the predicate.
     */
    template <typename Pred>
    std::optional<UnitId> findNearest(Vec2 center, Pred&& pred,
                                      float* outDistanceSq = nullptr) const;

private:
    struct Entry {
        UnitId id;
        Vec2 pos;
    };
    static constexpr std::int32_t kAbsent = -1;

    [[nodiscard]] int cellX(float x) const;
    [[nodiscard]] int cellY(float y) const;
    [[nodiscard]] std::size_t cellIndex(Vec2 p) const;
    void ensureCapacity(UnitId id);
    void unlink(UnitId id);

    float cellSize_;
    float invCellSize_;
    int cols_;
    int rows_;
    std::size_t size_ = 0;
    std::vector<std::vector<Entry>> cells_;
    std::vector<std::int32_t> cellOf_; ///< cell index per id, or kAbsent
    std::vector<std::int32_t> slotOf_; ///< position inside the cell per id
};

// ---- template implementation ------------------------------------------------------

template <typename Fn>
void SpatialGrid::forEachInRadius(Vec2 center, float radius, Fn&& fn) const {
    const int x0 = cellX(center.x - radius);
    const int x1 = cellX(center.x + radius);
    const int y0 = cellY(center.y - radius);
    const int y1 = cellY(center.y + radius);
    const float r2 = radius * radius;
    for (int cy = y0; cy <= y1; ++cy) {
        for (int cx = x0; cx <= x1; ++cx) {
            const auto& cell = cells_[static_cast<std::size_t>(cy) * static_cast<std::size_t>(cols_) +
                                      static_cast<std::size_t>(cx)];
            for (const Entry& e : cell) {
                if (distanceSquared(e.pos, center) <= r2) {
                    fn(e.id, e.pos);
                }
            }
        }
    }
}

template <typename Pred>
std::optional<UnitId> SpatialGrid::findNearest(Vec2 center, Pred&& pred,
                                               float* outDistanceSq) const {
    const int ccx = cellX(center.x);
    const int ccy = cellY(center.y);
    const int maxRing = cols_ > rows_ ? cols_ : rows_;

    std::optional<UnitId> best;
    float bestD2 = std::numeric_limits<float>::max();

    auto visit = [&](int cx, int cy) {
        if (cx < 0 || cy < 0 || cx >= cols_ || cy >= rows_) return;
        const auto& cell = cells_[static_cast<std::size_t>(cy) * static_cast<std::size_t>(cols_) +
                                  static_cast<std::size_t>(cx)];
        for (const Entry& e : cell) {
            const float d2 = distanceSquared(e.pos, center);
            if ((d2 < bestD2 || (d2 == bestD2 && best && e.id < *best)) && pred(e.id)) {
                bestD2 = d2;
                best = e.id;
            }
        }
    };

    for (int ring = 0; ring <= maxRing; ++ring) {
        if (best) {
            // Every point in ring `ring` is at least (ring - 1) cells away.
            const float minDist = static_cast<float>(ring - 1) * cellSize_;
            if (minDist > 0.f && minDist * minDist > bestD2) break;
        }
        if (ring == 0) {
            visit(ccx, ccy);
            continue;
        }
        for (int dx = -ring; dx <= ring; ++dx) {
            visit(ccx + dx, ccy - ring);
            visit(ccx + dx, ccy + ring);
        }
        for (int dy = -ring + 1; dy <= ring - 1; ++dy) {
            visit(ccx - ring, ccy + dy);
            visit(ccx + ring, ccy + dy);
        }
    }

    if (best && outDistanceSq) *outDistanceSq = bestD2;
    return best;
}

} // namespace battlesim
