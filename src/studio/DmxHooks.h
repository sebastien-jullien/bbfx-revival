#pragma once

#include <sol/sol.hpp>

namespace bbfx {

/// `dbg.dmx` : les octets des paquets, le réseau de ce PC seulement, et l'arrêt brutal, pour les essais.
void addDmxHooks(sol::state& lua, sol::table& dbg);

} // namespace bbfx
