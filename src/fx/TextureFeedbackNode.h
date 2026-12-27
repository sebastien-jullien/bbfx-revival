#pragma once

#include "../core/AnimationNode.h"
#include "../core/ParamSpec.h"
#include <OgreTexture.h>
#include <OgreMaterial.h>
#include <string>
#include <vector>
#include <cstdint>

namespace bbfx {

/// TextureFeedbackNode — l'image précédente revient dans la suivante : traînées, zoom et
/// rotation. La source (`source_texture`) est lue en petit à chaque image, mélangée à
/// l'image précédente affaiblie et déplacée, puis montrée par le matériau `material_out`.
/// Calcul fait par le processeur ; la boucle sur la carte graphique est prévue en 3.6.
class TextureFeedbackNode : public AnimationNode {
public:
    enum class BlendMode { Additive, Screen, Max };

    explicit TextureFeedbackNode(const std::string& name);
    ~TextureFeedbackNode() override;

    void update() override;
    void cleanup() override;
    std::string getTypeName() const override { return "TextureFeedbackNode"; }

    const std::string& getGeneratedMaterialName() const { return mGeneratedMaterialName; }
    BlendMode getBlendMode() const { return mBlendMode; }
    bool wasClearedThisFrame() const { return mWasClearedThisFrame; }

    /// L'image de l'écho, RVBA. Pour les tests.
    const std::vector<uint8_t>& getTrail() const { return mAccum; }

private:
    ParamSpec mSpec;
    Ogre::MaterialPtr mGeneratedMaterial;
    std::string mGeneratedMaterialName;

    BlendMode mBlendMode = BlendMode::Screen;
    bool mPrevClearState = false;
    bool mWasClearedThisFrame = false;

    // M6 — accumulateur de feedback CPU + texture dynamique d'affichage.
    static constexpr int kFbW = 256;
    static constexpr int kFbH = 256;
    Ogre::TexturePtr      mFeedbackTex;
    std::string           mFeedbackTexName;
    std::vector<uint8_t>  mAccum;    // RGBA, kFbW*kFbH*4 — état du feedback
    std::vector<uint8_t>  mSrcBuf;   // RGBA, scratch source downsamplée
    float mFbDecay = 0.95f, mFbZoom = 1.0f, mFbDx = 0, mFbDy = 0, mFbRot = 0; // params feedback courants

    static int sCounter;

    void buildMaterialIfNeeded();
    void ensureFeedbackTexture();
    // M6 — un pas de feedback CPU : lit `srcTexName`, mélange dans mAccum, upload.
    void stepFeedback(const std::string& srcTexName, float decay, float zoom,
                      float dx, float dy, float rot);
};

} // namespace bbfx
