#pragma once
#include <cmath>

#include "../bbfx.h"
#include "AnimationNode.h"
#include "Cued.h"
#include "../studio/nodes/EntityRef.h"

#include <OgreRoot.h>
#include <OgreSceneManager.h>
#include <OgreAnimation.h>
#include <OgreAnimationState.h>
#include <OgreController.h>
#include <OgreControllerManager.h>

#include <chrono>
#include <string>
#include <vector>

namespace Ogre { class Entity; }

namespace bbfx {

class AnimableValuePort : public AnimationPort {
public:
    AnimableValuePort(const string& name, const Ogre::AnimableValuePtr& target);
    ~AnimableValuePort() override;
    void setValue(Ogre::Real value) override;
protected:
    Ogre::AnimableValuePtr mTarget;
};

class AnimableObjectNode : public AnimationNode {
public:
    explicit AnimableObjectNode(Ogre::AnimableObject* animable);
};

/// Plays a skeletal / vertex animation of the linked animated meshes, each at its own place.
/// Connect a SceneObjectNode loading a rigged mesh (ninja, robot, fish, …) to
/// the `entity` port, pick the clip via `animation_name` (empty = first
/// available), then drive playback either by linking the `time` port
/// (absolute scrub, e.g. from RootTime/beat) or by auto-advance via `dt`*`speed`
/// when `play >= 0.5`. The list of available clips is mirrored read-only in
/// `available_animations`. Uses the OGRE entity's AnimationState (never
/// SceneManager::getAnimation — that was the v1 crash source).
class AnimationStateNode : public AnimationNode, public Cued {
public:
    AnimationStateNode(const std::string& name, Ogre::SceneManager* scene);
    ~AnimationStateNode() override;
    void update() override;
    void restartAt(double seconds) override;
    /// Éteint, le nœud rend à ses objets leur pose de repos ; rallumé, chacun reprend où il en était.
    void setEnabled(bool en) override;
    /// La partition la lance : elle repart de son début, déjà avancée du retard. `late` est en battements.
    void cue(double late) override;
    void cleanup() override;
    std::string getTypeName() const override { return "AnimationStateNode"; }
protected:
    Ogre::SceneManager* mScene = nullptr;
    ParamSpec mSpec;
    AnimationPort* mTimePort  = nullptr;
    AnimationPort* mDtPort    = nullptr;
    AnimationPort* mSpeedPort = nullptr;
    AnimationPort* mPlayPort  = nullptr;
    /// Un objet animé par ce nœud : son animation, et où il en est.
    struct Posed {
        EntityRef entity;
        std::string clip;
        float time = 0.0f;
    };
    std::vector<Posed> mPosed;
    float mCarry = 0.0f;         // temps à rattraper après restartAt
    bool mCued = false;          // la partition vient de la lancer

    /// Rend l'objet à sa pose de repos, s'il existe encore.
    static void rest(const Posed& one);
    /// Donne à l'objet la pose où il en est.
    static void pose(Ogre::Entity* entity, const Posed& one, bool loop);
};

class RootTimeNode : public AnimationNode {
public:
    RootTimeNode();
    ~RootTimeNode() override;
    static RootTimeNode* instance();
    void update() override;
    void reset();
    /// Image en pause : `total` et les battements ne bougent pas, `dt` reste réel et les
    /// animations continuent.
    void idle();
    void seekTo(float totalTime);     // Seek to a specific time position
    /// Place la lecture sur un battement. Un évènement posé exactement là est joué.
    void seekToBeat(float beat);
    /// Fait avancer l'horloge. `total` et les battements suivent la durée réelle ; `dt`,
    /// donné aux animations, reste sous 0,1 s.
    void advance(float seconds);
    /// Durée imposée à chaque image (export), 0 pour suivre le temps réel.
    void setFixedStep(float seconds);
    /// Se place à ce battement, négatif compris ; l'image suivante le montre exactement (export).
    void startAt(double beat);
    float getFixedStep() const { return mFixedStep; }
    Ogre::Real getTotalTime() const;
    /// Battement courant. Cumulé : changer de tempo ne le déplace pas.
    float getBeat() const { return static_cast<float>(mBeat); }
    double getExactBeat() const { return mBeat; }
    /// Battement avant la dernière avance : l'image joue ce qui se trouve entre les deux.
    float getPreviousBeat() const { return static_cast<float>(mPreviousBeat); }
    double getExactPreviousBeat() const { return mPreviousBeat; }
    /// Avance jusqu'au battement donné par un morceau : la carte son est alors l'horloge.
    void follow(double beat);
    /// Suite d'une boucle ou d'un saut calé : la lecture n'a pas été interrompue.
    void continueAt(double beat);
    /// Compteur des positions choisies (seekTo, seekToBeat, reset).
    unsigned getSeeks() const { return mSeeks; }
    /// Seul endroit où le tempo se change. Valeur nulle ou négative ignorée.
    void setBPM(float bpm);
    float getBPM() const;
    std::string getTypeName() const override { return "RootTimeNode"; }
protected:
    static RootTimeNode* sInstance;
    AnimationPort* mFrameTimePort;
    AnimationPort* mTotalTimePort;
    AnimationPort* mBeatPort;      // battement courant, cumulé
    AnimationPort* mBPMPort;       // tempo : la seule valeur du logiciel
    float mLastBPM = 120.0f;       // la remplace tant que l'entrée est nulle : horloge MIDI pas encore reçue
    AnimationPort* mBeatFracPort;  // fractional beat (0..1 sawtooth synced to beat)
    double mTotalTime = 0.0;
    double mBeat = 0.0;
    double mPreviousBeat = 0.0;
    unsigned mSeeks = 0;
    bool mHold = false;          // l'image suivante ne fait pas avancer le battement
    bool mSought = true;              // la prochaine avance joue aussi le point d'arrivée
    std::chrono::steady_clock::time_point mLastTime;
    float mFixedStep = 0.0f;
    void publishBeat();
    float frameTime(float seconds) const;   // `dt` donné aux animations
    float elapsed();                  // secondes depuis l'image précédente
};

/// Compte les pas d'une grille posée sur les battements, pour les nœuds qui avancent au tempo.
class BeatGrid {
public:
    /// Nombre de pas franchis depuis l'appel précédent. Un retour en arrière n'en compte aucun.
    /// Une autre allure change la grille : le compte repart d'ici.
    int steps(float beat, float stepsPerBeat) {
        const double index = std::floor(static_cast<double>(beat) * stepsPerBeat);
        const bool same = mReady && stepsPerBeat == mPace;
        const int crossed = same && index > mLast ? static_cast<int>(index - mLast) : 0;
        mLast = index;
        mPace = stepsPerBeat;
        mReady = true;
        return crossed;
    }
    void restart() { mReady = false; }
private:
    double mLast = 0.0;
    float mPace = 0.0f;
    bool mReady = false;
};

class AccumulatorNode : public AnimationNode {
public:
    explicit AccumulatorNode(const std::string& name = "accumulator");
    void update() override;
    std::string getTypeName() const override { return "AccumulatorNode"; }
protected:
    AnimationPort* mInput;   // delta
    AnimationPort* mSum;      // sortie accumulée
    AnimationPort* mReset;    // D8 — front montant : remet sum à min (ou 0)
    AnimationPort* mMin;      // D8 — borne basse (active si min<max)
    AnimationPort* mMax;      // D8 — borne haute (active si min<max)
    AnimationPort* mWrap;     // D8 — 0 = clamp dans [min,max], 1 = wrap modulo [min,max]
    bool mPrevReset = false;  // edge-detect du reset
};

} // namespace bbfx
