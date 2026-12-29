#pragma once

#include <sol/forward.hpp>

namespace bbfx {

class StudioApp;

/// Les commandes d'essai de l'assistant, sous `dbg.assistant` : réponses écrites d'avance, réglages, conversations.
void installAssistantHooks(sol::table& dbg, StudioApp* app);

} // namespace bbfx
