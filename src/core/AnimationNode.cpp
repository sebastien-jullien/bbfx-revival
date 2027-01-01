#include "AnimationNode.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string_view>
#include "Animator.h"
#include "Engine.h"
#include "Stage.h"

namespace bbfx {

AnimationNode::AnimationNode() : AnimationNode(string()) {
}

AnimationNode::AnimationNode(const string& name) : mName(name), mStage(Stage::current()) {
    if (mStage) mStage->needsWarming();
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
    // Un nœud qui montre aussi une case « Enabled » : elle dit la même chose que l'entrée.
    if (auto* box = mParamSpec ? mParamSpec->getParam("enabled") : nullptr; box && box->type == ParamType::BOOL) box->boolVal = en;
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
        if (mTouched) {
            syncEnabledFromPort();
            settingsFollow();
        }
        if (!mEnabled) { mStill = 0; return; }
        if (mGiven) return;
        const bool touched = std::exchange(mTouched, false), refused = std::exchange(mRefusedNow, false);
        if (restsWhenStill()) {
            const auto now = fingerprint();
            if (!touched && now == mStill) return;
            mStill = now;
        }
        ++mUpdateCount;
        if (!refused) mRefused.clear();
        const StageScope scope(mStage);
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

void AnimationNode::refuseValue(const AnimationPort& port) {
    mRefusedNow = true;
    mRefused = "'" + port.getName() + "' was given an impossible number: the last good value is kept";
    if (mReported.insert(port.getName()).second)
        std::cerr << "[" << getTypeName() << "] '" << mName << "' : " << mRefused << std::endl;
}

void AnimationNode::showTargets(const std::vector<std::string>& names) {
    auto* shown = getParamSpec() ? getParamSpec()->getParam("target_entity") : nullptr;
    if (!shown) return;
    shown->stringVal.clear();
    for (const auto& name : names) shown->stringVal += (shown->stringVal.empty() ? "" : ", ") + name;
}

void AnimationNode::portsFollow(const ParamDef& param) {
    const auto put = [&](const string& name, float value) {
        if (const auto it = mInputs.find(name); it != mInputs.end()) {
            it->second->setValue(value);
            it->second->mPassed = value;        // un lien qui remet sa valeur la rendra au réglage
        }
    };
    switch (param.type) {
        case ParamType::FLOAT: put(param.name, param.floatVal); break;
        case ParamType::INT:   put(param.name, static_cast<float>(param.intVal)); break;
        case ParamType::BOOL:  put(param.name, param.boolVal ? 1.0f : 0.0f); break;
        case ParamType::COLOR: for (int i = 0; i < 3; ++i) put(param.name + "." + "rgb"[i], param.colorVal[i]); break;
        case ParamType::VEC3:  for (int i = 0; i < 3; ++i) put(param.name + "." + "xyz"[i], param.vec3Val[i]); break;
        case ParamType::ENUM: {
            const auto place = std::find(param.choices.begin(), param.choices.end(), param.stringVal);
            if (place != param.choices.end()) put(param.name, static_cast<float>(place - param.choices.begin()));
            break;
        }
        default: break;
    }
}

void AnimationNode::settingsFollow() {
    if (!mParamSpec) return;
    for (const auto& [name, port] : mInputs) {
        const float value = port->mValue;
        if (value == port->mPassed) continue;
        port->mPassed = value;
        if (auto* param = mParamSpec->getParam(name)) {
            if (param->readOnly) continue;
            if (param->type == ParamType::FLOAT) param->floatVal = value;
            else if (param->type == ParamType::INT) param->intVal = static_cast<int>(std::clamp(value, -1e9f, 1e9f));
            else if (param->type == ParamType::BOOL) param->boolVal = value >= 0.5f;
        } else if (name.size() > 2 && name[name.size() - 2] == '.') {
            auto* whole = mParamSpec->getParam(name.substr(0, name.size() - 2));
            if (!whole || whole->readOnly) continue;
            if (const auto part = std::string_view("rgb").find(name.back()); whole->type == ParamType::COLOR && part != std::string_view::npos) whole->colorVal[part] = value;
            if (const auto part = std::string_view("xyz").find(name.back()); whole->type == ParamType::VEC3 && part != std::string_view::npos) whole->vec3Val[part] = value;
        }
    }
}

int AnimationNode::choiceFromInput(const string& name) {
    const int place = static_cast<int>(mInputs.at(name)->getValue());
    auto* param = mParamSpec ? mParamSpec->getParam(name) : nullptr;
    if (param && place >= 0 && place < static_cast<int>(param->choices.size()) && param->stringVal != param->choices[place])
        param->intVal = place, param->stringVal = param->choices[place];
    return place;
}

std::size_t AnimationNode::fingerprint() const {
    std::size_t sum = 1;
    const auto add = [&sum](std::size_t part) { sum ^= part + 0x9e3779b97f4a7c15ull + (sum << 6) + (sum >> 2); };
    if (mParamSpec)
        for (const auto& param : mParamSpec->getParams()) {
            if (param.readOnly) continue;
            switch (param.type) {
                case ParamType::FLOAT: add(std::hash<float>{}(param.floatVal)); break;
                case ParamType::INT:   add(std::hash<int>{}(param.intVal)); break;
                case ParamType::BOOL:  add(param.boolVal ? 2 : 1); break;
                case ParamType::COLOR: for (float part : param.colorVal) add(std::hash<float>{}(part)); break;
                case ParamType::VEC3:  for (float part : param.vec3Val) add(std::hash<float>{}(part)); break;
                default:               add(std::hash<string>{}(param.stringVal)); break;
            }
        }
    return sum | 1;     // jamais 0, qui veut dire « à calculer »
}

AnimationNode::UpdateErrorHook AnimationNode::sOnUpdateError = nullptr;

void AnimationNode::noteUpdateError(const string& what) {
    if (mUpdateError == what) return;   // la même faute à chaque image n'est dite qu'une fois
    mUpdateError = what;
    std::cerr << "[" << getTypeName() << "] '" << mName << "' : " << what << std::endl;
    if (sOnUpdateError) sOnUpdateError(what.c_str());
}

Ogre::SceneManager* AnimationNode::getScene() const {
    if (mStage) return mStage->getScene();
    const auto* engine = Engine::instance();
    return engine ? engine->getCommonScene() : nullptr;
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
    port->mInput = &ports == &mInputs;
    mTouched = true;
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
    // Une place, un angle ou une direction va dans les deux sens.
    static constexpr std::pair<std::string_view, float> kBothWays[] = {
        {"rotation.", 360.0f}, {"copy_turn.", 360.0f}, {"position.", 100.0f}, {"look.", 100.0f}, {"center.", 100.0f}, {"direction.", 1.0f}, {"displacement.", 0.1f}};
    for (const auto& [name, most] : kBothWays) if (port.starts_with(name)) return std::pair{-most, most};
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
