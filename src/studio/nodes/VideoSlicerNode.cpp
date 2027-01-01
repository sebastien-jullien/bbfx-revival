#include "VideoSlicerNode.h"
#include "../../core/Animator.h"
#include "../../fx/Picture.h"
#include "../../video/TheoraClipNode.h"
#include "../../video/TheoraClip.h"
#include <utility>
#include <algorithm>
#include <cmath>

namespace bbfx {

VideoSlicerNode::VideoSlicerNode(const std::string& name)
    : AnimationNode(name)
{
    ParamDef inDef;
    inDef.name = "in_point"; inDef.label = "In Point";
    inDef.type = ParamType::FLOAT;
    inDef.floatVal = 0.0f; inDef.minVal = 0.0f; inDef.maxVal = 1.0f;
    mSpec.addParam(inDef);

    ParamDef outDef;
    outDef.name = "out_point"; outDef.label = "Out Point";
    outDef.type = ParamType::FLOAT;
    outDef.floatVal = 1.0f; outDef.minVal = 0.0f; outDef.maxVal = 1.0f;
    mSpec.addParam(outDef);

    ParamDef autoDef;
    autoDef.name = "auto_play"; autoDef.label = "Auto Play";
    autoDef.type = ParamType::BOOL; autoDef.boolVal = true;
    mSpec.addParam(autoDef);

    ParamDef speedDef;
    speedDef.name = "playback_speed"; speedDef.label = "Playback Speed";
    speedDef.type = ParamType::FLOAT;
    speedDef.floatVal = 1.0f; speedDef.minVal = -4.0f; speedDef.maxVal = 4.0f;
    speedDef.tooltip = "1 = normal speed, negative = backwards.";
    mSpec.addParam(speedDef);

    ParamDef matMir;
    matMir.name = "material_out"; matMir.label = "Material (out)";
    matMir.type = ParamType::STRING; matMir.stringVal = "";
    matMir.readOnly = true;
    matMir.tooltip = "Read-only: sliced/scrubbed video material name. Routable to MaterialBridgeNode.";
    mSpec.addParam(matMir);
    matMir.name = "texture_out"; matMir.label = "Texture (out)";
    matMir.tooltip = "Picture of the video, for the nodes linked to this one.";
    mSpec.addParam(matMir);

    setParamSpec(&mSpec);

    addInput(new AnimationPort("dt",        1.0f / 60.0f));
    addInput((new AnimationPort("clip"))->linkOnly());
    addInput(new AnimationPort("playhead", -1.0f));   // -1 = no override

    addOutput(new AnimationPort("playhead_normalized", 0.0f));
    addOutput(new AnimationPort("material_ready",      0.0f));

    // v3.5.2 Sprint S7 Lot Z — port tooltips
    setPortTooltip("clip",               "Entity-link to the source TheoraClipNode ('material_ready' output).");
    setPortTooltip("playhead",           "Position to show, 0..1 between in_point and out_point. Unlinked: the slice plays and loops by itself.");
    setPortTooltip("playhead_normalized","Current playhead within the slice (in_point..out_point) mapped to 0..1.");
    setPortTooltip("material_ready",     "1 while a video is linked. Link it to MaterialBridge, then to an object.");
}

void VideoSlicerNode::resolveClip() {
    auto* animator = Animator::instance();
    if (!animator) { mClip = nullptr; mPrevClipNode = nullptr; return; }
    auto& in = getInputs();
    auto it = in.find("clip");
    if (it == in.end()) return;
    auto sources = animator->getSourceNodes(it->second);
    // Repris à chaque image : un nœud recréé peut réutiliser l'adresse de l'ancien.
    mPrevClipNode = nullptr;
    for (auto* s : sources)
        if (auto* tcn = dynamic_cast<TheoraClipNode*>(s)) { mPrevClipNode = tcn; break; }
    mClip = mPrevClipNode ? mPrevClipNode->getClip() : nullptr;

    // Detect whether the playhead port has any source (= scrub mode).
    auto itP = in.find("playhead");
    if (itP != in.end()) {
        auto pSrc = animator->getSourceNodes(itP->second);
        mPlayheadConnected = !pSrc.empty();
    }
}

void VideoSlicerNode::restartAt(double seconds) {
    mInternalPlayhead = 0.0f;
    mCarry = static_cast<float>(seconds);
    resolveClip();
    if (mEnabled && mClip) place(0.0f);         // la vidéo passe avant ce nœud : sa première image est déjà dans l'extrait
}

/// Donne sa place à la vidéo, `dt` secondes plus loin. Arrêté, l'extrait tient son image.
void VideoSlicerNode::place(float dt) {
    mInPoint = std::clamp(mSpec.getParam("in_point")->floatVal, 0.0f, 1.0f);
    mOutPoint = std::clamp(mSpec.getParam("out_point")->floatVal, 0.0f, 1.0f);
    if (mInPoint > mOutPoint) std::swap(mInPoint, mOutPoint);
    mAutoPlay = mSpec.getParam("auto_play")->boolVal;
    mPlaybackSpeed = std::clamp(mSpec.getParam("playback_speed")->floatVal, -4.0f, 4.0f);

    // in_point et out_point sont des parts de la vidéo entière, setTime compte en secondes.
    const float duration = mClip->getDuration() > 0.0f ? mClip->getDuration() : 1.0f, part = std::max(0.0001f, mOutPoint - mInPoint);
    mPrevClipNode->setSliced();
    if (mPlayheadConnected) {
        mInternalPlayhead = std::clamp(getInputs().at("playhead")->getValue(), 0.0f, 1.0f);
        mClip->setTime((mInPoint + mInternalPlayhead * (mOutPoint - mInPoint)) * duration);
        return;
    }
    dt += std::exchange(mCarry, 0.0f);
    if (mAutoPlay) mInternalPlayhead += mPlaybackSpeed * dt / (part * duration);     // vitesse 1 : celle de la vidéo
    mInternalPlayhead -= std::floor(mInternalPlayhead);
    mClip->place((mInPoint + mInternalPlayhead * part) * duration, mPlaybackSpeed < 0.0f);
}

void VideoSlicerNode::update() {
    if (!mEnabled) return;
    resolveClip();
    auto& out = getOutputs();
    if (!mClip) {
        mSpec.getParam("material_out")->stringVal.clear();
        mSpec.getParam("texture_out")->stringVal.clear();
        out.at("material_ready")->setValue(0.0f);
        return;
    }
    place(getInputs().at("dt")->getValue());

    mLastMaterialName = mClip->getMaterialName();
    auto* mirror = mSpec.getParam("material_out");
    if (mirror) mirror->stringVal = mLastMaterialName;
    mSpec.getParam("texture_out")->stringVal = pictureOf(*mPrevClipNode);

    if (out.count("playhead_normalized")) out.at("playhead_normalized")->setValue(mInternalPlayhead);
    if (out.count("material_ready"))      out.at("material_ready")->setValue(1.0f);
}

} // namespace bbfx
