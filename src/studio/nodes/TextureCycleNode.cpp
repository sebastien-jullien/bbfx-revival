#include "TextureCycleNode.h"
#include "../../core/Language.h"
#include "../../core/Preload.h"
#include "../../core/PrimitiveNodes.h"
#include "../../core/WrittenList.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <sstream>
#include <utility>

namespace bbfx {


TextureCycleNode::TextureCycleNode(const std::string& name)
    : AnimationNode(name), mFade(name + "/fade")
{
    // ParamSpec
    ParamDef texturesDef;
    texturesDef.name = "textures"; texturesDef.label = "Textures (CSV)";
    texturesDef.type = ParamType::STRING;
    texturesDef.stringVal = "";  // semicolon-separated names
    mSpec.addParam(texturesDef);

    ParamDef modeDef;
    modeDef.name = "mode"; modeDef.label = "Mode"; modeDef.type = ParamType::ENUM;
    modeDef.stringVal = "sequential";
    modeDef.choices = {"sequential", "random", "bpm_synced", "audio_triggered"};
    mSpec.addParam(modeDef);

    ParamDef tDef;
    tDef.name = "transition_time"; tDef.label = "Transition Time (s)";
    tDef.type = ParamType::FLOAT;
    tDef.floatVal = 1.0f; tDef.minVal = 0.0f; tDef.maxVal = 10.0f;
    mSpec.addParam(tDef);
    mSpec.addParam(PictureFade::setting());

    ParamDef bpmDef;
    bpmDef.name = "auto_advance_bpm"; bpmDef.label = "Auto-Advance (xBPM)";
    bpmDef.type = ParamType::FLOAT;
    bpmDef.floatVal = 0.0f; bpmDef.minVal = 0.0f; bpmDef.maxVal = 4.0f;
    mSpec.addParam(bpmDef);

    ParamDef seedDef;
    seedDef.name = "random_seed"; seedDef.label = "Random Seed";
    seedDef.type = ParamType::INT;
    seedDef.intVal = 0; seedDef.minVal = 0; seedDef.maxVal = 1'000'000;
    mSpec.addParam(seedDef);

    // Read-only ParamSpec mirrors of current/next texture names (Inspector display).
    ParamDef curTexDef;
    curTexDef.name = "current_texture"; curTexDef.label = "Current Texture";
    curTexDef.type = ParamType::STRING; curTexDef.stringVal = "";
    curTexDef.readOnly = true;
    curTexDef.tooltip = "Read-only: name of the texture currently displayed in the cycle.";
    mSpec.addParam(curTexDef);

    ParamDef nxtTexDef;
    nxtTexDef.name = "next_texture"; nxtTexDef.label = "Next Texture";
    nxtTexDef.type = ParamType::STRING; nxtTexDef.stringVal = "";
    nxtTexDef.readOnly = true;
    nxtTexDef.tooltip = "Read-only: name of the upcoming texture (target of next transition).";
    mSpec.addParam(nxtTexDef);

    ParamDef outDef;
    outDef.name = "texture_out"; outDef.label = "Texture (out)";
    outDef.type = ParamType::STRING;
    outDef.readOnly = true;
    outDef.tooltip = "The picture made of the two during a fade. Empty the rest of the time.";
    mSpec.addParam(outDef);

    setParamSpec(&mSpec);

    // Input ports
    addInput(new AnimationPort("dt", 1.0f / 60.0f));
    addInput(new AnimationPort("index", 0.0f));
    addInput(new AnimationPort("next", 0.0f));        // trigger
    addInput(new AnimationPort("prev", 0.0f));        // trigger
    addInput(new AnimationPort("goto_index", -1.0f)); // -1 = no goto request
    addInput(new AnimationPort("beat", 0.0f));        // for AudioTriggered mode

    // Output ports — index-encoded (DAG ports are float-only).
    addOutput(new AnimationPort("current_index", 0.0f));
    addOutput(new AnimationPort("next_index", 0.0f));
    addOutput(new AnimationPort("transition_progress", 0.0f));
    addOutput(new AnimationPort("texture_ready", 0.0f));

    // v3.5.2 Sprint S7 Lot Z — port tooltips
    setPortTooltip("index",                "Direct integer index of the current texture (overrides next/prev when changed).");
    setPortTooltip("next",                 "Trigger (rising edge) advances to the next texture using transition_time.");
    setPortTooltip("prev",                 "Trigger (rising edge) goes back to the previous texture.");
    setPortTooltip("goto_index",           "Nearest whole number. -1 = no request, otherwise jumps and starts a transition.");
    setPortTooltip("beat",                 "Audio-triggered mode only: each rising edge requests a next().");
    setPortTooltip("current_index",        "Active index (output). Useful to drive other cycles in lock-step.");
    setPortTooltip("next_index",           "Index that we are transitioning to (during fade); equals current_index when idle.");
    setPortTooltip("transition_progress",  "Fade progress 0..1 (0 = idle on current_index, 1 = arrived on next_index).");
    setPortTooltip("texture_ready",        "1 while the current picture is loaded and shown. A transition is followed with transition_progress.");
}

void TextureCycleNode::setTextures(const std::vector<std::string>& list) {
    mTextures = list;
    if (mCurrentIndex >= static_cast<int>(mTextures.size())) mCurrentIndex = 0;
    if (mNextIndex    >= static_cast<int>(mTextures.size())) mNextIndex = mCurrentIndex;

    // Mirror the list back into ParamSpec (semicolon-separated for serialization).
    std::ostringstream oss;
    for (size_t i = 0; i < list.size(); ++i) {
        if (i) oss << ';';
        oss << list[i];
    }
    mSpec.getParam("textures")->stringVal = mRead = oss.str();
}

const std::string& TextureCycleNode::getCurrentTexture() const {
    static const std::string empty;
    if (mTextures.empty() || mCurrentIndex < 0
     || mCurrentIndex >= static_cast<int>(mTextures.size())) return empty;
    return mTextures[mCurrentIndex];
}

const std::string& TextureCycleNode::getNextTexture() const {
    static const std::string empty;
    if (mTextures.empty() || mNextIndex < 0
     || mNextIndex >= static_cast<int>(mTextures.size())) return empty;
    return mTextures[mNextIndex];
}

void TextureCycleNode::seedRngIfNeeded() {
    if (mRngInitialized) return;
    auto* sp = mSpec.getParam("random_seed");
    int seed = (sp ? sp->intVal : 0);
    // Sans numéro, le tirage vient du nom du nœud : deux suites diffèrent, deux exports de la même sont pareils.
    std::uint32_t luck = static_cast<std::uint32_t>(std::max(seed, 0));
    if (!luck) for (const char c : getName()) luck = luck * 31u + static_cast<unsigned char>(c);
    mRng.seed(luck);
    mRandomSeed = seed;
    mRngInitialized = true;
}

int TextureCycleNode::pickRandomNext() {
    seedRngIfNeeded();
    int n = static_cast<int>(mTextures.size());
    if (n <= 1) return 0;
    std::uniform_int_distribution<int> dist(0, n - 2);
    int pick = dist(mRng);
    if (pick >= mCurrentIndex) pick++;  // skip the current to avoid consecutive repetition
    return pick;
}

// If a fade is already in flight, snap to its target before starting a new one.
// Without this, rapid triggers (auto_advance period < transition_time, or a manual
// 'next' on top of an auto-cycle) keep resetting mTransitionProgress to 0 on the same
// pending index → the transition never completes, mCurrentIndex never moves, and the
// texture appears frozen. Committing first makes successive triggers chain forward.
void TextureCycleNode::commitPendingTransition() {
    if (mNextIndex != mCurrentIndex
     && mNextIndex >= 0 && mNextIndex < static_cast<int>(mTextures.size())) {
        mCurrentIndex = mNextIndex;
    }
    mTransitionProgress = 0.0f;
}

void TextureCycleNode::triggerNext() {
    if (mTextures.empty()) return;
    commitPendingTransition();
    if (mMode == Mode::Random) {
        mNextIndex = pickRandomNext();
    } else {
        mNextIndex = (mCurrentIndex + 1) % static_cast<int>(mTextures.size());
    }
    mTransitionProgress = 0.0f;
}

void TextureCycleNode::triggerPrev() {
    if (mTextures.empty()) return;
    commitPendingTransition();
    int n = static_cast<int>(mTextures.size());
    if (mMode == Mode::Random) {
        mNextIndex = pickRandomNext();
    } else {
        mNextIndex = (mCurrentIndex - 1 + n) % n;
    }
    mTransitionProgress = 0.0f;
}

void TextureCycleNode::triggerGoto(int idx) {
    if (mTextures.empty()) return;
    commitPendingTransition();
    int n = static_cast<int>(mTextures.size());
    if (idx < 0) idx = 0;
    if (idx >= n) idx = n - 1;
    mNextIndex = idx;
    mTransitionProgress = 0.0f;
}

/// Un export part de l'image que demandent les entrées, avec les mêmes tirages à chaque fois.
void TextureCycleNode::holdCount() {
    if (!mHeld) mHeld = Held{mCurrentIndex, mNextIndex, mTransitionProgress, mRng, mRngInitialized};
    mCurrentIndex = mNextIndex = std::clamp(mPrevGotoIndex >= 0 ? mPrevGotoIndex : mPrevIndexInput, 0, std::max(static_cast<int>(mTextures.size()) - 1, 0));
    mTransitionProgress = 0.0f;
    mRngInitialized = false;
}

void TextureCycleNode::giveCountBack() {
    if (!mHeld) return;
    mCurrentIndex = mHeld->current;
    mNextIndex = mHeld->next;
    mTransitionProgress = mHeld->progress;
    mRng = mHeld->rng;
    mRngInitialized = mHeld->seeded;
    mHeld.reset();
}

void TextureCycleNode::update() {
    if (!mEnabled) return;

    if (const auto& written = mSpec.getParam("textures")->stringVal; written != mRead) setTextures(writtenList(written));

    // Sync ParamSpec -> internal state
    auto* modeParam = mSpec.getParam("mode");
    if (modeParam) {
        if      (modeParam->stringVal == "random")          mMode = Mode::Random;
        else if (modeParam->stringVal == "bpm_synced")      mMode = Mode::BpmSynced;
        else if (modeParam->stringVal == "audio_triggered") mMode = Mode::AudioTriggered;
        else                                                mMode = Mode::Sequential;
    }
    auto* tParam = mSpec.getParam("transition_time");
    if (tParam) mTransitionTime = std::max(tParam->floatVal, 0.0f);
    auto* bpmParam = mSpec.getParam("auto_advance_bpm");
    if (bpmParam) mAutoAdvanceBpm = bpmParam->floatVal;
    auto* seedParam = mSpec.getParam("random_seed");
    if (seedParam && seedParam->intVal != mRandomSeed) {
        mRandomSeed = seedParam->intVal;
        mRngInitialized = false; // re-seed at next pickRandomNext()
    }

    auto& in = getInputs();

    // Detect external 'index' setter: only react when the input value CHANGES.
    // (Without delta detection, a port stuck at 0 would constantly reset the cycle.)
    auto itIdx = in.find("index");
    if (itIdx != in.end()) {
        int requested = static_cast<int>(std::lround(itIdx->second->getValue()));
        if (requested != mPrevIndexInput) {
            if (!mTextures.empty()
             && requested >= 0 && requested < static_cast<int>(mTextures.size())) {
                mCurrentIndex = requested;
                mNextIndex = requested;
                mTransitionProgress = 0.0f;
                mPrevIndexInput = requested;
            } else if (requested <= 0) {
                mPrevIndexInput = requested;        // au-delà de la liste, il attend qu'elle soit assez longue
            }
        }
    }

    // Edge-detect triggers
    auto itNext = in.find("next");
    if (itNext != in.end()) {
        bool s = (itNext->second->getValue() > 0.5f);
        if (s && !mPrevNextState) triggerNext();
        mPrevNextState = s;
    }
    auto itPrev = in.find("prev");
    if (itPrev != in.end()) {
        bool s = (itPrev->second->getValue() > 0.5f);
        if (s && !mPrevPrevState) triggerPrev();
        mPrevPrevState = s;
    }
    auto itGoto = in.find("goto_index");
    if (itGoto != in.end()) {
        // goto_index — port défaut -1.0 (sentinel "no request"). NE PAS appliquer
        // `+0.5f` AVANT le test de signe : static_cast<int>(-1.0+0.5)=0 (troncature
        // vers 0) → triggerGoto(0) spurieux à la frame 1. (réf. TextureSetNode)
        float gv = itGoto->second->getValue();
        if (gv >= 0.0f) {
            int g = static_cast<int>(std::lround(gv));
            if (g != mPrevGotoIndex) {
                triggerGoto(g);
                mPrevGotoIndex = g;
            }
        } else {
            mPrevGotoIndex = -1;        // la demande est finie : la même peut revenir
        }
    }
    if (mMode == Mode::AudioTriggered) {
        auto itBeat = in.find("beat");
        if (itBeat != in.end()) {
            bool s = (itBeat->second->getValue() > 0.5f);
            if (s && !mPrevBeatState) triggerNext();
            mPrevBeatState = s;
        }
    }

    // Avance au tempo : `auto_advance_bpm` pas par battement.
    if (mMode == Mode::BpmSynced && mAutoAdvanceBpm > 0.0f) {
        const auto* time = RootTimeNode::instance();
        for (int i = mBeatGrid.steps(time ? time->getBeat() : 0.0f, mAutoAdvanceBpm); i > 0; --i) triggerNext();
    } else {
        mBeatGrid.restart();
    }

    // Advance transition
    if (mNextIndex != mCurrentIndex) {
        float dt = 0.0f;
        auto itDt = in.find("dt");
        if (itDt != in.end()) dt = itDt->second->getValue();
        mTransitionProgress += mTransitionTime > 0.0f ? dt / mTransitionTime : 1.0f;
        if (mTransitionProgress >= 1.0f) {
            mCurrentIndex = mNextIndex;
            mTransitionProgress = 0.0f;
        }
    }

    // Update outputs + ParamSpec mirrors
    auto& out = getOutputs();
    auto itCurOut = out.find("current_index");
    if (itCurOut != out.end()) itCurOut->second->setValue(static_cast<float>(mCurrentIndex));
    auto itNxtOut = out.find("next_index");
    if (itNxtOut != out.end()) itNxtOut->second->setValue(static_cast<float>(mNextIndex));
    auto itPrgOut = out.find("transition_progress");
    if (itPrgOut != out.end()) itPrgOut->second->setValue(mTransitionProgress);

    auto* curMir = mSpec.getParam("current_texture");
    if (curMir) Preload::instance().follow(curMir->stringVal, getCurrentTexture());
    if (const auto ready = out.find("texture_ready"); curMir && ready != out.end())
        ready->second->setValue(!curMir->stringVal.empty() && curMir->stringVal == getCurrentTexture() ? 1.0f : 0.0f);
    const auto& wanted = getCurrentTexture();
    setErrorText(wanted.empty() || Preload::instance().exists(wanted) ? "" : trWith("texture not found: {}", wanted));
    auto* nxtMir = mSpec.getParam("next_texture");
    if (nxtMir) Preload::instance().follow(nxtMir->stringVal, getNextTexture());
    mSpec.getParam("texture_out")->stringVal = mSpec.getParam("transition")->stringVal == "cut" || !curMir || !nxtMir
        ? std::string() : mFade.between(curMir->stringVal, nxtMir->stringVal, mTransitionProgress);
    // Celle d'après se lit d'avance : elle sera prête à son tour.
    if (!mTextures.empty()) Preload::instance().readyPicture(mTextures[static_cast<std::size_t>(mNextIndex + 1) % mTextures.size()]);
}

} // namespace bbfx
