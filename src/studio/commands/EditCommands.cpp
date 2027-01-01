#include "EditCommands.h"
#include "../nodes/SceneNode.h"
#include "../LightLooks.h"
#include "../ShownNames.h"
#include "../../core/Animator.h"
#include "../../core/ParamSpec.h"
#include "../../core/AnimationPort.h"
#include <algorithm>

namespace bbfx {

ParamValueSnapshot ParamValueSnapshot::of(const ParamDef& param) {
    ParamValueSnapshot now;
    now.type = param.type;
    now.f = param.floatVal;
    now.i = param.intVal;
    now.b = param.boolVal;
    now.s = param.stringVal;
    std::copy_n(param.colorVal, 4, now.col);
    std::copy_n(param.vec3Val, 3, now.v3);
    return now;
}

void ParamValueSnapshot::putInto(ParamDef& param) const {
    switch (type) {
        case ParamType::FLOAT: param.floatVal = f; break;
        case ParamType::INT:   param.intVal = i; break;
        case ParamType::BOOL:  param.boolVal = b; break;
        case ParamType::COLOR: std::copy_n(col, 4, param.colorVal); break;
        case ParamType::VEC3:  std::copy_n(v3, 3, param.vec3Val); break;
        default:               param.stringVal = s; break;
    }
}

// ── EditParamCommand (M11) ───────────────────────────────────────────────────

EditParamCommand::EditParamCommand(const std::string& nodeName, const std::string& paramName,
                                   const ParamValueSnapshot& oldVal, const ParamValueSnapshot& newVal)
    : mNodeName(nodeName), mParamName(paramName), mOld(oldVal), mNew(newVal) {}

void EditParamCommand::apply(const ParamValueSnapshot& v) {
    auto* animator = Animator::instance();
    if (!animator) return;
    auto* node = animator->getRegisteredNode(mNodeName);
    if (!node) return;
    auto* spec = node->getParamSpec();
    if (!spec) return;
    auto* pd = spec->getParam(mParamName);
    if (!pd) return;
    v.putInto(*pd);
    node->portsFollow(*pd);
}

void EditParamCommand::execute() { apply(mNew); }
void EditParamCommand::undo()    { apply(mOld); }
std::string EditParamCommand::description() const {
    return trWith("Edit {}.{}", mNodeName, shownPort(mNodeName, mParamName));
}

// ── EditPortValueCommand ─────────────────────────────────────────────────────

EditPortValueCommand::EditPortValueCommand(const std::string& nodeName,
                                           const std::string& portName,
                                           float oldValue, float newValue)
    : mNodeName(nodeName), mPortName(portName),
      mOldValue(oldValue), mNewValue(newValue) {}

void EditPortValueCommand::setPortValue(float val) {
    auto* animator = Animator::instance();
    if (!animator) return;
    auto* node = animator->getRegisteredNode(mNodeName);
    if (!node) return;
    auto& inputs = node->getInputs();
    auto it = inputs.find(mPortName);
    if (it != inputs.end()) {
        it->second->setValue(val);
    }
}

void EditPortValueCommand::execute() { setPortValue(mNewValue); }
void EditPortValueCommand::undo()    { setPortValue(mOldValue); }

std::string EditPortValueCommand::description() const {
    return trWith("Edit {}.{}", mNodeName, shownPort(mNodeName, mPortName));
}

// ── SetEnabledCommand ────────────────────────────────────────────────────────

SetEnabledCommand::SetEnabledCommand(const std::string& nodeName,
                                     bool oldEnabled, bool newEnabled)
    : mNodeName(nodeName), mOldEnabled(oldEnabled), mNewEnabled(newEnabled) {}

void SetEnabledCommand::execute() {
    auto* animator = Animator::instance();
    if (!animator) return;
    auto* node = animator->getRegisteredNode(mNodeName);
    if (!node) return;
    mWasShown = SceneNode::shownName() == mNodeName;
    node->setEnabled(mNewEnabled);
}

void SetEnabledCommand::undo() {
    auto* animator = Animator::instance();
    if (!animator) return;
    auto* node = animator->getRegisteredNode(mNodeName);
    if (!node) return;
    node->setEnabled(mOldEnabled);
    if (mWasShown && mOldEnabled) SceneNode::showAgain(mNodeName);
}

std::string SetEnabledCommand::description() const {
    return trWith(mNewEnabled ? "Enable '{}'" : "Disable '{}'", mNodeName);
}

// ── RenameNodeCommand ────────────────────────────────────────────────────────

RenameNodeCommand::RenameNodeCommand(const std::string& oldName,
                                     const std::string& newName)
    : mOldName(oldName), mNewName(newName) {}

std::function<void(const std::string&, const std::string&)> RenameNodeCommand::sFollow;

void RenameNodeCommand::rename(const std::string& from, const std::string& to) {
    auto* animator = Animator::instance();
    if (animator && animator->renameNode(from, to) && sFollow) sFollow(from, to);
}

void RenameNodeCommand::execute() {
    auto& looks = LightLooks::instance();
    mLooksBack = nullptr;
    if (looks.knowsNode(mNewName)) mLooksBack = [&looks, before = looks.save()] { looks.load(before); };
    rename(mOldName, mNewName);
}

void RenameNodeCommand::undo() {
    rename(mNewName, mOldName);
    if (mLooksBack) mLooksBack();
}

std::string RenameNodeCommand::description() const {
    return trWith("Rename '{}' -> '{}'", mOldName, mNewName);
}

} // namespace bbfx
