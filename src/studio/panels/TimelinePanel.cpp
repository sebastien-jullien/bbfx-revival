#include "TimelinePanel.h"
#include "../assistant/Pointer.h"
#include "PanelText.h"
#include "../ShownNames.h"
#include "../../core/Language.h"
#include "../../audio/Music.h"
#include "PerformanceModePanel.h"
#include "../StudioEngine.h"
#include "../../core/PrimitiveNodes.h"
#include "../../core/Animator.h"
#include "../../core/UserPaths.h"
#include "../ToastSystem.h"
#include "../../audio/AudioAnalyzer.h"
#include "../../audio/BeatDetector.h"
#include "../../midi/MidiClock.h"
#include "../Takes.h"
#include "TakesMenu.h"
#include "../../timing/TempoManager.h"
#include "../commands/CommandManager.h"
#include "../commands/ChordCommands.h"
#include "../commands/AutomationCommands.h"

#include <imgui.h>
#include <cmath>
#include <algorithm>
#include <iostream>
#include <cstring>
#include <tuple>
#include <utility>

namespace bbfx {

/// Où en est la lecture, que le panneau soit ouvert ou non.
static float beatNow() {
    const auto* time = RootTimeNode::instance();
    return time ? time->getBeat() : 0.0f;
}

/// Premier nom libre dans cette liste, à partir de ce numéro.
template <class List, class Name> static std::string freeName(const List& taken, std::size_t number, Name name) {
    while (std::ranges::any_of(taken, [&](const auto& one) { return one.name == name(number); })) ++number;
    return name(number);
}

void TimelinePanel::reset() {
    if (mRecording) stopRecording();
    setPaused(false);
    mChordBlocks = {{"Intro", 0.0f, 4.0f, 0.5f}, {"Verse", 4.0f, 12.0f, 0.6f}, {"Chorus", 12.0f, 20.0f, 0.0f},
                    {"Bridge", 20.0f, 24.0f, 0.8f}, {"Drop", 24.0f, 32.0f, 0.3f}};
    mScoreTrack.reset();
    mAutomation = {};   // vidée sur place : le moteur d'automation la désigne
    mScrollX = mLaneScrollY = 0.0f;
    mSelectedLane = mSelectedCue = mContextChordIdx = mDraggedBlock = -1;
    mSelectedKeyframes.clear();
    mDraggingKeyframe = mBoxSelecting = mDraggingTangent = false;
    mDraggingLoop = false;
    mShowEditKfPopup = mShowLFOPopup = false;
    mEditKfLane = mEditKfIdx = mWave.lane = -1;
    mSeenEdits = 0;
    mSeenLane.clear();
}

void TimelinePanel::followEdits() {
    if (mSeenEdits == mAutomation.edits) return;
    mSeenEdits = mAutomation.edits;
    const auto lane = std::ranges::find(mAutomation.lanes, mSeenLane, &AutomationLane::id);
    mSelectedLane = lane == mAutomation.lanes.end() ? -1 : static_cast<int>(lane - mAutomation.lanes.begin());
    mSelectedKeyframes.clear();
    mSelectedCue = -1;
    mDraggingKeyframe = mDraggingTangent = mBoxSelecting = false;
    mEditKfLane = mEditKfIdx = mWave.lane = -1;
}

void TimelinePanel::edit(std::unique_ptr<Command> command, bool sameRanks) {
    if (mRecording) keepNotes();
    const bool alone = mSeenEdits == mAutomation.edits;
    CommandManager::instance().execute(std::move(command));
    if (mRecording) startNotes();
    if (sameRanks && alone) mSeenEdits = mAutomation.edits;
}

void TimelinePanel::stop() {
    setPaused(true);
    Transport::instance().rewind();
}

void TimelinePanel::renameNode(const std::string& from, const std::string& to) {
    // Une prise en cours suit ses pistes.
    const auto follow = [](auto& kept, const std::string& before, const std::string& now) {
        if (auto entry = kept.extract(before)) {
            entry.key() = now;
            kept.insert(std::move(entry));
        }
    };
    for (auto& lane : mAutomation.lanes) {
        if (lane.nodeName != from) continue;
        if (lane.id == from + "." + lane.portName) {
            const std::string before = std::exchange(lane.id, to + "." + lane.portName);
            follow(mLanesBefore, before, lane.id);
            follow(mLastRecorded, before, lane.id);
            if (mSeenLane == before) mSeenLane = lane.id;
        }
        lane.nodeName = to;
        if (lane.displayName.starts_with(from)) lane.displayName.replace(0, from.size(), to);
    }
    for (auto& chord : mChordBlocks) bbfx::renameNode(chord.snapshot, from, to);
    for (auto& event : mAutomation.triggerEvents)
        renameNodeInAction(event.action, from, to);
}

void TimelinePanel::renameSection(const std::string& from, const std::string& to) {
    if (mPerfPanel) mPerfPanel->renameSection(from, to);
    for (auto& event : mAutomation.triggerEvents)
        if (event.action == "section:" + from) event.action = "section:" + to;
}

void TimelinePanel::renameChord(size_t index, const std::string& name) {
    const std::string old = mChordBlocks.at(index).name;
    if (name == old) return;
    // Un accord se retrouve par son nom partout : pads, clichés, actions de la timeline.
    if (std::ranges::any_of(mChordBlocks, [&](const ChordBlock& c) { return c.name == name; })) {
        ToastSystem::instance().toast(trWith("This name is already used: {}", Language::instance().partName(name)), ToastSeverity::Warning, 4.0f);
        return;
    }
    auto compound = std::make_unique<CompoundCommand>(trWith("Rename chord '{}' -> '{}'", old, name));
    compound->add(std::make_unique<RenameChordCommand>(mChordBlocks, index, name));
    // Deux accords d'un ancien projet peuvent porter le même nom : les clichés restent à celui qui le garde.
    const bool shared = std::count_if(mChordBlocks.begin(), mChordBlocks.end(),
                                      [&](const ChordBlock& c) { return c.name == old; }) > 1;
    if (mPerfPanel && !shared)
        compound->add(std::make_unique<LambdaCommand>(tr("Chord snapshots"),
            [panel = mPerfPanel, old, name]() { panel->renameChord(old, name); },
            [panel = mPerfPanel, old, name]() { panel->renameChord(name, old); }));
    CommandManager::instance().execute(std::move(compound));
}

void TimelinePanel::togglePause() {
    setPaused(!isPaused());
}

// Colonne des noms, à gauche des accords comme des pistes : un battement est partout à la même place.
/// Colonne des noms, à gauche : plus large quand le texte est agrandi.
static float headerWidth() { return std::max(100.0f, std::floor(7.1f * ImGui::GetFontSize())); }
static constexpr float kRulerHeight = 20.0f, kChordHeight = 35.0f;

void TimelinePanel::render() {
    ImGui::Begin(trLabel("Timeline"), nullptr, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::SetScrollX(0.0f);   // seul le temps défile (mScrollX) : une section plus large que le panneau ne le fait pas glisser
    mFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
    followEdits();

    renderTransport();
    sameLineIfFits(24.0f);

    // "+" button to add chord block
    if (ImGui::Button("+##addchord", {24, 0})) {
        float lastEnd = 0.0f;
        for (auto& cb : mChordBlocks) {
            if (cb.endBeat > lastEnd) lastEnd = cb.endBeat;
        }
        ChordBlock newBlock;
        newBlock.name = freeName(mChordBlocks, mChordBlocks.size() + 1, [](std::size_t n) { return trWith("Chord {}", n); });
        newBlock.startBeat = lastEnd;
        newBlock.endBeat = lastEnd + 4.0f;
        newBlock.hue = std::fmod(mChordBlocks.size() * 0.15f, 1.0f);
        CommandManager::instance().execute(
            std::make_unique<AddChordCommand>(mChordBlocks, newBlock));
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Add chord block"));

    renderBPMDisplay();
    renderAudioSpectrum();

    ImGui::Separator();

    const float currentBeat = RootTimeNode::instance() ? RootTimeNode::instance()->getBeat() : 0.0f;

    // Règle et accords, à hauteur fixe : le reste du panneau est aux pistes.
    const ImVec2 corner = ImGui::GetCursorScreenPos();
    const ImVec2 canvasSize{std::max(ImGui::GetContentRegionAvail().x - headerWidth(), 40.0f), kRulerHeight + mScoreTrack.height() + kChordHeight + 5.0f};
    const ImVec2 canvasPos = mCanvasPos = {corner.x + headerWidth(), corner.y};
    mChordTop = canvasPos.y + kRulerHeight + mScoreTrack.height();
    ImDrawList* draw = ImGui::GetWindowDrawList();

    ImGui::SetCursorScreenPos({corner.x + 2.0f, corner.y + 2.0f});
    if (ImGui::SmallButton(trLabel("+Lane"))) {
        AutomationLane newLane;
        // Une prise range ses points par identifiant : chaque piste a le sien.
        const auto taken = [&](const AutomationLane& lane) { return lane.id == newLane.id; };
        for (std::size_t n = mAutomation.lanes.size(); newLane.id.empty() || std::ranges::any_of(mAutomation.lanes, taken); ++n)
            newLane.id = "lane_" + std::to_string(n);
        newLane.displayName = tr("Unassigned");
        newLane.hue = std::fmod(mAutomation.lanes.size() * 0.125f, 1.0f);
        edit(std::make_unique<AddLaneCommand>(&mAutomation, newLane), true);
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Add automation lane"));
    draw->AddText({corner.x + 4.0f, mChordTop + 10.0f}, IM_COL32(150, 150, 150, 220), tr("Chords"));
    mScoreTrack.render({{canvasPos.x, canvasPos.y + kRulerHeight}, canvasSize.x, headerWidth(), mPixelsPerBeat, mScrollX});

    ImGui::PushClipRect(canvasPos, {canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y}, true);
    renderMarkers(canvasSize.x, canvasSize.y);
    renderChordBlocks();
    renderCueMarkers(canvasSize.y);
    renderLoopRegion();
    draw->AddLine({beatX(currentBeat), canvasPos.y}, {beatX(currentBeat), canvasPos.y + canvasSize.y}, IM_COL32(0, 255, 255, 220), 2.0f);
    ImGui::PopClipRect();

    // Le fond vient en dernier : les accords, les repères et la boucle répondent avant lui.
    ImGui::SetCursorScreenPos(canvasPos);
    ImGui::InvisibleButton("##timeline_canvas", canvasSize);

    // La molette change l'échelle autour de la souris, même au-dessus d'une section. Au plus loin, tout le spectacle tient.
    if (const float wheel = ImGui::GetIO().MouseWheel; wheel != 0.0f && ImGui::IsWindowHovered()
        && ImGui::IsMouseHoveringRect(canvasPos, {canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y})) {
        const float under = beatAtMouse(), farthest = std::clamp((canvasSize.x - headerWidth()) * 0.98f / std::max(lastBeat(), 1.0f), 0.02f, 10.0f);
        mPixelsPerBeat = std::clamp(mPixelsPerBeat * (1.0f + wheel * 0.1f), farthest, 200.0f);
        mScrollX = std::max(0.0f, under * mPixelsPerBeat - (ImGui::GetMousePos().x - mCanvasPos.x));
    }

    // Scroll: middle mouse drag or Ctrl+left drag
    if (ImGui::IsItemHovered() && ImGui::IsMouseDragging(ImGuiMouseButton_Middle)) {
        mScrollX = std::max(0.0f, mScrollX - ImGui::GetMouseDragDelta(ImGuiMouseButton_Middle).x);
        ImGui::ResetMouseDragDelta(ImGuiMouseButton_Middle);
    } else if (ImGui::IsItemActive() && ImGui::GetIO().KeyCtrl && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
        mScrollX = std::max(0.0f, mScrollX - ImGui::GetMouseDragDelta(ImGuiMouseButton_Left).x);
        ImGui::ResetMouseDragDelta(ImGuiMouseButton_Left);
    }

    const bool pressed = ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left);
    if (pressed && !ImGui::GetIO().KeyCtrl && !ImGui::GetIO().KeyShift && beatAtMouse() >= 0.0f) {
        mSelectedCue = -1;
        Transport::instance().cancelJump();
        if (auto* time = RootTimeNode::instance()) time->seekToBeat(beatAtMouse());
    }

    // Maj + glisser : nouvelle boucle. Un bord de la boucle se glisse aussi (renderLoopRegion).
    if (pressed && ImGui::GetIO().KeyShift) {
        mDraggingLoop = true;
        mLoopBefore = mAutomation.loopRegion;
        mLoopAnchor = std::max(0.0f, std::round(beatAtMouse()));
    }
    if (mDraggingLoop) {
        const float beat = std::max(0.0f, std::round(beatAtMouse()));
        LoopRegion region = mLoopBefore;
        region.startBeat = std::min(mLoopAnchor, beat);
        region.endBeat = std::max(mLoopAnchor, beat);
        region.active = region.endBeat > region.startBeat;
        mAutomation.loopRegion = region.active ? region : mLoopBefore;
        if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
            mDraggingLoop = false;
            mAutomation.loopRegion = mLoopBefore;
            const bool same = region.startBeat == mLoopBefore.startBeat && region.endBeat == mLoopBefore.endBeat && mLoopBefore.active;
            if (region.active && !same) CommandManager::instance().execute(std::make_unique<SetLoopRegionCommand>(&mAutomation, region));
        }
    }

    // Right-click context menu on chord blocks
    if (!ImGui::IsAnyItemActive()) {
        keepChordSettings();
        if (!ImGui::IsPopupOpen("ChordContextMenu")) mContextChordIdx = -1;
    }
    if (ImGui::BeginPopup("ChordContextMenu")) {
        if (mContextChordIdx >= 0 && mContextChordIdx < static_cast<int>(mChordBlocks.size())) {
            auto& cb = mChordBlocks[mContextChordIdx];

            ImGui::Text(tr("Chord: %s"), Language::instance().partName(cb.name).c_str());
            ImGui::Separator();

            // Rename
            ImGui::SetNextItemWidth(120.0f);
            if (ImGui::InputText("##renameChord", mRenameChordBuf, sizeof(mRenameChordBuf),
                    ImGuiInputTextFlags_EnterReturnsTrue)) {
                std::string newName = Language::instance().partCalled(mRenameChordBuf);
                if (!newName.empty()) {
                    renameChord(static_cast<size_t>(mContextChordIdx), newName);
                }
                ImGui::CloseCurrentPopup();
            }

            // Color picker (hue)
            float hue = cb.hue;
            float rgb[3];
            ImGui::ColorConvertHSVtoRGB(hue, 0.7f, 0.8f, rgb[0], rgb[1], rgb[2]);
            if (ImGui::ColorEdit3(trLabel("Color"), rgb, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_PickerHueWheel)) {
                float h, s, v;
                ImGui::ColorConvertRGBtoHSV(rgb[0], rgb[1], rgb[2], h, s, v);
                if (s > 0.05f) cb.hue = h;      // un gris n'a pas de teinte : l'accord garde la sienne
            }

            ImGui::Separator();

            // Chord snapshot
            PortValues now;         // l'instantané garde les valeurs des pistes : sans piste, il serait vide
            for (const auto& lane : mAutomation.lanes) {
                const PortRef ref{lane.nodeName, lane.portName};
                if (const auto* port = lane.muted ? nullptr : findInput(ref)) now[ref] = port->getValue();
            }
            if (ImGui::MenuItem(trLabel("Store Snapshot"), nullptr, false, !now.empty())) cb.snapshot = now;
            if (!cb.snapshot.empty() && ImGui::MenuItem(trLabel("Recall Snapshot"))) applyValues(cb.snapshot);
            ImGui::SetNextItemWidth(wideEnough(tr("%.1f beats"), 0.0f) + 2.0f * (ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x));
            ImGui::InputFloat(trLabel("Transition"), &cb.transitionBeats, 0.5f, 1.0f, tr("%.1f beats"));
            if (cb.transitionBeats < 0.0f) cb.transitionBeats = 0.0f;

            ImGui::Separator();
            if (ImGui::MenuItem(trLabel("Delete"))) {
                keepChordSettings();
                CommandManager::instance().execute(
                    std::make_unique<DeleteChordCommand>(
                        mChordBlocks, static_cast<size_t>(mContextChordIdx)));
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::EndPopup();
    }

    if (ImGui::BeginPopup("CueContextMenu")) {
        if (mSelectedCue >= 0 && mSelectedCue < static_cast<int>(mAutomation.cueMarkers.size())) {
            ImGui::SetNextItemWidth(120.0f);
            if (ImGui::InputText("##renameCue", mRenameCueBuf, sizeof(mRenameCueBuf), ImGuiInputTextFlags_EnterReturnsTrue)) {
                if (mRenameCueBuf[0])
                    CommandManager::instance().execute(std::make_unique<RenameCueMarkerCommand>(&mAutomation, mSelectedCue, mRenameCueBuf));
                ImGui::CloseCurrentPopup();
            }
            if (ImGui::MenuItem(trLabel("Delete"))) {
                CommandManager::instance().execute(std::make_unique<DeleteCueMarkerCommand>(&mAutomation, mSelectedCue));
                mSelectedCue = -1;
            }
        }
        ImGui::EndPopup();
    }

    renderQuantize();
    ImGui::SetCursorScreenPos({corner.x, corner.y + canvasSize.y + 2.0f});
    renderAutomationLanes(mPixelsPerBeat, currentBeat);

    // Track previous beat for trigger events
    mPrevBeat = currentBeat;

    ImGui::End();
}

void TimelinePanel::renderTransport() {
    // Play/Pause
    if (ImGui::Button(isPaused() ? ">" : "||", {32, 0})) {
        togglePause();
    }
    ImGui::SameLine();
    // Stop
    if (ImGui::Button("[]", {32, 0})) {
        stop();
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Stop: back to the start"));
    ImGui::SameLine();
    // Record — save state BEFORE the button can toggle it
    bool wasRecording = mRecording;
    if (wasRecording) {
        ImGui::PushStyleColor(ImGuiCol_Button, {0.8f, 0.0f, 0.0f, 1.0f});
    }
    if (wideButton(trLabel("REC"), 40.0f)) {
        if (mRecording) {
            stopRecording();
        } else {
            startRecording();
        }
    }
    if (wasRecording) {
        ImGui::PopStyleColor();
    }
    if (mRecording) {
        ImGui::SameLine();
        ImGui::TextColored({1.0f, 0.0f, 0.0f, 1.0f}, tr("REC"));
        ImGui::SameLine();
        if (ImGui::SmallButton(mRecordReplace ? trLabel("RPL") : trLabel("OVR"))) {
            mRecordReplace = !mRecordReplace;
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(mRecordReplace ? tr("Replace: a command you move erases what its lane already holds, as far as you play")
                                                                : tr("Overdub: the take is added to what the lanes already hold"));
    }

    if (mTakesMenu && !mRecording) {
        sameLineIfFits(trLabel("Takes"));
        mTakesMenu->render();
    }

    sameLineIfFits(trLabel("Music"));
    if (ImGui::Button(trLabel("Music")) && onMusicWindow) onMusicWindow();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Track of the project: choose it, check its tempo, make the sections of the show"));

    // Loop indicator
    if (mAutomation.loopRegion.active) {
        sameLineIfFits(tr("LOOP"));
        ImGui::TextColored({0.0f, 0.8f, 0.0f, 1.0f}, tr("LOOP"));
    }

    // Lane count
    if (!mAutomation.lanes.empty()) {
        int totalKf = 0;
        for (auto& l : mAutomation.lanes) totalKf += static_cast<int>(l.keyframes.size());
        const std::string count = trCounted(static_cast<long long>(mAutomation.lanes.size()), "%d lane", "%d lanes") + ", " + trCounted(totalKf, "%d keyframe", "%d keyframes");
        sameLineIfFits(count.c_str());
        ImGui::TextDisabled("%s", count.c_str());
    }
}

static constexpr float kMinTempo = 20.0f, kMaxTempo = 1200.0f;

static void setTempo(RootTimeNode& time, float bpm) {
    const auto& music = Music::instance();
    bpm = std::clamp(bpm, kMinTempo, music.isReady() ? 400.0f : kMaxTempo);     // au-delà, la grille d'un morceau le refuse
    if (Transport::instance().isFollowing() || bpm == time.getBPM()) return;
    if (!music.isReady()) {
        time.setBPM(bpm);
        CommandManager::instance().touch();
        return;
    }
    // Avec un morceau, le tempo est le sien : le changer corrige sa grille. Des appuis répétés font un seul geste.
    static double last = -1.0;
    static unsigned gesture = 0;
    if (const double now = ImGui::GetTime(); now - std::exchange(last, now) > 1.5) ++gesture;
    const CommandManager::Grouping together("tempo " + std::to_string(gesture), tr("Tempo"));
    CommandManager::instance().execute(std::make_unique<LambdaCommand>(tr("Tempo"),
        [bpm, first = music.getMap().firstBeat] { Music::instance().setGrid(bpm, first); }, [before = music.getGrid()] { Music::instance().putGrid(before); }));
    time.setBPM(bpm);
}

void TimelinePanel::renderBPMDisplay() {
    auto* time = RootTimeNode::instance();
    if (!time) return;
    // Qui bat la mesure : ce projet, un appareil MIDI, ou le BBFx qui mène le spectacle.
    auto& tempo = TempoManager::instance();
    const bool midi = tempo.getSource() == TempoManager::Source::MIDI_CLOCK, follows = Transport::instance().isFollowing();
    const float clock = std::max(wideEnough(tr("MIDI clock"), 76.0f), wideEnough(tr("Own tempo"), 0.0f)) + ImGui::GetFrameHeight();
    const float field = wideEnough("400.0", 0.0f) + 2.0f * (ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x);
    const float waiting = midi && !follows ? wideEnough(tr("waiting"), 0.0f) : 0.0f;
    ImGui::SameLine(0, 20);
    if (ImGui::GetContentRegionAvail().x < clock + waiting + field + wideEnough(trLabel("BPM"), 0.0f) + ImGui::GetStyle().ItemSpacing.x) ImGui::NewLine();
    ImGui::SetNextItemWidth(clock);
    assistant::nameItem("##clock", {"Own tempo", "MIDI clock"});
    if (ImGui::BeginCombo("##clock", midi ? tr("MIDI clock") : tr("Own tempo"))) {
        if (ImGui::Selectable(trLabel("Own tempo"), !midi)) tempo.setSource(TempoManager::Source::MANUAL);
        if (ImGui::Selectable(trLabel("MIDI clock"), midi)) tempo.setSource(TempoManager::Source::MIDI_CLOCK);
        ImGui::EndCombo();
    }
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip(midi && !MidiClock::instance().isHeard() ? tr("No clock received yet: start it on the device or the software that sends it")
                                                                  : tr("MIDI clock: tempo, start and stop come from another device or software"));
    ImGui::SameLine();
    if (midi && !follows) {
        ImGui::TextColored({1.0f, 0.55f, 0.35f, 1.0f}, tr("waiting"));
        ImGui::SameLine();
    }
    ImGui::BeginDisabled(follows);
    ImGui::SetNextItemWidth(field);
    const bool changed = ImGui::InputFloat(trLabel("BPM"), &mBpmEdit, 1.0f, 5.0f, "%.1f");
    ImGui::EndDisabled();
    // Un tempo tapé s'applique à la validation, les boutons + et - tout de suite.
    if (ImGui::IsItemDeactivatedAfterEdit() || (changed && !ImGui::GetIO().WantTextInput))
        setTempo(*time, mBpmEdit);
    if (!ImGui::IsItemActive()) mBpmEdit = time->getBPM();
}

void TimelinePanel::changeBPM(float delta) {
    if (auto* time = RootTimeNode::instance())
        setTempo(*time, time->getBPM() + delta);
}

/// Fin du spectacle : la partition, le morceau ou les pistes, au plus loin des trois.
float TimelinePanel::lastBeat() const {
    double last = 0.0;
    if (const auto& sections = Score::instance().sections; !sections.empty()) last = sections.back().start() + sections.back().length();
    if (const auto& music = Music::instance(); music.isReady()) last = std::max(last, music.getMap().duration * music.getMap().bpm / 60.0);
    for (const auto& lane : mAutomation.lanes)
        if (!lane.keyframes.empty()) last = std::max(last, static_cast<double>(lane.keyframes.back().beat));
    return static_cast<float>(last);
}

void TimelinePanel::renderMarkers(float width, float height) {
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const float top = mCanvasPos.y;
    const int first = static_cast<int>(mScrollX / mPixelsPerBeat);
    const int last = first + static_cast<int>(width / mPixelsPerBeat) + 2;
    // Dézoomée, la règle espace ses numéros au lieu de les superposer.
    char label[32];
    snprintf(label, sizeof(label), tr("Bar %d"), last / 4 + 1);
    const float widest = ImGui::CalcTextSize(label).x + 10.0f;
    int labelled = 1;
    while (static_cast<float>(labelled * 4) * mPixelsPerBeat < widest) labelled *= 2;
    const int step = mPixelsPerBeat < 1.0f ? 4 * labelled : 1;      // tout un long spectacle : seulement les mesures numérotées
    for (int b = first - first % step; b <= last; b += step) {
        const float x = beatX(static_cast<float>(b));
        const bool isBar = b % 4 == 0;
        if (!isBar && mPixelsPerBeat < 6.0f) continue;
        draw->AddLine({x, top}, {x, top + height}, isBar ? IM_COL32(180, 180, 180, 180) : IM_COL32(100, 100, 100, 120), isBar ? 1.5f : 1.0f);
        if (isBar && (b / 4) % labelled == 0) {
            snprintf(label, sizeof(label), tr("Bar %d"), b / 4 + 1);
            draw->AddText({x + 3, top + 2}, IM_COL32(180, 180, 180, 200), label);
        }
    }
}

std::optional<ImVec2> TimelinePanel::chordPoint(const std::string& name, float beat) const {
    for (const auto& chord : mChordBlocks)
        if (chord.name == name) return ImVec2{beatX(beat), mChordTop + kChordHeight / 2};
    return std::nullopt;
}

std::optional<ImVec2> TimelinePanel::lanePoint(const std::string& node, const std::string& port, float beat, float value) const {
    for (std::size_t i = 0; i < std::min(mAutomation.lanes.size(), mLaneSpans.size()); ++i) {
        const auto& lane = mAutomation.lanes[i];
        const auto [top, bottom] = mLaneSpans[i];
        if (lane.nodeName != node || lane.portName != port || bottom <= top) continue;
        const float range = lane.maxVal > lane.minVal ? lane.maxVal - lane.minVal : 1.0f;
        return ImVec2{beatX(beat), bottom - (value - lane.minVal) / range * (bottom - top)};
    }
    return std::nullopt;
}

void TimelinePanel::dragChord(size_t index, bool left, bool right) {
    auto& cb = mChordBlocks[index];
    if (ImGui::IsItemActivated()) {
        mDraggedBlock = static_cast<int>(index);
        mDragOldStart = cb.startBeat;
        mDragOldEnd = cb.endBeat;
    }
    if (mDraggedBlock != static_cast<int>(index)) return;
    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
        // Toujours compté depuis la place d'origine : un mouvement lent finit par compter.
        const float moved = ImGui::GetMouseDragDelta(ImGuiMouseButton_Left).x / mPixelsPerBeat;
        if (left && right) {
            cb.startBeat = std::max(0.0f, std::round(mDragOldStart + moved));
            cb.endBeat = cb.startBeat + (mDragOldEnd - mDragOldStart);
        } else if (left) {
            cb.startBeat = std::max(0.0f, std::min(std::round(mDragOldStart + moved), mDragOldEnd - 1.0f));
        } else {
            cb.endBeat = std::max(mDragOldStart + 1.0f, std::round(mDragOldEnd + moved));
        }
    }
    if (ImGui::IsItemDeactivated()) {
        mDraggedBlock = -1;
        if (cb.startBeat != mDragOldStart || cb.endBeat != mDragOldEnd)
            CommandManager::instance().execute(std::make_unique<ResizeChordCommand>(
                mChordBlocks, index, mDragOldStart, mDragOldEnd, cb.startBeat, cb.endBeat));
    }
}

void TimelinePanel::renderChordBlocks() {
    ImDrawList* draw = ImGui::GetWindowDrawList();
    constexpr float EDGE_GRAB_WIDTH = 6.0f;

    for (size_t i = 0; i < mChordBlocks.size(); ++i) {
        auto& cb = mChordBlocks[i];
        float x0 = beatX(cb.startBeat);
        float x1 = beatX(cb.endBeat);
        float y0 = mChordTop;
        float y1 = y0 + kChordHeight;

        // Color from hue
        float r, g, b;
        ImGui::ColorConvertHSVtoRGB(cb.hue, 0.7f, 0.8f, r, g, b);
        ImU32 col = IM_COL32(
            static_cast<int>(r * 255), static_cast<int>(g * 255),
            static_cast<int>(b * 255), 140);

        draw->AddRectFilled({x0, y0}, {x1, y1}, col, 3.0f);
        draw->AddRect({x0, y0}, {x1, y1}, IM_COL32(255,255,255,80), 3.0f);
        draw->PushClipRect({x0, y0}, {x1, y1}, true);
        draw->AddText({x0 + 4, y0 + 4}, IM_COL32(255,255,255,220), Language::instance().partName(cb.name).c_str());
        draw->PopClipRect();
        // Snapshot indicator (DAG)
        if (!cb.snapshot.empty()) {
            draw->AddText({x1 - 14, y0 + 4}, IM_COL32(255, 220, 50, 220), "S");
        }
        // Scene indicator (zone snapshot, v3.4 Lot O)
        if (mPerfPanel && mPerfPanel->hasChordZoneSnapshot(cb.name)) {
            float sceneX = cb.snapshot.empty() ? (x1 - 14) : (x1 - 26);
            draw->AddText({sceneX, y0 + 4}, IM_COL32(0, 204, 255, 220), "Z");
            // Tooltip handled below
        }

        // ── Bords ────────────────────────────────────────────────────────────
        for (const bool left : {true, false}) {
            ImGui::SetCursorScreenPos({(left ? x0 : x1) - EDGE_GRAB_WIDTH / 2, y0});
            ImGui::InvisibleButton(((left ? "##chordL_" : "##chordR_") + std::to_string(i)).c_str(), {EDGE_GRAB_WIDTH, y1 - y0});
            if (ImGui::IsItemHovered() || ImGui::IsItemActive()) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
            dragChord(i, left, !left);
        }

        // ── Body drag ────────────────────────────────────────────────────────
        ImGui::SetCursorScreenPos({x0 + EDGE_GRAB_WIDTH, y0});
        float bodyW = std::max(1.0f, (x1 - x0) - 2 * EDGE_GRAB_WIDTH);
        std::string btnId = "##chordblock_" + std::to_string(i);
        ImGui::InvisibleButton(btnId.c_str(), {bodyW, y1 - y0});

        // Right-click context menu
        if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
            keepChordSettings();        // ceux de l'accord dont le menu était ouvert
            mContextChordIdx = static_cast<int>(i);
            mChordBefore = cb;
            std::strncpy(mRenameChordBuf, Language::instance().partName(cb.name).c_str(), sizeof(mRenameChordBuf) - 1);
            mRenameChordBuf[sizeof(mRenameChordBuf) - 1] = '\0';
            ImGui::OpenPopup("ChordContextMenu");
        }

        dragChord(i, true, true);
    }
}

void TimelinePanel::keepChordSettings() {
    if (mContextChordIdx < 0 || mContextChordIdx >= static_cast<int>(mChordBlocks.size())) return;
    auto& history = CommandManager::instance();
    const auto at = static_cast<std::size_t>(mContextChordIdx);
    const ChordBlock now = mChordBlocks[at];
    const auto settings = [](const ChordBlock& c) { return std::tie(c.hue, c.transitionBeats, c.snapshot); };
    // Un pas dans l'historique a pu changer l'accord lui aussi : ce n'est pas un geste.
    if (settings(now) != settings(mChordBefore) && history.revision() == mChordSeen) {
        const auto put = [this, at](const ChordBlock& chord) { return [this, at, chord] { if (at < mChordBlocks.size()) mChordBlocks[at] = chord; }; };
        history.execute(std::make_unique<LambdaCommand>(tr("Chord settings"), put(now), put(mChordBefore)));
    }
    mChordBefore = now;
    mChordSeen = history.revision();
}

void TimelinePanel::renderAudioSpectrum() {
    const auto* animator = Animator::instance();
    if (!animator || animator->nodesOf<AudioAnalyzerNode>().empty()) return;
    const auto* analyzer = animator->nodesOf<AudioAnalyzerNode>().front();

    static const char* bandNames[] = {trLater("Sub"), trLater("Bass"), trLater("Low"), trLater("Low mid"), trLater("Mid"), trLater("High mid"), trLater("High"), trLater("Air")};
    static const ImU32 bandCols[] = {
        IM_COL32(0,100,200,255), IM_COL32(0,150,200,255), IM_COL32(0,200,200,255),
        IM_COL32(0,200,150,255), IM_COL32(0,200,0,255),   IM_COL32(200,200,0,255),
        IM_COL32(255,100,0,255), IM_COL32(255,0,0,255)
    };
    constexpr float kBar = 9.0f;
    sameLineIfFits(kBar * 8);
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const float height = ImGui::GetFrameHeight();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    ImGui::Dummy({kBar * 8, height});
    draw->AddRectFilled(pos, {pos.x + kBar * 8, pos.y + height}, IM_COL32(0, 0, 0, 80), 2.0f);
    for (int b = 0; b < 8; ++b) {
        const float level = std::clamp(analyzer->getBand(b), 0.0f, 1.0f) * height;
        draw->AddRectFilled({pos.x + b * kBar + 1, pos.y + height - level}, {pos.x + (b + 1) * kBar - 1, pos.y + height}, bandCols[b], 1.0f);
    }
    if (ImGui::IsItemHovered()) {
        const int b = std::clamp(static_cast<int>((ImGui::GetMousePos().x - pos.x) / kBar), 0, 7);
        ImGui::SetTooltip("%s: %.2f", tr(bandNames[b]), analyzer->getBand(b));
    }
}

// ── Cue Markers ─────────────────────────────────────────────────────────────

void TimelinePanel::renderCueMarkers(float height) {
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const float top = mCanvasPos.y;
    for (int i = 0; i < static_cast<int>(mAutomation.cueMarkers.size()); ++i) {
        const auto& cue = mAutomation.cueMarkers[i];
        const float x = beatX(cue.beat);
        const ImU32 col = i == mSelectedCue ? IM_COL32(255, 220, 50, 255) : IM_COL32(255, 200, 0, 180);
        for (float y = top; y < top + height; y += 6.0f)
            draw->AddLine({x, y}, {x, std::min(y + 3.0f, top + height)}, col, 1.0f);
        draw->AddTriangleFilled({x - 5, top}, {x + 5, top}, {x, top + 8}, col);
        // Le nom sous la règle, pour ne pas couvrir les numéros de mesure.
        draw->AddText({x + 4, mChordTop + kChordHeight - 14.0f}, col, cue.name.c_str());

        ImGui::SetCursorScreenPos({x - 6.0f, top});
        ImGui::InvisibleButton(("##cue_" + std::to_string(i)).c_str(), {12.0f, 10.0f});
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", cue.name.c_str());
        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
            mSelectedCue = i;
            mSelectedKeyframes.clear();     // un seul choix à la fois : Suppr retire ce que l'on vient de montrer
            if (auto* time = RootTimeNode::instance()) time->seekToBeat(cue.beat);
        }
        if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
            mSelectedCue = i;
            mSelectedKeyframes.clear();
            snprintf(mRenameCueBuf, sizeof(mRenameCueBuf), "%s", cue.name.c_str());
            ImGui::OpenPopup("CueContextMenu");
        }
    }
}

// ── Loop Region ─────────────────────────────────────────────────────────────

void TimelinePanel::renderLoopRegion() {
    const auto region = mAutomation.loopRegion;
    if (!region.active) return;
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const float x0 = beatX(region.startBeat), x1 = beatX(region.endBeat), top = mCanvasPos.y;
    draw->AddRectFilled({x0, top}, {x1, top + 16.0f}, IM_COL32(0, 200, 0, 60));
    draw->AddRect({x0, top}, {x1, top + 16.0f}, IM_COL32(0, 200, 0, 150), 0, 0, 1.0f);
    for (const bool start : {true, false}) {
        ImGui::SetCursorScreenPos({(start ? x0 : x1) - 4.0f, top + 1.0f});
        ImGui::InvisibleButton(start ? "##loopL" : "##loopR", {8.0f, 15.0f});
        if (ImGui::IsItemHovered() || ImGui::IsItemActive()) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
        if (!ImGui::IsItemActivated()) continue;
        mDraggingLoop = true;
        mLoopBefore = region;
        mLoopAnchor = start ? region.endBeat : region.startBeat;
    }
}

// ── Automation Lanes ────────────────────────────────────────────────────────

/// Allures d'une image clé, dans l'ordre d'`InterpolationMode`.
static constexpr const char* kModes[] = {trLater("Step"), trLater("Linear"), trLater("Smooth"), trLater("EaseIn"), trLater("EaseOut"), trLater("Bezier")};

void TimelinePanel::renderAutomationLanes(float pixelsPerBeat, float currentBeat) {
    auto* animator = Animator::instance();
    const float headerW = headerWidth();
    float collapsedH = std::max(20.0f, 24.0f * mLaneZoomY);
    float expandedH = std::max(40.0f, 80.0f * mLaneZoomY);

    // Calculate total height
    float totalH = 0.0f;
    for (auto& lane : mAutomation.lanes) {
        totalH += lane.collapsed ? collapsedH : expandedH;
    }

    // Les pistes prennent tout le bas du panneau et défilent.
    const float availH = std::max(ImGui::GetContentRegionAvail().y, 20.0f);
    ImGui::BeginChild("##AutoLanes", {0, availH}, false, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImDrawList* draw = ImGui::GetWindowDrawList();
    // Un geste ne commence ici que si rien ne passe devant : fenêtre, menu ou liste ouverte.
    const bool hovered = ImGui::IsWindowHovered();
    const bool clicked = hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left);
    const bool doubleClicked = hovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);

    ImVec2 regionPos = ImGui::GetCursorScreenPos();
    ImVec2 regionSize = ImGui::GetContentRegionAvail();
    mLaneSpans.assign(mAutomation.lanes.size(), {});
    if (mAutomation.lanes.empty())
        ImGui::TextDisabled(tr("No automation yet: press +Lane, or right-click an input in the Inspector."));

    // Vertical scroll with mouse wheel
    if (hovered) {
        float wheel = ImGui::GetIO().MouseWheel;
        if (ImGui::GetIO().KeyCtrl && wheel != 0.0f) {
            // Ctrl+wheel = zoom lanes vertically
            mLaneZoomY *= (1.0f + wheel * 0.1f);
            mLaneZoomY = std::clamp(mLaneZoomY, 0.3f, 2.5f);
        } else if (wheel != 0.0f) {
            mLaneScrollY -= wheel * 20.0f;
        }
    }
    mLaneScrollY = std::clamp(mLaneScrollY, 0.0f, std::max(0.0f, totalH - availH));

    float curY = regionPos.y - mLaneScrollY;

    for (int li = 0; li < static_cast<int>(mAutomation.lanes.size()); ++li) {
        auto& lane = mAutomation.lanes[li];
        float laneH = lane.collapsed ? collapsedH : expandedH;
        float laneTop = curY;
        float laneBot = curY + laneH;
        curY = laneBot;

        // Skip if not visible
        if (laneBot < regionPos.y || laneTop > regionPos.y + regionSize.y) continue;

        // Lane background
        ImU32 bgCol = (li == mSelectedLane) ? IM_COL32(60, 60, 80, 200) : IM_COL32(40, 40, 50, 200);
        if (lane.armed) bgCol = IM_COL32(80, 30, 30, 200);
        draw->AddRectFilled({regionPos.x, laneTop}, {regionPos.x + regionSize.x, laneBot}, bgCol);
        draw->AddLine({regionPos.x, laneBot}, {regionPos.x + regionSize.x, laneBot}, IM_COL32(80, 80, 80, 150));

        // Header area (left side)
        ImGui::SetCursorScreenPos({regionPos.x + 2, laneTop + 2});

        // Boutons serrés : les trois tiennent dans la colonne.
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {2.0f, 0.0f});
        // Mute button
        std::string muteId = "M##mute" + std::to_string(li);
        bool wasMuted = lane.muted;
        if (wasMuted) ImGui::PushStyleColor(ImGuiCol_Button, {0.5f, 0.5f, 0.5f, 1.0f});
        if (ImGui::SmallButton(muteId.c_str())) {
            const auto toggle = [this, li] { if (li < static_cast<int>(mAutomation.lanes.size())) mAutomation.lanes[li].muted = !mAutomation.lanes[li].muted; };
            CommandManager::instance().execute(std::make_unique<LambdaCommand>(tr("Mute lane"), toggle, toggle));
        }
        if (wasMuted) ImGui::PopStyleColor();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Mute lane"));

        ImGui::SameLine();

        // Arm button (for recording)
        std::string armId = "R##arm" + std::to_string(li);
        bool wasArmed = lane.armed;
        if (wasArmed) ImGui::PushStyleColor(ImGuiCol_Button, {0.8f, 0.0f, 0.0f, 1.0f});
        if (ImGui::SmallButton(armId.c_str())) lane.armed = !lane.armed;
        if (wasArmed) ImGui::PopStyleColor();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Arm for recording"));

        ImGui::SameLine();

        // Collapse toggle
        std::string colId = (lane.collapsed ? ">##col" : "v##col") + std::to_string(li);
        if (ImGui::SmallButton(colId.c_str())) lane.collapsed = !lane.collapsed;
        ImGui::PopStyleVar();

        // Le nom : sous les boutons, nœud puis entrée ; à leur droite quand la piste est repliée.
        const auto entry = shownPort(lane.nodeName, lane.portName);
        const std::string whole = lane.nodeName.empty() ? lane.displayName : lane.nodeName + " / " + entry;
        const std::string title = lane.collapsed || lane.nodeName.empty() ? whole : fitText(lane.nodeName, headerW - 6) + "\n" + fitText(entry, headerW - 6);
        const ImVec2 nameSize = lane.collapsed ? ImVec2{220.0f, 14.0f} : ImVec2{headerW - 6, ImGui::CalcTextSize(title.c_str()).y};
        ImGui::SetCursorScreenPos(lane.collapsed ? ImVec2{regionPos.x + headerW + 4, laneTop + 2} : ImVec2{regionPos.x + 2, laneTop + 20});
        ImGui::PushClipRect(ImGui::GetCursorScreenPos(), {ImGui::GetCursorScreenPos().x + nameSize.x, laneBot}, true);
        if (ImGui::Selectable((title + "##lanename" + std::to_string(li)).c_str(), li == mSelectedLane, 0, nameSize)) {
            mSelectedLane = li;
            mSelectedCue = -1;
        }
        ImGui::PopClipRect();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("%s\n%g to %g\nRight-click for more"), whole.c_str(), lane.minVal, lane.maxVal);

