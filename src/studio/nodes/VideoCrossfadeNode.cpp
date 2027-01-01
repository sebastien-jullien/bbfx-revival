#include "VideoCrossfadeNode.h"
#include "../../core/Animator.h"
#include "../../core/PrimitiveNodes.h"
#include "../../video/TheoraClipNode.h"
#include "../../video/TheoraClip.h"
#include <OgreMaterialManager.h>
#include <cmath>
#include <iostream>

namespace bbfx {

int VideoCrossfadeNode::sCounter = 0;

VideoCrossfadeNode::VideoCrossfadeNode(const std::string& name)
    : AnimationNode(name)
{
    sCounter++;

    // Read-only mirror for the generated material name.
    ParamDef matOutDef;
    matOutDef.name = "material_out"; matOutDef.label = "Material (out)";
    matOutDef.type = ParamType::STRING; matOutDef.stringVal = "";
    matOutDef.readOnly = true;
    matOutDef.tooltip = "Read-only: crossfaded video material name. Routable to MaterialBridgeNode.";
    mSpec.addParam(matOutDef);
    matOutDef.name = "texture_out"; matOutDef.label = "Texture (out)";
    matOutDef.tooltip = "The mix as one picture, for the nodes linked to this one.";
    mSpec.addParam(matOutDef);

    setParamSpec(&mSpec);

    addInput(new AnimationPort("dt",                 1.0f / 60.0f));
    addInput((new AnimationPort("clip_a"))->linkOnly());
    addInput((new AnimationPort("clip_b"))->linkOnly());
    addInput(new AnimationPort("beta",               0.0f));
    addInput(new AnimationPort("auto_crossfade_bpm", 0.0f));

    addOutput(new AnimationPort("material_ready", 0.0f));

    mGeneratedMaterialName = "video/crossfader/" + std::to_string(sCounter) + "/" + getName();

    // v3.5.2 Sprint S7 Lot Z — port tooltips
    setPortTooltip("clip_a",             "Entity-link to TheoraClipNode A. Connect from clip A's 'material_ready' output port.");
    setPortTooltip("clip_b",             "Entity-link to TheoraClipNode B. Connect from clip B's 'material_ready' output port.");
    setPortTooltip("beta",               "Crossfade weight 0..1 (0 = full A, 1 = full B). Animatable for manual control.");
    setPortTooltip("auto_crossfade_bpm", "If > 0, goes back and forth by itself every N beats. 0 = manual control.");
    setPortTooltip("material_ready",     "1 while the crossfaded material is ready. Link it to MaterialBridge, then to an object.");
}

AnimationNode* VideoCrossfadeNode::resolveClipNode(const std::string& portName) {
    auto* animator = Animator::instance();
    if (!animator) return nullptr;
    auto& in = getInputs();
    auto it = in.find(portName);
    if (it == in.end()) return nullptr;
    auto sources = animator->getSourceNodes(it->second);
    for (auto* src : sources) {
        if (auto* clipNode = dynamic_cast<TheoraClipNode*>(src)) {
            return clipNode;
        }
    }
    return nullptr;
}

void VideoCrossfadeNode::update() {
    if (!mEnabled) return;

    auto* nodeA = resolveClipNode("clip_a");
    auto* nodeB = resolveClipNode("clip_b");
    auto* clipA = nodeA ? dynamic_cast<TheoraClipNode*>(nodeA)->getClip() : nullptr;
    auto* clipB = nodeB ? dynamic_cast<TheoraClipNode*>(nodeB)->getClip() : nullptr;

    // L'image retouchée quand la vidéo l'est (incrustation, écran).
    std::string texA = clipA ? pictureOf(*nodeA) : std::string();
    std::string texB = clipB ? pictureOf(*nodeB) : std::string();

    // Graceful fallback: if only one clip is resolved, build the crossfader
    // with that texture for both slots so the visible side is always the valid one.
    if (texA.empty() && !texB.empty()) texA = texB;
    if (texB.empty() && !texA.empty()) texB = texA;

    // Plus aucune vidéo : rien à montrer, et rien à reprendre quand elles reviennent.
    if (texA.empty() && mFromClips) {
        mFromClips = false;
        mPrevTexA.clear();
        mPrevTexB.clear();
        mSpec.getParam("material_out")->stringVal.clear();
        mSpec.getParam("texture_out")->stringVal.clear();
    }
    // La matière reste la même : ce qui la montre la garde.
    if (!texA.empty() && (texA != mPrevTexA || texB != mPrevTexB)) {
        if (mCrossfader) mCrossfader->show(texA, texB);
        else mCrossfader = std::make_unique<TextureCrossfader>(mGeneratedMaterialName, texA, texB);
        mPrevTexA = texA;
        mPrevTexB = texB;
        mPrevBeta = -1.0f; // force first crossfade() apply
        mFromClips = true;
        mSpec.getParam("material_out")->stringVal = mGeneratedMaterialName;
    }

    if (!mCrossfader || mPrevTexA.empty()) {
        auto& out = getOutputs();
        auto itReady = out.find("material_ready");
        if (itReady != out.end()) itReady->second->setValue(0.0f);
        return;
    }

    // Compute beta — auto BPM oscillation overrides the port if enabled.
    auto& in = getInputs();
    float beta = 0.0f;
    auto itBeta = in.find("beta");
    if (itBeta != in.end()) beta = itBeta->second->getValue();

    auto itAuto = in.find("auto_crossfade_bpm");
    float autoBpm = (itAuto != in.end()) ? itAuto->second->getValue() : 0.0f;
    if (autoBpm > 0.0f) {
        // Un aller et retour tous les `autoBpm` temps ; la durée change en direct sans que l'image saute.
        const auto* time = RootTimeNode::instance();
        const double turns = mTurns.at(time ? time->getExactBeat() : 0.0, 1.0 / autoBpm, true);
        beta = std::sin(static_cast<float>(std::fmod(turns, 1.0)) * 6.2831853f) * 0.5f + 0.5f;
    }

    if (beta < 0.0f) beta = 0.0f; else if (beta > 1.0f) beta = 1.0f;
    if (std::abs(beta - mPrevBeta) > 1e-5f) {
        mCrossfader->crossfade(beta);
        mPrevBeta = beta;
    }

    // Le fondu à plat, à la taille de la première vidéo.
    if (const auto first = pictureTexture(mPrevTexA)) {
        if (!mPicture) mPicture = std::make_unique<MaterialPicture>(mGeneratedMaterialName + "/picture");
        mPicture->draw(Ogre::MaterialManager::getSingleton().getByName(mGeneratedMaterialName, Ogre::RGN_AUTODETECT), first->getWidth(), first->getHeight());
        mSpec.getParam("texture_out")->stringVal = mPicture->getName();
    }

    auto& out = getOutputs();
    auto itReady = out.find("material_ready");
    if (itReady != out.end()) itReady->second->setValue(1.0f);
}

void VideoCrossfadeNode::_buildWithMockTextures(const std::string& texA,
                                                 const std::string& texB) {
    mCrossfader.reset();
    mCrossfader = std::make_unique<TextureCrossfader>(mGeneratedMaterialName, texA, texB);
    mPrevTexA = texA;
    mPrevTexB = texB;
    mPrevBeta = -1.0f;
    auto* mirror = mSpec.getParam("material_out");
    if (mirror) mirror->stringVal = mGeneratedMaterialName;
}

void VideoCrossfadeNode::cleanup() {
    if (mPicture) mPicture->release();
    mCrossfader.reset();
    mFromClips = false;
    mPrevTexA.clear();
    mPrevTexB.clear();
    mPrevBeta = -1.0f;
}

} // namespace bbfx
