#include "plugin/PluginSandboxApi.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>

#include <sol/sol.hpp>

#include <OgreImage.h>
#include <OgreMaterial.h>
#include <OgreMaterialManager.h>
#include <OgreParticleSystem.h>
#include <OgreParticleSystemManager.h>
#include <OgreResourceGroupManager.h>
#include <OgreTexture.h>
#include <OgreTextureManager.h>

#include "core/Animator.h"
#include "core/AssetManifest.h"
#include "core/FolderOrder.h"
#include "core/UserPaths.h"
#include "midi/MidiLearnManager.h"
#include "plugin/PluginErrorLog.h"
#include "plugin/PluginManager.h"
#include "plugin/PluginNode.h"
#include "plugin/PluginRegistry.h"
#include "plugin/PluginSandbox.h"
#include "studio/NodeTypeRegistry.h"

namespace fs = std::filesystem;

namespace bbfx {

namespace {

/// Le fichier du plugin nommé par un chemin relatif. Sortir de son dossier est une règle enfreinte, et rend un chemin vide.
/// Un fichier absent n'en est pas une : `needed` le dit au plugin par une erreur Lua, sinon le chemin rendu est vide.
fs::path resolveInsidePlugin(const std::string& rel, const fs::path& pluginDir,
                             const std::string& pluginId, const char* what, bool needed) {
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
    if (!fs::is_regular_file(canon, ec)) {
        if (needed) throw std::runtime_error(std::string(what) + ": file not found: " + rel);
        return {};
    }
    return canon;
}

/// Le manifeste dit ce que le plugin a le droit de faire : il ne l'écrit pas lui-même. Comparé comme fichier : la casse,
/// un point final ou un nom court désignent toujours celui-là.
bool isManifest(const fs::path& target, const fs::path& pluginDir) {
    std::error_code ec;
    return fs::equivalent(target, pluginDir / "manifest.json", ec) && !ec;
}

/// Nom complet d'un fichier de plugin, « auteur.plugin/chemin » : un autre plugin peut avoir un fichier du même nom.
std::string ogreName(const std::string& pluginId, const std::string& rel) {
    return pluginId + "/" + rel;
}

/// Nom sous lequel OGRE connaît un fichier du plugin : son chemin dans le dossier du plugin.
std::string resourceName(const fs::path& canonical, const PluginInfo& info) {
    std::error_code ec;
    const auto folder = fs::weakly_canonical(info.directoryPath, ec);
    return canonical.lexically_relative(folder).generic_string();
}

/// Lit une image du plugin sous son nom complet, dans le groupe commun où tous les nœuds la trouvent. Refaite sur le
/// disque, elle est relue dans la même texture : ce qui la montre suit.
std::string loadPicture(const fs::path& canonical, const PluginInfo& info) {
    static std::map<std::string, fs::file_time_type> sWritten;
    const auto file = resourceName(canonical, info);
    const auto name = ogreName(info.id, file);
    const auto written = fs::last_write_time(canonical);
    auto& textures = Ogre::TextureManager::getSingleton();
    const auto texture = textures.getByName(name, Ogre::RGN_DEFAULT);
    if (texture && sWritten[name] == written) return name;
    const auto type = canonical.extension().string();
    Ogre::Image image;
    image.load(Ogre::ResourceGroupManager::getSingleton().openResource(file, info.resourceGroupName), type.empty() ? type : type.substr(1));
    if (texture) {
        texture->unload();
        texture->loadImage(image);
    } else {
        textures.loadImage(name, Ogre::RGN_DEFAULT, image);
    }
    sWritten[name] = written;
    return name;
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
        type->process = process.as<sol::main_function>();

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

// Tout ce qu'un plugin peut recevoir de `bbfx`, et le droit demandé. Ce qui n'est pas écrit ici n'existe pas
// pour lui : une fonction ajoutée au moteur reste fermée jusqu'à ce qu'on la juge. Les classes du moteur
// (`Animator`, `Engine`, les nœuds…) n'y sont pas : leurs méthodes exécutent du texte et écrivent des fichiers.
const std::map<std::string, PluginPermission>& spacesForPlugins() {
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
    return kGiven;
}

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

    pluginTbl["registerPreset"] = [&lua, info](const std::string& presetId, sol::main_table preset) {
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
        const fs::path canon = resolveInsidePlugin(rel, info.directoryPath, info.id, "loadShader", true);
        if (canon.empty()) return sol::nullopt;
        PluginSandbox::ensureResourceGroup(info);
        return ogreName(info.id, resourceName(canon, info));      // `contentPlace` y retrouve le fichier de ce plugin-ci
    };

    pluginTbl["loadTexture"] = [info](const std::string& rel) -> sol::optional<std::string> {
        const fs::path canon = resolveInsidePlugin(rel, info.directoryPath, info.id, "loadTexture", true);
        if (canon.empty()) return sol::nullopt;
        PluginSandbox::ensureResourceGroup(info);
        try {
            return loadPicture(canon, info);
        } catch (const std::exception& e) {
            throw std::runtime_error("loadTexture: " + rel + ": " + e.what());
        }
    };

    // Le nom de la première matière écrite dans le fichier ; nil s'il n'en contient aucune.
    pluginTbl["loadMaterial"] = [info](const std::string& rel) -> sol::optional<std::string> {
        const fs::path canon = resolveInsidePlugin(rel, info.directoryPath, info.id, "loadMaterial", true);
        if (canon.empty()) return sol::nullopt;
        const auto file = resourceName(canon, info);
        try {
            PluginSandbox::readMaterials(info, file);
        } catch (const std::exception& e) {
            throw std::runtime_error("loadMaterial: " + rel + ": " + e.what());
        }
        for (const auto& [handle, material] : Ogre::MaterialManager::getSingleton().getResourceIterator())
            if (material->getGroup() == info.resourceGroupName && material->getOrigin() == file) return material->getName();
        return sol::nullopt;
    };

    // Le nom du premier modèle de particules du fichier, par ordre alphabétique ; nil s'il n'en contient aucun.
    pluginTbl["loadParticleTemplate"] = [info](const std::string& rel) -> sol::optional<std::string> {
        const fs::path canon = resolveInsidePlugin(rel, info.directoryPath, info.id, "loadParticleTemplate", true);
        if (canon.empty()) return sol::nullopt;
        PluginSandbox::ensureResourceGroup(info);
        const auto file = resourceName(canon, info);
        for (const auto& [name, model] : Ogre::ParticleSystemManager::getSingleton().getTemplateIterator())
            if (model->getResourceGroupName() == info.resourceGroupName && model->getOrigin() == file) return name;
        return sol::nullopt;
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
        const auto given = spacesForPlugins().find(key);
        if (given == spacesForPlugins().end()) continue;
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
            if (!PluginSandbox::canAccess(target, dir) || isManifest(target, dir)) {
                PluginManager::instance().onSandboxViolation(id, what + " denied (outside plugin dir): " + path);
                return sol::nil;
            }
            return write(target.string(), rest);
        };
    };
    confineWriter("frameBuffer", "saveToFile");
    confineWriter("gamepadMapping", "saveFile");

