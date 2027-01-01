#include "PortRef.h"
#include "ParamSpec.h"

#include "Animator.h"

#include <string_view>

namespace bbfx {

namespace {

bool existsInGraph(const PortRef& ref) {
    auto* animator = Animator::instance();
    auto* node = animator ? animator->getRegisteredNode(ref.node) : nullptr;
    return node && (ref.port.empty() || node->getInputs().count(ref.port) > 0);
}

} // namespace

PortRef PortRef::split(const std::string& joined, const Exists& exists) {
    PortRef known;
    for (auto dot = joined.find('.'); dot != std::string::npos; dot = joined.find('.', dot + 1)) {
        PortRef ref{joined.substr(0, dot), joined.substr(dot + 1)};
        if (exists(ref)) return ref;
        if (exists({ref.node, ""})) known = std::move(ref);
    }
    if (!known.empty()) return known;
    const auto dot = joined.find('.');
    if (dot == std::string::npos) return {joined, ""};
    return {joined.substr(0, dot), joined.substr(dot + 1)};
}

PortRef PortRef::split(const std::string& joined) { return split(joined, existsInGraph); }

AnimationPort* findInput(const PortRef& ref) {
    auto* animator = Animator::instance();
    auto* node = animator ? animator->getRegisteredNode(ref.node) : nullptr;
    if (!node) return nullptr;
    const auto it = node->getInputs().find(ref.port);
    return it == node->getInputs().end() ? nullptr : it->second;
}

nlohmann::json toJson(const PortValues& values) {
    auto list = nlohmann::json::array();
    for (const auto& [ref, value] : values)
        list.push_back({{"node", ref.node}, {"port", ref.port}, {"value", value}});
    return list;
}

PortValues portValuesFromJson(const nlohmann::json& j, const PortRef::Exists& exists) {
    PortValues values;
    if (j.is_array()) {
        // Avant la 3.6.0, un nombre impossible s'enregistrait « null » : cette entrée garde alors sa valeur.
        for (const auto& item : j)
            if (const auto& value = item.at("value"); value.is_number())
                values[{item.at("node").get<std::string>(), item.at("port").get<std::string>()}] = value.get<float>();
    } else if (j.is_object()) {
        for (const auto& [joined, value] : j.items())
            if (value.is_number()) values[PortRef::split(joined, exists)] = value.get<float>();
    }
    return values;
}

PortValues portValuesFromJson(const nlohmann::json& j) { return portValuesFromJson(j, existsInGraph); }

void renameNode(PortValues& values, const std::string& from, const std::string& to) {
    PortValues moved;
    for (auto it = values.lower_bound({from, ""}); it != values.end() && it->first.node == from; it = values.erase(it))
        moved[{to, it->first.port}] = it->second;
    values.merge(moved);
}

void renameNodeInAction(std::string& action, const std::string& from, const std::string& to) {
    for (const char* kind : {"enable:", "disable:", "compositor:", "scene:", "shot:"})
        if (action == kind + from) {
            action = kind + to;
            return;
        }
    // Deux noms peuvent commencer pareil (« Torus », « Torus.001 ») : le graphe, où le nœud porte déjà son nouveau nom, dit lequel est nommé.
    const auto known = [&](const PortRef& ref) { return existsInGraph({ref.node == from ? to : ref.node, ref.port}); };
    for (const std::string_view kind : {"set_param:", "reset:"})
        if (action.starts_with(std::string(kind) + from + ".")) {
            const auto named = action.substr(kind.size(), action.rfind('=') - kind.size());      // sans la valeur, s'il y en a une
            if (PortRef::split(named, known).node == from) action.replace(kind.size(), from.size(), to);
            return;
        }
}

void applyValues(const PortValues& values) {
    for (const auto& [ref, value] : values)
        if (auto* port = findInput(ref)) port->setValue(value);
}

void PortFade::start(const PortValues& target, float beats, float late) {
    if (beats <= 0.0f) {
        stop();
        applyValues(target);
        return;
    }
    mFrom.clear();
    for (const auto& [ref, value] : target)
        if (const auto* port = findInput(ref)) mFrom[ref] = port->getValue();
    mTarget = target;
    mBeats = beats;
    mDone = 0.0f;
    advance(late);
}

bool isChoice(const PortRef& ref) {
    auto* animator = Animator::instance();
    const auto* node = animator ? animator->getRegisteredNode(ref.node) : nullptr;
    const auto* spec = node ? node->getParamSpec() : nullptr;
    const auto* param = spec ? spec->getParam(ref.port) : nullptr;
    const auto* port = findInput(ref);
    return (param && param->type == ParamType::ENUM) || (port && port->isChoice());
}

void PortFade::advance(float beats) {
    if (mTarget.empty()) return;
    mDone += beats;
    if (mDone >= mBeats) {
        applyValues(mTarget);
        stop();
        return;
    }
    const float part = mDone / mBeats;
    for (const auto& [ref, from] : mFrom)
        if (auto* port = findInput(ref)) {
            const float to = mTarget.at(ref);
            port->setValue(isChoice(ref) ? (part < 0.5f ? from : to) : from + (to - from) * part);
        }
}

} // namespace bbfx
