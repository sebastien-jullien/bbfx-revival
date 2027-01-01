#include "FullscreenOverlayNode.h"
#include "../../fx/Picture.h"
#include "../../core/Meter.h"
#include "../render/Drawable.h"
#include "../../core/Animator.h"
#include "../../core/Language.h"
#include "../../core/NodeSettings.h"
#include "../../core/Preload.h"
#include <OgreCamera.h>
#include <OgreMaterialManager.h>
#include <OgreTechnique.h>
#include <OgrePass.h>
#include <algorithm>
#include <cmath>
#include <utility>

namespace bbfx {

int FullscreenOverlayNode::sCounter = 0;

namespace {

/// Une image tenue devant l'œil se place devant chaque vue. Celle d'une lampe n'est pas un œil : l'image y mettrait à
/// l'ombre tout ce que la lampe éclaire.
class ScreenPicture : public Ogre::Rectangle2D {
public:
    ScreenPicture() : Ogre::Rectangle2D(true) {}
    void _updateRenderQueue(Ogre::RenderQueue* queue) override {
        if (!Drawable::sCastersOnly) Ogre::Rectangle2D::_updateRenderQueue(queue);
    }
};

/// Un rectangle tenu devant l'œil à une distance donnée, aux bonnes dimensions pour la vue qui le
/// dessine : il suit la caméra à l'image près, mouvement et focale compris.
class LockedPicture : public ScreenPicture {
public:
    LockedPicture() { setUseIdentityProjection(false); }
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

} // namespace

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
    if (mScreenQuad && !en) mScreenQuad->setVisible(false);         // rallumé, update() le remontre s'il a de quoi
}

void FullscreenOverlayNode::setUserVisible(bool v) {
    AnimationNode::setUserVisible(v);
    if (mScreenQuad && !v) mScreenQuad->setVisible(false);
}

void FullscreenOverlayNode::update() {
    if (!mEnabled || !mScene) return;

    auto& in = getInputs();

    // v3.5.2 Sprint S8 Lot AC — material resolution priority:
    //   1) `material_source` port linked → pull upstream mirror (Pattern 3)
    //   2) ParamSpec `material` STRING (default "BaseWhite")
    // The Pattern 3 consumer probes well-known producer mirror names and
    // auto-wraps a texture name into a single-TUS material if needed.
    bool live = false, linked = false;
    std::string wanted = resolveMaterialFromSource(live, linked);
    const auto& own = mSpec.getParam("material")->stringVal;
    // Une source reliée qui n'a rien à montrer ne montre rien : le blanc d'office ne prend pas sa place.
    const bool nothing = wanted.empty() && linked && (own.empty() || own == "BaseWhite");
    if (wanted.empty()) wanted = own.empty() ? "BaseWhite" : own;
    const auto base = Ogre::MaterialManager::getSingleton().getByName(wanted);
    // Jusqu'à ce que la nouvelle matière soit prête, l'ancienne reste.
    if (!nothing && base && (wanted != mCurrentMaterialName || !mClonedMaterial || base->getHandle() != mSourceHandle) && Preload::instance().ready(wanted))
        applyMaterial(base, live || isMovingMixture(base));         // aussi quand un MaterialBridge l'a posée
    const bool missing = !nothing && !base;
    setErrorText(missing ? trWith("Material not found: {}", wanted) : "");

    // Apply alpha each frame via the clone — I-1740
    float alpha = 1.0f;
    auto itAlpha = in.find("alpha");
    if (itAlpha != in.end()) alpha = itAlpha->second->getValue();
    if (alpha < 0.0f) alpha = 0.0f; else if (alpha > 1.0f) alpha = 1.0f;
    if (const bool open = mOwnsClone && linkedSeeThrough(*this, "material_source"); mClonedMaterial && open != mOpenGround) {
        setOpenGround(*mClonedMaterial, open);
        mOpenGround = open;
        mFade.forget();
    }
    if (mClonedMaterial) mFade.put(*mClonedMaterial, alpha);

    // Visible port (DAG): combine with mEnabled / mUserVisible — I-1740
    bool visiblePortOk = true;
    auto itVis = in.find("visible");
    if (itVis != in.end()) visiblePortOk = (itVis->second->getValue() >= 0.5f);
    const bool finalVisible = mEnabled && mUserVisible && visiblePortOk && !nothing && !missing && mClonedMaterial;
    const bool locked = mSpec.getParam("mode")->stringVal == "camera_locked";
    if (!mScreenQuad || locked != mLocked) rebuildScreenQuad();
    if (!mScreenQuad) return;
    if (mLocked) static_cast<LockedPicture*>(mScreenQuad)->place(std::max(valueOf(*this, "distance"), 0.01f), valueOf(*this, "size"));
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
    for (const auto& name : std::exchange(mWraps, {})) Ogre::MaterialManager::getSingleton().remove(name, Ogre::RGN_DEFAULT);
}

void FullscreenOverlayNode::rebuildScreenQuad() {
    if (!mScene) return;
    destroyScreenQuad();

    const std::string uid = "fso_quad_" + std::to_string(sCounter) + "_" + getName();

    mLocked = mSpec.getParam("mode")->stringVal == "camera_locked";
    mScreenQuad = mLocked ? new LockedPicture() : new ScreenPicture();
    mScreenQuad->setCorners(-1.0f, 1.0f, 1.0f, -1.0f); // NDC fullscreen
    mScreenQuad->setBoundingBox(Ogre::AxisAlignedBox::BOX_INFINITE);
    mScreenQuad->setRenderQueueGroup(static_cast<Ogre::uint8>(mLocked ? Ogre::RENDER_QUEUE_MAIN : Ogre::RENDER_QUEUE_OVERLAY));

    if (mClonedMaterial) mScreenQuad->setMaterial(mClonedMaterial);

    mScreenQuadNode = mScene->getRootSceneNode()->createChildSceneNode(uid + "_node");
    Meter::own(*mScreenQuadNode, *this);
    mScreenQuadNode->attachObject(mScreenQuad);
    mScreenQuad->setVisible(false);         // update() le montre, s'il a une matière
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

std::string FullscreenOverlayNode::resolveMaterialFromSource(bool& outLive, bool& linked) {
    // v3.5.2 Sprint S8 Lot AC — Pattern 3 (entity-link consumer pulling a
    // ParamSpec mirror). Probe upstream nodes on the `material_source` port
    // for well-known producer mirrors. If the value resolves to a texture
    // name (not an existing material), auto-wrap into a single-TUS material.
    //
    // v3.5.2 Lot AU.25 — `outLive` distinguishes producers whose material
    // mutates per-frame (TUS texture name swaps, scrolls, …) — only the
    // `material_out` mirror is treated as live. The auto-wrap path stays
    // clone-able (the wrap material is static once created).
    outLive = linked = false;
    auto* animator = Animator::instance();
    if (!animator) return std::string();

    auto& inputs = getInputs();
    auto it = inputs.find("material_source");
    if (it == inputs.end()) return std::string();

    for (const auto* output : animator->getSourcePorts(it->second)) {
        linked = true;
        if (!output->getNode()->isEnabled()) continue;          // éteint, il retire son effet
        auto* spec = output->getNode()->getParamSpec();
        if (!spec) continue;
        if (auto* p = spec->getParam("material_out"); p && !p->stringVal.empty()) {
            auto& mm = Ogre::MaterialManager::getSingleton();
            if (const auto made = mm.getByName(p->stringVal)) {
                // Un mélange fait bouger ses couches : il se montre tel quel. Une seule couche garde sa texture : le
                // nœud en prend une copie, et son opacité reste à lui.
                outLive = made->getTechnique(0)->getPass(0)->getNumTextureUnitStates() > 1;
                return p->stringVal;
            }
            // material_out points to a not-yet-created material → fall through to
            // the auto-wrap path below as a static fallback.
        }
        if (const std::string v = offeredBy(*output, {"texture_out", "texture", "current_texture"}); !v.empty()) {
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
                mWraps.push_back(matName);
            }
            return matName;
        }
    }
    return std::string();
}

void FullscreenOverlayNode::applyMaterial(const Ogre::MaterialPtr& base, bool live) {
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

    mCurrentMaterialName = base->getName();
    mSourceHandle = base->getHandle();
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
    } else {
        mClonedMaterialName = "FullscreenOverlay/" + std::to_string(sCounter) + "/"
                            + getName() + "_mat";
        // The default group: a source material may live in OGRE's internal group, which has no
        // folders, and its pictures would not load.
        mClonedMaterial = copyMaterial(base, mClonedMaterialName);
        mOwnsClone = true;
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
    mFade.forget();
    mOpenGround = false;
}

} // namespace bbfx
