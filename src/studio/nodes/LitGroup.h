#pragma once

#include "../../light/LightLayer.h"

#include <OgreVector.h>

#include <vector>

namespace bbfx {

class AnimationNode;
class Stage;

/// Les appareils reliés à une même couche de lumière, vus comme un seul ensemble : une onde les traverse tous, une image
/// les couvre tous.
class LitGroup {
public:
    /// L'écart entre voisins, axe par axe : celui qui revient, dont se règle la douceur d'un bord, et le plus petit, qui sépare
    /// deux files. Zéro sur un axe où ils sont tous au même niveau. `length` : la distance entre les deux plus proches.
    struct Gap { Ogre::Vector3 usual = Ogre::Vector3::ZERO, least = Ogre::Vector3::ZERO; float length = 0.0f; };
    /// Écarts d'un nœud d'appareils : d'une cellule à la suivante dans la ligne, d'une ligne à l'autre, d'un appareil à l'autre.
    struct Gaps { Gap column, row, lamp; };
    /// La part d'un nœud d'appareils : le rang de son premier appareil parmi tous, et combien ils sont.
    struct Share { int first = 0, lamps = 1; Gaps gaps; };

    /// Un appareil allumé compte dans sa scène, et dans toutes s'il est dans le décor commun. `scene` : nul, le décor commun seul.
    static bool counts(const AnimationNode& target, const Stage* scene);
    /// Relève les appareils reliés à cette couche, dans l'ordre des liens. Une fois par image, au calcul de la couche.
    void gather(const AnimationNode& layer);
    /// Un nœud d'appareils demande sa lumière : ce sont ses places du moment qui comptent, avec les appareils de la scène en
    /// cours (`Stage::current`) et ceux du décor commun.
    Share enter(const std::vector<light::CellSite>& sites);

    bool isEmpty() const { return mLow.x > mHigh.x; }
    /// Étendue des cellules, élargie d'un demi-écart de chaque côté : chacune occupe sa case.
    const Ogre::Vector3& low() const { return mLow; }
    const Ogre::Vector3& high() const { return mHigh; }
    int lamps() const { return mLamps; }
    /// Le plus petit écart entre deux cellules, sur chaque axe.
    const Ogre::Vector3& step() const { return mStep; }
    /// Les plus grands appareils : cellules en largeur et en hauteur.
    int columns() const { return mColumns; }
    int rows() const { return mRows; }

private:
    /// L'écart entre des places, refait seulement quand l'une d'elles bouge.
    struct Spacing {
        std::vector<Ogre::Vector3> places;
        Gap gap;
        void take(const std::vector<Ogre::Vector3>& now);
    };
    struct Part {
        const light::LightTarget* target = nullptr;
        const std::vector<light::CellSite>* sites = nullptr;    // pour reconnaître qui demande ; jamais relu
        Ogre::Vector3 first, last;                              // d'une cellule du bord à l'autre
        Ogre::Vector3 low, high, step;
        Spacing lampSpacing;
        Gaps gaps;
        int lamps = 0, columns = 1, rows = 1;
    };
    void take(const Stage* scene);
    void measure(Part& part, const std::vector<light::CellSite>& sites);
    void relate();
    void settle(Part& part) const;
    void unite();

    const AnimationNode* mLayer = nullptr;      // la couche qui la tient
    const Stage* mScene = nullptr;              // pour laquelle les appareils sont comptés
    std::vector<Part> mParts;
    unsigned long mSeen = ~0ul;                 // graphe d'où vient la liste
    bool mStrangers = false;                    // une liste inconnue y a été ajoutée
    std::vector<Ogre::Vector3> mPlaces;         // milieux des appareils d'un nœud, puis des nœuds
    Spacing mPartSpacing;                       // d'un nœud à l'autre
    Gap mBetween;                               // le même, et celui des appareils des autres nœuds s'il est plus petit
    Ogre::Vector3 mLow = Ogre::Vector3(1.0f), mHigh = Ogre::Vector3(-1.0f);
    Ogre::Vector3 mStep = Ogre::Vector3(1.0f);
    int mLamps = 0, mColumns = 1, mRows = 1;
};

} // namespace bbfx
