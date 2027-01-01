#include "NodeEditorPanel.h"
#include "PanelText.h"
#include "../../core/Language.h"
#include "../../core/UserPaths.h"
#include "../ResourceEnumerator.h"
#include "../../core/Animator.h"
#include "../../core/AnimationNode.h"
#include "../../core/AnimationPort.h"
#include "../../core/PrimitiveNodes.h"
#include "../NodeTypeRegistry.h"
#include "../commands/CommandManager.h"
#include "../commands/NodeCommands.h"
#include "../project/NodeState.h"
#include "../../bindings/LuaJson.h"
#include "../commands/LinkCommands.h"
#include "../commands/EditCommands.h"
#include "../commands/GraphCommands.h"
#include "../nodes/SceneNode.h"
#include "../../core/Stage.h"
#include "../../core/ParamSpec.h"
#include "../../midi/MidiLearnManager.h"
#include "../nodes/Covering.h"
#include "../Debugger.h"
#include "../PresetLoader.h"
#include "../ToastSystem.h"
#include "../../core/AssetManifest.h"

#include <nlohmann/json.hpp>
#include <imgui.h>
#include <imgui_node_editor.h>
#include <imgui_node_editor_internal.h>
#include <imgui_stdlib.h>
#include <sol/sol.hpp>
#include <iostream>
#include <fstream>
#include <cstring>
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <functional>
#include <set>
#include <tuple>

namespace ned = ax::NodeEditor;

