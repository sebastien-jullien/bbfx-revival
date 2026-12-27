#include "FullscreenOverlayNode.h"
#include "../../core/Meter.h"
#include "MaterialOpacity.h"
#include "../../core/NodeSettings.h"
#include "../../core/Animator.h"
#include <OgreCamera.h>
#include <OgreMaterialManager.h>
#include <OgreTechnique.h>
#include <OgrePass.h>
#include <OgreRoot.h>
#include <cmath>
#include <iostream>

namespace bbfx {

int FullscreenOverlayNode::sCounter = 0;

/// Un rectangle tenu devant l'œil à une distance donnée, aux bonnes dimensions pour la vue qui le
/// dessine : il suit la caméra à l'image près, mouvement et focale compris.
class CameraPicture : public Ogre::Rectangle2D {
public:
    CameraPicture() : Ogre::Rectangle2D(true) { setUseIdentityProjection(false); }
    void place(float distance, float size) { mDistance = distance; mSize = size; }
    void _notifyCurrentCamera(Ogre::Camera* camera) override {
        Ogre::Rectangle2D::_notifyCurrentCamera(camera);
        const float half = Ogre::Math::Tan(camera->getFOVy() * 0.5f) * mDistance * mSize;
        mPlace = Ogre::Matrix4(half * camera->getAspectRatio(), 0, 0, 0, 0, half, 0, 0, 0, 0, 1, -mDistance, 0, 0, 0, 1);
    }
    void getWorldTransforms(Ogre::Matrix4* out) const override { *out = mPlace; }
    Ogre::Real getSquaredViewDepth(const Ogre::Camera*) const override { return mDistance * mDistance; }

private:
    float mDistance = 100.0f, mSize = 1.0f;
    Ogre::Matrix4 mPlace = Ogre::Matrix4::IDENTITY;
};

FullscreenOverlayNode::FullscreenOverlayNode(const std::string& name, Ogre::SceneManager* scene)
    : AnimationNode(name), mScene(scene)
{
    // ParamSpec
    ParamDef matDef;
    matDef.name = "material"; matDef.label = "Material"; matDef.type = ParamType::MATERIAL;
    matDef.stringVal = "BaseWhite";
    mSpec.addParam(matDef);

    ParamDef modeDef;
    modeDef.name = "mode"; modeDef.label = "Mode"; modeDef.type = ParamType::ENUM;
    modeDef.stringVal = "screen_aligned";
    modeDef.choices = {"screen_aligned", "camera_locked"};
    modeDef.tooltip = "Screen: in front of everything. Camera: it follows the camera, with a real depth.";
    mSpec.addParam(modeDef);

    setParamSpec(&mSpec);

    // Ports DAG
    addInput(new AnimationPort("alpha", 1.0f));
    addInput(new AnimationPort("visible", 1.0f));
    NodeSettings(*this, mSpec)
        .number("distance", "Distance", 100.0f, 0.5f, 2000.0f, "Camera mode: what is closer than this hides the picture")
        .number("size", "Size", 1.0f, 0.01f, 4.0f, "Camera mode. 1 fills the view");
    addInput(new AnimationPort("material_source", 0.0f, true));   // v3.5.2 Sprint S8 Lot AC — entity-link consumer (Pattern 3)

    // v3.5.2 Sprint S8 Lot AC — `entity` OUTPUT exposes this overlay as a target
    // for upstream MaterialBridgeNode (Pattern 1 producer side, identical to
    // SceneObjectNode). Enables `fso.entity → mb.entity` linking.
    addOutput(new AnimationPort("entity", 0.0f));

    // v3.5.2 Sprint S7 Lot Z — port tooltips (Inspector hover help)
    setPortTooltip("alpha",         "Animable opacity 0..1 of the fullscreen quad (multiplies material alpha).");
    setPortTooltip("visible",       "Boolean gate (>=0.5 visible). Use for beat-driven blink without rebuilding the quad.");
    setPortTooltip("material_source",
                   "Entity-link consumer (Pattern 3) - pulls a `material_out`/`texture_out` mirror from any upstream "
                   "producer (TextureBlend, VideoCrossfade, TheoraClip, NoiseTexture, Grayscale, ...). "
                   "When linked, supersedes the static `material` ParamSpec. Auto-wraps a texture name into "
                   "a single-TUS material if needed.");

    sCounter++;
}

FullscreenOverlayNode::~FullscreenOverlayNode() {
    cleanup();
}

void FullscreenOverlayNode::setEnabled(bool en) {
    AnimationNode::setEnabled(en);
    if (mScreenQuad)   mScreenQuad->setVisible(en && mUserVisible);
}

void FullscreenOverlayNode::setUserVisible(bool v) {
    AnimationNode::setUserVisible(v);
    if (mScreenQuad)   mScreenQuad->setVisible(v && mEnabled);
}

void FullscreenOverlayNode::update() {
    if (!mEnabled || !mScene) return;

    auto& in = getInputs();

    // v3.5.2 Sprint S8 Lot AC — material resolution priority:
    //   1) `material_source` port linked → pull upstream mirror (Pattern 3)
    //   2) ParamSpec `material` STRING (default "BaseWhite")
    // The Pattern 3 consumer probes well-known producer mirror names and
    // auto-wraps a texture name into a single-TUS material if needed.
    bool requestedLive = false;
    std::string requestedMat = resolveMaterialFromSource(requestedLive);
    if (requestedMat.empty()) {
        auto* matParam = mSpec.getParam("material");
        requestedMat = (matParam && !matParam->stringVal.empty())
                     ? matParam->stringVal : std::string("BaseWhite");
        requestedLive = false;
    }
    if (requestedMat != mCurrentMaterialName || !mClonedMaterial) {
        applyMaterial(requestedMat, requestedLive);
    }

    // Apply alpha each frame via the clone — I-1740
    float alpha = 1.0f;
    auto itAlpha = in.find("alpha");
    if (itAlpha != in.end()) alpha = itAlpha->second->getValue();
    if (alpha < 0.0f) alpha = 0.0f; else if (alpha > 1.0f) alpha = 1.0f;
    if (mClonedMaterial && alpha != mPrevAlpha) {
        setUnlitOpacity(*mClonedMaterial, alpha);
        mPrevAlpha = alpha;
    }

    // Visible port (DAG): combine with mEnabled / mUserVisible — I-1740
    bool visiblePortOk = true;
    auto itVis = in.find("visible");
    if (itVis != in.end()) visiblePortOk = (itVis->second->getValue() > 0.5f);
    bool finalVisible = mEnabled && mUserVisible && visiblePortOk;
    const bool locked = mSpec.getParam("mode")->stringVal == "camera_locked";
    if (!mScreenQuad || locked != mLocked) rebuildScreenQuad();
    if (!mScreenQuad) return;
    if (mLocked) static_cast<CameraPicture*>(mScreenQuad)->place(std::max(valueOf(*this, "distance"), 0.01f), valueOf(*this, "size"));
    mScreenQuad->setVisible(finalVisible);
}

void FullscreenOverlayNode::cleanup() {
    destroyScreenQuad();

    if (mClonedMaterial) {
        // Only destroy clones we own. Live producer aliases (mOwnsClone=false)
        // belong to the upstream node (TextureBlend, TheoraClip, …) and must
        // outlive this overlay — removing them would yank the producer's
        // material from under it.
        if (mOwnsClone && !mClonedMaterialName.empty()) {
            Ogre::MaterialManager::getSingleton().remove(mClonedMaterialName);
        }
        mClonedMaterial.reset();
        mClonedMaterialName.clear();
        mOwnsClone = false;
    }
}

void FullscreenOverlayNode::rebuildScreenQuad() {
    if (!mScene) return;
    destroyScreenQuad();

    const std::string uid = "fso_quad_" + std::to_string(sCounter) + "_" + getName();

    mLocked = mSpec.getParam("mode")->stringVal == "camera_locked";
    mScreenQuad = mLocked ? new CameraPicture() : new Ogre::Rectangle2D(true);
    mScreenQuad->setCorners(-1.0f, 1.0f, 1.0f, -1.0f); // NDC fullscreen
    mScreenQuad->setBoundingBox(Ogre::AxisAlignedBox::BOX_INFINITE);
    mScreenQuad->setRenderQueueGroup(static_cast<Ogre::uint8>(mLocked ? Ogre::RENDER_QUEUE_MAIN : Ogre::RENDER_QUEUE_OVERLAY));

    if (mClonedMaterial) {
        mScreenQuad->setMaterial(mClonedMaterial);
    } else {
        auto* matParam = mSpec.getParam("material");
        const std::string& matName = (matParam && !matParam->stringVal.empty())
                                   ? matParam->stringVal : std::string("BaseWhite");
        auto matPtr = Ogre::MaterialManager::getSingleton().getByName(matName);
        if (matPtr) mScreenQuad->setMaterial(matPtr);
        mCurrentMaterialName = matName;
    }

    mScreenQuadNode = mScene->getRootSceneNode()->createChildSceneNode(uid + "_node");
    Meter::own(*mScreenQuadNode, *this);
    mScreenQuadNode->attachObject(mScreenQuad);

    mScreenQuad->setVisible(mEnabled && mUserVisible);
}

void FullscreenOverlayNode::destroyScreenQuad() {
    if (!mScene) return;
    if (mScreenQuadNode && mScreenQuad) {
        mScreenQuadNode->detachObject(mScreenQuad);
    }
    if (mScreenQuad) {
        delete mScreenQuad;
        mScreenQuad = nullptr;
    }
    if (mScreenQuadNode) {
        mScene->destroySceneNode(mScreenQuadNode);
        mScreenQuadNode = nullptr;
    }
}

std::string FullscreenOverlayNode::resolveMaterialFromSource(bool& outLive) {
    // v3.5.2 Sprint S8 Lot AC — Pattern 3 (entity-link consumer pulling a
    // ParamSpec mirror). Probe upstream nodes on the `material_source` port
    // for well-known producer mirrors. If the value resolves to a texture
    // name (not an existing material), auto-wrap into a single-TUS material.
    //
    // v3.5.2 Lot AU.25 — `outLive` distinguishes producers whose material
    // mutates per-frame (TUS texture name swaps, scrolls, …) — only the
    // `material_out` mirror is treated as live. The auto-wrap path stays
    // clone-able (the wrap material is static once created).
    outLive = false;
    auto* animator = Animator::instance();
    if (!animator) return std::string();

    auto& inputs = getInputs();
    auto it = inputs.find("material_source");
    if (it == inputs.end()) return std::string();

    auto sources = animator->getSourceNodes(it->second);
    for (auto* src : sources) {
        if (!src) continue;
        auto* spec = src->getParamSpec();
        if (!spec) continue;
        // Live producers expose `material_out` (Pattern 2). Their material
        // mutates each frame and MUST be bound directly, not cloned.
        if (auto* p = spec->getParam("material_out"); p && !p->stringVal.empty()) {
            auto& mm = Ogre::MaterialManager::getSingleton();
            if (mm.getByName(p->stringVal).get()) {
                outLive = true;
                return p->stringVal;
            }
            // material_out points to a not-yet-created material → fall through to
            // the auto-wrap path below as a static fallback.
        }
        static const char* kMirrors[] = {
            "texture_out",      // Grayscale, NoiseTexture, Spectrogram
            "texture",          // legacy mirror
            "current_texture",  // TextureCycleNode
        };
        for (const char* mname : kMirrors) {
            auto* p = spec->getParam(mname);
            if (!p || p->stringVal.empty()) continue;
            const std::string& v = p->stringVal;
            // Material existant ? direct (clone-able — not a live mutator).
            auto& mm = Ogre::MaterialManager::getSingleton();
            if (mm.getByName(v).get()) return v;
            // Sinon, c'est un texture name — auto-wrap.
            std::string matName = "FullscreenOverlay/wrap/" + getName() + "/" + v;
            auto wrapped = mm.getByName(matName);
            if (!wrapped) {
                wrapped = mm.create(matName, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
                auto* pass = wrapped->getTechnique(0)->getPass(0);
                pass->createTextureUnitState(v);
                pass->setLightingEnabled(false);
            }
            return matName;
        }
    }
    return std::string();
}

void FullscreenOverlayNode::applyMaterial(const std::string& name, bool live) {
    if (name == mCurrentMaterialName && mClonedMaterial) return;

    // Drop previous clone if WE owned it. Live aliases must not be removed —
    // they belong to the upstream producer.
    if (mClonedMaterial) {
        if (mOwnsClone && !mClonedMaterialName.empty()) {
            Ogre::MaterialManager::getSingleton().remove(mClonedMaterialName);
        }
        mClonedMaterial.reset();
        mClonedMaterialName.clear();
        mOwnsClone = false;
    }

    if (name.empty()) {
        mCurrentMaterialName = name;
        return;
    }

    auto base = Ogre::MaterialManager::getSingleton().getByName(name);
    if (!base) {
        mCurrentMaterialName = name; // accept reference even if not loaded yet
        return;
    }

    if (live) {
        // v3.5.2 Lot AU.25 — Producer-owned, mutating material (TextureBlend,
        // TheoraClip, VideoCrossfade, …). Bind the live pointer DIRECTLY so
        // per-frame TUS mutations (texture name swaps, scroll offsets, mask
        // sweeps) propagate to the overlay quad. Cloning here would snapshot
        // the producer's TUS state at first bind and freeze the visual — the
        // exact symptom of demo_texture_set "rien ne bouge".
        // The producer creates its material in the DEFAULT resource group so
        // textures resolve correctly (TextureBlendNode.cpp:127-142 contract).
        // Alpha / scene-blend setup below mutates the producer's material in
        // place — acceptable because an FX producer expects an overlay-style
        // consumer (single sink) and the alpha is the overlay's prerogative.
        mClonedMaterial = base;
        mClonedMaterialName.clear();        // no clone of our own
        mOwnsClone = false;
        mCurrentMaterialName = name;
    } else {
        mClonedMaterialName = "FullscreenOverlay/" + std::to_string(sCounter) + "/"
                            + getName() + "_mat";
        // The default group: a source material may live in OGRE's internal group, which has no
        // folders, and its pictures would not load.
        mClonedMaterial = copyMaterial(base, mClonedMaterialName);
        mOwnsClone = true;
        mCurrentMaterialName = name;
    }

    // A fullscreen overlay is rendered in screen space — there is no lighting there.
    // Force every pass unlit so a *lit* source material shows its textures at full intensity
    // instead of going dark/black on the overlay quad.
    for (unsigned t = 0; t < mClonedMaterial->getNumTechniques(); ++t) {
        auto* tech = mClonedMaterial->getTechnique(t);
        for (unsigned p = 0; p < tech->getNumPasses(); ++p) {
            tech->getPass(p)->setLightingEnabled(false);
        }
    }

    if (mScreenQuad)   mScreenQuad->setMaterial(mClonedMaterial);

    // A brand-new clone hasn't had the alpha/scene-blend setup applied yet — force the
    // alpha pass to re-run next update() (otherwise a clone that arrives while alpha is
    // unchanged stays fully opaque, with the source material's default scene_blend).
    mPrevAlpha = -1.0f;
}

} // namespace bbfx
