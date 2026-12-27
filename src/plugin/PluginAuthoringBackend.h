#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace bbfx {

/// v3.5 Lot S — programmatic plugin authoring.
///
/// Generates a complete plugin directory from in-memory data :
/// manifest.json, init.lua, README.md (stub), optional thumbnail and
/// copied resources. The caller supplies the plugin id, metadata, a
/// Lua `init.lua` body, and an optional list of resource files to
/// copy.
///
/// The backend is pure filesystem + JSON — no ImGui dependency — so it
/// lives in bbfx-core and is callable from both the Studio
/// PluginAuthoringDialog (Lot S UI) and `dbg.plugin_export_*` /
/// `bbfx.authoring.*` automations.
class PluginAuthoringBackend {
public:
    struct Metadata {
        std::string id;            // kebab-case; validated against [a-z0-9.-]
        std::string name;
        std::string version  = "1.0.0";
        std::string author;
        std::string description;
        std::string license  = "MIT";
        std::string category = "Custom";       // Node, Preset, Scene, OutputTemplate, Custom
        std::string bbfxVersion = ">=3.5";
        std::vector<std::string> tags;
        std::vector<std::string> permissions;  // "midi" / "fs" / ...
        bool overwrite = false;                // remplacer un plugin de même identifiant
    };

    /// Écrit un plugin complet dans `destRoot/<id>/` et rend son dossier. Rend un chemin vide, et
    /// la raison dans `error`, si le plugin obtenu ne serait pas valide ou si l'identifiant est
    /// déjà pris sans `meta.overwrite` : rien n'est alors changé sur le disque. Un plugin
    /// remplacé reste à côté, dans `.<id>.previous`.
    ///
    /// `initLuaBody` is the Lua source to write as the plugin's init.lua
    /// entry point. `extraFiles` is a map of `relative_path_in_plugin ->
    /// absolute_source_path` : every file is copied into the plugin dir.
    static std::filesystem::path writePlugin(
        const std::filesystem::path& destRoot,
        const Metadata& meta,
        const std::string& initLuaBody,
        const std::vector<std::pair<std::string, std::string>>& extraFiles,
        std::string* error = nullptr);

    /// Écrit le plugin dans le dossier de l'utilisateur ; le gestionnaire le trouve aussitôt.
    static std::filesystem::path writeForUser(
        const Metadata& meta, const std::string& initLuaBody,
        const std::vector<std::pair<std::string, std::string>>& extraFiles, std::string* error = nullptr);

    /// Les trois exports du Studio. Ils écrivent dans le dossier des plugins de l'utilisateur, et
    /// le gestionnaire voit aussitôt le résultat. Activer le plugin obtenu remet en place ce qui
    /// a été exporté, sauf quand le Studio le réactive de lui-même au lancement.
    ///
    /// `scene` et `subgraph` : graphe {nodes, links} dans la forme des projets
    /// (ProjectSerializer::captureGraph) ; la scène remplace la scène ouverte, le sous-graphe s'y
    /// ajoute. `outputs` : OutputManager::toJson().
    static std::filesystem::path exportScenePreset(
        const Metadata& meta, const nlohmann::json& scene, std::string* error = nullptr);
    static std::filesystem::path exportOutputTemplate(
        const Metadata& meta, const nlohmann::json& outputs, std::string* error = nullptr);
    static std::filesystem::path exportSubgraph(
        const Metadata& meta, const nlohmann::json& subgraph, std::string* error = nullptr);

    /// Vrai si l'utilisateur a déjà un plugin de cet identifiant.
    static bool exists(const std::string& id);
    /// Identifiant proposé : `<auteur>.<nom>`.
    static std::string suggestId(const std::string& author, const std::string& name);

    /// Slugify a human name into a plugin id-compatible token
    /// (lowercase, digits, '-', '.' only).
    static std::string slugify(const std::string& name);

    /// Validate that `id` matches the plugin-id pattern.
    static bool isValidId(const std::string& id);

    /// Heuristic scan of a Lua source body — returns the list of bbfx
    /// namespaces referenced (used to auto-fill permissions).
    static std::vector<std::string> detectPermissions(const std::string& luaSource);
};

} // namespace bbfx
