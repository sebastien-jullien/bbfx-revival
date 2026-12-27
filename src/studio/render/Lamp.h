#pragma once

#include <OgreLight.h>

#include <string>
#include <vector>

namespace bbfx {

/// Ce que BBFx ajoute à une lumière d'OGRE.
struct Lamp {
    float reach = 0.0f;         ///< distance où elle s'éteint ; 0 : jamais
    float beam = 0.0f;          ///< visibilité du faisceau dans l'air
    int pattern = 0;            ///< motif découpé, rang dans lampPatterns()
    bool shadow = false;
};
inline const std::vector<std::string>& lampPatterns() {
    static const std::vector<std::string> names = {"none", "bars", "dots", "foliage", "rose", "spiral", "rays"};
    return names;
}
/// Attache ses réglages à une lumière. `lamp` doit vivre aussi longtemps qu'elle.
inline void dress(Ogre::Light& light, const Lamp& lamp) { light.getUserObjectBindings().setUserAny("bbfx.lamp", Ogre::Any(&lamp)); }
inline Lamp lampOf(const Ogre::Light& light) {
    const auto& any = light.getUserObjectBindings().getUserAny("bbfx.lamp");
    return any.has_value() ? *Ogre::any_cast<const Lamp*>(any) : Lamp{};
}

} // namespace bbfx
