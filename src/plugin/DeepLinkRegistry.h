#pragma once

#include <string>

namespace bbfx {

/// Ce que le système ouvre avec BBFx : les liens `bbfx://` et les fichiers `.bbfx-project`.
///
/// Écrit par l'installeur, ou sur demande depuis les réglages. Jamais en silence au lancement
/// (OBJ-353-722), et pour l'utilisateur courant seulement : HKCU\Software\Classes sous Windows, le dossier
/// `~/.local/share` sous Linux.
class DeepLinkRegistry {
public:
    /// Ouvre désormais liens et projets avec ce programme. Rend false en cas d'échec.
    static bool associate(const std::string& program);

    /// Programme qui ouvre aujourd'hui les liens `bbfx://`, vide si aucun.
    static std::string associatedProgram();
};

} // namespace bbfx
