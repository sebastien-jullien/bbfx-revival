#pragma once

#include <sol/forward.hpp>

namespace bbfx {

class StudioApp;

/// Commandes `dbg.link_*` et `dbg.remote_*` : spectacle à plusieurs PC et accès distant, pour les
/// essais et la console.
class NetworkConsole {
public:
    static void install(sol::state& lua, StudioApp& app);
};

} // namespace bbfx
