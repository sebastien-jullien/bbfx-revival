#pragma once

#include <OgreMaterial.h>
#include <OgreTexture.h>
#include <theora/theoradec.h>
#include <cstdint>
#include <string>
#include <vector>

namespace bbfx {

/// Texture et matériau qui montrent une vidéo.
class TheoraBlitter {
public:
    TheoraBlitter(const std::string& textureName, int width, int height);
    ~TheoraBlitter();

    /// Recopie en RVBA la partie visible d'une image décodée. Sans contexte graphique : le fil
    /// de décodage peut l'appeler.
    static void convert(const th_ycbcr_buffer ycbcr, int left, int top, int width, int height,
                        std::vector<std::uint8_t>& rgba);
    /// Montre une image convertie.
    void upload(std::vector<std::uint8_t>& rgba);

    const std::string& getTextureName() const { return mTextureName; }
    const std::string& getMaterialName() const { return mMaterialName; }

private:
    std::string mTextureName;
    std::string mMaterialName;
    Ogre::TexturePtr mTexture;
    int mWidth;
    int mHeight;
};

} // namespace bbfx
