#include "PictureLook.h"
#include "../core/KeptGlState.h"

#include <OgreMaterialManager.h>
#include <OgrePass.h>
#include <OgreTechnique.h>

namespace bbfx {

PictureLook::PictureLook(const std::string& name) : mName(name + "_look"), mMaterialName(name + "_look_mat") {
    mTexture.rebuild(mName, 4, 4, Ogre::PF_BYTE_RGBA, Ogre::TU_RENDERTARGET);
    mMaterial = Ogre::MaterialManager::getSingleton().create(mMaterialName, Ogre::RGN_DEFAULT);
    auto* pass = mMaterial->getTechnique(0)->getPass(0);
    pass->createTextureUnitState(mName);
    pass->setLightingEnabled(false);
    pass->setSceneBlending(Ogre::SBT_TRANSPARENT_ALPHA);
}

PictureLook::~PictureLook() {
    if (auto* materials = Ogre::MaterialManager::getSingletonPtr()) materials->remove(mMaterial);
}

void PictureLook::draw(const Ogre::TexturePtr& source, const Setting& setting, float time) {
    const unsigned width = source->getWidth(), height = source->getHeight();
    if (mTexture->getWidth() != width || mTexture->getHeight() != height)
        mTexture.rebuild(mName, width, height, Ogre::PF_BYTE_RGBA, Ogre::TU_RENDERTARGET);
    const KeptGlState kept;
    gl::drawInto(gl::idOf(mTexture.get()), static_cast<int>(width), static_cast<int>(height));
    if (!mProgram.use()) return;
    mProgram.read("pictureTex", gl::idOf(source))
        .set("key", Ogre::Vector4(static_cast<float>(setting.key), setting.reach, setting.soft, setting.spill))
        .set("keyColor", setting.color)
        .set("look", Ogre::Vector4(static_cast<float>(setting.screen), setting.lines, setting.strength, time))
        .set("size", static_cast<float>(width), static_cast<float>(height));
    gl::drawScreen();
}

} // namespace bbfx
