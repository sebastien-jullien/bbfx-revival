#pragma once

#include <imgui.h>
#include <imgui_node_editor.h>
#include <string>
#include <functional>
#include <map>
#include <optional>
#include <vector>
#include <set>

#include <nlohmann/json.hpp>
#include <sol/forward.hpp>

namespace ax::NodeEditor { struct EditorContext; }

namespace bbfx {

class AnimationNode;

/// Displays the Animator DAG as an interactive node editor (imgui-node-editor).
/// Syncs bidirectionally with the Animator singleton: REPL and GUI share the same DAG.
class NodeEditorPanel {
public:
    explicit NodeEditorPanel(sol::state& lua);
    ~NodeEditorPanel();

    void render();

    /// M10 — sérialise un node en preset Lua (params réels). Extrait du modal
    /// « Save as Preset » pour être testable. Retourne true si le fichier a été écrit.
    /// Enregistre l'état complet d'un nœud comme preset. Rend false si le nom est refusé,
    /// déjà pris par un preset livré, ou si le fichier ne peut pas s'écrire.
    bool savePreset(const std::string& presetName, const std::string& nodeName);
    /// Vrai si ce nom est celui d'un preset livré. Un preset enregistré peut être remplacé.
    static bool presetNameTaken(const std::string& presetName);

    /// Callback invoked when the user selects a node. Parameter: node name.
    void setSelectionCallback(std::function<void(const std::string&)> cb) {
        mSelectionCallback = std::move(cb);
    }

    /// Returns the name of the currently selected node (primary), or "".
    const std::string& getSelectedNodeName() const { return mSelectedNode; }

    /// Suppr vise un lien : le graphe a le clavier et un lien y est choisi. L'éditeur le retire lui-même.
    bool aimsAtLink() const;
    /// Choisit un lien, comme un clic (essais). Faux s'il n'existe pas.
    bool selectLink(const std::string& from, const std::string& out, const std::string& to, const std::string& in);

    /// Returns all currently selected node names.
    const std::set<std::string>& getSelectedNodeNames() const { return mSelectedNodes; }

    // Accessors declared after private members (see below)

    /// Callback for creating nodes from drops (texture, material) with optional entity link.
    using CreateNodeFn = std::function<void(const std::string& nodeType, const std::string& paramValue,
                                             const std::string& targetNode)>;
    /// Ouverture d'un modèle de projet lâché sur l'éditeur.
    void setOpenTemplateCallback(std::function<void(const std::string&)> fn) { mOpenTemplateFn = std::move(fn); }
    void setCreateNodeCallback(CreateNodeFn fn) { mCreateNodeFn = std::move(fn); }

    /// Exécute une action entre deux images, quand aucun nœud n'est en cours de calcul.
    void setBetweenFrames(std::function<void(std::function<void()>)> fn) { mBetweenFrames = std::move(fn); }
    /// Un preset vient d'être enregistré sous ce nom : ce qui en avait été lu ne vaut plus.
    std::function<void(const std::string& name)> onPresetSaved;
    /// Enregistre une scène dans un fichier choisi par l'utilisateur.
    void setSaveSceneCallback(std::function<void(const std::string&)> fn) { mSaveSceneFn = std::move(fn); }

    /// Nouveau projet : plus de sélection, de groupes, de commentaires ni de vues mémorisées.
    void reset();
    /// Groupes, commentaires et nœuds repliés, enregistrés avec le projet.
    nlohmann::json annotationsToJson() const;
    void annotationsFromJson(const nlohmann::json& j);

    /// Désélectionne tout, dans l'éditeur aussi.
    void clearSelection();
    /// Sélectionne ces nœuds, dans l'éditeur aussi, dès qu'il les a dessinés.
    void setSelection(std::set<std::string> names);
    /// Choisit ces nœuds et amène la vue sur eux.
    void showNodes(std::set<std::string> names) { setSelection(std::move(names)); mShowWanted = true; }

