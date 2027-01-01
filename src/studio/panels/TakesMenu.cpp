#include "TakesMenu.h"
#include "../../core/Language.h"
#include "../OpenExternal.h"
#include "../Takes.h"
#include "../../core/UserPaths.h"

#include <imgui.h>

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <format>
#include <functional>
#include <map>
#include <utility>

namespace bbfx {

/// Gestes de la personne : un réglage poussé sans s'arrêter en fait un seul ; ce que BBFx entend ou rejoue n'en est pas.
static long long gesturesOf(const Take& take) {
    using Kind = Take::Kind;
    std::map<std::string, double> last;
    long long count = 0;
    for (const auto& g : take.gestures) {
        if (g.kind == Kind::Sound || g.kind == Kind::Heard || g.kind == Kind::Jump || g.kind == Kind::End) continue;
        const bool slides = g.kind == Kind::Value || g.kind == Kind::Fader || g.kind == Kind::Crossfader;
        const auto [known, first] = last.try_emplace(std::format("{} {} {} {}", static_cast<int>(g.kind), g.port.node, g.port.port, g.slot), g.time);
        if (first || !slides || g.time - known->second > 0.5) ++count;
        known->second = g.time;
    }
    return count;
}

void TakesMenu::refresh() {
    const auto known = std::exchange(mEntries, {});
    std::error_code ec;
    for (std::filesystem::directory_iterator files(UserPaths::documentsDir("recordings"), ec), end; !ec && files != end; files.increment(ec)) {
        if (files->path().extension() != ".bbfx-session") continue;
        std::error_code unread;
        Entry entry;
        entry.file = files->path().string();
        entry.name = files->path().stem().string();
        entry.written = files->last_write_time(unread);
        const auto same = std::ranges::find_if(known, [&](const Entry& e) { return e.file == entry.file && e.written == entry.written; });
        if (same != known.end()) entry = *same;
        mEntries.push_back(std::move(entry));
    }
    // Le nom est une date : la plus récente d'abord.
    std::ranges::sort(mEntries, std::greater{}, &Entry::name);
}

void TakesMenu::follow() {
    if (mReading.valid()) {
        if (mReading.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
        const Entry read = mReading.get();
        for (auto& entry : mEntries)
            if (entry.file == read.file && entry.written == read.written) entry = read;
    }
    const auto next = std::ranges::find_if(mEntries, [](const Entry& e) { return e.seconds < 0 && e.error.empty(); });
    if (next == mEntries.end()) return;
    mReading = std::async(std::launch::async, [entry = *next]() mutable {
        try {
            const auto take = Take::read(entry.file);
            entry.gestures = gesturesOf(take);
            entry.seconds = static_cast<int>(take.seconds());
        } catch (const std::exception& e) {
            entry.error = *e.what() ? e.what() : "?";
        }
        return entry;
    });
}

void TakesMenu::render() {
    if (mTakes.isPlaying()) {
        const int at = static_cast<int>(mTakes.getTime()), all = static_cast<int>(mTakes.getTake().seconds());
        ImGui::TextColored({0.45f, 0.8f, 1.0f, 1.0f}, tr("Take %d:%02d / %d:%02d"), at / 60, at % 60, all / 60, all % 60);
        ImGui::SameLine();
        if (ImGui::SmallButton(trLabel("Stop take"))) mTakes.stop();
        return;
    }
    if (ImGui::Button(trLabel("Takes"))) {
        refresh();
        ImGui::OpenPopup("##takes");
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("What you played with REC: play it again, make a video of it, or turn it into tracks"));
    const float em = ImGui::GetFontSize();      // la date, qui distingue les prises, reste lisible en grands caractères
    ImGui::SetNextWindowSizeConstraints({em * 30.0f, 0.0f}, {em * 46.0f, em * 30.0f});
    if (!ImGui::BeginPopup("##takes")) return;
    follow();
    if (mEntries.empty()) ImGui::TextDisabled(tr("Nothing recorded yet: press REC, play, press REC again."));
    if (!mEntries.empty() && ImGui::BeginTable("##list", 3, ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg, {0, std::min(em * 25.0f, (ImGui::GetFrameHeightWithSpacing() + 4.0f) * static_cast<float>(mEntries.size()) + 6.0f)})) {
        ImGui::TableSetupColumn(trLabel("name"), ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn(trLabel("about"), ImGuiTableColumnFlags_WidthFixed);
        ImGui::TableSetupColumn(trLabel("do"), ImGuiTableColumnFlags_WidthFixed);
        for (const auto& entry : mEntries) {
            ImGui::PushID(entry.file.c_str());
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(entry.name.c_str());
            ImGui::TableNextColumn();
            if (!entry.error.empty()) ImGui::TextDisabled("%s", entry.error.c_str());
            else if (entry.seconds < 0) ImGui::TextDisabled("%s", tr("Reading..."));
            else ImGui::TextDisabled("%d:%02d, %s", entry.seconds / 60, entry.seconds % 60, trCounted(entry.gestures, "%d gesture", "%d gestures").c_str());
            ImGui::TableNextColumn();
            const auto action = [&](const char* label, const char* help, const std::function<void(const std::string&)>& run) {
                if (ImGui::SmallButton(trLabel(label)) && run) {
                    run(entry.file);
                    ImGui::CloseCurrentPopup();
                }
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tr(help));
                ImGui::SameLine();
            };
            action(trLater("Play"), trLater("Play it again, exactly as it was"), onPlay);
            action(trLater("Video"), trLater("Make a video of it, with the music"), onVideo);
            action(trLater("Tracks"), trLater("Turn it into tracks of the timeline, to correct them"), onTracks);
            ImGui::NewLine();
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    ImGui::Separator();
    if (ImGui::SmallButton(trLabel("Open folder"))) openFolder(UserPaths::documentsDir("recordings").string());
    ImGui::EndPopup();
}

} // namespace bbfx
