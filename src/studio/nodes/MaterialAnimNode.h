#pragma once

#include "../../core/AnimationNode.h"
#include "../../core/ParamSpec.h"
#include <OgreMaterial.h>
#include <OgreColourValue.h>
#include <OgreBlendMode.h>
#include <string>

namespace bbfx {

/// MaterialAnimNode — animates UV transforms (scroll U/V speed, rotate speed,
/// scale) and alpha of an existing OGRE material, via DAG ports.
///
/// Equivalent of the BBFx 2006 `TextureScrollControllerValue`,
/// `TextureRotateControllerValue` and `AlphaControllerValue` engine bricks.
///
/// The node backs up the original TUS state on the first apply and restores
/// it on cleanup / setEnabled(false).
class MaterialAnimNode : public AnimationNode {
public:
    explicit MaterialAnimNode(const std::string& name);
    ~MaterialAnimNode() override = default;

    void update() override;
    void restartAt(double seconds) override { mScrollUOffset = mScrollVOffset = mRotateOffset = 0.0f; mCarry = static_cast<float>(seconds); }
    void cleanup() override;
    void setEnabled(bool en) override;
    std::string getTypeName() const override { return "MaterialAnimNode"; }

    const std::string& getTargetMaterial() const { return mTargetMaterial; }
    float getScrollUOffset() const { return mScrollUOffset; }
    float getRotateOffset()  const { return mRotateOffset;  }

private:
    ParamSpec mSpec;
    std::string mTargetMaterial;
    int   mLayerIndex = 0;
    float mScrollUOffset = 0.0f;
    float mScrollVOffset = 0.0f;
    float mRotateOffset  = 0.0f;
    float mCarry = 0.0f;        // temps à rattraper après restartAt

    // Backup state
    bool  mBackupCaptured = false;
    Ogre::MaterialPtr mBackupMaterialRef;       // resolved material (cached)
    int   mBackupLayerIndex = -1;
    float mBackupTexUScroll = 0.0f, mBackupTexVScroll = 0.0f;
    float mBackupTexUScale  = 1.0f, mBackupTexVScale  = 1.0f;
    float mBackupTexRotateRad = 0.0f;
    Ogre::ColourValue mBackupDiffuse {1, 1, 1, 1};
    Ogre::ColourValue mBackupAmbient, mBackupGlow;
    bool mBackupLit = true, mBackupDepthWrite = true;
    Ogre::SceneBlendType mBackupSceneBlending = Ogre::SBT_REPLACE;
    // N10 — `mBackupSceneBlendEnabled` retiré (membre mort : jamais lu/écrit).

    Ogre::MaterialPtr resolveMaterial();
    Ogre::TextureUnitState* resolveTUS(Ogre::MaterialPtr& outMat);
    void captureBackupIfNeeded();
    void restoreBackup();
};

} // namespace bbfx
