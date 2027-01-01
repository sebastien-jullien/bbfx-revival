#pragma once

#include <sol/forward.hpp>

#include <functional>
#include <string>

namespace bbfx {

/// Enregistrer ce qu'une console envoie, puis le revoir sans elle : une ligne de l'onglet Boxes, dans Lights.
class DmxTapeBar {
public:
    /// `listening` : on écoute ce qui arrive ; sinon la ligne ne reste que pour un enregistrement en cours ou fini.
    /// `later` : entre deux images. `select` : montre le nœud ajouté.
    static void render(sol::state& lua, bool listening, const std::function<void(std::function<void()>)>& later, const std::function<void(const std::string&)>& select);

    /// Commence un fichier daté, avec les prises. Faux si c'est impossible.
    static bool record();
    /// Le nœud qui joue ce fichier, ajouté s'il n'y en a pas. `fromStart` : la lecture va là où il commence.
    static std::string play(sol::state& lua, const std::string& file, bool fromStart);
};

} // namespace bbfx
