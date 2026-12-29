#include "ViewportToolbar.h"
#include "../../core/Language.h"
#include "../RichTooltip.h"
#include <imgui.h>

namespace bbfx {

void ViewportToolbar::render()
{
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {4.0f, 2.0f});
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {4.0f, 2.0f});

    // Un groupe qui ne tient plus dans la largeur du panneau passe à la ligne, avec son trait.
    const float right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
    const auto width = [](const char* label) { return ImGui::CalcTextSize(tr(label)).x + 2.0f * ImGui::GetStyle().FramePadding.x; };
    const auto group = [right](float needed) {
        const float gap = ImGui::GetStyle().ItemSpacing.x;
        const float line = ImGui::CalcTextSize("|").x;
        if (ImGui::GetItemRectMax().x + gap + line + gap + needed > right) return;
        ImGui::SameLine();
        ImGui::TextDisabled("|");
        ImGui::SameLine();
    };

    // Tool selection (radio buttons style)
    auto toolBtn = [&](const char* label, Tool t) {
        bool selected = (mTool == t);
        if (selected) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
        }
        if (ImGui::SmallButton(trLabel(label))) {
            mTool = t;
        }
        if (selected) {
            ImGui::PopStyleColor();
        }
    };

    toolBtn(trLater("A:Move"), Tool::Translate);
    RichTooltip(tr("Translate tool - move objects"), "A");
    ImGui::SameLine();
    toolBtn(trLater("E:Rot"), Tool::Rotate);
    RichTooltip(tr("Rotate tool - spin objects"), "E");
    ImGui::SameLine();
    toolBtn(trLater("T:Scl"), Tool::Scale);
    RichTooltip(tr("Scale tool - resize objects"), "T");

    group(width("World"));
    // Space toggle
    if (ImGui::SmallButton(mSpace == Space::World ? trLabel("World") : trLabel("Local"))) {
        mSpace = (mSpace == Space::World) ? Space::Local : Space::World;
    }
    RichTooltip(tr("Toggle World/Local transform space"));

    group(width("Snap") + ImGui::GetStyle().ItemSpacing.x + 50.0f);
    // Snap toggle
    {
        bool wasOn = mSnapOn;
        if (wasOn) ImGui::PushStyleColor(ImGuiCol_Button, {0.2f, 0.5f, 0.2f, 1.0f});
        if (ImGui::SmallButton(trLabel("Snap"))) mSnapOn = !mSnapOn;
        if (wasOn) ImGui::PopStyleColor();
    }
    RichTooltip(tr("Snap to grid when transforming"), trKeys("Ctrl"));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(50.0f);
    ImGui::DragFloat("##snapSize", &mSnapSize, 0.1f, 0.1f, 10.0f, "%.1f");

    group(width("Grid") + ImGui::GetStyle().ItemSpacing.x + width("Overlays"));
    // Grid toggle
    {
        bool wasOn = mGridOn;
        if (wasOn) ImGui::PushStyleColor(ImGuiCol_Button, {0.2f, 0.4f, 0.6f, 1.0f});
        if (ImGui::SmallButton(trLabel("Grid"))) mGridOn = !mGridOn;
        if (wasOn) ImGui::PopStyleColor();
    }
    RichTooltip(tr("Toggle ground grid display"));

    ImGui::SameLine();

    // Overlays toggle
    {
        bool wasOn = mOverlaysOn;
        if (wasOn) ImGui::PushStyleColor(ImGuiCol_Button, {0.4f, 0.4f, 0.2f, 1.0f});
        if (ImGui::SmallButton(trLabel("Overlays"))) mOverlaysOn = !mOverlaysOn;
        if (wasOn) ImGui::PopStyleColor();
    }
    RichTooltip(tr("Toggle overlays (gizmos, outlines, labels)"));

    ImGui::PopStyleVar(2);
}

} // namespace bbfx
