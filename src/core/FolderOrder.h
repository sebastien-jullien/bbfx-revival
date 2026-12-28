#pragma once

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <string>
#include <vector>

namespace bbfx {

/// Rang d'un fichier dans son dossier : l'ordre alphabétique sans regarder les majuscules, celui que Windows donne de lui-même.
/// Linux rend les fichiers dans un ordre quelconque, qui change d'un PC à l'autre.
inline std::string rankOfName(std::string name) {
    for (char& c : name) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return name;
}

/// Ce que contient un dossier, dans cet ordre. Vide si le dossier ne se lit pas.
inline std::vector<std::filesystem::directory_entry> entriesOf(const std::filesystem::path& folder) {
    std::error_code ec;
    std::vector<std::filesystem::directory_entry> entries;
    for (const auto& entry : std::filesystem::directory_iterator(folder, ec)) entries.push_back(entry);
    std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) {
        return rankOfName(a.path().filename().string()) < rankOfName(b.path().filename().string());
    });
    return entries;
}

} // namespace bbfx
