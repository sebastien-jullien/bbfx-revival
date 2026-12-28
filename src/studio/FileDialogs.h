#pragma once

#include <string>

struct SDL_Window;

namespace bbfx {

/// Fenêtres « Ouvrir » et « Enregistrer sous » du système. Rendent un chemin, vide si l'on renonce.
/// `filter` : paires « nom\0*.extension\0 », terminées par un second zéro.
std::string openFileDialog(SDL_Window* owner, const char* filter, const char* title);
std::string saveFileDialog(SDL_Window* owner, const char* filter, const char* title, const char* defaultName);

} // namespace bbfx
