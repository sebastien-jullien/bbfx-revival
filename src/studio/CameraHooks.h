#pragma once

#include <sol/forward.hpp>

namespace bbfx {

class StudioApp;

/// `dbg.camera` : la caméra d'essai, l'accord, et la lecture d'une image. Aucun essai n'emploie la caméra du PC.
void installCameraHooks(sol::table& dbg, StudioApp* app);

} // namespace bbfx
