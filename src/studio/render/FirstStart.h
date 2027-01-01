#pragma once

#include <sol/forward.hpp>
#include <functional>

namespace sol { class state; }

namespace bbfx {

class StudioEngine;

/// La carte graphique assemble chaque programme à son premier emploi, et l'image attend : deux secondes pour un
/// texte, cinq pour une forme sculptée. Au premier démarrage, BBFx les fait tous assembler derrière un message,
/// dans un décor caché ; ShaderCache les garde ensuite, et ajouter un effet pendant un spectacle n'arrête rien.
namespace FirstStart {

/// Rien à préparer : c'est fait pour cette version, cette carte et ce pilote, ou le pilote ne sait rien garder.
bool isDone();

/// `tell(faites, toutes)` est appelé avant chaque sorte de contenu ; faux arrête là, et le prochain démarrage
/// recommencera. Rend le nombre de sortes qui n'ont pas pu être préparées.
int prepare(StudioEngine& engine, sol::state& lua, const std::function<bool(int, int)>& tell);

} // namespace FirstStart

} // namespace bbfx
