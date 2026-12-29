#include "SetEditorPanel.h"
#include "PanelText.h"
#include "../../core/Language.h"

#include <imgui.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

namespace bbfx {

namespace {

constexpr const char* kTransitions[] = {"cut", "crossfade", "fade_in", "fade_out"};
constexpr const char* kTransitionHelp = trLater(
    "How this segment gives way to the next one:\n"
    "cut: at once\ncrossfade: the last image melts into the next scene\n"
    "fade_in: the next scene comes out of black\nfade_out: this scene goes to black");

bool inputText(const char* label, std::string& text) {
    char buffer[512];
    std::snprintf(buffer, sizeof(buffer), "%s", text.c_str());
    if (!ImGui::InputText(trLabel(label), buffer, sizeof(buffer))) return false;
    text = buffer;
    return true;
}

} // namespace

// ── Lecture ─────────────────────────────────────────────────────────────────

void SetEditorPanel::play(int from) {
    if (mSegments.empty()) return;
    mPlaying = true;
    mLeavingTo = -1;
    enter(std::clamp(from, 0, static_cast<int>(mSegments.size()) - 1), "cut", 0);
}

void SetEditorPanel::start() {
    const bool opens = std::any_of(mSegments.begin(), mSegments.end(), [](const Segment& s) { return !s.source.empty(); });
    if (opens && mHost.leave) mHost.leave([this] { play(mCurrent); });
    else play(mCurrent);
}

void SetEditorPanel::stop() {
    mPlaying = false;
    mElapsed = 0.0;
    mLeavingTo = -1;
    mArrival = 0.0;
    if (mHost.veil) mHost.veil(0.0f, 0.0f);
}

void SetEditorPanel::skipFade() {
    if (!mPlaying) return;
    if (mLeavingTo >= static_cast<int>(mSegments.size())) { stop(); return; }
    if (mLeavingTo >= 0) { enter(mLeavingTo, "cut", 0); return; }
    mArrival = 0.0;
    if (mHost.veil) mHost.veil(0.0f, 0.0f);
}

void SetEditorPanel::enter(int index, const std::string& transition, int beats) {
    const bool melt = transition == "crossfade", fromBlack = transition == "fade_in";
    if (melt && mHost.hold) mHost.hold();
    if (mHost.veil) mHost.veil(melt ? 1.0f : 0.0f, fromBlack ? 1.0f : 0.0f);
    mCurrent = index;
    mElapsed = mArrived = 0.0;
    mLeavingTo = -1;
    mArrival = melt || fromBlack ? std::max(1, beats) : 0.0;
    mArriveFromBlack = fromBlack;
    mWait = 4;
    const auto& segment = mSegments[static_cast<std::size_t>(index)];
    if (mHost.open) mHost.open(segment);
    std::cout << "[SetEditor] Now playing segment " << index + 1 << ": " << segment.name << std::endl;
}

void SetEditorPanel::go(int index) {
    const auto& segment = mSegments[static_cast<std::size_t>(mCurrent)];
    if (segment.transition == "fade_out") {
        mLeavingTo = index;
        mLeft = 0.0;
    } else if (index < static_cast<int>(mSegments.size())) {
        enter(index, segment.transition, segment.transitionBeats);
    } else {
        stop();
        std::cout << "[SetEditor] Set playback finished" << std::endl;
    }
}

void SetEditorPanel::step(int direction) {
    const int next = mCurrent + direction;
    if (next < 0 || next >= static_cast<int>(mSegments.size())) return;
    if (mPlaying) go(next);
    else mCurrent = next;
}

void SetEditorPanel::update(double beats) {
    if (!mPlaying) return;
    if (mCurrent >= static_cast<int>(mSegments.size())) { stop(); return; }
    if (mWait > 0) { --mWait; return; }
    const auto& segment = mSegments[static_cast<std::size_t>(mCurrent)];

    if (mLeavingTo >= 0) {
        const double length = std::max(1, segment.transitionBeats);
        mLeft = std::min(length, mLeft + beats);
        if (mHost.veil) mHost.veil(0.0f, static_cast<float>(mLeft / length));
        // Après le dernier segment, l'image reste noire jusqu'à Stop.
        if (mLeft >= length && mLeavingTo < static_cast<int>(mSegments.size())) enter(mLeavingTo, "fade_out", 0);
        return;
    }
    if (mArrival > 0.0) {
        mArrived = std::min(mArrival, mArrived + beats);
        const float rest = static_cast<float>(1.0 - mArrived / mArrival);
        if (mHost.veil) mHost.veil(mArriveFromBlack ? 0.0f : rest, mArriveFromBlack ? rest : 0.0f);
        if (mArrived >= mArrival) mArrival = 0.0;
    }
    mElapsed += beats;
    // Un fondu au noir se termine avec le segment ; les autres passages commencent au suivant.
    const double length = segment.durationBars * 4.0;
    const double lead = segment.transition == "fade_out" ? std::min<double>(length, std::max(1, segment.transitionBeats)) : 0.0;
    if (mElapsed >= length - lead) go(mCurrent + 1);
}

// ── Panneau ─────────────────────────────────────────────────────────────────

void SetEditorPanel::render() {
    ImGui::Begin(trLabel("Set Editor"));
    ImGui::TextDisabled(tr("VJ Set List"));

    if (ImGui::Button(trLabel("+ Add Segment"))) {
        Segment segment;
        segment.name = trWith("Segment {}", mSegments.size() + 1);
        mSegments.push_back(segment);
    }
    sameLineIfFits(trLabel(mPlaying ? "Stop" : "Play Set"));
    if (!mPlaying) {
        ImGui::BeginDisabled(mSegments.empty());
        if (ImGui::Button(trLabel("Play Set"))) start();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Opens the projects one after the other. What you change while the set plays is not saved."));
        ImGui::EndDisabled();
    } else if (ImGui::Button(trLabel("Stop"))) {
        stop();
    }
    sameLineIfFits(trLabel("Open..."));
    if (ImGui::Button(trLabel("Open...")) && mHost.chooseSet)
        if (const auto path = mHost.chooseSet(false); !path.empty()) loadSet(path);
    sameLineIfFits(trLabel("Save As..."));
    ImGui::BeginDisabled(mSegments.empty());
    if (ImGui::Button(trLabel("Save As...")) && mHost.chooseSet)
        if (const auto path = mHost.chooseSet(true); !path.empty()) saveSet(path);
    ImGui::EndDisabled();

    if (mPlaying && mCurrent < static_cast<int>(mSegments.size())) {
        const auto& segment = mSegments[static_cast<std::size_t>(mCurrent)];
        const bool ended = mLeavingTo == static_cast<int>(mSegments.size()) && mLeft >= std::max(1, segment.transitionBeats);
        ImGui::TextColored({0, 1, 0, 1}, "%s: %s", ended ? tr("FINISHED") : tr("PLAYING"), segment.name.c_str());
        char overlay[64];
        std::snprintf(overlay, sizeof(overlay), tr("Bar %d / %d"), std::min(segment.durationBars, static_cast<int>(mElapsed / 4.0) + 1), segment.durationBars);
        ImGui::ProgressBar(static_cast<float>(std::min(1.0, mElapsed / (segment.durationBars * 4.0))), {-1, 0}, overlay);
        if (mLeavingTo >= 0 || mArrival > 0.0) ImGui::TextColored({1.0f, 0.6f, 0.0f, 1.0f}, tr("Transition"));
    }
    ImGui::Separator();

    for (int i = 0; i < static_cast<int>(mSegments.size()); ++i) {
        const std::size_t count = mSegments.size();
        renderSegment(i);
        if (mSegments.size() != count) break;   // segment supprimé
    }

    if (!mSegments.empty()) {
        ImGui::Separator();
        if (ImGui::Button(trLabel("<< Prev"))) step(-1);
        ImGui::SameLine();
        if (ImGui::Button(trLabel("Next >>"))) step(+1);
    }
    ImGui::End();
    if (!ImGui::IsAnyItemActive()) keep();
}

void SetEditorPanel::renderSegment(int index) {
    auto& segment = mSegments[static_cast<std::size_t>(index)];
    ImGui::PushID(index);
    ImGui::PushStyleColor(ImGuiCol_Text, index != mCurrent ? ImGui::GetStyleColorVec4(ImGuiCol_Text)
                                         : mPlaying ? ImVec4{0.4f, 1.0f, 0.4f, 1.0f} : ImVec4{1.0f, 0.85f, 0.4f, 1.0f});
    const bool open = ImGui::TreeNode("##seg", "%d. %s", index + 1, segment.name.c_str());
    ImGui::PopStyleColor();

    // Glisser une ligne la change de place ; le segment joué reste le même.
    if (ImGui::IsItemActive() && !ImGui::IsItemHovered()) {
        const int next = index + (ImGui::GetMouseDragDelta(0).y < 0.0f ? -1 : 1);
        if (next >= 0 && next < static_cast<int>(mSegments.size())) {
            std::swap(mSegments[static_cast<std::size_t>(index)], mSegments[static_cast<std::size_t>(next)]);
            if (mCurrent == index) mCurrent = next;
            else if (mCurrent == next) mCurrent = index;
            ImGui::ResetMouseDragDelta();
        }
    }
    if (open) {
        ImGui::PushItemWidth(-(ImGui::CalcTextSize(tr("Trans. beats")).x + ImGui::GetStyle().ItemInnerSpacing.x));     // la place du nom le plus long
        inputText(trLater("Name"), segment.name);
        inputText(trLater("Project"), segment.source);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Project to open. Empty: the current scene goes on."));
        ImGui::SameLine();
        if (ImGui::Button("...") && mHost.chooseProject)
            if (const auto path = mHost.chooseProject(); !path.empty()) segment.source = path;
        ImGui::SliderInt(trLabel("Duration (bars)"), &segment.durationBars, 1, 128, "%d", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SliderFloat(trLabel("BPM"), &segment.bpm, 40, 200, "%.1f", ImGuiSliderFlags_AlwaysClamp);
        int kind = static_cast<int>(std::find(std::begin(kTransitions), std::end(kTransitions), segment.transition) - std::begin(kTransitions));
        if (kind == static_cast<int>(std::size(kTransitions))) kind = 0;
        std::string shown;
        for (const char* one : kTransitions) shown += Language::instance().choiceName("Score", one) + '\0';
        if (ImGui::Combo(trLabel("Transition"), &kind, shown.c_str())) segment.transition = kTransitions[kind];
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tr(kTransitionHelp));
        ImGui::SliderInt(trLabel("Trans. beats"), &segment.transitionBeats, 1, 16, "%d", ImGuiSliderFlags_AlwaysClamp);
        char notes[512];
        std::snprintf(notes, sizeof(notes), "%s", segment.notes.c_str());
        if (ImGui::InputTextMultiline(trLabel("Notes"), notes, sizeof(notes), {ImGui::CalcItemWidth(), 40})) segment.notes = notes;
        ImGui::PopItemWidth();
        if (ImGui::Button(trLabel("Delete"))) {
            if (mPlaying && index == mCurrent) stop();
            mSegments.erase(mSegments.begin() + index);
            if (mCurrent > index || mCurrent >= static_cast<int>(mSegments.size())) mCurrent = std::max(0, mCurrent - 1);
            mLeavingTo = -1;
        }
        ImGui::TreePop();
    }
    ImGui::PopID();
}

// ── Fichiers ────────────────────────────────────────────────────────────────

nlohmann::json SetEditorPanel::toJson() const {
    auto segments = nlohmann::json::array();
    for (const auto& s : mSegments)
        segments.push_back({{"name", s.name}, {"source", s.source}, {"duration_bars", s.durationBars}, {"bpm", s.bpm},
                            {"transition", s.transition}, {"transition_beats", s.transitionBeats}, {"notes", s.notes}});
    return {{"version", 1}, {"segments", std::move(segments)}};
}

void SetEditorPanel::fromJson(const nlohmann::json& set) {
    std::vector<Segment> segments;
    for (const auto& s : set.at("segments")) {
        Segment segment;
        segment.name = s.value("name", "Untitled");
        segment.source = s.value("source", "");
        segment.durationBars = std::clamp(s.value("duration_bars", 32), 1, 128);
        segment.bpm = std::clamp(s.value("bpm", 120.0f), 20.0f, 1200.0f);
        segment.transition = s.value("transition", "cut");
        segment.transitionBeats = std::clamp(s.value("transition_beats", 4), 1, 16);
        segment.notes = s.value("notes", "");
        segments.push_back(std::move(segment));
    }
    if (mPlaying) stop();
    mSegments = std::move(segments);
    mCurrent = 0;
}

bool SetEditorPanel::saveSet(const std::string& path) const {
    std::ofstream file(path, std::ios::trunc);
    file << toJson().dump(2);
    file.close();
    if (file.good()) return true;
    std::cerr << "[SetEditor] Cannot write " << path << std::endl;
    return false;
}

bool SetEditorPanel::loadSet(const std::string& path) {
    std::ifstream file(path);
    if (!file) return false;
    try {
        fromJson(nlohmann::json::parse(file));
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[SetEditor] " << path << ": " << e.what() << std::endl;
        return false;
    }
}

void SetEditorPanel::keepIn(const std::string& path) {
    mKeptPath = path;
    std::error_code ec;
    if (std::filesystem::exists(path, ec)) loadSet(path);
    mKept = toJson().dump();
}

void SetEditorPanel::keep() {
    if (mKeptPath.empty()) return;
    auto now = toJson().dump();
    if (now == mKept) return;
    if (saveSet(mKeptPath)) mKept = std::move(now);
}

} // namespace bbfx
