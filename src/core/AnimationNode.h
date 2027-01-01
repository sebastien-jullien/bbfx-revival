#pragma once

#include "../bbfx.h"
#include "AnimationPort.h"
#include "ParamSpec.h"
#include <map>
#include <memory>
#include <optional>
#include <set>

namespace Ogre { class SceneManager; }

namespace bbfx {

class AnimationNode; // forward
class NodeSettings;
class Stage;

class AnimationNodeListener {
public:
    virtual ~AnimationNodeListener() = default;
    /// Un nœud déjà inscrit vient de recevoir un port (nombre de sorties variable).
    virtual void notifyPortAdded(AnimationPort* /*port*/) {}
    virtual void notifyPortRemoved(AnimationPort* /*port*/) {}
};

class AnimationNode {
public:
    AnimationNode();
    explicit AnimationNode(const string& name);
    virtual ~AnimationNode();

    const string& getName() const;
    virtual std::string getTypeName() const { return "AnimationNode"; }

    using Ports = std::map<string, AnimationPort*>;
    const Ports& getInputs() const;
    const Ports& getOutputs() const;
    Ports& getInputs();
    Ports& getOutputs();

    virtual void update();

    /// Le calcul d'une image : suit l'entrée `enabled`, puis appelle update() si le nœud est
    /// actif. L'Animator l'appelle une fois par image sur chaque nœud, même inactif, pour
    /// qu'un lien puisse le rallumer. Une exception reste sur le nœud : elle s'affiche comme
    /// son erreur et disparaît au premier calcul réussi ; le reste du graphe continue.
    void tick();

    /// Reads the universal `enabled` input port (>= 0.5 → enabled) and calls
    /// setEnabled() if the state changed. Safe to call on disabled nodes.
    /// Ce port est la seule source de l'état actif (OBJ-353-307) : un projet, une
    /// annulation ou un lien n'ont que lui à rétablir.
    void syncEnabledFromPort();

    /// Appelé quand les réglages viennent d'être rétablis en bloc (projet, annulation,
    /// preset) : un nœud dont les ports dépendent d'un réglage les crée ici, avant que les
    /// liens ne soient posés.
    virtual void rebuildFromParams() {}

    /// Une partie rejouée (export) part de cet instant : ce qui avance tout seul s'y recale, et deux exports de la même
    /// partie donnent les mêmes images.
    virtual void restartAt(double /*seconds*/) {}
    /// Juste avant : un compte (image atteinte, mots passés à la main) est gardé, puis repart de zéro. Appelée deux fois de
    /// suite, elle garde le premier.
    virtual void holdCount() {}
    /// Retour au direct : il retrouve le compte gardé.
    virtual void giveCountBack() {}

    /// Enable/disable the node. Disabled nodes skip update() and appear grayed out in the editor.
    bool isEnabled() const { return mEnabled; }
    /// Écrit aussi le port `enabled`. Une classe qui réagit au changement appelle d'abord
    /// cette version.
    virtual void setEnabled(bool en);

    /// User-controlled visibility (distinct from enable). Affects OGRE rendering only, not DAG.
    bool isUserVisible() const { return mUserVisible; }
    virtual void setUserVisible(bool v) { mUserVisible = v; }

    /// Pourquoi le nœud ne peut pas travailler (vidéo illisible…). Vide si tout va bien.
    /// Affiché en rouge dans l'éditeur et dans l'inspecteur.
    const string& getErrorText() const { return !mErrorText.empty() ? mErrorText : !mUpdateError.empty() ? mUpdateError : mRefused; }
    void setErrorText(const string& text);

    /// Un port de ce nœud a reçu un nombre impossible et garde sa valeur d'avant. Dit une fois par port.
    void refuseValue(const AnimationPort& port);

    /// Un réglage vient de changer : l'entrée du même nom, ou ses parties (`.r .g .b`, `.x .y .z`), le suivent.
    void portsFollow(const ParamDef& param);
    /// Et l'inverse : une entrée vient de changer (fader, pad, Timeline, lien, Console), le réglage montré du même
    /// nom la suit. Un choix suit par choiceFromInput.
    void settingsFollow();
    /// Place choisie d'un réglage à choix qui a aussi son entrée : c'est l'entrée qui commande (un lien, un
    /// pad, la Console) et le réglage montré la suit.
    int choiceFromInput(const string& name);
    /// Montre dans l'Inspecteur les objets reliés : réglage « target_entity », en lecture seule.
    void showTargets(const std::vector<std::string>& names);

    /// Vrai si les sorties ne dépendent que des entrées et des réglages : tant que rien n'y bouge, le nœud
    /// n'est pas recalculé.
    virtual bool restsWhenStill() const { return false; }

