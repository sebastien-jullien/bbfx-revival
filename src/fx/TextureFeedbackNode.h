#pragma once

#include "../core/AnimationNode.h"
#include "../core/Gl.h"
#include "../core/ParamSpec.h"
#include "OwnedTexture.h"

#include <OgreMaterial.h>

#include <cstdint>
#include <string>
#include <vector>

namespace bbfx {

/// L'image précédente revient dans la suivante : traînées, zoom et rotation. Calculé par la carte
/// graphique dans deux images en virgule flottante qui s'échangent : l'écho s'éteint jusqu'au noir
/// et ne dérive pas. L'allure ne dépend pas du nombre d'images par seconde.
class TextureFeedbackNode : public AnimationNode {
public:
    enum class BlendMode { Additive, Screen, Max };

    explicit TextureFeedbackNode(const std::string& name);
    ~TextureFeedbackNode() override;

    void update() override;
    void restartAt(double) override { mRestart = true; }
    void cleanup() override;
    std::string getTypeName() const override { return "TextureFeedbackNode"; }

    const std::string& getGeneratedMaterialName() const { return mMaterialName; }
    BlendMode getBlendMode() const { return mBlendMode; }
    bool wasClearedThisFrame() const { return mCleared; }

    /// L'image de l'écho, RVBA, relue de la carte. Pour les essais.
    std::vector<std::uint8_t> getTrail() const;

private:
    ParamSpec mSpec;
    Ogre::MaterialPtr mMaterial;
    std::string mMaterialName, mTextureName;
    BlendMode mBlendMode = BlendMode::Screen;
    bool mWantedClear = false, mCleared = false, mRestart = false;

    gl::Texture mEcho[2];
    int mNow = 0;
    OwnedTexture mShown;
    gl::Program mStep{"feedback.frag"}, mCopy{"copy.frag"};
};

} // namespace bbfx
