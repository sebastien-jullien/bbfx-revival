#include "LightLayer.h"

#include <algorithm>

namespace bbfx::light {

/// Un mélange, nombre par nombre : les opérations d'Ogre::Vector3 y prennent huit fois plus de temps.
template <int How> static void blendRun(float weight, const CellPaint* above, CellPaint* below, std::size_t count) {
    for (std::size_t i = 0; i < count; ++i) {
        const CellPaint& up = above[i];
        CellPaint& down = below[i];
        const float ur = up.color.x * up.level, ug = up.color.y * up.level, ub = up.color.z * up.level;
        const float dr = down.color.x * down.level, dg = down.color.y * down.level, db = down.color.z * down.level;
        const float left = How == 5 ? 1.0f - std::min(std::max(std::max(ur, ug), ub), 1.0f) : 1.0f;
        const auto mix = [left]([[maybe_unused]] float u, [[maybe_unused]] float d) {
            if constexpr (How == 0) return u * d;
            else if constexpr (How == 2) return u + d;
            else if constexpr (How == 3) return u > d ? u : d;
            else if constexpr (How == 4) return u < d ? u : d;
            else if constexpr (How == 5) return d * left;
            else return u;
        };
        float r = mix(ur, dr), g = mix(ug, dg), b = mix(ub, db);
        if (weight < 1.0f) {
            r = dr + (r - dr) * weight;
            g = dg + (g - dg) * weight;
            b = db + (b - db) * weight;
        }
        const float level = std::max(std::max(r, g), b);
        if (level > 1e-4f) {
            const float even = 1.0f / level;
            down.color.x = r * even;
            down.color.y = g * even;
            down.color.z = b * even;
            down.level = level;
            continue;
        }
        // Dans le noir, la teinte reste, comme pour une cellule seule (LightLayer.cpp).
        r = How == 0 ? up.color.x * down.color.x : How == 1 ? up.color.x : down.color.x;
        g = How == 0 ? up.color.y * down.color.y : How == 1 ? up.color.y : down.color.y;
        b = How == 0 ? up.color.z * down.color.z : How == 1 ? up.color.z : down.color.z;
        if (const float most = std::max(std::max(r, g), b); most > 1e-4f) {
            const float even = 1.0f / most;
            down.color.x = r * even;
            down.color.y = g * even;
            down.color.z = b * even;
        }
        down.level = 0.0f;
    }
}

void blend(int how, float strength, const CellPaint* above, CellPaint* below, std::size_t count) {
    const float weight = std::clamp(strength, 0.0f, 1.0f);
    if (weight <= 0.0f) return;
    switch (how) {
        case 0: return blendRun<0>(weight, above, below, count);
        case 2: return blendRun<2>(weight, above, below, count);
        case 3: return blendRun<3>(weight, above, below, count);
        case 4: return blendRun<4>(weight, above, below, count);
        case 5: return blendRun<5>(weight, above, below, count);
        default: return blendRun<1>(weight, above, below, count);
    }
}

} // namespace bbfx::light
