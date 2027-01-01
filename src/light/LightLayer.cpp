#include "LightLayer.h"

#include <algorithm>

namespace bbfx::light {

const std::vector<std::string>& blendNames() {
    static const std::vector<std::string> names = {"multiply", "replace", "add", "brightest", "darkest", "cut"};
    return names;
}

static float most(const Ogre::Vector3& c) { return std::max({c.x, c.y, c.z}); }

void blend(int how, float strength, const CellPaint& above, CellPaint& below) {
    const float weight = std::clamp(strength, 0.0f, 1.0f);
    if (weight <= 0.0f) return;
    const auto up = above.color * above.level, down = below.color * below.level;
    Ogre::Vector3 mixed = up;
    if (how == 0) mixed = up * down;
    else if (how == 2) mixed = up + down;
    else if (how == 3) mixed = {std::max(up.x, down.x), std::max(up.y, down.y), std::max(up.z, down.z)};
    else if (how == 4) mixed = {std::min(up.x, down.x), std::min(up.y, down.y), std::min(up.z, down.z)};
    else if (how == 5) mixed = down * (1.0f - std::min(most(up), 1.0f));
    if (weight < 1.0f) mixed = down + (mixed - down) * weight;
    // La force à part de la teinte : une lampe éteinte garde sa couleur, et son filtre ne bouge pas dans le noir.
    if (const float level = most(mixed); level > 1e-4f) {
        below.color = mixed / level;
        below.level = level;
        return;
    }
    const auto hue = how == 0 ? above.color * below.color : how == 1 ? above.color : below.color;
    if (most(hue) > 1e-4f) below.color = hue / most(hue);
    below.level = 0.0f;
}

} // namespace bbfx::light
