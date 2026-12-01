#pragma once

#include <cmath>

namespace battlesim {

/**
 * @brief Minimal 2D vector used by the simulation (no dependency on any graphics library).
 *
 * The GUI converts it to `sf::Vector2f` at the presentation boundary.
 */
struct Vec2 {
    float x = 0.f; ///< X coordinate (pixels of the arena)
    float y = 0.f; ///< Y coordinate (pixels of the arena)

    /// @name Construction and component-wise arithmetic
    ///@{
    constexpr Vec2() = default;
    constexpr Vec2(float x_, float y_) : x(x_), y(y_) {}

    constexpr Vec2 operator+(Vec2 o) const { return {x + o.x, y + o.y}; }
    constexpr Vec2 operator-(Vec2 o) const { return {x - o.x, y - o.y}; }
    constexpr Vec2 operator-() const { return {-x, -y}; }
    constexpr Vec2 operator*(float s) const { return {x * s, y * s}; }
    constexpr Vec2 operator/(float s) const { return {x / s, y / s}; }
    constexpr Vec2& operator+=(Vec2 o) { x += o.x; y += o.y; return *this; }
    constexpr Vec2& operator-=(Vec2 o) { x -= o.x; y -= o.y; return *this; }
    constexpr Vec2& operator*=(float s) { x *= s; y *= s; return *this; }
    constexpr Vec2& operator/=(float s) { x /= s; y /= s; return *this; }
    constexpr bool operator==(Vec2 o) const { return x == o.x && y == o.y; }
    constexpr bool operator!=(Vec2 o) const { return !(*this == o); }
    ///@}

    /// Squared length (cheap, no sqrt).
    [[nodiscard]] constexpr float lengthSquared() const { return x * x + y * y; }
    /// Euclidean length.
    [[nodiscard]] float length() const { return std::sqrt(lengthSquared()); }
};

constexpr Vec2 operator*(float s, Vec2 v) { return v * s; }

/// Euclidean distance between two points.
inline float distance(Vec2 a, Vec2 b) { return (a - b).length(); }

/// Squared distance between two points.
constexpr float distanceSquared(Vec2 a, Vec2 b) { return (a - b).lengthSquared(); }

} // namespace battlesim
