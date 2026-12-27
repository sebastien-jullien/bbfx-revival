#include "OwnedTexture.h"

#include <OgreHardwarePixelBuffer.h>
#include <OgreRenderTexture.h>
#include <OgreResourceGroupManager.h>
#include <OgreTextureManager.h>

namespace bbfx {

bool OwnedTexture::ensure(const std::string& name, unsigned width, unsigned height) {
    if (!Ogre::TextureManager::getSingletonPtr() || width == 0 || height == 0) return false;
    if (mTexture && mTexture->getWidth() == width && mTexture->getHeight() == height) return false;
    rebuild(name, width, height);
    return true;
}

void OwnedTexture::rebuild(const std::string& name, unsigned width, unsigned height, Ogre::PixelFormat format, int usage) {
    auto* manager = Ogre::TextureManager::getSingletonPtr();
    if (!manager || width == 0 || height == 0) return;
    if (mTexture) {
        mTexture->unload();
        mTexture->setWidth(width);
        mTexture->setHeight(height);
        mTexture->createInternalResources();
        return;
    }
    const auto& group = Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME;
    // Un matériau d'un projet rouvert a pu demander ce nom avant la création du nœud.
    if (auto placeholder = manager->getByName(name, group)) manager->remove(placeholder);
    mTexture = manager->createManual(name, group, Ogre::TEX_TYPE_2D, width, height, 0, format, usage);
}

void OwnedTexture::release() {
    if (!mTexture) return;
    if (auto* manager = Ogre::TextureManager::getSingletonPtr()) {
        mTexture->unload();
        manager->remove(mTexture);
    }
    mTexture.reset();
}

Ogre::RenderTexture* OwnedTexture::target() const {
    return mTexture ? mTexture->getBuffer()->getRenderTarget() : nullptr;
}

} // namespace bbfx
