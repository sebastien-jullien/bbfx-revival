#pragma once

#include <filesystem>
#include <string>

namespace bbfx {

struct CommunityIndexEntry;

/// Le seul chemin d'installation et de désinstallation d'un plugin depuis l'interface : ses droits sont montrés,
/// puis rien ne se pose ni ne s'efface sans un accord. Sert au Plugin Manager, au Community Browser, à la palette
/// de commandes et au ZIP lâché sur la fenêtre.
namespace PluginInstall {

/// Pourquoi ce plugin du catalogue ne peut pas être téléchargé sans risque ; vide s'il le peut.
std::string refusal(const CommunityIndexEntry& entry);
/// Télécharge un plugin du catalogue, compare son empreinte, puis montre ses droits.
void fromCatalog(const CommunityIndexEntry& entry);
/// Montre les droits du plugin rangé dans ce ZIP, puis l'installe si l'utilisateur accepte.
void fromZip(const std::filesystem::path& zip);
/// Demande s'il faut effacer ce plugin du disque ; ne l'efface qu'après la réponse.
void askRemoval(const std::string& id);
/// La question en attente, à dessiner à chaque image.
void drawQuestion();

} // namespace PluginInstall
} // namespace bbfx