        // Right-click on lane header = context menu
        if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
            mSelectedLane = li;
            ImGui::OpenPopup(("##laneCtx" + std::to_string(li)).c_str());
        }

        // Lane context menu
        if (ImGui::BeginPopup(("##laneCtx" + std::to_string(li)).c_str())) {
            // Port assignment submenu
            if (ImGui::BeginMenu(trLabel("Assign Port"))) {
                if (animator) {
                    for (auto& nodeName : animator->getVisibleNodeNames()) {
                        if (nodeName == "time") continue; // Skip RootTimeNode
                        auto* node = animator->getRegisteredNode(nodeName);
                        if (!node) continue;
                        if (ImGui::BeginMenu(nodeName.c_str())) {
                            for (auto& [portName, port] : node->getInputs()) {
                                if (port->isLinkOnly()) continue;       // pas de valeur à écrire
                                if (!ImGui::MenuItem((Language::instance().portName(node->getTypeName(), portName) + "###" + portName).c_str())) continue;
                                // Une entrée n'a qu'une piste, comme par « Ajouter à la timeline ».
                                const auto same = std::ranges::find_if(mAutomation.lanes, [&](const AutomationLane& l) { return l.nodeName == nodeName && l.portName == portName; });
                                if (same == mAutomation.lanes.end()) {
                                    const auto [pMin, pMax] = node->inputRange(portName);
                                    edit(std::make_unique<AssignLanePortCommand>(&mAutomation, li, nodeName, portName, nodeName + " / " + portName, pMin, pMax), true);
                                } else if (&*same != &lane) {
                                    mSelectedLane = static_cast<int>(same - mAutomation.lanes.begin());
                                    mSelectedKeyframes.clear();
                                    ToastSystem::instance().toast(tr("This input already has a track: it is now selected."), ToastSeverity::Info, 4.0f);
                                }
                            }
                            ImGui::EndMenu();
                        }
                    }
                }
                ImGui::EndMenu();
            }

            if (ImGui::MenuItem(trLabel("Generate LFO..."))) {
                mShowLFOPopup = true;
                mWave.lane = li;
                mWave.start = currentBeat;
                mWave.amplitude = 0.5f * (lane.maxVal - lane.minVal);     // toute la plage de la piste
                mWave.offset = 0.5f * (lane.maxVal + lane.minVal);
            }

            ImGui::Separator();
            if (ImGui::MenuItem(trLabel("Delete Lane"))) {
                edit(std::make_unique<DeleteLaneCommand>(&mAutomation, li));
                followEdits();
                ImGui::EndPopup();
                continue;
            }
            ImGui::EndPopup();
        }

        if (!lane.collapsed) mLaneSpans[li] = {laneTop + 2, laneBot - 2};

        // ── Draw curves and keyframes (only if expanded) ────────────────────
        if (!lane.collapsed && !lane.keyframes.empty()) {
            float graphL = regionPos.x + headerW;
            float graphR = regionPos.x + regionSize.x;
            float graphT = laneTop + 2;
            float graphB = laneBot - 2;
            float graphH = graphB - graphT;
            float valRange = lane.maxVal - lane.minVal;
            if (valRange <= 0.0f) valRange = 1.0f;

            auto beatToX = [&](float beat) { return beatX(beat); };
            auto valToY = [&](float val) -> float {
                return graphB - ((val - lane.minVal) / valRange) * graphH;
            };
            // Une courbe qui défile ne passe pas sur la colonne des noms.
            draw->PushClipRect({graphL, laneTop}, {graphR, laneBot}, true);

            // Draw value grid lines
            for (int g = 0; g <= 4; ++g) {
                float gy = graphT + g * graphH / 4.0f;
                draw->AddLine({graphL, gy}, {graphR, gy}, IM_COL32(60, 60, 60, 100));
            }

            // Get lane color
            float cr, cg, cb;
            ImGui::ColorConvertHSVtoRGB(lane.hue, 0.5f, 0.8f, cr, cg, cb);
            ImU32 curveCol = IM_COL32((int)(cr*255), (int)(cg*255), (int)(cb*255), 180);
            ImGui::ColorConvertHSVtoRGB(lane.hue, 0.8f, 1.0f, cr, cg, cb);
            ImU32 kfCol = IM_COL32((int)(cr*255), (int)(cg*255), (int)(cb*255), 255);

            // Draw curves between keyframes
            const auto& kfs = lane.keyframes;

            // Extend left (before first keyframe)
            if (!kfs.empty()) {
                float x0 = beatToX(0);
                float x1 = beatToX(kfs.front().beat);
                float y = valToY(kfs.front().value);
                if (x1 > graphL) draw->AddLine({std::max(x0, graphL), y}, {x1, y}, curveCol, 1.5f);
            }

            for (int ki = 0; ki + 1 < static_cast<int>(kfs.size()); ++ki) {
                float x0 = beatToX(kfs[ki].beat);
                float x1 = beatToX(kfs[ki + 1].beat);
                float y0 = valToY(kfs[ki].value);
                float y1 = valToY(kfs[ki + 1].value);

                if (x1 < graphL || x0 > graphR) continue; // Off-screen

                InterpolationMode mode = kfs[ki].mode;
                if (mode == InterpolationMode::Linear) {
                    draw->AddLine({x0, y0}, {x1, y1}, curveCol, 1.5f);
                } else if (mode == InterpolationMode::Step) {
                    draw->AddLine({x0, y0}, {x1, y0}, curveCol, 1.5f);
                    draw->AddLine({x1, y0}, {x1, y1}, curveCol, 1.5f);
                } else {
                    // Smooth/EaseIn/EaseOut/Bezier: sample 16 points
                    ImVec2 points[17];
                    for (int s = 0; s <= 16; ++s) {
                        float t = s / 16.0f;
                        float beat = kfs[ki].beat + t * (kfs[ki+1].beat - kfs[ki].beat);
                        float val = mAutomation.evaluate(lane, beat);
                        points[s] = {beatToX(beat), valToY(val)};
                    }
                    draw->AddPolyline(points, 17, curveCol, ImDrawFlags_None, 1.5f);
                }
            }

            // Extend right (after last keyframe)
            if (!kfs.empty()) {
                float x0 = beatToX(kfs.back().beat);
                float y = valToY(kfs.back().value);
                if (x0 < graphR) draw->AddLine({x0, y}, {graphR, y}, curveCol, 1.5f);
            }

            // Draw keyframes (diamonds)
            for (int ki = 0; ki < static_cast<int>(kfs.size()); ++ki) {
                float cx = beatToX(kfs[ki].beat);
                float cy = valToY(kfs[ki].value);
                if (cx < graphL - 10 || cx > graphR + 10) continue;

                bool selected = mSelectedKeyframes.count({li, ki}) > 0;
                float sz = 5.0f;

                ImVec2 diamond[4] = {
                    {cx, cy - sz}, {cx + sz, cy}, {cx, cy + sz}, {cx - sz, cy}
                };
                draw->AddConvexPolyFilled(diamond, 4, selected ? IM_COL32(255, 255, 255, 255) : kfCol);
                if (selected) {
                    draw->AddPolyline(diamond, 4, IM_COL32(255, 255, 255, 255), ImDrawFlags_Closed, 2.0f);
                }

                // Bezier tangent handles (render + drag when selected and in bezier mode)
                if (selected && kfs[ki].mode == InterpolationMode::Bezier) {

                    // Out handle (right side)
                    float hOutX = cx + kfs[ki].tangentOutBeat * pixelsPerBeat;
                    float hOutY = cy - kfs[ki].tangentOutValue / valRange * graphH;
                    draw->AddLine({cx, cy}, {hOutX, hOutY}, IM_COL32(180, 180, 180, 200), 1.0f);
                    draw->AddCircleFilled({hOutX, hOutY}, 4.0f, IM_COL32(255, 255, 255, 220));

                    // In handle (left side)
                    float hInX = cx + kfs[ki].tangentInBeat * pixelsPerBeat;
                    float hInY = cy - kfs[ki].tangentInValue / valRange * graphH;
                    draw->AddLine({cx, cy}, {hInX, hInY}, IM_COL32(180, 180, 180, 200), 1.0f);
                    draw->AddCircleFilled({hInX, hInY}, 4.0f, IM_COL32(255, 255, 255, 220));

                    // Hit-test on handles for drag start
                    if (!mDraggingTangent && !mDraggingKeyframe && clicked) {
                        ImVec2 mp = ImGui::GetMousePos();
                        const auto from = [&mp](float x, float y) { return (mp.x - x) * (mp.x - x) + (mp.y - y) * (mp.y - y); };
                        // À 6 points au plus, et seulement si elle est plus proche que l'image clé : de loin, elles se touchent.
                        const float most = std::min(36.0f, from(cx, cy));
                        const bool out = from(hOutX, hOutY) < most;
                        if (out || from(hInX, hInY) < most) {
                            mDraggingTangent = true;
                            mDragTangentIsOut = out;
                            mDragTangentLane = li;
                            mDragTangentKf = ki;
                            mDragTangentOldInV = kfs[ki].tangentInValue;
                            mDragTangentOldOutV = kfs[ki].tangentOutValue;
                        }
                    }
                }

                // Tooltip on hover
                ImVec2 mousePos = ImGui::GetMousePos();
                float dx = mousePos.x - cx, dy = mousePos.y - cy;
                if (hovered && mousePos.x >= graphL && mousePos.y >= laneTop && mousePos.y < laneBot && dx*dx + dy*dy < 64.0f) { // à 8 pixels, et jamais depuis la piste voisine
                    ImGui::SetTooltip(tr("Beat: %.2f  Value: %.3f\n%s"), kfs[ki].beat, kfs[ki].value, tr(kModes[static_cast<int>(kfs[ki].mode)]));

                    // Click to select
                    if (clicked && !mDraggingKeyframe && !mDraggingTangent) {
                        if (!ImGui::GetIO().KeyShift) mSelectedKeyframes.clear();
                        auto key = std::make_pair(li, ki);
                        if (mSelectedKeyframes.count(key))
                            mSelectedKeyframes.erase(key);
                        else
                            mSelectedKeyframes.insert(key);
                        mSelectedLane = li;
                        mSelectedCue = -1;

                        // Start drag
                        mDraggingKeyframe = true;
                        mDragBefore = kfs;
                        mDragKfLane = li;
                        mDragKfIdx = mDragKfFrom = ki;
                        mDragKfOldBeat = kfs[ki].beat;
                        mDragKfOldValue = kfs[ki].value;
                    }

                    // Right-click context menu
                    if (ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
                        mSelectedLane = li;
                        ImGui::OpenPopup("##kfCtx");
                        mEditKfLane = li;
                        mEditKfIdx = ki;
                    }

                    // Double-click to edit
                    if (doubleClicked) {
                        mDraggingKeyframe = false;
                        mShowEditKfPopup = true;
                        mEditKfLane = li;
                        mEditKfIdx = ki;
                        mEditKfBeat = kfs[ki].beat;
                        mEditKfValue = kfs[ki].value;
                        mEditKfMode = static_cast<int>(kfs[ki].mode);
                    }
                }
            }

            // Box select: start on single click in empty lane area (not on keyframe, not shift)
            if (clicked && !mDraggingKeyframe && !mDraggingTangent && !ImGui::GetIO().KeyShift) {
                ImVec2 mp = ImGui::GetMousePos();
                if (mp.x > graphL && mp.x < graphR && mp.y > graphT && mp.y < graphB) {
                    bool onKf = false;
                    for (int ki = 0; ki < static_cast<int>(kfs.size()); ++ki) {
                        float cx = beatToX(kfs[ki].beat), cy = valToY(kfs[ki].value);
                        float ddx = mp.x - cx, ddy = mp.y - cy;
                        if (ddx*ddx + ddy*ddy < 64.0f) { onKf = true; break; }
                    }
                    if (!onKf && !doubleClicked) {
                        mBoxSelecting = true;
                        mBoxSelectStart = mp;
                        mSelectedKeyframes.clear();
                        mSelectedLane = li;
                        mSelectedCue = -1;
                    }
                }
            }

            // Box select: update and render rubber band
            if (mBoxSelecting && mSelectedLane == li && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                ImVec2 mp = ImGui::GetMousePos();
                float rx0 = std::min(mBoxSelectStart.x, mp.x), ry0 = std::min(mBoxSelectStart.y, mp.y);
                float rx1 = std::max(mBoxSelectStart.x, mp.x), ry1 = std::max(mBoxSelectStart.y, mp.y);
                draw->AddRectFilled({rx0, ry0}, {rx1, ry1}, IM_COL32(100, 150, 255, 40));
                draw->AddRect({rx0, ry0}, {rx1, ry1}, IM_COL32(100, 150, 255, 180), 0, 0, 1.0f);

                // Select keyframes inside the rectangle
                mSelectedKeyframes.clear();
                for (int ki = 0; ki < static_cast<int>(kfs.size()); ++ki) {
                    float cx = beatToX(kfs[ki].beat), cy = valToY(kfs[ki].value);
                    if (cx >= rx0 && cx <= rx1 && cy >= ry0 && cy <= ry1) {
                        mSelectedKeyframes.insert({li, ki});
                    }
                }
            }

            // Double-click in empty lane area = create keyframe
            if (doubleClicked) {
                ImVec2 mousePos = ImGui::GetMousePos();
                if (mousePos.x > graphL && mousePos.x < graphR &&
                    mousePos.y > graphT && mousePos.y < graphB) {
                    // Check we're not on a keyframe
                    bool onKf = false;
                    for (int ki = 0; ki < static_cast<int>(kfs.size()); ++ki) {
                        float cx = beatToX(kfs[ki].beat);
                        float cy = valToY(kfs[ki].value);
                        float dx = mousePos.x - cx, dy = mousePos.y - cy;
                        if (dx*dx + dy*dy < 64.0f) { onKf = true; break; }
                    }
                    if (!onKf) createKeyframeAtMouse(li, graphT, graphB);
                }
            }
            draw->PopClipRect();
        } else if (!lane.collapsed && lane.keyframes.empty()) {
            // Empty lane - show hint
            float graphL = regionPos.x + headerW;
            ImGui::SetCursorScreenPos({graphL + 10, laneTop + laneH/2 - 7});
            ImGui::TextDisabled(tr("Double-click to add keyframe"));

            const ImVec2 mp = ImGui::GetMousePos();
            if (clicked && mp.x > graphL && mp.y > laneTop + 2 && mp.y < laneBot - 2) {
                // Un clic la choisit, comme une piste pleine : on y colle.
                mSelectedLane = li;
                mSelectedKeyframes.clear();
                mSelectedCue = -1;
                if (doubleClicked) createKeyframeAtMouse(li, laneTop + 2, laneBot - 2);
            }
        }
    }

    // La tête de lecture et les repères traversent aussi les pistes.
    draw->PushClipRect({regionPos.x + headerW, regionPos.y}, {regionPos.x + regionSize.x, regionPos.y + regionSize.y}, true);
    if (!mAutomation.lanes.empty()) {
        draw->AddLine({beatX(currentBeat), regionPos.y}, {beatX(currentBeat), regionPos.y + regionSize.y}, IM_COL32(0, 255, 255, 140), 1.5f);
        for (const auto& cue : mAutomation.cueMarkers)
            draw->AddLine({beatX(cue.beat), regionPos.y}, {beatX(cue.beat), regionPos.y + regionSize.y}, IM_COL32(255, 200, 0, 60));
    }
    draw->PopClipRect();

    // Keyframe context menu
    if (ImGui::BeginPopup("##kfCtx")) {
        if (mEditKfLane >= 0 && mEditKfLane < static_cast<int>(mAutomation.lanes.size()) &&
            mEditKfIdx >= 0 && mEditKfIdx < static_cast<int>(mAutomation.lanes[mEditKfLane].keyframes.size())) {

            const int mode = static_cast<int>(mAutomation.lanes[mEditKfLane].keyframes[mEditKfIdx].mode);
            if (ImGui::BeginMenu(trLabel("Interpolation"))) {
                for (int m = 0; m < 6; ++m)
                    if (ImGui::MenuItem(trLabel(kModes[m]), nullptr, mode == m))
                        edit(std::make_unique<SetInterpolationModeCommand>(&mAutomation, mEditKfLane, mEditKfIdx, static_cast<InterpolationMode>(m)), true);
                ImGui::EndMenu();
            }
            if (ImGui::MenuItem(trLabel("Delete Keyframe"))) {
                edit(std::make_unique<DeleteKeyframeCommand>(&mAutomation, mEditKfLane, mEditKfIdx));
                followEdits();
            }
        }
        ImGui::EndPopup();
    }

    // Edit keyframe popup
    if (mShowEditKfPopup) {
        ImGui::OpenPopup("Edit Keyframe");
        mShowEditKfPopup = false;
    }
    if (ImGui::BeginPopup("Edit Keyframe")) {
        ImGui::Text(tr("Edit Keyframe"));
        ImGui::Separator();
        ImGui::SetNextItemWidth(100);
        ImGui::InputFloat(trLabel("Beat"), &mEditKfBeat, 0.25f, 1.0f, "%.2f");
        if (mEditKfBeat < 0) mEditKfBeat = 0;
        ImGui::SetNextItemWidth(100);
        if (mEditKfLane >= 0 && mEditKfLane < static_cast<int>(mAutomation.lanes.size())) {
            auto& lane = mAutomation.lanes[mEditKfLane];
            ImGui::SliderFloat(trLabel("Value"), &mEditKfValue, lane.minVal, lane.maxVal, "%.3f");
        }
        ImGui::SetNextItemWidth(100);
        ImGui::Combo(trLabel("Mode"), &mEditKfMode, [](void*, int mode) { return tr(kModes[mode]); }, nullptr, 6);

        if (ImGui::Button(trLabel("OK")) || ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter)) {
            if (const auto* kf = keyframeAt({mEditKfLane, mEditKfIdx})) {
                // Le mode d'abord : déplacée, l'image clé peut changer de rang.
                auto change = std::make_unique<CompoundCommand>(tr("Edit keyframe"));
                if (static_cast<int>(kf->mode) != mEditKfMode)
                    change->add(std::make_unique<SetInterpolationModeCommand>(&mAutomation, mEditKfLane, mEditKfIdx, static_cast<InterpolationMode>(mEditKfMode)));
                if (kf->beat != mEditKfBeat || kf->value != mEditKfValue)
                    change->add(std::make_unique<MoveKeyframeCommand>(&mAutomation, mEditKfLane, mEditKfIdx, mEditKfBeat, mEditKfValue));
                if (!change->empty()) edit(std::move(change));
                mSelectedKeyframes.clear();
            }
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button(trLabel("Cancel")) || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // LFO generation popup
    if (mShowLFOPopup) {
        ImGui::OpenPopup("Generate LFO");
        mShowLFOPopup = false;
    }
    if (ImGui::BeginPopup("Generate LFO")) {
        ImGui::Text(tr("Generate LFO Keyframes"));
        ImGui::Separator();
        const char* waves[] = {trLabel("Sine"), trLabel("Square"), trLabel("Triangle"), trLabel("Sawtooth")};
        ImGui::Combo(trLabel("Waveform"), &mWave.shape, waves, 4);
        ImGui::InputFloat(trLabel("Frequency (beats)"), &mWave.beats, 0.5f, 1.0f, "%.1f");
        ImGui::InputFloat(trLabel("Amplitude"), &mWave.amplitude, 0.1f, 0.5f, "%.2f");
        ImGui::InputFloat(trLabel("Offset"), &mWave.offset, 0.1f, 0.5f, "%.2f");
        ImGui::InputFloat(trLabel("Start Beat"), &mWave.start, 1.0f, 4.0f, "%.1f");
        ImGui::InputInt(trLabel("Cycles"), &mWave.cycles);
        mWave.cycles = std::clamp(mWave.cycles, 1, 512);
        mWave.beats = std::max(mWave.beats, 0.25f);
        mWave.start = std::max(mWave.start, 0.0f);

        if (ImGui::Button(trLabel("Generate"))) {
            generate(mWave);
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button(trLabel("Cancel"))) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }

    // Handle keyframe dragging
    if (mDraggingKeyframe && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
        if (mDragKfLane >= 0 && mDragKfLane < static_cast<int>(mAutomation.lanes.size()) &&
            mDragKfIdx >= 0 && mDragKfIdx < static_cast<int>(mAutomation.lanes[mDragKfLane].keyframes.size())) {
            auto& lane = mAutomation.lanes[mDragKfLane];
            auto& kf = lane.keyframes[mDragKfIdx];
            ImVec2 delta = ImGui::GetMouseDragDelta(ImGuiMouseButton_Left);
            float beatDelta = delta.x / pixelsPerBeat;
            float valRange = lane.maxVal - lane.minVal;
            if (valRange <= 0) valRange = 1;
            float laneH = expandedH - 4;
            float valDelta = -(delta.y / laneH) * valRange;

            kf.beat = std::max(0.0f, mDragKfOldBeat + beatDelta);
            kf.value = std::clamp(mDragKfOldValue + valDelta, lane.minVal, lane.maxVal);
            // L'image se calcule pendant le geste : la piste reste rangée par temps, et le choix suit la clé.
            auto& keys = lane.keyframes;
            const int before = mDragKfIdx;
            for (; mDragKfIdx > 0 && keys[mDragKfIdx].beat < keys[mDragKfIdx - 1].beat; --mDragKfIdx) std::swap(keys[mDragKfIdx], keys[mDragKfIdx - 1]);
            for (; mDragKfIdx + 1 < static_cast<int>(keys.size()) && keys[mDragKfIdx + 1].beat < keys[mDragKfIdx].beat; ++mDragKfIdx) std::swap(keys[mDragKfIdx], keys[mDragKfIdx + 1]);
            if (mDragKfIdx != before) mSelectedKeyframes = {{mDragKfLane, mDragKfIdx}};
        }
    }

    // Handle tangent handle dragging
    if (mDraggingTangent && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
        if (mDragTangentLane >= 0 && mDragTangentLane < static_cast<int>(mAutomation.lanes.size()) &&
            mDragTangentKf >= 0 && mDragTangentKf < static_cast<int>(mAutomation.lanes[mDragTangentLane].keyframes.size())) {
            auto& lane = mAutomation.lanes[mDragTangentLane];
            auto& kf = lane.keyframes[mDragTangentKf];
            // Seule la hauteur d'une poignée change la courbe.
            float valRange = lane.maxVal - lane.minVal;
            if (valRange <= 0) valRange = 1.0f;
            const float deltaValue = -(ImGui::GetMouseDragDelta(ImGuiMouseButton_Left).y / (expandedH - 4.0f)) * valRange;
            if (mDragTangentIsOut) kf.tangentOutValue = mDragTangentOldOutV + deltaValue;
            else kf.tangentInValue = mDragTangentOldInV + deltaValue;
        }
    }
    // Le bouton a pu être lâché pendant que le panneau n'était pas dessiné.
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        mBoxSelecting = false;
        endDrag();
    }
    mSeenLane = mSelectedLane >= 0 && mSelectedLane < static_cast<int>(mAutomation.lanes.size()) ? mAutomation.lanes[mSelectedLane].id : std::string();

    ImGui::EndChild();
}

