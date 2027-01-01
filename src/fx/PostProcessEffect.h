#pragma once

#include "../core/Pace.h"

#include <string>
#include <map>
#include <vector>

namespace bbfx {

/// A single post-process effect in the PostProcessStack.
/// Wraps an existing OGRE material (e.g. "BBFx/Vignette") with its runtime parameters.
struct PostProcessEffect {
    std::string name;                       ///< Display name (e.g. "Vignette")
    std::string materialName;               ///< OGRE material name (e.g. "BBFx/Vignette")
    std::string fragShader;                 ///< Fragment shader filename (e.g. "vignette.frag")
    std::map<std::string, float> params;    ///< Uniform name → value overrides
    bool enabled = true;
    /// Seconde image que lit son programme, d'après le nom qu'il lui donne.
    enum class Second { None, PrevFrame, OwnFrame, Depth };
    Second second = Second::None;           ///< image finie d'avant, sa propre image d'avant, ou distance des points
    int order = 0;                          ///< Sort key for chaining order
    Pace pace;                              ///< sa vitesse change sans que l'image saute
    double run = 0.0;                       ///< chemin parcouru à cette vitesse
    bool asBefore = false;                  ///< calculé comme avant la 3.9 (projets de l'époque)

    /// Parse uniform float declarations from a fragment shader source string.
    /// Returns parameter names (excluding tex0 and time which are auto-bound).
    static std::vector<std::string> parseUniforms(const std::string& fragSource);

};

/// Catalogue entry describing an available post-process effect.
struct PostProcessCatalogueEntry {
    std::string name;           ///< Display name (e.g. "Bloom")
    std::string materialName;   ///< OGRE material name (e.g. "BBFx/Bloom")
};

/// Matériau d'un effet, d'après son nom ; les noms d'avant la 3.5 sont reconnus.
std::string effectMaterial(const std::string& name);

/// Returns the complete list of available BBFx post-process effects.
std::vector<PostProcessCatalogueEntry> getAvailableEffects();

} // namespace bbfx
