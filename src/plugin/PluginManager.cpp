#include "plugin/PluginManager.h"
#include "../core/Language.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <utility>

#include <sol/sol.hpp>

#include <OgreResourceGroupManager.h>
#include <OgreIteratorWrapper.h>
#include <OgreParticleSystemManager.h>
#include <OgreTextureManager.h>

#include "plugin/InspectorWidgetRegistry.h"
#include "plugin/PluginErrorLog.h"
#include "plugin/PluginHotReloader.h"
#include "plugin/PluginNode.h"
#include "plugin/PluginRegistry.h"
#include "plugin/PluginSandbox.h"
#include "plugin/PluginValidator.h"
#include "core/FolderOrder.h"
#include "core/UserPaths.h"
#include "network/HttpClient.h"
#include "network/ZipExtractor.h"
#include "studio/NodeTypeRegistry.h"
#include "studio/ResourceEnumerator.h"
#include "studio/SettingsManager.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace fs = std::filesystem;

namespace bbfx {

const char* toString(PluginState s) {
    switch (s) {
        case PluginState::DISCOVERED: return trLater("DISCOVERED");
        case PluginState::VALIDATED:  return trLater("VALIDATED");
        case PluginState::LOADED:     return trLater("LOADED");
        case PluginState::ENABLED:    return trLater("ENABLED");
        case PluginState::DISABLED:   return trLater("DISABLED");
        case PluginState::UNLOADED:   return trLater("UNLOADED");
        case PluginState::FAILED:     return trLater("FAILED");
    }
    return "?";
}

PluginManager& PluginManager::instance() {
    static PluginManager inst;
    return inst;
}

fs::path PluginManager::getUserPluginsDir() const {
    return UserPaths::documentsDir() / "plugins";
}

fs::path PluginManager::getBundledPluginsDir() const {
    return UserPaths::programDir() / "lua" / "plugins";
}

namespace {

bool isRunning(const PluginInfo& info) {
    return info.state == PluginState::LOADED || info.state == PluginState::ENABLED;
}

/// Retire d'OGRE tout ce que ce plugin y a mis. Les modèles de particules ne partent pas avec leur groupe, ni les images
/// rangées sous le nom du plugin ; `pictures` faux les garde : rechargé, il relit la même texture, et ce qui la montre suit.
void dropResources(const PluginInfo& info, bool pictures) {
    auto* groups = Ogre::ResourceGroupManager::getSingletonPtr();
    if (!groups || !groups->resourceGroupExists(info.resourceGroupName)) return;
    try {
        if (auto* particles = Ogre::ParticleSystemManager::getSingletonPtr()) particles->removeTemplatesByResourceGroup(info.resourceGroupName);
        if (auto* textures = Ogre::TextureManager::getSingletonPtr(); textures && pictures) {
            std::vector<Ogre::ResourcePtr> own;
            for (const auto& [handle, texture] : textures->getResourceIterator())
                if (texture->getName().starts_with(info.id + "/")) own.push_back(texture);
            for (const auto& texture : own) textures->remove(texture);
        }
        groups->destroyResourceGroup(info.resourceGroupName);
    } catch (const std::exception& e) {
        std::cerr << "[PluginManager] " << info.id << ": destroyResourceGroup: " << e.what() << std::endl;
    }
}

/// Vide le bac à sable : ses gardes (`load`, `require`…) le tiennent dans le registre de Lua, que le ramasse-miettes ne suit pas.
void emptySandbox(PluginInfo& info) {
    if (info.sandbox.valid()) info.sandbox.clear();
    info.sandbox = {};
}

} // namespace

void PluginManager::scanDirectories() {
    auto previous = std::exchange(mPlugins, {});

    fs::path userDir = getUserPluginsDir();
    fs::path bundledDir = getBundledPluginsDir();

    std::error_code ec;
    if (!fs::exists(userDir, ec)) {
        fs::create_directories(userDir, ec);
    }

    scanSingleDirectory(userDir, /*isBuiltin=*/false);
    scanSingleDirectory(bundledDir, /*isBuiltin=*/true);

    std::vector<PluginInfo*> gone;
    for (auto& [id, old] : previous) {
        const auto found = mPlugins.find(id);
        const bool kept = isRunning(old) || old.state == PluginState::DISABLED || (old.state == PluginState::FAILED && old.ran);
        if (found == mPlugins.end() || found->second.directoryPath != old.directoryPath) {
            gone.push_back(&old);
        } else if (kept) {
            // Éteint ou en erreur : son état reste, son manifeste est celui d'aujourd'hui.
            if (!isRunning(old)) old.manifest = std::move(found->second.manifest);
            found->second = std::move(old);
        }
    }
    if (gone.empty()) return;
    // Son dossier est parti, ou une version installée prend la place du plugin livré. Ceux qui s'en servent s'arrêtent
    // avec lui et repartent avec la nouvelle version.
    std::vector<std::string> restart;
    ++mReloading;
    for (const auto* old : gone) {
        if (old->state == PluginState::ENABLED && mPlugins.contains(old->id)) restart.push_back(old->id);
        for (const auto& user : runningUsersOf(old->id)) {
            restart.push_back(user);
            disable(user);
        }
    }
    --mReloading;
    for (auto* old : gone) {
        if (old->state == PluginState::ENABLED && old->onDisable.valid())
            if (const auto done = old->onDisable(); !done.valid()) {
                const sol::error error = done;
                std::cerr << "[PluginManager] " << old->id << ": onDisable error: " << error.what() << std::endl;
            }
        dropSandbox(*old);
        dropResources(*old, /*pictures=*/true);
    }
    ResourceEnumerator::invalidateCache();
    for (const auto& id : restart) enable(id, /*restored=*/true);
}

std::optional<PluginInfo> PluginManager::readPlugin(const fs::path& dir, bool isBuiltin) {
    std::error_code ec;
    const fs::path manifestPath = dir / "manifest.json";
    if (!fs::exists(manifestPath, ec)) return std::nullopt;

    std::string err;
    std::optional<PluginManifest> manifest;
    try {
        std::ifstream f(manifestPath);
        manifest = PluginManifest::fromJson(nlohmann::json::parse(f), err);
    } catch (const std::exception& e) {
        err = e.what();
    }
    if (!manifest) {
        // Sans identifiant lisible il ne peut pas figurer dans la liste : on le dit au moins.
        PluginErrorLog::instance().push(dir.filename().string(), PluginErrorLog::Severity::Error,
                                        "manifest.json: " + err, "scan");
        std::cerr << "[PluginManager] " << dir.filename().string() << ": manifest.json: " << err << std::endl;
        return std::nullopt;
    }

    PluginInfo info;
    info.id = manifest->id;
    info.directoryPath = dir;
    info.manifest = std::move(*manifest);
    info.isBuiltin = isBuiltin;
    info.resourceGroupName = "Plugin_" + info.id;
    // La date du dossier : il est écrit à l'installation.
    if (const auto written = fs::last_write_time(dir, ec); !ec)
        info.installedAt = std::chrono::system_clock::now() + std::chrono::duration_cast<std::chrono::system_clock::duration>(written - fs::file_time_type::clock::now());

    const PluginValidator::Result res = PluginValidator::validate(info.directoryPath, info.manifest);
    info.state = res.ok ? PluginState::VALIDATED : PluginState::FAILED;
    for (const auto& error : res.errors) info.lastError += (info.lastError.empty() ? "" : "; ") + error;
    return info;
}

void PluginManager::scanSingleDirectory(const fs::path& dir, bool isBuiltin) {
    std::error_code ec;
    if (!fs::exists(dir, ec) || !fs::is_directory(dir, ec)) {
        return;
    }

    for (const auto& entry : entriesOf(dir)) {
        if (!entry.is_directory()) continue;
        // Export ou installation en cours ou interrompus ; reste d'une désinstallation.
        const auto name = entry.path().filename().string();
        if (!isBuiltin && name.starts_with(".removed-")) fs::remove_all(entry.path(), ec);
        if (name.starts_with('.')) continue;
        auto info = readPlugin(entry.path(), isBuiltin);
        if (!info) continue;
        // If we already saw this id from user dir, prefer the user version
        // (user installation overrides bundled).
        auto it = mPlugins.find(info->id);
        if (it != mPlugins.end() && !it->second.isBuiltin) continue;
        mPlugins[info->id] = std::move(*info);
    }
}

bool PluginManager::refresh(PluginInfo& info) {
    dropSandbox(info);
    auto fresh = readPlugin(info.directoryPath, info.isBuiltin);
    if (!fresh || fresh->id != info.id) {
        info.lastError = tr("its folder or its manifest can no longer be read");
        info.state = PluginState::FAILED;
    } else {
        fresh->installedAt = info.installedAt;
        info = std::move(*fresh);
    }
    if (info.state == PluginState::VALIDATED) return true;
    PluginErrorLog::instance().push(info.id, PluginErrorLog::Severity::Error, info.lastError, "validation");
    return false;
}

std::vector<std::string> PluginManager::listPlugins() const {
    std::vector<std::string> ids;
    ids.reserve(mPlugins.size());
    for (const auto& kv : mPlugins) ids.push_back(kv.first);
    std::sort(ids.begin(), ids.end(), [this](const std::string& a, const std::string& b) {
        const PluginInfo& pa = mPlugins.at(a);
        const PluginInfo& pb = mPlugins.at(b);
        return pa.manifest.name < pb.manifest.name;
    });
    return ids;
}

const PluginInfo* PluginManager::getPlugin(const std::string& id) const {
    auto it = mPlugins.find(id);
    return it == mPlugins.end() ? nullptr : &it->second;
}

PluginInfo* PluginManager::getPluginMutable(const std::string& id) {
    auto it = mPlugins.find(id);
    return it == mPlugins.end() ? nullptr : &it->second;
}

// ── Lifecycle (Lot B) ───────────────────────────────────────────────────────

void PluginManager::setLuaState(sol::state& lua) {
    mLua = &lua;
}

void PluginManager::releaseLua() {
    for (auto& [id, info] : mPlugins) {
        tearDownRegistrations(info);
        info.onEnable = info.onDisable = info.onUnload = {};
        info.sandbox = {};
    }
    mPendingTearDown.clear();
    mLua = nullptr;
}

void PluginManager::tearDownRegistrations(PluginInfo& info, const std::string& reason) {
    // Remove every NodeTypeRegistry entry that was contributed by this plugin
    // before the sandbox is destroyed — otherwise the factory would still
    // hold a function pointing at a dead environment.
    if (const auto release = std::exchange(info.release, {}); release.valid()) release();
    PluginNode::stop(info.id, reason.empty() ? std::string(tr("its plugin is disabled")) : reason);
    Language::instance().remove("plugin " + info.id);
    NodeTypeRegistry::instance().unregisterByPlugin(info.id);
    InspectorWidgetRegistry::instance().unregisterByPlugin(info.id);
    if (mReleasePanels) mReleasePanels(info.id);
    info.registeredNodeTypes.clear();
    info.registeredPresets.clear();
    info.presets.clear();
    PluginRegistry::instance().clearPlugin(info.id);
    std::erase(mPendingTearDown, info.id);
}

void PluginManager::dropSandbox(PluginInfo& info) {
    if (info.onUnload.valid() && info.state != PluginState::FAILED) {
        const auto r = info.onUnload();
        if (!r.valid()) {
            const sol::error err = r;
            info.lastError = std::string("onUnload error: ") + err.what();
            std::cerr << "[PluginManager] " << info.id << ": " << info.lastError << std::endl;
        }
    }
    tearDownRegistrations(info);
    info.onEnable = info.onDisable = info.onUnload = {};
    emptySandbox(info);
}

bool PluginManager::fail(PluginInfo& info, const std::string& error, const char* where) {
    info.lastError = error;
    info.state = PluginState::FAILED;
    std::cerr << "[PluginManager] " << info.id << ": " << error << std::endl;
    PluginErrorLog::instance().push(info.id, PluginErrorLog::Severity::Error, error, where);
    tearDownRegistrations(info, tr("its plugin has failed"));
    return false;
}

void PluginManager::processPending() {
    for (const auto& id : std::exchange(mPendingTearDown, {}))
        if (auto* info = getPluginMutable(id)) tearDownRegistrations(*info, tr("its plugin has failed"));
}

std::optional<sol::table> PluginManager::preset(const std::string& fullId) const {
    const auto* info = getPlugin(PluginRegistry::instance().ownerOfPreset(fullId));
    if (!info) return std::nullopt;
    const auto it = info->presets.find(fullId);
    return it == info->presets.end() ? std::nullopt : std::optional<sol::table>(sol::table(it->second));
}

bool PluginManager::load(const std::string& id) {
    if (!mLua) {
        std::cerr << "[PluginManager] load(" << id << "): Lua state not set" << std::endl;
        return false;
    }
    PluginInfo* info = getPluginMutable(id);
    if (!info) return false;
    if (info->state == PluginState::LOADED || info->state == PluginState::ENABLED) {
        return true;  // already loaded
    }
    // Rien ne démarre sans que son dossier vienne d'être contrôlé.
    if (info->state != PluginState::VALIDATED && !refresh(*info)) return false;
    dropSandbox(*info);
    info->ran = true;
    info->lastError.clear();
    info->state = PluginState::DISCOVERED;  // reset intermediate

    // Create the OGRE resource group for this plugin up-front so the sandbox
    // load* APIs see a ready group when init.lua calls them. The group is
    // destroyed at unload(). ensureResourceGroup() inside
    // PluginSandboxApi.cpp remains idempotent as a safety net for plugins
    // that are loaded without going through this code path (tests).
    PluginSandbox::ensureResourceGroup(*info);

    // Build the sandbox and execute init.lua.
    info->sandbox = PluginSandbox::create(*mLua, *info);

    std::filesystem::path entryPath = info->directoryPath / info->manifest.entry;
    // Texte seulement : du code compilé échapperait aux contrôles de Lua.
    auto result = mLua->safe_script_file(entryPath.string(), info->sandbox,
                                          sol::script_pass_on_error, sol::load_mode::text);
    if (!result.valid()) {
        sol::error err = result;
        return fail(*info, std::string("init.lua error: ") + err.what(), "load");
    }

    // init.lua may return a table with lifecycle hooks.
    sol::object ret = result;
    if (ret.is<sol::table>()) {
        sol::table t = ret;
        sol::object onLoad  = t["onLoad"];
        sol::object onEn    = t["onEnable"];
        sol::object onDis   = t["onDisable"];
        sol::object onUn    = t["onUnload"];
        if (onEn.is<sol::protected_function>()) info->onEnable  = onEn.as<sol::protected_function>();
        if (onDis.is<sol::protected_function>()) info->onDisable = onDis.as<sol::protected_function>();
        if (onUn.is<sol::protected_function>()) info->onUnload  = onUn.as<sol::protected_function>();
        if (onLoad.is<sol::protected_function>()) {
            auto cb = onLoad.as<sol::protected_function>();
            auto r = cb();
            if (!r.valid()) {
                sol::error err = r;
                return fail(*info, std::string("onLoad error: ") + err.what(), "onLoad");
            }
        }
    }

    // A sandbox violation fired from inside init.lua (e.g. require('ffi'))
    // already transitioned the plugin to FAILED via onSandboxViolation.
    // Do not regress that state back to LOADED — treat it as a load failure.
    if (info->state == PluginState::FAILED) {
        std::cerr << "[PluginManager] " << id << " load aborted: "
                  << info->lastError << std::endl;
        tearDownRegistrations(*info, tr("its plugin has failed"));
        return false;
    }

    info->state = PluginState::LOADED;
    // New shaders/textures/materials/particles declared by init.lua become
    // visible in the AssetBrowser/Inspector dropdowns after this.
    ResourceEnumerator::invalidateCache();
    std::cout << "[PluginManager] " << id << " LOADED (init.lua ok)" << std::endl;
    return true;
}

bool PluginManager::enable(const std::string& id, bool restored) {
    PluginInfo* info = getPluginMutable(id);
    if (!info) return false;
    if (info->state == PluginState::ENABLED) return true;
    // Arrêté, il a pu être réécrit : ses droits et ses besoins se lisent dans son dossier, pas en mémoire. Une seule fois :
    // deux plugins peuvent avoir besoin l'un de l'autre.
    if (!isRunning(*info) && !mStarting.contains(id) && !refresh(*info)) return false;
    if (!startNeeded(*info)) return false;
    if (info->state == PluginState::ENABLED) return true;     // deux plugins qui ont besoin l'un de l'autre
    if (info->state != PluginState::LOADED && !load(id)) return false;
    if (info->onEnable.valid()) {
        const sol::object api = info->sandbox["bbfx"]["plugin"];
        const sol::table context = mLua->create_table_with("plugin", api, "restored", restored);
        const auto r = info->onEnable(context);
        if (!r.valid()) {
            const sol::error err = r;
            return fail(*info, std::string("onEnable error: ") + err.what(), "onEnable");
        }
    }
    // Une règle du bac à sable enfreinte par onEnable l'a déjà arrêté.
    if (info->state == PluginState::FAILED) {
        tearDownRegistrations(*info, tr("its plugin has failed"));
        return false;
    }
    info->state = PluginState::ENABLED;
    Language::instance().add("plugin " + id, info->directoryPath / "lang");     // un fichier par langue, comme resources/lang
    persistEnabled(id, true);
    std::cout << "[PluginManager] " << id << " ENABLED" << std::endl;
    if (mOnEnabled) mOnEnabled(id);
    return true;
}

bool PluginManager::startNeeded(PluginInfo& info) {
    if (info.manifest.dependencies.empty() || !mStarting.insert(info.id).second) return true;
    std::string why;
    for (const auto& id : info.manifest.dependencies) {
        if (!getPlugin(id)) why = trWith("it needs the plugin {}, which is not installed", id);
        else if (!enable(id, /*restored=*/true)) why = trWith("it needs the plugin {}, which does not start", id);
        if (!why.empty()) break;
    }
    mStarting.erase(info.id);
    return why.empty() || fail(info, why, "dependencies");
}

std::vector<std::string> PluginManager::enabledPlugins() const {
    std::vector<std::string> enabled;
    for (const auto& id : listPlugins())
        if (const auto* info = getPlugin(id); info && info->state == PluginState::ENABLED) enabled.push_back(id);
    return enabled;
}

std::vector<std::string> PluginManager::runningUsersOf(const std::string& id) const {
    std::vector<std::string> users = enabledPlugins();
    std::erase_if(users, [&](const std::string& user) {
        const auto& needs = getPlugin(user)->manifest.dependencies;
        return user == id || std::find(needs.begin(), needs.end(), id) == needs.end();
    });
    return users;
}

bool PluginManager::disable(const std::string& id) {
    PluginInfo* info = getPluginMutable(id);
    if (!info) return false;
    if (!mReloading) {      // éteint à la main : il ne se rallume plus tout seul, ni ceux qui attendaient son retour
        for (auto& [other, users] : mWaiting) users.erase(id);
        for (const auto& user : std::exchange(mWaiting[id], {})) persistEnabled(user, false);
    }
    if (!isRunning(*info) && info->state != PluginState::DISABLED && info->state != PluginState::FAILED) return false;
    if (!isRunning(*info)) {   // déjà arrêté : ne plus l'essayer au lancement
        persistEnabled(id, false);
        return true;
    }
    if (mStopping.insert(id).second) {
        for (const auto& user : runningUsersOf(id))
            if (!mStopping.contains(user)) disable(user);
        mStopping.erase(id);
    }
    if (info->onDisable.valid()) {
        auto r = info->onDisable();
        if (!r.valid()) {
            sol::error err = r;
            info->lastError = std::string("onDisable error: ") + err.what();
            // Keep going — disable must always move state forward to avoid leaks.
            std::cerr << "[PluginManager] " << id << ": " << info->lastError << std::endl;
        }
    }
    tearDownRegistrations(*info);
    info->state = PluginState::DISABLED;
    persistEnabled(id, false);
    ResourceEnumerator::invalidateCache();
    std::cout << "[PluginManager] " << id << " DISABLED" << std::endl;
    return true;
}

bool PluginManager::unload(const std::string& id) {
    PluginInfo* info = getPluginMutable(id);
    if (!info) return false;
    if (info->state == PluginState::ENABLED) disable(id);
    dropSandbox(*info);
    dropResources(*info, /*pictures=*/mReloading == 0);
    info->state = PluginState::UNLOADED;
    // Asset listings need to drop the plugin's shaders/textures/etc.
    ResourceEnumerator::invalidateCache();
    std::cout << "[PluginManager] " << id << " UNLOADED" << std::endl;
    return true;
}

bool PluginManager::reload(const std::string& id, bool activate) {
    auto* info = getPluginMutable(id);
    if (!info) return false;
    PluginHotReloader::instance().noteCurrent(id);      // avant la relecture : ce qui s'écrit pendant se verra encore
    const auto& wanted = SettingsManager::instance().get().enabledPlugins;
    const bool active = activate || info->state == PluginState::ENABLED
        || std::find(wanted.begin(), wanted.end(), id) != wanted.end();
    const auto before = enabledPlugins();
    ++mReloading;
    unload(id);
    --mReloading;
    for (const auto& other : before)      // arrêtés avec lui : ils attendent qu'il reparte, même après une faute
        if (const auto* user = getPlugin(other); other != id && user && !isRunning(*user)) mWaiting[id].insert(other);
    if (!refresh(*info)) return false;
    if (active && !enable(id, /*restored=*/true)) return false;
    for (const auto& other : std::exchange(mWaiting[id], {})) enable(other, /*restored=*/true);
    return true;
}

bool PluginManager::uninstall(const std::string& id) {
    PluginInfo* info = getPluginMutable(id);
    if (!info) return false;
    if (info->isBuiltin) {
        std::cerr << "[PluginManager] uninstall " << id << ": builtin plugins cannot be uninstalled" << std::endl;
        return false;
    }
    unload(id);
    // Déplacé d'un coup : un fichier encore ouvert empêche tout, et rien n'est à moitié effacé.
    std::error_code ec;
    const auto away = info->directoryPath.parent_path() / (".removed-" + id);
    fs::remove_all(away, ec);
    fs::rename(info->directoryPath, away, ec);
    if (ec) {
        std::cerr << "[PluginManager] uninstall " << id << ": " << ec.message() << std::endl;
        PluginErrorLog::instance().push(id, PluginErrorLog::Severity::Error, "uninstall: " + ec.message(), "uninstall");
        return false;
    }
    // Réinstallé plus tard, il ne se rallume pas tout seul.
    persistEnabled(id, false);
    mWaiting.erase(id);
    fs::remove_all(away, ec);
    std::cout << "[PluginManager] " << id << " UNINSTALLED" << std::endl;
    scanDirectories();      // le plugin livré qu'il remplaçait revient
    return true;
}

std::string PluginManager::installFromPath(const std::filesystem::path& src,
                                            std::string* errorOut) {
    auto setErr = [&](const std::string& msg) {
        if (errorOut) *errorOut = msg;
        std::cerr << "[PluginManager] installFromPath: " << msg << std::endl;
    };

    std::error_code ec;
    if (!std::filesystem::exists(src, ec)) {
        setErr(trWith("source does not exist: {}", src.string()));
        return {};
    }

    if (std::filesystem::is_regular_file(src, ec)) {
        // v3.5 Lot F: delegate to installFromZip so the pipeline is in
        // one place (temp extract -> validate -> move -> scan).
        std::string zErr;
        std::string id = installFromZip(src, &zErr);
        if (id.empty()) setErr(zErr);
        return id;
    }
    if (!std::filesystem::is_directory(src, ec)) {
        setErr(trWith("source is neither a directory nor a file: {}", src.string()));
        return {};
    }

    // Validate the source directory first so we don't create a half-copy.
    PluginValidator::Result res = PluginValidator::validatePath(src);
    if (!res.ok) {
        std::string joined;
        for (const auto& e : res.errors) { if (!joined.empty()) joined += "; "; joined += e; }
        setErr(trWith("source plugin is invalid: {}", joined));
        return {};
    }

    // Read the manifest to get the id (we already know it is valid).
    std::ifstream f(src / "manifest.json");
    nlohmann::json j; f >> j;
    std::string err;
    auto manifestOpt = PluginManifest::fromJson(j, err);
    if (!manifestOpt) {
        setErr(trWith("manifest parse error: {}", err));
        return {};
    }
    const std::string id = manifestOpt->id;

    std::filesystem::path dest = getUserPluginsDir() / id;
    if (const auto* known = getPlugin(id); known && !known->isBuiltin && std::filesystem::exists(known->directoryPath, ec))
        dest = known->directoryPath;        // posé à la main dans un dossier d'un autre nom
    if (std::filesystem::exists(dest, ec)) {
        setErr(trWith("destination already exists: {} (uninstall first if you want to replace)", dest.string()));
        return {};
    }

    // Il ne prend sa place qu'une fois copié en entier.
    const auto draft = dest.parent_path() / ("." + id + ".new");
    try {
        std::filesystem::remove_all(draft);
        std::filesystem::create_directories(draft);
        std::filesystem::copy(src, draft,
            std::filesystem::copy_options::recursive |
            std::filesystem::copy_options::copy_symlinks);
        std::filesystem::rename(draft, dest);
    } catch (const std::exception& e) {
        setErr(trWith("copy failed: {}", e.what()));
        std::filesystem::remove_all(draft, ec);
        return {};
    }

    // Rescan so the new plugin appears in listPlugins() immediately.
    scanDirectories();
    std::cout << "[PluginManager] " << id << " INSTALLED from " << src << std::endl;
    return id;
}

std::string PluginManager::installFromZip(const std::filesystem::path& zipPath,
                                           std::string* errorOut) {
    auto setErr = [&](const std::string& msg) {
        if (errorOut) *errorOut = msg;
        std::cerr << "[PluginManager] installFromZip: " << msg << std::endl;
    };

    std::error_code ec;
    if (!std::filesystem::exists(zipPath, ec) ||
        !std::filesystem::is_regular_file(zipPath, ec)) {
        setErr(trWith("zip not found: {}", zipPath.string()));
        return {};
    }

    // Extract into a temp dir first. If any step below fails, the temp
    // dir is removed and no state leaks into the user plugins folder.
    namespace fs = std::filesystem;
    fs::path baseTemp = fs::temp_directory_path(ec);
    if (ec) baseTemp = fs::current_path();
    fs::path tempDir = baseTemp / ("bbfx_install_" +
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));

