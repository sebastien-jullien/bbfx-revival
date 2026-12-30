#pragma once

#include <cstdint>

namespace bbfx {

/// Un tirage qui ne dépend que de son numéro : le même battement rend la même image, en direct comme à l'export.
class Chance {
public:
    explicit Chance(long long number) : mNumber(static_cast<std::uint32_t>(number)) {}
    /// Le tirage suivant, de 0 à 1 (1 exclu).
    float next() {
        std::uint32_t h = mNumber * 747796405u + ++mRank * 2891336453u;
        h = ((h >> ((h >> 28) + 4u)) ^ h) * 277803737u;
        return static_cast<float>(((h >> 22) ^ h) >> 8) / 16777216.0f;
    }
    float between(float low, float high) { return low + (high - low) * next(); }
    /// Un nombre entier de `low` à `high`, compris.
    int whole(int low, int high) { return low + static_cast<int>(next() * static_cast<float>(high - low + 1)); }
    /// -1 ou 1.
    float side() { return next() < 0.5f ? -1.0f : 1.0f; }

private:
    std::uint32_t mNumber, mRank = 0;
};

} // namespace bbfx
