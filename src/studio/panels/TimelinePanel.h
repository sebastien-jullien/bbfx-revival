#pragma once
#include "../commands/ChordCommands.h"
#include "../../record/InputRecorder.h"
#include "../../core/AutomationData.h"
#include <imgui.h>
#include <string>
#include <vector>
#include <optional>
#include <set>
#include <map>
#include <memory>

namespace bbfx { class StudioEngine; class PerformanceModePanel; }

namespace bbfx {

/// Timeline panel: beat/bar markers, chord blocks, automation lanes, cue markers, loop region.
class TimelinePanel {
public:
    TimelinePanel() { reset(); }

    /// Nouvelle scène : accords d'office, plus de pistes, de repères ni de sélection.
    void reset();

    void render(StudioEngine* engine);

    bool isPaused() const { return mPaused; }
    void setPaused(bool paused) { mPaused = paused; }
    /// Battement montré par la tête de lecture, et point de l'écran où cliquer pour aller à
    /// un battement (tests).
    float getShownBeat() const { return mPrevBeat; }
    ImVec2 pointAt(float beat) const { return {beatX(beat), mCanvasPos.y + 8.0f}; }
    /// Point de l'écran d'un accord, et d'une valeur sur la piste d'une entrée ; vide si la piste
    /// n'est pas à l'écran (tests).
    std::optional<ImVec2> chordPoint(const std::string& name, float beat) const;
    std::optional<ImVec2> lanePoint(const std::string& node, const std::string& port, float beat, float value) const;
    void togglePause();
    /// Un nœud change de nom : ses pistes, les accords et les actions le suivent.
    void renameNode(const std::string& from, const std::string& to);
    /// Renomme un accord ; ses clichés le suivent. Annulable.
    void renameChord(size_t index, const std::string& name);
    /// Revient au début, en pause.
    void stop();
    /// Une prise qui remplace efface ce qu'elle parcourt ; sinon elle s'ajoute.
    void setRecordReplace(bool on) { mRecordReplace = on; }
    bool isRecording() const { return mRecording; }
    void startRecording();
    void stopRecording();
    InputRecorder* getRecorder() { return mRecorder.get(); }

    const std::vector<bbfx::ChordBlock>& getChordBlocks() const { return mChordBlocks; }
    void setChordBlocks(const std::vector<bbfx::ChordBlock>& blocks) { mChordBlocks = blocks; }
    void setPerformanceModePanel(PerformanceModePanel* p) { mPerfPanel = p; }

    AutomationData& getAutomation() { return mAutomation; }
    const AutomationData& getAutomation() const { return mAutomation; }

    /// Add a lane pre-assigned to a port (called from InspectorPanel "Add to Timeline")
    void addLaneForPort(const std::string& nodeName, const std::string& portName,
                        float minVal, float maxVal);

    /// Record a value change for a port (called from faders/Inspector during REC)
    void recordValue(const std::string& nodeName, const std::string& portName,
                     float value, float currentBeat);

    void  changeBPM(float delta);
    // Gestes sur les repères, la boucle et les images clés, à la tête de lecture.
    void addCue();
    void toggleLoop();
    /// Va au repère précédent (-1) ou suivant (+1).
    void goToCue(int direction);
    /// Ces trois-là rendent false s'il n'y a rien à supprimer, à copier ou à coller.
    bool deleteSelection();
    bool copyKeyframes();
    bool pasteKeyframes();
    void openQuantize() { mOpenQuantize = true; }
    /// Choisit une seule image clé, et sa piste.
    void selectKeyframe(const std::string& node, const std::string& port, int index);
    /// Le panneau avait le clavier à la dernière image.
    bool isFocused() const { return mFocused; }

private:
    void renderTransport(StudioEngine* engine);
    void renderBPMDisplay();
    void renderMarkers(float width, float height);
    void renderChordBlocks(float pixelsPerBeat);
    void renderCueMarkers(float height);
    void renderLoopRegion();
    /// Place d'un battement à l'écran, la même pour les accords, les repères et les pistes.
    float beatX(float beat) const { return mCanvasPos.x + beat * mPixelsPerBeat - mScrollX; }
    float beatAtMouse() const { return (ImGui::GetMousePos().x - mCanvasPos.x + mScrollX) / mPixelsPerBeat; }
    /// Glisse un accord (`left` et `right`) ou un de ses bords avec le dernier élément dessiné.
    void dragChord(size_t index, bool left, bool right);
    void createKeyframeAtMouse(int lane, float top, float bottom);
    void renderAutomationLanes(float pixelsPerBeat, float currentBeat);
    void renderAudioSpectrum();
    void renderQuantize();
    bool mOpenQuantize = false;
    std::vector<Keyframe> mCopiedKeyframes;   // battements comptés depuis le premier copié

