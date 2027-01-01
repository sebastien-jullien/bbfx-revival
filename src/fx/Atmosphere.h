#pragma once

#include "Look.h"

#include <OgreColourValue.h>

#include <string>
#include <vector>

namespace bbfx::light { struct LightOutput; }

namespace bbfx {

/// Ce qui entoure un décor et l'air qui le remplit. Écrit par ses nœuds, lu au moment du dessin.
struct Atmosphere {
    // ── Alentours : ce que reflètent les matières ──
    bool given = false;                             ///< réglés par un EnvironmentNode ; sinon, l'éclairage d'office
    std::string around;                             ///< image 360° ou ambiance calculée ; vide : rien
    float turn = 0.0f, aroundStrength = 1.0f;       ///< degrés
    bool sky = false;                               ///< montrés derrière le décor : la brume n'en voile que l'horizon
    Ogre::ColourValue ambient = Ogre::ColourValue(0.03f, 0.03f, 0.035f);

    // ── Air ──
    Ogre::ColourValue airColor = Ogre::ColourValue(0.5f, 0.6f, 0.75f);
    float density = 0.0f, start = 0.0f;             ///< brume de distance
    bool steep = false;                             ///< « exp2 » : claire de près, puis vite épaisse
    float ground = 0.0f, groundHeight = 8.0f;       ///< brume au sol
    float drift = 1.0f, patches = 0.7f;
    float dust = 1.0f;                              ///< visibilité des faisceaux
    bool misty() const { return density > 0.0f || ground > 0.0f; }

    // ── Sol réfléchissant ──
    bool mirror = false;
    float mirrorHeight = 0.0f;
    bool shiftedShine = false;                      ///< les éclats des lampes s'y voient déplacés, comme jusqu'à la 3.8
};

/// Réglages d'image d'un décor, écrits par ses nœuds et lus au moment de le dessiner.
struct SceneSetting {
    Atmosphere air;
    Lens lens;                                      ///< mise au point et filé de sa caméra
    std::vector<const light::LightOutput*> lights;  ///< sources des nœuds d'appareils de ce décor : chacun inscrit et retire la sienne
    int refusedLights = 0;                          ///< combien de celles-là ne se dessinent pas, faute de place (StageField)
};

} // namespace bbfx
