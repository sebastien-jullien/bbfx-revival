#pragma once

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>

/// De quoi prouver que l'on connaît un mot de passe sans jamais l'écrire ni l'envoyer.
/// Les octets voyagent dans des `std::string`.
namespace bbfx::secret {

std::string random(std::size_t bytes);
std::string digest(const std::string& bytes);                               ///< SHA-256
std::string sign(const std::string& key, const std::string& text);          ///< HMAC-SHA-256
/// Clé tirée d'un mot de passe, volontairement lente à calculer (PBKDF2).
std::string stretch(const std::string& password, const std::string& salt, unsigned rounds);
/// Comparaison qui dure autant quel que soit le premier octet faux.
bool same(const std::string& a, const std::string& b);

std::string hex(const std::string& bytes);
std::optional<std::string> unhex(const std::string& text);
std::string base64(const std::string& bytes);
std::string unbase64(const std::string& text);

/// Rend un texte illisible hors de ce compte, pour le garder dans les réglages : Windows le chiffre lui-même,
/// le trousseau du bureau garde la clé sous Linux. Vide si le système refuse.
std::string lock(const std::string& raw);
std::string unlock(const std::string& kept);
bool isLocked(const std::string& kept);

/// Écrit un fichier que seul ce compte peut lire, à la place de l'ancien. Rend faux si le système refuse :
/// rien n'est alors écrit.
bool writeForMeOnly(const std::filesystem::path& file, const std::string& text);

} // namespace bbfx::secret