    ZipExtractor::Options zopts;
    // Options kept strict — plugins should never need absolute paths or
    // traversal, and 100 MB is generous for a Lua+GLSL payload.
    std::string zErr;
    bool zok = ZipExtractor::extract(zipPath, tempDir, zopts, zErr);
    if (!zok) {
        fs::remove_all(tempDir, ec);
        setErr(trWith("zip extract failed: {}", zErr));
        return {};
    }

    // The ZIP may wrap its content inside a top-level directory — accept
    // either layout. If exactly one entry is present and it is a dir that
    // contains manifest.json, treat it as the plugin root.
    fs::path pluginRoot = tempDir;
    if (!fs::exists(pluginRoot / "manifest.json", ec)) {
        std::vector<fs::path> children;
        for (auto& e : fs::directory_iterator(pluginRoot, ec)) {
            children.push_back(e.path());
        }
        if (children.size() == 1 && fs::is_directory(children[0], ec) &&
            fs::exists(children[0] / "manifest.json", ec)) {
            pluginRoot = children[0];
        } else {
            fs::remove_all(tempDir, ec);
            setErr(tr("zip does not contain a manifest.json at the root (or one level deep)"));
            return {};
        }
    }

    std::string id = installFromPath(pluginRoot, errorOut);
    fs::remove_all(tempDir, ec);
    if (id.empty()) return {};
    return id;
}

