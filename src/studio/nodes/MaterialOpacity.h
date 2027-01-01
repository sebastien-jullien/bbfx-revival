#pragma once

#include "../../core/Engine.h"
#include "../../core/LiveMaterial.h"

namespace bbfx {

/// État d'une passe avant un fondu, noté sur elle et rendu quand l'opacité revient à 1.
struct BeforeFade { Ogre::SceneBlendFactor source, dest; bool depth; };
inline constexpr const char* kBeforeFade = "bbfx.before_fade";
/// Où se lit cette note. La technique que le générateur d'OGRE tire de la première naît sans ses notes, et parfois en
/// plein fondu : elle lit celles de l'originale.
inline Ogre::UserObjectBindings& fadeNotes(Ogre::Material& material, Ogre::Pass& pass) {
    auto* first = material.getTechnique(0);
    const bool generated = pass.getParent()->getSchemeName() == Ogre::RTShader::ShaderGenerator::DEFAULT_SCHEME_NAME;
    return (generated && pass.getIndex() < first->getNumPasses() ? *first->getPass(pass.getIndex()) : pass).getUserObjectBindings();
}

/// Opacité d'un matériau affiché à pleine couleur. La couleur vient de l'émission et l'opacité
/// du diffus : elle resterait sans effet sur une passe sans éclairage.
inline void setUnlitOpacity(Ogre::Material& material, float alpha) {
    const bool opaque = alpha >= 0.999f;
    bool regenerate = false;
    for (auto* technique : material.getTechniques())
        for (auto* pass : technique->getPasses()) {
            if (!pass->getLightingEnabled()) {
                if (opaque) continue;
                pass->setLightingEnabled(true);
                regenerate = true;
            }
            pass->setAmbient(Ogre::ColourValue::Black);
            pass->setDiffuse(0.0f, 0.0f, 0.0f, alpha);
            pass->setSelfIllumination(Ogre::ColourValue::White);
            auto& notes = fadeNotes(material, *pass);
            if (!notes.getUserAny(kBeforeFade).has_value()) {
                if (opaque) continue;
                notes.setUserAny(kBeforeFade, Ogre::Any(BeforeFade{pass->getSourceBlendFactor(), pass->getDestBlendFactor(), pass->getDepthWriteEnabled()}));
            }
            const auto before = Ogre::any_cast<BeforeFade>(notes.getUserAny(kBeforeFade));
            // Une lumière s'ajoute : baisser son opacité, c'est ajouter moins. Les projets d'avant gardent leur mélange ordinaire.
            const bool adds = before.dest == Ogre::SBF_ONE && Engine::instance()->drawsAir();
            if (opaque || adds) {
                pass->setSceneBlending(before.source, before.dest);
                pass->setDepthWriteEnabled(before.depth);
                if (!opaque && before.source == Ogre::SBF_ONE) pass->setSelfIllumination(alpha, alpha, alpha);
                continue;
            }
            pass->setSceneBlending(Ogre::SBT_TRANSPARENT_ALPHA);
            pass->setDepthWriteEnabled(false);
        }
    if (opaque)
        for (auto* technique : material.getTechniques())
            for (auto* pass : technique->getPasses()) pass->getUserObjectBindings().eraseUserAny(kBeforeFade);
    if (regenerate) rebuildShader(material);
}

/// Une image sans fond laisse voir ce qu'il y a derrière ses parties vides.
inline void setOpenGround(Ogre::Material& material, bool open) {
    for (auto* technique : material.getTechniques())
        for (auto* pass : technique->getPasses()) {
            pass->setSceneBlending(open ? Ogre::SBT_TRANSPARENT_ALPHA : Ogre::SBT_REPLACE);
            pass->setDepthWriteEnabled(!open);
            pass->getUserObjectBindings().eraseUserAny(kBeforeFade);
        }
}

/// Opacité tenue par un nœud : posée sur sa matière quand elle change, ou quand le rendu change.
class Fade {
public:
    void put(Ogre::Material& material, float alpha) {
        const bool air = Engine::instance()->drawsAir();
        if (alpha == mAlpha && air == mAir) return;
        setUnlitOpacity(material, alpha);
        mAlpha = alpha;
        mAir = air;
    }
    void forget() { mAlpha = -1.0f; }       ///< la matière est neuve : à reposer

private:
    float mAlpha = -1.0f;
    bool mAir = false;
};

/// Couleur unie, sans effet des lumières.
inline void setUnlitColor(Ogre::Pass& pass, const Ogre::ColourValue& color) {
    pass.setLightingEnabled(true);   // sans éclairage, le shader généré rend du blanc
    pass.setAmbient(Ogre::ColourValue::Black);
    pass.setDiffuse(Ogre::ColourValue::Black);
    pass.setSpecular(Ogre::ColourValue::Black);
    pass.setSelfIllumination(color);
}

} // namespace bbfx
