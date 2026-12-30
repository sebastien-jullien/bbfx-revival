#include "ShadowMaterials.h"
#include "Matter.h"

#include <OgreMaterial.h>
#include <OgrePass.h>
#include <OgreTechnique.h>

namespace bbfx {

ShadowMaterials::ShadowMaterials() {
    auto& materials = Ogre::MaterialManager::getSingleton();
    mSolid = materials.getByName("BBFx/Shadow", Ogre::RGN_AUTODETECT);
    mNothing = materials.getByName("BBFx/NoShadow", Ogre::RGN_AUTODETECT);
    mSolid->load();
    mNothing->load();
    materials.addListener(this, kShadowScheme);
}

ShadowMaterials::~ShadowMaterials() {
    if (auto* materials = Ogre::MaterialManager::getSingletonPtr()) materials->removeListener(this, kShadowScheme);
}

Ogre::Technique* ShadowMaterials::handleSchemeNotFound(unsigned short, const Ogre::String&, Ogre::Material* original,
                                                       unsigned short, const Ogre::Renderable*) {
    auto* first = original->getNumTechniques() ? original->getTechnique(0) : nullptr;
    const auto* pass = first && first->getNumPasses() ? first->getPass(0) : nullptr;
    if (!pass || !pass->getDepthWriteEnabled() || !pass->getColourWriteEnabled() || pass->isTransparent()) return mNothing->getTechnique(0);
    if (pass->getUserObjectBindings().getUserAny(kShadowless).has_value()) return mNothing->getTechnique(0);
    if (matter::is(*original)) return mSolid->getTechnique(0);
    if (pass->hasVertexProgram()) return first;
    if (pass->getAlphaRejectFunction() != Ogre::CMPF_ALWAYS_PASS)
        for (auto* technique : original->getSupportedTechniques())
            if (technique != first) return technique;       // celle que le générateur de shaders a faite
    return mSolid->getTechnique(0);
}

} // namespace bbfx
