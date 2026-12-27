#include "NetworkPanel.h"
#include "../CommandPort.h"
#include "../SettingsManager.h"
#include "../SharedShow.h"
#include "../../core/Transport.h"
#include "../../core/Version.h"

#include <imgui.h>
#include <imgui_stdlib.h>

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
    std::tm local{};
    localtime_s(&local, &now);
    std::strftime(hour, sizeof hour, "%H:%M:%S  ", &local);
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
    if (ImGui::Begin("Network", open)) {
        ImGui::SeparatorText("One show on several PCs");
        if (link.getRole() == ShowLink::Role::Leader) renderLeader();
        else if (link.getRole() == ShowLink::Role::Follower) renderFollower();
        else renderAlone();
        ImGui::Spacing();
        ImGui::SeparatorText("Commands from other PCs");
        renderCommands();
        ImGui::Spacing();
        ImGui::SeparatorText("What happened");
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
    if (ImGui::InputText("Name of this PC", &mName)) link.setName(mName.empty() ? "BBFx" : mName);
    if (ImGui::IsItemDeactivatedAfterEdit()) changeSettings([this](Settings& s) { s.showName = mName; });
    ImGui::Spacing();

    if (ImGui::Button("Lead the show")) link.lead();
    ImGui::SameLine();
    ImGui::TextDisabled("The other PCs follow this one: tempo, section, scene, chords, PANIC");
    ImGui::Spacing();

    ImGui::TextUnformatted("Or follow another PC:");
    ImGui::SetNextItemWidth(140);
    ImGui::InputTextWithHint("Code", "shown by the leader", &mCode, ImGuiInputTextFlags_CharsUppercase);
    const auto found = link.getFound();
    bool any = false;
    for (const auto& one : found) {
        if (one.identity.empty()) continue;
        any = true;
        ImGui::PushID(one.identity.c_str());
        const bool same = one.version == BBFX_VERSION_STRING, known = link.knows(one.identity);
        ImGui::BeginDisabled(!same || (!known && mCode.empty()));
        if (ImGui::Button("Follow")) link.join(one.address, known ? "" : mCode);
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::Text("%s", one.name.c_str());
        ImGui::SameLine();
        if (!same) ImGui::TextColored(kBad, "BBFx %s: install the same version on both", one.version.c_str());
        else ImGui::TextDisabled("%s%s", one.address.c_str(), known ? ", already paired" : "");
        ImGui::PopID();
    }
    if (!any) ImGui::TextDisabled("Looking for a show on this network...");
    ImGui::SetNextItemWidth(140);
    ImGui::InputTextWithHint("Address", "192.168.1.20", &mAddress);
    ImGui::SameLine();
    ImGui::BeginDisabled(mAddress.empty());
    if (ImGui::Button("Follow this address")) link.join(mAddress, mCode);
    ImGui::EndDisabled();
    if (!link.getError().empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, kBad);
        ImGui::TextWrapped("%s", link.getError().c_str());
        ImGui::PopStyleColor();
    }
    if (const auto count = link.getFriendCount()) {
        ImGui::TextDisabled("%d PC paired with this one", static_cast<int>(count));
        ImGui::SameLine();
        if (ImGui::SmallButton("Forget them")) link.forgetAll();
    }
}