void PluginManager::installFromUrl(const std::string& url,
                                    const std::string& expectedSha256,
                                    std::function<void(bool, std::string, std::string)> onComplete) {
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::path baseTemp = fs::temp_directory_path(ec);
    if (ec) baseTemp = fs::current_path();
    fs::path tmpZip = baseTemp / ("bbfx_download_" +
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".zip");

    HttpDownloadRequest req;
    req.url = url;
    req.destPath = tmpZip.string();
    req.expectedSha256 = expectedSha256;
    req.timeoutSeconds = 300;
    req.onComplete = [this, tmpZip, onComplete](bool ok, const std::string& path, const std::string& error) {
        if (!ok) {
            std::error_code ec2;
            std::filesystem::remove(tmpZip, ec2);
            if (onComplete) onComplete(false, "", "download failed: " + error);
            return;
        }
        std::string zErr;
        std::string id = this->installFromZip(path, &zErr);
        std::error_code ec2;
        std::filesystem::remove(tmpZip, ec2);
        if (id.empty()) {
            if (onComplete) onComplete(false, "", zErr);
        } else {
            if (onComplete) onComplete(true, id, "");
        }
    };
    HttpClient::instance().download(req);
}

void PluginManager::persistEnabled(const std::string& id, bool enabled) {
    if (!enabled && mReloading) return;
    auto& s = SettingsManager::instance();
    auto settings = s.get();
    auto& list = settings.enabledPlugins;
    auto it = std::find(list.begin(), list.end(), id);
    bool changed = false;
    if (enabled) {
        if (it == list.end()) { list.push_back(id); changed = true; }
    } else {
        if (it != list.end()) { list.erase(it); changed = true; }
    }
    if (changed) {
        s.set(settings);
        s.save();
    }
}

