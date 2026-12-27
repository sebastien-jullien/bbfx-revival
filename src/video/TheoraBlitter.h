#pragma once

#include "../core/Gl.h"
#include "../fx/OwnedTexture.h"

#include <OgreMaterial.h>
#include <theora/theoradec.h>

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace bbfx {

/// Une image décodée, hors de la mémoire du décodeur : sa lumière, puis ses deux plans de couleur.
struct VideoPlanes {
    std::vector<std::uint8_t> bytes;
    int width[3] = {}, height[3] = {};

    /// Sans contexte graphique : le fil de décodage l'appelle.
    void copy(const th_ycbcr_buffer planes);
    std::size_t offset(int plane) const;
    /// Couleur moyenne, de 0 à 1.
    std::array<float, 3> mean() const;
};

/// Texture et matériau qui montrent une vidéo. La carte graphique convertit les couleurs : le
/// processeur ne fait que lui confier les octets du décodeur (OBJ-360-410).
class TheoraBlitter {
public:
    TheoraBlitter(const std::string& textureName, int width, int height);
    ~TheoraBlitter();

    /// Montre une image dont la partie visible commence à (left, top).
    void upload(const VideoPlanes& image, int left, int top);

    const std::string& getTextureName() const { return mTextureName; }
    const std::string& getMaterialName() const { return mMaterialName; }

private:
    std::string mTextureName;
    std::string mMaterialName;
    OwnedTexture mTexture;
    gl::Texture mPlanes[3];
    gl::Program mProgram{"video.frag"};
    GLuint mBuffer = 0;
    int mWidth;
    int mHeight;
};

} // namespace bbfx
