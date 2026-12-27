#pragma once

#include <sol/forward.hpp>

namespace bbfx {

/// `bbfx.music.*` et `bbfx.score.*` : le morceau, la lecture et la partition. Le Studio y ajoute
/// l'annulation, et les scènes.
void registerShowBindings(sol::state& lua);

} // namespace bbfx