void PluginManager::autoEnableFromSettings() {
    const auto list = SettingsManager::instance().get().enabledPlugins;
    for (const auto& id : list) {
        auto* info = getPluginMutable(id);
        if (!info) {
            std::cerr << "[PluginManager] autoEnable: '" << id
                      << "' is in settings but not installed - skipped" << std::endl;
            continue;
        }
        if (isRunning(*info)) continue;     // un plugin refusé est relu, et le refus écrit au journal
        if (!enable(id, /*restored=*/true)) {
            std::cerr << "[PluginManager] autoEnable: '" << id
                      << "' failed: " << info->lastError << std::endl;
        }
    }
}

void PluginManager::onSandboxViolation(const std::string& id, const std::string& detail) {
    PluginInfo* info = getPluginMutable(id);
    if (!info) {
        std::cerr << "[PluginManager] sandbox violation from unknown plugin " << id
                  << ": " << detail << std::endl;
        PluginErrorLog::instance().push(id, PluginErrorLog::Severity::Error,
                                         detail, "sandbox");
        return;
    }
    std::cerr << "[PluginManager] SANDBOX VIOLATION " << id << ": " << detail << std::endl;
    info->lastError = detail;
    PluginErrorLog::instance().push(id, PluginErrorLog::Severity::Error,
                                     detail, "sandbox");

    // Do not call onDisable here — a misbehaving plugin's own handler
    // cannot be trusted. Ses nœuds s'arrêtent tout de suite ; le reste de ce qu'il a inscrit
    // part entre deux images, car il peut être en train de se dessiner ou de calculer.
    PluginNode::stop(id, tr("its plugin has failed"));
    if (isRunning(*info)) mPendingTearDown.push_back(id);
    info->state = PluginState::FAILED;
}

} // namespace bbfx
