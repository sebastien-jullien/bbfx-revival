#pragma once
#include <string>
#include <set>
#include <map>
#include <vector>
#include <functional>
#include <imgui.h>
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
    void setSelectedNode(const std::string& name) { if (name != mSelectedNode) closeEdit(); mSelectedNode = name; }
    void setSelectedNodes(const std::set<std::string>& names) { if (names != mSelectedNodes) closeEdit(); mSelectedNodes = names; }
    /// Termine l'édition en cours : une commande pour ce qui a changé, l'image essayée rendue. À appeler
    /// quand ses champs ne seront plus dessinés.
    void closeEdit();
    /// Un nœud change de nom ou s'en va : ce qui est en cours le suit.
    void renameNode(const std::string& from, const std::string& to);
    void forgetNode(const std::string& name);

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
    std::map<std::string, std::string> mLuaDrafts;      // code écrit, pas encore appliqué, des autres nœuds

    /// Champ en cours d'édition, et sa valeur d'avant. `node` vide : aucun.
    struct Edit {
        ImGuiID item = 0;
        std::string node, name;
        bool setting = false;           ///< un réglage ; sinon une entrée
        ParamValueSnapshot from;        ///< d'un réglage
        float value = 0.0f;             ///< d'une entrée
    };
    Edit mEdit;
    /// Chemin en cours de saisie : le fichier n'est ouvert qu'une fois ce chemin entier.
    struct Typed { std::string node, param, text; };
    Typed mTyped;
    /// Image essayée au survol, dans le choix ouvert d'un réglage. `shown` vide : aucune.
    struct Preview { std::string node, param, original, shown; };
    Preview mPreview;
    void endPreview();
    /// Réglage commun de plusieurs nœuds : leur valeur au début du geste.
    struct Batch { std::string port; std::map<std::string, float> before; };
    Batch mBatch;
    void keepBatch();
    AddToTimelineCb mAddToTimelineCb;
    RecordValueCb mRecordValueCb;
    bool mIsRecording = false;
    float mCurrentBeat = 0.0f;

    // Asset pickers (v3.2.4)
    class TextureThumbnailCache* mThumbCache = nullptr;
    char mPickerSearch[128] = {};

public:
    void setThumbCache(class TextureThumbnailCache* cache) { mThumbCache = cache; }
    std::function<void(const std::string&)> mDeleteFn;
    std::function<std::string(const char*)> mChooseFileFn;
    void fileField(const std::string& id, const ParamDef& param, const std::string& tip);
    void typedText(const std::string& id, const ParamDef& param);
    void giveText(const ParamDef& param, const std::string& text);
};

} // namespace bbfx
