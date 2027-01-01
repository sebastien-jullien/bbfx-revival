#include "MidiMappingPanel.h"
#include "PanelText.h"
#include "../ShownNames.h"
#include "../commands/BindingCommands.h"
#include "../../core/Language.h"
#include "../../midi/MidiDeviceManager.h"
#include "../../midi/MidiLearnManager.h"
#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <utility>

namespace bbfx {

/// Ce que vise une liaison, tel qu'on le lit.
static std::string targetText(const MidiLearnTarget& target) {
    if (target.type == "port") return target.nodeName + " / " + shownPort(target.nodeName, target.portName);
    if (target.type == "fader" || target.type == "trigger") {
        char text[64];
        std::snprintf(text, sizeof(text), target.type == "fader" ? tr("Fader %d") : tr("Trigger %d"), target.index + 1);
        return text;
    }
    if (target.nodeName.empty()) return target.type;       // apprentissage demandé par un script
    std::string named = tr("%s on/off");
    return named.replace(named.find("%s"), 2, target.nodeName);
}

void MidiMappingPanel::render() {
    ImGui::Begin(trLabel("MIDI Mapping"));

    auto* mgr = MidiDeviceManager::instance();
    if (!mgr) {
        ImGui::TextDisabled(tr("MIDI not available"));
        ImGui::End();
        return;
    }

    auto& mlm = MidiLearnManager::instance();
    auto& bindings = mlm.getBindings();

    // Learn status
    if (mlm.isLearning()) {
        ImGui::TextColored({1.0f, 0.0f, 1.0f, 1.0f}, tr("LEARNING: waiting for MIDI input -> %s"), targetText(mlm.getLearnTarget()).c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton(trLabel("Cancel"))) mlm.cancelLearn();
    } else {
        ImGui::SetNextItemWidth(wideEnough("16", 0.0f) + 2.0f * (ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x));
        ImGui::InputInt("##number", &mNumber);
        mNumber = std::clamp(mNumber, 1, 16);
        ImGui::SameLine();
        MidiLearnTarget target;
        target.index = mNumber - 1;
        ImGui::BeginDisabled(mNumber > 8);
        if (ImGui::SmallButton(trLabel("Learn Fader"))) {
            target.type = "fader";
            mlm.startLearn(target);
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        if (ImGui::SmallButton(trLabel("Learn Trigger"))) {
            target.type = "trigger";
            mlm.startLearn(target);
        }
        quietText(tr("For a node input: right-click it in the Node Editor or the Inspector."));
    }

    ImGui::Separator();
    ImGui::Text(tr("Bindings: %d"), static_cast<int>(bindings.size()));

    // Binding table
    // Le tableau laisse sa place au bouton du dessous.
    const float below = ImGui::GetFrameHeightWithSpacing() + ImGui::GetStyle().ItemSpacing.y;
    if (ImGui::BeginTable("##bindings", 7,
            ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY, {0.0f, -below})) {
        ImGui::TableSetupColumn(trLabel("Type"));
        ImGui::TableSetupColumn(trLabel("CC/Note"));
        ImGui::TableSetupColumn(trLabel("Ch"));
        ImGui::TableSetupColumn(trLabel("Target"));
        ImGui::TableSetupColumn(trLabel("Min"));
        ImGui::TableSetupColumn(trLabel("Max"));
        ImGui::TableSetupColumn("##del", ImGuiTableColumnFlags_WidthFixed, 30);
        ImGui::TableHeadersRow();

        int toDelete = -1;
        for (int i = 0; i < static_cast<int>(bindings.size()); ++i) {
            auto& b = bindings[i];
            ImGui::PushID(i);
            ImGui::TableNextRow();

            // Type (CC/Note)
            ImGui::TableNextColumn();
            ImVec4 typeCol = (b.midiType == "cc") ?
                ImVec4(0.3f, 0.6f, 1.0f, 1.0f) : ImVec4(0.3f, 1.0f, 0.3f, 1.0f);
            ImGui::TextColored(typeCol, "%s", b.midiType.c_str());

            // Number
            ImGui::TableNextColumn();
            ImGui::Text("%d", b.number);

            // Channel
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(b.channel > 0 ? std::to_string(b.channel).c_str() : tr("any"));

            // Target
            ImGui::TableNextColumn();
            const auto whole = targetText(b.target);
            ImGui::TextUnformatted(fitText(whole, ImGui::GetContentRegionAvail().x).c_str());
            if (b.target.type == "port" && ImGui::IsItemHovered()) ImGui::SetTooltip("%s\n%s", whole.c_str(), b.target.portName.c_str());

            // Valeurs aux deux bouts de la course ; un fader ou un pad garde les siennes.
            const bool ranged = b.target.type == "port";
            const float speed = std::max(0.01f, 0.01f * std::abs(b.max - b.min));
            for (auto [id, end] : {std::pair{"##min", &b.min}, std::pair{"##max", &b.max}}) {
                ImGui::TableNextColumn();
                ImGui::SetNextItemWidth(-1);
                if (ranged) ImGui::DragFloat(id, end, speed, 0.0f, 0.0f, "%.2f");
            }

            // Delete
            ImGui::TableNextColumn();
            if (ImGui::SmallButton("X")) toDelete = i;

            ImGui::PopID();
        }

        if (toDelete >= 0) mlm.removeBinding(toDelete);

        ImGui::EndTable();
    }

    ImGui::Separator();
    ImGui::BeginDisabled(mlm.getBindings().empty());
    if (ImGui::Button(trLabel("Clear All Bindings"))) changeBindings(trLater("Clear All Bindings"), {});      // Ctrl+Z les rend
    ImGui::EndDisabled();

    ImGui::End();
}

} // namespace bbfx
