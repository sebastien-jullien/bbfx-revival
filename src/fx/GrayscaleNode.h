#pragma once

#include "../core/AnimationNode.h"
#include "../core/Gl.h"
#include "../core/ParamSpec.h"
#include "OwnedTexture.h"

#include <string>

namespace bbfx {

/// Une image passée au gris (luminance BT.709), par la carte graphique. La source est une texture
/// choisie, ou l'image d'un nœud relié à `source` : vidéo, bruit, spectre… Elle est recalculée à
/// chaque image, puisque la source peut bouger.
class GrayscaleNode : public AnimationNode {
public:
    explicit GrayscaleNode(const std::string& name);
    ~GrayscaleNode() override;

    void update() override;
    void cleanup() override;
    std::string getTypeName() const override { return "GrayscaleNode"; }

    Ogre::TexturePtr getTexture() const { return mTex.get(); }
    const std::string& getTextureName() const { return mTexName; }

    /// Dernier calcul fait. Pour les essais.
    bool wasRendered() const { return mRendered; }
    float lastMix() const { return mLastMix; }

private:
    ParamSpec mSpec;
    OwnedTexture mTex;
    std::string mTexName;
    std::string mRefused;               ///< image introuvable, déjà cherchée sur le disque
    float mLastMix = -1.0f, mLastIntensity = -1.0f;
    bool mRendered = false;
    gl::Program mProgram{"grayscale.frag"};
};

} // namespace bbfx