    // Gestes sur la sélection, communs au menu, aux raccourcis et aux essais.
    enum class Edge { Top, Bottom, Left, Right };
    void alignSelection(Edge edge);
    /// Range la sélection en ligne ou en colonne.
    void distributeSelection(bool column);
    void groupSelection(std::string name = {});
    void deleteSelection();
    /// Allume ou éteint tous les nœuds choisis, d'un seul geste annulable.
    void enableNodes(bool on);
    void duplicateSelection() { duplicate({mSelectedNodes.begin(), mSelectedNodes.end()}); }
    void duplicate(const std::vector<std::string>& names);
    /// Copie la sélection et ses liens internes, pour paste.
    void copySelection();
    void paste();
    /// Relie les deux nœuds choisis par leurs premières prises compatibles.
    void wireSelection();
    /// Ouvre l'ajout rapide, sous la souris si elle est sur l'éditeur, au centre sinon.
    void openQuickAdd();
    /// Vues mémorisées, numérotées de 0 à 8.
    void saveBookmark(int index);
    void restoreBookmark(int index);
    bool hasBookmark(int index) const { return mBookmarkSet[index]; }

    /// Sélection faite dans un autre panneau : l'éditeur la reprend, sans rappeler personne.
    void selectNodeFromExternal(const std::string& name) {
        mSelectedNode = name;
        mSelectedNodes = name.empty() ? std::set<std::string>{} : std::set<std::string>{name};
        mWantedSelection = mSelectedNodes;
        mWantedFor = 0;
    }

    // ── Clipboard for copy-paste ────────────────────────────────────────────
    struct NodeSnapshot {
        std::string name, typeName;
        float relX = 0, relY = 0;        // position relative to selection centroid
        bool placed = false;             // faux : jamais dessiné, l'éditeur le rangera
        nlohmann::json state;            // voir captureNode
    };
    struct LinkSnapshot {
        std::string fromNode, fromPort, toNode, toPort;
    };
    struct ClipboardData {
        std::vector<NodeSnapshot> nodes;
        std::vector<LinkSnapshot> links;
    };

    struct NodePosition { std::string name; float x, y; int attempts = 0; int waited = 0; };
    std::vector<NodePosition> getNodePositions() const;
    void setNodePositions(const std::vector<NodePosition>& positions);

    /// Position a newly created node next to a target node (for viewport drops)
    void positionNodeNextTo(const std::string& newNodeName, const std::string& targetNodeName);

    /// Get the last drop screen position (set during drag-drop accept)
    ImVec2 getDropScreenPos() const { return mDropScreenPos; }

    /// Schedule positioning of a dropped asset node (texture/material) at the drop screen position
    void scheduleDropPosition(const std::string& nodeName, const std::string& target, ImVec2 screenPos) {
        mDropAssetNodeName = nodeName;
        mDropAssetTarget = target;
        mDropAssetScreenPos = screenPos;
    }

    /// Re-sync node/link data from the Animator DAG. Call after deferred deletes.
    void syncFromDAG();
    /// Les entrées montrées pour un nœud (essais).
    std::vector<std::string> shownInputs(const std::string& name) const {
        const auto found = mNodes.find(name);
        return found == mNodes.end() ? std::vector<std::string>{} : found->second.inputNames;
    }
    /// Les noms de ces entrées, tels qu'on les lit (essais).
    std::vector<std::string> shownNames(const std::string& name) const {
        const auto found = mNodes.find(name);
        return found == mNodes.end() ? std::vector<std::string>{} : found->second.inputShown;
    }

private:
    void syncLinksFromDAG();
    unsigned long mSeenChanges = 0;     ///< état du graphe à la dernière mise à jour
    bool mResync = true;
    void handleLinkCreation();
    void handleDeletion(); // handles both link and node deletion in one BeginDelete scope
    void showNodeContextMenu();

    /// Find the PinId for a given node name, port name and direction.
    ax::NodeEditor::PinId findPin(const std::string& nodeName,
                                   const std::string& portName,
                                   bool output) const;

