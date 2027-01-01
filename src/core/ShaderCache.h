#pragma once

#include <cstddef>
#include <cstdint>

/// Garde les programmes graphiques assemblés d'un lancement à l'autre : le pilote n'a plus à les refaire.
/// Le fichier, un par version d'OpenGL, vit dans le dossier de réglages ; il est oublié dès que le pilote, la version de BBFx ou un
/// shader livré change. L'effacer ne perd rien.
namespace bbfx::ShaderCache {

/// Relit les programmes gardés. Le système de rendu doit être prêt, et aucun programme encore demandé.
void open();
/// Écrit ceux qui sont nouveaux. Sans effet s'il n'y en a pas.
void save();

/// Remet un programme gardé dans `program` ; faux s'il n'y en a pas, ou si le pilote n'en veut plus.
bool take(std::uint32_t id, unsigned program);
/// À appeler avant l'assemblage d'un programme qu'on veut garder, puis après.
void prepare(unsigned program);
void keep(std::uint32_t id, unsigned program);

/// Tous les programmes de BBFx ont été assemblés une fois (FirstStart), avec cette version, cette carte et ce
/// pilote. Vrai aussi quand le pilote ne sait pas les rendre : les assembler d'avance ne servirait à rien.
bool isPrepared();
void setPrepared();

/// Faux si le pilote ne sait pas rendre un programme assemblé.
bool isSupported();
/// Programmes relus au lancement (tests).
std::size_t recalled();

} // namespace bbfx::ShaderCache
