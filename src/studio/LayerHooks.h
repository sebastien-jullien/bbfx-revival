#pragma once

#include <sol/sol.hpp>

namespace bbfx {

/// `dbg.layer` : ce qu'une couche de lumière donne à un parc fabriqué, sans appareil dans la scène.
void addLayerHooks(sol::state& lua, sol::table& dbg);

} // namespace bbfx
