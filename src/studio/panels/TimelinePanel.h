#pragma once
#include "ScoreTrack.h"
#include "../commands/ChordCommands.h"
#include "../../core/AutomationData.h"
#include "../../core/Transport.h"
#include <imgui.h>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
#include <optional>
#include <set>
#include <map>
#include <memory>

namespace bbfx { class PerformanceModePanel; class Takes; class TakesMenu; }

namespace bbfx {

/// Timeline panel: beat/bar markers, chord blocks, automation lanes, cue markers, loop region.
class TimelinePanel {
public:
    TimelinePanel() {
        mScoreTrack.onLoop = [this](double from, double to) { loopOver(from, to); };
        ScoreTrack::onRename = [this](const std::string& from, const std::string& to) { renameSection(from, to); };
        reset();
    }

    /// Nouvelle scène : accords d'office, plus de pistes, de repères ni de sélection.
    void reset();

    void render();

    bool isPaused() const { return Transport::instance().isPaused(); }
    void setPaused(bool paused) { Transport::instance().setPaused(paused); }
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
    /// Une section a changé de nom : pads, macros et actions de la timeline la suivent.
    void renameSection(const std::string& from, const std::string& to);
    /// Renomme un accord ; ses clichés le suivent. Annulable.
    void renameChord(size_t index, const std::string& name);
    /// Revient au début, en pause.
    void stop();
    /// Une prise qui remplace efface ce qu'elle parcourt ; sinon elle s'ajoute.
    void setRecordReplace(bool on) { mRecordReplace = on; }
    bool isRecording() const { return mRecording; }
    void setTakes(Takes* takes, TakesMenu* menu) { mTakes = takes; mTakesMenu = menu; }
    /// Remplace les pistes et les actions. Annulable.
    void setTracks(const std::string& title, std::vector<AutomationLane> lanes, std::vector<TriggerEvent> events);
    void startRecording();
    void stopRecording();
    /// Un geste sur les pistes. Pendant une prise, ce qu'elle a noté jusque-là devient d'abord une commande : l'historique
    /// garde l'ordre des gestes, et chacun s'annule seul. `sameRanks` : les images clés choisies gardent leur rang.
    void edit(std::unique_ptr<Command> command, bool sameRanks = false);
    /// Dernière commande que l'on ne peut pas annuler sans arrêter d'abord la prise en cours.
    std::uint64_t commandBefore() const { return mCommandBefore; }
    /// Termine le glisser en cours d'une image clé ou d'une poignée de Bézier.
    void endDrag();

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
    /// Boucle sur cette partie, en battements. Annulable.
    void loopOver(double from, double to);
    ScoreTrack& getScoreTrack() { return mScoreTrack; }
    /// Montre la timeline à partir de ce battement, à cette échelle.
    void setView(float beat, float pixelsPerBeat) { mPixelsPerBeat = pixelsPerBeat; mScrollX = beat * pixelsPerBeat; }
    /// Vrai si ce battement est dans la partie montrée, à cette largeur.
    bool showsBeat(double beat, float width) const { const double x = beat * mPixelsPerBeat - mScrollX; return x >= 0.0 && x < width; }
    /// Ouvre ou ferme la fenêtre du morceau.
    std::function<void()> onMusicWindow;
    void setLoopActive(bool on) { if (mAutomation.loopRegion.active != on) toggleLoop(); }
    /// Va au repère précédent (-1) ou suivant (+1).
    void goToCue(int direction);
    /// Ces trois-là rendent false s'il n'y a rien à supprimer, à copier ou à coller.
    bool deleteSelection();
    bool copyKeyframes();
    bool pasteKeyframes();
    void openQuantize() { mOpenQuantize = true; }
    /// Cale les images clés choisies, à défaut toutes celles de la piste choisie, sur cette grille en battements.
    void quantize(float grid);
    /// Une onde à écrire dans une piste.
    struct Wave {
        int lane = -1;
        int shape = 0;                          // sinus, carré, triangle, dent de scie
        float start = 0.0f, beats = 4.0f;       // premier temps, durée d'un cycle
        float amplitude = 1.0f, offset = 0.0f;
        int cycles = 4;
    };
    void generate(const Wave& wave);
    /// Choisit une seule image clé, et sa piste.
    void selectKeyframe(const std::string& node, const std::string& port, int index, int last);
    /// Le panneau avait le clavier à la dernière image.
    bool isFocused() const { return mFocused; }

private:
    void renderTransport();
    void renderBPMDisplay();
    void renderMarkers(float width, float height);
    void renderChordBlocks();
    void renderCueMarkers(float height);
    void renderLoopRegion();
    /// Place d'un battement à l'écran, la même pour les accords, les repères et les pistes.
    float beatX(float beat) const { return mCanvasPos.x + beat * mPixelsPerBeat - mScrollX; }
    float lastBeat() const;
    float beatAtMouse() const { return (ImGui::GetMousePos().x - mCanvasPos.x + mScrollX) / mPixelsPerBeat; }
    /// Range dans l'historique ce que le menu d'un accord vient de changer : couleur, durée, instantané.
    void keepChordSettings();
    /// Glisse un accord (`left` et `right`) ou un de ses bords avec le dernier élément dessiné.
    void dragChord(size_t index, bool left, bool right);
    void createKeyframeAtMouse(int lane, float top, float bottom);
    void renderAutomationLanes(float pixelsPerBeat, float currentBeat);
    void renderAudioSpectrum();
    void renderQuantize();
    /// Remplace d'un seul geste, annulable, les images clés de ces pistes. Rend faux s'il n'y a rien à changer.
    bool replaceKeyframes(const std::string& title, std::map<int, std::vector<Keyframe>> after);
    bool mOpenQuantize = false;
    struct Copied { int lane; Keyframe keyframe; };     // piste comptée depuis la première copiée, battement depuis le premier
    std::vector<Copied> mCopiedKeyframes;

