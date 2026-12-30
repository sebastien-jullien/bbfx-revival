#pragma once

#include <SDL3/SDL_init.h>

#include <mutex>

namespace bbfx {

/// SDL compte ses parties en marche sans se protéger : une seule démarre à la fois, quel que soit le fil.
inline std::mutex& sdlSystems() {
    static std::mutex one;
    return one;
}

/// Met cette partie de SDL en marche si elle ne l'est pas. Faux si elle ne démarre pas : SDL_GetError() dit pourquoi.
inline bool startSdl(SDL_InitFlags part) {
    const std::scoped_lock lock(sdlSystems());
    return SDL_WasInit(part) || SDL_InitSubSystem(part);
}

} // namespace bbfx
