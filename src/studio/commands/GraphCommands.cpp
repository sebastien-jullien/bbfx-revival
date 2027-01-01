#include "GraphCommands.h"
#include "../../core/Language.h"

#include <sol/sol.hpp>
#include <algorithm>
#include <iostream>
#include <set>

#include "../../core/Animator.h"
#include "../../core/PrimitiveNodes.h"
#include "../NodeTypeRegistry.h"
#include "../ToastSystem.h"
#include "../../core/Stage.h"
#include "../../core/Version.h"
#include "../nodes/MissingNode.h"
#include "../nodes/SceneNode.h"
#include "../panels/NodeEditorPanel.h"
#include "NodeCommands.h"

namespace bbfx {

using json = nlohmann::json;

json graphFromScript(json graph) {
    if (graph.is_array() && graph.empty()) graph = json::object();   // table Lua vide
    if (!graph.is_object()) throw std::runtime_error("a table with nodes and links is expected");
    // Le premier de ces noms présent donne la valeur.
    const auto rename = [](json& object, const char* wanted, std::initializer_list<const char*> others) {
        for (const char* other : others)
            if (!object.contains(wanted) && object.contains(other)) object[wanted] = object[other];
    };
    for (const char* list : {"nodes", "links"})
        if (graph.contains(list) && graph[list].is_object() && graph[list].empty()) graph[list] = json::array();
    if (graph.contains("nodes") && graph["nodes"].is_array())
        for (auto& node : graph["nodes"]) {
            if (!node.is_object()) continue;
            rename(node, "id", {"name"});
            for (const char* key : {"ports", "params", "offsets", "position"})   // idem
                if (node.contains(key) && node[key].is_array() && node[key].empty()) node[key] = json::object();
            for (const char* key : {"inputNames", "outputNames"})
                if (node.contains(key) && node[key].is_object() && node[key].empty()) node[key] = json::array();
        }
    if (graph.contains("links") && graph["links"].is_array())
        for (auto& link : graph["links"]) {
            if (!link.is_object()) continue;
            rename(link, "from_node", {"fromNode", "from", "src"});
            rename(link, "from_port", {"fromPort", "srcPort"});
            rename(link, "to_node", {"toNode", "to", "dst"});
            rename(link, "to_port", {"toPort", "dstPort"});
        }
    std::vector<ProjectSerializer::NodePosition> ignored;
    ProjectSerializer::checkGraph(graph, ignored);
    // L'horloge appartient au Studio : une scène s'y relie, sous le nom que BBFx lui donne, elle ne la règle pas.
    auto& nodes = graph["nodes"];
    std::set<std::string> clocks;
    for (const auto& n : nodes) if (n["type"] == "RootTimeNode") clocks.insert(n["id"].get<std::string>());
    if (const auto* time = RootTimeNode::instance())
        for (auto& link : graph["links"])
            for (const char* end : {"from_node", "to_node"})
                if (clocks.count(link[end].get<std::string>())) link[end] = time->getName();
    nodes.erase(std::remove_if(nodes.begin(), nodes.end(), [](const json& n) { return n["type"] == "RootTimeNode"; }), nodes.end());
    return graph;
}

namespace {

/// Nœuds de la scène : tout sauf l'horloge et ceux du programme.
bool isSceneNode(const std::string& name) {
    return name != "time" && name.rfind("shell/", 0) != 0 && name.rfind("_dbg_", 0) != 0 && name.rfind("_test_", 0) != 0;
}

std::vector<ProjectSerializer::NodePosition> editorPositions() {
    std::vector<ProjectSerializer::NodePosition> positions;
    if (const auto* editor = nodeEditorForCommands())
        for (const auto& p : editor->getNodePositions()) positions.push_back({p.name, p.x, p.y});
    return positions;
}

std::set<std::string> sceneNodes() {
    std::set<std::string> names;
    for (const auto& name : Animator::instance()->getRegisteredNodeNames())
        if (isSceneNode(name)) names.insert(name);
    return names;
}

} // namespace

json captureScene(const std::set<std::string>* only) {
    const auto all = sceneNodes();
    return ProjectSerializer::captureGraph(editorPositions(), only ? only : &all);
}

ApplyGraphCommand::ApplyGraphCommand(std::string title, json graph, bool add, sol::state& lua)
    : mTitle(std::move(title)), mGraph(std::move(graph)), mAdd(add), mLua(lua), mScene(SceneNode::shownName()) {}

/// Construit un graphe et place ses nœuds ; ceux qui ne nomment pas de scène vont dans `stage`.
/// Rend leurs noms.
static std::vector<std::string> buildInStage(const std::shared_ptr<Stage>& stage, const std::string& title, const json& graph,
                                             sol::state& lua, std::vector<std::string>& problems) {
    ProjectSerializer builder;
    const StageScope scope(stage);
    const auto actual = builder.buildGraph(graph, lua);
    problems = builder.problems();
    for (const auto& problem : problems) std::cerr << "[" << title << "] " << problem << std::endl;

    std::vector<std::string> created;
    std::vector<NodeEditorPanel::NodePosition> positions;
    for (const auto& node : graph["nodes"]) {
        const auto it = actual.find(node["id"].get<std::string>());
        if (it == actual.end() || !isSceneNode(it->second)) continue;
        created.push_back(it->second);
        if (const auto p = node.find("position"); p != node.end() && p->is_object())
            positions.push_back({it->second, p->value("x", 0.0f), p->value("y", 0.0f)});
    }
    if (auto* editor = nodeEditorForCommands()) editor->setNodePositions(positions);
    return created;
}

/// Retire ce qu'une construction interrompue a laissé : les nœuds qui n'étaient pas là avant elle.
static void dropUnfinished(const std::set<std::string>& before) {
    for (const auto& name : sceneNodes()) if (!before.count(name)) destroyNodeNow(name);
}

void ApplyGraphCommand::execute() {
    flushPendingDeletes();
    mShownBefore = SceneNode::shownName();
    if (!mAdd) {
        mBefore = captureScene();
        for (const auto& name : sceneNodes()) destroyNodeNow(name);
    }
    const auto known = sceneNodes();
    // Un graphe qui ne dit rien des scènes va dans celle qui était à l'image quand le geste a été fait.
    try { mCreated = buildInStage(Stages::instance().find(mScene), mTitle, mGraph, mLua, mProblems); }
    catch (...) {
        dropUnfinished(known);
        if (!mAdd) buildInStage(Stage::common(), mTitle, mBefore, mLua, mProblems);
        SceneNode::showAgain(mShownBefore);
        throw;
    }
    SceneNode::showAgain(mShownAfter);
}

void ApplyGraphCommand::undo() {
    flushPendingDeletes();
    mShownAfter = SceneNode::shownName();
    for (const auto& name : mCreated) destroyNodeNow(name);
    mCreated.clear();
    if (!mAdd) buildInStage(Stage::common(), mTitle, mBefore, mLua, mProblems);
    SceneNode::showAgain(mShownBefore);
}

// ── Refaire des nœuds ────────────────────────────────────────────────────────

void RebuildNodesCommand::tell(const std::vector<std::string>& problems) {
    for (const auto& problem : problems) ToastSystem::instance().toast(problem, ToastSeverity::Warning, 8.0f);
}

void RebuildNodesCommand::execute() {
    flushPendingDeletes();
    mShownBefore = SceneNode::shownName();
    mBefore = ProjectSerializer::captureGraph(editorPositions(), &mNames, true);
    json after = mBefore;
    mEdit(after);
    for (const auto& name : mNames) destroyNodeNow(name);
    const auto known = sceneNodes();
    std::vector<std::string> problems;
    try {
        const auto built = buildInStage(Stage::common(), mTitle, after, mLua, problems);
        mBuilt = {built.begin(), built.end()};
    } catch (...) {
        dropUnfinished(known);
        buildInStage(Stage::common(), mTitle, mBefore, mLua, problems);
        SceneNode::showAgain(mShownBefore);
        throw;
    }
    SceneNode::showAgain(mShownAfter);
    tell(problems);
}

void RebuildNodesCommand::undo() {
    flushPendingDeletes();
    mShownAfter = SceneNode::shownName();
    for (const auto& name : mBuilt) destroyNodeNow(name);
    std::vector<std::string> problems;
    buildInStage(Stage::common(), mTitle, mBefore, mLua, problems);
    SceneNode::showAgain(mShownBefore);
    tell(problems);
}

// ── Scènes ───────────────────────────────────────────────────────────────────

/// Ces nœuds et ceux qui partagent un objet 3D avec eux, de proche en proche, ainsi que les objets portés l'un par l'autre.
static std::set<std::string> withTies(const std::vector<std::string>& names) {
    std::set<std::string> all;
    std::vector<std::string> waiting;
    const auto take = [&](const std::string& name) {
        if (isSceneNode(name) && !SceneNode::find(name) && Animator::instance()->getRegisteredNode(name) && all.insert(name).second)
            waiting.push_back(name);
    };
    for (const auto& name : names) take(name);
    const auto links = Animator::instance()->getLinks();
    const auto everyone = sceneNodes();
    const auto carrierOf = [](const std::string& name) {
        const auto* node = Animator::instance()->getRegisteredNode(name);
        const auto* setting = node && node->getParamSpec() ? node->getParamSpec()->getParam("parent_node") : nullptr;
        return setting ? setting->stringVal : std::string();
    };
    while (!waiting.empty()) {
        const std::string name = std::move(waiting.back());
        waiting.pop_back();
        // Un objet et ceux qu'il porte ne se séparent pas : ils se perdraient d'un décor à l'autre.
        if (const auto carrier = carrierOf(name); !carrier.empty()) take(carrier);
        for (const auto& other : everyone) if (carrierOf(other) == name) take(other);
        for (const auto& l : links) {
            if (l.fromPort != "entity" || l.toPort != "entity") continue;
            if (l.fromNode == name) take(l.toNode);
            if (l.toNode == name) take(l.fromNode);
        }
    }
    return all;
}

static void setScene(json& graph, const std::string& scene) {
    for (auto& node : graph["nodes"]) {
        if (scene.empty()) node.erase("scene");
        else node["scene"] = scene;
    }
}

std::string makeScene(const std::vector<std::string>& nodes, const std::string& name, sol::state& lua) {
    const auto members = withTies(nodes);
    if (members.empty()) return {};
    const std::string scene = Animator::instance()->uniqueNodeName(name.empty() ? "Scene" : name);
    CommandManager::instance().execute(std::make_unique<RebuildNodesCommand>(trWith("Make scene '{}'", scene), members,
        [scene](json& graph) {
            setScene(graph, scene);
            // Au-dessus de ses nœuds.
            float x = 1e9f, y = 1e9f;
            for (const auto& node : graph["nodes"])
                if (const auto p = node.find("position"); p != node.end()) {
                    x = std::min(x, p->value("x", 0.0f));
                    y = std::min(y, p->value("y", 0.0f));
                }
            json own = {{"id", scene}, {"type", "SceneNode"}};
            if (x < 1e9f) own["position"] = {{"x", x}, {"y", y - 320.0f}};
            graph["nodes"].push_back(std::move(own));
        }, lua));
    return scene;
}

void moveToScene(const std::vector<std::string>& nodes, const std::string& scene, sol::state& lua) {
    if (!scene.empty() && !SceneNode::find(scene)) return;
    auto members = withTies(nodes);
    std::erase_if(members, [&](const std::string& name) {
        const auto& stage = Animator::instance()->getRegisteredNode(name)->getStage();
        return (stage ? stage->getName() : std::string()) == scene;
    });
    if (members.empty()) return;
    CommandManager::instance().execute(std::make_unique<RebuildNodesCommand>(
        scene.empty() ? tr("Take out of the scene") : trWith("Move to scene '{}'", scene), members,
        [scene](json& graph) { setScene(graph, scene); }, lua));
}

void dissolveScene(const std::string& scene, sol::state& lua) {
    if (!SceneNode::find(scene)) return;
    const auto members = SceneNode::members(scene);
    std::set<std::string> names(members.begin(), members.end());
    names.insert(scene);
    CommandManager::instance().execute(std::make_unique<RebuildNodesCommand>(trWith("Dissolve scene '{}'", scene), names,
        [scene](json& graph) {
            auto& nodes = graph["nodes"];
            nodes.erase(std::remove_if(nodes.begin(), nodes.end(), [&](const json& n) { return n["id"] == scene; }), nodes.end());
            auto& links = graph["links"];
            links.erase(std::remove_if(links.begin(), links.end(), [&](const json& l) { return l["from_node"] == scene || l["to_node"] == scene; }), links.end());
            setScene(graph, "");
        }, lua));
}

json captureSceneFile(const std::string& scene) {
    const auto members = SceneNode::members(scene);
    std::set<std::string> names(members.begin(), members.end());
    names.insert(scene);
    return {{"kind", "scene"}, {"version", BBFX_VERSION_STRING}, {"name", scene}, {"graph", captureScene(&names)}};
}

SceneShown showAddedScene(std::function<std::string()> name) {
    struct Memory { std::string before; bool shown = false; };
    auto memory = std::make_shared<Memory>();
    const std::string title = tr("Show the scene");
    return {std::make_unique<LambdaCommand>(title,
                [memory] { const auto& now = Stages::instance().getMix().to; memory->before = now ? now->getName() : std::string(); },
                [memory] { if (std::exchange(memory->shown, false)) Stages::instance().show(memory->before); }),
            std::make_unique<LambdaCommand>(title,
                [name] { if (const auto* scene = SceneNode::find(name())) scene->show(); },
                [memory, name] {        // joué avant que la scène ne parte
                    const auto* scene = SceneNode::find(name());
                    const auto* asked = Stages::instance().getAsked();
                    memory->shown = scene && (scene->isShown() || (asked && *asked == scene->getName()));
                })};
}

std::string addSceneFile(const json& document, sol::state& lua, std::vector<std::string>* problems, std::vector<std::string>* made) {
    if (!document.is_object() || document.value("kind", std::string()) != "scene" || !document.contains("graph"))
        throw std::runtime_error(tr("this is not a BBFx scene"));
    json graph = graphFromScript(document["graph"]);
    const auto name = document.value("name", std::string());
    const auto& nodes = graph["nodes"];
    if (std::none_of(nodes.begin(), nodes.end(), [&](const json& n) { return n["type"] == "SceneNode" && n["id"] == name; }))
        throw std::runtime_error(tr("this file has no scene in it"));
    const auto title = trWith("Add scene '{}'", name);
    auto command = std::make_unique<ApplyGraphCommand>(title, std::move(graph), true, lua);
    auto* done = command.get();
    const auto added = [done]() -> std::string {
        for (const auto& created : done->created())
            if (SceneNode::find(created)) return created;
        return {};
    };
    auto [before, after] = showAddedScene(added);
    auto all = std::make_unique<CompoundCommand>(title);
    all->add(std::move(before));
    all->add(std::move(command));
    all->add(std::move(after));
    CommandManager::instance().execute(std::move(all));
    if (problems) *problems = done->problems();
    if (made) *made = done->created();
    return added();
}

int reviveMissingNodes(sol::state& lua) {
    auto* animator = Animator::instance();
    if (!animator) return 0;
    flushPendingDeletes();
    std::vector<std::string> names;
    for (const auto& name : animator->getRegisteredNodeNames())
        if (const auto* missing = dynamic_cast<const MissingNode*>(animator->getRegisteredNode(name));
            missing && NodeTypeRegistry::instance().getType(missing->getWantedType()))
            names.push_back(name);
    for (const auto& name : names) {
        // Le retirer puis annuler : le nœud revient sous son vrai type, à sa place, avec ses liens.
        DeleteNodeCommand again(name, lua);
        again.execute();
        flushPendingDeletes();
        again.undo();
    }
    return static_cast<int>(names.size());
}

} // namespace bbfx
