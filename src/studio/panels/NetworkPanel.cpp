#include "NetworkPanel.h"
#include "PanelText.h"
#include "../../core/Language.h"
#include "../CommandPort.h"
#include "../SettingsManager.h"
#include "../SharedShow.h"
#include "../assistant/Channel.h"
#include "../../core/Transport.h"
#include "../../core/Version.h"

#include <imgui.h>
#include <imgui_stdlib.h>

#include <algorithm>
#include <cmath>
#include <ctime>

namespace bbfx {

static constexpr ImVec4 kGood{0.45f, 0.9f, 0.55f, 1.0f}, kBad{1.0f, 0.55f, 0.35f, 1.0f};
static constexpr std::size_t kShortestPassword = 8;

template <class Change> static void changeSettings(Change change) {
    auto settings = SettingsManager::instance().get();
    change(settings);
    SettingsManager::instance().set(settings);
    SettingsManager::instance().save();
}

void NetworkPanel::note(const std::string& text) {
    char hour[16] = {};
    const std::time_t now = std::time(nullptr);
    std::strftime(hour, sizeof hour, "%H:%M:%S  ", std::localtime(&now));
    mNotes.push_back(hour + text);
    if (mNotes.size() > 100) mNotes.pop_front();
}

void NetworkPanel::render(bool* open) {
    auto& link = mShow.getLink();
    if (!*open) {
        if (std::exchange(mLooking, false)) link.look(false);
        return;
    }
    ImGui::SetNextWindowSize({560, 620}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_FirstUseEver, {0.5f, 0.5f});
    if (ImGui::Begin(trLabel("Network"), open)) {
        ImGui::SeparatorText(tr("One show on several PCs"));
        if (link.getRole() == ShowLink::Role::Leader) renderLeader();
        else if (link.getRole() == ShowLink::Role::Follower) renderFollower();
        else renderAlone();
        ImGui::Spacing();
        ImGui::SeparatorText(tr("Commands from other PCs"));
        renderCommands();
        renderPrograms();
        ImGui::Spacing();
        ImGui::SeparatorText(tr("What happened"));
        if (ImGui::BeginChild("##notes", {0, 0}, ImGuiChildFlags_Borders)) {
            for (const auto& line : mNotes) ImGui::TextWrapped("%s", line.c_str());
            if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY()) ImGui::SetScrollHereY(1.0f);
        }
        ImGui::EndChild();
    }
    ImGui::End();
}

void NetworkPanel::renderAlone() {
    auto& link = mShow.getLink();
    link.look(mLooking = true);
    if (!std::exchange(mNamed, true)) mName = link.getName();
    ImGui::SetNextItemWidth(220);
    if (ImGui::InputText(trLabel("Name of this PC"), &mName)) link.setName(mName.empty() ? "BBFx" : mName);
    if (ImGui::IsItemDeactivatedAfterEdit()) changeSettings([this](Settings& s) { s.showName = mName; });
    ImGui::Spacing();

    if (ImGui::Button(trLabel("Lead the show"))) link.lead();
    ImGui::SameLine();
    quietText(tr("The other PCs follow this one: tempo, section, scene, chords, PANIC"));
    ImGui::Spacing();

    ImGui::TextUnformatted(tr("Or follow another PC:"));
    ImGui::SetNextItemWidth(wideEnough(tr("shown by the leader"), 140));
    ImGui::InputTextWithHint(trLabel("Code"), tr("shown by the leader"), &mCode, ImGuiInputTextFlags_CharsUppercase);
    const auto found = link.getFound();
    bool any = false;
    for (const auto& one : found) {
        if (one.identity.empty()) continue;
        any = true;
        ImGui::PushID(one.identity.c_str());
        const bool same = one.version == BBFX_VERSION_STRING, known = link.knows(one.identity);
        ImGui::BeginDisabled(!same || (!known && mCode.empty()));
        if (ImGui::Button(trLabel("Follow"))) link.join(one.address, known ? "" : mCode);
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::Text("%s", one.name.c_str());
        ImGui::SameLine();
        if (!same) ImGui::TextColored(kBad, tr("BBFx %s: install the same version on both"), one.version.c_str());
        else ImGui::TextDisabled("%s%s", one.address.c_str(), known ? tr(", already paired") : "");
        ImGui::PopID();
    }
    if (!any) ImGui::TextDisabled(tr("Looking for a show on this network..."));
    ImGui::SetNextItemWidth(140);
    ImGui::InputTextWithHint(trLabel("Address"), "192.168.1.20", &mAddress);
    ImGui::SameLine();
    ImGui::BeginDisabled(mAddress.empty());
    if (ImGui::Button(trLabel("Follow this address"))) link.join(mAddress, mCode);
    ImGui::EndDisabled();
    if (!link.getError().empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, kBad);
        ImGui::TextWrapped("%s", link.getError().c_str());
        ImGui::PopStyleColor();
    }
    if (const auto count = link.getFriendCount()) {
        ImGui::TextDisabled("%s", trCounted(static_cast<long long>(count), "%d PC paired with this one", "%d PCs paired with this one").c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton(trLabel("Forget them"))) link.forgetAll();
    }
}

