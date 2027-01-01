#pragma once

#include "../../core/AnimationNode.h"
#include "../../core/ParamSpec.h"
#include <OgreMaterial.h>
#include <string>

namespace bbfx {

/// MaterialAnimNode — animates UV transforms (scroll U/V speed, rotate speed,
/// scale) and alpha of an existing OGRE material, via DAG ports.
///
/// Equivalent of the BBFx 2006 `TextureScrollControllerValue`,
/// `TextureRotateControllerValue` and `AlphaControllerValue` engine bricks.
///
/// Several nodes may animate the same material: what it said before is kept once for all of
/// them, and given back when the last one leaves (cleanup / setEnabled(false)).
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

    Ogre::MaterialPtr mAnimated;        // la matière prise ; ce qu'elle disait avant est partagé entre les nœuds qui l'animent
    int mAnimatedLayer = -1;

    Ogre::MaterialPtr resolveMaterial();
    Ogre::TextureUnitState* resolveTUS(Ogre::MaterialPtr& outMat);
    /// Prend la matière et retient ce qu'elle disait, si aucun autre nœud ne l'a déjà fait.
    void take(const Ogre::MaterialPtr& material, const Ogre::TextureUnitState& layer);
    /// La rend : sa couche tout de suite, le reste au départ du dernier nœud qui l'anime.
    void letGo();
};

} // namespace bbfx
