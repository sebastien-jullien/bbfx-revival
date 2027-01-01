#pragma once

#include <nlohmann/json.hpp>

namespace bbfx {

/// Le nombre écrit sous ce nom. Absent, ou « null » (un nombre impossible, avant la 3.6.0) : la valeur d'office.
inline float numberIn(const nlohmann::json& j, const char* name, float otherwise) {
    const auto it = j.find(name);
    return it == j.end() || it->is_null() ? otherwise : it->get<float>();
}

} // namespace bbfx
