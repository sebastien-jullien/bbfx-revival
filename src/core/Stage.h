#pragma once

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <OgreColourValue.h>

namespace Ogre { class SceneManager; class Camera; }

namespace bbfx {

class PostProcessStack;

/// Le décor d'une scène : ses objets, sa caméra et ses effets d'image, à part des autres.
///
/// Un nœud appartient au décor en cours au moment de sa création (`StageScope`), ou à aucun :
/// il vit alors dans le décor commun, celui des projets sans scène. Un décor existe tant qu'un
/// nœud s'en sert.
class Stage {
public:
    explicit Stage(std::string name);
    ~Stage();
    Stage(const Stage&) = delete;
    Stage& operator=(const Stage&) = delete;

    const std::string& getName() const { return mName; }
    Ogre::SceneManager* getScene() const { return mScene; }
    Ogre::Camera* getCamera() const { return mCamera; }
    /// Effets de ce décor seul ; ceux du décor commun s'appliquent à l'image finie.
    PostProcessStack& getEffects() const { return *mEffects; }
    /// Un décor endormi n'est ni calculé ni dessiné (OBJ-360-131).
    bool isAwake() const { return mAwake; }
    /// Un nœud vient d'y entrer : le dessiner d'avance prépare ses matériaux et ses modèles.
    void needsWarming() { mToWarm = kWarmFrames; }

    Ogre::ColourValue background = Ogre::ColourValue::Black;

    /// Décor des nœuds en cours de création ou de calcul ; nul pour le décor commun.
    static const std::shared_ptr<Stage>& current() { return *sCurrent; }
    /// Le décor commun, pour StageScope.
    static const std::shared_ptr<Stage>& common();
    /// Prévenu juste avant qu'un décor disparaisse : ses outils de travail partent d'abord.
    static std::function<void(const Stage&)> sGoing;

private:
    friend class Stages;
    friend class StageScope;
    static constexpr int kWarmFrames = 3;

    std::string mName;
    Ogre::SceneManager* mScene = nullptr;
    Ogre::Camera* mCamera = nullptr;
    std::unique_ptr<PostProcessStack> mEffects;
    bool mAwake = false;
    int mToWarm = 0;

    static const std::shared_ptr<Stage>* sCurrent;
};

/// Le temps d'un bloc, les nœuds se créent et se calculent dans ce décor.
class StageScope {
public:
    explicit StageScope(const std::shared_ptr<Stage>& stage) : mBefore(Stage::sCurrent) { Stage::sCurrent = &stage; }
    ~StageScope() { Stage::sCurrent = mBefore; }
    StageScope(const StageScope&) = delete;
    StageScope& operator=(const StageScope&) = delete;
private:
    const std::shared_ptr<Stage>* mBefore;
};

/// Passage d'un décor à l'autre.
struct StageTransition {
    std::string kind = "cut";       ///< un des noms de `transitionNames()`
    double beats = 0.0;
    std::string mask;               ///< texture du passage par masque
};

/// Tous les décors, et celui qui est à l'image.
class Stages {
public:
    static Stages& instance();

    /// Le décor de ce nom, créé s'il n'existe pas.
    std::shared_ptr<Stage> get(const std::string& name);
    std::shared_ptr<Stage> find(const std::string& name) const;
    std::vector<std::shared_ptr<Stage>> all() const;
    void rename(const std::string& from, const std::string& to);

    // ── À l'image ── Un nom vide désigne le décor commun.
    /// Passe à ce décor, `elapsed` temps après le début du passage.
    void show(const std::string& name, const StageTransition& transition = {}, double elapsed = 0.0);
    /// État exact d'un passage, sans tenir compte de ce qui était montré (saut dans le morceau).
    void place(const std::string& from, const std::string& to, const StageTransition& transition, double elapsed);
    /// Passe à ce décor au prochain multiple de `grid` temps : 1 pour un temps, 4 pour une mesure.
    /// 0 : à l'image suivante, comme toute demande faite pendant la pause.
    void ask(const std::string& name, const StageTransition& transition, int grid);
    /// Décor demandé, tant qu'il n'est pas à l'image.
    const std::string* getAsked() const { return mAsked ? &mAsked->name : nullptr; }
    /// Un décor va disparaître : s'il est à l'image, le décor commun le remplace.
    void leave(const Stage* stage);
    /// Retour au décor commun, sans passage.
    void reset();
    /// Avance d'une image : `beats` temps de passage, arrivée au battement `now` si la lecture tourne.
    /// En pause, un passage du morceau attend ; celui demandé à la main se déroule.
    void advance(double beats, double now, bool playing);

    struct Mix {
        std::shared_ptr<Stage> from, to;    ///< nul : décor commun
        StageTransition how;
        double elapsed = 0.0;
        /// Avancement du passage, de 0 à 1 ; 1 quand seul `to` est montré.
        float part() const { return how.beats > 0.0 && elapsed < how.beats ? static_cast<float>(elapsed / how.beats) : 1.0f; }
    };
    const Mix& getMix() const { return mMix; }
    /// Décor à préparer pendant cette image, en dehors de ceux qui sont montrés.
    const std::shared_ptr<Stage>& getWarming() const { return mWarming; }
    bool isWarming() const;

private:
    struct Asked { std::string name; StageTransition how; int grid; double beat = -1.0; };
    void wake();

    std::map<std::string, std::weak_ptr<Stage>> mStages;
    Mix mMix;
    bool mOfMusic = false;              // le passage en cours suit la lecture
    std::unique_ptr<Asked> mAsked;
    std::shared_ptr<Stage> mWarming;
};

} // namespace bbfx