    // Lire une image, une vidéo ou un objet 3D : dans le dossier du plugin d'abord, sinon dans les contenus de
    // BBFx, dans `Documents\\BBFx` ou parmi les fichiers de `bbfx.assets.download`. Une adresse d'Internet demande le droit `network`.
    const auto confineReader = [&](const char* space, const char* name) {
        const sol::object holder = bbfxShadow[space];
        if (holder.get_type() != sol::type::table) return;
        sol::table table = holder;
        const sol::object original = table[name];
        if (original.get_type() != sol::type::function) return;
        table[name] = [read = original.as<sol::protected_function>(), dir = info.directoryPath, online = hasPermission(PluginPermission::NETWORK),
                       what = std::string(space) + "." + name](const std::string& path, sol::variadic_args rest) -> sol::object {
            const fs::path given = path, documents = UserPaths::documentsDir();
            std::error_code ec;
            std::string target = path;
            if (path.find("://") != std::string::npos) {
                if (!path.starts_with("http://") && !path.starts_with("https://")) throw std::runtime_error(what + ": an address starts with http:// or https://");
                if (!online) throw std::runtime_error(what + ": an Internet address needs the \"network\" permission");
            } else if (given.is_relative() && PluginSandbox::canAccess(dir / given, dir) && fs::exists(dir / given, ec)) {
                target = (dir / given).string();
            } else if (given.is_relative() && given.has_parent_path() && !fs::exists(given, ec)
                       && PluginSandbox::canAccess(documents / given, documents) && fs::exists(documents / given, ec)) {
                target = (documents / given).string();
            } else if (given.has_parent_path() || given.has_root_path() || given == "..") {   // un nom seul est celui d'un contenu déjà connu
                const auto inside = [&](const fs::path& folder) { return PluginSandbox::canAccess(given, folder); };
                if (!inside(dir) && !inside(UserPaths::programDir() / "resources") && !inside(documents) && !inside(AssetManifest::getCacheRoot()))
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
            fs::path canon = resolveInsidePlugin(rel, pdir, pid, "fs.readFile", false);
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
            if (!PluginSandbox::canAccess(resolved, pdir) || isManifest(resolved, pdir)) {
                PluginManager::instance().onSandboxViolation(
                    pid, "fs.writeFile denied (outside plugin dir): " + rel);
                return false;
            }
            std::error_code ec;
            fs::create_directories(resolved.parent_path(), ec);
            return UserPaths::writeWhole(resolved, content);
        };
        fsWrap["readLines"] = [pid, pdir, &lua](const std::string& rel) -> sol::table {
            sol::table out = lua.create_table();
            fs::path canon = resolveInsidePlugin(rel, pdir, pid, "fs.readLines", false);
            if (canon.empty()) return out;
            std::ifstream f(canon);
            std::string line;
            int i = 1;
            while (std::getline(f, line)) {
                if (!line.empty() && line.back() == '\r') line.pop_back();
                out[i++] = line;
            }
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
            for (const auto& e : entriesOf(resolved)) out[i++] = e.path().filename().string();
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
            const auto canon = resolveInsidePlugin(path, pdir, pid, "http.sha256File", false);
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
            if (!PluginSandbox::canAccess(resolved, pdir) || isManifest(resolved, pdir)) {
                PluginManager::instance().onSandboxViolation(
                    pid, "http.download denied (outside plugin dir): " + destPath);
                return;
            }
            std::error_code ec;
            fs::create_directories(resolved.parent_path(), ec);
            if (const auto done = origDownload(url, resolved.string(), opts); !done.valid()) throw done.get<sol::error>();
        };
        bbfxShadow["http"] = httpWrap;
    }

    // Une fonction confiée à BBFx part avec ce bac à sable. Ses erreurs vont dans Plugins > Errors, une fois chacune.
    const sol::function hold = lua.load(R"lua(
        local given, report, unlearn = ...
        local pcall, tostring, type, pairs, ipairs = pcall, tostring, type, pairs, ipairs
        local alive, off, kept = true, {}, {}
        local function guard(where, call, before)
            if type(call) ~= 'function' then return call end
            local said
            return function(...)
                if not alive then return end
                if before then before() end
                local ok, why = pcall(call, ...)
                if ok then said = nil return why end
                if tostring(why) ~= said then said = tostring(why) report(where .. ': ' .. said) end
            end
        end
        for _, space in ipairs({ 'tempo', 'osc', 'artnet' }) do
            local from = given[space]
            if from then
                local forget, handles = from.off, {}
                off[space], kept[space] = forget, handles
                from.off = function(handle)
                    if handle ~= nil then handles[handle] = nil end
                    return forget(handle)
                end
            end
        end
        -- `place` : le rang de la fonction parmi les arguments ; `lasting` : elle sert plus d'une fois, sa poignée est gardée.
        local function wrap(space, name, place, lasting)
            local from = given[space]
            local register, where = from and from[name], 'bbfx.' .. space .. '.' .. name
            if not register then return end
            from[name] = function(...)
                local all, handle = { ... }, nil
                local once = kept[space] and not lasting and function() if handle ~= nil then kept[space][handle] = nil end end
                all[place] = guard(where, all[place], once)
                if not kept[space] then return register(all[1], all[2], all[3]) end
                handle = register(all[1], all[2], all[3])
                if handle ~= nil then kept[space][handle] = true end
                return handle
            end
        end
        wrap('tempo', 'onNextBeat', 1) wrap('tempo', 'onNextBar', 1) wrap('tempo', 'onSubdivision', 2, true)
        wrap('osc', 'on', 2, true) wrap('artnet', 'onReceive', 2, true)
        wrap('http', 'get', 2) wrap('http', 'post', 3) wrap('assets', 'download', 3)
        for space, name in pairs({ http = 'download', websocket = 'connect' }) do
            local from = given[space]
            local start, place = from and from[name], space == 'http' and 3 or 2
            if start then
                from[name] = function(...)
                    local all, calls = { ... }, {}
                    for key, value in pairs(all[place] or {}) do calls[key] = guard('bbfx.' .. space .. '.' .. name, value) end
                    all[place] = calls
                    return start(all[1], all[2], all[3])
                end
            end
        end
        local learn, learning = given.midi and given.midi.learn, nil
        if learn then
            given.midi.learn = function(param, call)
                learn(param, guard('bbfx.midi.learn', call, function() learning = nil end))
                learning = param
            end
        end
        return function()
            alive = false
            for space, handles in pairs(kept) do for handle in pairs(handles) do off[space](handle) end end
            if learning then unlearn(learning) end
        end
    )lua", "=plugin_sandbox");
    const sol::protected_function release = hold(bbfxShadow, sol::as_function([id = info.id](const std::string& error) {
        PluginErrorLog::instance().push(id, PluginErrorLog::Severity::Error, error, "callback");
        std::cerr << "[plugin] " << id << ": " << error << std::endl;
    }), sol::as_function([](const std::string& param) {
        // Un apprentissage que l'utilisateur a lancé dans l'interface, lui, continue.
        MidiLearnTarget target;
        target.type = "lua";
        target.portName = param;
        if (MidiLearnManager::instance().isLearning(target)) MidiLearnManager::instance().cancelLearn();
    }));
    if (auto* plugin = PluginManager::instance().getPluginMutable(info.id)) plugin->release = release;

    env["bbfx"] = bbfxShadow;
}

} // namespace bbfx
