#include "LuaJson.h"

#include <cctype>
#include <cstdint>
#include <limits>
#include <stdexcept>

#include <sol/sol.hpp>

namespace bbfx {

using json = nlohmann::json;

namespace {

// is<int64_t>() accepte aussi 3.14 : seul Lua sait si le nombre est entier.
bool isInteger(const sol::object& value) {
    value.push();
    const bool yes = lua_isinteger(value.lua_state(), -1) != 0;
    lua_pop(value.lua_state(), 1);
    return yes;
}

bool isIdentifier(const std::string& text) {
    static const char* const reserved[] = {"and", "break", "do", "else", "elseif", "end", "false", "for", "function",
        "global", "goto", "if", "in", "local", "nil", "not", "or", "repeat", "return", "then", "true", "until", "while"};
    if (text.empty() || std::isdigit(static_cast<unsigned char>(text[0]))) return false;
    for (const char c : text)
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_') return false;
    for (const char* word : reserved)
        if (text == word) return false;
    return true;
}

std::string quoted(const std::string& text) {
    static const char digits[] = "0123456789";
    std::string out = "\"";
    for (const char c : text) {
        const auto code = static_cast<unsigned char>(c);
        if (c == '"' || c == '\\') { out += '\\'; out += c; }
        else if (c == '\n') out += "\\n";
        else if (code < 0x20 || code == 0x7f) {
            out += '\\';
            out += digits[code / 100]; out += digits[code / 10 % 10]; out += digits[code % 10];
        } else out += c;
    }
    return out + "\"";
}

/// Un projet entier a une dizaine d'étages ; sans limite, un texte ou une table sans fin arrêterait le programme.
void notTooDeep(int depth) {
    if (depth > 100) throw std::runtime_error("this table contains itself, or is nested too deeply");
}

} // namespace

json luaToJson(const sol::object& value, int depth) {
    switch (value.get_type()) {
        case sol::type::boolean: return value.as<bool>();
        case sol::type::string:  return value.as<std::string>();
        case sol::type::number:
            if (isInteger(value)) return value.as<int64_t>();
            return value.as<double>();
        case sol::type::table:   break;
        default:                 return nullptr;
    }
    notTooDeep(depth);
    const sol::table table = value.as<sol::table>();
    size_t count = 0;
    bool list = true;
    for (const auto& [key, item] : table) {
        ++count;
        if (key.get_type() != sol::type::number || !isInteger(key)) { list = false; break; }
    }
    if (list && count == table.size()) {
        json out = json::array();
        for (size_t i = 1; i <= count; ++i) out.push_back(luaToJson(table[i], depth + 1));
        return out;
    }
    json out = json::object();
    for (const auto& [key, item] : table) {
        if (key.get_type() == sol::type::string) out[key.as<std::string>()] = luaToJson(item, depth + 1);
        else if (key.get_type() == sol::type::number && isInteger(key)) out[std::to_string(key.as<int64_t>())] = luaToJson(item, depth + 1);
    }
    return out;
}

sol::object jsonToLua(sol::state_view lua, const json& value, int depth) {
    if (value.is_boolean())        return sol::make_object(lua, value.get<bool>());
    // Au-delà de ce qu'un entier de Lua peut tenir : un nombre à virgule, plutôt qu'un nombre négatif.
    if (value.is_number_unsigned() && value.get<std::uint64_t>() > static_cast<std::uint64_t>((std::numeric_limits<std::int64_t>::max)()))
        return sol::make_object(lua, value.get<double>());
    if (value.is_number_integer()) return sol::make_object(lua, value.get<int64_t>());
    if (value.is_number())         return sol::make_object(lua, value.get<double>());
    if (value.is_string())         return sol::make_object(lua, value.get<std::string>());
    if (!value.is_structured())    return sol::make_object(lua, sol::lua_nil);
    notTooDeep(depth);
    sol::table table = lua.create_table();
    if (value.is_array())
        for (size_t i = 0; i < value.size(); ++i) table[i + 1] = jsonToLua(lua, value[i], depth + 1);
    else
        for (const auto& [key, item] : value.items()) table[key] = jsonToLua(lua, item, depth + 1);
    return table;
}

std::string luaLiteral(const json& value, int indent) {
    if (value.is_null()) return "nil";
    if (value.is_string()) return quoted(value.get<std::string>());
    if (!value.is_structured()) return value.dump();
    if (value.empty()) return "{}";
    // Une petite table tient sur une ligne.
    bool flat = value.size() <= 4;
    for (const auto& item : value) flat = flat && !item.is_structured();
    const std::string pad = flat ? " " : "\n" + std::string(indent + 4, ' ');
    std::string out = "{";
    bool first = true;
    const auto add = [&](const std::string& text) {
        out += (first ? "" : ",") + pad + text;
        first = false;
    };
    if (value.is_array())
        for (const auto& item : value) add(luaLiteral(item, indent + 4));
    else
        for (const auto& [key, item] : value.items())
            add((isIdentifier(key) ? key : "[" + quoted(key) + "]") + " = " + luaLiteral(item, indent + 4));
    return out + (flat ? " }" : "\n" + std::string(indent, ' ') + "}");
}

} // namespace bbfx