namespace bbfx {

int NodeEditorPanel::sCopyCounter = 0;
static constexpr float kAsleepAlpha = 0.45f;    // nœuds d'une scène qui dort
static constexpr float kReadable = 5.0f;        // hauteur d'un texte à l'écran, en points, sous laquelle il ne se lit plus

// ── Color map by node type name ───────────────────────────────────────────────
static const std::map<std::string, ImVec4> kNodeColors = {
    {"RootTimeNode",            {0.00f, 0.67f, 0.00f, 1.0f}}, // green
    {"LuaAnimationNode",        {0.87f, 0.87f, 0.87f, 1.0f}}, // white
    {"KeyboardManager",         {0.67f, 0.67f, 0.00f, 1.0f}}, // yellow
    {"MouseManager",            {0.67f, 0.67f, 0.00f, 1.0f}},
    {"JoystickManager",         {0.67f, 0.67f, 0.00f, 1.0f}},
    {"AudioCapture",            {1.00f, 0.53f, 0.00f, 1.0f}}, // orange
    {"AudioAnalyzerNode",       {1.00f, 0.53f, 0.00f, 1.0f}},
    {"BeatDetectorNode",        {1.00f, 0.53f, 0.00f, 1.0f}},
    {"LFONode",                 {0.00f, 0.53f, 1.00f, 1.0f}}, // blue
    {"RampNode",                {0.00f, 0.53f, 1.00f, 1.0f}},
    {"DelayNode",               {0.00f, 0.53f, 1.00f, 1.0f}},
    {"EnvelopeFollowerNode",    {0.00f, 0.53f, 1.00f, 1.0f}},
    {"PerlinFxNode",            {0.53f, 0.00f, 1.00f, 1.0f}}, // violet
    {"ShaderFxNode",            {0.53f, 0.00f, 1.00f, 1.0f}},
    {"TextureBlitter",          {0.53f, 0.00f, 1.00f, 1.0f}},
    {"WaveVertexShader",        {0.53f, 0.00f, 1.00f, 1.0f}},
    {"ColorShiftNode",          {0.53f, 0.00f, 1.00f, 1.0f}},
    {"TheoraClip",              {1.00f, 0.00f, 0.00f, 1.0f}}, // red
    {"TheoraClipNode",          {1.00f, 0.00f, 0.00f, 1.0f}},
    {"LiveCameraNode",          {1.00f, 0.00f, 0.00f, 1.0f}},
    {"SilhouetteNode",          {1.00f, 0.00f, 0.00f, 1.0f}},
    {"FixtureNode",             {0.98f, 0.72f, 0.25f, 1.0f}}, // ambre (lumière de scène)
    {"LightPatternNode",        {0.98f, 0.72f, 0.25f, 1.0f}},
    {"PictureLightsNode",       {0.98f, 0.72f, 0.25f, 1.0f}},
    {"LightGroupNode",          {0.98f, 0.72f, 0.25f, 1.0f}},
    {"DmxTapeNode",             {0.98f, 0.72f, 0.25f, 1.0f}},
    {"SubgraphNode",            {0.53f, 0.53f, 0.53f, 1.0f}}, // grey
    {"AccumulatorNode",         {0.40f, 0.40f, 0.40f, 1.0f}},
    // v3.4 Stage nodes
    {"WarpNode",                {0.90f, 0.50f, 0.10f, 1.0f}}, // orange (stage)
    {"BlendNode",               {0.90f, 0.50f, 0.10f, 1.0f}},
    // v3.4 Output nodes
    {"SpoutOutputNode",         {0.30f, 0.90f, 0.60f, 1.0f}}, // cyan-green (legacy alias)
    {"TextureShareOutputNode",  {0.30f, 0.90f, 0.60f, 1.0f}}, // cyan-green
    {"NdiOutputNode",           {0.20f, 0.70f, 0.90f, 1.0f}}, // light blue
    {"ArtnetOutputNode",        {0.90f, 0.50f, 0.90f, 1.0f}}, // magenta
};

ImVec4 NodeEditorPanel::nodeColor(const std::string& typeName) const {
    auto it = kNodeColors.find(typeName);
    if (it != kNodeColors.end()) return it->second;
    return {0.87f, 0.87f, 0.87f, 1.0f}; // default white
}

int NodeEditorPanel::categoryColumn(const std::string& typeName) const {
    // v3.5.2 Sprint S6 Lot X / Lot AU.5: categorical heuristic for left-to-right
    // reading. RootTimeNode → 0 (the lone root) ; other Inputs → 1 ; FX → 2 ;
    // Scene → 3 ; Output → 4. Critically NOTHING but RootTimeNode is column 0, so
    // no node ever lands on top of the `time` root.
    if (typeName == "RootTimeNode") return 0;
    static const std::set<std::string> kInputs = {
        "GamepadNode", "MidiInputNode", "OscInputNode", "AudioCaptureNode",
        "BeatDetectorNode", "JoystickRouterNode",
        "BandSplitNode", "AudioAnalyzerNode", "DmxInputNode", "DmxTapeNode"
    };
    static const std::set<std::string> kScene = {
        "SceneObjectNode", "BillboardLayerNode", "FullscreenOverlayNode",
        "MaterialBridgeNode", "MaterialNode", "TextureNode", "FacesNode",
        "CameraNode", "ShotNode", "LightNode", "LightRigNode", "FixtureNode", "TrussNode", "EnvironmentNode", "SkyboxNode", "FogNode", "ParticleNode",
        "SwarmNode", "GpuParticleNode", "TextNode", "RibbonNode", "SculptNode", "TunnelNode", "WorldNode", "GraphicNode",
        "VideoCrossfadeNode", "TheoraClipNode", "VideoLibraryNode", "VideoSlicerNode"
    };
    if (kInputs.count(typeName)) return 1;
    if (kScene.count(typeName))  return 3;
    if (typeName.find("OutputNode") != std::string::npos
     || typeName == "ArtnetVideoMapperNode"
     || typeName == "NdiOutputNode"
     || typeName == "TextureShareOutputNode"
     || typeName == "SpoutOutputNode") {
        return 4;
    }
    // FX default (TextureBlend, NoiseTexture, Spectrogram, Grayscale, Feedback,
    // ColorShift, ShaderFx, MaterialAnim, MultiTextureBank, TextureCycle, MathNode…)
    return 2;
}

// Rend l'éditeur actif le temps d'une lecture ou d'une écriture de position, puis
// remet celui qui l'était : ces méthodes servent pendant et hors du dessin.
class EditorScope {
public:
    explicit EditorScope(ned::EditorContext* context) : mPrevious(ned::GetCurrentEditor()) {
        ned::SetCurrentEditor(context);
    }
    ~EditorScope() { ned::SetCurrentEditor(mPrevious); }
    EditorScope(const EditorScope&) = delete;
    EditorScope& operator=(const EditorScope&) = delete;
private:
    ned::EditorContext* mPrevious;
};

// Estimated visual height of a node (px) — used by auto-layout before the node
// has been drawn (no cached rect yet). Matches roughly how imgui-node-editor
// sizes a node: header + one row per port + padding.
float NodeEditorPanel::estimatedNodeHeight(const std::string& name) const {
    auto cit = mCachedNodeRects.find(name);
    if (cit != mCachedNodeRects.end() && cit->second.h > 1.0f) return cit->second.h;
    auto* anim = Animator::instance();
    int nPorts = 0;
    if (anim) {
        if (auto* n = anim->getRegisteredNode(name)) {
            int ni = static_cast<int>(n->getInputs().size());
            int no = static_cast<int>(n->getOutputs().size());
            nPorts = std::max(ni, no);
        }
    }
    return 30.0f + static_cast<float>(nPorts) * 22.0f + 16.0f;
}

void NodeEditorPanel::autoLayoutNodes(const std::vector<std::string>& newNames, bool assumeFresh) {
    if (newNames.empty()) return;
    auto* anim = Animator::instance();
    if (!anim) return;
    // Un preset peut arriver pendant que l'éditeur ne se dessine pas (OBJ-353-112).
    EditorScope scope(mEditorContext);

    // Filter : only nodes that exist AND are at zero-ish position (preserve user layout).
    // A position is "zero-ish" if BOTH x and y are within [-1, 1] of zero — handles
    // freshly created nodes that imgui-node-editor hasn't yet positioned.
    // Also skip nodes that already have a pending position (e.g. restored from a
    // .bbfx-project via setNodePositions) — those win over auto-layout.
    auto isZeroish = [](float x, float y) { return std::abs(x) < 1.0f && std::abs(y) < 1.0f; };
    std::set<std::string> targets;
    for (auto& n : newNames) {
        auto it = mNodes.find(n);
        if (it == mNodes.end()) continue;
        // Skip a node only if it has a REAL pending position (e.g. restored from a
        // .bbfx-project) — i.e. a pending entry that isn't itself zero-ish. A
        // pending {0,0} (which is what builder-baked demos write) is NOT a real
        // position → let auto-layout override it (we push a new entry after, so
        // it wins on apply).
        bool hasRealPending = false;
        for (auto& pp : mPendingPositions)
            if (pp.name == n && !isZeroish(pp.x, pp.y)) { hasRealPending = true; break; }
        if (hasRealPending) continue;
        if (assumeFresh) {
            // Just-created node — definitely no position.
            targets.insert(n);
            continue;
        }
        ImVec2 pos = ned::GetNodePosition(it->second.id);
        if (isZeroish(pos.x, pos.y)) targets.insert(n);
    }
    if (targets.empty()) return;  // all positions already user-set / restored

    // BFS topological sort across the subgraph induced by `targets`.
    // depth[name] = max(depth[upstream]+1, categoryColumn(typeName)).
    // Cycles are tolerated via a "visited"+"in-progress" set : back-edges contribute
    // nothing new and stop the traversal at the cycle source.
    std::map<std::string, int> depth;
    std::map<std::string, int> inProgress;  // 0 = not visited, 1 = in stack, 2 = done

    std::function<int(const std::string&)> visit = [&](const std::string& name) -> int {
        auto stateIt = inProgress.find(name);
        if (stateIt != inProgress.end()) {
            if (stateIt->second == 1) return depth.count(name) ? depth[name] : 0;  // cycle
            return depth[name];                                                      // memo
        }
        inProgress[name] = 1;

        auto* node = anim->getRegisteredNode(name);
        int categoryDepth = node ? categoryColumn(node->getTypeName()) : 1;
        int maxUp = -1;

        if (node) {
            for (auto& [pname, port] : node->getInputs()) {
                if (!port) continue;
                auto sources = anim->getSourceNodes(port);
                for (auto* src : sources) {
                    if (!src) continue;
                    const std::string& sn = src->getName();
                    if (!targets.count(sn)) continue;  // ignore upstream outside our batch
                    int d = visit(sn);
                    if (d > maxUp) maxUp = d;
                }
            }
        }
        int finalDepth = std::max(categoryDepth, maxUp + 1);
        depth[name] = finalDepth;
        inProgress[name] = 2;
        return finalDepth;
    };
    for (auto& n : targets) visit(n);

    // ── Spatial layout (Sugiyama-style) ──────────────────────────────────────
    // 1) group nodes by column ; 2) within each column, order by the barycenter
    // (mean center-Y) of their upstream/downstream neighbours, in alternating
    // forward/backward sweeps → links cross as little as possible ; 3) stack
    // vertically using ESTIMATED node heights so tall nodes (GamepadNode ~20
    // ports, ParticleNode ~13) don't overlap the one below. Column 0 is reserved
    // for the RootTimeNode (categoryColumn) so nothing lands on top of `time`.
    constexpr float kColW = 340.0f;   // horizontal pitch between columns
    constexpr float kVGap = 50.0f;    // vertical gap between stacked nodes

    // Adjacency within `targets` (upstream = source nodes; downstream = consumers).
    std::map<std::string, std::vector<std::string>> upstreams, downstreams;
    int maxCol = 0;
    for (auto& n : targets) {
        maxCol = std::max(maxCol, depth[n]);
        auto* node = anim->getRegisteredNode(n);
        if (!node) continue;
        for (auto& [pname, port] : node->getInputs()) {
            if (!port) continue;
            for (auto* src : anim->getSourceNodes(port)) {
                if (!src) continue;
                const std::string& sn = src->getName();
                if (sn == n || !targets.count(sn)) continue;
                upstreams[n].push_back(sn);
                downstreams[sn].push_back(n);
            }
        }
    }

    // Columns, initial order = alphabetical (`targets` is a std::set → sorted).
    std::map<int, std::vector<std::string>> colNodes;
    for (auto& n : targets) colNodes[depth[n]].push_back(n);

    // Node heights + per-column Y assignment.
    std::map<std::string, float> nodeH, nodeY;
    for (auto& n : targets) nodeH[n] = estimatedNodeHeight(n);
    auto assignColumnY = [&](int col) {
        float y = 0.0f;
        for (auto& n : colNodes[col]) { nodeY[n] = y; y += nodeH[n] + kVGap; }
    };
    for (int c = 0; c <= maxCol; ++c) assignColumnY(c);

    auto centerOf = [&](const std::string& n) { return nodeY[n] + nodeH[n] * 0.5f; };
    auto barycenterUsing = [&](const std::string& n,
                               const std::map<std::string, std::vector<std::string>>& adj) -> float {
        auto it = adj.find(n);
        if (it == adj.end() || it->second.empty()) return centerOf(n);  // no neighbour → keep place
        float sum = 0.0f;
        for (auto& m : it->second) sum += centerOf(m);
        return sum / static_cast<float>(it->second.size());
    };

    // Alternating barycenter sweeps.
    for (int sweep = 0; sweep < 4; ++sweep) {
        if (sweep % 2 == 0) {                          // forward: order by upstreams
            for (int c = 1; c <= maxCol; ++c) {
                std::map<std::string, float> bc;
                for (auto& n : colNodes[c]) bc[n] = barycenterUsing(n, upstreams);
                std::stable_sort(colNodes[c].begin(), colNodes[c].end(),
                    [&](const std::string& a, const std::string& b) { return bc.at(a) < bc.at(b); });
                assignColumnY(c);
            }
        } else {                                       // backward: order by downstreams
            for (int c = maxCol - 1; c >= 0; --c) {
                std::map<std::string, float> bc;
                for (auto& n : colNodes[c]) bc[n] = barycenterUsing(n, downstreams);
                std::stable_sort(colNodes[c].begin(), colNodes[c].end(),
                    [&](const std::string& a, const std::string& b) { return bc.at(a) < bc.at(b); });
                assignColumnY(c);
            }
        }
    }

    // Le groupe se pose sous les nœuds déjà en place dans les mêmes colonnes : la
    // seconde copie d'un preset ne recouvre pas la première.
    float offsetY = 0.0f;
    std::map<std::string, std::pair<ImVec2, float>> placed;   // position, hauteur
    for (auto& [n, nd] : mNodes) {
        float x = 0.0f, y = 0.0f;
        if (targets.count(n) || !wantedPosition(n, x, y) || isZeroish(x, y)) continue;
        placed[n] = {{x, y}, estimatedNodeHeight(n)};
    }
    for (bool moved = true; moved;) {
        moved = false;
        for (auto& n : targets) {
            const float x = static_cast<float>(depth[n]) * kColW;
            const float top = nodeY[n] + offsetY, bottom = top + nodeH[n];
            for (auto& [other, box] : placed) {
                const float otherTop = box.first.y, otherBottom = otherTop + box.second;
                if (std::abs(box.first.x - x) >= kColW * 0.9f) continue;
                if (bottom + kVGap <= otherTop || otherBottom + kVGap <= top) continue;
                offsetY += otherBottom + kVGap - top;
                moved = true;
                break;
            }
            if (moved) break;
        }
    }

    for (int c = 0; c <= maxCol; ++c)
        for (auto& n : colNodes[c])
            mPendingPositions.push_back({n, static_cast<float>(c) * kColW, nodeY[n] + offsetY});
}

bool NodeEditorPanel::wantedPosition(const std::string& name, float& x, float& y) const {
    for (auto pp = mPendingPositions.rbegin(); pp != mPendingPositions.rend(); ++pp) {
        if (pp->name == name) { x = pp->x; y = pp->y; return true; }
    }
    const auto it = mNodes.find(name);
    if (it == mNodes.end()) return false;       // panneau encore jamais dessiné, ou nœud inconnu
    EditorScope scope(mEditorContext);
    const ImVec2 pos = ned::GetNodePosition(it->second.id);
    if (pos.x == FLT_MAX) return false;   // pas encore dessiné
    x = pos.x; y = pos.y;
    return true;
}

bool NodeEditorPanel::shownSize(const std::string& name, float& width, float& height) const {
    const auto it = mNodes.find(name);
    if (it == mNodes.end()) return false;
    EditorScope scope(mEditorContext);
    const ImVec2 size = ned::GetNodeSize(it->second.id);
    width = size.x, height = size.y;
    return width > 0.0f;
}

ImVec4 NodeEditorPanel::portColor(const std::string& portName) const {
    // v3.5.2 Sprint S6 Lot W — color convention.
    // entity-link ports (entity, *_source) → green
    if (portName == "entity"
     || portName.size() >= 7  && portName.compare(portName.size() - 7, 7, "_source") == 0) {
        return {0.40f, 0.90f, 0.40f, 1.0f};
    }
    // material producers/consumers → orange
    if (portName.rfind("material_", 0) == 0
     || portName == "material_in" || portName == "material_out") {
        return {1.00f, 0.60f, 0.20f, 1.0f};
    }
    // texture producers/consumers → magenta
    if (portName.rfind("texture_", 0) == 0
     || portName == "current_texture" || portName == "next_texture"
     || portName.find("slot_") == 0) {
        return {0.90f, 0.40f, 0.90f, 1.0f};
    }
    // trigger pulses (*_ready, frame_ready, playing) → yellow
    if (portName.size() >= 6 && portName.compare(portName.size() - 6, 6, "_ready") == 0) {
        return {0.95f, 0.85f, 0.20f, 1.0f};
    }
    if (portName == "playing" || portName == "trigger") {
        return {0.95f, 0.85f, 0.20f, 1.0f};
    }
    // default
    return {0.90f, 0.90f, 0.90f, 1.0f};
}

// ── Lifecycle ─────────────────────────────────────────────────────────────────

NodeEditorPanel::NodeEditorPanel(sol::state& lua) : mLua(lua) {
    ned::Config cfg;
    cfg.SettingsFile = ""; // Don't persist to file — positions managed by .bbfx-project
    // Sans cette réponse, la bibliothèque croit n'avoir jamais enregistré : elle réécrivait la place de tous les nœuds à chaque image.
    cfg.SaveSettings = [](const char*, size_t, ned::SaveReasonFlags, void*) { return true; };
    cfg.NavigateButtonIndex = 2; // Middle mouse button for canvas panning (avoid conflict with viewport right-click camera)
    mEditorContext = ned::CreateEditor(&cfg);

    // v3.5.2 Sprint S6 Lot X — auto-layout fresh preset-loaded nodes.
    mPresetCallback = Debugger::registerPresetLoadCallback(
        [this](const std::vector<std::string>& names) {
            this->autoLayoutNodes(names);
        });
}

NodeEditorPanel::~NodeEditorPanel() {
    Debugger::unregisterPresetLoadCallback(mPresetCallback);
    if (mEditorContext) {
        ned::DestroyEditor(mEditorContext);
        mEditorContext = nullptr;
    }
}

// ── Sync DAG → editor ─────────────────────────────────────────────────────────

void NodeEditorPanel::expectDrop(const std::string& nodeName) {
    mDropPresetId = 0;
    mDropNodes = {nodeName};
    mDropWait = 0;
}

// Place sous la souris les nœuds déposés, dès qu'ils sont tous arrivés dans l'éditeur.
// Appelé pendant le dessin : l'éditeur est actif.
void NodeEditorPanel::placeDroppedNodes() {
    if (mDropPresetId) {
        const auto* inst = PresetLoader::find(mDropPresetId);
        if (inst && inst->state == PresetLoader::State::Pending) return;
        if (inst && inst->state == PresetLoader::State::Loaded) mDropNodes = inst->nodes;
        mDropPresetId = 0;
        mDropWait = 0;
    }
    if (mDropNodes.empty()) return;

    std::vector<std::string> presetNodes;
    for (auto& n : mDropNodes)
        if (mNodes.count(n)) presetNodes.push_back(n);
    // Une création est différée d'une image ; un nœud jamais créé ne bloque pas les autres.
    if (presetNodes.size() < mDropNodes.size() && ++mDropWait < 30) return;
    mDropNodes.clear();
    if (presetNodes.empty()) return;
    const auto canvasPos = ned::ScreenToCanvas(mDropScreenPos);

    // Build adjacency from DAG links between these preset nodes
    auto* animator = Animator::instance();
    std::map<std::string, std::vector<std::string>> children; // parent → [children]
    std::set<std::string> hasParent;
    if (animator) {
        auto links = animator->getLinks();
        std::set<std::string> presetSet(presetNodes.begin(), presetNodes.end());
        for (auto& lk : links) {
            if (presetSet.count(lk.fromNode) && presetSet.count(lk.toNode)) {
                // Reverse direction: FX (target) is root, mesh (source) is child
                // This matches the visual flow: FX on left, mesh on right
                children[lk.toNode].push_back(lk.fromNode);
                hasParent.insert(lk.fromNode);
            }
        }
    }

    // Find roots (nodes with no parent within the preset)
    std::vector<std::string> roots;
    for (auto& n : presetNodes) {
        if (!hasParent.count(n)) roots.push_back(n);
    }
    if (roots.empty()) roots.push_back(presetNodes[0]); // fallback

    // BFS layout: horizontal = depth level, vertical = branch index
    constexpr float kLevelSpacingX = 300.0f;
    constexpr float kBranchSpacingY = 200.0f;
    std::set<std::string> visited;
    std::queue<std::pair<std::string, int>> bfsQueue; // (node, depth)
    std::map<int, int> depthCount; // how many nodes at each depth (for Y offset)

    for (auto& r : roots) {
        bfsQueue.push({r, 0});
        visited.insert(r);
    }

    while (!bfsQueue.empty()) {
        auto [nodeName, depth] = bfsQueue.front();
        bfsQueue.pop();

        int yIdx = depthCount[depth]++;
        float px = canvasPos.x + depth * kLevelSpacingX;
        float py = canvasPos.y + yIdx * kBranchSpacingY;
        mPendingPositions.push_back({nodeName, px, py});

        for (auto& child : children[nodeName]) {
            if (!visited.count(child)) {
                visited.insert(child);
                bfsQueue.push({child, depth + 1});
            }
        }
    }

    // Position any orphan nodes (not reached by BFS)
    float orphanX = canvasPos.x + static_cast<int>(depthCount.size()) * kLevelSpacingX;
    for (auto& n : presetNodes) {
        if (!visited.count(n)) {
            mPendingPositions.push_back({n, orphanX, canvasPos.y});
            orphanX += kLevelSpacingX;
        }
    }
}

void NodeEditorPanel::forgetNode(const std::string& name) {
    auto it = mNodes.find(name);
    if (it == mNodes.end()) return;
    mStaleNodeIds.push_back(it->second.id);
    for (auto& pin : it->second.inputPins) mStalePinIds.push_back(pin);
    for (auto& pin : it->second.outputPins) mStalePinIds.push_back(pin);
    mNodes.erase(it);
    mResync = true;
    // Also clean stale links referencing deleted nodes
    std::erase_if(mLinks, [&](const LinkData& lk) { return lk.fromNode == name || lk.toNode == name; });
    mCachedNodeRects.erase(name);
    std::erase_if(mPendingPositions, [&](const NodePosition& np) { return np.name == name; });
}

nlohmann::json NodeEditorPanel::takeAnnotations(const std::string& name) {
    nlohmann::json kept = nlohmann::json::object(), groups = nlohmann::json::array();
    for (std::size_t i = 0; i < mNodeGroups.size();) {
        auto& group = mNodeGroups[i];
        const auto place = std::find(group.memberNames.begin(), group.memberNames.end(), name);
        if (place == group.memberNames.end()) { ++i; continue; }
        groups.push_back({{"id", group.id}, {"at", i}, {"rank", place - group.memberNames.begin()}, {"name", group.name}, {"hue", group.hue}, {"typed", group.typed}});
        group.memberNames.erase(place);
        if (group.memberNames.empty()) mNodeGroups.erase(mNodeGroups.begin() + static_cast<std::ptrdiff_t>(i));
        else ++i;
    }
    kept["groups"] = std::move(groups);
    if (const auto note = mNodeComments.extract(name); !note.empty()) kept["comment"] = note.mapped();
    if (mTypedNotes.erase(name) > 0) kept["typed"] = true;
    if (mCollapsedNodes.erase(name) > 0) kept["collapsed"] = true;
    return kept;
}

void NodeEditorPanel::giveAnnotations(const std::string& name, const nlohmann::json& kept) {
    if (!kept.is_object()) return;
    const auto& groups = kept.at("groups");
    for (auto one = groups.rbegin(); one != groups.rend(); ++one) {      // à rebours : chaque rang retrouve son sens
        const int id = one->at("id").get<int>();
        auto group = std::find_if(mNodeGroups.begin(), mNodeGroups.end(), [id](const NodeGroup& g) { return g.id == id; });
        if (group == mNodeGroups.end()) {
            const auto at = std::min(one->at("at").get<std::size_t>(), mNodeGroups.size());
            group = mNodeGroups.insert(mNodeGroups.begin() + static_cast<std::ptrdiff_t>(at),
                                       NodeGroup{one->at("name").get<std::string>(), one->at("hue").get<float>(), {}, id, one->at("typed").get<bool>()});
        }
        auto& members = group->memberNames;
        const auto rank = std::min(one->at("rank").get<std::size_t>(), members.size());
        members.insert(members.begin() + static_cast<std::ptrdiff_t>(rank), name);
    }
    if (kept.contains("comment")) mNodeComments[name] = kept.at("comment").get<std::string>();
    if (kept.contains("typed")) mTypedNotes.insert(name);
    if (kept.contains("collapsed")) mCollapsedNodes.insert(name);
}

void NodeEditorPanel::renameNode(const std::string& from, const std::string& to) {
    const auto move = [&](auto& byName) {
        auto entry = byName.extract(from);
        byName.erase(to);       // ce qui restait d'un nœud parti sous ce nom
        if (entry.empty()) return;
        if constexpr (requires { entry.key(); }) entry.key() = to;
        else entry.value() = to;
        byName.insert(std::move(entry));
    };
    move(mNodes);
    if (const auto it = mNodes.find(to); it != mNodes.end()) it->second.name = to;
    move(mCachedNodeRects);
    move(mNodeComments);
    move(mTypedNotes);
    move(mPressedPositions);
    move(mCollapsedNodes);
    move(mSelectedNodes);
    if (mSelectedNode == from) mSelectedNode = to;
    if (mCommentTarget == from) mCommentTarget = to;
    for (auto& group : mNodeGroups) std::replace(group.memberNames.begin(), group.memberNames.end(), from, to);
    for (auto& pending : mPendingPositions) if (pending.name == from) pending.name = to;
    for (auto& link : mLinks) {
        if (link.fromNode == from) link.fromNode = to;
        if (link.toNode == from) link.toNode = to;
    }
}

/// Les broches d'un nœud suivent ses entrées ou ses sorties ; celles qui restent gardent leur numéro, donc leurs liens.
void NodeEditorPanel::syncPins(const AnimationNode& node, NodeData& shown) {
    const auto follow = [this](const AnimationNode::Ports& ports, auto& names, auto& pins) {
        const auto same = [](const std::string& name, const auto& port) { return name == port.first; };
        if (names.size() == ports.size() && std::equal(names.begin(), names.end(), ports.begin(), same)) return false;
        const auto oldNames = std::exchange(names, {});
        const auto oldPins = std::exchange(pins, {});
        for (const auto& [name, port] : ports) {
            const auto place = std::find(oldNames.begin(), oldNames.end(), name);
            names.push_back(name);
            pins.push_back(place == oldNames.end() ? ned::PinId(allocId()) : oldPins[place - oldNames.begin()]);
        }
        return true;
    };
    const bool inputs = follow(node.getInputs(), shown.inputNames, shown.inputPins);
    const bool outputs = follow(node.getOutputs(), shown.outputNames, shown.outputPins);
    if (inputs || outputs) {        // même en nombre égal, les noms qu'on lit sont à refaire
        shown.inputShown.clear();
        shown.outputShown.clear();
        shown.widths.clear();
    }
}

void NodeEditorPanel::syncFromDAG() {
    auto* animator = Animator::instance();
    if (!animator) return;

    auto names = animator->getRegisteredNodeNames();

    // Remove nodes no longer in DAG — also track their editor IDs for ned cleanup
    std::vector<std::string> toRemove;
    for (auto& [name, _] : mNodes)
        if (!animator->getRegisteredNode(name)) toRemove.push_back(name);
    for (auto& name : toRemove) forgetNode(name);

    // Add new nodes (links are synced afterwards in syncLinksFromDAG)
    std::vector<std::string> freshlyAdded;
    for (auto& name : names) {
        if (const auto known = mNodes.find(name); known != mNodes.end()) {
            if (const auto* node = animator->getRegisteredNode(name)) syncPins(*node, known->second);
            continue;
        }
        if (name.rfind("shell/", 0) == 0) continue; // hide internal TCP shell node

        auto* node = animator->getRegisteredNode(name);
        if (!node) continue;

        NodeData nd;
        nd.name     = name;
        nd.typeName = node->getTypeName();
        nd.id       = ned::NodeId(allocId());

        for (auto& [pname, _] : node->getInputs()) {
            nd.inputNames.push_back(pname);
            nd.inputPins.push_back(ned::PinId(allocId()));
        }
        for (auto& [pname, _] : node->getOutputs()) {
            nd.outputNames.push_back(pname);
            nd.outputPins.push_back(ned::PinId(allocId()));
        }

        mNodes[name] = std::move(nd);
        freshlyAdded.push_back(name);
    }

    // v3.5.2 Sprint S8 Lot AU.4 — never stack nodes: any node that just appeared
    // in the editor without a position (created via dbg.create / a demo builder /
    // the console, not via a project load which restores positions) gets
    // auto-laid-out by DAG flow. autoLayoutNodes() skips nodes that already have a
    // pending (project-restored) position, so this doesn't fight project loads.
    if (!freshlyAdded.empty()) autoLayoutNodes(freshlyAdded, /*assumeFresh=*/true);
}

void NodeEditorPanel::NodeData::readNames() {
    const auto& now = Language::instance();
    if (language == now.version() && inputShown.size() == inputNames.size() && outputShown.size() == outputNames.size()) return;
    if (language != now.version()) widths.clear();
    language = now.version();
    typeShown = now.nodeName(typeName);
    inputShown.clear();
    outputShown.clear();
    for (const auto& one : inputNames) inputShown.push_back(now.portName(typeName, one));
    for (const auto& one : outputNames) outputShown.push_back(now.portName(typeName, one));
}

// ── Pin lookup helper ─────────────────────────────────────────────────────────

ned::PinId NodeEditorPanel::findPin(const std::string& nodeName,
                                     const std::string& portName,
                                     bool output) const {
    auto it = mNodes.find(nodeName);
    if (it == mNodes.end()) return ned::PinId(0);
    auto& nd = it->second;
    if (output) {
        for (size_t i = 0; i < nd.outputNames.size(); ++i)
            if (nd.outputNames[i] == portName) return nd.outputPins[i];
    } else {
        for (size_t i = 0; i < nd.inputNames.size(); ++i)
            if (nd.inputNames[i] == portName) return nd.inputPins[i];
    }
    return ned::PinId(0);
}

// ── Sync links from DAG edges ─────────────────────────────────────────────────

void NodeEditorPanel::syncLinksFromDAG() {
    auto* animator = Animator::instance();
    if (!animator) return;

    auto dagLinks = animator->getLinks();

    // Build a set of existing link keys for fast lookup
    using Key = std::tuple<std::string, std::string, std::string, std::string>;
    auto linkKey = [](const std::string& fn, const std::string& fp,
                      const std::string& tn, const std::string& tp) { return Key(fn, fp, tn, tp); };

    std::set<Key> existingKeys;
    for (auto& lk : mLinks)
        existingKeys.insert(linkKey(lk.fromNode, lk.fromPort, lk.toNode, lk.toPort));

    // Build a set of DAG keys to detect stale links
    std::set<Key> dagKeys;
    for (auto& dl : dagLinks)
        dagKeys.insert(linkKey(dl.fromNode, dl.fromPort, dl.toNode, dl.toPort));

    // Remove stale links (present in mLinks but no longer in DAG)
    mLinks.erase(
        std::remove_if(mLinks.begin(), mLinks.end(), [&](const LinkData& lk) {
            return dagKeys.find(linkKey(lk.fromNode, lk.fromPort, lk.toNode, lk.toPort))
                   == dagKeys.end();
        }),
        mLinks.end());

    // Add new links from DAG
    for (auto& dl : dagLinks) {
        auto key = linkKey(dl.fromNode, dl.fromPort, dl.toNode, dl.toPort);
        if (existingKeys.count(key)) continue;

        auto startPin = findPin(dl.fromNode, dl.fromPort, true);
        auto endPin   = findPin(dl.toNode,   dl.toPort,   false);
        if (!startPin || !endPin) continue;

        LinkData lk;
        lk.id       = ned::LinkId(allocId());
        lk.startPin = startPin;
        lk.endPin   = endPin;
        lk.fromNode = dl.fromNode;
        lk.fromPort = dl.fromPort;
        lk.toNode   = dl.toNode;
        lk.toPort   = dl.toPort;
        mLinks.push_back(lk);
    }
}

// ── Render ────────────────────────────────────────────────────────────────────

void NodeEditorPanel::render() {
    const bool inFront = ImGui::Begin(trLabel("Node Editor"), nullptr,
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    mFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
    mDrawnAt = ImGui::GetFrameCount();

    if (!mEditorContext) {
        ImGui::TextDisabled(tr("(Node editor context not initialized)"));
        ImGui::End();
        return;
    }

    if (const auto* graph = Animator::instance(); graph && (std::exchange(mResync, false) || mSeenChanges != graph->getChanges())) {
        mSeenChanges = graph->getChanges();
        syncFromDAG();
        syncLinksFromDAG();
    }

    ned::SetCurrentEditor(mEditorContext);
    ned::Begin("DAG", {0, 0});

    // Clean up stale node/pin IDs from deferred deletes
    if (!mStaleNodeIds.empty()) {
        for (auto& id : mStaleNodeIds) ned::DeleteNode(id);
        mStaleNodeIds.clear();
    }
    if (!mStalePinIds.empty()) {
        mStalePinIds.clear(); // pins are cleaned with their node
    }

    placeDroppedNodes();

    // Deferred positioning for texture/material asset drops (same pattern)
    if (!mDropAssetNodeName.empty()) {
        auto canvasPos = ned::ScreenToCanvas(mDropAssetScreenPos);
        if (!mDropAssetTarget.empty()) {
            auto tIt = mNodes.find(mDropAssetTarget);
            if (tIt != mNodes.end()) {
                auto tpos = ned::GetNodePosition(tIt->second.id);
                auto tsz = ned::GetNodeSize(tIt->second.id);
                canvasPos.x = tpos.x + tsz.x + 50;
                canvasPos.y = tpos.y;  // align horizontally with target

                // Avoid stacking: shift down iteratively until no overlap
                constexpr float kNodeH = 80.0f;
                bool shifted = true;
                while (shifted) {
                    shifted = false;
                    for (auto& [name, nd] : mNodes) {
                        auto npos = ned::GetNodePosition(nd.id);
                        if (std::abs(npos.x - canvasPos.x) < 50 && std::abs(npos.y - canvasPos.y) < kNodeH) {
                            canvasPos.y = npos.y + kNodeH;
                            shifted = true;
                        }
                    }
                    for (auto& pp : mPendingPositions) {
                        if (std::abs(pp.x - canvasPos.x) < 50 && std::abs(pp.y - canvasPos.y) < kNodeH) {
                            canvasPos.y = pp.y + kNodeH;
                            shifted = true;
                        }
                    }
                }
            }
        }
        mPendingPositions.push_back({mDropAssetNodeName, canvasPos.x, canvasPos.y});
        mDropAssetNodeName.clear();
        mDropAssetTarget.clear();
    }

    auto* animator = Animator::instance();

    // De loin, un texte haut de quelques points ne se lit pas : un trait de sa longueur le remplace.
    const bool tiny = ImGui::GetTextLineHeight() < kReadable * ned::GetCurrentZoom();

    // ── Draw nodes ────────────────────────────────────────────────────────────
    const std::string* technical = nullptr;      // nom technique de ce que montre la souris
    std::string effects;                         // effets de l'objet dont elle montre le compte
    for (auto& entry : mNodes) {
        const std::string& name = entry.first;
        auto& nd = entry.second;
        auto* node = animator ? animator->getRegisteredNode(name) : nullptr;

        ImVec4 col = nodeColor(nd.typeName);
        bool nodeEnabled = true;
        if (node) nodeEnabled = node->isEnabled();

        // Gray out disabled nodes
        if (!nodeEnabled) {
            col = {0.35f, 0.35f, 0.35f, 1.0f};
            ned::PushStyleColor(ned::StyleColor_NodeBg, ImVec4(0.15f, 0.15f, 0.15f, 0.8f));
        } else if (node) {
            // v3.5.2 Sprint S6 Lot W: active border pulse green when the node is
            // currently producing — detected via output ports `*_ready` or `playing`
            // > 0.5. Pulse subtle (alpha 0.7..1.0 sine) to avoid visual fatigue in
            // long performance sessions.
            bool isActive = false;
            for (auto& [pname, port] : node->getOutputs()) {
                if (!port) continue;
                bool isReadyName = (pname.size() >= 6
                                  && pname.compare(pname.size() - 6, 6, "_ready") == 0);
                if ((isReadyName || pname == "playing") && port->getValue() > 0.5f) {
                    isActive = true;
                    break;
                }
            }
            if (!node->getErrorText().empty()) {
                col = ImVec4(1.0f, 0.3f, 0.3f, 1.0f);
            } else if (isActive) {
                float t  = static_cast<float>(ImGui::GetTime());
                float a  = 0.85f + 0.15f * std::sin(t * 2.0f);
                col = ImVec4(0.40f, 1.00f, 0.40f, a);
            }
        }
        // Un nœud d'une scène qui dort s'efface un peu.
        const bool asleep = node && node->getStage() && !node->getStage()->isAwake();
        if (asleep) col.w *= kAsleepAlpha;
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, asleep ? kAsleepAlpha : 1.0f);
        ned::PushStyleColor(ned::StyleColor_NodeBorder, col);

        // Hors de la vue, une ligne garde sa place sans être écrite.
        const auto place = ned::GetNodePosition(nd.id), size = ned::GetNodeSize(nd.id);
        const bool away = !nd.widths.empty() && size.x > 1.0f && !ImGui::IsRectVisible(place, {place.x + size.x, place.y + size.y});
        nd.readNames();
        nd.widths.resize(1 + nd.inputPins.size() + nd.outputPins.size());
        const auto row = [&nd, away, tiny, &col](std::size_t index, auto&& write) {
            if (away || (tiny && nd.widths[index] > 0.0f)) {
                const ImVec2 room{nd.widths[index], ImGui::GetTextLineHeight()};
                if (!away) {
                    const auto from = ImGui::GetCursorScreenPos();
                    const auto ink = index == 0 ? ImGui::GetColorU32(col) : ImGui::GetColorU32(ImGuiCol_TextDisabled);
                    ImGui::GetWindowDrawList()->AddRectFilled({from.x, from.y + room.y * 0.3f}, {from.x + room.x, from.y + room.y * 0.7f}, ink);
                }
                ImGui::Dummy(room);
                return;
            }
            const float left = ImGui::GetCursorScreenPos().x;
            write();
            nd.widths[index] = ImGui::GetItemRectMax().x - left;
        };
        ned::BeginNode(nd.id);

        // Title bar
        row(0, [&] {
            ImGui::PushStyleColor(ImGuiCol_Text, col);
            if (!nodeEnabled) {
                ImGui::Text(tr("[OFF] %s"), nd.typeShown.c_str());
            } else if (node && !node->getErrorText().empty()) {
                ImGui::Text(tr("[ERROR] %s"), nd.typeShown.c_str());
            } else {
                ImGui::TextUnformatted(nd.typeShown.c_str());
            }
            if (nd.typeShown != nd.typeName && ImGui::IsItemHovered()) technical = &nd.typeName;
            ImGui::PopStyleColor();
            ImGui::SameLine();
            ImGui::TextDisabled("  %s", name.c_str());

            // FX badge for SceneObjectNode — show count of connected FX nodes
            if (nd.typeName == "SceneObjectNode" && node) {
                int fxCount = 0;
                std::string fxTooltip;
                for (const auto& link : mLinks) {
                    if (link.fromNode != name || link.fromPort != "entity" || link.toPort != "entity") continue;
                    if (fxCount++) fxTooltip += "\n";
                    fxTooltip += link.toNode;
                }
                if (fxCount > 0) {
                    ImGui::SameLine();
                    ImGui::TextColored({0.5f, 1.0f, 0.5f, 1.0f}, tr("FX:%d"), fxCount);
                    if (ImGui::IsItemHovered()) effects = fxTooltip;
                }
            }
        });

        // Check if node is collapsed — only show connected pins
        bool isCollapsed = mCollapsedNodes.count(name) > 0;
        std::vector<ned::PinId> connectedPins;
        if (isCollapsed) {
            for (auto& lk : mLinks) {
                if (lk.fromNode == name || lk.toNode == name) {
                    connectedPins.push_back(lk.startPin);
                    connectedPins.push_back(lk.endPin);
                }
            }
            // Show collapse indicator
            ImGui::TextDisabled(tr("[collapsed]"));
        }

        // Input pins (left) — v3.5.2 Sprint S6 Lot W: per-port color via portColor()
        for (size_t i = 0; i < nd.inputPins.size(); ++i) {
            if (isCollapsed && std::find(connectedPins.begin(), connectedPins.end(), nd.inputPins[i]) == connectedPins.end())
                continue; // skip unconnected pins when collapsed
            const ImVec4 pcol = portColor(nd.inputNames[i]);
            ned::PushStyleColor(ned::StyleColor_PinRect,       pcol);
            ned::PushStyleColor(ned::StyleColor_PinRectBorder, pcol);
            ned::BeginPin(nd.inputPins[i], ned::PinKind::Input);
            row(1 + i, [&] {
                ImGui::Text("> %s", nd.inputShown[i].c_str());
                if (nd.inputShown[i] != nd.inputNames[i] && ImGui::IsItemHovered()) technical = &nd.inputNames[i];
                if (!isCollapsed && node) {
                    auto& inputs = node->getInputs();
                    auto it = inputs.find(nd.inputNames[i]);
                    if (it != inputs.end()) {
                        ImGui::SameLine();
                        ImGui::TextDisabled("%.3f", it->second->getValue());
                    }
                }
            });
            ned::EndPin();
            ned::PopStyleColor(2);
        }

        // Output pins (right) — same per-port color
        for (size_t i = 0; i < nd.outputPins.size(); ++i) {
            if (isCollapsed && std::find(connectedPins.begin(), connectedPins.end(), nd.outputPins[i]) == connectedPins.end())
                continue;
            const ImVec4 pcol = portColor(nd.outputNames[i]);
            ned::PushStyleColor(ned::StyleColor_PinRect,       pcol);
            ned::PushStyleColor(ned::StyleColor_PinRectBorder, pcol);
            ned::BeginPin(nd.outputPins[i], ned::PinKind::Output);
            row(1 + nd.inputPins.size() + i, [&] {
                ImGui::Text("%s >", nd.outputShown[i].c_str());
                if (nd.outputShown[i] != nd.outputNames[i] && ImGui::IsItemHovered()) technical = &nd.outputNames[i];
                if (!isCollapsed && node) {
                    auto& outputs = node->getOutputs();
                    auto it = outputs.find(nd.outputNames[i]);
                    if (it != outputs.end()) {
                        ImGui::SameLine();
                        ImGui::TextDisabled("%.3f", it->second->getValue());
                    }
                }
            });
            ned::EndPin();
            ned::PopStyleColor(2);
        }

        ned::EndNode();
        ImGui::PopStyleVar();
        ned::PopStyleColor(); // NodeBorder
        if (!nodeEnabled) ned::PopStyleColor(); // NodeBg
    }

    // Une bulle est une fenêtre à part : elle se place hors du repère du graphe.
    if (technical || !effects.empty()) {
        ned::Suspend();
        ImGui::SetTooltip("%s", technical ? technical->c_str() : effects.c_str());
        ned::Resume();
    }

    // ── Draw links ────────────────────────────────────────────────────────────
    // Plusieurs nœuds habillent le même objet : le lien de celui qu'on voit est vert et épais, les autres sont pâles.
    auto* anim = Animator::instance();
    std::map<std::string, std::vector<const Covering*>> dressers;
    if (anim)
        for (const auto* one : anim->nodesOf<Covering>())
            for (const auto& target : one->getCurrentTargets()) dressers[target].push_back(one);
    for (const auto& lk : mLinks) {
        const auto rivals = lk.toPort == "entity" ? dressers.find(lk.fromNode) : dressers.end();
        const auto* cover = rivals != dressers.end() && rivals->second.size() > 1 ? dynamic_cast<const Covering*>(anim->getRegisteredNode(lk.toNode)) : nullptr;
        if (!cover) {
            ned::Link(lk.id, lk.startPin, lk.endPin);
            continue;
        }
        const bool shown = cover->isEnabled() && std::none_of(rivals->second.begin(), rivals->second.end(), [&](const Covering* other) {
            return other->isEnabled() && other->getApplySeq(lk.fromNode) > cover->getApplySeq(lk.fromNode);
        });
        ned::Link(lk.id, lk.startPin, lk.endPin, shown ? ImVec4(0.40f, 1.00f, 0.40f, 1.00f) : ImVec4(0.90f, 0.90f, 0.90f, 0.40f), shown ? 4.0f : 2.0f);
    }

    // ── Handle new link creation ──────────────────────────────────────────────
    handleLinkCreation();

    // ── Suppression de liens (celle des nœuds passe par deleteSelection) ───────
    handleDeletion();

    // ── Context menu ──────────────────────────────────────────────────────────
    showNodeContextMenu();

    // ── Flow animation on links ─────────────────────────────────────────────
    if (!tiny)
        for (auto& lk : mLinks) ned::Flow(lk.id);

    // ── Ajout rapide : double-clic dans le vide de l'éditeur ─────────────────
    mHovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows | ImGuiHoveredFlags_RootWindow);
    if (ImGui::IsMouseDoubleClicked(0) && mHovered && !ned::GetHoveredNode() && !ned::GetHoveredLink() && !ned::GetHoveredPin())
        openQuickAddAt(ImGui::GetMousePos());       // pendant le dessin, la souris est déjà dans le repère du graphe

