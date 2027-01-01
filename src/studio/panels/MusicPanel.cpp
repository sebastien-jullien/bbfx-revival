#include "MusicPanel.h"
#include "PanelText.h"
#include "../../core/Language.h"

#include "ScoreTrack.h"
#include "../commands/CommandManager.h"
#include "../../audio/Music.h"
#include "../../audio/Sound.h"
#include "../../core/PrimitiveNodes.h"
#include "../../core/Transport.h"

#include <nlohmann/json.hpp>
#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <memory>

namespace bbfx {

void MusicPanel::correct(const char* title, double bpm, double firstBeat) {
    if (bpm < 20.0 || bpm > 400.0) return;
    CommandManager::instance().execute(std::make_unique<LambdaCommand>(title,
        [bpm, firstBeat] { Music::instance().setGrid(bpm, firstBeat); },
        [before = Music::instance().getGrid()] { Music::instance().putGrid(before); }));
}

void MusicPanel::tap(double seconds) {
    if (!mTaps.empty() && (seconds <= mTaps.back() || seconds - mTaps.back() > 2.5)) {
        mTaps.clear();
        mTapped.reset();
    }
    mTaps.push_back(seconds);
    if (mTaps.size() < 4) return;
    // Droite la plus proche des coups : un seul coup mal placé ne fausse pas le tempo.
    const double n = static_cast<double>(mTaps.size());
    double sumI = 0, sumT = 0, sumII = 0, sumIT = 0;
    for (std::size_t i = 0; i < mTaps.size(); ++i) {
        const double x = static_cast<double>(i);
        sumI += x; sumT += mTaps[i]; sumII += x * x; sumIT += x * mTaps[i];
    }
    const double beat = (n * sumIT - sumI * sumT) / (n * sumII - sumI * sumI);
    const double bar = 4.0 * beat, first = std::fmod((sumT - beat * sumI) / n, bar);
    // Une série de coups, une seule annulation : la correction du coup d'avant laisse sa place.
    auto& history = CommandManager::instance();
    if (mTapped && history.revision() == mTapped->second) history.withdraw(mTapped->first);
    const auto before = history.revision();
    correct(tr("Tapped tempo"), 60.0 / beat, first < 0.0 ? first + bar : first);
    mTapped.emplace(before, history.revision());
}

/// « verse » devient « Verse », le nom que portera la section.
static std::string titled(std::string kind) {
    if (!kind.empty()) kind[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(kind[0])));
    return kind;
}

void MusicPanel::useProposedSections() {
    static const std::vector<std::pair<std::string, float>> hues = {
        {"intro", 0.55f}, {"verse", 0.38f}, {"build", 0.12f}, {"drop", 0.98f}, {"break", 0.7f}, {"outro", 0.6f}};
    const auto& proposed = Music::instance().getMap().sections;
    ScoreTrack::edit(tr("Sections of the track"), [&](Score& score) {
        score.sections.clear();
        for (const auto& part : proposed) {
            ScoreSection section;
            section.name = titled(part.kind);
            section.bar = part.bar;
            section.bars = part.bars;
            for (const auto& [kind, hue] : hues) if (kind == part.kind) section.hue = hue;
            score.insert(std::move(section));
        }
    });
}

/// Le micro du projet, avec ce que BBFx y entend.
void MusicPanel::renderMicrophone() {
    auto& music = Music::instance();
    bool live = music.isLive();
    if (ImGui::Checkbox(trLabel("Listen to the microphone"), &live))
        CommandManager::instance().execute(std::make_unique<LambdaCommand>(live ? tr("Listen to the microphone") : tr("Leave the microphone"),
            [live] { Music::instance().setLive(live); }, [live] { Music::instance().setLive(!live); }));
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("For a live show: everything that moves with the music follows what the microphone hears.\nA track that plays comes first."));
    if (!live) return;
    if (const auto why = music.getLiveError(); !why.empty()) { ImGui::TextColored({1.0f, 0.75f, 0.3f, 1.0f}, "%s", why.c_str()); return; }
    const auto& sound = Sound::instance();
    ImGui::PlotHistogram("##bands", sound.getBands().data(), Sound::kBands, 0, nullptr, 0.0f, 1.0f, {-1.0f, 40.0f});
}

