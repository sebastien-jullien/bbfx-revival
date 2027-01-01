#include "SceneCode.h"
#include "../bindings/LuaJson.h"
#include "../core/FolderOrder.h"
#include "../core/Language.h"
#include "../core/UserPaths.h"

#include <sol/sol.hpp>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <memory>
#include <stdexcept>

namespace bbfx {

namespace fs = std::filesystem;

namespace {

constexpr std::size_t kMostMemory = 128u * 1024u * 1024u;
constexpr std::chrono::seconds kMostTime{3};
constexpr int kStep = 100000;               // instructions entre deux regards à la montre
constexpr int kDeepest = 24, kMostValues = 200000;      // ce qu'une scène peut décrire

/// `require`, écrit en Lua : c'est lui qui dit les erreurs.
constexpr const char* kRequire = R"(
local part = ...
local kept, error, format, tostring, type = {}, error, string.format, tostring, type
function require(name)
    if kept[name] ~= nil then return kept[name] end
    local run = part(name)
    if type(run) == "string" then error(run, 0) end
    if not run then error(format('require("%s"): a scene can only use "show", and the delivered "scenes.<name>" and "presets.<name>"', tostring(name)), 2) end
    kept[name] = run()
    return kept[name]
end
)";

/// Le Lua à part, ses limites comprises.
struct Room {
    std::size_t used = 0, most = kMostMemory;
    std::chrono::steady_clock::time_point until = std::chrono::steady_clock::now() + kMostTime;
    lua_State* lua = nullptr;

    Room() {
#if LUA_VERSION_NUM >= 505
        lua = lua_newstate(&Room::give, this, 0);       // graine fixe : la même scène à chaque lecture
#else
        lua = lua_newstate(&Room::give, this);
#endif
        if (!lua) throw std::runtime_error("not enough memory");
        *static_cast<Room**>(lua_getextraspace(lua)) = this;
        for (const auto& [name, open] : {std::pair<const char*, lua_CFunction>{LUA_GNAME, luaopen_base}, {LUA_MATHLIBNAME, luaopen_math},
                                         {LUA_STRLIBNAME, luaopen_string}, {LUA_TABLIBNAME, luaopen_table}, {LUA_UTF8LIBNAME, luaopen_utf8}}) {
            luaL_requiref(lua, name, open, 1);
            lua_pop(lua, 1);
        }
        for (const char* name : {"dofile", "loadfile", "load", "collectgarbage", "print", "warn"}) {
            lua_pushnil(lua);
            lua_setglobal(lua, name);
        }
        lua_getglobal(lua, LUA_STRLIBNAME);
        lua_pushnil(lua);
        lua_setfield(lua, -2, "dump");
        lua_pop(lua, 1);
        luaL_loadstring(lua, kRequire);
        lua_pushcfunction(lua, &Room::part);
        lua_call(lua, 1, 0);
        lua_sethook(lua, &Room::watch, LUA_MASKCOUNT, kStep);
    }
    ~Room() {
        if (lua) lua_close(lua);
    }
    Room(const Room&) = delete;
    Room& operator=(const Room&) = delete;

private:
    static void* give(void* self, void* block, std::size_t before, std::size_t wanted) {
        auto& room = *static_cast<Room*>(self);
        if (!block) before = 0;                         // Lua y met alors la sorte de ce qu'il crée
        if (wanted == 0) {
            std::free(block);
            room.used -= before;
            return nullptr;
        }
        if (wanted > before && room.used + (wanted - before) > room.most) return nullptr;
        void* out = std::realloc(block, wanted);
        if (out) room.used += wanted - before;
        return out;
    }
    static void watch(lua_State* lua, lua_Debug*) {
        if (std::chrono::steady_clock::now() < (*static_cast<Room**>(lua_getextraspace(lua)))->until) return;
        lua_sethook(lua, &Room::watch, LUA_MASKCOUNT, 1);           // un pcall ne le retient pas
        luaL_error(lua, "the scene takes too long to write");
    }
    /// Un morceau livré, `show`, `scenes.<nom>` ou `presets.<nom>` : sa fonction, le texte de son erreur, ou rien.
    /// Aucun appel d'ici ne lève d'erreur Lua : elle sauterait par-dessus des objets C++, et le programme s'arrêterait.
    static int part(lua_State* lua) {
        auto& room = **static_cast<Room**>(lua_getextraspace(lua));
        room.find(lua_type(lua, 1) == LUA_TSTRING ? lua_tostring(lua, 1) : "");
        if (room.code.empty()) return 0;
        luaL_loadbufferx(lua, room.code.data(), room.code.size(), room.called.c_str(), "t");
        return 1;
    }
    void find(const std::string& name) {
        code.clear();
        const bool inside = name.starts_with("scenes.") || name.starts_with("presets.");
        const auto key = inside ? name.substr(name.find('.') + 1) : name;
        const bool plain = !key.empty() && std::all_of(key.begin(), key.end(), [](unsigned char c) { return std::isalnum(c) || c == '_'; });
        if (!plain || (!inside && name != "show")) return;
        std::ifstream file("lua/" + (inside ? name.substr(0, name.find('.')) + "/" : std::string()) + key + ".lua", std::ios::binary);
        code.assign(std::istreambuf_iterator<char>(file), {});
        called = "=" + key;
    }
    std::string code, called;
};

/// Une table qui se contient elle-même n'a pas de fin : on s'arrête avant de la recopier.
void measure(lua_State* lua, int depth, int& values) {
    if (++values > kMostValues) throw std::runtime_error(trLater("the scene is too big"));
    if (!lua_istable(lua, -1)) return;
    if (depth > kDeepest || !lua_checkstack(lua, 4)) throw std::runtime_error(trLater("the scene holds tables that contain one another without end"));
    for (lua_pushnil(lua); lua_next(lua, -2) != 0; lua_pop(lua, 1)) measure(lua, depth + 1, values);
}

/// Un nœud, un lien : ce que chacun doit dire.
void check(const nlohmann::json& scene) {
    const auto refuse = [](const std::string& why) { throw std::runtime_error(why); };
    const auto nodes = scene.is_object() ? scene.find("nodes") : scene.end();
    if (!scene.is_object() || nodes == scene.end() || !nodes->is_array() || nodes->empty())
        refuse(trLater("the scene gives no nodes: its code must end with return show:pack(\"Scenes\", { \"words\" })"));
    for (const auto& node : *nodes) {
        if (!node.is_object() || !node.value("name", nlohmann::json()).is_string() || !node.value("type", nlohmann::json()).is_string()) refuse(trLater("a node has no name or no type"));
        if (node.at("name") == "time" && node.at("type") != "RootTimeNode") refuse(trLater("the name \"time\" is kept for the clock: choose another one"));
    }
}

} // namespace

