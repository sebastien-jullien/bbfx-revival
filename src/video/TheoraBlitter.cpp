#include "TheoraBlitter.h"
#include <OgreHardwarePixelBuffer.h>
#include <OgreMaterialManager.h>
#include <OgrePass.h>
#include <OgreTechnique.h>
#include <OgreTextureManager.h>
#include <algorithm>

namespace bbfx {

namespace {

/// Contributions de chaque composante, en virgule fixe (13 bits), d'après la norme BT.601.
struct Tables {
    int y[256], rv[256], gu[256], gv[256], bu[256];
    Tables() {
        for (int i = 0; i < 256; ++i) {
            y[i]  = static_cast<int>( 1.164f * (i - 16)  * 8192.0f);
            rv[i] = static_cast<int>( 1.596f * (i - 128) * 8192.0f);
            gu[i] = static_cast<int>(-0.391f * (i - 128) * 8192.0f);
            gv[i] = static_cast<int>(-0.813f * (i - 128) * 8192.0f);
            bu[i] = static_cast<int>( 2.018f * (i - 128) * 8192.0f);
        }
    }
};

std::uint8_t channel(int value) { return static_cast<std::uint8_t>(std::clamp(value >> 13, 0, 255)); }

} // namespace

TheoraBlitter::TheoraBlitter(const std::string& textureName, int width, int height)
    : mTextureName(textureName), mMaterialName(textureName + "_mat"), mWidth(width), mHeight(height)
{
    mTexture = Ogre::TextureManager::getSingleton().createManual(
        mTextureName, "General", Ogre::TEX_TYPE_2D, width, height, 0, Ogre::PF_BYTE_RGBA,
        Ogre::TU_DYNAMIC_WRITE_ONLY_DISCARDABLE);
    auto material = Ogre::MaterialManager::getSingleton().create(mMaterialName, "General");
    auto* pass = material->getTechnique(0)->getPass(0);
    pass->createTextureUnitState(mTextureName);
    pass->setLightingEnabled(false);
}

TheoraBlitter::~TheoraBlitter() {
    // OGRE garde ses ressources tant qu'on ne les retire pas : le même fichier ne pourrait pas se rouvrir.
    auto& textures = Ogre::TextureManager::getSingleton();
    if (textures.getByName(mTextureName)) textures.remove(mTextureName);
    auto& materials = Ogre::MaterialManager::getSingleton();
    if (materials.getByName(mMaterialName)) materials.remove(mMaterialName);
}

void TheoraBlitter::convert(const th_ycbcr_buffer ycbcr, int left, int top, int width, int height,
                            std::vector<std::uint8_t>& rgba) {
    static const Tables t;
    rgba.resize(static_cast<std::size_t>(width) * height * 4);
    // La couleur peut être enregistrée à demi-définition, dans un sens ou dans les deux.
    const int halfX = ycbcr[1].width < ycbcr[0].width, halfY = ycbcr[1].height < ycbcr[0].height;
    auto* out = rgba.data();
    for (int row = top; row < top + height; ++row) {
        const auto* luma = ycbcr[0].data + static_cast<std::ptrdiff_t>(ycbcr[0].stride) * row;
        const auto* blue = ycbcr[1].data + static_cast<std::ptrdiff_t>(ycbcr[1].stride) * (row >> halfY);
        const auto* red  = ycbcr[2].data + static_cast<std::ptrdiff_t>(ycbcr[2].stride) * (row >> halfY);
        for (int column = left; column < left + width; ++column, out += 4) {
            const int y = t.y[luma[column]], cb = blue[column >> halfX], cr = red[column >> halfX];
            out[0] = channel(y + t.rv[cr]);
            out[1] = channel(y + t.gu[cb] + t.gv[cr]);
            out[2] = channel(y + t.bu[cb]);
            out[3] = 255;
        }
    }
}

void TheoraBlitter::upload(std::vector<std::uint8_t>& rgba) {
    mTexture->getBuffer()->blitFromMemory(Ogre::PixelBox(mWidth, mHeight, 1, Ogre::PF_BYTE_RGBA, rgba.data()));
}

} // namespace bbfx
