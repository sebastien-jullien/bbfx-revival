#pragma once

#include <OgreQuaternion.h>
#include <OgreVector.h>

#include <map>
#include <optional>
#include <string>
#include <utility>

namespace Ogre { class SceneManager; class SceneNode; }

namespace bbfx {

class ShotNode;

/// Un cadrage : place, direction, focale, et ce qui dépend de la focale.
struct CameraPose {
    Ogre::Vector3 position = Ogre::Vector3(0, 0, 150);
    Ogre::Quaternion turn = Ogre::Quaternion::IDENTITY;
    float lens = 45.0f;             ///< angle vertical, en degrés
    float focus = 100.0f;           ///< distance nette
    float aperture = 0.0f;          ///< 0 : tout est net
    float shutter = 0.0f;           ///< filé, de 0 à 1

    static CameraPose between(const CameraPose& a, const CameraPose& b, float part);
};

/// La caméra du show (OBJ-360-231) : le plan en cours de chaque décor et le passage d'un plan à l'autre.
/// En travaillant, la vue de l'éditeur garde la main tant qu'aucun plan n'est lancé.
class ShowCamera {
public:
    static ShowCamera& instance();

    /// Ce plan devient celui de son décor, `late` battements après le moment prévu.
    void launch(ShotNode& shot, double late);
    void forget(const ShotNode& shot);
    /// Ce plan n'est pas encore lancé à ce battement : s'il conduit son décor, celui-ci revient au premier de ses plans.
    void unlaunch(const ShotNode& shot, double beat);
    /// Le plan en cours est à sa place dans le morceau : il attend avec lui pendant la pause.
    void hold();
    /// Une partie rejouée part de ce battement. Un plan que la partition lance reprend sa place juste après.
    void restartAt(double beat);
    /// Comme avant le premier lancement : aucun plan n'est lancé.
    void rest();
    void forgetScene(Ogre::SceneManager* scene) { mRigs.erase(scene); if (mLastScene == scene) mLastScene = nullptr; }

    /// Place la caméra de chaque décor. `live` : lecture en cours ; `watched` : spectacle ou export,
    /// où la vue de l'éditeur n'a jamais la main.
    void update(bool live, bool watched, float dt);

    /// La vue de l'éditeur a la main, ou le show.
    bool isFree() const { return mFree; }
    void setFree(bool free) { mFree = free; }
    /// Plan qui conduit ce décor, ou nul.
    const ShotNode* getShot(Ogre::SceneManager* scene) const;
    /// Le plan lancé en dernier et le battement où il en est ; vide quand la vue de l'éditeur a la main.
    std::optional<std::pair<std::string, double>> getShown() const;
    /// Nombre de plans lancés depuis le départ.
    unsigned getLaunches() const { return mLaunches; }

private:
    struct Rig {
        ShotNode* shot = nullptr;
        double beat = 0.0;              // depuis le début du plan
        double seconds = 0.0;           // la même durée, comptée au tempo de chaque instant
        bool fresh = false;             // vient d'être lancé : `beat` est déjà celui de cette image
        bool ofMusic = false;           // suit la lecture, pause comprise
        CameraPose from, shown;         // cadrage quitté, cadrage de l'image précédente
        double blend = 0.0;             // battements de passage ; 0 : coupe
        bool placed = false;            // `shown` est celui d'un plan
        Ogre::SceneNode* node = nullptr;
    };
    void give(Ogre::SceneManager* scene, Rig& rig, bool toShow);

    std::map<Ogre::SceneManager*, Rig> mRigs;
    Ogre::SceneManager* mLastScene = nullptr;
    unsigned mLaunches = 0;
    bool mFree = true, mLive = false, mWatched = false;
    double mLast = 0.0;
};

} // namespace bbfx
