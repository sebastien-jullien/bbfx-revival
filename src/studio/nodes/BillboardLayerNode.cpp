#include "BillboardLayerNode.h"
#include "../../fx/Picture.h"
#include "../../core/Meter.h"
#include "../../core/Animator.h"
#include "../../core/Language.h"
#include "../../core/Preload.h"
#include <OgreBillboard.h>
#include <OgreMaterialManager.h>
#include <OgreTechnique.h>
#include <OgreTextureUnitState.h>
#include <OgrePass.h>
#include <algorithm>
#include <cmath>
#include <utility>

namespace bbfx {

int BillboardLayerNode::sCounter = 0;

BillboardLayerNode::BillboardLayerNode(const std::string& name, Ogre::SceneManager* scene)
    : AnimationNode(name), mScene(scene)
{
    sCounter++;

    ParamDef matDef;
    matDef.name = "material"; matDef.label = "Material"; matDef.type = ParamType::MATERIAL;
    matDef.stringVal = "BaseWhite";
    mSpec.addParam(matDef);

    ParamDef wDef;
    wDef.name = "width"; wDef.label = "Width"; wDef.type = ParamType::FLOAT;
    wDef.floatVal = 720.0f; wDef.minVal = 1.0f; wDef.maxVal = 4096.0f;
    mSpec.addParam(wDef);

    ParamDef hDef;
    hDef.name = "height"; hDef.label = "Height"; hDef.type = ParamType::FLOAT;
    hDef.floatVal = 576.0f; hDef.minVal = 1.0f; hDef.maxVal = 4096.0f;
    mSpec.addParam(hDef);

    ParamDef faceDef;
    faceDef.name = "face_camera"; faceDef.label = "Face Camera"; faceDef.type = ParamType::BOOL;
    faceDef.boolVal = true;
    mSpec.addParam(faceDef);

    setParamSpec(&mSpec);

    addInput(new AnimationPort("position.x", 0.0f));
    addInput(new AnimationPort("position.y", 0.0f));
    addInput(new AnimationPort("position.z", 0.0f));
    addInput(new AnimationPort("rotation.x", 0.0f));
    addInput(new AnimationPort("rotation.y", 0.0f));
    addInput(new AnimationPort("rotation.z", 0.0f));
    addInput(new AnimationPort("scale.x",    1.0f));
    addInput(new AnimationPort("scale.y",    1.0f));
    addInput(new AnimationPort("scale.z",    1.0f));
    addInput(new AnimationPort("alpha",      1.0f));
    addInput(new AnimationPort("visible",    1.0f));
    addInput(new AnimationPort("material_source", 0.0f, true));   // v3.5.2 Sprint S8 Lot AC — Pattern 3 consumer

    // v3.5.2 Sprint S8 Lot AC — `entity` OUTPUT exposes this billboard as
    // a target for upstream MaterialBridgeNode (Pattern 1 producer side).
    addOutput(new AnimationPort("entity", 0.0f));

    // v3.5.2 Sprint S7 Lot Z — port tooltips
    setPortTooltip("position.x", "Billboard center X (world units). Animatable.");
    setPortTooltip("position.y", "Billboard center Y (world units). Animatable.");
    setPortTooltip("position.z", "Billboard center Z (world units). Animatable.");
    setPortTooltip("rotation.x", "Local X rotation (radians). No effect while Face Camera is on.");
    setPortTooltip("rotation.y", "Local Y rotation (radians). No effect while Face Camera is on.");
    setPortTooltip("rotation.z", "Local Z rotation (radians). No effect while Face Camera is on.");
    setPortTooltip("scale.x",    "Width scale factor (1 = ParamSpec.width).");
    setPortTooltip("scale.y",    "Height scale factor (1 = ParamSpec.height).");
    setPortTooltip("scale.z",    "Depth scale. No effect while Face Camera is on.");
    setPortTooltip("alpha",      "Per-billboard alpha override 0..1 (multiplies material alpha).");
    setPortTooltip("visible",    "Boolean gate (>=0.5 visible). Cheap blink without rebuilding.");
    setPortTooltip("material_source",
                   "Entity-link consumer (Pattern 3) - pulls a `material_out`/`texture_out` mirror from any upstream "
                   "producer. When linked, supersedes the static `material` ParamSpec. Auto-wraps texture names.");
}

BillboardLayerNode::~BillboardLayerNode() {
    cleanup();
}

std::optional<std::pair<float, float>> BillboardLayerNode::knownRange(const std::string& port) const {
    if (port.starts_with("rotation.")) return std::pair{-6.2832f, 6.2832f};     // des radians, ici : un tour
    return AnimationNode::knownRange(port);
}

void BillboardLayerNode::setEnabled(bool en) {
    AnimationNode::setEnabled(en);
    if (mBillboardSet && !en) mBillboardSet->setVisible(false);         // rallumé, update() le remontre s'il a de quoi
}

void BillboardLayerNode::setUserVisible(bool v) {
    AnimationNode::setUserVisible(v);
    if (mBillboardSet && !v) mBillboardSet->setVisible(false);
}

void BillboardLayerNode::rebuildBillboard() {
    if (!mScene) return;
    destroyBillboard();

    const std::string uid = "bbl_" + std::to_string(sCounter) + "_" + getName();
    mBillboardSet = mScene->createBillboardSet(uid, 1);
    mBillboardSet->setBillboardType(mFaceCamera ? Ogre::BBT_POINT
                                                 : Ogre::BBT_PERPENDICULAR_COMMON);
    if (!mFaceCamera) {
        mBillboardSet->setCommonDirection(Ogre::Vector3::UNIT_Z);
        mBillboardSet->setCommonUpVector(Ogre::Vector3::UNIT_Y);
    }
    mBillboardSet->createBillboard(Ogre::Vector3::ZERO);
    mSceneNode = mScene->getRootSceneNode()->createChildSceneNode(uid + "_node");
    Meter::own(*mSceneNode, *this);
    mSceneNode->attachObject(mBillboardSet);
    mShownWide = mShownHigh = -1.0f;
    if (mClonedMaterial) mBillboardSet->setMaterial(mClonedMaterial);
    mBillboardSet->setVisible(false);       // update() le montre, s'il a une matière
}

void BillboardLayerNode::destroyBillboard() {
    if (!mScene) return;
    if (mSceneNode && mBillboardSet) {
        mSceneNode->detachObject(mBillboardSet);
    }
    if (mBillboardSet) {
        mScene->destroyBillboardSet(mBillboardSet);
        mBillboardSet = nullptr;
    }
    if (mSceneNode) {
        mScene->destroySceneNode(mSceneNode);
        mSceneNode = nullptr;
    }
}

std::string BillboardLayerNode::resolveMaterialFromSource(bool& outLive, bool& linked) {
    // v3.5.2 Sprint S8 Lot AC — Pattern 3 (entity-link consumer pulling
    // a ParamSpec mirror). Probe upstream nodes on `material_source` port
    // for well-known producer mirrors. Auto-wrap texture name → single-TUS
    // material if needed.
    // Un mélange fait bouger ses couches : il se montre tel quel (`outLive`). Une seule couche garde sa texture : le
    // nœud en prend une copie, et son opacité reste à lui.
    outLive = linked = false;
    auto* animator = Animator::instance();
    if (!animator) return std::string();

    auto& inputs = getInputs();
    auto it = inputs.find("material_source");
    if (it == inputs.end()) return std::string();

    for (const auto* output : animator->getSourcePorts(it->second)) {
        linked = true;
        if (!output->getNode()->isEnabled()) continue;          // éteint, il retire son effet
        const auto* spec = output->getNode()->getParamSpec();
        const auto* made = spec ? spec->getParam("material_out") : nullptr;
        if (const std::string v = offeredBy(*output, {"material_out", "texture_out", "texture", "current_texture"}); !v.empty()) {
            auto& mm = Ogre::MaterialManager::getSingleton();
            if (const auto material = mm.getByName(v)) {
                outLive = made && made->stringVal == v && material->getTechnique(0)->getPass(0)->getNumTextureUnitStates() > 1;
                return v;
            }
            std::string matName = "BillboardLayer/wrap/" + getName() + "/" + v;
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

void BillboardLayerNode::applyMaterial(const Ogre::MaterialPtr& base, bool live) {
    // Ne retirer que les clones que NOUS possédons (un alias live ne nous appartient pas).
    if (mClonedMaterial && mOwnsClone && !mClonedMaterialName.empty()) {
        Ogre::MaterialManager::getSingleton().remove(mClonedMaterialName);
    }
    mClonedMaterial.reset();
    mClonedMaterialName.clear();
    mOwnsClone = false;
    if (live) {
        mClonedMaterial = base;
    } else {
        mClonedMaterialName = "BillboardLayer/" + std::to_string(sCounter) + "/"
                            + getName() + "_mat";
        mClonedMaterial = copyMaterial(base, mClonedMaterialName);
        mOwnsClone = true;
    }
    mCurrentMaterialName = base->getName();
    mSourceHandle = base->getHandle();
    mFade.forget();                     // une matière neuve n'a encore ni l'opacité ni la transparence voulues
    mOpenGround = false;
    if (mBillboardSet) mBillboardSet->setMaterial(mClonedMaterial);
}

void BillboardLayerNode::update() {
    if (!mEnabled || !mScene) return;

    auto* faceParam = mSpec.getParam("face_camera");
    if (faceParam) mFaceCamera = faceParam->boolVal;
    auto* wParam = mSpec.getParam("width");
    if (wParam) mCurrentWidth = wParam->floatVal;
    auto* hParam = mSpec.getParam("height");
    if (hParam) mCurrentHeight = hParam->floatVal;

    if (!mBillboardSet || mFaceCamera != mPrevFaceCamera) {
        rebuildBillboard();
        mPrevFaceCamera = mFaceCamera;
    }

    // v3.5.2 Sprint S8 Lot AC — material resolution priority :
    //   1) `material_source` Pattern 3 consumer (entity-link to upstream mirror)
    //   2) `material` ParamSpec STRING default "BaseWhite"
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

    auto& in = getInputs();
    if (mSceneNode) {
        mSceneNode->setPosition(in.at("position.x")->getValue(),
                                in.at("position.y")->getValue(),
                                in.at("position.z")->getValue());
        mSceneNode->setOrientation(Ogre::Quaternion::IDENTITY);
        mSceneNode->yaw  (Ogre::Radian(in.at("rotation.y")->getValue()));
        mSceneNode->pitch(Ogre::Radian(in.at("rotation.x")->getValue()));
        mSceneNode->roll (Ogre::Radian(in.at("rotation.z")->getValue()));
        // Face à la caméra, l'échelle du support porterait sur les axes du monde : elle passe dans la taille.
        const Ogre::Vector3 scale(in.at("scale.x")->getValue(), in.at("scale.y")->getValue(), in.at("scale.z")->getValue());
        const float wide = mCurrentWidth * (mFaceCamera ? std::abs(scale.x) : 1.0f), high = mCurrentHeight * (mFaceCamera ? std::abs(scale.y) : 1.0f);
        if (wide != mShownWide || high != mShownHigh) {
            mBillboardSet->setDefaultDimensions(wide, high);
            mBillboardSet->_updateBounds();         // sans quoi un panneau agrandi s'efface au bord de l'image
            mShownWide = wide;
            mShownHigh = high;
        }
        mSceneNode->setScale(mFaceCamera ? Ogre::Vector3::UNIT_SCALE : scale);
    }

    float alpha = in.at("alpha")->getValue();
    if (alpha < 0.0f) alpha = 0.0f; else if (alpha > 1.0f) alpha = 1.0f;
    if (const bool open = mOwnsClone && linkedSeeThrough(*this, "material_source"); mClonedMaterial && open != mOpenGround) {
        setOpenGround(*mClonedMaterial, open);
        mOpenGround = open;
        mFade.forget();
    }
    if (mClonedMaterial) mFade.put(*mClonedMaterial, alpha);

    const bool visiblePort = in.at("visible")->getValue() >= 0.5f;
    if (mBillboardSet) mBillboardSet->setVisible(mEnabled && mUserVisible && visiblePort && !nothing && !missing && mClonedMaterial);
}

void BillboardLayerNode::cleanup() {
    destroyBillboard();
    // D13 — ne retirer que les clones possédés (un alias live appartient au producteur).
    if (mClonedMaterial && mOwnsClone && !mClonedMaterialName.empty()) {
        Ogre::MaterialManager::getSingleton().remove(mClonedMaterialName);
    }
    mClonedMaterial.reset();
    mClonedMaterialName.clear();
    mOwnsClone = false;
    for (const auto& name : std::exchange(mWraps, {})) Ogre::MaterialManager::getSingleton().remove(name, Ogre::RGN_DEFAULT);
}

} // namespace bbfx
