#pragma once

#include <sol/sol.hpp>

namespace bbfx {

class StudioApp;

/// `dbg.light` : ce que les essais regardent de la lumière de scène ; `bbfx.light` : un geste du pupitre.
void addLightHooks(sol::state& lua, sol::table& dbg, StudioApp& app);

} // namespace bbfx