void MusicPanel::render() {
    if (!ImGui::Begin(trLabel("Music"))) { ImGui::End(); return; }
    auto& music = Music::instance();
    auto& player = music.getPlayer();
    const auto touched = [] { if (ImGui::IsItemDeactivatedAfterEdit()) CommandManager::instance().touch(); };

    if (ImGui::Button(music.getPath().empty() ? trLabel("Choose a track...") : trLabel("Change the track...")) && onChoose) onChoose();
    renderMicrophone();
    if (music.getPath().empty()) {
        ImGui::TextWrapped(tr("WAV, FLAC, MP3 or Ogg. You can also drop the file on the Studio.\n"
                           "BBFx finds the tempo, the drums and the parts of the track, and the whole show follows it."));
        ImGui::End();
        return;
    }
    if (ImGui::Button(trLabel("Remove"))) {
        const auto before = music.toJson();
        CommandManager::instance().execute(std::make_unique<LambdaCommand>(tr("Remove the track"),
            [] { Music::instance().unload(); }, [before] { Music::instance().fromJson(before); }));
        ImGui::End();
        return;
    }
    ImGui::TextUnformatted(std::filesystem::path(music.getPath()).filename().string().c_str());
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", music.getPath().c_str());
    if (!music.getError().empty()) ImGui::TextColored({1.0f, 0.45f, 0.4f, 1.0f}, "%s", music.getError().c_str());
    if (!player.getError().empty()) ImGui::TextColored({1.0f, 0.75f, 0.3f, 1.0f}, tr("No sound: %s"), player.getError().c_str());
    if (!music.isReady()) {
        ImGui::TextDisabled(music.isLoading() ? tr("Loading...") : tr("The file is missing"));
        ImGui::End();
        return;
    }
    if (!music.isAnalyzed()) ImGui::ProgressBar(music.getProgress(), {-1, 0}, tr("Listening to the track..."));

    const auto& map = music.getMap();
    const double at = music.getSeconds(), beat = map.beatAt(at);
    auto& transport = Transport::instance();
    if (wideButton(transport.isPaused() ? trLabel("Play") : trLabel("Pause"), 60.0f)) transport.setPaused(!transport.isPaused());
    ImGui::SameLine();
    ImGui::Text("%d:%05.2f / %d:%02d", static_cast<int>(std::max(0.0, at)) / 60, std::fmod(std::max(0.0, at), 60.0),
                static_cast<int>(map.duration) / 60, static_cast<int>(map.duration) % 60);

    ImGui::SetNextItemWidth(-wideEnough(tr("Delay (ms)"), 90.0f));
    float volume = player.getVolume();
    if (ImGui::SliderFloat(trLabel("Volume"), &volume, 0.0f, 1.0f, "%.2f")) player.setVolume(volume);
    touched();
    ImGui::SetNextItemWidth(-wideEnough(tr("Delay (ms)"), 90.0f));
    float latency = player.getLatency();
    if (ImGui::SliderFloat(trLabel("Delay (ms)"), &latency, -200.0f, 200.0f, "%.0f")) player.setLatency(latency);
    touched();
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip(tr("Positive: the picture waits for the sound (large hall, slow speakers).\nNegative: the picture comes first (slow projector).\nSound card: about %.0f ms, already counted."), player.getOutputLatency());

    ImGui::SeparatorText(tr("Grid"));
    ImGui::BeginDisabled(music.isLoading());        // la vraie grille arrive avec l'analyse
    // Quatre lampes au rythme de la grille : elles doivent battre avec le morceau.
    auto* draw = ImGui::GetWindowDrawList();
    const ImVec2 lamps = ImGui::GetCursorScreenPos();
    const int inBar = static_cast<int>(std::floor(beat)) & 3;
    const double since = beat - std::floor(beat);
    for (int i = 0; i < 4; ++i) {
        const float lit = i == inBar && beat >= 0.0 ? static_cast<float>(1.0 - since) : 0.0f;
        const ImVec4 colour = i == 0 ? ImVec4(1.0f, 0.55f, 0.1f, 0.2f + 0.8f * lit) : ImVec4(0.2f, 0.8f, 1.0f, 0.2f + 0.8f * lit);
        draw->AddCircleFilled({lamps.x + 12.0f + i * 26.0f, lamps.y + 11.0f}, 9.0f, ImGui::ColorConvertFloat4ToU32(colour));
    }
    ImGui::Dummy({110.0f, 22.0f});
    ImGui::SameLine();
    ImGui::Text(tr("Bar %d"), beat < 0.0 ? 0 : static_cast<int>(beat) / 4 + 1);

    static double bpm = 120.0;
    ImGui::SetNextItemWidth(wideEnough("400.00", 0.0f) + 2.0f * (ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x));
    ImGui::InputDouble("BPM", &bpm, 0.1, 1.0, "%.2f");
    if (ImGui::IsItemDeactivatedAfterEdit() && bpm >= 20.0 && bpm <= 400.0) correct(tr("Tempo of the track"), bpm, map.firstBeat);
    else if (!ImGui::IsItemActive()) bpm = map.bpm;
    sameLineIfFits("x2");
    // Un tempo va de 20 à 400 ; en pause, les coups tombent tous au même endroit du morceau.
    ImGui::BeginDisabled(map.bpm > 200.0);
    if (ImGui::Button("x2")) correct(tr("Double the tempo"), map.bpm * 2.0, map.firstBeat);
    ImGui::EndDisabled();
    sameLineIfFits("/2");
    ImGui::BeginDisabled(map.bpm < 40.0);
    if (ImGui::Button("/2")) correct(tr("Halve the tempo"), map.bpm / 2.0, map.firstBeat);
    ImGui::EndDisabled();
    sameLineIfFits(trLabel("Tap"));
    ImGui::BeginDisabled(transport.isPaused());
    if (ImGui::Button(trLabel("Tap"))) tap(at);
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip(tr("Tap along, starting on the first beat of a bar.\nThe grid follows from the fourth tap."));

    const double length = 60.0 / map.bpm;
    const auto shift = [&](const char* label, double seconds, const char* tip) {
        if (ImGui::Button(trLabel(label))) correct(tr("Move the grid"), map.bpm, map.firstBeat + seconds);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tr(tip));
    };
    shift(trLater("-1 beat"), -length, trLater("Every beat of the grid comes one beat earlier"));
    sameLineIfFits("-10 ms");
    shift("-10 ms", -0.01, trLater("The grid comes a little earlier"));
    sameLineIfFits("+10 ms");
    shift("+10 ms", 0.01, trLater("The grid comes a little later"));
    sameLineIfFits(trLabel("+1 beat"));
    shift(trLater("+1 beat"), length, trLater("Every beat of the grid comes one beat later"));
    if (ImGui::Button(trLabel("The first bar starts here"))) correct(tr("First bar of the track"), map.bpm, at);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Puts the first beat of bar 1 where the track is now"));

    ImGui::EndDisabled();

    ImGui::SeparatorText(tr("Parts of the track"));
    if (map.sections.empty()) {
        ImGui::TextDisabled(music.isAnalyzed() ? tr("No part found") : "...");
    } else {
        for (const auto& part : map.sections) {
            ImGui::ProgressBar(part.energy, {90, 0}, "");
            ImGui::SameLine();
            ImGui::Text(tr("%s, bars %d to %d"), Language::instance().partName(titled(part.kind)).c_str(), part.bar + 1, part.bar + part.bars);
        }
        if (ImGui::Button(trLabel("Make the sections of the show with them"))) useProposedSections();
    }
    ImGui::End();
}

} // namespace bbfx
