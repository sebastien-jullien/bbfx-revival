#pragma once

#include <filesystem>
#include <string>

#include <sol/forward.hpp>
#include <sol/environment.hpp>

namespace bbfx {

struct PluginInfo;

/// Builds a restricted `sol::environment` for a plugin.
///
/// The sandbox:
///  - Gives the plugin its own copies of `math`, `string` (minus `string.dump`), `table`,
///    `coroutine` and `utf8`: changing them only changes what this plugin sees
///  - Exposes a minimal `os` stub with only `clock`, `time`, `date(fmt, t)` and
///    `difftime` — no `execute/remove/rename/exit/getenv`
///  - Does NOT expose `io`, `debug`, or `package`
///  - Replaces `require` with a whitelist-only loader (no native .so/.dll)
///  - Replaces `loadfile` and `dofile` with variants that refuse paths outside
///    the plugin directory (canonical-path check)
///  - Replaces `load` / `loadstring` with variants that always execute in the
///    plugin environment (cannot escape to globals)
///  - Accepts source text only: compiled Lua code is refused everywhere
///  - Limits `getmetatable` to tables, and gives the engine classes through read-only
///    stand-ins: the metatables of strings and of engine objects stay out of reach
///  - Pre-installs `bbfx.plugin.*` as the sandbox-facing plugin API
///    (registerNodeType, registerPreset, loadShader, loadTexture,
///     loadMaterial, loadParticleTemplate, getId, getVersion, getDir,
///     getResourceGroup)
///
/// Every call that violates a rule funnels through
/// `PluginManager::onSandboxViolation(pluginId, detail)`.
class PluginSandbox {
public:
    /// Build a fresh sandbox environment for `info`. The returned environment
    /// is typically held inside the caller's PluginInfo. Calling this again
    /// produces a new, independent environment.
    static sol::environment create(sol::state& lua, const PluginInfo& info);

    /// Returns true iff `requestedPath` resolves to a file that lives under
    /// `pluginDir` (both paths are canonicalized with `weakly_canonical`).
    /// Used by the bbfx.fs.* bindings in Lot O and by loadfile/dofile here.
    static bool canAccess(const std::filesystem::path& requestedPath,
                          const std::filesystem::path& pluginDir);

    /// The (hard-coded) list of stdlib module names that a plugin may
    /// `require` from inside the sandbox. Exposed for tests.
    static bool isRequireAllowed(const std::string& moduleName);

    /// Copie d'une bibliothèque ou d'un espace `bbfx.*` à donner à un plugin : ce qu'il y change
    /// ne change que chez lui.
    static sol::table privateCopy(sol::state& lua, const sol::table& library);

    /// Groupe de ressources OGRE du plugin, créé et rempli au besoin. Sans effet tant que le
    /// moteur graphique n'existe pas (exécution sans interface).
    static void ensureResourceGroup(const PluginInfo& info);
    /// Lit un fichier de matières arrivé ou modifié depuis que le dossier du plugin est connu.
    static void readMaterials(const PluginInfo& info, const std::string& file);
};

} // namespace bbfx