void TimelinePanel::endDrag() {
    if (std::exchange(mDraggingKeyframe, false)) {
        if (const auto* kf = keyframeAt({mDragKfLane, mDragKfIdx}); kf && (kf->beat != mDragKfOldBeat || kf->value != mDragKfOldValue)) {
            const Keyframe moved = *kf;
            mAutomation.lanes[mDragKfLane].keyframes = mDragBefore;
            edit(std::make_unique<MoveKeyframeCommand>(&mAutomation, mDragKfLane, mDragKfFrom, moved.beat, moved.value), true);
            // Elle a pu passer devant une autre : la sélection la suit.
            mSelectedKeyframes.clear();
            const auto& keys = mAutomation.lanes[mDragKfLane].keyframes;
            if (const auto at = std::ranges::find(keys, moved); at != keys.end()) mSelectedKeyframes = {{mDragKfLane, static_cast<int>(at - keys.begin())}};
        }
    }
    if (std::exchange(mDraggingTangent, false) && keyframeAt({mDragTangentLane, mDragTangentKf})) {
        auto& kf = mAutomation.lanes[mDragTangentLane].keyframes[mDragTangentKf];
        const float in = std::exchange(kf.tangentInValue, mDragTangentOldInV), out = std::exchange(kf.tangentOutValue, mDragTangentOldOutV);
        if (in != mDragTangentOldInV || out != mDragTangentOldOutV)
            edit(std::make_unique<SetTangentCommand>(&mAutomation, mDragTangentLane, mDragTangentKf, in, out), true);
    }
}

