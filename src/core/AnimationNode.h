#pragma once

#include "../bbfx.h"
#include "AnimationPort.h"
#include "ParamSpec.h"
#include <map>
#include <optional>

namespace bbfx {

class AnimationNode; // forward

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
    const string& getErrorText() const { return mErrorText.empty() ? mUpdateError : mErrorText; }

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
    bool mUserVisible = true;
    bool mLocked = false;

    /// v3.5.2 Sprint S8 Lot AT — adds the universal `enabled` input port (default 1.0).
    /// Called from the AnimationNode ctors. Idempotent: a subclass may NOT re-add it.
    void addEnabledPort();

    void setErrorText(const string& text);

    AnimationPort* addInput(AnimationPort* port);
    AnimationPort* addOutput(AnimationPort* port);

    ParamSpec* mParamSpec = nullptr;
    std::map<string, string> mPortTooltips;
    AnimationNodeListener* getListener() const { return mListener; }
    /// Retire une entrée, avec ses liens.
    void removeInput(const string& port);

    friend class Animator; // for renameNode() access to mName

private:
    string mErrorText;      // posée par le nœud lui-même
    string mUpdateError;    // dernière exception de update()
    unsigned long mUpdateCount = 0;
    void noteUpdateError(const string& what);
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
