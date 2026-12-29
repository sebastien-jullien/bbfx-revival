#pragma once

#include <nlohmann/json.hpp>
#include <sol/forward.hpp>

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace bbfx {

/// Les scènes de l'utilisateur écrites avec `lua/show.lua`, gardées dans `Documents\BBFx\scenes`.
///
/// Leur code s'exécute toujours dans un Lua à part, qui ne sait que calculer et décrire une scène : ni
/// fichier, ni réseau, ni programme, ni rien de BBFx (OBJ-370-343). Il rend une liste de nœuds et de liens.
class SceneCode {
public:
    static std::filesystem::path folder();
    /// Leurs noms, sans extension.
    static std::vector<std::string> list();
    static std::filesystem::path file(const std::string& name) { return folder() / (name + ".lua"); }

    /// La scène que décrit ce code. Lève une exception qui dit ce qui ne va pas.
    static nlohmann::json read(const std::string& code, const std::string& name);
    static nlohmann::json readFile(const std::filesystem::path& file);
    /// La table que rend le script d'un contenu : à part pour une scène de l'utilisateur, dans le Lua de BBFx
    /// pour ce qui est livré. Vide, avec la raison, s'il ne se lit pas.
    static std::optional<sol::table> open(sol::state& lua, const std::string& file, std::string& error);
    /// Une scène de l'utilisateur : son code n'est jamais tenu pour connu.
    static bool isWritten(const std::filesystem::path& file) { return file.parent_path() == folder(); }
};

} // namespace bbfx
