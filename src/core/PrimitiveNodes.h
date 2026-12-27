#pragma once
#include <cmath>

#include "../bbfx.h"
#include "AnimationNode.h"
#include "../studio/nodes/EntityRef.h"

#include <sol/sol.hpp>

#include <OgreRoot.h>
#include <OgreSceneManager.h>
#include <OgreAnimation.h>
#include <OgreAnimationState.h>
#include <OgreController.h>
#include <OgreControllerManager.h>

#include <chrono>

namespace Ogre { class Entity; }

namespace bbfx {

class LuaAnimationNode : public AnimationNode {
public:
    LuaAnimationNode(const string& name, sol::function update);
    ~LuaAnimationNode() override;
    void addInput(const string& name);
    void addOutput(const string& name);
    void update() override;
    void onLinkChanged() override;
    void setUpdateFunction(sol::function fn) { mUpdateHook = std::move(fn); }
    /// Appelée au départ d'une partie rejouée, avec l'instant : une fonction qui compte le temps s'y recale.
    void setRestartFunction(sol::function fn) { mRestartHook = std::move(fn); }
    void restartAt(double seconds) override;
    /// Donne au nœud le corps de sa fonction de calcul. En cas de faute, le nœud garde la
    /// fonction qu'il avait, affiche l'erreur, et rend false. Son tout premier code est
    /// conservé même fautif : il reste dans le projet.
    bool setSource(sol::state_view lua, const std::string& body);
    /// Garde un code jamais accepté sur ce PC sans l'exécuter, jusqu'à un accord (`KnownCode`).
    void holdSource(const std::string& body);
    bool isHeld() const { return mHeld; }
    const std::string& getSource() const { return mSource; }
    std::string getTypeName() const override { return mTypeName; }
    /// Un nœud du catalogue écrit en Lua (LFONode, type de plugin…) porte son propre type.
    void setTypeName(const std::string& type) { mTypeName = type; }
    /// Vrai pour un nœud créé par un script avec sa fonction : son code n'est connu que de ce
    /// script, un projet ne peut pas le garder.
    bool isScripted() const { return mScripted; }
    void setScripted(bool scripted) { mScripted = scripted; }
    /// Returns the name of the first linked target SceneObjectNode (empty if none).
    const std::string& getTargetNodeName() const { mTargetAsked = true; return mTargetNodeName; }
    /// Returns all linked target node names.
    const std::vector<std::string>& getTargetNodeNames() const { return mTargetNodeNames; }
    /// Resolves first target_entity → SceneObjectNode → OGRE SceneNode (nullptr if unlinked).
    Ogre::SceneNode* getTargetSceneNode() const;
    /// Resolves all target entities → SceneNodes.
    std::vector<Ogre::SceneNode*> getTargetSceneNodes() const;
protected:
    /// Un appel de la fonction de calcul, pour la cible courante. Rend l'erreur, vide si tout va bien.
    virtual std::string runHook();
    sol::function mUpdateHook, mRestartHook;
    std::string mSource; // Lua source code (for serialization)
    std::string mTypeName = "LuaAnimationNode";
    bool mScripted = false;
    bool mHeld = false;
    ParamSpec mSpec;
    std::string mTargetNodeName;                // first target (compat)
    mutable bool mTargetAsked = false;          // la fonction a demandé « son » objet pendant ce calcul
    std::vector<std::string> mTargetNodeNames;  // all targets
};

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

/// Plays a skeletal / vertex animation of an upstream animated mesh.
/// Connect a SceneObjectNode loading a rigged mesh (ninja, robot, fish, …) to
/// the `entity` port, pick the clip via `animation_name` (empty = first
/// available), then drive playback either by linking the `time` port
/// (absolute scrub, e.g. from RootTime/beat) or by auto-advance via `dt`*`speed`
/// when `play >= 0.5`. The list of available clips is mirrored read-only in
/// `available_animations`. Uses the OGRE entity's AnimationState (never
/// SceneManager::getAnimation — that was the v1 crash source).
class AnimationStateNode : public AnimationNode {
public:
    AnimationStateNode(const std::string& name, Ogre::SceneManager* scene);
    ~AnimationStateNode() override;
    void update() override;
    void restartAt(double seconds) override { mAccumTime = 0.0f; mCarry = static_cast<float>(seconds); }
    void cleanup() override;
    std::string getTypeName() const override { return "AnimationStateNode"; }
protected:
    Ogre::SceneManager* mScene = nullptr;
    ParamSpec mSpec;
    AnimationPort* mTimePort  = nullptr;
    AnimationPort* mDtPort    = nullptr;
    AnimationPort* mSpeedPort = nullptr;
    AnimationPort* mPlayPort  = nullptr;
    std::string mActiveAnim;     // currently-enabled clip (to disable on switch/cleanup)
    float mAccumTime = 0.0f;     // auto-advance accumulator (seconds)
    float mCarry = 0.0f;         // temps à rattraper après restartAt
    EntityRef mPreparedEntity; // entité préparée pour le hardware-skinning RTSS

    /// Resolves the upstream SceneObjectNode entity via the `entity` link.
    Ogre::Entity* resolveEntity(std::string& outNodeName);
    /// Disables the currently-active AnimationState if it still exists.
    void disableActive();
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
    int steps(float beat, float stepsPerBeat) {
        const double index = std::floor(static_cast<double>(beat) * stepsPerBeat);
        const int crossed = mReady && index > mLast ? static_cast<int>(index - mLast) : 0;
        mLast = index;
        mReady = true;
        return crossed;
    }
    void restart() { mReady = false; }
private:
    double mLast = 0.0;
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
