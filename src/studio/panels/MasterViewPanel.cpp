#include "MasterViewPanel.h"
#include "PanelText.h"
#include "../../core/Language.h"
#include "../StudioEngine.h"
#include "../OutputManager.h"
#include "../SurfaceMap.h"
#include "../../network/ShowLink.h"
#include "../commands/CommandManager.h"
#include <imgui.h>
#include <algorithm>
#include <memory>

namespace bbfx {

// ── Public API ────────────────────────────────────────────────────────────────

void MasterViewPanel::render(StudioEngine* engine, const ShowLink& link) {
    ImGui::SetNextWindowSize(ImVec2(420, 600), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(trLabel("Master View"))) {
        ImGui::End();
        return;
    }

    OutputManager* outMgr = engine ? engine->getOutputManager() : nullptr;
    renderOutputTiles(outMgr);
    renderNetworkSection(link);
    renderSceneSection();

    ImGui::End();
}

void MasterViewPanel::setActiveScene(const std::string& chordName, int zoneCount,
                                     float camX, float camY, float camZ, float camFov) {
    mActiveSceneChord     = chordName;
    mActiveSceneZoneCount = zoneCount;
    mActiveSceneCamX      = camX;
    mActiveSceneCamY      = camY;
    mActiveSceneCamZ      = camZ;
    mActiveSceneCamFov    = camFov;
}

void MasterViewPanel::clearActiveScene() {
    mActiveSceneChord.clear();
    mActiveSceneZoneCount = 0;
    mActiveSceneCamX = mActiveSceneCamY = mActiveSceneCamZ = 0.f;
    mActiveSceneCamFov = 60.f;
}

// ── Output tiles ──────────────────────────────────────────────────────────────

void MasterViewPanel::renderOutputTiles(OutputManager* mgr) {
    ImGui::SeparatorText(tr("Outputs"));

    if (!mgr || mgr->count() == 0) {
        quietText(tr("No outputs - use Output Manager to add"));
        return;
    }

    const auto& slots = mgr->getAllSlots();
    ImGui::TextUnformatted(trCounted(static_cast<long long>(slots.size()), "%d output", "%d outputs").c_str());

    // Responsive tile layout
    const float tileW = 192.f;
    const float tileH = 108.f;
    const float spacing = ImGui::GetStyle().ItemSpacing.x;
    float panelWidth = ImGui::GetContentRegionAvail().x;
    int tilesPerRow = std::max(1, static_cast<int>((panelWidth + spacing) / (tileW + spacing)));

    int col = 0;
    for (const auto& slot : slots) {
        if (col > 0) ImGui::SameLine();

        ImGui::BeginGroup();

        // Dim the thumbnail when the output is hidden.
        const bool hidden = !slot.visible;
        if (hidden) {
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 0.35f);
        }

        // La partie d'image que montre la sortie, à ses proportions, au milieu de sa case.
        const ImTextureID texId = mgr->getTextureID(slot);
        const ImVec2 at = ImGui::GetCursorScreenPos();
        ImGui::Dummy({tileW, tileH});
        auto* draw = ImGui::GetWindowDrawList();
        draw->AddRectFilled(at, {at.x + tileW, at.y + tileH}, hidden ? IM_COL32(30, 30, 30, 200) : IM_COL32(0, 0, 0, 255));
        if (texId && !hidden) {
            const float w = static_cast<float>(std::max(1, static_cast<int>(slot.width))), h = static_cast<float>(std::max(1, static_cast<int>(slot.height)));
            const float scale = std::min(tileW / w, tileH / h);
            const ImVec2 from{at.x + (tileW - w * scale) * 0.5f, at.y + (tileH - h * scale) * 0.5f};
            const auto part = mgr->shownPart(slot);
            draw->AddImage(texId, from, {from.x + w * scale, from.y + h * scale}, part.from, part.to);
        }

        // Overlay: Out N + resolution
        ImVec2 overlayPos = ImGui::GetItemRectMin();
        const float line = ImGui::GetTextLineHeight();
        // Un voile sombre sous le texte : il se lit aussi sur une image claire.
        ImGui::GetWindowDrawList()->AddRectFilled(overlayPos, {overlayPos.x + tileW, overlayPos.y + 2.0f * line + 6.0f}, IM_COL32(0, 0, 0, 150));
        char label[64];
        snprintf(label, sizeof(label), "%s", trWith("Out {}", slot.id).c_str());
        ImGui::GetWindowDrawList()->AddText(
            ImVec2(overlayPos.x + 4, overlayPos.y + 2),
            IM_COL32(255, 255, 255, hidden ? 100 : 220), label);

        char resLabel[32];
        snprintf(resLabel, sizeof(resLabel), "%ux%u", slot.width, slot.height);
        ImGui::GetWindowDrawList()->AddText(
            ImVec2(overlayPos.x + 4, overlayPos.y + 3 + line),
            IM_COL32(200, 200, 200, hidden ? 80 : 200), resLabel);

        // Warp/Blend/Grid badges
        const float badge = ImGui::GetFontSize();
        float badgeX = overlayPos.x + tileW - 3.0f * badge - 2.0f;
        float badgeY = overlayPos.y + 2;
        auto drawBadge = [&](const char* ch, bool enabled) {
            ImU32 color = enabled ? IM_COL32(0, 220, 0, hidden ? 80 : 220)
                                  : IM_COL32(120, 120, 120, hidden ? 60 : 150);
            ImGui::GetWindowDrawList()->AddText(ImVec2(badgeX, badgeY), color, ch);
            badgeX += badge;
        };
        drawBadge("W", slot.warpEnabled);
        drawBadge("B", slot.blendEnabled);
        drawBadge("G", slot.gridWarpEnabled);

        if (hidden) {
            ImGui::PopStyleVar(); // Alpha
        }

        // Visibility toggle button
        ImGui::PushID(slot.id);
        const char* toggleLabel = slot.visible ? trLabel("Hide") : trLabel("Show");
        if (ImGui::SmallButton(toggleLabel)) {
            const auto show = [mgr, id = slot.id](bool on) { return [mgr, id, on] { mgr->setOutputVisible(id, on); }; };
            CommandManager::instance().execute(std::make_unique<LambdaCommand>(
                trWith("Out {}", slot.id) + ": " + tr(slot.visible ? "Hide" : "Show"), show(!slot.visible), show(slot.visible)));
        }
        ImGui::PopID();

        // Tooltip on hover (over the thumbnail image/dummy)
        // Check the image rect, not the button
        ImVec2 rectMin = overlayPos;
        ImVec2 rectMax = ImVec2(overlayPos.x + tileW, overlayPos.y + tileH);
        if (ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(rectMin, rectMax)) {
            ImGui::BeginTooltip();
            ImGui::Text(tr("Output %d - %ux%u"), slot.id, slot.width, slot.height);
            ImGui::Text(tr("Visible: %s"), slot.visible ? tr("Yes") : tr("No"));
            ImGui::Text(tr("Warp: %s"), slot.warpEnabled ? tr("ON") : tr("OFF"));
            if (slot.warpEnabled) {
                const auto& c = slot.shownWarp().corners;
                ImGui::Text(tr("  TL(%.2f,%.2f) TR(%.2f,%.2f)"), c[0], c[1], c[2], c[3]);
                ImGui::Text(tr("  BL(%.2f,%.2f) BR(%.2f,%.2f)"), c[4], c[5], c[6], c[7]);
            }
            ImGui::Text(tr("Blend: %s"), slot.blendEnabled ? tr("ON") : tr("OFF"));
            if (slot.blendEnabled) {
                const auto& b = slot.shownBlend();
                ImGui::Text("  L=%.2f R=%.2f T=%.2f B=%.2f G=%.1f",
                    b.left, b.right, b.top, b.bottom, b.gamma);
            }
            ImGui::Text(tr("Grid Warp: %s"), slot.gridWarpEnabled ? tr("ON") : tr("OFF"));
            ImGui::EndTooltip();
        }

        ImGui::EndGroup();

        col++;
        if (col >= tilesPerRow) col = 0;
    }
}

