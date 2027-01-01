#pragma once

#include <OgreVector.h>
#include <OgreQuaternion.h>

#include <vector>

/// Ce qu'un nœud d'appareils donne à dessiner : des sources, en unités de la scène, en lumière linéaire.
/// Le nœud garde sa `LightOutput`, l'inscrit dans `SceneSetting::lights` de son décor et la remplit à chaque `update()`.
/// StageField la lit au moment du dessin : lentilles, faisceaux, lumière reçue par les surfaces.
namespace bbfx::light {

/// Un faisceau : lyre, projecteur, PAR, blinder.
struct BeamSource {
    Ogre::Vector3 place = Ogre::Vector3::ZERO, way = Ogre::Vector3::NEGATIVE_UNIT_Y, up = Ogre::Vector3::UNIT_Z;    ///< centre de la lentille, sens, haut du motif (unitaires)
    Ogre::Vector3 color = Ogre::Vector3::ZERO;          ///< lumière linéaire, force comprise ; 1 : comme une lampe de BBFx à puissance 1
    float half = 0.1f;                                  ///< demi-angle, en radians
    float softness = 0.4f, lens = 1.0f;                 ///< bord ; rayon de la lentille
    float reach = 400.0f, air = 1.0f;                   ///< portée ; visibilité dans l'air
    int gobo = 0;                                       ///< couche de la planche de motifs ; 0 : aucun
    float goboTurn = 0.0f, blur = 0.0f;                 ///< radians ; flou du motif, de 0 à 1
    int facets = 1;                                     ///< prisme : nombre d'images
    float facetTurn = 0.0f, facetSpread = 0.0f;         ///< radians
    bool shadow = false;                                ///< demande une ombre ; accordée aux plus fortes
};
/// Une grille de cellules qui projettent toutes dans le même sens : ELIDY, barre, panneau.
struct PanelSource {
    Ogre::Vector3 place = Ogre::Vector3::ZERO, right = Ogre::Vector3::UNIT_X, down = Ogre::Vector3::NEGATIVE_UNIT_Y, way = Ogre::Vector3::UNIT_Z;   ///< centre de la face, axes de la grille et sens (unitaires)
    int columns = 1, rows = 1, first = 0;               ///< première cellule dans `LightOutput::cells`, ligne par ligne
    float across = 1.2f, downStep = 1.2f;               ///< écart entre cellules
    float half = 0.08f, lens = 0.2f;                    ///< demi-angle d'une cellule, rayon de sa lentille
    float reach = 300.0f, air = 1.0f;
    float power = 1.0f;                                 ///< multiplie les cellules
    bool shadow = false;                                ///< demande une ombre, comme un faisceau : le contre-jour se voit devant lui
};
/// Un tube ou un ruban qui brille autour de lui, coupé en cellules de `from` à `to`.
struct TubeSource {
    Ogre::Vector3 from = Ogre::Vector3::ZERO, to = Ogre::Vector3::ZERO, facing = Ogre::Vector3::ZERO;    ///< `facing` nul : tout autour ; sinon, demi-espace éclairé
    float radius = 0.4f;
    int first = 0, cells = 1;
    float reach = 160.0f, air = 0.6f, power = 1.0f;
};

struct LightOutput {
    std::vector<BeamSource> beams;
    std::vector<PanelSource> panels;
    std::vector<TubeSource> tubes;
    std::vector<Ogre::Vector3> cells;                   ///< couleurs des cellules, lumière linéaire
    bool shown = true;
    void clear() { beams.clear(); panels.clear(); tubes.clear(); cells.clear(); }
};

} // namespace bbfx::light