    ImVec4 nodeColor(const std::string& typeName) const;

    /// v3.5.2 Sprint S6 Lot W: per-port color by name convention (entity-link / mat /
    /// tex / ready / default). Documented in USAGE.md "NodeEditor visual conventions".
    ImVec4 portColor(const std::string& portName) const;

    /// v3.5.2 Sprint S6 Lot X / AU.5: categorical column for auto-layout heuristic.
    /// 0 = RootTimeNode, 1 = other Inputs, 2 = FX, 3 = Scene, 4 = Output.
    int categoryColumn(const std::string& typeName) const;
    /// Estimated node height (px) for auto-layout before the node is drawn.
    float estimatedNodeHeight(const std::string& name) const;

public:
    /// v3.5.2 Sprint S6 Lot X: BFS topological sort + categorical clamp + spatial layout
    /// for `newNames`. Skips any node already at non-zero position (preserves user layout).
    /// Pushes positions into `mPendingPositions` (applied after `ned::End` like all others).
    /// Cycles in DAG (e.g. TextureFeedbackNode self-link) are handled via visited-set.
    /// Public depuis Sprint S7 Lot Z (test ALY-005 reel cycle DAG via Debugger).
    /// `assumeFresh` = the nodes were just created (no position yet) → skip the
    /// ned::GetNodePosition() probe (which crashes on a not-yet-rendered node id).
    /// Used by syncFromDAG() when new nodes appear from a builder/console.
    /// Utilisable hors du dessin : l'éditeur est activé le temps de la lecture.
    void autoLayoutNodes(const std::vector<std::string>& newNames, bool assumeFresh = false);
    /// Le nœud va être détruit : son entrée est refaite s'il réapparaît sous le même nom.
    void forgetNode(const std::string& name);
    /// Retire et rend ce que l'éditeur sait d'un nœud supprimé : ses groupes, sa note, son repli. Pas dans forgetNode :
    /// un nœud refait sous le même nom les garde.
    nlohmann::json takeAnnotations(const std::string& name);
    void giveAnnotations(const std::string& name, const nlohmann::json& kept);
    /// Un nœud change de nom : place, sélection, groupe, commentaire et repli le suivent.
    void renameNode(const std::string& from, const std::string& to);
    /// Position voulue d'un nœud : celle en attente si elle existe, sinon celle de l'éditeur.
    /// Rend false si le nœud est inconnu.
    bool wantedPosition(const std::string& name, float& x, float& y) const;
    /// Taille d'un nœud tel qu'il est dessiné ; faux s'il ne l'a pas encore été.
    bool shownSize(const std::string& name, float& width, float& height) const;
private:

    ax::NodeEditor::EditorContext* mEditorContext = nullptr;
    int mPresetCallback = -1;

    struct NodeData {
        std::vector<float> widths;      ///< largeur de chaque ligne la dernière fois qu'elle a été dessinée
        std::string name;
        std::string typeName;
        ax::NodeEditor::NodeId id;
        std::vector<ax::NodeEditor::PinId> inputPins;
        std::vector<ax::NodeEditor::PinId> outputPins;
        std::vector<std::string> inputNames;
        std::vector<std::string> outputNames;
        // Les mêmes noms tels qu'on les lit, refaits quand la langue change.
        std::string typeShown;
        std::vector<std::string> inputShown, outputShown;
        unsigned language = 0;

        void readNames();
    };
    void syncPins(const AnimationNode& node, NodeData& shown);

    struct LinkData {
        ax::NodeEditor::LinkId id;
        ax::NodeEditor::PinId  startPin;
        ax::NodeEditor::PinId  endPin;
        std::string fromNode, fromPort, toNode, toPort;
    };

    std::map<std::string, NodeData> mNodes;    // key = node name
    std::vector<LinkData> mLinks;

    // ID counters (imgui-node-editor needs unique integer IDs)
    int mNextId = 1;
    int allocId() { return mNextId++; }

