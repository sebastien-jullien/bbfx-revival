#include "AnimationNode.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include "Animator.h"

namespace bbfx {

AnimationNode::AnimationNode() {
    addEnabledPort();
}

AnimationNode::AnimationNode(const string& name) : mName(name) {
    addEnabledPort();
}

void AnimationNode::addEnabledPort() {
    // v3.5.2 Sprint S8 Lot AT — universal node enable/disable via DAG.
    // Default 1.0 (enabled). Drive with a JoystickRouterNode `toggled` /
    // `gated_value` output, a BeatTrigger, a MathNode, etc. — works on EVERY
    // node type. Disabled nodes skip update() (frozen) and gray out in the editor.
    if (mInputs.find("enabled") != mInputs.end()) return;  // idempotent
    auto* p = new AnimationPort("enabled", 1.0f);
    addPort(p, mInputs);
    setPortTooltip("enabled",
        "Universal node enable gate (>= 0.5 = enabled). Connect a JoystickRouterNode "
        "(toggle mode), BeatTrigger, MathNode, etc. to switch the whole node on/off "
        "from the DAG. Disabled = frozen update() + grayed out in editor.");
}

void AnimationNode::setEnabled(bool en) {
    mEnabled = en;
    auto it = mInputs.find("enabled");
    if (it != mInputs.end() && (it->second->getValue() >= 0.5f) != en) it->second->setValue(en ? 1.0f : 0.0f);
}

void AnimationNode::syncEnabledFromPort() {
    auto it = mInputs.find("enabled");
    if (it == mInputs.end()) return;
    const bool wanted = it->second->getValue() >= 0.5f;
    if (wanted != mEnabled) setEnabled(wanted);
}

void AnimationNode::tick() {
    try {
        syncEnabledFromPort();
        if (!mEnabled) return;
        ++mUpdateCount;
        update();
        mUpdateError.clear();
    } catch (const std::exception& e) {
        noteUpdateError(e.what());
    } catch (...) {
        noteUpdateError("unknown error");
    }
}

unsigned nextCascadeApplySeq() {
    // v3.5.2 Lot AU.24 — single monotonic counter shared by Texture/Material/
    // MaterialBridge cascade. See AnimationNode.h for rationale.
    static unsigned counter = 0;
    return ++counter;
}

AnimationNode::~AnimationNode() {
    // Auto-remove from Animator if registered
    if (auto* animator = Animator::instance()) {
        animator->removeNode(this);
    }
    destroyPorts(mInputs);
    destroyPorts(mOutputs);
}

const string& AnimationNode::getName() const { return mName; }
const AnimationNode::Ports& AnimationNode::getInputs() const { return mInputs; }
const AnimationNode::Ports& AnimationNode::getOutputs() const { return mOutputs; }
AnimationNode::Ports& AnimationNode::getInputs() { return mInputs; }
AnimationNode::Ports& AnimationNode::getOutputs() { return mOutputs; }

void AnimationNode::update() {}

AnimationNode::UpdateErrorHook AnimationNode::sOnUpdateError = nullptr;

void AnimationNode::noteUpdateError(const string& what) {
    if (mUpdateError == what) return;   // la même faute à chaque image n'est dite qu'une fois
    mUpdateError = what;
    std::cerr << "[" << getTypeName() << "] '" << mName << "' : " << what << std::endl;
    if (sOnUpdateError) sOnUpdateError(what.c_str());
}

void AnimationNode::setListener(AnimationNodeListener* listener) {
    mListener = listener;
}

AnimationPort* AnimationNode::addInput(AnimationPort* port) {
    addPort(port, mInputs);
    return port;
}

AnimationPort* AnimationNode::addOutput(AnimationPort* port) {
    addPort(port, mOutputs);
    return port;
}

void AnimationNode::setErrorText(const string& text) {
    if (text == mErrorText) return;
    mErrorText = text;
    if (!text.empty()) std::cerr << "[" << getTypeName() << "] " << mName << " : " << text << std::endl;
}

void AnimationNode::addPort(AnimationPort* port, Ports& ports) {
    port->mNode = this;
    setFullName(port);
    ports[port->getName()] = port;
    if (mListener) mListener->notifyPortAdded(port);
}

void AnimationNode::setFullName(AnimationPort* port) const {
    port->mFullName = mName + "." + port->getName();
}

void AnimationNode::destroyPorts(Ports& ports) {
    for (auto it = ports.rbegin(); it != ports.rend(); ++it) {
        delete it->second;
    }
    ports.clear();
}

std::optional<std::pair<float, float>> AnimationNode::knownRange(const string& port) const {
    if (const auto* param = mParamSpec ? mParamSpec->getParam(port) : nullptr;
        param && (param->type == ParamType::FLOAT || param->type == ParamType::INT) && param->maxVal > param->minVal)
        return std::pair{param->minVal, param->maxVal};
    if (port.starts_with("rotation.")) return std::pair{-360.0f, 360.0f};   // degrés
    if (port.starts_with("position.")) return std::pair{-100.0f, 100.0f};
    // Composante d'un réglage de couleur : « diffuse.r » pour « diffuse ».
    if (const auto dot = port.rfind('.'); mParamSpec && dot != string::npos)
        if (const auto* color = mParamSpec->getParam(port.substr(0, dot)); color && color->type == ParamType::COLOR)
            return std::pair{0.0f, 1.0f};
    return std::nullopt;
}

std::pair<float, float> AnimationNode::inputRange(const string& port) const {
    if (const auto known = knownRange(port)) return *known;
    const auto input = mInputs.find(port);
    const float value = input == mInputs.end() ? 0.0f : input->second->getValue();
    return {std::min(0.0f, value), std::max(1.0f, 2.0f * std::abs(value))};
}

void AnimationNode::removeInput(const string& port) {
    const auto it = mInputs.find(port);
    if (it == mInputs.end()) return;
    if (mListener) mListener->notifyPortRemoved(it->second);
    delete it->second;
    mInputs.erase(it);
}

} // namespace bbfx
