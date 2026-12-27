#pragma once

#include <OgreColourValue.h>
#include <nlohmann/json.hpp>
#include <map>
#include <optional>
#include <set>
#include <string>

namespace bbfx {

/// Couleurs et reflets d'une matière, tels que l'éditeur les règle.
struct MaterialLook {
    Ogre::ColourValue diffuse, specular, ambient, emissive;
    float shininess = 0.0f;
    bool operator==(const MaterialLook&) const = default;
};

/// Matières créées ou modifiées par l'utilisateur. Une matière est commune à toute la scène : ses
/// changements vont dans le projet, et la matière livrée revient quand on le quitte.
class MaterialEdits {
public:
    static MaterialEdits& instance();

    /// Aspect actuel d'une matière ; vide si elle n'existe pas.
    static std::optional<MaterialLook> read(const std::string& material);
    void apply(const std::string& material, const MaterialLook& look);
    /// Crée une matière. Faux si le nom est vide ou déjà pris.
    bool create(const std::string& material);
    /// Remet chaque matière comme elle était livrée et retire celles qui ont été créées.
    /// Rend vrai si des matières ont été retirées.
    bool restore();

    nlohmann::json toJson() const;
    void fromJson(const nlohmann::json& saved);

private:
    std::map<std::string, MaterialLook> mDelivered;   // aspect d'origine des matières touchées
    std::set<std::string> mCreated;
};

} // namespace bbfx
