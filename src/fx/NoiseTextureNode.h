#pragma once

#include "../core/AnimationNode.h"
#include "../core/Gl.h"
#include "../core/ParamSpec.h"
#include "OwnedTexture.h"

#include <array>
#include <string>

namespace bbfx {

/// Un bruit gris (Perlin, Worley, simplex, Voronoï) dans une texture, calculé par la carte
/// graphique (noise.frag). Même réglages, même image ; refait seulement quand un réglage change.
class NoiseTextureNode : public AnimationNode {
public:
    enum class NoiseType { Perlin, Worley, Simplex, Voronoi };

    explicit NoiseTextureNode(const std::string& name);
    ~NoiseTextureNode() override;

    void update() override;
    void cleanup() override;
    std::string getTypeName() const override { return "NoiseTextureNode"; }

    Ogre::TexturePtr getTexture() const { return mTex.get(); }
    const std::string& getTextureName() const { return mTexName; }
    NoiseType getNoiseType() const { return mNoiseType; }

private:
    ParamSpec mSpec;
    OwnedTexture mTex;
    std::string mTexName;
    NoiseType mNoiseType = NoiseType::Perlin;
    std::array<float, 10> mDrawn{};      // réglages de l'image affichée
    bool mFresh = true;
    gl::Program mProgram{"noise.frag"};
};

} // namespace bbfx