    // ── Auto-fit view after nodes are drawn (delay 3 frames for layout) ────
    if (mFitViewIn > 0 && !mNodes.empty() && --mFitViewIn == 0) ned::NavigateToContent(0.5f);

    // ── Selection tracking (must be inside Begin/End scope) ─────────────────
    if (mWantedSelection) {
        const bool drawn = std::all_of(mWantedSelection->begin(), mWantedSelection->end(), [this](const auto& n) { return mNodes.count(n) > 0; });
        if (drawn || ++mWantedFor > 10) {
            ned::ClearSelection();
            for (const auto& name : *mWantedSelection)
                if (const auto it = mNodes.find(name); it != mNodes.end()) ned::SelectNode(it->second.id, true);
            mWantedSelection.reset();
            if (std::exchange(mShowWanted, false)) ned::NavigateToSelection(false, 0.4f);
        }
    }
    if (!mWantedSelection) {
        int selCount = ned::GetSelectedObjectCount();
        std::vector<ned::NodeId> selectedIds(selCount > 0 ? selCount : 1);
        int actualCount = ned::GetSelectedNodes(selectedIds.data(), static_cast<int>(selectedIds.size()));

        std::set<std::string> newSelection;
        for (int i = 0; i < actualCount; ++i) {
            for (auto& [name, nd] : mNodes) {
                if (nd.id == selectedIds[i]) {
                    newSelection.insert(name);
                    break;
                }
            }
        }

        if (newSelection != mSelectedNodes) {
            mSelectedNodes = newSelection;

            // Derive primary selection (first alphabetically, or empty)
            std::string newPrimary = mSelectedNodes.empty() ? "" : *mSelectedNodes.begin();
            mSelectedNode = newPrimary;

            // Always fire callback when selection set changes — Inspector needs the full set
            if (mSelectionCallback) mSelectionCallback(mSelectedNode);

            if (mSelectedNodes.size() > 1) {
                std::cout << "[NodeEditor] Selected " << mSelectedNodes.size() << " nodes" << std::endl;
            }
        }
    }