void NetworkPanel::renderLeader() {
    auto& link = mShow.getLink();
    ImGui::TextUnformatted("This PC leads. On the others, open this window and type:");
    ImGui::PushFont(nullptr, ImGui::GetFontSize() * 2.6f);
    ImGui::TextColored({1.0f, 0.85f, 0.4f, 1.0f}, "%s", link.getCode().c_str());
    ImGui::PopFont();
    const auto guests = link.getGuests();
    ImGui::Text("%d of %d PCs follow", static_cast<int>(guests.size()), ShowLink::kMostGuests);
    if (!guests.empty() && ImGui::BeginTable("##guests", 5, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH)) {
        for (const char* title : {"Name", "Address", "Network", "Beat", ""}) ImGui::TableSetupColumn(title);
        ImGui::TableHeadersRow();
        for (const auto& guest : guests) {
            ImGui::PushID(guest.client);
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(guest.name.c_str());
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(guest.address.c_str());
            ImGui::TableNextColumn();
            ImGui::Text("%.1f ms", guest.roundTrip * 1000.0);
            ImGui::TableNextColumn();
            ImGui::TextColored(std::abs(guest.error) < 0.005 ? kGood : kBad, "%+.1f ms", guest.error * 1000.0);
            ImGui::TableNextColumn();
            if (ImGui::SmallButton("Disconnect")) link.dismiss(guest.client);
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    ImGui::TextUnformatted("Faders they also receive:");
    for (std::size_t i = 0; i < mShow.faders.size(); ++i) {
        ImGui::SameLine();
        ImGui::Checkbox(std::to_string(i + 1).c_str(), &mShow.faders[i]);
    }
    if (ImGui::Button("Stop leading")) link.stop();
}

void NetworkPanel::renderFollower() {
    auto& link = mShow.getLink();
    if (link.isLinked()) {
        ImGui::TextColored(kGood, "Following %s", link.getLeaderName().c_str());
        ImGui::Text("Network %.1f ms, beat %+.1f ms", link.getRoundTrip() * 1000.0, Transport::instance().getError() * 1000.0);
    } else if (Transport::instance().isFollowing()) {
        ImGui::TextColored(kBad, "Connection lost: the show goes on at the same tempo.");
        ImGui::TextUnformatted("BBFx joins again by itself as soon as the network is back.");
    } else {
        ImGui::TextUnformatted("Joining the show...");
    }
    if (ImGui::Button("Stop following")) link.stop();
}

void NetworkPanel::renderCommands() {
    const auto& settings = SettingsManager::instance().get();
    const auto apply = [this] {
        const auto& s = SettingsManager::instance().get();
        if (!mPort.apply({s.commandPortEnabled, s.remoteCommands, s.remoteFullAccess, DoorLock::fromText(s.remoteKey)}))
            note("Port 33195 is used by another program");
    };
    const bool hasPassword = DoorLock::fromText(settings.remoteKey).has_value();
    bool on = settings.remoteCommands;
    ImGui::BeginDisabled(!hasPassword);
    if (ImGui::Checkbox("Let other PCs send commands (port 33195)", &on)) {
        changeSettings([on](Settings& s) { s.remoteCommands = on; });
        apply();
    }
    ImGui::EndDisabled();
    ImGui::SetNextItemWidth(220);
    ImGui::InputTextWithHint("##password", hasPassword ? "a new password" : "choose a password first", &mPassword, ImGuiInputTextFlags_Password);
    ImGui::SameLine();
    ImGui::BeginDisabled(mPassword.size() < kShortestPassword);
    if (ImGui::Button("Set the password")) {
        const std::string key = DoorLock::forPassword(mPassword).toText();
        changeSettings([&key](Settings& s) { s.remoteKey = key; });
        mPassword.clear();
        note("New password set for other PCs");
        apply();
    }
    ImGui::EndDisabled();
    if (!mPassword.empty() && mPassword.size() < kShortestPassword) ImGui::TextDisabled("At least %d characters", static_cast<int>(kShortestPassword));
    ImGui::TextDisabled("They can play and adjust the show. They cannot open files or start programs.");

    bool full = settings.remoteFullAccess;
    if (ImGui::Checkbox("Full access", &full)) {
        if (full) ImGui::OpenPopup("Full access for other PCs");
        else {
            changeSettings([](Settings& s) { s.remoteFullAccess = false; });
            apply();
        }
    }
    if (ImGui::BeginPopupModal("Full access for other PCs", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextUnformatted("Anyone who has the password will be able to read, change and delete\n"
                               "files on this PC, and to start any program. Only do this on a network\n"
                               "where you know every PC.");
        ImGui::Spacing();
        if (ImGui::Button("Keep it limited", {160, 0})) ImGui::CloseCurrentPopup();
        ImGui::SetItemDefaultFocus();
        ImGui::SameLine();
        if (ImGui::Button("Give full access", {160, 0})) {
            changeSettings([](Settings& s) { s.remoteFullAccess = true; });
            apply();
            note("Other PCs now have full access");
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    for (const auto& visitor : mPort.getVisitors()) {
        ImGui::PushID(visitor.client);
        if (ImGui::SmallButton("Disconnect")) mPort.dismiss(visitor.client);
        ImGui::SameLine();
        ImGui::Text("%s", visitor.local ? "A program on this PC" : visitor.address.c_str());
        if (!visitor.inside) {
            ImGui::SameLine();
            ImGui::TextDisabled("has not given the password yet");
        }
        ImGui::PopID();
    }
}

} // namespace bbfx
