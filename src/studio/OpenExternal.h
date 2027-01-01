#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace bbfx {

/// Ouvre une page dans le navigateur. Les adresses viennent parfois de plugins ou de la
/// bibliothèque en ligne : seules celles en http(s) sont suivies, et jamais par une ligne de
/// commande. Rend false si l'adresse est refusée ou n'a pas pu être ouverte.
bool openLink(const std::string& url);

/// Vrai si openLink accepterait cette adresse.
bool isOpenableLink(const std::string& url);

/// Un texte écrit dans une adresse : tout ce qui n'est ni lettre, ni chiffre, ni dans `kept` devient %XX.
std::string inAddress(std::string_view text, std::string_view kept = "-_.~");

/// Montre un dossier dans l'explorateur de fichiers.
bool openFolder(const std::filesystem::path& folder);

} // namespace bbfx