void TimelinePanel::generate(const Wave& wave) {
    if (wave.lane < 0 || wave.lane >= static_cast<int>(mAutomation.lanes.size())) return;
    const auto& lane = mAutomation.lanes[wave.lane];
    std::vector<Keyframe> keys;
    const auto put = [&](float cycles, float level) {       // `level` : de -1 à 1
        Keyframe key;
        key.beat = wave.start + cycles * wave.beats;
        key.value = std::clamp(wave.offset + level * wave.amplitude, lane.minVal, lane.maxVal);
        key.mode = wave.shape == 1 ? InterpolationMode::Step : InterpolationMode::Linear;
        keys.push_back(key);
    };
    for (int c = 0; c < wave.cycles; ++c) {
        const float at = static_cast<float>(c);
        switch (wave.shape) {
            case 0: for (int p = 0; p < 16; ++p) put(at + static_cast<float>(p) / 16.0f, std::sin(static_cast<float>(p) / 8.0f * 3.14159265f)); break;
            case 1: put(at, 1.0f); put(at + 0.5f, -1.0f); break;
            case 2: put(at, 0.0f); put(at + 0.25f, 1.0f); put(at + 0.75f, -1.0f); break;
            default: put(at, -1.0f); put(at + 1.0f, 1.0f); break;       // la dent de scie monte tout le cycle, puis retombe d'un coup
        }
    }
    // Le sinus et le triangle finissent où ils ont commencé.
    if (wave.shape == 0 || wave.shape == 2) put(static_cast<float>(wave.cycles), 0.0f);
    // Refaite au même endroit, l'onde prend la place de l'ancienne.
    auto after = lane.keyframes;
    std::erase_if(after, [&](const Keyframe& old) { return std::ranges::binary_search(keys, old.beat, {}, &Keyframe::beat); });
    after.insert(after.end(), keys.begin(), keys.end());
    replaceKeyframes(tr("Generate LFO"), {{wave.lane, std::move(after)}});
}

