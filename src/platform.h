#pragma once

// ── BBFx Platform Abstraction ───────────────────────────────────────────────
//
// Centralizes all platform-specific differences so that no #ifdef appears
// in application code (main.cpp, Engine, etc.).
//
// Platform values:
//   Windows (BBFX_WIN32):
//     - Renderer: "Direct3D11 Rendering Subsystem"
//     - Plugins:  RenderSystem_Direct3D11, Plugin_OctreeSceneManager,
//                 Plugin_ParticleFX
//
//   Linux (BBFX_LINUX):
//     - Renderer: "OpenGL 3+ Rendering Subsystem"
//     - Plugins:  RenderSystem_GL3Plus, Plugin_OctreeSceneManager,
//                 Plugin_ParticleFX
//     - Fenêtres : X11, et XWayland sous Wayland, où un programme ne peut pas
//       placer lui-même ses fenêtres sur un écran choisi.
//

#if defined(_WIN32)
  #define BBFX_WIN32
  #ifdef BBFX_USE_D3D11
    #define BBFX_OGRE_RENDERER "Direct3D11 Rendering Subsystem"
  #else
    #define BBFX_OGRE_RENDERER "OpenGL 3+ Rendering Subsystem"
  #endif
  #ifdef BBFX_USE_D3D11
    #define BBFX_OGRE_PLUGINS  {"RenderSystem_Direct3D11", \
                                 "RenderSystem_GL3Plus", \
                                 "Plugin_OctreeSceneManager", \
                                 "Plugin_ParticleFX", \
                                 "Codec_STBI"}
  #else
    #define BBFX_OGRE_PLUGINS  {"RenderSystem_GL3Plus", \
                                 "Plugin_OctreeSceneManager", \
                                 "Plugin_ParticleFX", \
                                 "Codec_STBI"}
  #endif
#else
  #define BBFX_LINUX
  #define BBFX_OGRE_RENDERER "OpenGL 3+ Rendering Subsystem"
  #define BBFX_OGRE_PLUGINS  {"RenderSystem_GL3Plus", \
                               "Plugin_OctreeSceneManager", \
                               "Plugin_ParticleFX", \
                               "Codec_STBI"}
#endif

// ── Native window handle retrieval ──────────────────────────────────────────
// Encapsulated here so main.cpp has zero #ifdef.

#ifdef BBFX_WIN32
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #include <windows.h>
#endif

#include <SDL3/SDL.h>
#include <string>
#include <stdexcept>
#include <cstdint>

inline std::string getNativeWindowHandle(SDL_Window* win) {
    SDL_PropertiesID props = SDL_GetWindowProperties(win);
#ifdef BBFX_WIN32
    HWND hwnd = static_cast<HWND>(SDL_GetPointerProperty(props,
        SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr));
    if (!hwnd) {
        throw std::runtime_error("Failed to get Win32 HWND from SDL3 window");
    }
    return std::to_string(reinterpret_cast<uintptr_t>(hwnd));
#else
    const auto xwin = SDL_GetNumberProperty(props, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
    if (xwin == 0) {
        throw std::runtime_error("Failed to get X11 Window from SDL3 window");
    }
    return std::to_string(xwin);
#endif
}
