#include "Animator.h"
#include "Meter.h"
#include "Stage.h"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>

namespace bbfx {

Animator* Animator::sInstance = nullptr;

Animator::Animator() {
    assert(!sInstance);
    sInstance = this;
}

Animator::~Animator() {
    sInstance = nullptr;
}

Animator* Animator::instance() {
    return sInstance;
}

// ── Ports et liens ──────────────────────────────────────────────────────────

void Animator::add(AnimationPort* port) {
    if (!port) return;
    Lock guard(mMutex);
    if (mPorts.try_emplace(port).second) noteChange();
}

void Animator::remove(AnimationPort* port) {
    Lock guard(mMutex);
    erasePort(port);
    forgetScheduled({port});
}

void Animator::erasePort(AnimationPort* port) {
    auto it = mPorts.find(port);
    if (it == mPorts.end()) return;
    const PortLinks links = std::move(it->second);
    mPorts.erase(it);
    for (const auto& source : links.sources)
        if (auto s = mPorts.find(source.port); s != mPorts.end()) std::erase(s->second.targets, port);
    for (auto* target : links.targets)
        if (auto t = mPorts.find(target); t != mPorts.end())
            std::erase_if(t->second.sources, [port](const Source& s) { return s.port == port; });
    noteChange();
}

std::size_t Animator::getLinkCount() const {
    Lock guard(mMutex);
    std::size_t count = 0;
    for (const auto& [port, links] : mPorts) count += links.targets.size();
    return count;
}

bool Animator::contains(AnimationPort* port) const {
    return mPorts.count(port) != 0;
}

void Animator::link(AnimationPort* s, AnimationPort* t) {
    if (!s || !t) return;
    Lock guard(mMutex);
    add(s);
    add(t);
    auto& sources = mPorts[t].sources;
    if (std::any_of(sources.begin(), sources.end(), [s](const Source& known) { return known.port == s; })) return;
    sources.push_back({s, ++mNextLink});
    mPorts[s].targets.push_back(t);
    noteChange();
}

void Animator::unlink(AnimationPort* s, AnimationPort* t) {
    Lock guard(mMutex);
    auto si = mPorts.find(s);
    auto ti = mPorts.find(t);
    if (si == mPorts.end() || ti == mPorts.end()) return;
    std::erase(si->second.targets, t);
    std::erase_if(ti->second.sources, [s](const Source& known) { return known.port == s; });
    noteChange();
}

void Animator::schedule(const Operation& op, TimeStamp time) {
    Lock guard(mMutex);
    mPendingOps.push(OperationEvent(op, time));
}

void Animator::forgetScheduled(const std::set<const AnimationPort*>& dead) {
    if (mPendingOps.empty()) return;
    std::priority_queue<OperationEvent> kept;
    for (; !mPendingOps.empty(); mPendingOps.pop()) {
        const auto& event = mPendingOps.top();
        if (!dead.count(event.action.from) && !dead.count(event.action.to)) kept.push(event);
    }
    mPendingOps = std::move(kept);
}

// ── Nœuds ───────────────────────────────────────────────────────────────────

void Animator::removeNode(AnimationNode* node) {
    Lock guard(mMutex);
    std::set<const AnimationPort*> dead;
    for (auto* ports : {&node->getInputs(), &node->getOutputs()})
        for (auto& [name, port] : *ports) {
            erasePort(port);
            dead.insert(port);
        }
    forgetScheduled(dead);
    // Le nœud peut être retiré pendant le calcul d'une image : sa place est vidée, pas supprimée.
    std::replace(mOrder.begin(), mOrder.end(), node, static_cast<AnimationNode*>(nullptr));
    noteChange();

    node->setListener(nullptr);
    // Seulement si le nom désigne bien ce nœud : un homonyme jamais inscrit ne doit
    // pas emporter l'inscription d'un autre.
    auto reg = mRegisteredNodes.find(node->getName());
    if (reg != mRegisteredNodes.end() && reg->second == node) mRegisteredNodes.erase(reg);
}

void Animator::registerNode(AnimationNode* node) {
    if (!node) return;
    Lock guard(mMutex); // C1 — invariant de verrouillage de la map (recursive_mutex)
    auto it = mRegisteredNodes.find(node->getName());
    if (it != mRegisteredNodes.end()) {
        if (it->second == node) return;
        const std::string wanted = node->getName();
        setNodeName(node, uniqueNodeName(wanted));
        std::cerr << "[Animator] The name '" << wanted << "' is already used: the new node is called '"
                  << node->getName() << "'" << std::endl;
    }
    mRegisteredNodes[node->getName()] = node;
    noteChange();
}

std::string Animator::uniqueNodeName(const std::string& wanted) const {
    Lock guard(mMutex);
    if (!mRegisteredNodes.count(wanted)) return wanted;
    // « Cam_1 » donne « Cam_2 », pas « Cam_1_2 ».
    std::string root = wanted;
    unsigned long next = 2;
    const auto sep = wanted.find_last_of('_');
    if (sep != std::string::npos && sep > 0 && sep + 1 < wanted.size() && wanted.size() - sep <= 7
        && wanted.find_first_not_of("0123456789", sep + 1) == std::string::npos) {
        root = wanted.substr(0, sep);
        next = std::stoul(wanted.substr(sep + 1)) + 1;
    }
    for (;; ++next) {
        std::string candidate = root + "_" + std::to_string(next);
        if (!mRegisteredNodes.count(candidate)) return candidate;
    }
}

void Animator::setNodeName(AnimationNode* node, const std::string& name) {
    node->mName = name;
    for (auto& [pname, port] : node->mInputs)  port->mFullName = name + "." + port->getName();
    for (auto& [pname, port] : node->mOutputs) port->mFullName = name + "." + port->getName();
}

void Animator::unregisterNode(const std::string& name) {
    Lock guard(mMutex); // C1
    mRegisteredNodes.erase(name);
    noteChange();
}

bool Animator::renameNode(const std::string& oldName, const std::string& newName) {
    Lock guard(mMutex);
    auto it = mRegisteredNodes.find(oldName);
    if (it == mRegisteredNodes.end()) return false;
    if (mRegisteredNodes.count(newName)) return false;
    AnimationNode* node = it->second;
    mRegisteredNodes.erase(it);
    setNodeName(node, newName);
    mRegisteredNodes[newName] = node;
    noteChange();
    return true;
}

std::vector<std::string> Animator::getVisibleNodeNames() const {
    auto names = getRegisteredNodeNames();
    std::erase_if(names, isInternal);
    return names;
}

std::vector<std::string> Animator::getRegisteredNodeNames() const {
    Lock guard(mMutex); // C1 — lecture cohérente de la map (snapshot)
    std::vector<std::string> names;
    names.reserve(mRegisteredNodes.size());
    for (auto& [name, _] : mRegisteredNodes) {
        names.push_back(name);
    }
    return names;
}

AnimationNode* Animator::getRegisteredNode(const std::string& name) const {
    Lock guard(mMutex); // C1
    auto it = mRegisteredNodes.find(name);
    return (it != mRegisteredNodes.end()) ? it->second : nullptr;
}

std::vector<std::string> Animator::findInconsistencies() const {
    Lock guard(mMutex);
    std::vector<std::string> problems;
    std::set<AnimationPort*> owned;
    for (const auto& [name, node] : mRegisteredNodes) {
        if (node->getName() != name) problems.push_back("registered as " + name + " but named " + node->getName());
        for (const auto* ports : {&node->getInputs(), &node->getOutputs()}) {
            for (const auto& [portName, port] : *ports) {
                owned.insert(port);
                if (!contains(port)) problems.push_back("not in the graph: " + name + "." + portName);
            }
        }
    }
    for (const auto& [port, links] : mPorts) {
        if (!owned.count(port)) problems.push_back("port without a registered node");   // peut-être détruit : on ne le lit pas
        for (const auto& source : links.sources) {
            auto s = mPorts.find(source.port);
            if (s == mPorts.end() || std::count(s->second.targets.begin(), s->second.targets.end(), port) != 1)
                problems.push_back("link known at one end only");
        }
        for (auto* target : links.targets)
            if (!mPorts.count(target)) problems.push_back("link to a port outside the graph");
    }
    return problems;
}

std::vector<Animator::LinkInfo> Animator::getLinks() const {
    Lock guard(mMutex);
    std::map<unsigned long, LinkInfo> sorted;
    for (const auto& [target, links] : mPorts)
        for (const auto& source : links.sources)
            if (source.port->getNode() && target->getNode())
                sorted[source.serial] = {source.port->getNode()->getName(), source.port->getName(),
                                         target->getNode()->getName(), target->getName()};
    std::vector<LinkInfo> result;
    result.reserve(sorted.size());
    for (auto& [serial, info] : sorted) result.push_back(std::move(info));
    return result;
}

std::vector<AnimationPort*> Animator::getSourcePorts(AnimationPort* targetPort) const {
    Lock guard(mMutex);
    std::vector<AnimationPort*> result;
    if (auto it = mPorts.find(targetPort); it != mPorts.end())
        for (const auto& source : it->second.sources)
            if (source.port->getNode()) result.push_back(source.port);
    return result;
}

std::vector<AnimationNode*> Animator::getSourceNodes(AnimationPort* targetPort) const {
    std::vector<AnimationNode*> result;
    for (auto* port : getSourcePorts(targetPort)) result.push_back(port->getNode());
    return result;
}

void Animator::exportDOT(const string& filename) const {
    Lock guard(mMutex);
    std::ofstream out(filename);
    if (!out.is_open()) return;
    std::set<std::string> names;
    for (const auto& [port, links] : mPorts)
        if (port->getNode()) names.insert(port->getNode()->getName());
    out << "digraph animator {\n  rankdir=LR;\n";
    for (const auto& name : names) out << "  \"" << name << "\" [shape=box];\n";
    for (const auto& link : getLinks())
        out << "  \"" << link.fromNode << "\":\"" << link.fromPort
            << "\" -> \"" << link.toNode << "\":\"" << link.toPort << "\";\n";
    out << "}\n";
}

// ── Calcul d'une image ──────────────────────────────────────────────────────

void Animator::rebuildOrder() {
    ++mOrderBuilds;
    mOrderStale = false;

    // Nœuds inscrits, plus ceux dont les ports sont au graphe sans inscription (scripts).
    std::vector<AnimationNode*> nodes;
    std::unordered_map<AnimationNode*, size_t> index;
    for (const auto& [name, node] : mRegisteredNodes)
        if (index.try_emplace(node, nodes.size()).second) nodes.push_back(node);
    std::set<std::pair<std::string, AnimationNode*>> others;    // deux nœuds de script peuvent porter le même nom
    for (const auto& [port, links] : mPorts)
        if (auto* node = port->getNode(); node && !index.count(node)) others.emplace(node->getName(), node);
    for (const auto& [name, node] : others)
        if (index.try_emplace(node, nodes.size()).second) nodes.push_back(node);

    // Suites de chaque nœud, par numéro croissant.
    std::vector<std::vector<size_t>> next(nodes.size());
    std::vector<bool> fed(nodes.size(), false);
    for (size_t i = 0; i < nodes.size(); ++i) {
        for (const auto& [name, port] : nodes[i]->getOutputs()) {
            auto it = mPorts.find(port);
            if (it == mPorts.end()) continue;
            for (auto* target : it->second.targets) {
                auto to = index.find(target->getNode());
                if (to == index.end() || to->second == i) continue;
                next[i].push_back(to->second);
                fed[to->second] = true;
            }
        }
        std::sort(next[i].begin(), next[i].end());
        next[i].erase(std::unique(next[i].begin(), next[i].end()), next[i].end());
    }

    // Parcours en profondeur : un nœud est rangé après toutes ses suites, puis la liste est
    // retournée. Un lien vers un nœud en cours de visite ferme une boucle : c'est lui qui
    // transmettra la valeur de l'image précédente. Partir des nœuds sans entrée fait tomber
    // ce lien au retour de la boucle, pas à son point d'entrée.
    mOrder.clear();
    mOrder.reserve(nodes.size());
    std::vector<bool> seen(nodes.size(), false);
    std::vector<std::pair<size_t, size_t>> path;    // nœud, nombre de suites encore à voir
    const auto visit = [&](size_t start) {
        if (seen[start]) return;
        seen[start] = true;
        path.push_back({start, next[start].size()});
        while (!path.empty()) {
            auto& [node, left] = path.back();
            if (left == 0) {
                mOrder.push_back(nodes[node]);
                path.pop_back();
                continue;
            }
            const size_t to = next[node][--left];
            if (seen[to]) continue;
            seen[to] = true;
            path.push_back({to, next[to].size()});
        }
    };
    for (size_t i = nodes.size(); i-- > 0;)
        if (!fed[i]) visit(i);
    for (size_t i = 0; i < nodes.size(); ++i) visit(i);
    std::reverse(mOrder.begin(), mOrder.end());
    listPulls();
}

void Animator::listPulls() {
    mPulls.clear();
    mPullsEnd.clear();
    for (const auto* node : mOrder) {
        for (const auto& [name, port] : node->getInputs()) {
            const auto it = mPorts.find(port);
            if (it != mPorts.end() && !it->second.sources.empty()) mPulls.push_back({port, it->second.sources.back().port});
            else if (name == "dt") mPulls.push_back({port, nullptr});
        }
        mPullsEnd.push_back(mPulls.size());
    }
}

/// La même chose, en regardant les liens un par un : le graphe vient de changer pendant l'image.
void Animator::pullInputs(AnimationNode& node, float dt) {
    for (const auto& [name, port] : node.getInputs()) {
        auto it = mPorts.find(port);
        if (it != mPorts.end() && !it->second.sources.empty())
            port->setValue(it->second.sources.back().port->getValue());
        else if (name == "dt")
            port->setValue(dt);
    }
}

void Animator::renderOneFrame() {
    Lock guard(mMutex);
    const auto start = std::chrono::steady_clock::now();
    ++mFrame;

    RootTimeNode* time = RootTimeNode::instance();
    if (time) mTime = time->getTotalTime();
    const float dt = time ? time->getOutputs().at("dt")->getValue() : 0.0f;

    executePendingOps();
    if (mOrderStale) rebuildOrder();
    // Par numéro : un nœud peut en retirer un autre pendant son calcul (sa place devient nulle).
    // Un nœud ou un lien ajouté en route compte à l'image suivante.
    for (size_t i = 0; i < mOrder.size(); ++i) {
        AnimationNode* node = mOrder[i];
        if (!node || (node->getStage() && !node->getStage()->isAwake())) continue;
        Meter::instance().mark(Meter::Nodes, node->getName());
        if (mOrderStale) pullInputs(*node, dt);
        else for (std::size_t p = i ? mPullsEnd[i - 1] : 0; p < mPullsEnd[i]; ++p) mPulls[p].to->setValue(mPulls[p].from ? mPulls[p].from->getValue() : dt);
        if (node != time) node->tick();     // le temps a déjà avancé
    }
    Meter::instance().stop(Meter::Nodes);
    mLastPassMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
}

std::vector<std::string> Animator::getOrder() {
    Lock guard(mMutex);
    if (mOrderStale) rebuildOrder();
    std::vector<std::string> names;
    for (auto* node : mOrder)
        if (node) names.push_back(node->getName());
    return names;
}

void Animator::executePendingOps() {
    while (!mPendingOps.empty() && mPendingOps.top().time <= mTime) {
        const Operation op = mPendingOps.top().action;
        mPendingOps.pop();
        if (op.link) link(op.from, op.to);
        else unlink(op.from, op.to);
    }
}

} // namespace bbfx