void TimelinePanel::createKeyframeAtMouse(int laneIndex, float top, float bottom) {
    const auto& lane = mAutomation.lanes[laneIndex];
    const float part = 1.0f - (ImGui::GetMousePos().y - top) / (bottom - top);
    Keyframe kf;
    kf.beat = std::max(0.0f, beatAtMouse());
    kf.value = std::clamp(lane.minVal + part * (lane.maxVal - lane.minVal), lane.minVal, lane.maxVal);
    edit(std::make_unique<AddKeyframeCommand>(&mAutomation, laneIndex, kf));
}

// ── Gestes sur les repères, la boucle et les images clés ─────────────────────

void TimelinePanel::addCue() {
    CueMarker cue;
    cue.beat = beatNow();
    cue.name = freeName(mAutomation.cueMarkers, 1, [](std::size_t n) { return trWith("Cue {}", n); });
    CommandManager::instance().execute(std::make_unique<AddCueMarkerCommand>(&mAutomation, cue));
}

void TimelinePanel::toggleLoop() {
    const auto toggle = [this] { mAutomation.loopRegion.active = !mAutomation.loopRegion.active; };
    CommandManager::instance().execute(std::make_unique<LambdaCommand>(tr("Toggle loop"), toggle, toggle));
}

void TimelinePanel::loopOver(double from, double to) {
    LoopRegion region = mAutomation.loopRegion;
    region.startBeat = static_cast<float>(from);
    region.endBeat = static_cast<float>(to);
    region.active = true;
    CommandManager::instance().execute(std::make_unique<SetLoopRegionCommand>(&mAutomation, region));
}

