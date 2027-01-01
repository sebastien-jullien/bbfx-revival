#include "plugin/PluginNode.h"
#include "../core/Language.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <utility>

#include "plugin/PluginErrorLog.h"
#include "core/LuaAnimationNode.h"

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

PluginNode& PluginNodeHandle::node() const {
    for (auto* one : type->nodes)
        if (one->number() == number) return *one;
    throw std::runtime_error("this node no longer exists");
}

AnimationPort& PluginPortHandle::port() const {
    auto& node = owner.node();
    const auto& ports = output ? node.getOutputs() : node.getInputs();
    if (const auto it = ports.find(name); it != ports.end()) return *it->second;
    throw std::runtime_error("'" + name + "' no longer exists on " + node.getName());
}

/// L'objet relié, tel qu'un plugin le voit : il redemande à chaque appel le nœud de scène du moment. Ce qui rend ou prend
/// un autre objet du moteur (parent, enfants, attaches) n'y est pas.
static constexpr const char* kTarget = R"lua(
    local find = ...
    local error, places = error, setmetatable({}, { __mode = 'k' })
    local class = { __index = {}, __metatable = false }
    for _, name in ipairs({ 'getName', 'setPosition', 'getPosition', 'setOrientation', 'getOrientation', 'setScale', 'getScale',
                            'translate', 'yaw', 'pitch', 'roll', 'lookAt', 'setVisible' }) do
        class.__index[name] = function(self, ...)
            local place = places[self]
            local node = place and find(place[1], place[2])
            if not node then error('the linked object no longer exists', 2) end
            return node[name](node, ...)
        end
    end
    return function(owner, rank)
        local target = setmetatable({}, class)
        places[target] = { owner, rank }
        return target
    end
)lua";

void PluginNode::bind(sol::state& lua) {
    static lua_State* bound = nullptr;
    if (std::exchange(bound, lua.lua_state()) == lua.lua_state()) return;
    lua.new_usertype<PluginPortHandle>("bbfx_PluginPort", sol::no_constructor,
        "getName", [](const PluginPortHandle& self) { return self.port().getName(); },
        "getFullName", [](const PluginPortHandle& self) { return self.port().getFullName(); },
        "getValue", [](const PluginPortHandle& self) { return self.port().getValue(); },
        "setValue", [](const PluginPortHandle& self, float value) { self.port().setValue(value); },
        "getNode", [](const PluginPortHandle& self) { return self.owner; });
    const auto port = [](const PluginNodeHandle& self, const std::string& name, bool output) -> sol::optional<PluginPortHandle> {
        auto& node = self.node();
        if (!(output ? node.getOutputs() : node.getInputs()).count(name)) return sol::nullopt;
        return PluginPortHandle{self, name, output};
    };
    const auto names = [](const auto& ports) {
        std::vector<std::string> all;
        for (const auto& one : ports) all.push_back(one.first);
        return all;
    };
    const sol::function make = lua.load(kTarget, "=plugin_target");
    const sol::function target = make(sol::as_function([](const PluginNodeHandle& self, std::size_t rank) -> Ogre::SceneNode* {
        const auto all = self.node().getTargetSceneNodes();
        return rank < all.size() ? all[rank] : nullptr;
    }));
    lua.new_usertype<PluginNodeHandle>("bbfx_PluginNode", sol::no_constructor,
        "getName", [](const PluginNodeHandle& self) { return self.node().getName(); },
        "getErrorText", [](const PluginNodeHandle& self) { return self.node().getErrorText(); },
        "getInput", [port](const PluginNodeHandle& self, const std::string& name) { return port(self, name, false); },
        "getOutput", [port](const PluginNodeHandle& self, const std::string& name) { return port(self, name, true); },
        "getInputNames", [names](const PluginNodeHandle& self) { return names(self.node().getInputs()); },
        "getOutputNames", [names](const PluginNodeHandle& self) { return names(self.node().getOutputs()); },
        "getTargetNodeName", [](const PluginNodeHandle& self) { return self.node().getTargetNodeName(); },
        "getTargetNodeNames", [](const PluginNodeHandle& self) { return self.node().getTargetNodeNames(); },
        "getTargetSceneNode", [target](const PluginNodeHandle& self) -> sol::object {
            const auto& node = self.node();
            Ogre::SceneNode* const now = node.getTargetSceneNode();
            const auto all = node.getTargetSceneNodes();
            const auto it = std::find(all.begin(), all.end(), now);
            if (!now || it == all.end()) return sol::nil;
            return target(self, static_cast<std::size_t>(it - all.begin())).get<sol::object>();
        },
        "getTargetSceneNodes", [target](const PluginNodeHandle& self) {
            std::vector<sol::object> all;
            const auto count = self.node().getTargetSceneNodes().size();
            for (std::size_t i = 0; i < count; ++i) all.push_back(target(self, i).get<sol::object>());
            return sol::as_table(all);
        });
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
    static std::uint64_t sLast = 0;
    mNumber = ++sLast;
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
    mSelf = sol::make_object(lua, PluginNodeHandle{mType, mNumber});
    mPorts = lua.create_table();
    mState = lua.create_table();
    mOthers.clear();
    mLive.reset();
    mErrors = 0;
    mSuspended = false;
    setErrorText("");
}

void PluginNode::idle() {
    mSelf = sol::object();
    mPorts = {};
    mState = {};
    mOthers.clear();
    mLive.reset();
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

void PluginNode::restartAt(double) {
    if (!mType->active) return;
    mState = sol::state_view(mType->lua).create_table();
    mOthers.clear();
}

void PluginNode::holdCount() {
    if (mType->active && !mLive) mLive.emplace(mState, mOthers);
}

void PluginNode::giveCountBack() {
    if (!mLive) return;
    mState = mLive->first;
    mOthers = mLive->second;
    mLive.reset();
}

/// La table `state` de ce calcul. Relié à plusieurs objets, le nœud est appelé pour chacun : chacun a la sienne.
sol::table& PluginNode::stateNow() {
    if (mTargetNodeNames.size() < 2 || mTargetNodeName == mTargetNodeNames.front()) return mState;
    auto& own = mOthers[mTargetNodeName];
    if (!own.valid()) own = sol::state_view(mType->lua).create_table();
    return own;
}

std::string PluginNode::runHook() {
    const auto process = mType->process;   // le plugin peut être arrêté par son propre calcul
    if (!process.valid()) return {};
    for (const auto& [name, setting] : mType->settings) mPorts[name] = mSpec.getParam(name)->floatVal;
    for (const auto& [name, port] : getInputs()) mPorts[name] = port->getValue();
    const auto result = process(mSelf, mPorts, stateNow());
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
