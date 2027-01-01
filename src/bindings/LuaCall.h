#pragma once

#include <iostream>
#include <utility>

#include <sol/sol.hpp>

namespace bbfx {

/// Une fonction donnée par un script et gardée par BBFx est une `sol::main_function` : elle reste attachée à l'état
/// principal de Lua, même donnée depuis une coroutine, finie et rendue au moment de l'appel.

/// Appelle la fonction d'un script. sol2 rend une erreur, il ne la lève pas : elle s'écrit au journal, avec le nom de ce
/// qui appelait.
template <typename... Args>
void callLua(const sol::main_function& call, const char* from, Args&&... args) {
    if (!call.valid()) return;
    const sol::protected_function_result done = call(std::forward<Args>(args)...);
    if (done.valid()) return;
    const sol::error error = done;
    std::cerr << "[" << from << "] " << error.what() << std::endl;
}

} // namespace bbfx