void TimelinePanel::goToCue(int direction) {
    followEdits();
    int best = -1;
    const float now = beatNow();
    const auto& cues = mAutomation.cueMarkers;
    for (int i = 0; i < static_cast<int>(cues.size()); ++i) {
        const float ahead = (cues[i].beat - now) * direction;
        if (ahead > 0.1f && (best < 0 || ahead < (cues[best].beat - now) * direction)) best = i;
    }
    if (best < 0) return;
    if (auto* time = RootTimeNode::instance()) time->seekToBeat(cues[best].beat);
    mSelectedCue = best;
    mSelectedKeyframes.clear();
}

bool TimelinePanel::deleteSelection() {
    endDrag();
    followEdits();
    if (mSelectedCue >= 0 && mSelectedCue < static_cast<int>(mAutomation.cueMarkers.size())) {
        CommandManager::instance().execute(std::make_unique<DeleteCueMarkerCommand>(&mAutomation, mSelectedCue));
        mSelectedCue = -1;
        return true;
    }
    std::map<int, std::vector<Keyframe>> after;
    // De la dernière à la première : les rangs qui restent à supprimer ne bougent pas.
    for (auto it = mSelectedKeyframes.rbegin(); it != mSelectedKeyframes.rend(); ++it) {
        if (!keyframeAt(*it)) continue;
        auto& keyframes = after.try_emplace(it->first, mAutomation.lanes[it->first].keyframes).first->second;
        keyframes.erase(keyframes.begin() + it->second);
    }
    mSelectedKeyframes.clear();
    return replaceKeyframes(tr("Delete keyframes"), std::move(after));
}

