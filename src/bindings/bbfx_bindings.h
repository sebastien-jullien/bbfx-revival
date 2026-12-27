#pragma once

#include <sol/sol.hpp>

namespace bbfx {

void register_bbfx_bindings(sol::state& lua);

/// Fonctions de BBFx offertes à Lua. À déclarer juste après l'état Lua : à la fermeture, reprend
/// aux registres globaux les fonctions que les scripts leur ont confiées. Ces registres vivent
/// plus longtemps que Lua et y toucheraient une fois fermé.
class BbfxBindings {
public:
    explicit BbfxBindings(sol::state& lua) { register_bbfx_bindings(lua); }
    ~BbfxBindings();
    BbfxBindings(const BbfxBindings&) = delete;
    BbfxBindings& operator=(const BbfxBindings&) = delete;
};

} // namespace bbfx
