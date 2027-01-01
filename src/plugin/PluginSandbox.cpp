#include "plugin/PluginSandbox.h"
#include "core/AnyCaseFolder.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <string_view>

#include <OgreMaterial.h>
#include <OgreMaterialManager.h>
#include <OgreResourceGroupManager.h>
#include <iostream>
#include <sol/sol.hpp>

#include "plugin/PluginErrorLog.h"
#include "plugin/PluginManager.h"
#include "plugin/PluginSandboxApi.h"

namespace fs = std::filesystem;

namespace bbfx {

// ── Whitelist of stdlib modules requireable inside a sandbox ────────────────
static const std::array<std::string_view, 5> kAllowedRequires = {
    "math", "string", "table", "coroutine", "utf8"
};

bool PluginSandbox::isRequireAllowed(const std::string& moduleName) {
    return std::any_of(kAllowedRequires.begin(), kAllowedRequires.end(),
                       [&](std::string_view s) { return s == moduleName; });
}

bool PluginSandbox::canAccess(const fs::path& requestedPath, const fs::path& pluginDir) {
    std::error_code ec;
    fs::path reqCanon = fs::weakly_canonical(requestedPath, ec);
    if (ec) return false;
    fs::path dirCanon = fs::weakly_canonical(pluginDir, ec);
    if (ec) return false;

    auto reqIt = reqCanon.begin();
    auto dirIt = dirCanon.begin();
    auto reqEnd = reqCanon.end();
    auto dirEnd = dirCanon.end();
    for (; dirIt != dirEnd; ++dirIt, ++reqIt) {
        if (reqIt == reqEnd || *reqIt != *dirIt) return false;
    }
    return true;
}

sol::table PluginSandbox::privateCopy(sol::state& lua, const sol::table& library) {
    // Une classe du moteur est une table dont la métatable sert à tous : le plugin reçoit un
    // intermédiaire qui la lit sans pouvoir la changer.
    static const char* const kCopy = R"lua(
        local type, next, sub, error = type, next, string.sub, error
        local getmetatable, setmetatable = getmetatable, setmetatable
        local function standIn(class)
            return setmetatable({}, {
                __index = function(_, key)
                    if type(key) == 'string' and sub(key, 1, 2) == '__' then return nil end
                    return class[key]
                end,
                __newindex = function() error('engine classes are read-only for plugins', 2) end,
                __call = function(_, ...) return class(...) end,
                __metatable = false,
            })
        end
        local function copy(source)
            local out = {}
            for key, value in next, source do
                if type(value) ~= 'table' then out[key] = value
                elseif getmetatable(value) ~= nil then out[key] = standIn(value)
                else out[key] = copy(value) end
            end
            return out
        end
        return copy
    )lua";
    const sol::function copy = lua.script(kCopy, "=plugin_sandbox");
    return copy(library);
}

/// Fichiers de matières déjà lus, et leur date.
static std::map<std::string, fs::file_time_type> sReadMaterials;

void PluginSandbox::ensureResourceGroup(const PluginInfo& info) {
    auto* rgm = Ogre::ResourceGroupManager::getSingletonPtr();
    if (!rgm) return;
    const auto& group = info.resourceGroupName;
    const auto folder = info.directoryPath.string();
    try {
        if (!rgm->resourceGroupExists(group)) rgm->createResourceGroup(group, /*inGlobalPool=*/false);
        const auto known = rgm->listResourceLocations(group);
        if (std::find(known->begin(), known->end(), folder) == known->end())
            rgm->addResourceLocation(folder, kResourceFolder, group, /*recursive=*/true);
        if (rgm->isResourceGroupInitialised(group)) return;
        rgm->initialiseResourceGroup(group);
        std::error_code ec;
        for (const auto& entry : fs::recursive_directory_iterator(info.directoryPath, ec))
            if (entry.path().extension() == ".material") sReadMaterials[entry.path().generic_string()] = entry.last_write_time(ec);
    } catch (const std::exception& e) {
        std::cerr << "[PluginSandbox] " << info.id << ": " << e.what() << std::endl;
        PluginErrorLog::instance().push(info.id, PluginErrorLog::Severity::Error, e.what(), "resources");
    }
}

