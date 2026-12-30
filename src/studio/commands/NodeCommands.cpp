#include "NodeCommands.h"
#include "../../core/Language.h"
#include "../NodeTypeRegistry.h"
#include "../StudioEngine.h"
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
    if (mSaved.is_object()) mSaved["type"] = mTypeName;
    if (const auto& shown = Stages::instance().getMix().to) mScene = shown->getName();
}

void CreateNodeCommand::execute() {
    AnimationNode* node = nullptr;
    auto* animator = Animator::instance();
    const auto before = animator ? animator->getRegisteredNodeNames() : std::vector<std::string>{};
    const auto stage = Stages::instance().find(mScene);
    const StageScope scope(stage);
    try {
        node = mSaved.is_object() ? createNode(mSaved, mNodeName, mLua)
                                  : NodeTypeRegistry::instance().create(mTypeName, mNodeName, mLua);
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
    auto allLinks = animator->getLinks();
    for (auto& lk : allLinks) {
        if (lk.fromNode == mNodeName || lk.toNode == mNodeName)
            mSavedLinks.push_back({lk.fromNode, lk.fromPort, lk.toNode, lk.toPort});
    }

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

    gPendingDeletes.push_back(mNodeName);
}

void DeleteNodeCommand::undo() {
    if (mSaved.is_null()) return;       // rien n'a été retiré
    // Suppression demandée mais pas encore faite : il suffit d'y renoncer.
    auto waiting = std::find(gPendingDeletes.begin(), gPendingDeletes.end(), mNodeName);
    if (waiting != gPendingDeletes.end()) {
        gPendingDeletes.erase(waiting);
        return;
    }
    // Les nœuds voisins et les liens sont rétablis par leurs propres commandes.
    NodeTypeRegistry::WithoutCompanions scope;
    std::string problem;
    if (!restoreNode(mSaved, mNodeName, mLua, problem)) return;
    if (!problem.empty()) std::cerr << "[DeleteNodeCommand] '" << mNodeName << "' : " << problem << std::endl;
    for (const auto& l : mSavedLinks) restoreLink(l.fromNode, l.fromPort, l.toNode, l.toPort);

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
    std::vector<std::string> all = names;
    for (const auto& name : names)
        if (SceneNode::find(name))
            for (const auto& member : SceneNode::members(name))
                if (std::find(all.begin(), all.end(), member) == all.end()) all.push_back(member);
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
    for (const auto& name : sources) {
        auto* node = animator->getRegisteredNode(name);
        std::string copy = animator->uniqueNodeName(name + "_copy");
        for (int k = 2; taken(copy); ++k) copy = animator->uniqueNodeName(name + "_copy_" + std::to_string(k));
        auto state = captureNode(*node);
        const auto scene = std::find_if(copies.begin(), copies.end(), [&](const auto& c) { return c.first == state.value("scene", std::string()); });
        const bool alone = scene == copies.end();       // sinon, il est copié avec sa scène
        if (!alone) state["scene"] = scene->second;
        else if (!node->getStage()) state["scene"] = "";        // la copie reste dans le décor commun
        if (auto* object = dynamic_cast<SceneObjectNode*>(node); alone && object && object->getSceneNode())
            if (auto& ports = state["ports"]; ports.contains("position.x")) {
                const auto box = object->getSceneNode()->_getWorldAABB();
                ports["position.x"] = ports["position.x"].get<float>() + (box.isFinite() ? std::max(2.0f, box.getSize().x) : 2.0f);
            }
        compound->add(std::make_unique<CreateNodeCommand>(node->getTypeName(), copy, lua, std::move(state)));
        copies.emplace_back(name, copy);
    }
    CommandManager::instance().execute(std::move(compound));
    return copies;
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