fs::path SceneCode::folder() { return UserPaths::documentsDir("scenes"); }

std::vector<std::string> SceneCode::list() {
    std::vector<std::string> names;
    for (const auto& entry : entriesOf(folder()))
        if (entry.path().extension() == ".lua") names.push_back(entry.path().stem().string());
    return names;
}

nlohmann::json SceneCode::read(const std::string& code, const std::string& name) {
    Room room;
    auto* lua = room.lua;
    const bool ran = luaL_loadbufferx(lua, code.data(), code.size(), ("=" + name).c_str(), "t") == LUA_OK && lua_pcall(lua, 0, 1, 0) == LUA_OK;
    room.most += kMostMemory;               // son code ne tourne plus : lire ce qu'il rend ne doit pas manquer de place
    if (!ran) {
        const char* why = lua_tostring(lua, -1);
        throw std::runtime_error(why ? why : trLater("the code stopped without saying why"));
    }
    int values = 0;
    measure(lua, 0, values);
    auto scene = luaToJson(sol::stack_object(lua, -1));
    check(scene);
    return scene;
}

nlohmann::json SceneCode::readFile(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error(trWith("file not found: {}", path.string()));
    return read({std::istreambuf_iterator<char>(file), {}}, path.stem().string());
}

std::optional<sol::table> SceneCode::open(sol::state& lua, const std::string& file, std::string& error) {
    if (isWritten(file)) {
        try {
            return jsonToLua(lua, readFile(file)).as<sol::table>();
        } catch (const std::exception& e) {
            error = tr(e.what());               // ses propres raisons se traduisent ; celles de Lua restent telles quelles
            return std::nullopt;
        }
    }
    auto result = lua.safe_script_file(file, sol::script_pass_on_error);
    if (result.valid() && result.get_type() == sol::type::table) return result.get<sol::table>();
    error = result.valid() ? tr("the file does not return a table") : result.get<sol::error>().what();
    return std::nullopt;
}

} // namespace bbfx