void PluginSandbox::readMaterials(const PluginInfo& info, const std::string& file) {
    ensureResourceGroup(info);
    const fs::path path = fs::path(info.directoryPath) / file;
    const auto written = fs::last_write_time(path);
    auto [known, added] = sReadMaterials.try_emplace(path.generic_string(), written);
    if (!added && known->second == written) return;
    known->second = written;
    // Celles de l'ancienne version laissent leur nom ; un objet qui en porte une la garde jusqu'à la suivante.
    auto& materials = Ogre::MaterialManager::getSingleton();
    std::vector<Ogre::ResourcePtr> former;
    for (const auto& [handle, material] : materials.getResourceIterator())
        if (material->getGroup() == info.resourceGroupName && material->getOrigin() == file) former.push_back(material);
    for (const auto& material : former) materials.remove(material);
    std::ifstream content(path, std::ios::binary);
    std::string text((std::istreambuf_iterator<char>(content)), {});
    Ogre::DataStreamPtr stream(new Ogre::MemoryDataStream(file, text.data(), text.size(), false, true));
    materials.parseScript(stream, info.resourceGroupName);
}

// ── Internal helpers ────────────────────────────────────────────────────────
namespace {

/// Vrai pour du code Lua déjà compilé.
bool isCompiled(const std::string& code) { return !code.empty() && code[0] == LUA_SIGNATURE[0]; }

bool isCompiledFile(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);
    return file.get() == LUA_SIGNATURE[0];
}

void reportViolation(const std::string& pluginId, const std::string& detail) {
    PluginManager::instance().onSandboxViolation(pluginId, detail);
}

// Whitelist a subset of os.* into `osStub`. We don't expose the real os table
// because that would leak os.execute/os.remove/os.getenv/... through the
// metatable.
void installSafeOsStub(sol::state& lua, sol::environment& env) {
    sol::table osStub = env.create_named("os");
    osStub["clock"]    = lua["os"]["clock"];
    osStub["time"]     = lua["os"]["time"];
    osStub["date"]     = lua["os"]["date"];      // format-style only; safe (no sideeffect)
    osStub["difftime"] = lua["os"]["difftime"];
}

// IMPORTANT: the lambdas below capture `env` by VALUE. sol::environment is a
// lightweight handle to a Lua table on the engine-wide state — copying it is
// cheap and preserves the identity of the underlying Lua object, whereas
// capturing by reference would dangle as soon as the sandbox builder returns
// (the local `env` in `PluginSandbox::create` goes out of scope). Same goes
// for `sol::state&` — we use sol::this_state from the call site to access the
// correct lua_State* without relying on a captured reference.

void installRequireGuard(sol::environment& env, const std::string& pluginId) {
    env["require"] = [envCopy = env, pluginId](const std::string& mod) -> sol::object {
        if (!PluginSandbox::isRequireAllowed(mod)) {
            reportViolation(pluginId, "require('" + mod + "') is not allowed");
            return sol::nil;
        }
        return envCopy[mod];   // sa propre copie
    };
}

/// Un morceau de Lua prend pour globales la table qu'on lui donne, comme en Lua, sinon celles du plugin.
void giveGlobals(sol::function& fn, const sol::optional<sol::table>& own, const sol::environment& plugin) {
    if (own) sol::set_environment(sol::environment(own->lua_state(), sol::ref_index(own->registry_index())), fn);
    else sol::set_environment(plugin, fn);
}

void installLoadfileGuard(sol::state& lua, sol::environment& env,
                          const std::string& pluginId,
                          const fs::path& pluginDir) {
    sol::environment envCopy = env;   // handle copy — safe to capture

    env["loadfile"] = [&lua, envCopy, pluginId, pluginDir](
                          sol::this_state ts, const std::string& path,
                          sol::optional<std::string> /*mode : toujours du texte*/, sol::optional<sol::table> own)
                      -> std::tuple<sol::object, sol::object> {
        (void)ts;
        fs::path req(path);
        fs::path resolved = req.is_absolute() ? req : (pluginDir / req);
        if (!PluginSandbox::canAccess(resolved, pluginDir)) {
            reportViolation(pluginId, "loadfile denied (outside plugin dir): " + path);
            return { sol::object(ts, sol::in_place, sol::lua_nil),
                     sol::object(ts, sol::in_place, std::string("access denied: ") + path) };
        }
        if (isCompiledFile(resolved)) reportViolation(pluginId, "loadfile: compiled code is not allowed: " + path);
        auto result = lua.load_file(resolved.string(), sol::load_mode::text);
        if (!result.valid()) {
            sol::error err = result;
            return { sol::object(ts, sol::in_place, sol::lua_nil),
                     sol::object(ts, sol::in_place, std::string(err.what())) };
        }
        sol::function fn = result;
        giveGlobals(fn, own, envCopy);
        return { sol::object(ts, sol::in_place, fn),
                 sol::object(ts, sol::in_place, sol::lua_nil) };
    };

    env["dofile"] = [&lua, envCopy, pluginId, pluginDir](
                        sol::this_state ts, const std::string& path)
                    -> sol::object {
        (void)ts;
        fs::path req(path);
        fs::path resolved = req.is_absolute() ? req : (pluginDir / req);
        if (!PluginSandbox::canAccess(resolved, pluginDir)) {
            reportViolation(pluginId, "dofile denied (outside plugin dir): " + path);
            return sol::object(ts, sol::in_place, sol::lua_nil);
        }
        if (isCompiledFile(resolved)) reportViolation(pluginId, "dofile: compiled code is not allowed: " + path);
        auto result = lua.safe_script_file(resolved.string(), envCopy,
                                           sol::script_pass_on_error, sol::load_mode::text);
        if (!result.valid()) throw result.get<sol::error>();   // comme dofile : l'appelant la reçoit
        return result;
    };
}

