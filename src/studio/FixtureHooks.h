#pragma once

#include <sol/sol.hpp>

namespace bbfx {

/// Ce que font les nœuds d'appareils, pour les essais : `dbg.light.lamps`, `dbg.light.output`, `dbg.light.look_travel`.
/// À appeler après addLightHooks, qui crée la table.
void addFixtureHooks(sol::state& lua, sol::table& dbg);

} // namespace bbfx
