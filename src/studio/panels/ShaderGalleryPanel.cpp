#include "ShaderGalleryPanel.h"
#include "../../core/Language.h"
#include "PanelText.h"
#include "../ShaderPreviewRenderer.h"

#include <imgui.h>
#include <iostream>

namespace bbfx {

ShaderGalleryPanel::ShaderGalleryPanel() {
    // BBFx procedural shaders (matching the 8 from brainstorming)
    mShaders = {
        {trLater("Plasma"),              "plasma.frag",              "passthrough.vert"},
        {trLater("Voronoi"),             "voronoi.frag",             "passthrough.vert"},
        {trLater("Mandelbrot"),          "mandelbrot.frag",          "passthrough.vert"},
        {trLater("Truchet"),             "truchet.frag",             "passthrough.vert"},
        {trLater("Flow Field"),          "flowfield.frag",           "passthrough.vert"},
        {trLater("Tunnel"),              "tunnel.frag",              "passthrough.vert"},
        {trLater("Reaction Diffusion"),  "reaction_diffusion.frag",  "passthrough.vert"},
        {trLater("Sphere Trace"),        "sphere_trace.frag",        "passthrough.vert"},
    };
}

void ShaderGalleryPanel::render() {
    if (!ImGui::Begin(trLabel("Shader Gallery"))) {      // derrière un autre onglet, les aperçus ne tournent pas
        ImGui::End();
        return;
    }

    if (!mRenderer || !mRenderer->isInitialized()) {
        ImGui::TextDisabled(tr("Preview renderer not available"));
        ImGui::End();
        return;
    }

    ImGui::TextWrapped(tr("Double-click: apply to the selected object. Drag: drop it on an object."));
    ImGui::Separator();

    const float cellSize = 96.0f;
    const auto& style = ImGui::GetStyle();
    const float cell = cellSize + style.FramePadding.x * 2.0f + style.ItemSpacing.x;
    const int cols = std::max(1, static_cast<int>((ImGui::GetContentRegionAvail().x + style.ItemSpacing.x) / cell));

    for (int i = 0; i < static_cast<int>(mShaders.size()); ++i) {
        auto& shader = mShaders[i];

        if (i % cols != 0) ImGui::SameLine(style.WindowPadding.x + (i % cols) * cell);

        ImGui::BeginGroup();

        // Get animated preview
        ImTextureID tex = mRenderer->getShaderPreview(shader.fragFile);
        bool selected = (i == mSelectedShader);

        if (selected) {
            ImGui::PushStyleColor(ImGuiCol_Button, {0.0f, 0.6f, 0.8f, 1.0f});
        }

        ImGui::PushID(i);
        if (ImGui::ImageButton("##shaderBtn", tex, {cellSize, cellSize})) {
            mSelectedShader = i;
        }

        // Double-click = apply
        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) {
            if (mApplyCb) {
                mApplyCb(shader.fragFile);
            }
        }

        // Drag-drop source
        if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID)) {
            ImGui::SetDragDropPayload("SHADER_NAME", shader.fragFile.c_str(),
                                     shader.fragFile.size() + 1);
            ImGui::Image(tex, {32, 32});
            ImGui::SameLine();
            ImGui::TextUnformatted(tr(shader.name.c_str()));
            ImGui::EndDragDropSource();
        }

        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("%s\n%s", tr(shader.name.c_str()), shader.fragFile.c_str());
        }

        ImGui::PopID();
        if (selected) ImGui::PopStyleColor();

        // Un nom long passe à la ligne : deux lignes pour chacun, les vignettes restent alignées.
        const float under = ImGui::GetCursorPosY() + 2.0f * ImGui::GetTextLineHeight();
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + cell - style.ItemSpacing.x);
        ImGui::TextDisabled("%s", tr(shader.name.c_str()));
        ImGui::PopTextWrapPos();
        ImGui::SetCursorPosY(under);
        ImGui::Dummy({0.0f, 0.0f});

        ImGui::EndGroup();
    }

    ImGui::End();
}

} // namespace bbfx
