#pragma once

#include <cstdint>
#include <random>

namespace battlesim {

/**
 * @brief The single, seedable source of randomness for a battle.
 *
 * Wraps `std::mt19937`, whose output sequence is fixed by the C++ standard. The
 * distributions are implemented by hand (instead of `std::uniform_real_distribution`,
 * whose algorithm is implementation-defined), so the same seed gives the same battle
 * with MSVC, GCC and Clang.
 */
class Random {
public:
    /// @param seed Seed of the generator; equal seeds give equal sequences.
    explicit Random(std::uint32_t seed) : engine_(seed) {}

    /// Uniform float in [0, 1).
    float uniform01() {
        // 24 random bits -> exactly representable float in [0, 1).
        return static_cast<float>(engine_() >> 8) * (1.0f / 16777216.0f);
    }

    /// Uniform float in [lo, hi).
    float uniform(float lo, float hi) { return lo + (hi - lo) * uniform01(); }

    /// Returns true with probability @p p (clamped to [0, 1]).
    bool chance(float p) { return uniform01() < p; }

private:
    std::mt19937 engine_;
};

} // namespace battlesim