    sol::state& mLua;

    std::string mSelectedNode;                   // primary selection (first of multi-select)
    std::set<std::string> mSelectedNodes;          // all currently selected nodes
    std::optional<std::set<std::string>> mWantedSelection;   // à appliquer dès que ces nœuds sont dessinés
    int mWantedFor = 0;            // images passées à les attendre
    bool mHovered = false;
    bool mFocused = false;         // le graphe a le clavier
    int mDrawnAt = -10;            // dernière image où le panneau a été dessiné
    std::function<void(const std::string&)> mSelectionCallback;
    CreateNodeFn mCreateNodeFn;
    std::function<void(const std::string&)> mOpenTemplateFn;
    std::function<void(std::function<void()>)> mBetweenFrames;
    std::function<void(const std::string&)> mSaveSceneFn;

    // Cached node rects + mouse canvas pos for hit-test during drag-drop
    struct NodeRect { float x, y, w, h; };
    std::map<std::string, NodeRect> mCachedNodeRects;
public:
    /// Cadre, à l'écran, autour de ces nœuds et de sa barre de titre. Faux si aucun n'est dessiné.
    bool frameAround(const std::vector<std::string>& names, ImVec2& topLeft, ImVec2& bottomRight, float around = 0.0f) const;
private:
    void drawNotes() const;
    void drawFrame(ImVec2 topLeft, ImVec2 bottomRight, float hue, float strength, const std::string& title, const std::string& note) const;
    void drawScenes() const;
    /// Entrées de menu d'une scène, et de la sélection face aux scènes.
    void sceneMenu(const std::string& scene);
    void sceneMenuOfSelection();

    // Cached screen→canvas transform
    ImVec2 mCanvasRef0 = {0, 0};
    ImVec2 mCanvasRef1 = {1, 0};
    ImVec2 screenToCanvasCached(ImVec2 sp) const {
        float sx = mCanvasRef1.x - mCanvasRef0.x; // scale per screen pixel
        return {mCanvasRef0.x + sp.x * sx, mCanvasRef0.y + sp.y * sx};
    }

    // Deferred drop positioning for texture/material nodes (same pattern as mDropNodes)
    std::string mDropAssetNodeName;  // name of the TextureNode/MaterialNode to position
    std::string mDropAssetTarget;    // SceneObjectNode target (for positioning next to it)
    ImVec2 mDropAssetScreenPos = {0, 0};

    // Quick-add popup state
    bool mShowQuickAdd = false;
    ImVec2 mQuickAddPos;           // canvas position for node creation
    char mQuickAddBuf[128] = {};
    int mQuickAddSelection = 0;
    /// Ouvre l'ajout rapide pour créer un nœud à cette place du graphe.
    void openQuickAddAt(ImVec2 place);
    /// Crée un nœud à la place de la recherche rapide, relié au fil lâché s'il y en a un. Annulable.
    void quickAdd(const std::string& type);
    /// Écrit ou retire (texte vide) le commentaire d'un nœud. Annulable.
    void setNodeComment(const std::string& node, const std::string& text);

    // Drag-link auto-create state
    struct PendingDragLink {
        std::string nodeName, portName;
        bool isOutput = false;
        bool active = false;
    };
    PendingDragLink mPendingDragLink;
    ax::NodeEditor::LinkId mContextLinkId;  // for right-click link context menu

    bool mShowSavePresetDialog = false;
    bool mPresetSaveFailed = false;
    char mPresetNameBuf[128] = {};

    ImVec2 mCreateMenuPos;  // screen position where context menu was opened
    std::vector<NodePosition> mPendingPositions;
    std::vector<std::string> mNewNodes;  // nodes added in current syncFromDAG call