    bool  mFocused = false;
    float mBpmEdit = 120.0f;       // saisie en cours ; le tempo est celui de RootTimeNode
    float mPixelsPerBeat = 40.0f;
    float mScrollX = 0.0f;
    bool  mRecording = false;
    bool  mPaused    = false;
    ImVec2 mCanvasPos;
    bool  mRecordReplace = false;  // false = Overdub, true = Replace
    std::unique_ptr<InputRecorder> mRecorder;
    std::string mRecordingFile;

    std::vector<bbfx::ChordBlock> mChordBlocks;
    PerformanceModePanel* mPerfPanel = nullptr;
    int mDraggedBlock = -1;                         // accord en cours de glisser
    float mDragOldStart = 0.0f, mDragOldEnd = 0.0f; // sa place avant le geste

    // Chord editing state
    char mRenameChordBuf[128] = {};
    int mContextChordIdx = -1;

    // Automation data
    AutomationData mAutomation;

    // Automation UI state
    float mLaneScrollY = 0.0f;
    float mLaneZoomY = 1.0f;
    int mSelectedLane = -1;
    std::set<std::pair<int,int>> mSelectedKeyframes;   // piste, rang dans la piste
    const Keyframe* keyframeAt(std::pair<int, int> at) const;
    int mSelectedCue = -1;
    char mRenameCueBuf[128] = {};
    std::vector<ImVec2> mLaneSpans;     // haut et bas du tracé de chaque piste, à l'écran

    // Keyframe drag state
    bool mDraggingKeyframe = false;
    int mDragKfLane = -1, mDragKfIdx = -1;
    float mDragKfOldBeat = 0, mDragKfOldValue = 0;

    // Box select state
    bool mBoxSelecting = false;
    ImVec2 mBoxSelectStart = {0, 0};

    // Tangent drag state
    bool mDraggingTangent = false;
    bool mDragTangentIsOut = true;  // true = out handle, false = in handle
    int mDragTangentLane = -1, mDragTangentKf = -1;
    float mDragTangentOldInB = 0, mDragTangentOldInV = 0;
    float mDragTangentOldOutB = 0, mDragTangentOldOutV = 0;

    // Loop drag state
    bool mDraggingLoop = false;
    float mLoopAnchor = 0.0f;           // bord qui ne bouge pas
    LoopRegion mLoopBefore;

    // Recording state
    std::map<PortRef, Keyframe> mLastRecorded;                       // dernier point écrit par la prise en cours
    std::map<std::string, std::vector<Keyframe>> mLanesBefore;       // pistes telles qu'avant la prise, par identifiant
    static void eraseBetween(AutomationLane& lane, float from, float to);

    // Cue counter
    int mCueCounter = 1;

    // Trigger event state
    float mPrevBeat = 0.0f;

    // Edit keyframe popup state
    bool mShowEditKfPopup = false;
    int mEditKfLane = -1, mEditKfIdx = -1;
    float mEditKfBeat = 0, mEditKfValue = 0;
    int mEditKfMode = 0;

    // LFO popup state
    bool mShowLFOPopup = false;
    int mLFOLane = -1;
    int mLFOWaveform = 0;   // 0=sine, 1=square, 2=triangle, 3=sawtooth
    float mLFOFreq = 4.0f;  // in beats
    float mLFOAmplitude = 1.0f;
    float mLFOOffset = 0.0f;
    float mLFOStartBeat = 0.0f;
    int mLFOCycles = 4;
};

} // namespace bbfx
