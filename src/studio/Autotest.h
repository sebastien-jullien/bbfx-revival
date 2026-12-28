#pragma once

#include "Debugger.h"

#include <map>
#include <string>
#include <vector>

namespace bbfx {

/// Suite interne `dbg.test()` : la passe en entier, écrit le résultat de chaque contrôle, rend le nombre d'échecs.
int runAutotest(sol::state& lua, StudioApp* app);

// Ce que la suite lit dans la console de commandes (Debugger.cpp).
extern std::vector<std::string> sFailedCreations;
extern std::map<int, Debugger::PresetLoadCallback> sPresetLoadCallbacks;

} // namespace bbfx
