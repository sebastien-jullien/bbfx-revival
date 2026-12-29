#include "plugin/PluginNode.h"
#include "../core/Language.h"

#include <cmath>
#include <iostream>
#include <utility>

#include "plugin/PluginErrorLog.h"

namespace bbfx {

namespace {

std::map<std::string, std::shared_ptr<PluginNodeType>>& types() {
    static std::map<std::string, std::shared_ptr<PluginNodeType>> all;
    return all;
}

} // namespace

std::shared_ptr<PluginNodeType> PluginNode::type(const std::string& typeName) {
    auto& entry = types()[typeName];
    if (!entry) {
        entry = std::make_shared<PluginNodeType>();
        entry->typeName = typeName;
    }
    return entry;
}

void PluginNode::bind(sol::state& lua) {
    static lua_State* bound = nullptr;
    if (std::exchange(bound, lua.lua_state()) == lua.lua_state()) return;
    lua.new_usertype<PluginNode>("bbfx_PluginNode", sol::no_constructor,
        "getName", [](PluginNode& self) { return self.getName(); },
        "getErrorText", [](PluginNode& self) { return self.getErrorText(); },
        "getInput", [](PluginNode& self, const std::string& name) -> AnimationPort* {
            const auto it = self.getInputs().find(name);
            return it == self.getInputs().end() ? nullptr : it->second;
        },
        "getOutput", [](PluginNode& self, const std::string& name) -> AnimationPort* {
            const auto it = self.getOutputs().find(name);
            return it == self.getOutputs().end() ? nullptr : it->second;
        },
        "getInputNames", [](PluginNode& self) {
            std::vector<std::string> names;
            for (const auto& [name, port] : self.getInputs()) names.push_back(name);
            return names;
        },
        "getOutputNames", [](PluginNode& self) {
            std::vector<std::string> names;
            for (const auto& [name, port] : self.getOutputs()) names.push_back(name);
            return names;
        },
        "getTargetNodeName", [](PluginNode& self) { return self.getTargetNodeName(); },
        "getTargetNodeNames", [](PluginNode& self) { return self.getTargetNodeNames(); },
        "getTargetSceneNode", [](PluginNode& self) { return self.getTargetSceneNode(); },
        "getTargetSceneNodes", [](PluginNode& self) { return self.getTargetSceneNodes(); });
}

void PluginNode::start(PluginNodeType& type) {
    type.active = true;
    type.idleReason.clear();
    for (auto* node : type.nodes) node->adopt();
}

void PluginNode::stop(const std::string& pluginId, const std::string& reason) {
    for (auto& [name, type] : types()) {
        if (type->pluginId != pluginId || !type->active) continue;
        type->active = false;
        type->idleReason = reason;
        type->process = {};
        for (auto* node : type->nodes) node->idle();
    }
}

PluginNode::PluginNode(const string& name, std::shared_ptr<PluginNodeType> type)
    : LuaAnimationNode(name, {}), mType(std::move(type)) {
    setTypeName(mType->typeName);
    mType->nodes.insert(this);
    adopt();
}

PluginNode::~PluginNode() {
    mType->nodes.erase(this);
}

/// Prend la déclaration du type : ports et réglages nouveaux, compteurs à zéro.
void PluginNode::adopt() {
    for (const auto& input : mType->inputs) {
        if (getInputs().count(input)) continue;
        const auto setting = mType->settings.find(input);
        AnimationNode::addInput(new AnimationPort(input, setting == mType->settings.end() ? 0.0f : setting->second.fallback));
    }
    for (const auto& output : mType->outputs)
        if (!getOutputs().count(output)) addOutput(output);
    for (const auto& [name, setting] : mType->settings) {
        auto* known = mSpec.getParam(name);
        ParamDef def = known ? *known : ParamDef{};
        def.name = name;
        def.type = ParamType::FLOAT;
        def.minVal = setting.min;
        def.maxVal = setting.max;
        if (known) { *known = def; continue; }
        def.floatVal = setting.fallback;
        mSpec.addParam(def);
    }
    sol::state_view lua(mType->lua);
    mPorts = lua.create_table();
    mState = lua.create_table();
    mErrors = 0;
    mSuspended = false;
    setErrorText("");
}

void PluginNode::idle() {
    mPorts = {};
    mState = {};
    setErrorText(mType->idleReason);
}

void PluginNode::rebuildFromParams() {
    for (const auto& [name, setting] : mType->settings)
        if (const auto input = getInputs().find(name); input != getInputs().end())
            input->second->setValue(mSpec.getParam(name)->floatVal);
}

void PluginNode::setEnabled(bool en) {
    LuaAnimationNode::setEnabled(en);
    if (!en || !mSuspended) return;
    mSuspended = false;
    mErrors = 0;
    setErrorText("");
}

void PluginNode::update() {
    if (!mType->active || mSuspended) return;
    try {
        LuaAnimationNode::update();
        mErrors = 0;
    } catch (const std::exception& e) {
        if (++mErrors < kMaxErrors) throw;
        mSuspended = true;
        const std::string own = e.what();
        PluginErrorLog::instance().push(mType->pluginId, PluginErrorLog::Severity::Error,
                                        getName() + " stopped after " + std::to_string(kMaxErrors) + " errors in a row: " + own, "process");
        setErrorText(trWith("stopped after {} errors in a row: {}", kMaxErrors, own));
    }
}

std::string PluginNode::runHook() {
    const auto process = mType->process;   // le plugin peut être arrêté par son propre calcul
    if (!process.valid()) return {};
    for (const auto& [name, setting] : mType->settings) mPorts[name] = mSpec.getParam(name)->floatVal;
    for (const auto& [name, port] : getInputs()) mPorts[name] = port->getValue();
    const auto result = process(this, mPorts, mState);
    if (!result.valid()) {
        const sol::error error = result;
        return error.what();
    }
    if (!mType->active) return {};
    for (const auto& [name, port] : getOutputs()) {
        const sol::object value = mPorts[name];
        switch (value.get_type()) {
            case sol::type::number: {
                const float number = value.as<float>();
                if (!std::isfinite(number)) return "output '" + name + "' is not a finite number";
                port->setValue(number);
                break;
            }
            case sol::type::boolean: port->setValue(value.as<bool>() ? 1.0f : 0.0f); break;
            case sol::type::string:  publish(name, value.as<std::string>()); break;
            default: break;
        }
    }
    return {};
}

void PluginNode::publish(const std::string& output, const std::string& text) {
    if (auto* mirror = mSpec.getParam(output)) {
        if (mirror->readOnly) mirror->stringVal = text;
        return;
    }
    ParamDef def;
    def.name = output;
    def.type = ParamType::STRING;
    def.readOnly = true;
    def.stringVal = text;
    mSpec.addParam(def);
}

} // namespace bbfx
