#pragma once

#include <string>

#include <nlohmann/json.hpp>
#include <sol/forward.hpp>

namespace bbfx {

/// Valeur Lua vers JSON. Une table aux clés 1..n devient une liste, les autres un objet ;
/// une fonction ou un objet du moteur devient null.
nlohmann::json luaToJson(const sol::object& value);

/// JSON vers valeur Lua. null devient nil.
sol::object jsonToLua(sol::state_view lua, const nlohmann::json& value);

/// Écrit une valeur JSON comme une valeur Lua à mettre dans un fichier de script.
std::string luaLiteral(const nlohmann::json& value, int indent = 0);

} // namespace bbfx
