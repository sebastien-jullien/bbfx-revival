#include "MidiMappingPanel.h"
#include "PanelText.h"
#include "../ShownNames.h"
#include "../../core/Language.h"
#include "../../midi/MidiDeviceManager.h"
#include "../../midi/MidiLearnManager.h"
#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

namespace bbfx {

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
        auto& t = mlm.getLearnTarget();
        ImGui::TextColored({1.0f, 0.0f, 1.0f, 1.0f}, tr("LEARNING: waiting for MIDI input -> %s"),
                           t.type.c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton(trLabel("Cancel"))) mlm.cancelLearn();
    } else {
        ImGui::SetNextItemWidth(80);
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
    if (ImGui::BeginTable("##bindings", 7,
            ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY)) {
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
            if (b.target.type == "fader") {
                ImGui::Text(tr("Fader %d"), b.target.index + 1);
            } else if (b.target.type == "trigger") {
                ImGui::Text(tr("Trigger %d"), b.target.index + 1);
            } else if (b.target.type == "port") {
                const auto whole = b.target.nodeName + " / " + shownPort(b.target.nodeName, b.target.portName);
                ImGui::TextUnformatted(fitText(whole, ImGui::GetContentRegionAvail().x).c_str());
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s\n%s", whole.c_str(), b.target.portName.c_str());
            } else {
                ImGui::Text(tr("%s on/off"), b.target.nodeName.c_str());
            }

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
    if (ImGui::Button(trLabel("Clear All Bindings"))) {
        ImGui::OpenPopup("ConfirmClearMidi");
    }
    if (ImGui::BeginPopupModal(trLabel("ConfirmClearMidi"), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text(tr("Clear all MIDI bindings? This cannot be undone."));
        ImGui::Spacing();
        if (wideButton(trLabel("Yes"), 80.0f)) {
            mlm.clearBindings();   // C5 — API de teardown propre (annule learn + vide)
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (wideButton(trLabel("No"), 80.0f)) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    ImGui::End();
}

} // namespace bbfx
