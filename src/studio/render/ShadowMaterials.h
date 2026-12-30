#pragma once

#include <OgreMaterialManager.h>

namespace bbfx {

/// Schéma de matières employé pour dessiner les ombres.
inline constexpr const char* kShadowScheme = "BbfxShadow";
/// Posée sur la passe d'une matière opaque qui ne projette pas d'ombre (`Pass::getUserObjectBindings`).
inline constexpr const char* kShadowless = "bbfx.shadowless";

/// Avec quoi chaque matière projette son ombre : sa seule profondeur si elle est opaque, son propre
/// programme s'il déforme l'objet, sa découpe si elle en a une, rien si on voit à travers.
class ShadowMaterials : public Ogre::MaterialManager::Listener {
public:
    ShadowMaterials();
    ~ShadowMaterials() override;
    Ogre::Technique* handleSchemeNotFound(unsigned short schemeIndex, const Ogre::String& schemeName, Ogre::Material* original,
                                          unsigned short lodIndex, const Ogre::Renderable* renderable) override;

private:
    Ogre::MaterialPtr mSolid, mNothing;
};

} // namespace bbfx