bool TimelinePanel::replaceKeyframes(const std::string& title, std::map<int, std::vector<Keyframe>> after) {
    if (after.empty()) return false;
    auto compound = std::make_unique<CompoundCommand>(title);
    for (auto& [lane, keyframes] : after) compound->add(std::make_unique<SetKeyframesCommand>(&mAutomation, lane, std::move(keyframes), title));
    edit(std::move(compound));
    return true;
}

const Keyframe* TimelinePanel::keyframeAt(std::pair<int, int> at) const {
    const auto [lane, index] = at;
    if (lane < 0 || lane >= static_cast<int>(mAutomation.lanes.size())) return nullptr;
    const auto& keyframes = mAutomation.lanes[lane].keyframes;
    return index >= 0 && index < static_cast<int>(keyframes.size()) ? &keyframes[index] : nullptr;
}

void TimelinePanel::selectKeyframe(const std::string& node, const std::string& port, int index, int last) {
    followEdits();
    for (int i = 0; i < static_cast<int>(mAutomation.lanes.size()); ++i) {
        if (mAutomation.lanes[i].nodeName != node || mAutomation.lanes[i].portName != port) continue;
        mSelectedLane = i;
        mSelectedCue = -1;
        mSelectedKeyframes.clear();
        for (int at = index; at <= last; ++at) mSelectedKeyframes.insert({i, at});
    }
}

