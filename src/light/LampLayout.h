#pragma once

#include "FixtureProfile.h"

#include <OgreQuaternion.h>
#include <OgreVector.h>

#include <string>
#include <utility>
#include <vector>

/// Où sont accrochés les appareils d'un nœud, et comment ils bougent. Tout se calcule : ni scène, ni horloge.
namespace bbfx::light {

const std::vector<std::string>& layoutNames();          ///< "line", "circle", "grid", "arch", "column", "fan", "wall"
const std::vector<std::string>& facingNames();          ///< "down", "front", "up", "inward", "outward"
const std::vector<std::string>& figureNames();          ///< "none", "sweep", "circle", "eight", "wave", "random"

const std::vector<std::string>& orderNames();           ///< "forward", "backward", "mirror", "center", "random"
/// Rang de chaque appareil dans cet ordre, de 0 à `count` - 1. En miroir, des bouts vers le milieu ; `center`, du milieu
/// vers les bouts : deux appareils symétriques ont alors le même.
std::vector<int> ranked(int order, int count);
/// Les mêmes rangs sans trou, pour ce qui passe de l'un au suivant ; `count` reçoit leur nombre.
std::vector<int> withoutGaps(const std::vector<int>& ranks, int& count);

struct Arrangement {
    int layout = 0, facing = 0, count = 1;
    int columns = 0;                                    ///< grille et mur ; 0 : au plus près du carré
    float spacing = 1.0f, rows = 0.0f;                  ///< mètres d'un appareil au suivant (sous 0, le premier est à l'autre bout), et d'une rangée à l'autre ; 0 : bord à bord, et comme `spacing`
    bool onEnd = false;                                 ///< un quart de tour autour de sa lumière : un tube couché se dresse
    bool operator==(const Arrangement&) const = default;
};
/// L'accroche d'un appareil, autour de son nœud, en unités de la scène.
struct Mount {
    Ogre::Vector3 place = Ogre::Vector3::ZERO;
    Ogre::Quaternion base = Ogre::Quaternion::IDENTITY; ///< de l'embase : elle regarde vers -Y, son haut vers -Z
    float tilt = 0.0f, tiltWay = 1.0f;                  ///< bascule au repos, en degrés ; sens d'un `tilt` demandé
    Ogre::Vector3 fanAxis = Ogre::Vector3::UNIT_Z;      ///< axe de l'éventail ; nul : cet appareil n'en a pas
    float across = 0.5f;                                ///< place dans l'éventail, de 0 à 1
    Ogre::Vector3 line = Ogre::Vector3::UNIT_X;         ///< axe de la vrille : la ligne de la disposition, ou son rayon
};
std::vector<Mount> hang(const FixtureProfile& profile, const Arrangement& how);

/// Sens d'un faisceau, dans le repère de l'embase, pour ce panoramique et cette bascule en degrés.
Ogre::Vector3 wayOf(float pan, float tilt);
/// L'inverse : panoramique et bascule qui visent `way`, au plus près de `from` et dans la course de l'appareil (0 : libre).
std::pair<float, float> aimed(const Ogre::Vector3& way, float from, const Moves& moves);

/// Écart de panoramique et de bascule d'une figure, au tour `turn` (compté depuis le début), pour l'appareil `lamp`.
/// `tilt` : bascule où elle se dessine ; le panoramique s'ouvre d'autant plus qu'elle est faible, pour qu'un cercle reste rond.
std::pair<float, float> figureAt(int figure, double turn, int lamp, float size, float tilt);

/// Un moteur : il part, file à sa vitesse, freine avant d'arriver.
struct Motor {
    float at = 0.0f, speed = 0.0f;
    /// `fastest` en degrés par seconde ; 0 : arrivé tout de suite.
    void go(float target, float fastest, float seconds);
    void jump(float target) { at = target; speed = 0.0f; }
};

/// Les éclats d'une lampe. Leur nombre ne dépasse jamais la vitesse demandée, même quand elle change à chaque image : c'est
/// ce qui tient la limite du pupitre. À vitesse tenue, une lampe en avance ralentit pour rejoindre les autres ; elle n'accélère jamais.
class Flasher {
public:
    /// Vrai : allumée à ce moment, en secondes, pour `speed` éclats par seconde ; à 0, elle reste allumée.
    bool isLit(double moment, double speed);
private:
    double mMoment = 1e18, mSpeed = 0.0, mTurn = 0.0;
};

} // namespace bbfx::light
