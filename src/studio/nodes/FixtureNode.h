#pragma once

#include "../../core/NodeSettings.h"
#include "../../core/Pace.h"
#include "../../light/FixtureSignal.h"
#include "../../light/LampLayout.h"
#include "../../light/LightLayer.h"
#include "../../light/LightOutput.h"
#include "../render/FixtureBodies.h"

#include <memory>
#include <string>
#include <vector>

namespace Ogre { class SceneManager; }

namespace bbfx {

/// Des appareils de lumière d'un même modèle, posés dans la scène et reliés à leurs canaux DMX.
///
/// À chaque image : la place et la visée de chacun, les couches reliées à `light`, le pupitre, puis la même valeur va à
/// l'image (`LightOutput`, corps) et au câble (`DmxUniverses`). Avec `source` = `network`, le chemin inverse : les canaux
/// reçus conduisent l'image.
class FixtureNode : public AnimationNode, public light::LightTarget {
public:
    FixtureNode(const std::string& name, Ogre::SceneManager* scene);
    ~FixtureNode() override;
    void update() override;
    void cleanup() override;
    void setEnabled(bool en) override;
    void setUserVisible(bool v) override;
    void restartAt(double seconds) override;
    void rebuildFromParams() override { takeProfile(); }
    std::string getTypeName() const override { return "FixtureNode"; }

    static constexpr int kMostLamps = 128;              ///< par nœud
    static constexpr int kMostInScene = 500;            ///< dans une scène et le décor commun ensemble

    // ── Cible des couches ──
    const std::vector<light::CellSite>& sites() const override;
    int lampCount() const override;

    // ── Le parc : panneau Lights, feuille de patch, projet ──
    const light::FixtureProfile& getProfile() const { return *mProfile; }
    const light::Mode& getMode() const { return *mMode; }
    /// Faux si la fiche n'existe pas : un appareil simple la remplace.
    bool isKnown() const { return mKnown; }
    /// L'adresse de chaque appareil, automatique ou non.
    const std::vector<light::Address>& getAddresses() const;
    bool isAddressed() const;                           ///< faux : son adresse suit celle des autres
    const light::LightOutput& getOutput() const { return mOutput; }
    /// Ce que fait chaque appareil cette image, pupitre non compris.
    const std::vector<light::LampState>& getStates() const { return mStates; }
    /// Où en est chacun : ses moteurs suivent à leur vitesse.
    const std::vector<FixturePose>& getPoses() const { return mPoses; }
    /// Sa scène est à l'image, ou elle y arrive ou en part.
    bool isOnPicture() const;
    /// Un fondu qui parcourt la scène commence : chaque lampe garde ce qu'elle montre jusqu'à ce qu'il l'atteigne. `goesOut` : il
    /// l'éteint alors, et le nœud ne le sera qu'à la fin.
    void holdShown(bool goesOut = false);
    /// Le look de ce fondu vient d'allumer ce nœud : chaque lampe s'allume quand il l'atteint.
    void comeIn() { mComesIn = true; }
    /// Combien de rangs ses appareils occupent dans une couche : deux symétriques partagent le leur.
    int rankCount() const { sites(); return mPlaceCount; }
    /// Les fiches qu'emploie le projet, une fois chacune : il en garde une copie.
    static std::vector<light::FixtureProfile> profilesInUse();
    /// Refait les adresses de tout le parc si un appareil a changé.
    static void patchAll();

private:
    struct Asked { const void* profile = nullptr; std::string mode; int count = 0, universe = 1, channel = 0; bool operator==(const Asked&) const = default; };
    Asked asked() const;
    void prepare();                                     // fiche, accroches, adresses
    void takeProfile();
    void hideUseless();
    void move(float seconds, bool told);                // visée, moteurs, corps, places des cellules
    void paintFor(const std::shared_ptr<Stage>& scene, std::vector<light::CellPaint>& paint);     // les couches de cette scène et du décor commun
    void askShow(float seconds);                        // couches, puis ce que fait chaque appareil
    void askNetwork();                                  // ce qu'une console lui demande
    void give(float weight);                            // les canaux
    void light(float seconds);                          // l'image
    float arrived(int lamp, const Ogre::Vector3& place);    // part du nouveau look sur cette lampe
    void startOver();                                   // rien à suivre de ce qui était montré
    struct Force { float surface, air; };               // sur ce qu'il éclaire ; combien son trait se voit en plus dans la brume
    Force forceFor(float degrees, float share) const;
    bool isShown() const { return mEnabled && mUserVisible; }

