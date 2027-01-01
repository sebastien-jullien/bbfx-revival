#pragma once

#include <nlohmann/json.hpp>

#include <OgreVector.h>

#include <map>
#include <string>
#include <vector>

namespace bbfx {

class AnimationNode;

/// Les looks du projet : l'état de tous les appareils, rappelé par son nom depuis un pad, la partition ou l'OSC (`look:Nom`).
///
/// Un look garde les réglages des nœuds d'appareils et des couches (motifs, images, groupes), sauf ce qu'un lien conduit et
/// sauf l'installation : modèle, nombre, place, adresses. Nombres et couleurs fondent ; un choix bascule au milieu.
class LightLooks {
public:
    static LightLooks& instance();
    std::vector<std::string> names() const;
    void store(const std::string& name);
    /// Faux si ce look n'existe pas. `travels` faux : son fondu ne parcourt pas la scène, il ne dépend donc pas de ce qui est à
    /// l'image. C'est ce qu'il faut pour se placer au milieu d'un morceau.
    bool recall(const std::string& name, double beats, bool travels = true);
    void remove(const std::string& name);
    void rename(const std::string& from, const std::string& to);
    void advance(double beats);                                 ///< une image : fait avancer les fondus
    void clear();
    nlohmann::json save() const;
    /// Remplace la liste. Un fondu en cours va jusqu'au bout.
    void load(const nlohmann::json& saved);

    /// Un look garde des réglages sous ce nom de nœud.
    bool knowsNode(const std::string& node) const;
    /// Un nœud change de nom : les looks le suivent. Ce qu'ils gardaient d'un ancien nœud du même nom s'en va.
    void renameNode(const std::string& from, const std::string& to);
    bool isFading() const { return mLeft > 0.0; }
    /// Chaque lampe passe de ce qu'elle montrait au nouveau look, à la part que dit `partAt`.
    bool isCrossing() const { return mTravel != 0 && mLeft > 0.0; }

    /// Le fondu d'un look peut parcourir la scène : "together", "right", "left", "center", "edges", "up", "down".
    static const std::vector<std::string>& travelNames();
    const std::string& getTravel(const std::string& name) const;
    void setTravel(const std::string& name, const std::string& travel);
    /// Part du nouvel état à cette place de la scène, de 0 à 1 ; 1 hors d'un tel fondu.
    float partAt(const Ogre::Vector3& place) const;

private:
    using Values = std::map<std::string, nlohmann::json>;       // un réglage et sa valeur
    struct Look {
        std::string name, travel = "together";
        std::map<std::string, Values> nodes;
    };
    /// Un réglage en route. `size` 0 : il bascule d'un coup.
    struct Step {
        std::string node, setting;
        int size = 0;
        float from[3] = {}, to[3] = {};
        nlohmann::json value;
        bool done = false, last = false;                        // `last` : à la fin du fondu seulement
    };
    Look* find(const std::string& name);
    const Look* find(const std::string& name) const { return const_cast<LightLooks*>(this)->find(name); }
    static Values read(AnimationNode& node);
    static void write(AnimationNode& node, const std::string& setting, const nlohmann::json& value);
    void apply(float part);

    std::vector<Look> mLooks;
    std::vector<Step> mSteps;
    double mBeats = 0.0, mLeft = 0.0;
    int mTravel = 0;                                            // du fondu en cours ; un de plus que les sens : toutes ensemble, de ce que chacune montre
    Ogre::Vector3 mLow = Ogre::Vector3::ZERO, mHigh = Ogre::Vector3::ZERO;
};

} // namespace bbfx
