#pragma once

#include "../../light/FixtureProfile.h"

#include <OgreQuaternion.h>
#include <OgreVector.h>

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace Ogre { class SceneManager; class SceneNode; }

namespace bbfx {

/// Où est chaque pièce d'un appareil.
struct FixturePose { Ogre::Vector3 place; Ogre::Quaternion base; float pan = 0.0f, tilt = 0.0f; bool laid = false; };  ///< accroche, orientation, degrés ; couché au sol, sans son accroche

/// Les corps d'un nœud d'appareils : une pièce, un dessin, quel que soit leur nombre.
///
/// Trois parties d'un maillage ne se montrent que dans certaines poses. `clamp`, le collier : appareil suspendu.
/// `low`, le bas d'un étrier fermé : la tête ne regarde pas à travers. `sling`, les élingues d'un panneau à plat :
/// suspendu, tête vers le sol.
class FixtureBodies {
public:
    explicit FixtureBodies(Ogre::SceneManager& scene);
    ~FixtureBodies();
    void take(const light::Body& body);                 ///< change de modèle
    void place(const std::vector<FixturePose>& poses);
    void show(bool shown);
    /// Centre de la lentille, sens et haut du faisceau pour une pose.
    static void aim(const light::Body& body, const FixturePose& pose, Ogre::Vector3& lens, Ogre::Vector3& way, Ogre::Vector3& up);

    /// Le nœud de scène qui porte les corps, à l'origine du décor : pour la mesure des temps (`Meter::own`).
    Ogre::SceneNode* getNode() const;
    /// Ce qui manque pour montrer le corps demandé ; vide si tout va bien.
    const std::string& getProblem() const;
    std::size_t getTriangles() const;                   ///< d'un seul appareil
private:
    struct Own;
    std::unique_ptr<Own> mOwn;
};

} // namespace bbfx
