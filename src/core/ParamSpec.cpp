#include "ParamSpec.h"

#include <nlohmann/json.hpp>
#include <algorithm>

namespace bbfx {

void ParamSpec::addParam(const ParamDef& def) {
    mParams.push_back(def);
}

ParamDef* ParamSpec::getParam(const std::string& name) {
    for (auto& p : mParams) {
        if (p.name == name) return &p;
    }
    return nullptr;
}

const ParamDef* ParamSpec::getParam(const std::string& name) const {
    for (auto& p : mParams) {
        if (p.name == name) return &p;
    }
    return nullptr;
}

nlohmann::json ParamSpec::toJson() const {
    nlohmann::json j = nlohmann::json::object();
    for (auto& p : mParams) {
        // Un miroir en lecture seule dit l'état du moment : jamais relu, il n'a rien à faire dans un projet.
        if (p.readOnly && !p.creationOnly) continue;
        switch (p.type) {
            case ParamType::FLOAT:
                j[p.name] = p.floatVal;
                break;
            case ParamType::INT:
                j[p.name] = p.intVal;
                break;
            case ParamType::BOOL:
                j[p.name] = p.boolVal;
                break;
            case ParamType::STRING:
            case ParamType::ENUM:
            case ParamType::MESH:
            case ParamType::TEXTURE:
            case ParamType::MATERIAL:
            case ParamType::SHADER:
            case ParamType::PARTICLE:
            case ParamType::COMPOSITOR:
                j[p.name] = p.stringVal;
                break;
            case ParamType::COLOR:
                j[p.name] = {p.colorVal[0], p.colorVal[1], p.colorVal[2], p.colorVal[3]};
                break;
            case ParamType::VEC3:
                j[p.name] = {p.vec3Val[0], p.vec3Val[1], p.vec3Val[2]};
                break;
        }
    }
    return j;
}

/// Lit au plus `count` composantes. Un tableau de moins de trois nombres est ignoré.
static void readComponents(const nlohmann::json& v, float* out, std::size_t count) {
    if (!v.is_array() || v.size() < 3) return;
    for (std::size_t i = 0; i < std::min(count, v.size()); ++i)
        if (v[i].is_number()) out[i] = v[i].get<float>();
}

void ParamSpec::fromJson(const nlohmann::json& j) {
    if (!j.is_object()) return;
    for (auto& p : mParams) {
        // Un miroir en lecture seule décrit le nœud vivant : une valeur enregistrée est périmée.
        if (p.readOnly || !j.contains(p.name)) continue;
        p.given = true;
        const auto& v = j[p.name];
        switch (p.type) {
            case ParamType::FLOAT:
                if (v.is_number()) p.floatVal = v.get<float>();
                break;
            case ParamType::INT:
                if (v.is_number()) p.intVal = v.get<int>();
                break;
            case ParamType::BOOL:
                if (v.is_boolean()) p.boolVal = v.get<bool>();
                break;
            case ParamType::ENUM:
                if (v.is_string()) {
                    p.stringVal = v.get<std::string>();
                    const auto it = std::find(p.choices.begin(), p.choices.end(), p.stringVal);
                    if (it != p.choices.end()) p.intVal = static_cast<int>(it - p.choices.begin());
                }
                break;
            case ParamType::STRING:
            case ParamType::MESH:
            case ParamType::TEXTURE:
            case ParamType::MATERIAL:
            case ParamType::SHADER:
            case ParamType::PARTICLE:
            case ParamType::COMPOSITOR:
                if (v.is_string()) p.stringVal = v.get<std::string>();
                break;
            case ParamType::COLOR:
                readComponents(v, p.colorVal, 4);
                break;
            case ParamType::VEC3:
                readComponents(v, p.vec3Val, 3);
                break;
        }
    }
}

} // namespace bbfx
