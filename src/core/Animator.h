#pragma once

#include <deque>
#include <map>
#include <queue>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

#include "../bbfx.h"
#include "AnimationNode.h"
#include "PrimitiveNodes.h"
#include "Mutex.h"

namespace bbfx {

struct Operation {
    bool link;
    AnimationPort* from;
    AnimationPort* to;
    Operation(bool l, AnimationPort* s, AnimationPort* t) : link(l), from(s), to(t) {}
};

template <typename Action, typename TimeStamp>
struct Event {
    Action action;
    TimeStamp time;
    bool operator<(const Event& e) const { return e.time < time; }
    Event(Action a, TimeStamp t) : action(std::move(a)), time(t) {}
};

/// Le graphe d'animation : nœuds, ports et liens, calculés une fois par image.
///
/// À chaque image, chaque nœud reçoit la valeur de ses liens puis se calcule, dans l'ordre
/// des liens. Dans une boucle, un des liens transmet la valeur de l'image précédente.
/// L'ordre dépend seulement des noms et des liens : il est le même d'une exécution à
/// l'autre, et n'est refait que si l'un d'eux change.
class Animator : public AnimationNodeListener {
public:
    Animator();
    ~Animator() override;
    static Animator* instance();
    void notifyPortAdded(AnimationPort* port) override { add(port); }
    void notifyPortRemoved(AnimationPort* port) override { remove(port); }

    void add(AnimationPort* port);
    void remove(AnimationPort* port);
    bool contains(AnimationPort* port) const;

    void link(AnimationPort* s, AnimationPort* t);
    void unlink(AnimationPort* s, AnimationPort* t);

    using TimeStamp = float;
    void schedule(const Operation& op, TimeStamp time);

    void removeNode(AnimationNode* node);
    /// Inscrit un nœud. Un nom déjà pris par un autre nœud n'est jamais écrasé : le
    /// nouveau venu reçoit un nom libre, et le changement est signalé (OBJ-353-113).
    void registerNode(AnimationNode* node);
    /// Rend `wanted` s'il est libre, sinon le premier `wanted_2`, `wanted_3`… libre.
    /// Un nom qui finit déjà par un numéro (`Cam_1`) prend le numéro suivant.
    std::string uniqueNodeName(const std::string& wanted) const;
    void unregisterNode(const std::string& name); // remove from name map only, don't touch graph
    bool renameNode(const std::string& oldName, const std::string& newName);
    std::vector<std::string> getRegisteredNodeNames() const;
    /// Nœud interne au programme (console à distance) : ni montré, ni enregistré.
    static bool isInternal(const std::string& name) { return name.rfind("shell/", 0) == 0; }
    /// Les nœuds à montrer à l'utilisateur.
    std::vector<std::string> getVisibleNodeNames() const;
    AnimationNode* getRegisteredNode(const std::string& name) const;
    /// Les nœuds d'une classe, par nom. La liste n'est refaite que si le graphe a changé ; ne rien
    /// ajouter ni retirer en la parcourant.
    template <class T> const std::vector<T*>& nodesOf() const {
        static std::vector<T*> found;
        static const Animator* owner = nullptr;
        static unsigned long seen = 0;
        Lock guard(mMutex);
        if (owner == this && seen == mChanges) return found;
        owner = this;
        seen = mChanges;
        found.clear();
        for (const auto& [name, node] : mRegisteredNodes)
            if (auto* one = dynamic_cast<T*>(node)) found.push_back(one);
        return found;
    }
    void exportDOT(const string& filename) const;
    /// Écarts entre les nœuds inscrits et le graphe : port sans nœud inscrit, port
    /// inscrit absent du graphe. Vide quand tout concorde. Pour les tests.
    std::vector<std::string> findInconsistencies() const;

    struct LinkInfo {
        std::string fromNode, fromPort, toNode, toPort;
    };
    /// Tous les liens, dans l'ordre de leur création.
    std::vector<LinkInfo> getLinks() const;

    /// Returns all source AnimationNodes whose output ports are connected to the given input port.
    std::vector<AnimationNode*> getSourceNodes(AnimationPort* targetPort) const;
    /// Les sorties reliées à cette entrée, dans l'ordre de création des liens.
    std::vector<AnimationPort*> getSourcePorts(AnimationPort* targetPort) const;

    /// Calcule le graphe pour une image. RootTimeNode doit déjà avoir avancé.
    /// Une entrée `dt` sans lien reçoit la durée réelle de l'image.
    void renderOneFrame();
    /// Numéro de l'image calculée en dernier.
    unsigned long getFrame() const { return mFrame; }

    /// Pour les tests et les mesures : ordre de calcul en cours, nombre de fois où il a été
    /// refait, durée du dernier calcul en millisecondes.
    std::vector<std::string> getOrder();
    unsigned long getOrderBuilds() const { return mOrderBuilds; }
    double getLastPassMs() const { return mLastPassMs; }

    /// Avance dès qu'un nœud, un port, un nom ou un lien change : ce qui montre le graphe ne
    /// refait ses listes qu'à ce moment-là.
    unsigned long getChanges() const { return mChanges; }
    std::size_t getLinkCount() const;
    std::size_t getNodeCount() const { return mRegisteredNodes.size(); }

protected:
    struct Source { AnimationPort* port; unsigned long serial; };
    struct PortLinks {
        std::vector<Source> sources;            // dans l'ordre de création
        std::vector<AnimationPort*> targets;
    };

    unsigned long mFrame = 0;
    TimeStamp mTime = 0.0f;
    mutable Mutex mMutex; // C1 — mutable pour verrouiller aussi les accesseurs const (recursive_mutex)

    using OperationEvent = Event<Operation, TimeStamp>;
    std::priority_queue<OperationEvent> mPendingOps;
    void executePendingOps();
    /// Un lien programmé ne doit pas viser un port détruit.
    void forgetScheduled(const std::set<const AnimationPort*>& dead);

    std::unordered_map<AnimationPort*, PortLinks> mPorts;
    unsigned long mNextLink = 0;

    std::vector<AnimationNode*> mOrder;         // nul : nœud retiré depuis le dernier calcul d'ordre
    bool mOrderStale = true;
    unsigned long mChanges = 0;
    void noteChange() { mOrderStale = true; ++mChanges; }
    unsigned long mOrderBuilds = 0;
    double mLastPassMs = 0.0;
    void rebuildOrder();
    /// Ce que reçoit chaque nœud de `mOrder` avant son calcul : la valeur d'une sortie, ou le temps de l'image (`from` nul).
    struct Pull { AnimationPort* to; const AnimationPort* from; };
    std::vector<Pull> mPulls;
    std::vector<std::size_t> mPullsEnd;         // fin de ceux du nœud de même rang
    void listPulls();
    void pullInputs(AnimationNode& node, float dt);

    void erasePort(AnimationPort* port); // verrou déjà pris
    static void setNodeName(AnimationNode* node, const std::string& name);

    std::map<std::string, AnimationNode*> mRegisteredNodes;

private:
    static Animator* sInstance;
};

} // namespace bbfx