    // Cache view rect for minimap (must be inside Begin/End scope)
    {
        auto* edCtx2 = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(mEditorContext);
        auto vr = edCtx2->GetViewRect();
        mViewRect[0] = vr.Min.x; mViewRect[1] = vr.Min.y;
        mViewRect[2] = vr.Max.x; mViewRect[3] = vr.Max.y;
    }

    // Cache node rects + mouse canvas position for hit-test during drag-drop
    // (drag-drop target is processed AFTER ned::End, so we can't call ned:: API there)
    for (auto& [name, nd] : mNodes) {
        auto npos = ned::GetNodePosition(nd.id);
        auto nsz = ned::GetNodeSize(nd.id);
        mCachedNodeRects[name] = {npos.x, npos.y, nsz.x, nsz.y};
    }
    // Un nœud déplacé à la souris modifie le projet, et s'annule.
    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        mPressedPositions.clear();
        for (const auto& [name, rect] : mCachedNodeRects) mPressedPositions[name] = {rect.x, rect.y};
    }
    if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
        std::vector<NodePosition> before, after;
        for (const auto& [name, from] : mPressedPositions) {
            const auto it = mCachedNodeRects.find(name);
            if (it == mCachedNodeRects.end() || (it->second.x == from.x && it->second.y == from.y)) continue;
            // Une place en attente vient du programme (Aligner, une annulation), pas de la souris.
            if (std::any_of(mPendingPositions.begin(), mPendingPositions.end(), [&it](const NodePosition& np) { return np.name == it->first; })) continue;
            before.push_back({name, from.x, from.y});
            after.push_back({name, it->second.x, it->second.y});
        }
        if (!after.empty())
            CommandManager::instance().keep(std::make_unique<LambdaCommand>(tr("Move nodes"),
                [this, after] { setNodePositions(after); }, [this, before] { setNodePositions(before); }));
        mPressedPositions.clear();
    }
    // Cache screen→canvas transformation for use after ned::End
    // Store two reference points to compute the linear transform
    mCanvasRef0 = ned::ScreenToCanvas({0, 0});
    mCanvasRef1 = ned::ScreenToCanvas({1, 0});

    ned::End();
    ned::SetCurrentEditor(nullptr);

    // Apply pending positions AFTER ned::End — SetNodePosition works outside Begin/End scope
    if (!mPendingPositions.empty()) {
        ned::SetCurrentEditor(mEditorContext);
        std::vector<NodePosition> remaining;
        for (auto& np : mPendingPositions) {
            auto it = mNodes.find(np.name);
            if (it != mNodes.end()) {
                ned::SetNodePosition(it->second.id, {np.x, np.y});
                np.attempts++;
                if (np.attempts < 3) remaining.push_back(np);
            } else {
                // Nœud pas encore arrivé : on attend, mais pas indéfiniment.
                if (++np.waited < 600) remaining.push_back(np);
            }
        }
        mPendingPositions = std::move(remaining);
        ned::SetCurrentEditor(nullptr);
    }

    // ── Node groups: visual rendering only (interactions in showNodeContextMenu via ned::Suspend) ──
    // Clean dead members from groups (BEFORE rendering to avoid iterator invalidation)
    for (size_t gi = 0; gi < mNodeGroups.size(); ++gi) {
        auto& grp = mNodeGroups[gi];
        grp.memberNames.erase(
            std::remove_if(grp.memberNames.begin(), grp.memberNames.end(),
                [this](const std::string& n) { return mNodes.find(n) == mNodes.end(); }),
            grp.memberNames.end());
        if (grp.memberNames.empty()) {
            mNodeGroups.erase(mNodeGroups.begin() + gi);
            --gi;
        }
    }

    for (const auto& group : mNodeGroups) {
        ImVec2 p1, p2;
        if (frameAround(group.memberNames, p1, p2))
            drawFrame(p1, p2, group.hue, 1.0f, shownTitle(group), "(" + std::to_string(group.memberNames.size()) + ")");
    }
    drawScenes();

    drawNotes();

    // ── Minimap (interactive overview in bottom-right corner) ──────────────
    // Une fenêtre à part : derrière un autre onglet, elle couvrirait celui-ci.
    if (inFront && !mNodes.empty() && mCachedNodeRects.size() >= 2) {
        // 1. Compute global bounds of ALL nodes (canvas coords)
        float gMinX = FLT_MAX, gMinY = FLT_MAX, gMaxX = -FLT_MAX, gMaxY = -FLT_MAX;
        for (auto& [name, rect] : mCachedNodeRects) {
            gMinX = std::min(gMinX, rect.x);
            gMinY = std::min(gMinY, rect.y);
            gMaxX = std::max(gMaxX, rect.x + rect.w);
            gMaxY = std::max(gMaxY, rect.y + rect.h);
        }
        if (gMinX >= FLT_MAX) goto skipMinimap;

        // 2. Check if the entire graph fits in the current view — if yes, hide minimap
        {
            float viewW = mViewRect[2] - mViewRect[0];
            float viewH = mViewRect[3] - mViewRect[1];
            float graphW = gMaxX - gMinX;
            float graphH = gMaxY - gMinY;
            if (graphW < viewW * 0.9f && graphH < viewH * 0.9f &&
                gMinX > mViewRect[0] && gMaxX < mViewRect[2] &&
                gMinY > mViewRect[1] && gMaxY < mViewRect[3]) {
                goto skipMinimap; // entire graph visible, no minimap needed
            }
        }

        {
            ImVec2 parentWinPos = ImGui::GetWindowPos();
            ImVec2 parentWinSize = ImGui::GetWindowSize();
            float mmW = 160, mmH = 110;
            float mmPad = 8.0f;
            ImVec2 mmPos = {parentWinPos.x + parentWinSize.x - mmW - 10,
                            parentWinPos.y + parentWinSize.y - mmH - 10};

            // Use a separate floating window so it captures mouse independently of node editor
            ImGui::SetNextWindowPos(mmPos);
            ImGui::SetNextWindowSize({mmW, mmH});
            ImGui::SetNextWindowBgAlpha(0.85f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 4.0f);
            ImGui::Begin("##Minimap", nullptr,
                ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoNav |
                ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoSavedSettings |
                ImGuiWindowFlags_NoDocking);

            // Recompute mmPos from the actual window position (may differ slightly)
            mmPos = ImGui::GetWindowPos();
            ImVec2 mmSz = ImGui::GetWindowSize();
            mmW = mmSz.x; mmH = mmSz.y;

            // World bounds = union of all nodes + current view
            float worldMinX = std::min(gMinX, mViewRect[0]);
            float worldMinY = std::min(gMinY, mViewRect[1]);
            float worldMaxX = std::max(gMaxX, mViewRect[2]);
            float worldMaxY = std::max(gMaxY, mViewRect[3]);
            float worldW = std::max(1.0f, worldMaxX - worldMinX);
            float worldH = std::max(1.0f, worldMaxY - worldMinY);

            float scaleX = (mmW - 2 * mmPad) / worldW;
            float scaleY = (mmH - 2 * mmPad) / worldH;
            float scale = std::min(scaleX, scaleY);

            float contentW = worldW * scale;
            float contentH = worldH * scale;
            float offsetX = mmPos.x + mmPad + (mmW - 2 * mmPad - contentW) * 0.5f;
            float offsetY = mmPos.y + mmPad + (mmH - 2 * mmPad - contentH) * 0.5f;

            auto canvasToMM = [&](float cx, float cy) -> ImVec2 {
                return {offsetX + (cx - worldMinX) * scale, offsetY + (cy - worldMinY) * scale};
            };

            ImDrawList* dl = ImGui::GetWindowDrawList();

            // Draw links
            for (auto& lk : mLinks) {
                auto fromIt = mCachedNodeRects.find(lk.fromNode);
                auto toIt = mCachedNodeRects.find(lk.toNode);
                if (fromIt != mCachedNodeRects.end() && toIt != mCachedNodeRects.end()) {
                    auto& fr = fromIt->second;
                    auto& tr = toIt->second;
                    ImVec2 p1 = canvasToMM(fr.x + fr.w, fr.y + fr.h * 0.5f);
                    ImVec2 p2 = canvasToMM(tr.x, tr.y + tr.h * 0.5f);
                    dl->AddLine(p1, p2, IM_COL32(255, 160, 50, 80), 1.0f);
                }
            }

            // Draw nodes
            for (auto& [name, rect] : mCachedNodeRects) {
                ImVec2 p1 = canvasToMM(rect.x, rect.y);
                ImVec2 p2 = canvasToMM(rect.x + rect.w, rect.y + rect.h);
                if (p2.x - p1.x < 6) p2.x = p1.x + 6;
                if (p2.y - p1.y < 4) p2.y = p1.y + 4;

                auto nodeIt = mNodes.find(name);
                ImVec4 col4 = nodeIt != mNodes.end() ? nodeColor(nodeIt->second.typeName) : ImVec4(0.8f,0.8f,0.8f,1);
                ImU32 fillCol = ImGui::ColorConvertFloat4ToU32({col4.x, col4.y, col4.z, 0.7f});
                ImU32 borderCol = ImGui::ColorConvertFloat4ToU32({col4.x, col4.y, col4.z, 1.0f});
                if (mSelectedNodes.count(name) > 0) {
                    fillCol = ImGui::ColorConvertFloat4ToU32({col4.x, col4.y, col4.z, 1.0f});
                    borderCol = IM_COL32(255, 255, 100, 255);
                }
                dl->AddRectFilled(p1, p2, fillCol);
                dl->AddRect(p1, p2, borderCol);
            }

            // Draw viewport rectangle
            {
                ImVec2 vp1 = canvasToMM(mViewRect[0], mViewRect[1]);
                ImVec2 vp2 = canvasToMM(mViewRect[2], mViewRect[3]);
                dl->AddRect(vp1, vp2, IM_COL32(255, 255, 255, 180), 0.0f, 0, 1.5f);
                dl->AddRectFilled(vp1, vp2, IM_COL32(255, 255, 255, 15));
            }

            // Interactive: click/drag in minimap window = navigate canvas
            // The window itself captures mouse, preventing node editor box-select
            if (ImGui::IsWindowHovered() && (ImGui::IsMouseClicked(0) || ImGui::IsMouseDragging(0))) {
                ImVec2 mousePos = ImGui::GetMousePos();
                float canvasX = worldMinX + (mousePos.x - offsetX) / scale;
                float canvasY = worldMinY + (mousePos.y - offsetY) / scale;
                float viewW = mViewRect[2] - mViewRect[0];
                float viewH = mViewRect[3] - mViewRect[1];
                ImRect target({canvasX - viewW * 0.5f, canvasY - viewH * 0.5f},
                              {canvasX + viewW * 0.5f, canvasY + viewH * 0.5f});
                ned::SetCurrentEditor(mEditorContext);
                auto* edCtxMM = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(mEditorContext);
                edCtxMM->NavigateTo(target, false, -1.0f);
                ned::SetCurrentEditor(nullptr);
            }

            ImGui::End(); // ##Minimap
            ImGui::PopStyleVar(2);
        }
    }
    skipMinimap:;

    // ── Save as Preset modal ─────────────────────────────────────────────────
    if (mShowSavePresetDialog) {
        ImGui::OpenPopup("Save as Preset");
        mShowSavePresetDialog = false;
        mPresetSaveFailed = false;
    }
    if (ImGui::BeginPopupModal(trLabel("Save as Preset"), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text(tr("Preset name:"));
        ImGui::SetNextItemWidth(250.0f);
        if (ImGui::InputText("##preset_name", mPresetNameBuf, sizeof(mPresetNameBuf))) mPresetSaveFailed = false;
        const std::string presetName(mPresetNameBuf);
        const bool taken = !presetName.empty() && presetNameTaken(presetName);
        if (taken) ImGui::TextColored({1.0f, 0.6f, 0.2f, 1.0f}, ResourceEnumerator::isMyScene(presetName)
            ? tr("One of your scenes already has this name.") : tr("A delivered preset already has this name."));
        else if (mPresetSaveFailed) ImGui::TextColored({1.0f, 0.4f, 0.3f, 1.0f}, tr("This preset could not be saved."));

        ImGui::Separator();
        ImGui::BeginDisabled(taken || presetName.empty());
        if (wideButton(trLabel("Save"), 100.0f)) {
            mPresetSaveFailed = !savePreset(presetName, mSelectedNode);
            if (!mPresetSaveFailed) ImGui::CloseCurrentPopup();
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        if (wideButton(trLabel("Cancel"), 100.0f)) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // ── Drag-drop target for all asset types ─────────────────────────────
    // Use window-level drop target (works even after ned::End)
    if (ImGui::BeginDragDropTargetCustom(ImGui::GetCurrentWindow()->ContentRegionRect,
                                          ImGui::GetCurrentWindow()->ID)) {
        // Objet 3D sous la souris au moment du dépôt, sinon celui déjà choisi.
        const auto aimedObject = [this]() -> std::string {
            const auto* animator = Animator::instance();
            const auto isObject = [&](const std::string& name) {
                const auto* node = animator ? animator->getRegisteredNode(name) : nullptr;
                return node && node->getTypeName() == "SceneObjectNode";
            };
            const auto at = screenToCanvasCached(mDropScreenPos);
            for (const auto& [name, rect] : mCachedNodeRects)
                if (at.x >= rect.x && at.x <= rect.x + rect.w && at.y >= rect.y && at.y <= rect.y + rect.h && isObject(name)) return name;
            return isObject(mSelectedNode) ? mSelectedNode : std::string();
        };
        // Accept mesh drag → create SceneObjectNode
        if (auto* payload = ImGui::AcceptDragDropPayload("MESH_NAME")) {
            std::string meshName(static_cast<const char*>(payload->Data));
            mDropScreenPos = ImGui::GetMousePos();
            std::string nodeName = meshName;
            // Remove extension for clean node name
            auto dotPos = nodeName.rfind('.');
            if (dotPos != std::string::npos) nodeName = nodeName.substr(0, dotPos);
            for (auto& ch : nodeName) { if (ch == '/' || ch == ' ') ch = '_'; }
            nodeName = Animator::instance()->uniqueNodeName(nodeName);
            sol::optional<sol::table> dbg = mLua["dbg"];
            if (dbg) {
                sol::optional<sol::function> cwpFn = (*dbg)["create_with_param"];
                if (cwpFn) (*cwpFn)("SceneObjectNode", nodeName, "mesh_file", meshName);
            }
            // Trigger deferred positioning at drop location
            expectDrop(nodeName);
        }
        if (auto* payload = ImGui::AcceptDragDropPayload("PRESET_NAME")) {
            std::string presetName(static_cast<const char*>(payload->Data));
            mDropScreenPos = ImGui::GetMousePos();
            mDropNodes.clear();
            mDropPresetId = Debugger::queuePreset(presetName, aimedObject());
        }
        // Accept particle drag → create ParticleNode with correct template
        if (auto* payload = ImGui::AcceptDragDropPayload("PARTICLE_NAME")) {
            std::string particleName(static_cast<const char*>(payload->Data));
            mDropScreenPos = ImGui::GetMousePos();
            // Generate a clean node name from the particle template name
            std::string nodeName = "particle_" + particleName;
            for (auto& ch : nodeName) { if (ch == '/' || ch == '.' || ch == ' ') ch = '_'; }
            nodeName = Animator::instance()->uniqueNodeName(nodeName);
            sol::optional<sol::table> dbg = mLua["dbg"];
            if (dbg) {
                sol::optional<sol::function> cwpFn = (*dbg)["create_with_param"];
                if (cwpFn) (*cwpFn)("ParticleNode", nodeName, "template", particleName);
            }
            // Trigger deferred positioning at drop location
            expectDrop(nodeName);
        }
        // Un effet déposé crée son nœud
        if (auto* payload = ImGui::AcceptDragDropPayload("COMPOSITOR_NAME")) {
            std::string compName(static_cast<const char*>(payload->Data));
            mDropScreenPos = ImGui::GetMousePos();
            // Generate a clean node name from the compositor name
            std::string nodeName = "comp_" + compName;
            // Replace dots/spaces with underscores for valid node name
            for (auto& ch : nodeName) { if (ch == '.' || ch == ' ') ch = '_'; }
            nodeName = Animator::instance()->uniqueNodeName(nodeName);
            sol::optional<sol::table> dbg = mLua["dbg"];
            if (dbg) {
                sol::optional<sol::function> cwpFn = (*dbg)["create_with_param"];
                if (cwpFn) (*cwpFn)("PostProcessNode", nodeName, "compositor", compName);
            }
            // Trigger deferred positioning at drop location
            expectDrop(nodeName);
        }
        // Accept texture → create TextureNode + auto-link to SceneObjectNode under cursor
        for (const auto& [kind, type] : {std::pair{"TEXTURE_NAME", "TextureNode"}, {"MATERIAL_NAME", "MaterialNode"},
                                         {"SHADER_NAME", "ShaderFxNode"}, {"VIDEO_NAME", "TheoraClipNode"}})
            if (auto* payload = ImGui::AcceptDragDropPayload(kind)) {
                const std::string file(static_cast<const char*>(payload->Data));
                mDropScreenPos = ImGui::GetMousePos();
                if (mCreateNodeFn) mCreateNodeFn(type, file, aimedObject());
            }
        if (auto* payload = ImGui::AcceptDragDropPayload("TEMPLATE_NAME")) {
            std::string tmplName(static_cast<const char*>(payload->Data));
            mDropScreenPos = ImGui::GetMousePos();
            if (mOpenTemplateFn) mOpenTemplateFn(tmplName);
        }
        // v3.5.2 Sprint S7 Lot Z — Heritage texture drop: auto-create
        // MaterialBridgeNode with the resolved filename, optionally linking
        // it to the SceneObject under cursor.
        if (auto* payload = ImGui::AcceptDragDropPayload("HERITAGE_TEXTURE")) {
            std::string heritageName(static_cast<const char*>(payload->Data));
            mDropScreenPos = ImGui::GetMousePos();
            const std::string linkTarget = aimedObject();
            // Resolve heritage name → OGRE filename + force-load via AssetCache.
            std::string filename = AssetManifest::instance().resolveAndLoad(heritageName);
            if (!filename.empty() && mCreateNodeFn) {
                std::string nodeName = "heritage_" + heritageName;
                for (auto& ch : nodeName) { if (ch == '.' || ch == ' ') ch = '_'; }
                // Reuse the TextureNode auto-link path — MaterialBridge will pick
                // up the OGRE texture by filename via its existing auto-wrap pipeline.
                mCreateNodeFn("TextureNode", filename, linkTarget);
                expectDrop(nodeName);
            }
        }
        ImGui::EndDragDropTarget();
    }

    ImGui::End();
}

// ── M10 — Save as Preset (extrait du modal pour testabilité) ──────────────────
// Première ligne d'un preset enregistré depuis le Studio : lui seul peut être remplacé.
static constexpr const char* kSavedPreset = "-- Preset saved from the Studio";

// ── Scènes ───────────────────────────────────────────────────────────────────

/// Le cadre d'une scène entoure ceux de ses groupes, titre compris.
static constexpr float kSceneMargin = 30.0f;

bool NodeEditorPanel::frameAround(const std::vector<std::string>& names, ImVec2& topLeft, ImVec2& bottomRight, float around) const {
    const float scale = mCanvasRef1.x - mCanvasRef0.x;
    if (std::abs(scale) < 0.0001f) return false;
    ImRect box(FLT_MAX, FLT_MAX, -FLT_MAX, -FLT_MAX);
    for (const auto& name : names)
        if (const auto it = mCachedNodeRects.find(name); it != mCachedNodeRects.end())
            box.Add(ImRect(it->second.x, it->second.y, it->second.x + it->second.w, it->second.y + it->second.h));
    if (box.Min.x >= FLT_MAX) return false;
    const float pad = 20.0f + around;
    constexpr float kTitle = 22.0f;
    const auto toScreen = [&](float x, float y) { return ImVec2{(x - mCanvasRef0.x) / scale, (y - mCanvasRef0.y) / scale}; };
    topLeft = toScreen(box.Min.x - pad, box.Min.y - pad - kTitle - around * 0.5f);
    bottomRight = toScreen(box.Max.x + pad, box.Max.y + pad);
    return true;
}

void NodeEditorPanel::drawFrame(ImVec2 topLeft, ImVec2 bottomRight, float hue, float strength,
                                const std::string& title, const std::string& note) const {
    const auto colour = [&](float saturation, float value, float alpha) {
        return ImGui::ColorConvertFloat4ToU32(ImColor::HSV(hue, saturation, value, alpha * strength));
    };
    auto* dl = ImGui::GetWindowDrawList();
    // De loin, les titres rapetissent avec le graphe sans devenir illisibles.
    const float scale = std::abs(mCanvasRef1.x - mCanvasRef0.x);
    const float size = ImGui::GetFontSize() * std::clamp(1.4f / std::max(scale, 0.0001f), 0.72f, 1.0f), height = size + 6.0f;
    auto* font = ImGui::GetFont();
    const auto widthOf = [&](const std::string& text) { return font->CalcTextSizeA(size, FLT_MAX, 0.0f, text.c_str()).x; };
    dl->AddRectFilled(topLeft, bottomRight, colour(0.3f, 0.4f, 0.15f), 8.0f);
    dl->AddRect(topLeft, bottomRight, colour(0.5f, 0.6f, 0.5f), 8.0f, 0, 1.5f);
    dl->AddRectFilled(topLeft, {bottomRight.x, topLeft.y + height}, colour(0.4f, 0.35f, 0.5f), 8.0f, ImDrawFlags_RoundCornersTop);
    const float noteWidth = widthOf(note);
    dl->PushClipRect(topLeft, {bottomRight.x - 8.0f, topLeft.y + height}, true);
    dl->AddText(font, size, {topLeft.x + 8.0f, topLeft.y + 3.0f}, colour(0.3f, 0.95f, 1.0f), title.c_str());
    if (topLeft.x + 24.0f + widthOf(title) + noteWidth < bottomRight.x)
        dl->AddText(font, size, {bottomRight.x - noteWidth - 8.0f, topLeft.y + 3.0f}, colour(0.0f, 0.75f, 0.8f), note.c_str());
    dl->PopClipRect();
}

/// Note d'un nœud : une étiquette jaune à son coin. Le texte se lit de près, sous la souris ou quand le nœud est choisi.
void NodeEditorPanel::drawNotes() const {
    const float scale = mCanvasRef1.x - mCanvasRef0.x;
    if (std::abs(scale) < 0.0001f) return;
    const float zoom = 1.0f / scale, line = ImGui::GetFontSize();
    auto* dl = ImGui::GetWindowDrawList();
    const ImVec2 windowPos = ImGui::GetWindowPos(), windowSize = ImGui::GetWindowSize();
    const bool hoverable = ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
    constexpr ImU32 kPaper = IM_COL32(205, 184, 60, 235), kEdge = IM_COL32(140, 122, 25, 255), kInk = IM_COL32(20, 18, 5, 255);
    for (const auto& entry : mNodeComments) {
        // Les notes et les titres d'un contenu livré se lisent dans la langue choisie ; le projet garde l'anglais.
        const std::string &name = entry.first, note = shownNote(name);
        const auto it = mCachedNodeRects.find(name);
        if (it == mCachedNodeRects.end()) continue;
        const ImVec2 corner{(it->second.x - mCanvasRef0.x) * zoom, (it->second.y - mCanvasRef0.y) * zoom};
        const ImRect tab(corner.x - 6.0f, corner.y - 6.0f, corner.x + 5.0f, corner.y + 5.0f);
        dl->AddRectFilled(tab.Min, tab.Max, kPaper, 2.0f);
        dl->AddRect(tab.Min, tab.Max, kEdge, 2.0f);
        const bool pointed = hoverable && ImGui::IsMouseHoveringRect({tab.Min.x - 3.0f, tab.Min.y - 3.0f}, {tab.Max.x + 3.0f, tab.Max.y + 3.0f});
        if (zoom < 0.7f && !pointed && mSelectedNodes.count(name) == 0) continue;
        const float width = std::min(line * 24.0f, std::max(line * 8.0f, windowSize.x - 24.0f));
        const ImVec2 text = ImGui::CalcTextSize(note.c_str(), nullptr, false, width);
        // Au-dessus du titre du groupe, sans sortir du panneau.
        const bool grouped = std::any_of(mNodeGroups.begin(), mNodeGroups.end(), [&](const auto& group) {
            return std::find(group.memberNames.begin(), group.memberNames.end(), name) != group.memberNames.end();
        });
        ImVec2 at{corner.x, corner.y - text.y - 12.0f - (grouped ? 42.0f * zoom : 0.0f)};
        at.x = std::clamp(at.x, windowPos.x + 8.0f, std::max(windowPos.x + 8.0f, windowPos.x + windowSize.x - text.x - 12.0f));
        at.y = std::max(at.y, windowPos.y + 8.0f);
        dl->AddRectFilled({at.x - 6.0f, at.y - 4.0f}, {at.x + text.x + 6.0f, at.y + text.y + 4.0f}, kPaper, 4.0f);
        dl->AddRect({at.x - 6.0f, at.y - 4.0f}, {at.x + text.x + 6.0f, at.y + text.y + 4.0f}, kEdge, 4.0f);
        dl->AddText(ImGui::GetFont(), line, at, kInk, note.c_str(), nullptr, width);
    }
}

void NodeEditorPanel::drawScenes() const {
    const auto& mix = Stages::instance().getMix();
    const auto* asked = Stages::instance().getAsked();
    for (const auto& [name, nd] : mNodes) {
        if (nd.typeName != "SceneNode") continue;
        const auto* scene = SceneNode::find(name);
        const auto members = SceneNode::members(name);
        ImVec2 p1, p2;
        if (!scene || !frameAround(members, p1, p2, kSceneMargin)) continue;
        const bool shown = scene->isShown(), leaving = !shown && mix.from == scene->getScenery() && mix.part() < 1.0f;
        const char* state = tr(shown ? "on screen" : leaving ? "leaving" : asked && *asked == name ? "next" : "asleep");
        // Teinte propre à chaque nom, la même d'une séance à l'autre.
        unsigned hash = 2166136261u;
        for (const unsigned char c : name) hash = (hash ^ c) * 16777619u;
        drawFrame(p1, p2, static_cast<float>(hash % 360) / 360.0f, shown || leaving ? 1.4f : 0.7f, name, state);
    }
}

void NodeEditorPanel::sceneMenu(const std::string& name) {
    const auto* scene = SceneNode::find(name);
    if (!scene) return;
    if (ImGui::MenuItem(trLabel("Show now"), nullptr, false, !scene->isShown() && scene->isEnabled())) scene->show();
    if (ImGui::MenuItem(trLabel("Show on the next bar"), nullptr, false, !scene->isShown() && scene->isEnabled())) scene->show(4);
    ImGui::Separator();
    if (ImGui::MenuItem(trLabel("Select the scene and its nodes"))) {
        const auto members = SceneNode::members(name);
        std::set<std::string> all(members.begin(), members.end());
        all.insert(name);
        setSelection(std::move(all));
    }
    if (ImGui::MenuItem(trLabel("Save as a scene file...")) && mSaveSceneFn) mSaveSceneFn(name);
    if (ImGui::MenuItem(trLabel("Dissolve (keep its nodes)"))) mBetweenFrames([this, name] { dissolveScene(name, mLua); });
}

void NodeEditorPanel::sceneMenuOfSelection() {
    if (mSelectedNodes.empty()) return;
    if (mSelectedNodes.size() == 1 && SceneNode::find(mSelectedNode)) {
        if (ImGui::BeginMenu(trLabel("Scene"))) {
            sceneMenu(mSelectedNode);
            ImGui::EndMenu();
        }
        return;
    }
    std::vector<std::string> names;
    bool inScene = false;
    for (const auto& name : mSelectedNodes) {
        const auto* node = Animator::instance()->getRegisteredNode(name);
        if (!node || node->getTypeName() == "RootTimeNode" || node->getTypeName() == "SceneNode") continue;
        names.push_back(name);
        inScene |= node->getStage() != nullptr;
    }
    if (names.empty() || !ImGui::BeginMenu(trLabel("Scene"))) return;
    if (ImGui::MenuItem(trLabel("Make a scene of the selection")))
        mBetweenFrames([this, names] {
            if (const auto scene = makeScene(names, "scene", mLua); !scene.empty()) {
                if (const auto* made = SceneNode::find(scene)) made->show();
                setSelection({scene});
            }
        });
    if (ImGui::BeginMenu(trLabel("Move to"))) {
        bool any = false;
        for (const auto& [name, nd] : mNodes) {
            if (nd.typeName != "SceneNode") continue;
            any = true;
            if (ImGui::MenuItem(name.c_str())) mBetweenFrames([this, names, scene = name] { moveToScene(names, scene, mLua); });
        }
        if (!any) ImGui::TextDisabled(tr("No scene yet"));
        ImGui::EndMenu();
    }
    if (ImGui::MenuItem(trLabel("Take out of the scene"), nullptr, false, inScene))
        mBetweenFrames([this, names] { moveToScene(names, "", mLua); });
    ImGui::EndMenu();
}

bool NodeEditorPanel::presetNameTaken(const std::string& presetName) {
    std::ifstream file(ResourceEnumerator::presetFile(presetName));
    std::string firstLine;
    return file && !(std::getline(file, firstLine) && firstLine.rfind(kSavedPreset, 0) == 0);
}

bool NodeEditorPanel::savePreset(const std::string& presetName, const std::string& nodeName) {
    if (presetName.empty()) return false;
    // Sécurité — le nom est saisi par l'utilisateur et concaténé dans un chemin :
    // on refuse tout séparateur, `..`, `:` (drive Windows) ou caractère de contrôle
    // pour empêcher l'écriture hors du dossier des presets.
    auto isUnsafe = [](const std::string& s) {
        if (s == "." || s == "..") return true;
        for (unsigned char c : s) {
            if (c == '/' || c == '\\' || c == ':' || c < 0x20) return true;
        }
        return s.find("..") != std::string::npos;
    };
    if (isUnsafe(presetName)) {
        std::cout << "[NodeEditor] Invalid preset name: " << presetName << std::endl;
        return false;
    }
    auto* animator = Animator::instance();
    const auto* node = animator ? animator->getRegisteredNode(nodeName) : nullptr;
    if (!node) return false;
    if (presetNameTaken(presetName)) return false;
    // Un preset enregistré par une version d'avant, dans `lua/presets`, est mis à jour sur place.
    const std::string path = ResourceEnumerator::presetFile(presetName);
    nlohmann::json state = captureNode(*node);
    state.erase("id");
    state.erase("scene");
    std::ostringstream code;
    code << kSavedPreset << "\n"
        << "return {\n"
        << "    name = " << luaLiteral(presetName) << ", version = 2, category = \"My presets\",\n"
        << "    description = " << luaLiteral(node->getTypeName() + " saved from the Studio") << ",\n"
        << "    build = function()\n"
        << "        return { state = " << luaLiteral(state, 8) << " }\n"
        << "    end\n"
        << "}\n";
    if (!UserPaths::writeWhole(path, code.str())) return false;
    std::cout << "[NodeEditor] Saved preset to " << path << std::endl;
    ResourceEnumerator::invalidateCache();          // les listes de presets le montrent
    if (onPresetSaved) onPresetSaved(presetName);
    return true;
}

// ── Link creation: drag pin → pin ─────────────────────────────────────────────

void NodeEditorPanel::handleLinkCreation() {
    if (!ned::BeginCreate()) return;

    ned::PinId startPinId, endPinId;
    if (ned::QueryNewLink(&startPinId, &endPinId)) {
        if (startPinId && endPinId) {
            // Find which nodes and ports these pins belong to
            std::string fromNode, fromPort, toNode, toPort;
            for (auto& [name, nd] : mNodes) {
                for (size_t i = 0; i < nd.outputPins.size(); ++i) {
                    if (nd.outputPins[i] == startPinId) {
                        fromNode = name;
                        fromPort = nd.outputNames[i];
                    }
                }
                for (size_t i = 0; i < nd.inputPins.size(); ++i) {
                    if (nd.inputPins[i] == endPinId) {
                        toNode = name;
                        toPort = nd.inputNames[i];
                    }
                }
            }

            // Handle reverse drag direction (input → output)
            if (fromNode.empty() || toNode.empty()) {
                fromNode.clear(); fromPort.clear();
                toNode.clear(); toPort.clear();
                for (auto& [name, nd] : mNodes) {
                    for (size_t i = 0; i < nd.outputPins.size(); ++i) {
                        if (nd.outputPins[i] == endPinId) {
                            fromNode = name;
                            fromPort = nd.outputNames[i];
                        }
                    }
                    for (size_t i = 0; i < nd.inputPins.size(); ++i) {
                        if (nd.inputPins[i] == startPinId) {
                            toNode = name;
                            toPort = nd.inputNames[i];
                        }
                    }
                }
            }

            bool valid = !fromNode.empty() && !toNode.empty() && fromNode != toNode;
            auto* from = Animator::instance()->getRegisteredNode(fromNode);
            auto* to = Animator::instance()->getRegisteredNode(toNode);
            if (valid && from && to && fromPort == "entity" && toPort == "entity" && !canShareEntity(*from, *to)) {
                valid = false;
                ned::Suspend();
                ImGui::SetTooltip(tr("These two nodes are not in the same scene:\na 3D object cannot be shared. Move one of them first."));
                ned::Resume();
            }
            if (valid) {
                // AcceptNewItem returns true only on mouse release (link confirmed)
                if (ned::AcceptNewItem({0.0f, 1.0f, 0.0f, 1.0f})) {
                    CommandManager::instance().execute(
                        std::make_unique<CreateLinkCommand>(fromNode, fromPort, toNode, toPort));
                    // ParamSpec fill + onLinkChanged() handled by linkPorts() inside the command
                }
            } else {
                ned::RejectNewItem({1.0f, 0.0f, 0.0f, 1.0f}); // red = reject
            }
        }
    }

    // Detect drag-link to void (QueryNewNode fires when link is dropped on empty canvas)
    ned::PinId newNodePinId;
    if (ned::QueryNewNode(&newNodePinId)) {
        if (ned::AcceptNewItem()) {
            // Find which node/port this pin belongs to
            for (auto& [name, nd] : mNodes) {
                for (size_t i = 0; i < nd.outputPins.size(); ++i) {
                    if (nd.outputPins[i] == newNodePinId) {
                        mPendingDragLink = {name, nd.outputNames[i], true, true};
                        openQuickAddAt(ImGui::GetMousePos());
                        goto endCreate;
                    }
                }
                for (size_t i = 0; i < nd.inputPins.size(); ++i) {
                    if (nd.inputPins[i] == newNodePinId) {
                        mPendingDragLink = {name, nd.inputNames[i], false, true};
                        openQuickAddAt(ImGui::GetMousePos());
                        goto endCreate;
                    }
                }
            }
        }
    }
    endCreate:
    ned::EndCreate();
}

// Handles both link and node deletion in a single BeginDelete/EndDelete scope.
// imgui-node-editor requires exactly one BeginDelete/EndDelete pair per frame.
void NodeEditorPanel::handleDeletion() {
    if (!ned::BeginDelete()) return;

    // ── Link deletion ─────────────────────────────────────────────────────────
    ned::LinkId deletedLinkId;
    while (ned::QueryDeletedLink(&deletedLinkId)) {
        if (ned::AcceptDeletedItem()) {
            for (auto it = mLinks.begin(); it != mLinks.end(); ++it) {
                if (it->id == deletedLinkId) {
                    // ParamSpec clear + onLinkChanged() handled by unlinkPorts() inside the command
                    CommandManager::instance().execute(
                        std::make_unique<DeleteLinkCommand>(
                            it->fromNode, it->fromPort, it->toNode, it->toPort));
                    mLinks.erase(it);
                    break;
                }
            }
        }
    }

    // ── Node deletion ─────────────────────────────────────────────────────────
    // Do NOT use ned::QueryDeletedNode/AcceptDeletedItem — it marks the node
    // as dead inside ned, causing ned::End() to crash when the node is still
    // in the Begin/End scope. Instead, reject all node deletions from ned and
    // handle them ourselves via gPendingDeletes.
    ned::NodeId deletedNodeId;
    while (ned::QueryDeletedNode(&deletedNodeId)) {
        ned::RejectDeletedItem(); // tell ned "no, don't delete it internally"
    }

    ned::EndDelete();
}

void NodeEditorPanel::showNodeContextMenu() {
    ned::Suspend();

    static std::string sSceneMenu;      // scène dont le cadre est sous la souris

    if (ned::ShowBackgroundContextMenu()) {
        mCreateMenuPos = ImGui::GetMousePos();
        mGroupMenu = 0;
        const auto under = [this](const std::vector<std::string>& names, float around = 0.0f) {
            ImVec2 p1, p2;
            return frameAround(names, p1, p2, around) && mCreateMenuPos.x >= p1.x && mCreateMenuPos.x <= p2.x &&
                   mCreateMenuPos.y >= p1.y && mCreateMenuPos.y <= p2.y;
        };
        for (const auto& group : mNodeGroups) {
            if (!under(group.memberNames)) continue;
            mGroupMenu = group.id;
            std::snprintf(mGroupNameBuf, sizeof(mGroupNameBuf), "%s", shownTitle(group).c_str());
            break;
        }
        sSceneMenu.clear();
        for (const auto& [name, nd] : mNodes)
            if (nd.typeName == "SceneNode" && under(SceneNode::members(name), kSceneMargin)) sSceneMenu = name;
        if (mGroupMenu != 0) {
            ImGui::OpenPopup("GroupContextMenu");
        } else {
            ImGui::OpenPopup("NodeCreationMenu");
        }
    }
    if (ImGui::BeginPopup("NodeCreationMenu")) {
        if (!sSceneMenu.empty() && SceneNode::find(sSceneMenu)) {
            if (ImGui::BeginMenu((trWith("Scene: {}", sSceneMenu) + "###Scene: " + sSceneMenu).c_str())) {
                sceneMenu(sSceneMenu);
                ImGui::EndMenu();
            }
            ImGui::Separator();
        }
        ImGui::TextDisabled(tr("Create Node"));
        ImGui::Separator();

        static int counter = 0;
        auto byCategory = NodeTypeRegistry::instance().getByCategory();

        // v3.5 Lot C: split categories into builtins and community groups so
        // plugin-contributed node types appear under a single "Community"
        // top-level menu, with a sub-menu per plugin.
        std::map<std::string, std::vector<const NodeTypeInfo*>> builtinCats;
        std::map<std::string, std::vector<const NodeTypeInfo*>> communitySubs;
        for (auto& [category, types] : byCategory) {
            const std::string prefix = "Community/";
            if (category.rfind(prefix, 0) == 0) {
                communitySubs[category.substr(prefix.size())] = types;
            } else {
                builtinCats[category] = types;
            }
        }

        auto emitNode = [&](const NodeTypeInfo* info) {
            if (ImGui::MenuItem((Language::instance().nodeName(info->typeName) + "###" + info->typeName).c_str())) {
                std::string name = Animator::instance()->uniqueNodeName(
                    info->typeName + "_" + std::to_string(++counter));
                CommandManager::instance().execute(addNode(info->typeName, name, mLua));
                auto canvasPos = ned::ScreenToCanvas(mCreateMenuPos);
                mPendingPositions.push_back({name, canvasPos.x, canvasPos.y});
            }
        };

        for (auto& [category, types] : builtinCats) {
            if (ImGui::BeginMenu(trLabel(category).c_str())) {
                for (auto* info : types) emitNode(info);
                ImGui::EndMenu();
            }
        }

        if (!communitySubs.empty()) {
            if (ImGui::BeginMenu(trLabel("Community"))) {
                for (auto& [sub, types] : communitySubs) {
                    if (ImGui::BeginMenu(sub.c_str())) {
                        for (auto* info : types) emitNode(info);
                        ImGui::EndMenu();
                    }
                }
                ImGui::EndMenu();
            }
        }

        ImGui::EndPopup();
    }

    // ── Link context menu (right-click on a link) ─────────────────────────────
    ned::LinkId contextLinkId;
    if (ned::ShowLinkContextMenu(&contextLinkId)) {
        mContextLinkId = contextLinkId;
        ImGui::OpenPopup("LinkContextMenu");
    }
    if (ImGui::BeginPopup("LinkContextMenu")) {
        if (ImGui::MenuItem(trLabel("Delete Link"))) {
            for (auto it = mLinks.begin(); it != mLinks.end(); ++it) {
                if (it->id == mContextLinkId) {
                    // ParamSpec clear + onLinkChanged() handled by unlinkPorts() inside the command
                    CommandManager::instance().execute(
                        std::make_unique<DeleteLinkCommand>(
                            it->fromNode, it->fromPort, it->toNode, it->toPort));
                    mLinks.erase(it);
                    break;
                }
            }
        }
        ImGui::EndPopup();
    }

    // ── Node context menu (right-click on a node) ────────────────────────────
    ned::NodeId contextNodeId;
    if (ned::ShowNodeContextMenu(&contextNodeId)) {
        // Find which node was right-clicked
        std::string contextName;
        for (auto& [name, nd] : mNodes) {
            if (nd.id == contextNodeId) { contextName = name; break; }
        }
        // If the right-clicked node is already in the multi-selection, keep the selection intact.
        // Otherwise (no selection or node not in selection), select just this node.
        if (!contextName.empty() && mSelectedNodes.find(contextName) == mSelectedNodes.end()) {
            mSelectedNode = contextName;
            mSelectedNodes = {contextName};
            ned::SelectNode(contextNodeId);
            if (mSelectionCallback) mSelectionCallback(contextName);
        }
        // Le menu vise le nœud cliqué ; le choix entier reste, pour les gestes sur plusieurs.
        if (!contextName.empty() && mSelectedNode != contextName) {
            mSelectedNode = contextName;
            if (mSelectionCallback) mSelectionCallback(contextName);
        }
        ImGui::OpenPopup("NodeContextMenu");
    }
    if (ImGui::BeginPopup("NodeContextMenu")) {
        // Enable/Disable toggle
        if (!mSelectedNode.empty()) {
            auto* animator = Animator::instance();
            auto* node = animator ? animator->getRegisteredNode(mSelectedNode) : nullptr;
            if (node) {
                // Le nœud visé dit le sens ; tout le choix suit, d'un seul geste.
                const bool on = !node->isEnabled();
                if (ImGui::MenuItem(on ? trLabel("Enable") : trLabel("Disable"))) enableNodes(on);
                ImGui::Separator();
            }
        }
        // MIDI Learn for input ports (v3.3)
        if (!mSelectedNode.empty()) {
            auto* animator = Animator::instance();
            auto* node = animator ? animator->getRegisteredNode(mSelectedNode) : nullptr;
            if (node && ImGui::BeginMenu(trLabel("MIDI Learn Port"))) {
                auto& mlm = MidiLearnManager::instance();
                for (auto& [portName, port] : node->getInputs()) {
                    bool isLearning = mlm.isLearning() &&
                        mlm.getLearnTarget().type == "port" &&
                        mlm.getLearnTarget().nodeName == mSelectedNode &&
                        mlm.getLearnTarget().portName == portName;
                    std::string label = Language::instance().portName(node->getTypeName(), portName);
                    // Show existing binding if any
                    for (auto& b : mlm.getBindings()) {
                        if (b.target.type == "port" && b.target.nodeName == mSelectedNode && b.target.portName == portName) {
                            label += " [CC#" + std::to_string(b.number) + "]";
                            break;
                        }
                    }
                    if (isLearning) label = ">> " + label + " <<";
                    if (ImGui::MenuItem((label + "###" + portName).c_str())) {
                        if (isLearning) {
                            mlm.cancelLearn();
                        } else {
                            MidiLearnTarget target;
                            target.type = "port";
                            target.nodeName = mSelectedNode;
                            target.portName = portName;
                            mlm.startLearn(target);
                        }
                    }
                }
                ImGui::EndMenu();
            }
            ImGui::Separator();
        }
        // Detach Particle (v3.2.4) — only for ParticleNodes with entity links
        if (!mSelectedNode.empty()) {
            auto* animator2 = Animator::instance();
            auto* selNode = animator2 ? animator2->getRegisteredNode(mSelectedNode) : nullptr;
            if (selNode && selNode->getTypeName() == "ParticleNode") {
                auto& inputs = selNode->getInputs();
                auto entityIt = inputs.find("entity");
                if (entityIt != inputs.end()) {
                    auto* entityPort = entityIt->second;
                    auto sourceNodes = animator2->getSourceNodes(entityPort);
                    if (!sourceNodes.empty()) {
                        if (ImGui::MenuItem(trLabel("Detach Particle"))) {
                            auto detach = std::make_unique<CompoundCommand>(trWith("Detach particle '{}'", mSelectedNode));
                            for (auto* source : sourceNodes)
                                if (source->getOutputs().count("entity"))
                                    detach->add(std::make_unique<DeleteLinkCommand>(source->getName(), "entity", mSelectedNode, "entity"));
                            CommandManager::instance().execute(std::move(detach));
                        }
                    }
                }
            }
        }
        // Node comment
        if (!mSelectedNode.empty()) {
            bool hasComment = mNodeComments.count(mSelectedNode) > 0;
            if (ImGui::MenuItem(hasComment ? trLabel("Edit Comment") : trLabel("Add Comment"))) {
                mShowCommentPopup = true;
                mCommentTarget = mSelectedNode;
                mCommentText = shownNote(mSelectedNode);
            }
            if (hasComment && ImGui::MenuItem(trLabel("Remove Comment"))) setNodeComment(mSelectedNode, "");
        }

        // Node group (Ctrl+G)
        if (mSelectedNodes.size() >= 2) {
            if (ImGui::MenuItem(trLabel("Group (Ctrl+G)"))) groupSelection();
        }

        // Remove from group (if node belongs to one)
        if (!mSelectedNode.empty()) {
            for (int gi = 0; gi < static_cast<int>(mNodeGroups.size()); ++gi) {
                auto& grp = mNodeGroups[gi];
                auto it = std::find(grp.memberNames.begin(), grp.memberNames.end(), mSelectedNode);
                if (it != grp.memberNames.end()) {
                    std::string menuLabel = trWith("Remove from \"{}\"", shownTitle(grp)) + "###Remove from " + grp.name;
                    if (ImGui::MenuItem(menuLabel.c_str())) changeGroups(tr("Edit group"), [&] { grp.memberNames.erase(it); });
                    break; // a node can only be in one group
                }
            }
        }

        sceneMenuOfSelection();

        // Collapse/Expand toggle
        if (!mSelectedNode.empty()) {
            bool collapsed = mCollapsedNodes.count(mSelectedNode) > 0;
            if (ImGui::MenuItem(collapsed ? trLabel("Expand") : trLabel("Collapse")))
                changeGroups(collapsed ? tr("Expand") : tr("Collapse"), [&] {
                    if (collapsed) mCollapsedNodes.erase(mSelectedNode);
                    else mCollapsedNodes.insert(mSelectedNode);
                });
        }

        // Align / Distribute — uses mCachedNodeRects (safe) + mPendingPositions (deferred apply)
        if (mSelectedNodes.size() >= 2 && ImGui::BeginMenu(trLabel("Align"))) {
            if (ImGui::MenuItem(trLabel("Top"))) alignSelection(Edge::Top);
            if (ImGui::MenuItem(trLabel("Bottom"))) alignSelection(Edge::Bottom);
            if (ImGui::MenuItem(trLabel("Left"))) alignSelection(Edge::Left);
            if (ImGui::MenuItem(trLabel("Right"))) alignSelection(Edge::Right);
            ImGui::EndMenu();
        }
        if (mSelectedNodes.size() >= 2 && ImGui::BeginMenu(trLabel("Distribute"))) {
            if (ImGui::MenuItem(trLabel("Horizontally (row)"))) distributeSelection(false);
            if (ImGui::MenuItem(trLabel("Vertically (column)"))) distributeSelection(true);
            ImGui::EndMenu();
        }

        // Batch apply FX — only when multi-select contains SceneObjectNodes
        if (mSelectedNodes.size() >= 2) {
            auto* anim3 = Animator::instance();
            std::vector<std::string> sceneObjs;
            for (auto& sn : mSelectedNodes) {
                auto* n = anim3 ? anim3->getRegisteredNode(sn) : nullptr;
                if (n && n->getTypeName() == "SceneObjectNode")
                    sceneObjs.push_back(sn);
            }
            if (sceneObjs.size() >= 2 && ImGui::BeginMenu(trLabel("Apply FX..."))) {
                static int fxCounter = 0;
                auto applyFx = [&](const std::string& typeName, const std::string& wanted) {
                    const std::string name = Animator::instance()->uniqueNodeName(wanted);
                    auto compound = std::make_unique<CompoundCommand>(trWith("Batch Apply {}", typeName));
                    compound->add(std::make_unique<CreateNodeCommand>(typeName, name, mLua));
                    for (auto& target : sceneObjs) {
                        compound->add(std::make_unique<CreateLinkCommand>(
                            target, "entity", name, "entity"));
                    }
                    CommandManager::instance().execute(std::move(compound));
                };
                if (ImGui::MenuItem(Language::instance().nodeLabel("PerlinFxNode").c_str())) {
                    applyFx("PerlinFxNode", "BatchPerlin_" + std::to_string(++fxCounter));
                }
                if (ImGui::MenuItem(Language::instance().nodeLabel("WaveVertexShader").c_str())) {
                    applyFx("WaveVertexShader", "BatchWave_" + std::to_string(++fxCounter));
                }
                ImGui::EndMenu();
            }
        }

        ImGui::Separator();
        if (ImGui::MenuItem(trLabel("Save as Preset"))) {
            mShowSavePresetDialog = true;
            std::memset(mPresetNameBuf, 0, sizeof(mPresetNameBuf));
            if (!mSelectedNode.empty()) {
                std::strncpy(mPresetNameBuf, mSelectedNode.c_str(), sizeof(mPresetNameBuf) - 1);
            }
        }
        ImGui::EndPopup();
    }

    // ── Quick-add popup rendering ──────────────────────────────────────────
    if (mShowQuickAdd) {
        ImGui::OpenPopup("QuickAddPopup");
        mShowQuickAdd = false;
    }
    if (ImGui::BeginPopup("QuickAddPopup")) {
        ImGui::SetNextItemWidth(250.0f);
        if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
        if (ImGui::InputText("##quickadd", mQuickAddBuf, sizeof(mQuickAddBuf))) mQuickAddSelection = 0;

        std::string filter(mQuickAddBuf);
        std::transform(filter.begin(), filter.end(), filter.begin(), ::tolower);

        // Build filtered list from node types
        auto byCategory = NodeTypeRegistry::instance().getByCategory();
        const bool moved = ImGui::IsKeyPressed(ImGuiKey_UpArrow) || ImGui::IsKeyPressed(ImGuiKey_DownArrow);
        if (ImGui::IsKeyPressed(ImGuiKey_UpArrow) && mQuickAddSelection > 0) mQuickAddSelection--;
        if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) mQuickAddSelection++;
        const bool confirmed = ImGui::IsKeyPressed(ImGuiKey_Enter, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false);
        const NodeTypeInfo* chosen = nullptr;
        const NodeTypeInfo* highlighted = nullptr;
        int idx = 0;
        for (auto& [cat, types] : byCategory) {
            for (auto* info : types) {
                const std::string shown = Language::instance().nodeName(info->typeName);
                if (!filter.empty() && !containsText(Language::instance().searchable({info->typeName}), filter)) continue;

                const bool selected = idx == mQuickAddSelection;
                if (selected) highlighted = info;
                if (ImGui::Selectable((shown + " (" + tr(cat) + ")###" + info->typeName + " (" + cat + ")").c_str(), selected)) chosen = info;
                if (selected && moved) ImGui::SetScrollHereY();
                idx++;
            }
        }
        if (mQuickAddSelection >= idx) mQuickAddSelection = idx > 0 ? idx - 1 : 0;
        if (confirmed && !chosen) chosen = highlighted;
        if (chosen) {
            quickAdd(chosen->typeName);
            ImGui::CloseCurrentPopup();
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Escape)) ImGui::CloseCurrentPopup();

        if (idx == 0) ImGui::TextDisabled(tr("No results"));

        ImGui::EndPopup();
    } else {
        mPendingDragLink.active = false;     // recherche refermée sans choix : le fil lâché est oublié
    }

    // ── Group context menu popup ────────────────────────────────────────────
    if (ImGui::BeginPopup("GroupContextMenu")) {
        const auto aimed = std::find_if(mNodeGroups.begin(), mNodeGroups.end(), [this](const NodeGroup& g) { return g.id == mGroupMenu; });
        if (aimed == mNodeGroups.end()) ImGui::CloseCurrentPopup();     // il est parti pendant que le menu était ouvert
        else groupMenu(*aimed);
        ImGui::EndPopup();
    }

    // ── Comment edit popup (outside ned scope) ─────────────────────────────
    if (mShowCommentPopup) {
        ImGui::OpenPopup("EditComment");
        mShowCommentPopup = false;
    }
    if (ImGui::BeginPopupModal(trLabel("EditComment"), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text(tr("Comment for: %s"), mCommentTarget.c_str());
        ImGui::SetNextItemWidth(300);
        ImGui::InputTextMultiline("##commentText", &mCommentText, {300, 100});
        ImGui::Separator();
        if (wideButton(trLabel("OK"), 80.0f)) {
            if (shownNote(mCommentTarget) != mCommentText) setNodeComment(mCommentTarget, mCommentText);
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (wideButton(trLabel("Cancel"), 80.0f)) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    ned::Resume();
}

/// Le menu d'un groupe, ouvert par un clic droit dans son cadre.
void NodeEditorPanel::groupMenu(NodeGroup& grp) {
    ImGui::TextDisabled(tr("Group: %s (%d nodes)"), shownTitle(grp).c_str(), static_cast<int>(grp.memberNames.size()));
    ImGui::Separator();

    // Rename
    ImGui::SetNextItemWidth(150);
    if (ImGui::InputText(trLabel("Name"), mGroupNameBuf, sizeof(mGroupNameBuf), ImGuiInputTextFlags_EnterReturnsTrue))
        if (shownTitle(grp) != mGroupNameBuf)
            changeGroups(tr("Edit group"), [&] { grp.name = mGroupNameBuf; grp.typed = true; });

    // Color : un glissé compte pour un geste.
    const float hue = grp.hue;
    ImGui::SliderFloat(trLabel("Color"), &grp.hue, 0.0f, 1.0f);
    if (ImGui::IsItemActivated()) mHueBefore = hue;
    if (ImGui::IsItemDeactivatedAfterEdit()) {
        const auto put = [this, id = grp.id](float value) { for (auto& group : mNodeGroups) if (group.id == id) group.hue = value; };
        CommandManager::instance().keep(std::make_unique<LambdaCommand>(tr("Edit group"),
            [put, now = grp.hue] { put(now); }, [put, was = mHueBefore] { put(was); }));
    }
    ImGui::SameLine();
    ImVec4 preview = ImColor::HSV(grp.hue, 0.5f, 0.7f);
    ImGui::ColorButton("##hue", preview);

    ImGui::Separator();

    if (ImGui::MenuItem(trLabel("Select all members"))) {
        ned::ClearSelection();
        for (auto& name : grp.memberNames) {
            auto it = mNodes.find(name);
            if (it != mNodes.end()) ned::SelectNode(it->second.id, true);
        }
        mSelectedNodes.clear();
        for (auto& name : grp.memberNames) mSelectedNodes.insert(name);
        mSelectedNode = mSelectedNodes.empty() ? "" : *mSelectedNodes.begin();
        if (mSelectionCallback) mSelectionCallback(mSelectedNode);
    }

    if (mSelectedNodes.size() > 0 && ImGui::MenuItem(trLabel("Add selection to group"))) {
        changeGroups(tr("Edit group"), [&] {
            leaveGroups(mSelectedNodes, grp.id);
            for (const auto& name : mSelectedNodes)
                if (std::find(grp.memberNames.begin(), grp.memberNames.end(), name) == grp.memberNames.end()) grp.memberNames.push_back(name);
        });
    }

    ImGui::Separator();

    // Ces deux gestes retirent le groupe : `grp` ne vaut plus rien après eux.
    const auto dissolve = [this, gone = grp.id] { std::erase_if(mNodeGroups, [gone](const NodeGroup& g) { return g.id == gone; }); };
    if (ImGui::MenuItem(trLabel("Ungroup (keep nodes)"))) {
        changeGroups(tr("Ungroup"), dissolve);
        ImGui::CloseCurrentPopup();
        return;
    }

    if (ImGui::MenuItem(trLabel("Delete group + all nodes"))) {
        const auto names = grp.memberNames;     // copiés : la suppression touche au groupe
        deleteNodes(names, mLua);               // une scène du groupe part avec tous ses nœuds
        dissolve();                             // l'horloge, qui reste, le gardait
        mSelectedNodes.clear();
        mSelectedNode.clear();
        ImGui::CloseCurrentPopup();
    }
}

void NodeEditorPanel::enableNodes(bool on) {
    auto names = mSelectedNodes;
    names.insert(mSelectedNode);
    auto gesture = std::make_unique<CompoundCommand>(on ? tr("Enable nodes") : tr("Disable nodes"));
    int count = 0;
    for (const auto& name : names)
        if (const auto* node = Animator::instance()->getRegisteredNode(name); node && node->isEnabled() != on) {
            gesture->add(std::make_unique<SetEnabledCommand>(name, !on, on));
            ++count;
        }
    if (count > 0) CommandManager::instance().execute(std::move(gesture));
}

void NodeEditorPanel::quickAdd(const std::string& type) {
    static int counter = 0;
    const std::string name = Animator::instance()->uniqueNodeName(type + "_" + std::to_string(++counter));
    if (mPendingDragLink.active) {
        // Un fil lâché dans le vide relie aussitôt le nœud créé.
        const auto& from = mPendingDragLink;
        const bool entity = from.portName == "entity";
        auto compound = std::make_unique<CompoundCommand>(tr("Quick create + link"));
        compound->add(addNode(type, name, mLua));
        if (from.isOutput)
            compound->add(std::make_unique<CreateLinkCommand>(from.nodeName, from.portName, name, entity ? "entity" : "in"));
        else
            compound->add(std::make_unique<CreateLinkCommand>(name, entity ? "entity" : "out", from.nodeName, from.portName));
        CommandManager::instance().execute(std::move(compound));
        mPendingDragLink.active = false;
    } else {
        CommandManager::instance().execute(addNode(type, name, mLua));
    }
    mPendingPositions.push_back({name, mQuickAddPos.x, mQuickAddPos.y});
}

void NodeEditorPanel::setNodeComment(const std::string& node, const std::string& text) {
    const auto known = mNodeComments.find(node);
    const std::string before = known == mNodeComments.end() ? "" : known->second;
    const bool typed = mTypedNotes.count(node) > 0;
    if (text == before && (typed || text.empty())) return;
    const auto write = [this, node](const std::string& content, bool byUser) {
        if (content.empty()) mNodeComments.erase(node);
        else mNodeComments[node] = content;
        if (byUser) mTypedNotes.insert(node);
        else mTypedNotes.erase(node);
    };
    CommandManager::instance().execute(std::make_unique<LambdaCommand>(text.empty() ? tr("Remove comment") : tr("Edit comment"),
        [write, text] { write(text, !text.empty()); }, [write, before, typed] { write(before, typed); }));
}

std::string NodeEditorPanel::shownTitle(const NodeGroup& group) { return group.typed ? group.name : tr(group.name); }

std::string NodeEditorPanel::shownNote(const std::string& node) const {
    const auto it = mNodeComments.find(node);
    if (it == mNodeComments.end()) return {};
    return mTypedNotes.count(node) > 0 ? it->second : tr(it->second);
}

void NodeEditorPanel::leaveGroups(const std::set<std::string>& names, int except) {
    for (auto& group : mNodeGroups)
        if (group.id != except) std::erase_if(group.memberNames, [&names](const std::string& name) { return names.count(name) > 0; });
}

void NodeEditorPanel::changeGroups(const std::string& title, const std::function<void()>& gesture) {
    const auto groups = mNodeGroups;        // les numéros des groupes sont gardés
    const auto folded = mCollapsedNodes;
    gesture();
    if (groups == mNodeGroups && folded == mCollapsedNodes) return;
    const auto put = [this](const std::vector<NodeGroup>& wanted, const std::set<std::string>& closed) {
        mNodeGroups = wanted;
        mCollapsedNodes = closed;
    };
    CommandManager::instance().keep(std::make_unique<LambdaCommand>(title,
        [put, now = mNodeGroups, closed = mCollapsedNodes] { put(now, closed); }, [put, groups, folded] { put(groups, folded); }));
}

void NodeEditorPanel::moveNodes(const std::string& title, const std::vector<NodePosition>& places) {
    std::vector<NodePosition> before;
    bool moved = false;
    for (const auto& one : places) {
        NodePosition was{one.name, 0.0f, 0.0f};
        if (!wantedPosition(one.name, was.x, was.y)) continue;
        moved = moved || was.x != one.x || was.y != one.y;
        before.push_back(was);
    }
    if (!moved) return;
    CommandManager::instance().execute(std::make_unique<LambdaCommand>(title,
        [this, places] { setNodePositions(places); }, [this, before] { setNodePositions(before); }));
}

void NodeEditorPanel::alignSelection(Edge edge) {
    std::vector<std::pair<std::string, NodeRect>> nodes;
    for (const auto& name : mSelectedNodes)
        if (const auto it = mCachedNodeRects.find(name); it != mCachedNodeRects.end()) nodes.emplace_back(name, it->second);
    if (nodes.size() < 2) return;
    NodeRect box = nodes.front().second;   // coins opposés de l'ensemble
    float right = box.x + box.w, bottom = box.y + box.h;
    for (const auto& [name, r] : nodes) {
        box.x = std::min(box.x, r.x);
        box.y = std::min(box.y, r.y);
        right = std::max(right, r.x + r.w);
        bottom = std::max(bottom, r.y + r.h);
    }
    std::vector<NodePosition> places;
    for (const auto& [name, r] : nodes) {
        const float x = edge == Edge::Left ? box.x : edge == Edge::Right ? right - r.w : r.x;
        const float y = edge == Edge::Top ? box.y : edge == Edge::Bottom ? bottom - r.h : r.y;
        places.push_back({name, x, y});
    }
    moveNodes(tr("Align"), places);
}

void NodeEditorPanel::distributeSelection(bool column) {
    std::vector<std::pair<std::string, NodeRect>> nodes;
    float shared = 0.0f;   // place commune sur l'autre axe : la moyenne
    for (const auto& name : mSelectedNodes)
        if (const auto it = mCachedNodeRects.find(name); it != mCachedNodeRects.end()) {
            nodes.emplace_back(name, it->second);
            shared += column ? it->second.x : it->second.y;
        }
    if (nodes.size() < 2) return;
    shared /= static_cast<float>(nodes.size());
    std::sort(nodes.begin(), nodes.end(), [column](const auto& a, const auto& b) {
        return column ? a.second.y < b.second.y : a.second.x < b.second.x;
    });
    const float gap = column ? 20.0f : 30.0f;
    float next = column ? nodes.front().second.y : nodes.front().second.x;
    std::vector<NodePosition> places;
    for (const auto& [name, r] : nodes) {
        places.push_back(column ? NodePosition{name, shared, next} : NodePosition{name, next, shared});
        next += (column ? r.h : r.w) + gap;
    }
    moveNodes(tr("Distribute"), places);
}

void NodeEditorPanel::groupSelection(std::string name) {
    if (mSelectedNodes.empty()) return;
    const bool typed = !name.empty();
    const auto taken = [this](const std::string& n) {
        return std::any_of(mNodeGroups.begin(), mNodeGroups.end(), [&](const NodeGroup& g) { return g.name == n; });
    };
    int number = static_cast<int>(mNodeGroups.size()) + 1;
    if (name.empty())
        while (taken(name = trWith("Group {}", number))) ++number;
    changeGroups(tr("Group nodes"), [&] {
        leaveGroups(mSelectedNodes, 0);
        std::erase_if(mNodeGroups, [](const NodeGroup& g) { return g.memberNames.empty(); });
        NodeGroup group;
        group.name = name;
        group.hue = static_cast<float>(number % 10) / 10.0f;
        group.memberNames.assign(mSelectedNodes.begin(), mSelectedNodes.end());
        group.typed = typed;
        mNodeGroups.push_back(std::move(group));
    });
}

bool NodeEditorPanel::aimsAtLink() const {
    if (!mFocused) return false;
    EditorScope scope(mEditorContext);
    std::vector<ned::LinkId> chosen(static_cast<std::size_t>(std::max(1, ned::GetSelectedObjectCount())));
    return ned::GetSelectedLinks(chosen.data(), static_cast<int>(chosen.size())) > 0;
}

bool NodeEditorPanel::selectLink(const std::string& from, const std::string& out, const std::string& to, const std::string& in) {
    const auto link = std::find_if(mLinks.begin(), mLinks.end(), [&](const LinkData& l) { return l.fromNode == from && l.fromPort == out && l.toNode == to && l.toPort == in; });
    if (link == mLinks.end()) return false;
    EditorScope scope(mEditorContext);
    ned::SelectLink(link->id);
    return true;
}

void NodeEditorPanel::setSelection(std::set<std::string> names) {
    mWantedSelection = names;
    mWantedFor = 0;
    // Panneau fermé : rien ne dessinera ce choix, mais le geste d'après doit porter sur lui.
    if (ImGui::GetFrameCount() - mDrawnAt <= 1) return;
    mSelectedNodes = std::move(names);
    mSelectedNode = mSelectedNodes.empty() ? "" : *mSelectedNodes.begin();
    if (mSelectionCallback) mSelectionCallback(mSelectedNode);
}

void NodeEditorPanel::clearSelection() {
    EditorScope scope(mEditorContext);
    ned::ClearSelection();
    mSelectedNode.clear();
    mSelectedNodes.clear();
    mWantedSelection.reset();
}

void NodeEditorPanel::deleteSelection() {
    const std::vector<std::string> names(mSelectedNodes.begin(), mSelectedNodes.end());
    mSelectedNode.clear();
    mSelectedNodes.clear();
    deleteNodes(names, mLua);
}

void NodeEditorPanel::duplicate(const std::vector<std::string>& names) {
    std::set<std::string> copies;
    for (const auto& [source, copy] : duplicateNodes(names, mLua)) {
        float x = 0.0f, y = 0.0f;
        EditorScope scope(mEditorContext);
        if (wantedPosition(source, x, y)) mPendingPositions.push_back({copy, x + 40.0f, y + 40.0f});
        copies.insert(copy);
    }
    if (!copies.empty()) setSelection(std::move(copies));
}

void NodeEditorPanel::copySelection() {
    auto* anim = Animator::instance();
    if (mSelectedNodes.empty() || !anim) return;
    mClipboard = {};
    mPastes = 0;

    // Une scène emporte ses nœuds. L'horloge est unique : elle n'est pas copiée, mais ses liens le sont.
    const auto names = withSceneMembers({mSelectedNodes.begin(), mSelectedNodes.end()});
    const std::set<std::string> copied(names.begin(), names.end());
    float cx = 0.0f, cy = 0.0f;
    int count = 0;
    for (const auto& name : names) {
        const auto* node = anim->getRegisteredNode(name);
        if (!node || node->getTypeName() == "RootTimeNode") continue;
        NodeSnapshot snap;
        snap.name = name;
        snap.typeName = node->getTypeName();
        snap.placed = wantedPosition(name, snap.relX, snap.relY);
        if (snap.placed) { cx += snap.relX; cy += snap.relY; ++count; }
        snap.state = captureNode(*node);
        mClipboard.nodes.push_back(std::move(snap));
    }
    if (count > 0)
        for (auto& snap : mClipboard.nodes) { snap.relX -= cx / static_cast<float>(count); snap.relY -= cy / static_cast<float>(count); }

    // Serialize internal links (both endpoints in selection)
    for (const auto& dl : anim->getLinks())
        if (copied.count(dl.fromNode) && copied.count(dl.toNode)) mClipboard.links.push_back({dl.fromNode, dl.fromPort, dl.toNode, dl.toPort});

    std::cout << "[NodeEditor] Copied " << mClipboard.nodes.size()
              << " nodes, " << mClipboard.links.size() << " links" << std::endl;
}

void NodeEditorPanel::paste() {
    if (mClipboard.nodes.empty()) return;
    auto* anim = Animator::instance();
    ++sCopyCounter;
    std::string suffix = "_copy" + std::to_string(sCopyCounter);

    // Build name mapping: original → pasted
    std::map<std::string, std::string> nameMap;
    for (auto& snap : mClipboard.nodes) {
        std::string newName = snap.name + suffix;
        // Ensure unique
        while (anim->getRegisteredNode(newName) || mNodes.count(newName))
            newName += "_";
        nameMap[snap.name] = newName;
    }

    // Build compound command
    auto compound = std::make_unique<CompoundCommand>(
        trWith("Paste {} nodes", mClipboard.nodes.size()));

    // Les scènes sont à la fin de la copie : elles se créent les premières. Un nœud collé sans sa
    // scène va dans celle qui est à l'image.
    for (auto snap = mClipboard.nodes.rbegin(); snap != mClipboard.nodes.rend(); ++snap) {
        auto state = snap->state;
        if (const auto scene = nameMap.find(state.value("scene", std::string())); scene != nameMap.end()) state["scene"] = scene->second;
        else state.erase("scene");
        // Un objet collé avec son porteur est porté par la copie de celui-ci.
        if (auto params = state.find("params"); params != state.end() && params->is_object())
            if (const auto carrier = nameMap.find(params->value("parent_node", std::string())); carrier != nameMap.end())
                (*params)["parent_node"] = carrier->second;
        auto create = std::make_unique<CreateNodeCommand>(snap->typeName, nameMap[snap->name], mLua, std::move(state));
        // Sa source de son est copiée avec lui : ne pas lui en chercher une autre.
        if (std::any_of(mClipboard.links.begin(), mClipboard.links.end(), [&](const LinkSnapshot& l) { return l.toNode == snap->name && l.toPort == "audio"; }))
            create->alone();
        compound->add(std::move(create));
    }

    // Les liens entre nœuds copiés ; ceux de l'horloge partent de l'horloge elle-même.
    const auto* rootTime = RootTimeNode::instance();
    for (const auto& lk : mClipboard.links) {
        const auto from = nameMap.find(lk.fromNode), to = nameMap.find(lk.toNode);
        const bool fromClock = rootTime && lk.fromNode == rootTime->getName();
        if (to == nameMap.end() || (from == nameMap.end() && !fromClock)) continue;
        compound->add(std::make_unique<CreateLinkCommand>(from == nameMap.end() ? lk.fromNode : from->second, lk.fromPort, to->second, lk.toPort));
    }

    CommandManager::instance().execute(std::move(compound));

    // Au centre de la vue, un peu plus décalé à chaque collage de la même copie.
    const ImVec2 viewCenter{(mViewRect[0] + mViewRect[2]) * 0.5f, (mViewRect[1] + mViewRect[3]) * 0.5f};
    const float shift = 40.0f * static_cast<float>(1 + mPastes++ % 8);
    for (const auto& snap : mClipboard.nodes)
        if (snap.placed) mPendingPositions.push_back({nameMap[snap.name], viewCenter.x + snap.relX + shift, viewCenter.y + snap.relY + shift});

    std::set<std::string> pastedNodes;
    for (const auto& [orig, pasted] : nameMap) pastedNodes.insert(pasted);
    setSelection(std::move(pastedNodes));

    std::cout << "[NodeEditor] Pasted " << nameMap.size() << " nodes" << std::endl;
}

void NodeEditorPanel::wireSelection() {
    if (mSelectedNodes.size() != 2) return;
    auto* animator = Animator::instance();
    const std::string& first = *mSelectedNodes.begin();
    const std::string& second = *mSelectedNodes.rbegin();
    const auto wire = [&](const std::string& from, const std::string& to) {
        auto* source = animator->getRegisteredNode(from);
        auto* target = animator->getRegisteredNode(to);
        if (!source || !target) return false;
        for (const auto& [out, outPort] : source->getOutputs())
            for (const auto& [in, inPort] : target->getInputs())
                if (out == in || (out == "out" && (in == "in" || in == "amplitude"))) {
                    const auto links = animator->getLinks();
                    if (std::any_of(links.begin(), links.end(), [&](const auto& l) { return l.fromNode == from && l.fromPort == out && l.toNode == to && l.toPort == in; }))
                        return true;        // déjà reliés
                    if (out == "entity" && in == "entity" && !canShareEntity(*source, *target)) {
                        ToastSystem::instance().toast(tr("These two nodes are not in the same scene:\na 3D object cannot be shared. Move one of them first."), ToastSeverity::Warning);
                        return true;
                    }
                    CommandManager::instance().execute(std::make_unique<CreateLinkCommand>(from, out, to, in));
                    return true;
                }
        return false;
    };
    if (!wire(first, second) && !wire(second, first))
        ToastSystem::instance().toast(tr("Smart wire: no compatible ports"), ToastSeverity::Warning);
}

void NodeEditorPanel::openQuickAdd() {
    EditorScope scope(mEditorContext);
    const ImVec2 centre{(mViewRect[0] + mViewRect[2]) * 0.5f, (mViewRect[1] + mViewRect[3]) * 0.5f};
    openQuickAddAt(mHovered ? ned::ScreenToCanvas(ImGui::GetMousePos()) : centre);
}

void NodeEditorPanel::openQuickAddAt(ImVec2 place) {
    mShowQuickAdd = true;
    mQuickAddPos = place;
    std::memset(mQuickAddBuf, 0, sizeof(mQuickAddBuf));
    mQuickAddSelection = 0;
}

void NodeEditorPanel::saveBookmark(int index) {
    std::copy(std::begin(mViewRect), std::end(mViewRect), mBookmarkRects[index]);
    mBookmarkSet[index] = true;
}

void NodeEditorPanel::restoreBookmark(int index) {
    if (!mBookmarkSet[index]) return;
    EditorScope scope(mEditorContext);
    const float* rect = mBookmarkRects[index];
    reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(mEditorContext)
        ->NavigateTo(ImRect({rect[0], rect[1]}, {rect[2], rect[3]}), true, -1.0f);
}

void NodeEditorPanel::reset() {
    mSelectedNode.clear();
    mSelectedNodes.clear();
    mNodeGroups.clear();
    mNodeComments.clear();
    mTypedNotes.clear();
    mCollapsedNodes.clear();
    mPendingPositions.clear();
    mPressedPositions.clear();
    std::fill(std::begin(mBookmarkSet), std::end(mBookmarkSet), false);
    mFitViewIn = 3;
}

nlohmann::json NodeEditorPanel::annotationsToJson() const {
    nlohmann::json groups = nlohmann::json::array();
    for (const auto& g : mNodeGroups) {
        groups.push_back({{"name", g.name}, {"hue", g.hue}, {"nodes", g.memberNames}});
        if (g.typed) groups.back()["typed"] = true;
    }
    return {{"groups", groups}, {"comments", mNodeComments}, {"typed", mTypedNotes}, {"collapsed", mCollapsedNodes}};
}

void NodeEditorPanel::annotationsFromJson(const nlohmann::json& j) {
    mNodeGroups.clear();
    for (const auto& g : j.value("groups", nlohmann::json::array())) {
        mNodeGroups.push_back({g.value("name", ""), g.value("hue", 0.5f), g.value("nodes", std::vector<std::string>{})});
        mNodeGroups.back().typed = g.value("typed", false);
    }
    mNodeComments = j.value("comments", std::map<std::string, std::string>{});
    mTypedNotes = j.value("typed", std::set<std::string>{});
    mCollapsedNodes = j.value("collapsed", std::set<std::string>{});
}

std::vector<NodeEditorPanel::NodePosition> NodeEditorPanel::getNodePositions() const {
    std::vector<NodePosition> positions;
    EditorScope scope(mEditorContext);
    for (auto& [name, nd] : mNodes) {
        float x = 0.0f, y = 0.0f;
        wantedPosition(name, x, y);   // (0, 0) tant que le nœud n'a pas de place
        positions.push_back({name, x, y});
    }
    return positions;
}

void NodeEditorPanel::setNodePositions(const std::vector<NodePosition>& positions) {
    // Append positions — some nodes may not be in mNodes yet
    // (syncFromDAG hasn't run). Apply what we can now, defer the rest.
    mPendingPositions.insert(mPendingPositions.end(), positions.begin(), positions.end());

    EditorScope scope(mEditorContext);
    for (auto& np : positions) {
        auto it = mNodes.find(np.name);
        if (it != mNodes.end()) ned::SetNodePosition(it->second.id, {np.x, np.y});
    }
}

void NodeEditorPanel::positionNodeNextTo(const std::string& newNodeName, const std::string& targetNodeName) {
    EditorScope scope(mEditorContext);
    auto tIt = mNodes.find(targetNodeName);
    if (tIt != mNodes.end()) {
        auto tpos = ned::GetNodePosition(tIt->second.id);
        auto tsz = ned::GetNodeSize(tIt->second.id);
        float px = tpos.x + tsz.x + 50;
        float py = tpos.y;  // align horizontally with target node

        // Avoid stacking: check ALL nodes (existing + pending) and shift down
        constexpr float kNodeHeight = 80.0f;
        bool shifted = true;
        while (shifted) {
            shifted = false;
            for (auto& [name, nd] : mNodes) {
                if (name == newNodeName) continue;
                auto npos = ned::GetNodePosition(nd.id);
                if (std::abs(npos.x - px) < 50 && std::abs(npos.y - py) < kNodeHeight) {
                    py = npos.y + kNodeHeight;
                    shifted = true;
                }
            }
            for (auto& pp : mPendingPositions) {
                if (std::abs(pp.x - px) < 50 && std::abs(pp.y - py) < kNodeHeight) {
                    py = pp.y + kNodeHeight;
                    shifted = true;
                }
            }
        }

        mPendingPositions.push_back({newNodeName, px, py});
    } else {
        mPendingPositions.push_back({newNodeName, 0, 0});
    }
}

} // namespace bbfx
