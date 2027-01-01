#include "LightLooks.h"
#include "nodes/FixtureNode.h"
#include "../core/Animator.h"
#include "../core/ParamSpec.h"
#include "../light/LightLayer.h"

#include <algorithm>
#include <cmath>
#include <set>

namespace bbfx {

namespace {

/// L'installation : ce qu'un look laisse en place.
const std::set<std::string> kFixed = {"profile", "mode", "count", "layout", "facing", "on_end", "columns", "order", "position", "rotation", "spacing", "row_spacing", "source", "universe", "channel"};

bool isLit(const AnimationNode& node) { return dynamic_cast<const light::LightTarget*>(&node) || dynamic_cast<const light::LightLayer*>(&node); }

/// Ce réglage, ou l'une de ses parties, est conduit par un lien.
bool isLinked(const AnimationNode& node, const std::string& setting) {
    const auto& inputs = node.getInputs();
    for (const char* part : {"", ".r", ".g", ".b", ".x", ".y", ".z"})
        if (const auto at = inputs.find(setting + part); at != inputs.end() && !Animator::instance()->getSourcePorts(at->second).empty()) return true;
    return false;
}

/// Une valeur qui fond : ses nombres. 0 : elle bascule.
int numbers(const AnimationNode& node, const std::string& setting, const nlohmann::json& value, float out[3]) {
    const auto* param = node.getParamSpec() ? node.getParamSpec()->getParam(setting) : nullptr;
    // Un motif ou un prisme a un numéro, pas une quantité : aucun autre ne passe entre les deux.
    if (!param || ((setting == "gobo" || setting == "prism") && dynamic_cast<const light::LightTarget*>(&node))) return 0;
    if (param->type == ParamType::FLOAT && value.is_number()) { out[0] = value.get<float>(); return 1; }
    if ((param->type != ParamType::COLOR && param->type != ParamType::VEC3) || !value.is_array() || value.size() < 3) return 0;
    for (std::size_t i = 0; i < 3; ++i) {
        if (!value[i].is_number()) return 0;
        out[i] = value[i].get<float>();
    }
    return 3;
}

constexpr double kOwnFade = 0.4;        ///< part du temps que prend chaque lampe quand le fondu parcourt la scène
constexpr int kFromShown = 7;           ///< après les sens de `travelNames` : toutes ensemble, chacune depuis ce qu'elle montre

} // namespace

LightLooks& LightLooks::instance() { static LightLooks one; return one; }

LightLooks::Look* LightLooks::find(const std::string& name) {
    const auto at = std::ranges::find(mLooks, name, &Look::name);
    return at == mLooks.end() ? nullptr : &*at;
}

std::vector<std::string> LightLooks::names() const {
    std::vector<std::string> out;
    for (const auto& look : mLooks) out.push_back(look.name);
    return out;
}

LightLooks::Values LightLooks::read(AnimationNode& node) {
    Values out;
    node.settingsFollow();
    if (auto* spec = node.getParamSpec())
        for (const auto& param : spec->getParams()) {
            if (param.readOnly || param.creationOnly || isLinked(node, param.name)) continue;
            if (dynamic_cast<const light::LightTarget*>(&node) && kFixed.contains(param.name)) continue;
            switch (param.type) {
                case ParamType::FLOAT: out[param.name] = param.floatVal; break;
                case ParamType::INT: out[param.name] = param.intVal; break;
                case ParamType::BOOL: out[param.name] = param.boolVal; break;
                case ParamType::COLOR: out[param.name] = {param.colorVal[0], param.colorVal[1], param.colorVal[2]}; break;
                case ParamType::VEC3: out[param.name] = {param.vec3Val[0], param.vec3Val[1], param.vec3Val[2]}; break;
                default: out[param.name] = param.stringVal; break;
            }
        }
    if (!isLinked(node, "enabled")) out["enabled"] = node.isEnabled();
    return out;
}

void LightLooks::write(AnimationNode& node, const std::string& setting, const nlohmann::json& value) {
    if (setting == "enabled") {
        if (value.is_boolean() && value.get<bool>() != node.isEnabled()) node.setEnabled(value.get<bool>());
        return;
    }
    auto* param = node.getParamSpec() ? node.getParamSpec()->getParam(setting) : nullptr;
    if (!param) return;
    float n[3];
    switch (param->type) {
        case ParamType::FLOAT: if (value.is_number()) param->floatVal = value.get<float>(); break;
        case ParamType::INT: if (value.is_number()) param->intVal = value.get<int>(); break;
        case ParamType::BOOL: if (value.is_boolean()) param->boolVal = value.get<bool>(); break;
        case ParamType::COLOR: if (numbers(node, setting, value, n)) std::copy(n, n + 3, param->colorVal); break;
        case ParamType::VEC3: if (numbers(node, setting, value, n)) std::copy(n, n + 3, param->vec3Val); break;
        default:
            if (!value.is_string()) break;
            if (param->type == ParamType::ENUM && !param->open && std::ranges::find(param->choices, value.get<std::string>()) == param->choices.end()) break;
            param->stringVal = value.get<std::string>();
            break;
    }
    node.portsFollow(*param);
}

void LightLooks::store(const std::string& name) {
    if (name.empty()) return;
    auto* look = find(name);
    if (!look) {
        look = &mLooks.emplace_back();
        look->name = name;
    }
    look->nodes.clear();
    auto* animator = Animator::instance();
    for (const auto& one : animator->getRegisteredNodeNames())
        if (auto* node = animator->getRegisteredNode(one); node && isLit(*node)) look->nodes[one] = read(*node);
}

bool LightLooks::recall(const std::string& name, double beats, bool travels) {
    const auto* look = find(name);
    if (!look) return false;
    auto* animator = Animator::instance();
    const bool cut = isCrossing();          // en plein parcours : les lampes ne montrent plus ce que disent leurs réglages
    std::erase_if(mSteps, [&](const Step& step) { return step.done || !step.last || look->nodes.contains(step.node); });    // reste ce que le fondu d'avant devait éteindre
    mBeats = mLeft = std::isfinite(beats) ? std::max(beats, 0.0) : 0.0;
    const auto& ways = travelNames();
    mTravel = mLeft > 0.0 && travels ? static_cast<int>(std::ranges::find(ways, look->travel) - ways.begin()) % static_cast<int>(ways.size()) : 0;
    if (cut && travels && !mTravel && mLeft > 0.0) mTravel = kFromShown;
    std::set<FixtureNode*> out, in;         // que ce fondu éteint, ou allume
    for (const auto& step : mSteps)
        if (auto* fixtures = dynamic_cast<FixtureNode*>(animator->getRegisteredNode(step.node))) {
            if (mTravel) out.insert(fixtures);
            else write(*fixtures, step.setting, step.value);
        }
    if (!mTravel) mSteps.clear();
    for (const auto& [who, values] : look->nodes) {
        auto* node = animator->getRegisteredNode(who);
        if (!node || !isLit(*node)) continue;
        auto* fixtures = dynamic_cast<FixtureNode*>(node);
        const auto now = read(*node);
        for (const auto& [setting, value] : values) {
            const auto was = now.find(setting);
            if (was == now.end() || was->second == value) continue;         // un lien le conduit aujourd'hui, ou il y est déjà
            Step step{who, setting, 0, {}, {}, value, false};
            const int size = numbers(*node, setting, value, step.to);
            if (size && numbers(*node, setting, was->second, step.from) == size) step.size = size;
            if (mTravel && fixtures && fixtures->isOnPicture() && setting == "enabled") {
                const bool lights = value.is_boolean() && value.get<bool>();
                step.last = !lights;                                        // éteint à la fin : d'ici là, ses lampes baissent une à une
                (lights ? in : out).insert(fixtures);
            }
            mSteps.push_back(std::move(step));
        }
    }
    if (mTravel) {
        // Chaque lampe garde ce qu'elle montrait jusqu'à ce que le fondu l'atteigne : les réglages, eux, changent tout de suite.
        bool first = true;
        for (auto* node : animator->nodesOf<FixtureNode>()) {
            node->holdShown(out.contains(node));
            // Le parcours va d'un bout à l'autre des lampes à l'image, pas de celles d'une scène qui dort.
            if (!node->isOnPicture() || !look->nodes.contains(node->getName()) || (!node->isEnabled() && !in.contains(node))) continue;
            for (const auto& site : node->sites()) {
                if (first) mLow = mHigh = site.place;
                first = false;
                mLow.makeFloor(site.place);
                mHigh.makeCeil(site.place);
            }
        }
        apply(1.0f);
        for (auto* node : in) node->comeIn();
        return true;
    }
    apply(mLeft > 0.0 ? 0.0f : 1.0f);
    return true;
}

void LightLooks::apply(float part) {
    auto* animator = Animator::instance();
    for (auto& step : mSteps) {
        if (step.done) continue;
        auto* node = animator->getRegisteredNode(step.node);
        if (!node) { step.done = true; continue; }
        if (step.last && mLeft > 0.0) continue;
        if (part >= 1.0f || (!step.size && part >= 0.5f)) {
            write(*node, step.setting, step.value);
            step.done = true;
        } else if (step.size) {
            float now[3];
            for (int i = 0; i < step.size; ++i) now[i] = step.from[i] + (step.to[i] - step.from[i]) * part;
            write(*node, step.setting, step.size == 1 ? nlohmann::json(now[0]) : nlohmann::json{now[0], now[1], now[2]});
        }
    }
    if (part >= 1.0f) std::erase_if(mSteps, [](const Step& step) { return step.done; });
}

void LightLooks::advance(double beats) {
    if (mLeft <= 0.0 || !(beats > 0.0)) return;
    mLeft = std::max(mLeft - beats, 0.0);
    if (!mTravel || mLeft <= 0.0) apply(static_cast<float>(1.0 - mLeft / mBeats));
    if (mLeft <= 0.0) mTravel = 0;
}

const std::vector<std::string>& LightLooks::travelNames() {
    static const std::vector<std::string> names = {"together", "right", "left", "center", "edges", "up", "down"};
    return names;
}

float LightLooks::partAt(const Ogre::Vector3& place) const {
    if (!isCrossing()) return 1.0f;
    const double done = 1.0 - mLeft / mBeats;
    if (mTravel == kFromShown) return static_cast<float>(done);
    const auto along = [&](int axis) { const float span = mHigh[axis] - mLow[axis]; return span > 1e-3f ? std::clamp((place[axis] - mLow[axis]) / span, 0.0f, 1.0f) : 0.5f; };
    float at = 0.0f;
    switch (mTravel) {
        case 1: at = along(0); break;
        case 2: at = 1.0f - along(0); break;
        case 3: at = std::abs(along(0) - 0.5f) * 2.0f; break;
        case 4: at = 1.0f - std::abs(along(0) - 0.5f) * 2.0f; break;
        case 5: at = along(1); break;
        default: at = 1.0f - along(1); break;
    }
    const float part = static_cast<float>(std::clamp((done - at * (1.0 - kOwnFade)) / kOwnFade, 0.0, 1.0));
    return part * part * (3.0f - 2.0f * part);
}

const std::string& LightLooks::getTravel(const std::string& name) const {
    const auto* look = find(name);
    return look ? look->travel : travelNames().front();
}

void LightLooks::setTravel(const std::string& name, const std::string& travel) {
    if (auto* look = find(name); look && std::ranges::find(travelNames(), travel) != travelNames().end()) look->travel = travel;
}

void LightLooks::remove(const std::string& name) { std::erase_if(mLooks, [&](const Look& look) { return look.name == name; }); }

void LightLooks::rename(const std::string& from, const std::string& to) {
    if (to.empty() || find(to)) return;
    if (auto* look = find(from)) look->name = to;
}

bool LightLooks::knowsNode(const std::string& node) const {
    return std::ranges::any_of(mLooks, [&](const Look& look) { return look.nodes.contains(node); });
}

void LightLooks::renameNode(const std::string& from, const std::string& to) {
    for (auto& look : mLooks)
        if (auto held = look.nodes.extract(from)) {
            look.nodes.erase(to);
            held.key() = to;
            look.nodes.insert(std::move(held));
        }
    for (auto& step : mSteps) if (step.node == from) step.node = to;
}

void LightLooks::clear() {
    mLooks.clear();
    mSteps.clear();
    mLeft = 0.0;
    mTravel = 0;
}

nlohmann::json LightLooks::save() const {
    auto out = nlohmann::json::array();
    for (const auto& look : mLooks) {
        nlohmann::json one = {{"name", look.name}, {"nodes", look.nodes}};
        if (look.travel != travelNames().front()) one["travel"] = look.travel;
        out.push_back(std::move(one));
    }
    return out;
}

void LightLooks::load(const nlohmann::json& saved) {
    mLooks.clear();                         // un fondu en cours a déjà ses valeurs : il va jusqu'au bout
    if (!saved.is_array()) return;
    for (const auto& one : saved) {
        if (!one.is_object()) continue;
        const auto name = one.find("name"), nodes = one.find("nodes");
        if (name == one.end() || !name->is_string() || name->get_ref<const std::string&>().empty() || find(name->get<std::string>())) continue;
        auto& look = mLooks.emplace_back();
        look.name = name->get<std::string>();
        if (const auto travel = one.find("travel"); travel != one.end() && travel->is_string()) setTravel(look.name, travel->get<std::string>());
        if (nodes == one.end() || !nodes->is_object()) continue;
        for (const auto& [who, values] : nodes->items()) {
            if (!values.is_object()) continue;
            auto& kept = look.nodes[who];
            for (const auto& [setting, value] : values.items()) kept[setting] = value;
        }
    }
}

} // namespace bbfx
