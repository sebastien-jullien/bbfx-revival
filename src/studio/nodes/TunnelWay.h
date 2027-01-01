#pragma once

#include <OgreQuaternion.h>
#include <OgreVector.h>

#include <array>
#include <functional>
#include <string>
#include <vector>

namespace bbfx {

/// Le trajet d'un tunnel sans fin. Tout se calcule depuis la place de la vue : rien n'est retenu d'une image à
/// l'autre, sauf la distance des embranchements quand elle change en route ; la même place rend toujours la même
/// allure, et la vue reste à l'origine — donc sans perte de précision, même après des heures de route.
///
/// Un embranchement : la voie du milieu continue tout droit, chaque branche s'en écarte d'un côté. Tant qu'elles se
/// touchent, leurs anneaux sont dans le même plan ; ce qui est dans l'autre conduit se reconnaît alors exactement.
class TunnelWay {
public:
    struct Settings {
        std::string path = "straight";      ///< straight, curve, helix, coaster, chance
        float bend = 0.0f;                  ///< de 0 à 1
        double bendLength = 640.0;          ///< longueur d'un virage
        double turned = 0.0;                ///< virages passés à la place de la vue
        int seed = 1;
        double forkEvery = 0.0;             ///< distance entre deux embranchements ; 0 : aucun
        float reach = 50.0f;                ///< de l'axe au point le plus lointain de la paroi
        double unit = 40.0;                 ///< les embranchements commencent sur un multiple de cette longueur
    };
    /// Un anneau de la paroi, vu depuis la place de la vue, qui regarde vers -Z.
    struct Ring {
        double at = 0.0;                    ///< place le long du trajet
        Ogre::Vector3 place = Ogre::Vector3::ZERO;
        Ogre::Quaternion turn = Ogre::Quaternion::IDENTITY;
        float wide = 1.0f;                  ///< élargissement, là où l'anneau coupe son conduit de biais
        float apart = 0.0f;                 ///< de cet axe à celui de l'autre branche, dans le plan de l'anneau
        bool forking = false;
    };
    using Conduit = std::vector<Ring>;
    /// Côté pris à un embranchement : -1 à gauche, 1 à droite.
    using Side = std::function<int(long long)>;

    /// `here` : la place de la vue ; `behind` et `ahead` : ce qu'on voit du trajet. Vrai si les embranchements ont été recomptés.
    bool set(const Settings& settings, double here, double behind, double ahead);
    /// Le trajet repart d'ailleurs : les embranchements se recomptent depuis le départ.
    void restart() { mRings = kNever; }
    bool hasForks() const { return mEvery > 0; }
    double getForkLength() const { return mWidth; }
    /// Numéro du tronçon où l'on est, et où commence l'embranchement qui l'ouvre.
    long long periodOf(double at) const;
    double entryOf(long long n) const { return mUnit * static_cast<double>(mTurnAt + (n - mTurn) * (n >= mTurn ? mEvery : mBefore)); }

    /// Les conduits vus depuis `here` : le premier est celui qu'on suit. Un anneau tous les `step`, toujours aux mêmes places.
    std::vector<Conduit> trace(double here, double behind, double ahead, double step, const Side& side) const;
    /// La place `lead` plus loin sur le conduit suivi, tournée vers la suite.
    Ring ahead(double here, double lead, const Side& side) const;
    /// Avancée dans un embranchement, de 0 à 1 ; 0 ailleurs.
    float forking(double here) const;

private:
    /// Où l'on est sur la voie : `turn` × `facing(at)` est l'orientation du conduit.
    struct Walker { double at; Ogre::Vector3 place; Ogre::Quaternion turn; };

    Ogre::Quaternion facing(double at) const;
    double bent(double at) const;                                   // place dans les virages, arrêtée aux embranchements
    Ogre::Vector3 along(double from, double to) const;
    bool space(long long wanted, double behind, double ahead);
    bool forksAt(long long period) const { return mEvery > 0 && period != 0; }
    float angleAt(double inside) const;                             // écart d'une branche, en radians
    float planeAt(double inside) const;                             // ce dont ses anneaux ont déjà tourné
    Ogre::Vector3 branchAt(double inside, int side) const;
    Walker through(const Walker& start, int side) const;            // de l'entrée d'un embranchement à sa sortie
    Walker begin(double here, double from, const Side& side) const;
    Ring ringIn(const Walker& start, double at, int side) const;
    void follow(Walker walker, double end, double step, int firstSide, long long allDivide, const Side& side, std::vector<Conduit>& out) const;

    static constexpr int kSamples = 256;
    Settings mSettings;
    static constexpr double kNever = 1e18;
    double mHere = 0.0, mUnit = 40.0, mRings = kNever;              // place de la vue, longueur d'un anneau, place d'avant en anneaux
    // En anneaux : distance entre deux embranchements à partir du numéro `mTurn`, avant lui, et la place de celui-là.
    long long mEvery = 0, mBefore = 0, mTurn = 0, mTurnAt = 0, mAsked = -1;
    double mOpening = 0.0, mApart = 0.0, mWidth = 0.0, mEase = 0.0;                    // ouverture, séparation, longueur, adoucissement
    std::array<Ogre::Vector2, kSamples + 1> mBranch{};              // écart et avance le long d'une branche
};

} // namespace bbfx
