#pragma once

#include <nlohmann/json.hpp>

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

/// Les outils donnés à l'assistant : une liste fermée, écrite une fois. BBFx la vérifie à chaque appel, le
/// pont la déclare aux programmes d'IA, et un service en ligne la reçoit telle quelle.
namespace bbfx::assistant {

enum class Nature {
    Read,       ///< ne change rien au projet
    Build,      ///< change le projet, et s'annule
    Play,       ///< agit sur la lecture en cours, ne perd rien
    Ask         ///< fichier, sortie ou code : demande l'accord de l'utilisateur
};

struct Tool {
    std::string name;
    Nature nature = Nature::Read;
    std::string description;
    nlohmann::json schema;              ///< ses arguments, en JSON Schema
    std::size_t most = 4000;            ///< longueur la plus grande d'une réponse, en caractères
    bool documentation = false;         ///< répond même quand BBFx est fermé
};

const std::vector<Tool>& tools();
const Tool* findTool(std::string_view name);

/// Ce qui ne va pas dans ces arguments, dit au modèle ; vide s'ils conviennent.
std::string wrongArgument(const Tool& tool, const nlohmann::json& args);

/// L'outil tel que le protocole MCP le déclare.
nlohmann::json declaration(const Tool& tool);

/// Coupe une réponse trop longue à une fin de ligne, et le dit.
std::string shortened(const std::string& text, std::size_t most);

} // namespace bbfx::assistant
