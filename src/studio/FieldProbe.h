#pragma once

#include <sol/sol.hpp>

namespace bbfx {

class StudioApp;

/// Des sources de lumière fabriquées, sans appareil ni nœud : pour juger le rendu et mesurer sa vitesse.
///
/// `dbg.field_probe{ beams = {…}, panels = {…}, tubes = {…} }` les pose dans le décor montré ; sans rien, les retire.
/// Places en { x, y, z } ; angles en degrés ; `picture` d'un panneau ou d'un tube : un nom (`pictures()`), ou ses valeurs
/// de 0 à 1. `dbg.field_info()` : ce que la dernière vue a dessiné.
void addFieldHooks(sol::state& lua, sol::table& dbg, StudioApp* app);

} // namespace bbfx
