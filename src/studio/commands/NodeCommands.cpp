#include "NodeCommands.h"
#include "../../core/Language.h"
#include "../NodeTypeRegistry.h"
#include "../StudioEngine.h"
#include "../ToastSystem.h"
#include "../panels/NodeEditorPanel.h"
#include "../nodes/SceneNode.h"
#include "../nodes/SceneObjectNode.h"
#include "../project/NodeState.h"
#include "../../core/Animator.h"
#include "../../core/Stage.h"
#include <OgreCamera.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <map>
#include <optional>

namespace bbfx {

using nlohmann::json;

// Deferred deletion queue
std::vector<std::string> gPendingDeletes;

// Static reference to the NodeEditorPanel for position save/restore
static NodeEditorPanel* sNodeEditorPanel = nullptr;
void setNodeEditorForCommands(NodeEditorPanel* panel) { sNodeEditorPanel = panel; }
NodeEditorPanel* nodeEditorForCommands() { return sNodeEditorPanel; }

// ── Destruction ──────────────────────────────────────────────────────────────

static std::function<void(AnimationNode&)> sNodeDestroyHook;
void setNodeDestroyHook(std::function<void(AnimationNode&)> hook) { sNodeDestroyHook = std::move(hook); }

bool destroyNodeNow(const std::string& name) {
    auto* animator = Animator::instance();
    auto* node = animator ? animator->getRegisteredNode(name) : nullptr;
    if (!node || node->getTypeName() == "RootTimeNode") return false;       // l'horloge appartient au programme
    if (sNodeDestroyHook) sNodeDestroyHook(*node);
    animator->removeNode(node);
    const auto stage = node->getStage();        // le nœud y nettoie ses objets
    const StageScope scope(stage);
    try { node->cleanup(); }
    catch (const std::exception& e) {
        std::cerr << "[NodeCommands] Cleaning '" << name << "': " << e.what() << std::endl;
    }
    catch (...) { std::cerr << "[NodeCommands] Cleaning '" << name << "': unknown error" << std::endl; }
    delete node;
    return true;
}

int flushPendingDeletes() {
    int count = 0;
    const auto names = std::move(gPendingDeletes);
    gPendingDeletes.clear();
    for (const auto& n : names)
        if (destroyNodeNow(n)) ++count;
    return count;
}

// ── CreateNodeCommand ────────────────────────────────────────────────────────

CreateNodeCommand::CreateNodeCommand(const std::string& typeName,
                                     const std::string& nodeName,
                                     sol::state& lua, nlohmann::json saved)
    : mTypeName(typeName), mNodeName(nodeName), mLua(lua), mSaved(std::move(saved)) {
    if (mSaved.is_object() && mTypeName != "MissingNode") mSaved["type"] = mTypeName;       // un nœud manquant garde le type qu'il attend
    if (const auto& shown = Stages::instance().getMix().to) mScene = shown->getName();
}

void CreateNodeCommand::execute() {
    AnimationNode* node = nullptr;
    auto* animator = Animator::instance();
    const auto before = animator ? animator->getRegisteredNodeNames() : std::vector<std::string>{};
    const auto stage = Stages::instance().find(mScene);
    const StageScope scope(stage);
    std::optional<NodeTypeRegistry::WithoutCompanions> nothingElse;
    if (mAlone) nothingElse.emplace();
    try {
        std::string problem;
        if (!mSaved.is_object()) node = NodeTypeRegistry::instance().create(mTypeName, mNodeName, mLua);
        else if (mTypeName == "MissingNode") node = restoreNode(mSaved, mNodeName, mLua, problem);
        else node = createNode(mSaved, mNodeName, mLua);
    } catch (const std::exception& e) {
        std::cerr << "[CreateNodeCommand] Exception creating " << mTypeName
                  << " '" << mNodeName << "': " << e.what() << std::endl;
    } catch (...) {
        std::cerr << "[CreateNodeCommand] Unknown exception creating " << mTypeName << std::endl;
    }
    // La fabrique de l'horloge rend celle du programme : l'annulation n'a rien à retirer.
    mCreated = node && node->getTypeName() != "RootTimeNode";
    if (!node) {
        std::cerr << "[CreateNodeCommand] Failed to create " << mTypeName
                  << " '" << mNodeName << "'" << std::endl;
        return;
    }
    mNodeName = node->getName(); // le nom demandé pouvait être pris
    mCompanions.clear();
    if (animator) {
        for (const auto& name : animator->getRegisteredNodeNames())   // listes triées
            if (name != mNodeName && !std::binary_search(before.begin(), before.end(), name))
                mCompanions.push_back(name);
    }
    // Restore saved position on redo
    if (mHasSavedPos && sNodeEditorPanel) {
        sNodeEditorPanel->setNodePositions({{mNodeName, mSavedPosX, mSavedPosY}});
    }
}

void CreateNodeCommand::undo() {
    // Rien créé, rien à retirer : le nom peut désigner un nœud qui n'est pas le nôtre.
    if (!mCreated) return;
    // Save position before destroying
    if (sNodeEditorPanel) {
        for (auto& np : sNodeEditorPanel->getNodePositions()) {
            if (np.name == mNodeName) {
                mSavedPosX = np.x;
                mSavedPosY = np.y;
                mHasSavedPos = true;
                break;
            }
        }
    }
    destroyNodeNow(mNodeName);
    for (const auto& name : mCompanions) destroyNodeNow(name);
    mCreated = false;
}

/// Là où est la vue, et tourné comme elle : ce qui entoure la caméra arrive autour d'elle.
static json aroundView(const Ogre::Camera& camera) {
    const auto at = camera.getDerivedPosition();
    const auto ahead = camera.getDerivedDirection();
    const auto degrees = [](float radians) { return std::round(Ogre::Math::RadiansToDegrees(radians) * 10.0f) / 10.0f; };
    return {{"position", {std::round(at.x), std::round(at.y), std::round(at.z)}},
            {"rotation", {degrees(std::asin(std::clamp(ahead.y, -1.0f, 1.0f))), degrees(std::atan2(-ahead.x, -ahead.z)), 0.0f}}};
}

std::unique_ptr<CreateNodeCommand> addNode(const std::string& type, const std::string& name, sol::state& lua, json saved) {
    std::map<std::string, json> places = {{"LightNode", {{"position", {60, 80, 120}}, {"direction", {-0.6, -0.8, -1.2}}}}};
    if (const auto* engine = dynamic_cast<StudioEngine*>(Engine::instance()); engine && (type == "TunnelNode" || type == "WorldNode")) places[type] = aroundView(*engine->getShownCamera());
    if (const auto it = places.find(type); it != places.end()) {
        const auto given = saved.is_object() ? saved.value("settings", json::object()) : json::object();
        // Une place choisie par l'appelant est la sienne : la direction qui vise le centre n'irait plus avec.
        const bool placed = given.contains("position") || (given.contains("position.x") && given.contains("position.y") && given.contains("position.z"));
        if (!placed)
            for (const auto& [setting, value] : it->second.items())
                if (!given.contains(setting)) saved["settings"][setting] = value;
    }
    return std::make_unique<CreateNodeCommand>(type, name, lua, std::move(saved));
}

std::string CreateNodeCommand::description() const {
    return trWith("Create {} '{}'", Language::instance().nodeName(mTypeName), mNodeName);
}

// ── DeleteNodeCommand ────────────────────────────────────────────────────────

DeleteNodeCommand::DeleteNodeCommand(const std::string& nodeName, sol::state& lua)
    : mNodeName(nodeName), mLua(lua) {
}

void DeleteNodeCommand::execute() {
    auto* animator = Animator::instance();
    if (!animator) { std::cerr << "[DELETE] no animator" << std::endl; return; }
    auto* node = animator->getRegisteredNode(mNodeName);
    if (!node) { std::cerr << "[DELETE] node not found" << std::endl; return; }
    if (node->getTypeName() == "RootTimeNode") { std::cerr << "[DELETE] '" << mNodeName << "' is the clock of the project: it stays" << std::endl; return; }

    mSaved = captureNode(*node);

    mSavedLinks.clear();
    mOver.clear();
    auto allLinks = animator->getLinks();
    for (auto& lk : allLinks) {
        if (lk.fromNode == mNodeName || lk.toNode == mNodeName)
            mSavedLinks.push_back({lk.fromNode, lk.fromPort, lk.toNode, lk.toPort});
        if (lk.toNode == mNodeName && lk.toPort == "entity") mOver[lk.fromNode] = wornOver(lk.fromNode, mNodeName);
    }
    mWasShown = SceneNode::shownName() == mNodeName;

    // Save node position — use try/catch since ned context may not be active
    if (sNodeEditorPanel) {
        try {
            auto positions = sNodeEditorPanel->getNodePositions();
            for (auto& np : positions) {
                if (np.name == mNodeName) {
                    mSavedPosX = np.x;
                    mSavedPosY = np.y;
                    mHasSavedPos = true;
                    break;
                }
            }
        } catch (...) {
            std::cerr << "[NodeCommands] getNodePositions() threw for '" << mNodeName << "'" << std::endl;
        }
    }

    if (sNodeEditorPanel) mAnnotations = sNodeEditorPanel->takeAnnotations(mNodeName);

    gPendingDeletes.push_back(mNodeName);
}

void DeleteNodeCommand::undo() {
    if (mSaved.is_null()) return;       // rien n'a été retiré
    // Suppression demandée mais pas encore faite : il suffit d'y renoncer.
    auto waiting = std::find(gPendingDeletes.begin(), gPendingDeletes.end(), mNodeName);
    if (waiting != gPendingDeletes.end()) {
        gPendingDeletes.erase(waiting);
        if (sNodeEditorPanel) sNodeEditorPanel->giveAnnotations(mNodeName, mAnnotations);
        return;
    }
    // Les nœuds voisins et les liens sont rétablis par leurs propres commandes.
    NodeTypeRegistry::WithoutCompanions scope;
    std::string problem;
    const auto* node = restoreNode(mSaved, mNodeName, mLua, problem);
    if (!node) return;
    // Le nom a pu être repris : les liens et la place vont au nœud rendu.
    if (const auto given = node->getName(); given != mNodeName) {
        for (auto& l : mSavedLinks) {
            if (l.fromNode == mNodeName) l.fromNode = given;
            if (l.toNode == mNodeName) l.toNode = given;
        }
        mNodeName = given;
    }
    if (!problem.empty()) std::cerr << "[DeleteNodeCommand] '" << mNodeName << "' : " << problem << std::endl;
    for (const auto& l : mSavedLinks) restoreLink(l.fromNode, l.fromPort, l.toNode, l.toPort);
    for (const auto& [object, over] : mOver) wearAgain(object, over);
    if (mWasShown) SceneNode::showAgain(mNodeName);
    if (mSaved.value("scripted", false))
        ToastSystem::instance().toast(trWith("Node '{}': its code belongs to the script that created it, the project does not have it", mNodeName), ToastSeverity::Warning, 8.0f);

    if (sNodeEditorPanel) sNodeEditorPanel->giveAnnotations(mNodeName, mAnnotations);
    // Restore position in node editor
    if (mHasSavedPos && sNodeEditorPanel) {
        sNodeEditorPanel->setNodePositions({{mNodeName, mSavedPosX, mSavedPosY}});
    }
}

std::string DeleteNodeCommand::description() const {
    return trWith("Delete '{}'", mNodeName);
}

// ── Gestes sur plusieurs nœuds ───────────────────────────────────────────────

namespace {

/// Un titre pour un nœud, qui reçoit son nom, et un pour plusieurs, qui reçoit leur nombre.
std::string titleOf(const char* one, const char* many, const std::vector<std::string>& names) {
    return names.size() == 1 ? trWith(one, names[0]) : trWith(many, names.size());
}

/// Nœuds inscrits parmi ces noms, sans l'horloge.
std::vector<std::string> ordinaryNodes(const std::vector<std::string>& names) {
    std::vector<std::string> kept;
    for (const auto& name : names) {
        const auto* node = Animator::instance()->getRegisteredNode(name);
        if (node && node->getTypeName() != "RootTimeNode") kept.push_back(name);
    }
    return kept;
}

} // namespace

std::vector<std::string> withSceneMembers(const std::vector<std::string>& names) {
    std::vector<std::string> all;
    const auto add = [&all](const std::string& name) { if (std::find(all.begin(), all.end(), name) == all.end()) all.push_back(name); };
    for (const auto& name : names) add(name);
    for (const auto& name : names)
        if (SceneNode::find(name))
            for (const auto& member : SceneNode::members(name)) add(member);
    // Les scènes à la fin : l'annulation, qui va à rebours, les remet avant leurs nœuds.
    std::stable_partition(all.begin(), all.end(), [](const std::string& name) { return !SceneNode::find(name); });
    return all;
}

void deleteNodes(const std::vector<std::string>& names, sol::state& lua) {
    const auto targets = ordinaryNodes(withSceneMembers(names));
    if (targets.empty()) return;
    auto compound = std::make_unique<CompoundCommand>(titleOf("Delete '{}'", "Delete {} nodes", targets));
    for (const auto& name : targets) compound->add(std::make_unique<DeleteNodeCommand>(name, lua));
    CommandManager::instance().execute(std::move(compound));
}

std::vector<std::pair<std::string, std::string>> duplicateNodes(const std::vector<std::string>& names, sol::state& lua) {
    auto* animator = Animator::instance();
    std::vector<std::pair<std::string, std::string>> copies;
    auto sources = ordinaryNodes(withSceneMembers(names));
    if (sources.empty()) return copies;
    std::reverse(sources.begin(), sources.end());       // les scènes d'abord
    const auto taken = [&](const std::string& name) {
        return std::any_of(copies.begin(), copies.end(), [&](const auto& c) { return c.second == name; });
    };
    auto compound = std::make_unique<CompoundCommand>(titleOf("Duplicate '{}'", "Duplicate {} nodes", sources));
    // Les noms d'abord : un objet peut venir avant celui qui le porte.
    for (const auto& name : sources) {
        std::string copy = animator->uniqueNodeName(name + "_copy");
        for (int k = 2; taken(copy); ++k) copy = animator->uniqueNodeName(name + "_copy_" + std::to_string(k));
        copies.emplace_back(name, copy);
    }
    const auto copyOf = [&](const std::string& name) {
        const auto it = std::find_if(copies.begin(), copies.end(), [&](const auto& c) { return c.first == name; });
        return it == copies.end() ? std::string() : it->second;
    };
    for (const auto& [name, copy] : copies) {
        auto* node = animator->getRegisteredNode(name);
        auto state = captureNode(*node);
        const auto scene = copyOf(state.value("scene", std::string()));
        std::string carrier;
        if (const auto params = state.find("params"); params != state.end() && params->is_object() && params->contains("parent_node"))
            if (carrier = copyOf(params->value("parent_node", std::string())); !carrier.empty()) (*params)["parent_node"] = carrier;
        if (!scene.empty()) state["scene"] = scene;             // copié avec sa scène
        else if (!node->getStage()) state["scene"] = "";        // la copie reste dans le décor commun
        // Seul, il se pose à côté ; porté par une copie, il garde sa place sur elle.
        if (auto* object = dynamic_cast<SceneObjectNode*>(node); scene.empty() && carrier.empty() && object && object->getSceneNode())
            if (auto& ports = state["ports"]; ports.contains("position.x")) {
                const auto box = object->getSceneNode()->_getWorldAABB();
                ports["position.x"] = ports["position.x"].get<float>() + (box.isFinite() ? std::max(2.0f, box.getSize().x) : 2.0f);
            }
        compound->add(std::make_unique<CreateNodeCommand>(node->getTypeName(), copy, lua, std::move(state)));
    }
    CommandManager::instance().execute(std::move(compound));
    return copies;
}

void toggleNodesLocked(const std::vector<std::string>& names) {
    const auto targets = ordinaryNodes(names);
    if (targets.empty()) return;
    const bool lock = !Animator::instance()->getRegisteredNode(targets[0])->isLocked();
    auto compound = std::make_unique<CompoundCommand>(lock ? titleOf("Lock '{}'", "Lock {} nodes", targets) : titleOf("Unlock '{}'", "Unlock {} nodes", targets));
    for (const auto& name : targets) {
        const auto set = [name](bool locked) {
            return [name, locked] {
                if (auto* node = Animator::instance()->getRegisteredNode(name)) node->setLocked(locked);
            };
        };
        compound->add(std::make_unique<LambdaCommand>(lock ? tr("Lock") : tr("Unlock"), set(lock), set(Animator::instance()->getRegisteredNode(name)->isLocked())));
    }
    CommandManager::instance().execute(std::move(compound));
}

void toggleNodesVisible(const std::vector<std::string>& names) {
    const auto targets = ordinaryNodes(names);
    if (targets.empty()) return;
    const bool show = !Animator::instance()->getRegisteredNode(targets[0])->isUserVisible();
    auto compound = std::make_unique<CompoundCommand>(show ? titleOf("Show '{}'", "Show {} nodes", targets) : titleOf("Hide '{}'", "Hide {} nodes", targets));
    for (const auto& name : targets) {
        const auto set = [name](bool visible) {
            return [name, visible] {
                if (auto* node = Animator::instance()->getRegisteredNode(name)) node->setUserVisible(visible);
            };
        };
        compound->add(std::make_unique<LambdaCommand>(show ? tr("Show") : tr("Hide"), set(show),
                                                      set(Animator::instance()->getRegisteredNode(name)->isUserVisible())));
    }
    CommandManager::instance().execute(std::move(compound));
}

} // namespace bbfx
