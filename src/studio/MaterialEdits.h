#pragma once

#include <OgreColourValue.h>
#include <nlohmann/json.hpp>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace bbfx {

/// Ce qu'une matière physique a de plus (matter::settings) : métal, rugosité, relief, images…
struct PhysicalLook {
    std::vector<float> values;                  ///< dans l'ordre de matter::settings()
    Ogre::ColourValue second;                   ///< seconde couleur du motif, et sa force
    int pattern = 0;                            ///< rang dans matter::patterns()
    std::vector<std::string> pictures;          ///< dans l'ordre de matter::pictures()
    bool operator==(const PhysicalLook&) const = default;
};

/// Couleurs et reflets d'une matière, tels que l'éditeur les règle.
struct MaterialLook {
    Ogre::ColourValue diffuse, specular, ambient, emissive;
    float shininess = 0.0f;
    std::optional<PhysicalLook> physical;       ///< alors seules la couleur et la lumière émise servent encore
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
    /// Matière physique toute simple, à prendre comme départ.
    static constexpr const char* kPhysical = "BBFx/PlainMatter";
    /// Crée une matière, copie de `from` ou classique et vide. Faux si le nom est vide ou déjà pris.
    bool create(const std::string& material, const std::string& from = {});
    bool isCreated(const std::string& name) const { return findCreated(name) != nullptr; }
    /// Remet chaque matière comme elle était livrée et retire celles qui ont été créées.
    /// Rend vrai si des matières ont été retirées.
    bool restore();

    nlohmann::json toJson() const;
    /// Remet les matières d'un projet. Rend ce qui n'a pas pu l'être, une phrase par matière.
    std::vector<std::string> fromJson(const nlohmann::json& saved);
    /// Retire une matière créée ici ; sans effet sur les autres.
    void remove(const std::string& material);

private:
    void place(const nlohmann::json& entry);
    std::vector<nlohmann::json> mWaiting;             // matières introuvables, écrites telles quelles : leur plugin peut revenir
    std::map<std::string, MaterialLook> mDelivered;   // aspect d'origine des matières touchées
    struct Created { std::string name, from; };
    std::vector<Created> mCreated;                    // dans l'ordre de leur création
    const Created* findCreated(const std::string& name) const;
};

} // namespace bbfx
