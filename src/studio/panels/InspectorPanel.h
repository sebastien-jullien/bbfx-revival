#pragma once
#include <string>
#include <set>
#include <map>
#include <vector>
#include <functional>
#include <sol/forward.hpp>
#include "../commands/EditCommands.h"  // M11 — ParamValueSnapshot

namespace bbfx {

/// Shows the properties of the node selected in the NodeEditorPanel.
/// Provides sliders, dropdowns, inline Lua editor, and rename/delete actions.
class InspectorPanel {
public:
    /// Supprime un nœud, de façon annulable.
    void setDeleteCallback(std::function<void(const std::string&)> fn) { mDeleteFn = std::move(fn); }
    /// Demande un fichier : filtre de la boîte de dialogue, rend un chemin ou rien.
    void setChooseFileCallback(std::function<std::string(const char*)> fn) { mChooseFileFn = std::move(fn); }
    explicit InspectorPanel(sol::state& lua);

    void render();
    void setSelectedNode(const std::string& name) { mSelectedNode = name; }
    void setSelectedNodes(const std::set<std::string>& names) { mSelectedNodes = names; }

    /// Callback for "Add to Timeline" context menu on float params
    using AddToTimelineCb = std::function<void(const std::string& nodeName,
        const std::string& portName, float minVal, float maxVal)>;
    void setAddToTimelineCallback(AddToTimelineCb cb) { mAddToTimelineCb = std::move(cb); }

    /// Callback for recording slider changes to automation
    using RecordValueCb = std::function<void(const std::string& nodeName,
        const std::string& portName, float value, float beat)>;
    void setRecordValueCallback(RecordValueCb cb) { mRecordValueCb = std::move(cb); }
    void setRecordingState(bool rec, float beat) { mIsRecording = rec; mCurrentBeat = beat; }

private:
    void renderParamSpec();
    /// Grille d'un séquenceur, ou boutons d'une scène ; rien pour les autres nœuds.
    void renderOwnControls();
    void renderShot(class ShotNode& shot);
    void renderFloatPorts();
    void renderEnumPorts();
    void renderLuaEditor();
    /// Menu du clic droit sur le dernier élément dessiné : piste de la timeline et commande MIDI.
    void portMenu(const class AnimationNode& node, const std::string& port, float lowest, float highest);
    void renderRenameDelete();

    sol::state& mLua;
    std::string mSelectedNode;
    std::set<std::string> mSelectedNodes;
    /// Champ qui modifie une entrée. Une édition donne une seule commande annulable, à la fin.
    void portField(const std::string& portName, class AnimationPort& port, const std::function<bool(float&)>& field);
    std::string mLuaSource;        // texte en cours d'édition
    std::string mLuaSourceNode;    // nœud auquel il appartient
    bool mLuaModified = false;
    std::string mLuaError;

    struct CoalescingState {
        bool active = false;
        std::string nodeName, portName;
        float oldValue = 0.0f;
    };
    CoalescingState mCoalescing;

    // M11 — édition undoable des params ParamSpec : on capture la valeur en début
    // d'édition (pré-mutation du frame) et on pousse une EditParamCommand à la fin.
    ParamValueSnapshot mParamEditOld;
    bool mParamEditing = false;
    AddToTimelineCb mAddToTimelineCb;
    RecordValueCb mRecordValueCb;
    bool mIsRecording = false;
    float mCurrentBeat = 0.0f;

    // Asset pickers (v3.2.4)
    class TextureThumbnailCache* mThumbCache = nullptr;
    char mPickerSearch[128] = {};
    std::string mPreviewOriginalTexture;
    bool mPreviewActive = false;
    std::string mPreviewCurrentTexture;

    // FX Stack order per SceneObjectNode (v3.2.5)
    std::map<std::string, std::vector<std::string>> mFxStackOrder;
    void syncFxOrder(const std::string& soNode, std::vector<std::string>& fxNodes);

public:
    void setThumbCache(class TextureThumbnailCache* cache) { mThumbCache = cache; }
    auto& getFxStackOrder() { return mFxStackOrder; }
    std::function<void(const std::string&)> mDeleteFn;
    std::function<std::string(const char*)> mChooseFileFn;
    void fileField(const std::string& id, const ParamDef& param, const std::string& tip);
    std::string mTypedFile, mTypedFileId;   // chemin en cours de saisie, et son champ
};

} // namespace bbfx