    Ogre::SceneManager* mScene;
    ParamSpec mSpec;
    std::unique_ptr<ColorSetting> mColor;

    std::shared_ptr<const light::FixtureProfile> mProfile;
    const light::Mode* mMode = nullptr;
    light::FixtureSignal mSignal;
    std::string mWanted;                                // fiche demandée quand `mProfile` a été prise
    bool mKnown = false;
    unsigned mListedAt = 0;                             // état de la bibliothèque quand la liste a été prise
    std::vector<int> mGoboLayers;                       // rang dans la planche de motifs, par motif de la fiche
    std::vector<Ogre::Vector3> mTints;                  // teinte linéaire d'une lampe blanche, du plus sombre au plus clair

    light::Arrangement mHow;
    std::vector<light::Mount> mMounts;
    std::vector<light::Address> mAddresses;
    Asked mAsked;                                       // ce dont dépendent les adresses
    static unsigned long sPatched;                      // état du graphe au dernier rangement du parc
    int mAllowed = kMostLamps;                          // appareils que la limite de la scène laisse à ce nœud

    int mOrder = -1;
    std::vector<int> mRanks, mPlaces;                   // rang de chaque appareil dans une figure ; le même sans trou, pour les couches
    int mPlaceCount = 0;                                // nombre de rangs sans trou
    std::vector<light::LampState> mStates, mLeavingStates, mPlainStates;    // du moment ; du look d'avant ; du moment, sans repérage ni éclat
    std::vector<light::Motor> mPans, mTilts;
    std::vector<float> mAimed;                          // panoramique visé, sans l'écart de la figure
    std::vector<FixturePose> mPoses;
    std::vector<light::CellSite> mSites, mRanked;
    int mRankedFrom = -1, mRankedOf = -1;
    std::vector<light::CellPaint> mPaint, mPaintBefore; // de la scène à l'image ; de celle qui s'en va
    std::vector<Ogre::Vector3> mCells, mLeavingCells, mPlainCells;          // couleurs demandées, telles qu'affichées ; comme les états
    std::vector<float> mAirs, mLeavingAirs;             // force de chaque trait dans l'air
    std::vector<Ogre::Vector3> mHeld, mGlow;            // rémanence demandée, chaleur du filament
    std::vector<light::FixtureSignal::Value> mValues;
    bool mFresh = true;                                 // rien à suivre : moteurs et lampes sont déjà où on les veut
    int mNewFrom = kMostLamps;                          // à partir de ce rang aussi : on vient de les ajouter
    bool mGoesOut = false, mComesIn = false;            // le fondu en cours éteint ce nœud, ou l'a allumé
    unsigned long mLastImage = 0;                       // dernière image où sa scène était montrée

    Pace mPace, mRoam, mGoboPace, mPrismPace;
    std::vector<light::Flasher> mFlashers;              // un par appareil
    std::vector<Pace> mGoboSpins, mPrismSpins;          // réseau : chacun tourne à sa vitesse
    float mGoboTurned = 0.0f, mPrismTurned = 0.0f;      // radians
    light::LightOutput mOutput;
    bool mListed = false;
    std::unique_ptr<FixtureBodies> mBodies;
    std::string mProblem;                               // ce que disent les corps, déjà montré
};

} // namespace bbfx