void installLoadGuard(sol::state& lua, sol::environment& env,
                      const std::string& pluginId) {
    sol::environment envCopy = env;

    auto loader = [&lua, envCopy, pluginId](
                      sol::this_state ts, const std::string& code, sol::optional<std::string> chunkname,
                      sol::optional<std::string> /*mode : toujours du texte*/, sol::optional<sol::table> own)
                  -> std::tuple<sol::object, sol::object> {
        auto result = lua.load(code,
                               chunkname ? *chunkname : "=[plugin_load]",
                               sol::load_mode::text /* reject bytecode */);
        if (!result.valid()) {
            sol::error err = result;
            // Une faute de frappe n'est pas une attaque : load() la rend, comme en Lua.
            if (isCompiled(code)) reportViolation(pluginId, "load: compiled code is not allowed");
            return { sol::object(ts, sol::in_place, sol::lua_nil),
                     sol::object(ts, sol::in_place, std::string(err.what())) };
        }
        sol::function fn = result;
        giveGlobals(fn, own, envCopy);
        return { sol::object(ts, sol::in_place, fn),
                 sol::object(ts, sol::in_place, sol::lua_nil) };
    };
    env["load"]       = loader;
    env["loadstring"] = loader;
}

} // namespace

sol::environment PluginSandbox::create(sol::state& lua, const PluginInfo& info) {
    sol::environment env(lua, sol::create);

    // ── Core globals a plugin can always touch ───────────────────────────
    env["_VERSION"] = lua["_VERSION"];
    env["assert"]   = lua["assert"];
    env["error"]    = lua["error"];
    env["ipairs"]   = lua["ipairs"];
    env["pairs"]    = lua["pairs"];
    env["next"]     = lua["next"];
    env["pcall"]    = lua["pcall"];
    env["xpcall"]   = lua["xpcall"];
    env["print"]    = lua["print"];
    env["select"]   = lua["select"];
    env["tonumber"] = lua["tonumber"];
    env["tostring"] = lua["tostring"];
    env["type"]     = lua["type"];
    env["unpack"]   = lua["unpack"];
    env["rawequal"] = lua["rawequal"];
    env["rawget"]   = lua["rawget"];
    env["rawset"]   = lua["rawset"];
    env["rawlen"]   = lua["rawlen"];
    env["setmetatable"] = lua["setmetatable"];
    // Celle des chaînes ou d'un objet du moteur est commune à tout le programme.
    env["getmetatable"] = lua.script(
        "local get, type = getmetatable, type\n"
        "return function(value) if type(value) == 'table' then return get(value) end end", "=plugin_sandbox")
        .get<sol::function>();

    // ── Whitelisted stdlib modules ────────────────────────────────────────
    for (const auto name : kAllowedRequires) {
        const std::string module(name);
        if (const sol::object library = lua[module]; library.get_type() == sol::type::table)
            env[module] = privateCopy(lua, library);
    }
    // ("texte"):dump passe par la bibliothèque commune : elle n'y est plus non plus.
    lua["string"]["dump"] = sol::nil;
    env["string"]["dump"] = sol::nil;
    installSafeOsStub(lua, env);

    // io, debug, package remain absent from env (sol::nil on access).

    // ── Restricted dynamic code paths ─────────────────────────────────────
    installRequireGuard (env, info.id);
    installLoadfileGuard(lua, env, info.id, info.directoryPath);
    installLoadGuard    (lua, env, info.id);

    // ── Pre-install bbfx.plugin.* sandbox API ─────────────────────────────
    installSandboxPluginApi(lua, env, info);

    return env;
}

} // namespace bbfx
