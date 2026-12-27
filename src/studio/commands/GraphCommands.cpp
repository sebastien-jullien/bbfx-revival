#include "GraphCommands.h"

#include <algorithm>
#include <iostream>
#include <set>

#include "../../core/Animator.h"
#include "../NodeTypeRegistry.h"
#include "../nodes/MissingNode.h"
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
    // L'horloge appartient au Studio : une scène s'y relie, elle ne la règle pas.
    auto& nodes = graph["nodes"];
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
    : mTitle(std::move(title)), mGraph(std::move(graph)), mAdd(add), mLua(lua) {}

std::vector<std::string> ApplyGraphCommand::build(const json& graph) {
    ProjectSerializer builder;
    const auto actual = builder.buildGraph(graph, mLua);
    mProblems = builder.problems();
    for (const auto& problem : mProblems) std::cerr << "[" << mTitle << "] " << problem << std::endl;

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

void ApplyGraphCommand::execute() {
    flushPendingDeletes();
    if (!mAdd) {
        mBefore = captureScene();
        for (const auto& name : sceneNodes()) destroyNodeNow(name);
    }
    mCreated = build(mGraph);
}

void ApplyGraphCommand::undo() {
    flushPendingDeletes();
    for (const auto& name : mCreated) destroyNodeNow(name);
    mCreated.clear();
    if (!mAdd) build(mBefore);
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