    bool  mFocused = false;
    float mBpmEdit = 120.0f;       // saisie en cours ; le tempo est celui de RootTimeNode
    float mPixelsPerBeat = 40.0f;
    float mScrollX = 0.0f;
    bool  mRecording = false;
    ImVec2 mCanvasPos;
    float mChordTop = 0.0f;        // haut des accords, sous la règle, le morceau et les sections
    ScoreTrack mScoreTrack;
    bool  mRecordReplace = false;  // false = Overdub, true = Replace
    Takes* mTakes = nullptr;
    TakesMenu* mTakesMenu = nullptr;

    std::vector<bbfx::ChordBlock> mChordBlocks;
    PerformanceModePanel* mPerfPanel = nullptr;
    int mDraggedBlock = -1;                         // accord en cours de glisser
    float mDragOldStart = 0.0f, mDragOldEnd = 0.0f; // sa place avant le geste

    // Chord editing state
    char mRenameChordBuf[128] = {};
    int mContextChordIdx = -1;                      // accord dont le menu est ouvert
    ChordBlock mChordBefore{};                      // ses réglages à la dernière commande
    CommandManager::Revision mChordSeen;

    // Automation data
    AutomationData mAutomation;

    // Automation UI state
    float mLaneScrollY = 0.0f;
    float mLaneZoomY = 1.0f;
    int mSelectedLane = -1;
    std::set<std::pair<int,int>> mSelectedKeyframes;   // piste, rang dans la piste
    const Keyframe* keyframeAt(std::pair<int, int> at) const;
    int mSelectedCue = -1;
    /// Les rangs choisis ne valent plus quand les pistes ou les repères ont changé par un autre chemin.
    void followEdits();
    unsigned mSeenEdits = 0;
    std::string mSeenLane;              // identifiant de la piste choisie
    char mRenameCueBuf[128] = {};
    std::vector<ImVec2> mLaneSpans;     // haut et bas du tracé de chaque piste, à l'écran

    // Keyframe drag state
    bool mDraggingKeyframe = false;
    int mDragKfLane = -1, mDragKfIdx = -1, mDragKfFrom = -1;    // son rang du moment, et celui d'avant le geste
    float mDragKfOldBeat = 0, mDragKfOldValue = 0;
    std::vector<Keyframe> mDragBefore;                          // la piste avant le geste

    // Box select state
    bool mBoxSelecting = false;
    ImVec2 mBoxSelectStart = {0, 0};

    // Tangent drag state
    bool mDraggingTangent = false;
    bool mDragTangentIsOut = true;  // true = out handle, false = in handle
    int mDragTangentLane = -1, mDragTangentKf = -1;
    float mDragTangentOldInV = 0, mDragTangentOldOutV = 0;

    // Loop drag state
    bool mDraggingLoop = false;
    float mLoopAnchor = 0.0f;           // bord qui ne bouge pas
    LoopRegion mLoopBefore;

    // Recording state
    std::map<std::string, Keyframe> mLastRecorded;          // dernier point écrit par la prise, par identifiant de piste
    std::map<std::string, AutomationLane> mLanesBefore;     // pistes telles qu'avant ce qu'elle note, par identifiant
    std::uint64_t mCommandBefore = 0;
    /// Ce que la prise note à partir d'ici formera une commande, écrite par `keepNotes`.
    void startNotes();
    void keepNotes();
    static void eraseBetween(AutomationLane& lane, float from, float to);
    void eraseSince(AutomationLane& lane, float from, float to) const;

    // Trigger event state
    float mPrevBeat = 0.0f;

    // Edit keyframe popup state
    bool mShowEditKfPopup = false;
    int mEditKfLane = -1, mEditKfIdx = -1;
    float mEditKfBeat = 0, mEditKfValue = 0;
    int mEditKfMode = 0;

    // LFO popup state
    bool mShowLFOPopup = false;
    Wave mWave;
};

} // namespace bbfx
