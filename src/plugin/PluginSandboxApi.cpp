#include "plugin/PluginSandboxApi.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>

#include <sol/sol.hpp>

#include <OgreMaterialManager.h>
#include <OgreParticleSystemManager.h>
#include <OgreResourceGroupManager.h>
#include <OgreTextureManager.h>

#include "core/Animator.h"
#include "core/UserPaths.h"
#include "plugin/PluginManager.h"
#include "plugin/PluginNode.h"
#include "plugin/PluginRegistry.h"
#include "plugin/PluginSandbox.h"
#include "studio/NodeTypeRegistry.h"

namespace fs = std::filesystem;

namespace bbfx {

namespace {

// Resolve a user-supplied relative path (from Lua) against the plugin dir, and
// refuse anything that escapes it. Returns the canonical absolute path on
// success, or an empty path on failure (caller reports the violation).
fs::path resolveInsidePlugin(const std::string& rel, const fs::path& pluginDir,
                             const std::string& pluginId, const char* what) {
    if (rel.empty()) {
        PluginManager::instance().onSandboxViolation(
            pluginId, std::string(what) + ": empty path");
        return {};
    }
    fs::path p(rel);
    fs::path resolved = p.is_absolute() ? p : (pluginDir / p);
    if (!PluginSandbox::canAccess(resolved, pluginDir)) {
        PluginManager::instance().onSandboxViolation(
            pluginId, std::string(what) + " denied (outside plugin dir): " + rel);
        return {};
    }
    std::error_code ec;
    fs::path canon = fs::weakly_canonical(resolved, ec);
    if (ec) {
        PluginManager::instance().onSandboxViolation(
            pluginId, std::string(what) + ": cannot canonicalize " + rel);
        return {};
    }
    if (!fs::exists(canon, ec) || !fs::is_regular_file(canon, ec)) {
        PluginManager::instance().onSandboxViolation(
            pluginId, std::string(what) + ": file not found - " + rel);
        return {};
    }
    return canon;
}

// Build an OGRE resource name from a plugin-relative path.
// Format: "<pluginId>/<relPath>" — stable across sessions, unique per file.
std::string ogreName(const std::string& pluginId, const std::string& rel) {
    return pluginId + "/" + rel;
}

/// Nom sous lequel OGRE connaît un fichier du plugin : son chemin dans le dossier du plugin.
std::string resourceName(const fs::path& canonical, const PluginInfo& info) {
    std::error_code ec;
    const auto folder = fs::weakly_canonical(info.directoryPath, ec);
    return canonical.lexically_relative(folder).generic_string();
}

// --- registerNodeType implementation ---------------------------------------
//
// The plugin declares a spec table:
//   {
//     inputs  = { "a", "b", ... },
//     outputs = { "out", ... },
//     process = function(self, ports, state) ... end,
//     params   = { a = { default = 1, min = 0, max = 10 } },   -- optional
//     category = "Custom",
//     color   = {r, g, b, a},   -- optional
//   }
//
// We synthesize a NodeTypeRegistry entry whose factory produces a
// PluginNode wired to `process`. The full id is `<pluginId>.<typeId>`
// so plugin-provided node types never clash with builtins.
void registerNodeTypeImpl(sol::state& lua, const PluginInfo& info,
                          const std::string& typeId, sol::table spec) {
    std::string fullId = info.id + "." + typeId;

    if (NodeTypeRegistry::instance().getType(fullId) != nullptr) {
        PluginManager::instance().onSandboxViolation(
            info.id, "registerNodeType: type already registered - " + fullId);
        return;
    }

    std::vector<std::string> inputs, outputs;
    sol::optional<sol::table> inTbl  = spec["inputs"];
    sol::optional<sol::table> outTbl = spec["outputs"];
    if (inTbl) {
        for (auto& kv : *inTbl) {
            if (kv.second.is<std::string>()) inputs.push_back(kv.second.as<std::string>());
        }
    }
    if (outTbl) {
        for (auto& kv : *outTbl) {
            if (kv.second.is<std::string>()) outputs.push_back(kv.second.as<std::string>());
        }
    }

    const auto type = PluginNode::type(fullId);
    type->pluginId = info.id;
    type->lua = lua.lua_state();
    type->inputs = inputs;
    type->outputs = outputs;
    type->settings.clear();
    if (const sol::object params = spec["params"]; params.get_type() == sol::type::table)
        for (const auto& [key, value] : params.as<sol::table>()) {
            if (key.get_type() != sol::type::string || value.get_type() != sol::type::table) continue;
            const sol::table range = value;
            PluginNodeType::Setting setting;
            setting.min = range.get_or("min", 0.0f);
            setting.max = range.get_or("max", std::max(1.0f, setting.min));
            setting.fallback = range.get_or("default", setting.min);
            type->settings[key.as<std::string>()] = setting;
        }
    type->process = {};
    if (const sol::object process = spec["process"]; process.get_type() == sol::type::function)
        type->process = process.as<sol::function>();

    std::string category = "Community/" + info.manifest.name;
    sol::optional<std::string> catOpt = spec["category"];
    if (catOpt) category = "Community/" + *catOpt;

    ImVec4 color(0.5f, 0.4f, 0.9f, 1.0f); // default lilac for plugin types
    sol::optional<sol::table> colorTbl = spec["color"];
    if (colorTbl) {
        color.x = (*colorTbl)[1].get_or(color.x);
        color.y = (*colorTbl)[2].get_or(color.y);
        color.z = (*colorTbl)[3].get_or(color.z);
        color.w = (*colorTbl)[4].get_or(color.w);
    }

    NodeTypeInfo ti;
    ti.typeName = fullId;
    ti.category = category;
    ti.color    = color;
    ti.factory  = [type](const std::string& name, sol::state&) -> AnimationNode* {
        auto* node = new PluginNode(name, type);
        if (auto* animator = Animator::instance()) {
            for (auto& [pname, port] : node->getInputs())  animator->add(port);
            for (auto& [pname, port] : node->getOutputs()) animator->add(port);
            node->setListener(animator);
            animator->registerNode(node);
        }
        return node;
    };

    NodeTypeRegistry::instance().registerTypeFromPlugin(info.id, ti);
    PluginNode::start(*type);   // ceux qui attendaient dans la scène repartent

    auto* mut = PluginManager::instance().getPluginMutable(info.id);
    if (mut) mut->registeredNodeTypes.push_back(fullId);

    std::cout << "[plugin] " << info.id << " registered node type '" << fullId
              << "' (" << inputs.size() << " inputs, " << outputs.size()
              << " outputs)" << std::endl;
}

} // anonymous namespace

void installSandboxPluginApi(sol::state& lua, sol::environment& env,
                             const PluginInfo& info) {
    PluginNode::bind(lua);
    // `bbfx` is itself a table inside the sandbox; start from the global one
    // (which already has the user-facing `bbfx.*` bindings) but shadow the
    // `plugin` sub-table with the authoring API so registerNodeType etc. live
    // only inside the sandbox.
    sol::table bbfxTbl = lua["bbfx"];
    env["bbfx"] = bbfxTbl;

    sol::table pluginTbl = lua.create_table();

    // Copy the user-facing introspection calls (list/info/...) so plugins can
    // discover their siblings without duplicate bindings.
    pluginTbl["list"]                = bbfxTbl["plugin"]["list"];
    pluginTbl["info"]                = bbfxTbl["plugin"]["info"];
    pluginTbl["currentBBFxVersion"]  = bbfxTbl["plugin"]["currentBBFxVersion"];

    // --- authoring ---------------------------------------------------------
    const std::string pluginId        = info.id;
    const fs::path    pluginDir       = info.directoryPath;
    const std::string pluginVersion   = info.manifest.version;
    const std::string resourceGroup   = info.resourceGroupName;

    pluginTbl["getId"]             = [pluginId]()        -> std::string { return pluginId; };
    pluginTbl["getVersion"]        = [pluginVersion]()   -> std::string { return pluginVersion; };
    pluginTbl["getDir"]            = [pluginDir]()       -> std::string { return pluginDir.string(); };
    pluginTbl["getResourceGroup"]  = [resourceGroup]()   -> std::string { return resourceGroup; };

    pluginTbl["registerNodeType"] = [&lua, info](const std::string& typeId, sol::table spec) {
        registerNodeTypeImpl(lua, info, typeId, std::move(spec));
    };

    pluginTbl["registerPreset"] = [&lua, info](const std::string& presetId, sol::table preset) {
        std::string fullId = info.id + "." + presetId;
        PluginRegistry::instance().trackPreset(info.id, fullId);
        if (auto* mut = PluginManager::instance().getPluginMutable(info.id)) {
            mut->registeredPresets.push_back(fullId);
            mut->presets[fullId] = preset;   // lu par PresetLoader
        }
        std::cout << "[plugin] " << info.id << " registered preset '" << fullId << "'"
                  << std::endl;
        return preset;  // returned verbatim so the plugin can keep a reference
    };

    pluginTbl["loadShader"] = [info](const std::string& rel) -> sol::optional<std::string> {
        fs::path canon = resolveInsidePlugin(rel, info.directoryPath, info.id, "loadShader");
        if (canon.empty()) return sol::nullopt;
        PluginSandbox::ensureResourceGroup(info);
        // Shaders are loaded lazily by OGRE when a material references them;
        // we merely register the file as part of the group via the resource
        // location already added. Return the filename so the plugin can
        // reference it inside a material script or ShaderFxNode.
        return resourceName(canon, info);
    };

    pluginTbl["loadTexture"] = [info](const std::string& rel) -> sol::optional<std::string> {
        fs::path canon = resolveInsidePlugin(rel, info.directoryPath, info.id, "loadTexture");
        if (canon.empty()) return sol::nullopt;
        PluginSandbox::ensureResourceGroup(info);
        std::string name = ogreName(info.id, rel);
        try {
            auto& tm = Ogre::TextureManager::getSingleton();
            if (tm.getByName(name, info.resourceGroupName).get() == nullptr) {
                tm.load(resourceName(canon, info), info.resourceGroupName);
            }
        } catch (const std::exception& e) {
            PluginManager::instance().onSandboxViolation(
                info.id, std::string("loadTexture failed: ") + e.what());
            return sol::nullopt;
        }
        return resourceName(canon, info);
    };

    pluginTbl["loadMaterial"] = [info](const std::string& rel) -> sol::optional<std::string> {
        fs::path canon = resolveInsidePlugin(rel, info.directoryPath, info.id, "loadMaterial");
        if (canon.empty()) return sol::nullopt;
        try {
            PluginSandbox::readMaterials(info, resourceName(canon, info));
        } catch (const std::exception& e) {
            PluginManager::instance().onSandboxViolation(
                info.id, std::string("loadMaterial failed: ") + e.what());
            return sol::nullopt;
        }
        return resourceName(canon, info);
    };

    pluginTbl["loadParticleTemplate"] = [info](const std::string& rel) -> sol::optional<std::string> {
        fs::path canon = resolveInsidePlugin(rel, info.directoryPath, info.id, "loadParticleTemplate");
        if (canon.empty()) return sol::nullopt;
        PluginSandbox::ensureResourceGroup(info);
        return resourceName(canon, info);
    };

    // Tout ce qu'un plugin peut recevoir de `bbfx`, et le droit demandé. Ce qui n'est pas écrit ici n'existe pas
    // pour lui : une fonction ajoutée au moteur reste fermée jusqu'à ce qu'on la juge. Les classes du moteur
    // (`Animator`, `Engine`, les nœuds…) n'y sont pas : leurs méthodes exécutent du texte et écrivent des fichiers.
    static const std::map<std::string, PluginPermission> kGiven = {
        // Sans droit : calculer, dessiner, suivre le tempo. `UNKNOWN` veut dire « rien à demander ».
        {"compositor", PluginPermission::UNKNOWN},  {"easing", PluginPermission::UNKNOWN},
        {"fractals", PluginPermission::UNKNOWN},    {"frameBuffer", PluginPermission::UNKNOWN},
        {"geometry", PluginPermission::UNKNOWN},    {"images", PluginPermission::UNKNOWN},
        {"json", PluginPermission::UNKNOWN},        {"lsystem", PluginPermission::UNKNOWN},
        {"media", PluginPermission::UNKNOWN},       {"noise", PluginPermission::UNKNOWN},
        {"renderTexture", PluginPermission::UNKNOWN}, {"sdf", PluginPermission::UNKNOWN},
        {"sequences", PluginPermission::UNKNOWN},   {"tempo", PluginPermission::UNKNOWN},
        {"texturedMaterial", PluginPermission::UNKNOWN}, {"timeline", PluginPermission::UNKNOWN},
        {"version", PluginPermission::UNKNOWN},
        // Avec un droit
        {"midi", PluginPermission::MIDI},           {"osc", PluginPermission::OSC},
        {"artnet", PluginPermission::ARTNET},       {"textureShare", PluginPermission::TEXTURE_SHARE},
        {"gamepad", PluginPermission::GAMEPAD},     {"joystick", PluginPermission::GAMEPAD},
        {"gamepadMapping", PluginPermission::GAMEPAD}, {"http", PluginPermission::NETWORK},
        {"websocket", PluginPermission::NETWORK},   {"assets", PluginPermission::NETWORK},
        {"audio", PluginPermission::AUDIO},         {"music", PluginPermission::AUDIO},
        {"fs", PluginPermission::FS},               {"ui", PluginPermission::UI},
        {"scene", PluginPermission::SCENE},         {"output", PluginPermission::SCENE},
        {"score", PluginPermission::SCENE},         {"models", PluginPermission::MODELS},
    };
    auto hasPermission = [&info](PluginPermission p) -> bool {
        for (auto have : info.manifest.permissions) {
            if (have == p) return true;
        }
        return false;
    };

    // Stash the sandbox-specific plugin table under `bbfx.plugin` in the env.
    // We deliberately do NOT mutate the global `bbfx.plugin` table — the
    // authoring API must only be visible inside the sandbox.
    sol::table allowed = lua.create_table();
    for (const auto& [k, v] : bbfxTbl) {
        if (k.get_type() != sol::type::string) continue;
        const std::string key = k.as<std::string>();
        const auto given = kGiven.find(key);
        if (given == kGiven.end()) continue;
        // Sans le droit, le plugin lit nil et peut s'en passer.
        if (given->second != PluginPermission::UNKNOWN && !hasPermission(given->second)) continue;
        allowed[key] = v;
    }
    // Des copies : un plugin ne remplace pas une fonction du moteur pour les autres.
    sol::table bbfxShadow = PluginSandbox::privateCopy(lua, allowed);
    bbfxShadow["plugin"] = pluginTbl;

    // Panneaux et widgets portent le nom du plugin, pour partir avec lui. L'inscription se fait
    // au nom du « plugin courant », que seul ce relais peut choisir.
    if (hasPermission(PluginPermission::UI) && bbfxTbl["ui"].get_type() == sol::type::table) {
        const sol::function own = lua.load(R"lua(
            local ui, original, id = ...
            local pcall, error, select = pcall, error, select
            for _, name in ipairs({ 'registerPanel', 'unregisterPanel', 'registerInspectorWidget' }) do
                local register, enter, leave = original[name], original._setCurrentPluginId, original._clearCurrentPluginId
                ui[name] = register and function(...)
                    enter(id)
                    local ok, why = pcall(register, ...)
                    leave()
                    if not ok then error(why, 2) end
                end
            end
            ui._setCurrentPluginId, ui._clearCurrentPluginId, ui._unregisterAllForPlugin = nil, nil, nil
        )lua", "=plugin_sandbox");
        own(bbfxShadow["ui"], bbfxTbl["ui"], info.id);
    }

    // Écrire un fichier demande la permission `fs`, et reste dans le dossier du plugin.
    const auto confineWriter = [&](const char* space, const char* name) {
        const sol::object holder = bbfxShadow[space];
        if (holder.get_type() != sol::type::table) return;
        sol::table table = holder;
        const sol::object original = table[name];
        table[name] = sol::nil;
        if (!hasPermission(PluginPermission::FS) || original.get_type() != sol::type::function) return;
        table[name] = [write = original.as<sol::function>(), id = info.id, dir = info.directoryPath,
                       what = std::string(space) + "." + name](const std::string& path, sol::variadic_args rest) -> sol::object {
            const fs::path target = fs::path(path).is_absolute() ? fs::path(path) : dir / path;
            if (!PluginSandbox::canAccess(target, dir)) {
                PluginManager::instance().onSandboxViolation(id, what + " denied (outside plugin dir): " + path);
                return sol::nil;
            }
            return write(target.string(), rest);
        };
    };
    confineWriter("frameBuffer", "saveToFile");
    confineWriter("gamepadMapping", "saveFile");

    // Lire une image, une vidéo ou un objet 3D : dans le dossier du plugin d'abord, sinon dans les contenus de
    // BBFx ou dans `Documents\\BBFx`. Une adresse d'Internet demande le droit `network`.
    const auto confineReader = [&](const char* space, const char* name) {
        const sol::object holder = bbfxShadow[space];
        if (holder.get_type() != sol::type::table) return;
        sol::table table = holder;
        const sol::object original = table[name];
        if (original.get_type() != sol::type::function) return;
        table[name] = [read = original.as<sol::protected_function>(), dir = info.directoryPath, online = hasPermission(PluginPermission::NETWORK),
                       what = std::string(space) + "." + name](const std::string& path, sol::variadic_args rest) -> sol::object {
            const fs::path given = path;
            std::error_code ec;
            std::string target = path;
            if (path.find("://") != std::string::npos) {
                if (!online) throw std::runtime_error(what + ": an Internet address needs the \"network\" permission");
            } else if (given.is_relative() && fs::exists(dir / given, ec)) {
                target = (dir / given).string();
            } else if (given.has_parent_path() || given.has_root_name()) {   // un nom seul est celui d'un contenu déjà connu
                const auto inside = [&](const fs::path& folder) { return PluginSandbox::canAccess(given, folder); };
                if (!inside(dir) && !inside(UserPaths::programDir() / "resources") && !inside(UserPaths::documentsDir()))
                    throw std::runtime_error(what + ": \"" + path + "\" is not in the plugin, in the contents of BBFx or in Documents\\BBFx");
            }
            const auto result = read(target, rest);
            if (!result.valid()) throw result.get<sol::error>();
            return result.return_count() > 0 ? result.get<sol::object>() : sol::object(sol::nil);
        };
    };
    confineReader("images", "load");
    confineReader("media", "openVideo");
    confineReader("sequences", "loadGif");
    confineReader("sequences", "loadSequence");
    confineReader("models", "import");
    confineReader("music", "load");
    confineReader("gamepadMapping", "loadFile");
    confineReader("assets", "load_pack");
    confineReader("assets", "compute_sha256");

    // ── v3.5 Lot O — sandbox-scoped bbfx.fs + bbfx.http.download ─────────
    // When the plugin has the `fs` permission, replace bbfx.fs with a
    // plugin-dir-confined wrapper. All paths are canonicalized and checked
    // against info.directoryPath; anything escaping = sandbox violation.
    if (hasPermission(PluginPermission::FS)) {
        sol::table fsWrap = lua.create_table();
        const std::string pid = info.id;
        const fs::path    pdir = info.directoryPath;

        fsWrap["readFile"] = [pid, pdir, &lua](const std::string& rel) -> sol::object {
            fs::path canon = resolveInsidePlugin(rel, pdir, pid, "fs.readFile");
            if (canon.empty()) return sol::make_object(lua, sol::nil);
            std::ifstream f(canon, std::ios::binary);
            if (!f) return sol::make_object(lua, sol::nil);
            std::string body((std::istreambuf_iterator<char>(f)), {});
            return sol::make_object(lua, body);
        };
        fsWrap["writeFile"] = [pid, pdir](const std::string& rel,
                                             const std::string& content) -> bool {
            // writeFile can create new files — skip the strict exists check
            // that resolveInsidePlugin enforces. Just ensure path stays
            // under the plugin directory.
            if (rel.empty()) {
                PluginManager::instance().onSandboxViolation(pid, "fs.writeFile: empty path");
                return false;
            }
            fs::path p(rel);
            fs::path resolved = p.is_absolute() ? p : (pdir / p);
            if (!PluginSandbox::canAccess(resolved, pdir)) {
                PluginManager::instance().onSandboxViolation(
                    pid, "fs.writeFile denied (outside plugin dir): " + rel);
                return false;
            }
            std::error_code ec;
            fs::create_directories(resolved.parent_path(), ec);
            std::ofstream f(resolved, std::ios::binary);
            if (!f) return false;
            f.write(content.data(), static_cast<std::streamsize>(content.size()));
            return static_cast<bool>(f);
        };
        fsWrap["readLines"] = [pid, pdir, &lua](const std::string& rel) -> sol::table {
            sol::table out = lua.create_table();
            fs::path canon = resolveInsidePlugin(rel, pdir, pid, "fs.readLines");
            if (canon.empty()) return out;
            std::ifstream f(canon);
            std::string line;
            int i = 1;
            while (std::getline(f, line)) out[i++] = line;
            return out;
        };
        fsWrap["exists"] = [pid, pdir](const std::string& rel) -> bool {
            if (rel.empty()) return false;
            fs::path p(rel);
            fs::path resolved = p.is_absolute() ? p : (pdir / p);
            if (!PluginSandbox::canAccess(resolved, pdir)) return false;
            std::error_code ec;
            return fs::exists(resolved, ec);
        };
        fsWrap["listDir"] = [pid, pdir, &lua](const std::string& rel) -> sol::table {
            sol::table out = lua.create_table();
            if (rel.empty()) return out;
            fs::path p(rel);
            fs::path resolved = p.is_absolute() ? p : (pdir / p);
            if (!PluginSandbox::canAccess(resolved, pdir)) {
                PluginManager::instance().onSandboxViolation(
                    pid, "fs.listDir denied (outside plugin dir): " + rel);
                return out;
            }
            std::error_code ec;
            if (!fs::is_directory(resolved, ec)) return out;
            int i = 1;
            for (auto& e : fs::directory_iterator(resolved, ec)) {
                out[i++] = e.path().filename().string();
            }
            return out;
        };
        bbfxShadow["fs"] = fsWrap;
    }

    // bbfx.http.download — when accessible (plugin has `network`), force
    // destPath under the plugin directory. We wrap the one call that
    // writes to disk; get/getSync/post stay as-is since they only hit
    // the network.
    if (hasPermission(PluginPermission::NETWORK)) {
        sol::table httpOrig = bbfxTbl["http"];
        sol::table httpWrap = lua.create_table();
        httpWrap["get"]        = httpOrig["get"];
        httpWrap["getSync"]    = httpOrig["getSync"];
        httpWrap["post"]       = httpOrig["post"];
        httpWrap["sha256File"] = [hash = httpOrig.get<sol::function>("sha256File"), pdir = info.directoryPath,
                                  pid = info.id](const std::string& path) -> std::string {
            const auto canon = resolveInsidePlugin(path, pdir, pid, "http.sha256File");
            return canon.empty() ? std::string() : hash(canon.string()).get<std::string>();
        };
        httpWrap["pump"]       = httpOrig["pump"];
        httpWrap["waitIdle"]   = httpOrig["waitIdle"];
        const std::string pid = info.id;
        const fs::path    pdir = info.directoryPath;
        sol::function origDownload = httpOrig["download"];
        httpWrap["download"] = [pid, pdir, origDownload](
                                    const std::string& url,
                                    const std::string& destPath,
                                    sol::table opts) mutable {
            if (destPath.empty()) {
                PluginManager::instance().onSandboxViolation(
                    pid, "http.download: empty destPath");
                return;
            }
            fs::path p(destPath);
            fs::path resolved = p.is_absolute() ? p : (pdir / p);
            if (!PluginSandbox::canAccess(resolved, pdir)) {
                PluginManager::instance().onSandboxViolation(
                    pid, "http.download denied (outside plugin dir): " + destPath);
                return;
            }
            std::error_code ec;
            fs::create_directories(resolved.parent_path(), ec);
            origDownload(url, resolved.string(), opts);
        };
        bbfxShadow["http"] = httpWrap;
    }

    env["bbfx"] = bbfxShadow;
}

} // namespace bbfx
