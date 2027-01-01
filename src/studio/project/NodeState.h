#pragma once

#include <string>
#include <vector>

#include <nlohmann/json.hpp>
#include <sol/forward.hpp>

namespace bbfx {

class AnimationNode;

/// État complet d'un nœud : type, valeurs d'entrée, réglages, noms de ports, code Lua,
/// décalages, visibilité, verrou, scène. Le projet, l'annulation d'une suppression, la duplication
/// et le collage passent tous par ici : ce que l'un garde, les autres le gardent aussi.
nlohmann::json captureNode(const AnimationNode& node);

/// Crée sous le nom `name` un nœud dans l'état `saved`, sans ses liens. Rend nullptr si le
/// type est inconnu ; laisse passer l'exception d'une construction impossible.
AnimationNode* createNode(const nlohmann::json& saved, const std::string& name, sol::state& lua);

/// Comme createNode, sans rien perdre : un nœud impossible à construire (plugin absent,
/// fichier manquant) est remplacé par un MissingNode qui garde son état et ses liens, et
/// `problem` reçoit la raison.
AnimationNode* restoreNode(const nlohmann::json& saved, const std::string& name, sol::state& lua,
                           std::string& problem);

/// Pose sur un nœud existant les valeurs de `saved` : entrées, état actif, décalages,
/// visibilité, verrou.
void applyNodeState(AnimationNode& node, const nlohmann::json& saved);

/// Fichiers et ressources demandés par les réglages du nœud et introuvables, prêts à lire.
std::vector<std::string> missingResources(const AnimationNode& node);

/// Deux nœuds peuvent-ils partager un objet 3D ? Seulement dans la même scène : un objet d'un
/// décor n'existe pas dans un autre. Les valeurs, les textures et les matières, elles, passent.
bool canShareEntity(const AnimationNode& a, const AnimationNode& b);

/// Relie deux ports nommés et prévient la cible. Rend false si l'un des ports manque ou si le
/// lien ferait passer un objet 3D d'une scène à l'autre.
bool restoreLink(const std::string& fromNode, const std::string& fromPort,
                 const std::string& toNode, const std::string& toPort);

/// Ce qui habille cet objet par-dessus ce nœud : les liens `entity` faits après le sien, dans leur ordre.
std::vector<std::string> wornOver(const std::string& object, const std::string& node);
/// Relie de nouveau ces nœuds à l'objet, dans cet ordre : ils repassent devant.
void wearAgain(const std::string& object, const std::vector<std::string>& over);

} // namespace bbfx