    /// Les sorties sont données par la relecture d'une prise : le nœud ne se calcule plus.
    bool isGiven() const { return mGiven; }
    void setGiven(bool given) {
        mGiven = given;
        mTouched = true;
    }

    /// Nombre de calculs depuis la création du nœud (tests et mesures).
    unsigned long getUpdateCount() const { return mUpdateCount; }
    /// Prévenu une fois par erreur nouvelle (banc de tests).
    using UpdateErrorHook = void (*)(const char* what);
    static UpdateErrorHook sOnUpdateError;

    /// Lock prevents selection and transformation via viewport picking/gizmo.
    bool isLocked() const { return mLocked; }
    void setLocked(bool l) { mLocked = l; }

    /// Called before deletion to destroy OGRE objects (Entity, SceneNode, Material, etc.)
    /// Override in FX nodes that create OGRE resources.
    virtual void cleanup() {}

    /// Called when a link to/from this node is created or deleted.
    /// Override in FX nodes to react immediately (e.g. resolve target changes).
    virtual void onLinkChanged() {}

    void setListener(AnimationNodeListener* listener);

    /// Décor où le nœud a été créé ; nul pour le décor commun. Il n'en change pas : passer
    /// un nœud d'une scène à l'autre, c'est le recréer là-bas.
    const std::shared_ptr<Stage>& getStage() const { return mStage; }
    Ogre::SceneManager* getScene() const;

    /// Optional typed parameter spec. If set, Inspector generates widgets automatically.
    void setParamSpec(ParamSpec* spec) { mParamSpec = spec; }
    ParamSpec* getParamSpec() const { return mParamSpec; }

    /// Plage utile d'une entrée : celle de son réglage s'il existe, sinon celle qui convient à ce
    /// qu'elle commande. Sert aux pistes de la Timeline et aux faders.
    std::pair<float, float> inputRange(const string& port) const;
    /// La même, seulement si elle ne se devine pas de la valeur du moment.
    virtual std::optional<std::pair<float, float>> knownRange(const string& port) const;

    /// v3.5.2 Sprint S6 Lot W — Per-port tooltips for InspectorPanel hover help.
    /// Set in node ctors for the user-facing ports. Empty = no tooltip.
    void setPortTooltip(const string& portName, const string& tip) {
        mPortTooltips[portName] = tip;
    }
    const string& getPortTooltip(const string& portName) const {
        static const string kEmpty;
        auto it = mPortTooltips.find(portName);
        return (it != mPortTooltips.end()) ? it->second : kEmpty;
    }

protected:
    string mName;
    Ports mInputs;
    Ports mOutputs;
    bool mEnabled = true;
    bool mGiven = false;
    bool mUserVisible = true;
    bool mLocked = false;

    /// v3.5.2 Sprint S8 Lot AT — adds the universal `enabled` input port (default 1.0).
    /// Called from the AnimationNode ctors. Idempotent: a subclass may NOT re-add it.
    void addEnabledPort();

    AnimationPort* addInput(AnimationPort* port);
    AnimationPort* addOutput(AnimationPort* port);

    ParamSpec* mParamSpec = nullptr;
    std::map<string, string> mPortTooltips;
    AnimationNodeListener* getListener() const { return mListener; }
    /// Retire une entrée, avec ses liens.
    void removeInput(const string& port);

    friend class Animator; // for renameNode() access to mName
    friend class NodeSettings; // déclare les entrées d'un nœud
    friend class AnimationPort; // signale une entrée qui change

private:
    string mErrorText;      // posée par le nœud lui-même
    string mUpdateError;    // dernière exception de update()
    string mRefused;        // dernier nombre impossible reçu
    bool mRefusedNow = false;       // reçu depuis le dernier passage : il se dit encore à cette image
    std::set<string> mReported;     // ports dont le journal a déjà parlé
    bool mTouched = true;           // une entrée a changé depuis le dernier calcul
    std::size_t mStill = 0;         // empreinte des réglages au dernier calcul
    std::size_t fingerprint() const;
    unsigned long mUpdateCount = 0;
    void noteUpdateError(const string& what);
    const std::shared_ptr<Stage> mStage;
    AnimationNodeListener* mListener = nullptr;
    void addPort(AnimationPort* port, Ports& ports);
    void setFullName(AnimationPort* port) const;
    void destroyPorts(Ports& ports);
};

/// v3.5.2 Lot AU.24 — shared monotonic counter for the Pattern 4 cascade
/// (TextureNode + MaterialNode + MaterialBridgeNode targeting a SceneObjectNode).
/// Per-class static counters meant the "last connected wins" rule was not
/// well-ordered across classes — peers of different types could collide on the
/// same seq value depending on the relative count of past instantiations,
/// breaking the cross-class hand-back. One counter, one monotonic order.
unsigned nextCascadeApplySeq();

} // namespace bbfx
