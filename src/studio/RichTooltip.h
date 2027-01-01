#pragma once
#include <imgui.h>

namespace bbfx {

/// Rich tooltip with hover delay and optional keyboard shortcut display.
/// Usage: call after each interactive widget with IsItemHovered().
inline void RichTooltip(const char* text, const char* shortcut = nullptr) {
    if (!ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) return;      // ImGui compte l'attente, et la reprend à chaque passage

    ImGui::BeginTooltip();
    ImGui::TextUnformatted(text);
    if (shortcut) {
        ImGui::SameLine();
        ImGui::TextDisabled("[%s]", shortcut);
    }
    ImGui::EndTooltip();
}

} // namespace bbfx
