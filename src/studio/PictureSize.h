#pragma once

#include "../core/Language.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>

namespace bbfx {

/// Taille de l'image calculée, choisie dans l'Output Manager (OBJ-362-101).
struct PictureSize {
    uint32_t width = 0, height = 0;
    uint64_t pixels() const { return static_cast<uint64_t>(width) * height; }

    struct Choice { const char* name; const char* label; uint32_t width, height; };
    /// `name` est gardé dans les réglages ; une taille à zéro se calcule.
    static constexpr std::array<Choice, 6> kChoices = {{
        {"auto", trLater("Automatic"), 0, 0},
        {"window", trLater("Same as the BBFx window"), 0, 0},
        {"720p", "720p (1280 x 720)", 1280, 720},
        {"1080p", "1080p (1920 x 1080)", 1920, 1080},
        {"1440p", "1440p (2560 x 1440)", 2560, 1440},
        {"4K", "4K (3840 x 2160)", 3840, 2160}}};

    /// Un nom inconnu vaut « auto ».
    static const Choice& choice(const std::string& name) {
        const auto found = std::find_if(kChoices.begin(), kChoices.end(), [&](const Choice& c) { return name == c.name; });
        return found == kChoices.end() ? kChoices.front() : *found;
    }

    PictureSize scaled(float by) const {
        return {static_cast<uint32_t>(static_cast<float>(width) * by), static_cast<uint32_t>(static_cast<float>(height) * by)};
    }

    /// Même forme, au plus 1920 sur 1080, debout comme couchée.
    PictureSize atMost1080p() const {
        if (!width || !height) return *this;
        const float by = std::min(1920.0f / static_cast<float>(std::max(width, height)), 1080.0f / static_cast<float>(std::min(width, height)));
        return by < 1.0f ? scaled(by) : *this;
    }

    /// `window` : la fenêtre de BBFx ; `output` : la plus grande sortie ouverte, à zéro sans sortie ;
    /// `scale` : le réglage Render scale, qui ne change rien à une taille choisie.
    static PictureSize wanted(const std::string& name, PictureSize window, PictureSize output, float scale) {
        const auto& chosen = choice(name);
        if (chosen.width) return {chosen.width, chosen.height};
        // Une petite sortie ne rend pas la vue 3D plus floue : la plus fine des deux tailles l'emporte.
        const PictureSize limited = output.atMost1080p();
        const bool follow = &chosen == &kChoices.front() && limited.pixels() > window.pixels();
        return (follow ? limited : window).scaled(scale);
    }
};

} // namespace bbfx
