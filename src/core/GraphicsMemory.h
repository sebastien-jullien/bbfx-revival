#pragma once

#include <optional>

namespace bbfx {

/// Mémoire de la carte graphique : ce que BBFx occupe, et ce que Windows lui accorde, en mégaoctets.
struct GraphicsMemory {
    float used = 0.0f, budget = 0.0f;
};

/// Relevé à cet instant, donné par Windows quelle que soit la marque de la carte ; vide s'il ne sait pas.
std::optional<GraphicsMemory> graphicsMemory();

} // namespace bbfx