void NetworkPanel::renderLeader() {
    auto& link = mShow.getLink();
    ImGui::TextUnformatted(tr("This PC leads. On the others, open this window and type:"));
    ImGui::PushFont(nullptr, ImGui::GetFontSize() * 2.6f);
    ImGui::TextColored({1.0f, 0.85f, 0.4f, 1.0f}, "%s", link.getCode().c_str());
    ImGui::PopFont();
    const auto guests = link.getGuests();
    ImGui::Text(tr("%d of %d PCs follow"), static_cast<int>(guests.size()), ShowLink::kMostGuests);
    if (!guests.empty() && ImGui::BeginTable("##guests", 5, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH)) {
        for (const char* title : {trLater("Name"), trLater("Address"), trLater("Network"), trLater("Beat"), ""}) ImGui::TableSetupColumn(trLabel(title));
        ImGui::TableHeadersRow();
        for (const auto& guest : guests) {
            ImGui::PushID(guest.client);
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(guest.name.c_str());
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(guest.address.c_str());
            ImGui::TableNextColumn();
            ImGui::Text(tr("%.1f ms"), guest.roundTrip * 1000.0);
            ImGui::TableNextColumn();
            ImGui::TextColored(std::abs(guest.error) < 0.005 ? kGood : kBad, tr("%+.1f ms"), guest.error * 1000.0);
            ImGui::TableNextColumn();
            if (ImGui::SmallButton(trLabel("Disconnect"))) link.dismiss(guest.client);
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    ImGui::TextUnformatted(tr("Faders they also receive:"));
    for (std::size_t i = 0; i < mShow.faders.size(); ++i) {
        const auto number = std::to_string(i + 1);
        sameLineIfFits(ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x + ImGui::CalcTextSize(number.c_str()).x);
        ImGui::Checkbox(number.c_str(), &mShow.faders[i]);
    }
    if (ImGui::Button(trLabel("Stop leading"))) link.stop();
}

void NetworkPanel::renderFollower() {
    auto& link = mShow.getLink();
    if (link.isLinked()) {
        ImGui::TextColored(kGood, tr("Following %s"), link.getLeaderName().c_str());
        ImGui::Text(tr("Network %.1f ms, beat %+.1f ms"), link.getRoundTrip() * 1000.0, Transport::instance().getError() * 1000.0);
    } else if (Transport::instance().isFollowing()) {
        ImGui::TextColored(kBad, tr("Connection lost: the show goes on at the same tempo."));
        ImGui::TextUnformatted(tr("BBFx joins again by itself as soon as the network is back."));
    } else {
        ImGui::TextUnformatted(tr("Joining the show..."));
    }
    if (ImGui::Button(trLabel("Stop following"))) link.stop();
}

void NetworkPanel::renderPrograms() {
    if (!mPrograms || (!mPrograms->isOpen() && mPrograms->journal().empty())) return;
    ImGui::Spacing();
    ImGui::SeparatorText(tr("What AI programs asked for"));
    quietText(mPrograms->isOpen() ? tr("Open to this PC only, never to the network.") : tr("Closed: no AI program can come in."));
    const auto& asked = mPrograms->journal();
    if (asked.empty()) return;
    const float line = ImGui::GetTextLineHeightWithSpacing();
    if (ImGui::BeginChild("##programs", {0.0f, line * std::min<float>(static_cast<float>(asked.size()), 6.0f) + ImGui::GetStyle().WindowPadding.y * 2.0f}, ImGuiChildFlags_Borders)) {
        for (const auto& one : asked) {
            const std::string text = one.at + "  " + one.client + "  " + one.tool;
            ImGui::TextUnformatted(text.c_str());
            ImGui::SameLine();
            ImGui::TextDisabled("%s", fitText(one.outcome, ImGui::GetContentRegionAvail().x).c_str());
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", one.outcome.c_str());
        }
        if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY()) ImGui::SetScrollHereY(1.0f);
    }
    ImGui::EndChild();
    ImGui::PushTextWrapPos(0.0f);      // un dossier au nom long passe à la ligne
    ImGui::TextDisabled("%s", trWith("Everything is kept for 14 days in {}", mPrograms->journalFile().parent_path().string()).c_str());
    ImGui::PopTextWrapPos();
}

void NetworkPanel::renderCommands() {
    const auto& settings = SettingsManager::instance().get();
    const auto apply = [this] {
        const auto& s = SettingsManager::instance().get();
        if (!mPort.apply({s.commandPortEnabled, s.remoteCommands, s.remoteFullAccess, DoorLock::fromText(s.remoteKey)}))
            note(tr("Port 33195 is used by another program"));
    };
    const bool hasPassword = DoorLock::fromText(settings.remoteKey).has_value();
    bool on = settings.remoteCommands;
    ImGui::BeginDisabled(!hasPassword);
    if (ImGui::Checkbox(trLabel("Let other PCs send commands (port 33195)"), &on)) {
        changeSettings([on](Settings& s) { s.remoteCommands = on; });
        apply();
    }
    ImGui::EndDisabled();
    // L'état réel, pas le réglage : un autre programme peut tenir le port.
    if (settings.remoteCommands && hasPassword && !mPort.isRemote()) {
        ImGui::TextColored({1.0f, 0.45f, 0.4f, 1.0f}, "%s", tr("Port 33195 is used by another program"));
        ImGui::SameLine();
        if (ImGui::SmallButton(trLabel("Try again"))) apply();
    }
    ImGui::SetNextItemWidth(wideEnough(hasPassword ? tr("a new password") : tr("choose a password first"), 220));
    ImGui::InputTextWithHint("##password", hasPassword ? tr("a new password") : tr("choose a password first"), &mPassword, ImGuiInputTextFlags_Password);
    ImGui::SameLine();
    ImGui::BeginDisabled(mPassword.size() < kShortestPassword);
    if (ImGui::Button(trLabel("Set the password"))) {
        const std::string key = DoorLock::forPassword(mPassword).toText();
        changeSettings([&key](Settings& s) { s.remoteKey = key; });
        mPassword.clear();
        note(tr("New password set for other PCs"));
        apply();
    }
    ImGui::EndDisabled();
    if (!mPassword.empty() && mPassword.size() < kShortestPassword) ImGui::TextDisabled(tr("At least %d characters"), static_cast<int>(kShortestPassword));
    quietText(tr("They can play and adjust the show. They cannot open files or start programs."));

    bool full = settings.remoteFullAccess;
    if (ImGui::Checkbox(trLabel("Full access"), &full)) {
        if (full) ImGui::OpenPopup("Full access for other PCs");
        else {
            changeSettings([](Settings& s) { s.remoteFullAccess = false; });
            apply();
        }
    }
    if (ImGui::BeginPopupModal(trLabel("Full access for other PCs"), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextUnformatted(tr("Anyone who has the password will be able to read, change and delete\n"
                               "files on this PC, and to start any program. Only do this on a network\n"
                               "where you know every PC."));
        ImGui::Spacing();
        if (wideButton(trLabel("Keep it limited"), 160.0f)) ImGui::CloseCurrentPopup();
        ImGui::SetItemDefaultFocus();
        ImGui::SameLine();
        if (wideButton(trLabel("Give full access"), 160.0f)) {
            changeSettings([](Settings& s) { s.remoteFullAccess = true; });
            apply();
            note(tr("Other PCs now have full access"));
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    for (const auto& visitor : mPort.getVisitors()) {
        ImGui::PushID(visitor.client);
        if (ImGui::SmallButton(trLabel("Disconnect"))) mPort.dismiss(visitor.client);
        ImGui::SameLine();
        ImGui::Text("%s", visitor.local ? tr("A program on this PC") : visitor.address.c_str());
        if (!visitor.inside) {
            ImGui::SameLine();
            ImGui::TextDisabled(tr("has not given the password yet"));
        }
        ImGui::PopID();
    }
}

} // namespace bbfx