    // Deferred drop position (screen coords, converted to canvas in next ned::Begin scope)
    ImVec2 mDropScreenPos = {0, 0};
    std::vector<std::string> mDropNodes;   // nœuds déposés, à placer sous la souris
    int mDropPresetId = 0;                 // preset déposé, dont les nœuds arrivent plus tard
    int mDropWait = 0;                     // images passées à attendre ces nœuds
    void expectDrop(const std::string& nodeName);
    void placeDroppedNodes();

    // Stale IDs from deferred-deleted nodes — cleaned up in ned after Begin()
    std::vector<ax::NodeEditor::NodeId> mStaleNodeIds;
    std::vector<ax::NodeEditor::PinId> mStalePinIds;

    ClipboardData mClipboard;
    int mPastes = 0;        // collages depuis la dernière copie
    static int sCopyCounter;

    // Node comments (v3.2.5 — I-686)
    std::map<std::string, std::string> mNodeComments;
    bool mShowCommentPopup = false;
    std::string mCommentText;
    std::string mCommentTarget;

    // Node groups — struct public for test automation access
    public:
    struct NodeGroup {
        std::string name;
        float hue = 0.5f;
        std::vector<std::string> memberNames;
        int id = ++sLast;       ///< un groupe se retrouve par son numéro : son rang change quand un autre part
        bool typed = false;     ///< nom écrit par l'utilisateur : montré tel quel, jamais traduit
        bool operator==(const NodeGroup&) const = default;
        static inline int sLast = 0;
    };
    /// Titre et note tels qu'on les lit : traduits seulement s'ils viennent d'un contenu livré.
    static std::string shownTitle(const NodeGroup& group);
    std::string shownNote(const std::string& node) const;
    private:
    std::vector<NodeGroup> mNodeGroups;
    std::set<std::string> mTypedNotes;  // nœuds dont l'utilisateur a écrit la note : jamais traduite
    float mHueBefore = 0.0f;            // teinte d'un groupe avant de glisser son curseur
    /// Un nœud n'est que dans un groupe : ceux-ci quittent les autres.
    void leaveGroups(const std::set<std::string>& names, int except);
    /// Fait un geste sur les groupes ou le repli, et le rend annulable s'il a changé quelque chose.
    void changeGroups(const std::string& title, const std::function<void()>& gesture);
    /// Pose ces nœuds à ces places. Annulable.
    void moveNodes(const std::string& title, const std::vector<NodePosition>& places);
    int mGroupMenu = 0;                 // numéro du groupe dont le menu est ouvert ; 0 : aucun
    char mGroupNameBuf[128] = {};       // son nom, dans le champ de ce menu
    void groupMenu(NodeGroup& grp);

    /// Place des nœuds au moment où le bouton de la souris a été enfoncé.
    std::map<std::string, ImVec2> mPressedPositions;
    int mFitViewIn = 3;   // images avant de cadrer le graphe
    bool mShowWanted = false;   // la sélection demandée doit aussi venir sous les yeux

    // Collapsed nodes (v3.2.5 — I-689)
    std::set<std::string> mCollapsedNodes;

    // Minimap cached view rect (captured inside ned::Begin/End scope)
    float mViewRect[4] = {0, 0, 1, 1}; // {minX, minY, maxX, maxY} in canvas coords

    ImVec2 mBookmarks[9] = {};
    float mBookmarkZooms[9] = {};
    float mBookmarkRects[9][4] = {}; // {minX, minY, maxX, maxY}
    bool mBookmarkSet[9] = {};

public:
    // Accessors for test automation (v3.2.5)
    std::vector<NodeGroup>& getNodeGroups() { return mNodeGroups; }
    const std::vector<NodeGroup>& getNodeGroups() const { return mNodeGroups; }
    std::map<std::string, std::string>& getNodeComments() { return mNodeComments; }
    const std::map<std::string, std::string>& getNodeComments() const { return mNodeComments; }
    std::set<std::string>& getCollapsedNodes() { return mCollapsedNodes; }
    const std::set<std::string>& getCollapsedNodes() const { return mCollapsedNodes; }
};

} // namespace bbfx
