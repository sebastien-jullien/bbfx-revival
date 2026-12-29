#include "PrimitiveNodes.h"
#include "Language.h"
#include "Animator.h"
#include "KnownCode.h"
#include "../studio/nodes/SceneObjectNode.h"
#include <utility>
#include <OgreSkeletonInstance.h>
#include <OgreBone.h>
#include <OgreRTShaderSystem.h>
#include <OgreShaderExHardwareSkinning.h>
#include <sstream>
#include <cmath>
#include <algorithm>

namespace bbfx {

// ── LuaAnimationNode ────────────────────────────────────────────────────────

LuaAnimationNode::LuaAnimationNode(const string& name, sol::function update)
    : AnimationNode(name), mUpdateHook(std::move(update)) {
    // Entity input port — multi-link: accepts N SceneObjectNode connections
    AnimationNode::addInput(new AnimationPort("entity", 0.0f, true));

    setParamSpec(&mSpec);
}

LuaAnimationNode::~LuaAnimationNode() = default;

void LuaAnimationNode::holdSource(const std::string& body) {
    mSource = body;
    mHeld = true;
    mUpdateHook = sol::function();
    setErrorText(tr("Its Lua code was never allowed on this PC and does not run: allow it in the Inspector"));
}

bool LuaAnimationNode::setSource(sol::state_view lua, const std::string& body) {
    // Seul un geste de l'utilisateur, ou un code déjà connu, arrive ici.
    KnownCode::instance().learn(body);
    mHeld = false;
    std::string error;
    auto chunk = lua.load("return function(node)\n" + body + "\nend", "=" + getName());
    if (chunk.valid()) {
        sol::protected_function make = chunk;
        auto made = make();
        if (made.valid()) {
            mUpdateHook = made.get<sol::function>();
            mSource = body;
            mScripted = false;
            setErrorText("");
            return true;
        }
        const sol::error err = made;
        error = err.what();
    } else {
        const sol::error err = chunk;
        error = err.what();
    }
    if (mSource.empty()) mSource = body;
    setErrorText(error);
    return false;
}

void LuaAnimationNode::addInput(const string& name) {
    AnimationNode::addInput(new AnimationPort(name, 0.0f));
}

void LuaAnimationNode::addOutput(const string& name) {
    AnimationNode::addOutput(new AnimationPort(name, 0.0f));
}

std::string LuaAnimationNode::runHook() {
    if (!mUpdateHook.valid()) return {};
    const auto result = mUpdateHook(this);
    if (result.valid()) return {};
    const sol::error err = result;
    return err.what();
}

void LuaAnimationNode::update() {
    std::string error;
    const auto run = [&] {
        const auto failed = runHook();
        if (error.empty()) error = failed;
    };
    mTargetAsked = false;
    run();
    // Plusieurs objets reliés : une fonction qui a demandé « son » objet est appelée pour chacun à son tour.
    // Celle qui n'en demande pas (LFO, rampe, retard) compte le temps : elle ne l'est qu'une fois.
    if (mTargetAsked && mTargetNodeNames.size() > 1) {
        const std::string first = mTargetNodeName;
        const auto targets = mTargetNodeNames;
        for (std::size_t i = 1; i < targets.size(); ++i) {
            mTargetNodeName = targets[i];
            run();
        }
        mTargetNodeName = first;
    }
    // tick() la garde sur le nœud, la montre une seule fois et l'efface au premier succès.
    if (!error.empty()) throw std::runtime_error(error);
}

void LuaAnimationNode::restartAt(double seconds) {
    if (!mRestartHook.valid()) return;
    const sol::protected_function_result done = sol::protected_function(mRestartHook)(seconds);
    if (done.valid()) return;
    const sol::error why = done;
    std::cerr << "[" << getName() << "] restart: " << why.what() << std::endl;
}

void LuaAnimationNode::onLinkChanged() {
    // Build target list from the DAG graph (source of truth)
    mTargetNodeNames.clear();
    auto* animator = Animator::instance();
    if (animator) {
        auto& inputs = getInputs();
        auto it = inputs.find("entity");
        if (it != inputs.end()) {
            auto sources = animator->getSourceNodes(it->second);
            for (auto* srcNode : sources) {
                if (srcNode && !srcNode->getName().empty())
                    mTargetNodeNames.push_back(srcNode->getName());
            }
        }
    }
    mTargetNodeName = mTargetNodeNames.empty() ? "" : mTargetNodeNames.front();
}

Ogre::SceneNode* LuaAnimationNode::getTargetSceneNode() const {
    mTargetAsked = true;
    if (mTargetNodeName.empty()) return nullptr;
    auto* animator = Animator::instance();
    if (!animator) return nullptr;
    auto* node = animator->getRegisteredNode(mTargetNodeName);
    if (!node) return nullptr;
    auto* sceneObj = dynamic_cast<SceneObjectNode*>(node);
    return sceneObj ? sceneObj->getSceneNode() : nullptr;
}

std::vector<Ogre::SceneNode*> LuaAnimationNode::getTargetSceneNodes() const {
    std::vector<Ogre::SceneNode*> result;
    auto* animator = Animator::instance();
    if (!animator) return result;
    for (auto& name : mTargetNodeNames) {
        auto* node = animator->getRegisteredNode(name);
        if (!node) continue;
        auto* sceneObj = dynamic_cast<SceneObjectNode*>(node);
        if (sceneObj && sceneObj->getSceneNode())
            result.push_back(sceneObj->getSceneNode());
    }
    return result;
}

// ── AnimableValuePort ───────────────────────────────────────────────────────

AnimableValuePort::AnimableValuePort(const string& name, const Ogre::AnimableValuePtr& target)
    : AnimationPort(name), mTarget(target) {}

AnimableValuePort::~AnimableValuePort() = default;

void AnimableValuePort::setValue(Ogre::Real value) {
    AnimationPort::setValue(value);
    if (mTarget) {
        mTarget->setValue(value);
    }
}

// ── AnimableObjectNode ──────────────────────────────────────────────────────

AnimableObjectNode::AnimableObjectNode(Ogre::AnimableObject* animable) {
    const auto& names = animable->getAnimableValueNames();
    for (const auto& name : names) {
        auto avp = animable->createAnimableValue(name);
        addInput(new AnimableValuePort(name, avp));
    }
}

// ── AnimationStateNode ──────────────────────────────────────────────────────

AnimationStateNode::AnimationStateNode(const std::string& name, Ogre::SceneManager* scene)
    : AnimationNode(name), mScene(scene) {
    // Drive ports. `time` linked → absolute scrub ; sinon auto-advance via dt*speed.
    mTimePort  = addInput(new AnimationPort("time", 0.0f));
    mDtPort    = addInput(new AnimationPort("dt", 0.0f));
    mSpeedPort = addInput(new AnimationPort("speed", 1.0f));
    mPlayPort  = addInput(new AnimationPort("play", 1.0f));
    addInput(new AnimationPort("entity", 0.0f, true)); // entity-link (Pattern 1)

    ParamDef animDef; animDef.name = "animation_name"; animDef.label = "Animation";
    animDef.type = ParamType::STRING; animDef.stringVal = "";
    animDef.tooltip = "Name of the animation to play (empty: the first one). See available_animations.";
    mSpec.addParam(animDef);

    ParamDef loopDef; loopDef.name = "loop"; loopDef.label = "Loop";
    loopDef.type = ParamType::BOOL; loopDef.boolVal = true;
    mSpec.addParam(loopDef);

    ParamDef tgtDef; tgtDef.name = "target_entity"; tgtDef.type = ParamType::STRING;
    tgtDef.readOnly = true; tgtDef.tooltip = "Object linked to the entity input.";
    mSpec.addParam(tgtDef);

    ParamDef availDef; availDef.name = "available_animations"; availDef.type = ParamType::STRING;
    availDef.readOnly = true; availDef.tooltip = "Animations of the linked object.";
    mSpec.addParam(availDef);

    setParamSpec(&mSpec);
}

AnimationStateNode::~AnimationStateNode() { cleanup(); }

Ogre::Entity* AnimationStateNode::resolveEntity(std::string& outNodeName) {
    outNodeName.clear();
    auto* animator = Animator::instance();
    if (!animator) return nullptr;
    auto& inputs = getInputs();
    auto it = inputs.find("entity");
    if (it == inputs.end()) return nullptr;
    for (auto* src : animator->getSourceNodes(it->second)) {
        auto* so = dynamic_cast<SceneObjectNode*>(src);
        if (so && so->getEntity()) { outNodeName = so->getName(); return so->getEntity(); }
    }
    return nullptr;
}

void AnimationStateNode::disableActive() {
    if (mActiveAnim.empty()) return;
    std::string n;
    if (Ogre::Entity* ent = resolveEntity(n)) {
        Ogre::AnimationStateSet* set = ent->getAllAnimationStates();
        if (set && set->hasAnimationState(mActiveAnim))
            set->getAnimationState(mActiveAnim)->setEnabled(false);
    }
    mActiveAnim.clear();
}

void AnimationStateNode::update() {
    std::string nodeName;
    Ogre::Entity* ent = resolveEntity(nodeName);

    auto setMirror = [&](const char* k, const std::string& v) {
        if (auto* p = mSpec.getParam(k)) p->stringVal = v;
    };

    // target_entity reflète l'entité résolue (même si elle n'a pas d'animation).
    setMirror("target_entity", ent ? nodeName : "");

    // Pas de cible animée → relâcher le clip en cours et vider la liste.
    Ogre::AnimationStateSet* set = ent ? ent->getAllAnimationStates() : nullptr;
    if (!set || set->getAnimationStates().empty()) {
        disableActive();
        setMirror("available_animations", "");
        return;
    }

    // Available clips (read-only mirror).
    std::string joined;
    for (const auto& kv : set->getAnimationStates()) {
        if (!joined.empty()) joined += ", ";
        joined += kv.first;
    }
    setMirror("available_animations", joined);

    // Pick the requested clip, or the first available if unset/unknown.
    std::string want;
    if (auto* p = mSpec.getParam("animation_name")) want = p->stringVal;
    if (want.empty() || !set->hasAnimationState(want))
        want = set->getAnimationStates().begin()->first;

    // Clip switch (or entity changed) → disable the previous one, reset clock.
    if (want != mActiveAnim) { disableActive(); mActiveAnim = want; mAccumTime = 0.0f; }

    Ogre::AnimationState* state = set->getAnimationState(want);
    bool loop = true;
    if (auto* p = mSpec.getParam("loop")) loop = p->boolVal;
    state->setLoop(loop);
    state->setEnabled(true);

    // Prépare l'entité pour le skinning MATÉRIEL via RTSS : ajoute le sous-état
    // hardware-skinning à ses matériaux pour que le shader généré applique les
    // matrices d'os. Sans ça, le mesh reste en bind pose sous RTShaderSystem.
    // (Idempotent par entité ; l'ancienne entité détruite est remplacée au resolve.)
    if (ent != mPreparedEntity.get()) {
        Ogre::RTShader::HardwareSkinningFactory::prepareEntityForSkinning(ent);
        if (auto* sg = Ogre::RTShader::ShaderGenerator::getSingletonPtr())
            sg->invalidateScheme(Ogre::RTShader::ShaderGenerator::DEFAULT_SCHEME_NAME);
        mPreparedEntity.reset(ent);
    }

    const float length = state->getLength();
    auto wrap = [&](float t) -> float {
        if (length <= 0.0f) return 0.0f;
        if (loop) { t = std::fmod(t, length); if (t < 0.0f) t += length; return t; }
        return std::clamp(t, 0.0f, length);
    };

    // Time source : linked `time` port = absolute scrub ; sinon auto-advance.
    bool timeLinked = false;
    if (mTimePort) {
        auto* an = Animator::instance();
        timeLinked = an && !an->getSourceNodes(mTimePort).empty();
    }

    if (timeLinked) {
        mAccumTime = wrap(mTimePort->getValue());
        state->setTimePosition(mAccumTime);
    } else {
        bool playing = mPlayPort ? (mPlayPort->getValue() >= 0.5f) : true;
        if (playing) {
            float speed = mSpeedPort ? mSpeedPort->getValue() : 1.0f;
            float dt    = mDtPort ? mDtPort->getValue() : 0.0f;
            const float missed = std::exchange(mCarry, 0.0f);
            mAccumTime  = wrap(mAccumTime + (dt + (loop ? missed : 0.0f)) * speed);
            state->setTimePosition(mAccumTime);
        }
    }

    // Applique EXPLICITEMENT les états d'animation activés au squelette à chaque
    // tick, puis force le recalcul des matrices d'os de skinning.
    if (ent->hasSkeleton()) {
        ent->getSkeleton()->setAnimationState(*set);
        ent->getSkeleton()->_updateTransforms();
        // CLEF du bug « ninja immobile » : OGRE saute cacheBoneMatrices() quand une
        // requête de bounding-box plus tôt dans la frame a déjà « consommé » le numéro
        // de frame d'animation (garde mFrameAnimationLastUpdated == DirtyFrameNumber).
        // Les matrices d'os transmises au skinning restaient figées en bind pose.
        // _notifyManualBonesDirty() force getManualBonesDirty()==true → _updateAnimation
        // recalcule réellement les matrices à partir du squelette posé ci-dessus.
        ent->getSkeleton()->_notifyManualBonesDirty();
        ent->_updateAnimation();
    }
}

void AnimationStateNode::cleanup() {
    disableActive();
    mPreparedEntity.reset();   // le sous-état RTSS vit dans le matériau de l'entité (libéré avec elle)
}

// ── RootTimeNode ────────────────────────────────────────────────────────────

RootTimeNode* RootTimeNode::sInstance = nullptr;

// Une image plus longue ne fait pas sauter les animations.
static constexpr float kMaxFrameTime = 0.1f;

RootTimeNode::RootTimeNode() : AnimationNode("time") {
    assert(!sInstance);
    sInstance = this;
    mFrameTimePort = addOutput(new AnimationPort("dt", 0.0f));
    mTotalTimePort = addOutput(new AnimationPort("total", 0.0f));
    mBeatPort      = addOutput(new AnimationPort("beat", 0.0f));
    mBeatFracPort  = addOutput(new AnimationPort("beatFrac", 0.0f));
    mBPMPort       = addInput(new AnimationPort("bpm", 120.0f));
    mLastTime = std::chrono::steady_clock::now();
}

RootTimeNode::~RootTimeNode() {
    sInstance = nullptr;
}

RootTimeNode* RootTimeNode::instance() {
    return sInstance;
}

void RootTimeNode::publishBeat() {
    mTotalTimePort->setValue(static_cast<float>(mTotalTime));
    mBeatPort->setValue(static_cast<float>(mBeat));
    mBeatFracPort->setValue(static_cast<float>(mBeat - std::floor(mBeat)));
}

void RootTimeNode::reset() {
    seekToBeat(0.0f);
}

void RootTimeNode::seekToBeat(float beat) {
    mBeat = std::max(0.0f, beat);
    mTotalTime = mBeat * 60.0 / getBPM();
    mPreviousBeat = std::nextafter(static_cast<float>(mBeat), -1.0f);
    mSought = true;
    ++mSeeks;
    mLastTime = std::chrono::steady_clock::now();
    mFrameTimePort->setValue(0.0f);
    publishBeat();
}

void RootTimeNode::seekTo(float totalTime) {
    seekToBeat(totalTime * getBPM() / 60.0f);
    mTotalTime = totalTime;
    publishBeat();
}

Ogre::Real RootTimeNode::getTotalTime() const {
    return static_cast<Ogre::Real>(mTotalTime);
}

void RootTimeNode::setBPM(float bpm) {
    if (bpm > 0.0f) mBPMPort->setValue(bpm);
}

float RootTimeNode::getBPM() const {
    const float bpm = mBPMPort->getValue();
    return bpm > 0.0f ? bpm : mLastBPM;
}

float RootTimeNode::elapsed() {
    const auto now = std::chrono::steady_clock::now();
    const float seconds = std::chrono::duration<float>(now - mLastTime).count();
    mLastTime = now;
    return mFixedStep > 0.0f ? mFixedStep : seconds;
}

void RootTimeNode::setFixedStep(float seconds) {
    mFixedStep = std::max(0.0f, seconds);
    mLastTime = std::chrono::steady_clock::now();
}

float RootTimeNode::frameTime(float seconds) const {
    return mFixedStep > 0.0f ? seconds : std::min(seconds, kMaxFrameTime);
}

void RootTimeNode::update() {
    advance(elapsed());
}

void RootTimeNode::idle() {
    if (!mSought) mPreviousBeat = mBeat;
    mFrameTimePort->setValue(frameTime(elapsed()));
}

void RootTimeNode::startAt(double beat) {
    seekToBeat(static_cast<float>(beat));
    mBeat = beat;
    mTotalTime = beat * 60.0 / getBPM();
    mPreviousBeat = std::nextafter(static_cast<float>(beat), -1e9f);
    mHold = true;
    publishBeat();
}

void RootTimeNode::advance(float seconds) {
    if (!mSought) mPreviousBeat = mBeat;
    mSought = false;
    mLastBPM = getBPM();
    if (!std::exchange(mHold, false)) {
        mTotalTime += seconds;
        mBeat += seconds * mLastBPM / 60.0;
    }
    mFrameTimePort->setValue(frameTime(seconds));
    publishBeat();
}

void RootTimeNode::follow(double beat) {
    if (!mSought) mPreviousBeat = mBeat;
    mSought = false;
    mLastBPM = getBPM();
    mBeat = std::max(0.0, beat);
    mTotalTime = mBeat * 60.0 / mLastBPM;
    mFrameTimePort->setValue(frameTime(elapsed()));
    publishBeat();
}

void RootTimeNode::continueAt(double beat) {
    mBeat = mPreviousBeat = std::max(0.0, beat);
    mTotalTime = mBeat * 60.0 / getBPM();
    publishBeat();
}

// ── AccumulatorNode ─────────────────────────────────────────────────────────

AccumulatorNode::AccumulatorNode(const std::string& name) : AnimationNode(name) {
    mInput = addInput(new AnimationPort("delta", 0.0f));
    // D8 — bornes/wrap/reset (défaut min==max==0 ⇒ accumulation non bornée = legacy).
    mReset = addInput(new AnimationPort("reset", 0.0f));
    mMin   = addInput(new AnimationPort("min", 0.0f));
    mMax   = addInput(new AnimationPort("max", 0.0f));
    mWrap  = addInput(new AnimationPort("wrap", 0.0f));
    mSum   = addOutput(new AnimationPort("sum", 0.0f));
}

void AccumulatorNode::update() {
    Ogre::Real delta = mInput->getValue();
    Ogre::Real current = mSum->getValue();

    // D8 — reset sur front montant : remet à min (ou 0 si pas de bornes).
    bool reset = (mReset->getValue() > 0.5f);
    Ogre::Real lo = mMin->getValue();
    Ogre::Real hi = mMax->getValue();
    bool bounded = (hi > lo);
    if (reset && !mPrevReset) {
        current = bounded ? lo : Ogre::Real(0);
        mPrevReset = true;
        mSum->setValue(current);
        return;
    }
    mPrevReset = reset;

    Ogre::Real result = current + delta;
    if (bounded) {
        Ogre::Real range = hi - lo;
        if (mWrap->getValue() > 0.5f) {
            // wrap modulo [lo,hi)
            Ogre::Real t = std::fmod(result - lo, range);
            if (t < 0) t += range;
            result = lo + t;
        } else {
            // clamp [lo,hi]
            if (result < lo) result = lo;
            else if (result > hi) result = hi;
        }
    }
    mSum->setValue(result);
}

} // namespace bbfx
