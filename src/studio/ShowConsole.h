#pragma once

#include <sol/forward.hpp>

namespace bbfx {

class StudioApp;

/// Commandes de console du spectacle : `dbg.music_*`, `dbg.score_*` et `dbg.scene_*`.
class ShowConsole {
public:
    static void install(sol::state& lua, StudioApp& app);
};

} // namespace bbfx
