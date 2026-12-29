#include "TakesMenu.h"
#include "../../core/Language.h"
#include "../OpenExternal.h"
#include "../Takes.h"
#include "../../core/UserPaths.h"

#include <imgui.h>

#include <algorithm>
#include <cstdio>
#include <filesystem>

namespace bbfx {

void TakesMenu::refresh() {
    mEntries.clear();
    std::error_code ec;
    for (const auto& item : std::filesystem::directory_iterator(UserPaths::documentsDir("recordings"), ec)) {
        if (item.path().extension() != ".bbfx-session") continue;
        Entry entry{item.path().string(), item.path().stem().string(), {}};
        try {
            const auto take = Take::read(entry.file);
            char text[48];
            const int seconds = static_cast<int>(take.seconds());
            std::snprintf(text, sizeof(text), "%d:%02d, %d gestures", seconds / 60, seconds % 60, static_cast<int>(take.gestures.size()) - 1);
            entry.about = text;
        } catch (const std::exception& e) {
            entry.about = e.what();
        }
        mEntries.push_back(std::move(entry));
    }
    // Le nom est une date : la plus récente d'abord.
    std::sort(mEntries.begin(), mEntries.end(), [](const Entry& a, const Entry& b) { return a.name > b.name; });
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
    ImGui::SetNextWindowSizeConstraints({420, 0}, {640, 420});
    if (!ImGui::BeginPopup("##takes")) return;
    if (mEntries.empty()) ImGui::TextDisabled(tr("Nothing recorded yet: press REC, play, press REC again."));
    if (!mEntries.empty() && ImGui::BeginTable("##list", 3, ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg, {0, std::min(360.0f, 30.0f * static_cast<float>(mEntries.size()) + 6.0f)})) {
        ImGui::TableSetupColumn(trLabel("name"), ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn(trLabel("about"), ImGuiTableColumnFlags_WidthFixed);
        ImGui::TableSetupColumn(trLabel("do"), ImGuiTableColumnFlags_WidthFixed);
        for (const auto& entry : mEntries) {
            ImGui::PushID(entry.file.c_str());
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(entry.name.c_str());
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", entry.about.c_str());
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
