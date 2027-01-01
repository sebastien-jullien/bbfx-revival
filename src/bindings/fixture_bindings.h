#pragma once

#include <sol/forward.hpp>

namespace bbfx {

/// `bbfx.fixtures.*` : la bibliothèque de lampes.
void registerFixtureBindings(sol::state& lua);

} // namespace bbfx
