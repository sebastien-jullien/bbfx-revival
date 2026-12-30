#pragma once

#include "../../core/LiveMaterial.h"

namespace bbfx {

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
            if (opaque) continue;
            pass->setSceneBlending(Ogre::SBT_TRANSPARENT_ALPHA);
            pass->setDepthWriteEnabled(false);
        }
    if (regenerate) rebuildShader(material);
}

/// Une image sans fond laisse voir ce qu'il y a derrière ses parties vides.
inline void setOpenGround(Ogre::Material& material, bool open) {
    for (auto* technique : material.getTechniques())
        for (auto* pass : technique->getPasses()) {
            pass->setSceneBlending(open ? Ogre::SBT_TRANSPARENT_ALPHA : Ogre::SBT_REPLACE);
            pass->setDepthWriteEnabled(!open);
        }
}

/// Couleur unie, sans effet des lumières.
inline void setUnlitColor(Ogre::Pass& pass, const Ogre::ColourValue& color) {
    pass.setLightingEnabled(true);   // sans éclairage, le shader généré rend du blanc
    pass.setAmbient(Ogre::ColourValue::Black);
    pass.setDiffuse(Ogre::ColourValue::Black);
    pass.setSpecular(Ogre::ColourValue::Black);
    pass.setSelfIllumination(color);
}

} // namespace bbfx