bool TimelinePanel::copyKeyframes() {
    followEdits();
    std::vector<Copied> copied;
    for (const auto& at : mSelectedKeyframes)
        if (const auto* keyframe = keyframeAt(at)) copied.push_back({at.first - mSelectedKeyframes.begin()->first, *keyframe});
    if (copied.empty()) return false;
    float first = copied.front().keyframe.beat;
    for (const auto& one : copied) first = std::min(first, one.keyframe.beat);
    for (auto& one : copied) one.keyframe.beat -= first;
    mCopiedKeyframes = std::move(copied);
    mSelectedLane = mSelectedKeyframes.begin()->first;      // collées sans rien choisir d'autre, elles reviennent dans leurs pistes
    return true;
}

bool TimelinePanel::pasteKeyframes() {
    endDrag();
    followEdits();
    if (mSelectedLane < 0) return false;
    std::map<int, std::vector<Keyframe>> after;
    for (auto [lane, keyframe] : mCopiedKeyframes) {
        lane += mSelectedLane;
        if (lane >= static_cast<int>(mAutomation.lanes.size())) continue;      // pas de piste en face
        keyframe.beat += beatNow();
        after.try_emplace(lane, mAutomation.lanes[lane].keyframes).first->second.push_back(keyframe);   // au temps d'une autre, elle passe après elle : un motif se répète bout à bout
    }
    return replaceKeyframes(tr("Paste keyframes"), std::move(after));
}

void TimelinePanel::quantize(float grid) {
    endDrag();
    followEdits();
    // Les images clés choisies ; à défaut, toutes celles de la piste choisie.
    auto targets = mSelectedKeyframes;
    if (targets.empty())
        for (int i = 0; keyframeAt({mSelectedLane, i}); ++i) targets.insert({mSelectedLane, i});
    std::map<int, std::vector<Keyframe>> after;
    for (const auto& at : targets) {
        const auto* keyframe = keyframeAt(at);
        const float beat = keyframe ? std::round(keyframe->beat / grid) * grid : 0.0f;
        if (keyframe && beat != keyframe->beat)
            after.try_emplace(at.first, mAutomation.lanes[at.first].keyframes).first->second[at.second].beat = beat;
    }
    if (replaceKeyframes(tr("Quantize keyframes"), std::move(after))) mSelectedKeyframes.clear();       // les rangs ont pu changer
}

void TimelinePanel::renderQuantize() {
    if (mOpenQuantize) ImGui::OpenPopup("Quantize");
    mOpenQuantize = false;
    if (!ImGui::BeginPopup("Quantize")) return;
    ImGui::Text(tr("Quantize Keyframes"));
    ImGui::Separator();
    static constexpr std::pair<const char*, float> kGrids[] = {
        {trLater("1 Beat"), 1.0f}, {trLater("1/2 Beat"), 0.5f}, {trLater("1/4 Beat"), 0.25f}, {trLater("1 Bar (4 beats)"), 4.0f}};
    for (const auto& [label, grid] : kGrids) {
        if (ImGui::MenuItem(trLabel(label))) quantize(grid);
    }
    ImGui::EndPopup();
}

void TimelinePanel::startRecording() {
    const auto file = UserPaths::datedFile(UserPaths::documentsDir("recordings"), ".bbfx-session").string();
    if (!mTakes || !mTakes->record(file)) {
        ToastSystem::instance().toast(trWith("Cannot record to {}", file), ToastSeverity::Error, 6.0f);
        return;
    }
    mRecording = true;
    mLastRecorded.clear();
    startNotes();
}

void TimelinePanel::stopRecording() {
    if (!std::exchange(mRecording, false)) return;
    if (mTakes->finishRecording()) ToastSystem::instance().toast(tr("Take saved. Find it under \"Takes\", next to REC."), ToastSeverity::Info, 5.0f);
    else ToastSystem::instance().toast(tr("The take could not be written to the end: the disk is full, or gone. What was played before is kept."), ToastSeverity::Error, 10.0f);
    endDrag();
    keepNotes();
    mLastRecorded.clear();
    mLanesBefore.clear();
}

void TimelinePanel::startNotes() {
    mLanesBefore.clear();
    for (const auto& lane : mAutomation.lanes) mLanesBefore[lane.id] = lane;
    mCommandBefore = CommandManager::instance().latest();
}

void TimelinePanel::keepNotes() {
    // Les pistes jouées par la prise, allégées de leurs points inutiles ; tout s'annule d'un coup, l'échelle comprise.
    std::map<std::string, AutomationLane> before, after;
    for (auto& lane : mAutomation.lanes) {
        const auto last = mLastRecorded.find(lane.id);
        const auto old = mLanesBefore.find(lane.id);
        if (last == mLastRecorded.end() || old == mLanesBefore.end()) continue;
        if (mRecordReplace) eraseSince(lane, last->second.beat, beatNow());
        AutomationData::thinTake(lane, old->second.keyframes);
        if (lane.keyframes == old->second.keyframes) continue;
        before[lane.id] = old->second;
        after[lane.id] = lane;
    }
    if (after.empty()) return;
    const auto put = [this](std::map<std::string, AutomationLane> lanes) {
        return [this, lanes = std::move(lanes)] {
            for (auto& lane : mAutomation.lanes) {
                const auto it = lanes.find(lane.id);
                if (it == lanes.end()) continue;
                lane.keyframes = it->second.keyframes;
                lane.minVal = it->second.minVal;
                lane.maxVal = it->second.maxVal;
            }
            ++mAutomation.edits;
        };
    };
    CommandManager::instance().execute(std::make_unique<LambdaCommand>(tr("Record automation"), put(std::move(after)), put(std::move(before))));
}

void TimelinePanel::eraseBetween(AutomationLane& lane, float from, float to) {
    std::erase_if(lane.keyframes, [&](const Keyframe& k) { return k.beat > from && k.beat <= to; });
}

/// Efface ce que la lecture a parcouru depuis ce temps ; revenue au début de la boucle, elle en a parcouru les deux bouts.
void TimelinePanel::eraseSince(AutomationLane& lane, float from, float to) const {
    const auto& loop = mAutomation.loopRegion;
    if (to >= from || !loop.active || from >= loop.endBeat || to < loop.startBeat) return eraseBetween(lane, from, to);
    eraseBetween(lane, from, loop.endBeat);
    eraseBetween(lane, std::nextafter(loop.startBeat, -1.0f), to);
}

void TimelinePanel::setTracks(const std::string& title, std::vector<AutomationLane> lanes, std::vector<TriggerEvent> events) {
    const auto put = [this](const std::vector<AutomationLane>& l, const std::vector<TriggerEvent>& e) {
        mAutomation.lanes = l;
        mAutomation.triggerEvents = e;
        ++mAutomation.edits;
    };
    edit(std::make_unique<LambdaCommand>(title, [put, lanes = std::move(lanes), events = std::move(events)] { put(lanes, events); },
        [put, lanesBefore = mAutomation.lanes, eventsBefore = mAutomation.triggerEvents] { put(lanesBefore, eventsBefore); }));
}

// ── Add lane from Inspector ─────────────────────────────────────────────────

void TimelinePanel::addLaneForPort(const std::string& nodeName, const std::string& portName,
                                    float minVal, float maxVal) {
    // Check if lane already exists
    for (int i = 0; i < static_cast<int>(mAutomation.lanes.size()); ++i) {
        if (mAutomation.lanes[i].nodeName == nodeName && mAutomation.lanes[i].portName == portName) {
            mSelectedLane = i; // Flash/highlight existing
            return;
        }
    }

    AutomationLane lane;
    lane.id = nodeName + "." + portName;
    lane.nodeName = nodeName;
    lane.portName = portName;
    lane.displayName = nodeName + " / " + portName;
    lane.hue = std::fmod(mAutomation.lanes.size() * 0.125f, 1.0f);
    lane.minVal = minVal;
    lane.maxVal = maxVal;
    edit(std::make_unique<AddLaneCommand>(&mAutomation, lane), true);
}

// ── Record value ────────────────────────────────────────────────────────────

void TimelinePanel::recordValue(const std::string& nodeName, const std::string& portName,
                                 float value, float currentBeat) {
    if (!mRecording) return;
    const auto lane = std::find_if(mAutomation.lanes.begin(), mAutomation.lanes.end(), [&](const AutomationLane& l) {
        return l.armed && l.nodeName == nodeName && l.portName == portName;
    });
    if (lane == mAutomation.lanes.end()) return;
    endDrag();          // un point noté change le rang de ceux que la souris tient

    Keyframe point;
    point.beat = currentBeat;
    point.value = value;
    const auto [last, first] = mLastRecorded.try_emplace(lane->id, point);
    if (!first) {
        if (std::abs(value - last->second.value) < 0.004f * (lane->maxVal - lane->minVal)) return;
        // En pause, le temps n'avance pas : la commande qui bouge encore corrige son point.
        if (last->second.beat == currentBeat) std::erase(lane->keyframes, last->second);
        if (mRecordReplace) {
            // Tant que la commande n'a pas bougé, elle gardait sa valeur.
            constexpr float kInstant = 0.05f;
            eraseSince(*lane, last->second.beat, currentBeat);
            if (Keyframe held = last->second; currentBeat - held.beat > 2.0f * kInstant) {
                held.beat = currentBeat - kInstant;
                AutomationData::insertKeyframe(*lane, held);
            }
        }
        last->second = point;
    }
    AutomationData::insertKeyframe(*lane, point);
    ++mAutomation.edits;
}

} // namespace bbfx
