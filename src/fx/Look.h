#pragma once

#include <OgreVector.h>
#include <nlohmann/json.hpp>

#include <map>
#include <string>
#include <vector>

namespace bbfx {

/// Un réglage du rendu final : exposition, halo, couleurs, grain…
struct LookSetting { const char* name; const char* label; float start, low, high; const char* tip; };
const std::vector<LookSetting>& lookSettings();
const LookSetting* findLookSetting(const std::string& name);

/// Une ambiance : comment teinter les ombres, les tons moyens et les lumières.
struct Mood {
    const char* id;                 ///< nom écrit dans les projets
    const char* label;
    Ogre::Vector3 shadows, mids, lights;
    float contrast, saturation, fade;
};
/// La première est neutre ; les autres sont livrées avec BBFx.
const std::vector<Mood>& moods();
/// Mélange de deux ambiances voisines : 2,5 est à mi-chemin entre la deuxième et la troisième.
Mood moodAt(float number);
/// Rang d'une ambiance d'après son nom, 0 si elle n'existe pas.
int moodNumber(const std::string& id);

/// Tous les réglages du rendu final d'un décor.
struct Look {
    std::map<std::string, float> values;        ///< seulement ceux qui changent
    std::string table;                          ///< table de couleurs : fichier .cube ou bande .png

    float get(const std::string& name) const;
    nlohmann::json toJson() const;
    static Look fromJson(const nlohmann::json& block);
};

/// Ce que la caméra ajoute à l'image : mise au point et filé de mouvement.
struct Lens {
    float aperture = 0.0f;          ///< 0 : tout est net
    float focus = 100.0f;           ///< distance nette, en unités de la scène
    float motionBlur = 0.0f;        ///< part de l'image où l'obturateur reste ouvert, de 0 à 1
};

/// Matériau fictif de l'effet « Look » : le rendu final propre à une scène.
inline constexpr const char* kLookMaterial = "BBFx/Look";

} // namespace bbfx
