#include "DmxTapeBar.h"
#include "PanelText.h"
#include "../OpenExternal.h"
#include "../ToastSystem.h"
#include "../commands/CommandManager.h"
#include "../commands/NodeCommands.h"
#include "../nodes/DmxTapeNode.h"
#include "../../audio/Music.h"
#include "../../core/Animator.h"
#include "../../core/PrimitiveNodes.h"
#include "../../core/Transport.h"
#include "../../core/UserPaths.h"
#include "../../light/DmxReceiver.h"

#include <imgui.h>
#include <sol/sol.hpp>

#include <filesystem>
#include <format>

namespace bbfx {

using light::DmxReceiver;
using Step = light::DmxRecorder::State::Step;

bool DmxTapeBar::record() {
    return DmxReceiver::instance().record(UserPaths::datedFile(UserPaths::documentsDir("recordings"), light::DmxTape::kExtension), DmxTapeNode::clock());
}

std::string DmxTapeBar::play(sol::state& lua, const std::string& file, bool fromStart) {
    auto* animator = Animator::instance();
    std::string name;
    for (const auto* node : animator->nodesOf<DmxTapeNode>()) if (node->getParamSpec()->getParam("file")->stringVal == file) name = node->getName();
    if (name.empty()) {
        name = animator->uniqueNodeName("DMX recording");
        CommandManager::instance().execute(addNode("DmxTapeNode", name, lua, {{"params", {{"file", file}}}}));
    }
    if (auto* time = RootTimeNode::instance(); time && fromStart) {
        const double start = DmxReceiver::instance().getRecording().startedAt;
        const auto& music = Music::instance();
        if (music.isReady()) time->seekToBeat(static_cast<float>(music.getMap().beatAt(start)));
        else time->seekTo(static_cast<float>(start));
        Transport::instance().setPaused(false);
    }
    return name;
}

void DmxTapeBar::render(sol::state& lua, bool listening, const std::function<void(std::function<void()>)>& later, const std::function<void(const std::string&)>& select) {
    auto& receiver = DmxReceiver::instance();
    const auto state = receiver.getRecording();
    if (!listening && state.step == Step::idle) return;
    ImGui::PushID("tape");
    const bool on = state.step == Step::recording;
    if (on) ImGui::PushStyleColor(ImGuiCol_Button, {0.8f, 0.0f, 0.0f, 1.0f});
    ImGui::BeginDisabled(state.step == Step::finishing);
    if (ImGui::Button(on ? trLabel("Stop") : trLabel("Record"))) {
        if (on) receiver.stopRecording();
        else if (!record()) ToastSystem::instance().toast(tr("The network of the lamps is off on this PC"), ToastSeverity::Warning, 4.0f);
    }
    ImGui::EndDisabled();
    if (on) ImGui::PopStyleColor();
    ImGui::SetItemTooltip("%s", tr("Keeps the show that a lighting desk sends, to see it again without the desk, in the scene or in a video"));
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    const int seconds = static_cast<int>(state.seconds);
    const auto held = std::format("{}:{:02}, ", seconds / 60, seconds % 60) + trCounted(static_cast<long long>(state.universes), "%d universe", "%d universes");
    if (on) ImGui::TextColored({1.0f, 0.4f, 0.35f, 1.0f}, "%s", held.c_str());
    else if (state.step == Step::finishing) ImGui::TextDisabled("%s", tr("Saving..."));
    else if (state.step == Step::kept) {
        ImGui::TextUnformatted(trWith("{}: {}", std::filesystem::path(state.file).stem().string(), held).c_str());
        sameLineIfFits(trLabel("Play it here"));
        if (ImGui::Button(trLabel("Play it here"))) later([&lua, select, file = state.file] { select(play(lua, file, true)); });
        ImGui::SetItemTooltip("%s", tr("Adds it to the scene, in place of the desk, and goes back to the moment where it began"));
        sameLineIfFits(trLabel("Open folder"));
        if (ImGui::Button(trLabel("Open folder"))) openFolder(UserPaths::documentsDir("recordings").string());
    } else if (state.step == Step::empty) ImGui::TextDisabled("%s", tr("Nothing arrived: nothing was kept"));
    else ImGui::NewLine();
    if (!state.error.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, {1.0f, 0.55f, 0.35f, 1.0f});
        ImGui::TextWrapped("%s", tr(state.error).c_str());
        ImGui::PopStyleColor();
    }
    ImGui::PopID();
}

} // namespace bbfx