// ── Network section ───────────────────────────────────────────────────────────

void MasterViewPanel::renderNetworkSection(const ShowLink& link) {
    ImGui::SeparatorText(tr("Network"));
    if (link.getRole() == ShowLink::Role::Alone) {
        ImGui::TextDisabled(tr("This PC plays alone"));
    } else if (link.getRole() == ShowLink::Role::Follower) {
        ImGui::Text("%s", link.isLinked() ? trWith("Follows {}", link.getLeaderName()).c_str() : tr("Joining the show..."));
    } else {
        const auto guests = link.getGuests();
        ImGui::Text(tr("Leads %d PC"), static_cast<int>(guests.size()));
        for (const auto& guest : guests)
            ImGui::BulletText(tr("%s: network %.1f ms, beat %+.1f ms"), guest.name.c_str(), guest.roundTrip * 1000.0, guest.error * 1000.0);
    }
}

// ── Scene section ─────────────────────────────────────────────────────────────

void MasterViewPanel::renderSceneSection() {
    ImGui::SeparatorText(tr("Active Scene"));

    if (mActiveSceneChord.empty()) {
        ImGui::TextDisabled(tr("No scene"));
    } else {
        ImGui::Text(tr("Chord: %s"), Language::instance().partName(mActiveSceneChord).c_str());
        ImGui::Text(tr("Zones: %d"), mActiveSceneZoneCount);
        ImGui::Text(tr("Camera: (%.1f, %.1f, %.1f)  FOV %.0f"),
                     mActiveSceneCamX, mActiveSceneCamY, mActiveSceneCamZ, mActiveSceneCamFov);
    }
}

} // namespace bbfx
