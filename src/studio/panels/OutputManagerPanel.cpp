#include "OutputManagerPanel.h"
#include "PanelText.h"
#include "../../core/Language.h"
#include "../StudioApp.h"
#include "../StudioEngine.h"
#include "../OutputManager.h"
#include "../PictureSize.h"
#include "../SettingsManager.h"
#include "../WarpWizard.h"
#include "../TextureShareSender.h"
#include "../GridWarpProfile.h"
#include "../ToastSystem.h"
#include <imgui.h>
#include <SDL3/SDL.h>
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace bbfx {

// Corner colors: TL=red, TR=green, BL=blue, BR=yellow
static const ImVec4 kCornerColors[4] = {
    {1.0f, 0.2f, 0.2f, 1.0f},  // TL — red
    {0.2f, 1.0f, 0.2f, 1.0f},  // TR — green
    {0.2f, 0.4f, 1.0f, 1.0f},  // BL — blue
    {1.0f, 1.0f, 0.2f, 1.0f},  // BR — yellow
};
static const char* kCornerNames[4] = {"TL", "TR", "BL", "BR"};

void OutputManagerPanel::render(StudioEngine* engine, StudioApp* app) {
    ImGui::Begin(trLabel("Output Manager"));

    if (!engine) {
        ImGui::TextDisabled(tr("Engine not available"));
        ImGui::End();
        return;
    }

    auto* mgr = engine->getOutputManager();
    if (!mgr) {
        ImGui::TextDisabled(tr("OutputManager not available"));
        ImGui::End();
        return;
    }

    mGesture.begin(*mgr);
    const auto& slots = mgr->getAllSlots();

    // ── Header ──────────────────────────────────────────────────────────────
    ImGui::Text(tr("Outputs: %d"), static_cast<int>(slots.size()));
    sameLineIfFits(trLabel("Add Output"));
    if (ImGui::Button(trLabel("Add Output"))) {
        mgr->addOutput(1920, 1080);
        ToastSystem::instance().toast(tr("Output added"));
    }
    sameLineIfFits(trLabel("PANIC Warp"));
    if (ImGui::Button(trLabel("PANIC Warp"))) {
        mgr->resetAllWarps();
    }
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip(tr("Reset all warps to identity on all outputs"));
    sameLineIfFits(trLabel("Auto-Blend"));
    if (ImGui::Button(trLabel("Auto-Blend"))) {
        auto suggestions = mgr->detectAdjacentOutputs();
        for (auto& s : suggestions) {
            auto* sA = mgr->getSlot(s.slotA);
            auto* sB = mgr->getSlot(s.slotB);
            if (s.horizontal) {
                // Determine which is left, which is right
                if (sA && sB) {
                    // Apply blend on the right edge of slotA and left edge of slotB
                    sA->blendProfile.right = s.overlapFraction;
                    sB->blendProfile.left  = s.overlapFraction;
                    if (!sA->blendEnabled) mgr->enableBlend(s.slotA);
                    if (!sB->blendEnabled) mgr->enableBlend(s.slotB);
                }
            } else {
                if (sA && sB) {
                    sA->blendProfile.bottom = s.overlapFraction;
                    sB->blendProfile.top    = s.overlapFraction;
                    if (!sA->blendEnabled) mgr->enableBlend(s.slotA);
                    if (!sB->blendEnabled) mgr->enableBlend(s.slotB);
                }
            }
        }
        // N12 — feedback utilisateur (avant : branche vide, aucun retour).
        if (suggestions.empty()) {
            ToastSystem::instance().toast(
                tr("Auto-Blend: no outputs side by side"),
                ToastSeverity::Warning, 3.0f);
        } else {
            ToastSystem::instance().toast(
                trWith(suggestions.size() == 1 ? "Auto-Blend: {} pair of outputs" : "Auto-Blend: {} pairs of outputs", suggestions.size()),
                ToastSeverity::Info, 3.0f);
        }
    }
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip(tr("Auto-detect adjacent outputs and apply edge blend"));

    // ── Taille de l'image ───────────────────────────────────────────────────
    auto settings = SettingsManager::instance().get();
    const auto& chosen = PictureSize::choice(settings.pictureSize);
    ImGui::SetNextItemWidth(ImGui::GetFontSize() * 15.0f);
    if (ImGui::BeginCombo(trLabel("Picture size"), tr(chosen.label))) {
        for (const auto& choice : PictureSize::kChoices)
            if (ImGui::Selectable(trLabel(choice.label), &choice == &chosen)) {
                settings.pictureSize = choice.name;
                SettingsManager::instance().set(settings);
                SettingsManager::instance().save();
            }
        ImGui::EndCombo();
    }
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip(tr("Size of the picture BBFx calculates, for the 3D view and every output.\n"
                          "Automatic: the largest open output, up to 1080p, or the BBFx window when it is larger.\n"
                          "The larger the picture, the more work for the graphics card."));
    ImGui::SameLine();
    ImGui::TextDisabled(tr("now %u x %u"), engine->getRenderWidth(), engine->getRenderHeight());
    for (const auto& soft : mgr->softOutputs())
        ImGui::TextWrapped(tr("Output %d is %u x %u and receives %u x %u: choose a larger picture for a sharper image."),
                           soft.id, soft.output.width, soft.output.height, soft.picture.width, soft.picture.height);

    ImGui::Separator();

    // ── Preview strip (horizontal thumbnails) ───────────────────────────────
    if (!slots.empty()) {
        ImGui::TextDisabled(tr("Preview:"));
        constexpr float thumbW = 160.0f, thumbH = thumbW * 9.0f / 16.0f;
        for (size_t i = 0; i < slots.size(); ++i) {
            const auto& slot = slots[i];
            ImTextureID tex = mgr->getTextureID(slot);
            if (tex) {
                // Zone-crop UV: show what the output actually displays
                const auto part = mgr->shownPart(slot);

                ImVec2 thumbPos = ImGui::GetCursorScreenPos();
                ImGui::Image(tex, {thumbW, thumbH}, part.from, part.to);

                // Warp preview overlay on thumbnail
                if (slot.warpEnabled && !slot.shownWarp().isIdentity()) {
                    const float* c = slot.shownWarp().corners;
                    ImVec2 pts[4] = {
                        {thumbPos.x + c[0] * thumbW, thumbPos.y + c[1] * thumbH}, // TL
                        {thumbPos.x + c[2] * thumbW, thumbPos.y + c[3] * thumbH}, // TR
                        {thumbPos.x + c[6] * thumbW, thumbPos.y + c[7] * thumbH}, // BR
                        {thumbPos.x + c[4] * thumbW, thumbPos.y + c[5] * thumbH}, // BL
                    };
                    ImDrawList* dl = ImGui::GetWindowDrawList();
                    ImU32 lineCol = IM_COL32(255, 255, 255, 180);
                    dl->AddLine(pts[0], pts[1], lineCol, 1.5f);
                    dl->AddLine(pts[1], pts[2], lineCol, 1.5f);
                    dl->AddLine(pts[2], pts[3], lineCol, 1.5f);
                    dl->AddLine(pts[3], pts[0], lineCol, 1.5f);
                    static constexpr int kDrawn[4] = {0, 1, 3, 2};       // le cadre passe par le bas droite avant le bas gauche
                    for (int k = 0; k < 4; ++k) {
                        ImU32 col = ImGui::ColorConvertFloat4ToU32(kCornerColors[kDrawn[k]]);
                        dl->AddCircleFilled(pts[k], 4.0f, col);
                    }
                }

                if (i + 1 < slots.size()) sameLineIfFits(thumbW);
            }
        }
        ImGui::Separator();
    }

    // ── Per-output details ──────────────────────────────────────────────────
    std::vector<int> slotIds;
    slotIds.reserve(slots.size());
    for (const auto& s : slots) slotIds.push_back(s.id);

    for (int slotId : slotIds) {
        const auto* slotConst = mgr->getSlot(slotId);
        if (!slotConst) continue;

        char header[64];
        snprintf(header, sizeof(header), "%s (%ux%u)###out%d",
                 trWith("Output {}", slotConst->id).c_str(), slotConst->width, slotConst->height, slotConst->id);

        if (ImGui::CollapsingHeader(header, ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::PushID(slotId);

            // ── Resolution ──────────────────────────────────────────────
            ImGui::TextDisabled(tr("Resolution:"));
            if (ImGui::Button("720p"))  mgr->setResolution(slotId, 1280, 720);
            ImGui::SameLine();
            if (ImGui::Button("1080p")) mgr->setResolution(slotId, 1920, 1080);
            ImGui::SameLine();
            if (ImGui::Button("4K"))    mgr->setResolution(slotId, 3840, 2160);

            // ── Monitor ─────────────────────────────────────────────────
            ImGui::TextDisabled(tr("Monitor:"));
            int displayCount = 0;
            auto* displays = SDL_GetDisplays(&displayCount);
            if (displays && displayCount > 0) {
                for (int i = 0; i < displayCount; ++i) {
                    const char* name = SDL_GetDisplayName(displays[i]);
                    SDL_Rect bounds;
                    SDL_GetDisplayBounds(displays[i], &bounds);
                    char label[128];
                    snprintf(label, sizeof(label), "%d: %s (%dx%d)###mon%d_%d",
                             i + 1, name ? name : tr("Display"), bounds.w, bounds.h, slotId, i);
                    if (i > 0) sameLineIfFits(label);
                    if (ImGui::Button(label)) mgr->setMonitor(slotId, i);
                }
                SDL_free(displays);
            }

            // ── Fullscreen ──────────────────────────────────────────────
            if (ImGui::Button(trLabel("Fullscreen"))) {
                mgr->toggleFullscreen(slotId);
            }

            // ── Remove ──────────────────────────────────────────────────
            ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.6f, 0.1f, 0.1f, 1.0f));
            if (ImGui::Button(trLabel("Remove"))) {
                mgr->removeOutput(slotId);
                ToastSystem::instance().toast(tr("Output removed"));
            }
            ImGui::PopStyleColor();

            ImGui::Separator();

            // ── Warp Section (v3.4) ─────────────────────────────────────
            auto* slot = mgr->getSlot(slotId);
            if (!slot) { ImGui::PopID(); continue; }

            if (ImGui::CollapsingHeader(trLabel("Warp###warp"))) {
                // ── Calibration wizard ───────────────────────────────────
                WarpWizard* wizard = app ? &app->getWarpWizard() : nullptr;
                bool wizardActiveForThis = wizard && wizard->isActive() &&
                                           wizard->getOutputSlotId() == slotId;

                if (wizard) {
                    if (wizardActiveForThis) {
                        // Show Cancel button in red.
                        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.7f, 0.1f, 0.1f, 1.0f));
                        if (ImGui::Button(trLabel("Cancel Calibration"))) {
                            wizard->cancel();
                        }
                        ImGui::PopStyleColor();

                        // Overlay: instruction text + progress.
                        ImGui::Spacing();
                        ImGui::TextColored({1.0f, 1.0f, 0.2f, 1.0f}, "%s",
                                           wizard->getInstructionText().c_str());
                        ImGui::Text(tr("Clicks: %d / 4"), wizard->getNumClicked());

                        // Show clicked points (green dots label).
                        const float* clicks = wizard->getClickedPoints();
                        for (int ci = 0; ci < wizard->getNumClicked(); ++ci) {
                            ImGui::TextColored({0.2f, 1.0f, 0.2f, 1.0f},
                                "  [%d] (%.3f, %.3f)", ci + 1,
                                clicks[ci * 2], clicks[ci * 2 + 1]);
                        }
                        ImGui::Spacing();
                    } else if (!wizard->isActive()) {
                        // Calibrate button — only show if no wizard is running.
                        if (ImGui::Button(trLabel("Calibrate (4-click wizard)"))) {
                            wizard->start(slotId, mgr);
                        }
                        if (ImGui::IsItemHovered())
                            ImGui::SetTooltip(
                                tr("Opens a test pattern on the output window.\n"
                                "Click the 4 corners of your projection surface in order:\n"
                                "  TL -> TR -> BL -> BR"));
                        ImGui::SameLine();
                    }
                }

                // Enable / disable toggle
                bool warpOn = slot->warpEnabled;
                if (ImGui::Checkbox(trLabel("Enable Warp"), &warpOn)) {
                    if (warpOn) mgr->enableWarp(slotId);
                    else        mgr->disableWarp(slotId);
                }
                ImGui::SameLine();
                if (ImGui::Button(trLabel("Reset Warp"))) {
                    slot->warpProfile.reset();
                }

                if (!slot->warpEnabled) {
                    ImGui::TextDisabled(tr("(Enable warp to edit corners)"));
                } else {
                    // Canvas with draggable corner handles
                    ImVec2 canvasSize(320.0f, 180.0f);
                    ImVec2 canvasPos = ImGui::GetCursorScreenPos();

                    // Background preview — zone-cropped
                    ImTextureID tex = mgr->getTextureID(*slot);
                    if (tex) {
                        const auto part = mgr->shownPart(*slot);
                        ImGui::Image(tex, canvasSize, part.from, part.to);
                    } else {
                        ImGui::Dummy(canvasSize);
                        ImDrawList* dl = ImGui::GetWindowDrawList();
                        dl->AddRectFilled(canvasPos,
                            {canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y},
                            IM_COL32(40, 40, 40, 255));
                    }

                    float* c = slot->warpProfile.corners;
                    // Corner order: TL(0,1) TR(2,3) BL(4,5) BR(6,7)
                    float* cornerPtrs[4][2] = {
                        {&c[0], &c[1]}, {&c[2], &c[3]},
                        {&c[4], &c[5]}, {&c[6], &c[7]}
                    };

                    ImDrawList* dl = ImGui::GetWindowDrawList();

                    // Draw quad lines
                    auto toCanvas = [&](float nx, float ny) -> ImVec2 {
                        return {canvasPos.x + nx * canvasSize.x,
                                canvasPos.y + ny * canvasSize.y};
                    };
                    ImVec2 ptsTL = toCanvas(c[0], c[1]);
                    ImVec2 ptsTR = toCanvas(c[2], c[3]);
                    ImVec2 ptsBL = toCanvas(c[4], c[5]);
                    ImVec2 ptsBR = toCanvas(c[6], c[7]);
                    ImU32 lineCol = IM_COL32(255, 255, 255, 200);
                    dl->AddLine(ptsTL, ptsTR, lineCol, 1.5f);
                    dl->AddLine(ptsTR, ptsBR, lineCol, 1.5f);
                    dl->AddLine(ptsBR, ptsBL, lineCol, 1.5f);
                    dl->AddLine(ptsBL, ptsTL, lineCol, 1.5f);

                    // Draggable handles for each corner
                    for (int k = 0; k < 4; ++k) {
                        float* cx = cornerPtrs[k][0];
                        float* cy = cornerPtrs[k][1];
                        ImVec2 handlePos = toCanvas(*cx, *cy);
                        ImU32 col = ImGui::ColorConvertFloat4ToU32(kCornerColors[k]);

                        // Draw handle circle
                        dl->AddCircleFilled(handlePos, 8.0f, col);
                        dl->AddCircle(handlePos, 8.0f, IM_COL32(255, 255, 255, 200), 12, 1.5f);

                        // Invisible drag button
                        char btnId[16];
                        snprintf(btnId, sizeof(btnId), "##h%d_%d", slotId, k);
                        ImGui::SetCursorScreenPos({handlePos.x - 10.0f, handlePos.y - 10.0f});
                        ImGui::InvisibleButton(btnId, {20.0f, 20.0f});

                        if (ImGui::IsItemHovered()) {
                            ImGui::SetTooltip(tr("%s (%.3f, %.3f) - drag to move"),
                                              kCornerNames[k], *cx, *cy);
                        }
                        if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0, 0.5f)) {
                            ImVec2 delta = ImGui::GetIO().MouseDelta;
                            // Un coin déjà hors de l'image (celui d'une zone) y reste tant qu'on ne le ramène pas.
                            *cx = std::clamp(*cx + delta.x / canvasSize.x, std::min(0.0f, *cx), std::max(1.0f, *cx));
                            *cy = std::clamp(*cy + delta.y / canvasSize.y, std::min(0.0f, *cy), std::max(1.0f, *cy));
                        }
                        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) {
                            // Double-click: reset this corner to identity
                            static const float kId[8] = {0.f,0.f, 1.f,0.f, 0.f,1.f, 1.f,1.f};
                            *cx = kId[k * 2];
                            *cy = kId[k * 2 + 1];
                        }
                    }

                    // Reset cursor after canvas
                    ImGui::SetCursorScreenPos({canvasPos.x, canvasPos.y + canvasSize.y + 4.0f});

                    // Numeric precision controls
                    if (ImGui::TreeNode(trLabel("Advanced (numeric)"))) {
                        const char* labels[4] = {"TL", "TR", "BL", "BR"};
                        for (int k = 0; k < 4; ++k) {
                            ImGui::PushStyleColor(ImGuiCol_Text,
                                ImGui::ColorConvertFloat4ToU32(kCornerColors[k]));
                            ImGui::Text("%s", labels[k]);
                            ImGui::PopStyleColor();
                            ImGui::SameLine();
                            char xid[32], yid[32];
                            snprintf(xid, sizeof(xid), "X##c%d%d", slotId, k);
                            snprintf(yid, sizeof(yid), "Y##c%d%d", slotId, k);
                            ImGui::SetNextItemWidth(80.0f);
                            ImGui::DragFloat(xid, cornerPtrs[k][0], 0.001f, -0.5f, 1.5f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
                            ImGui::SameLine();
                            ImGui::SetNextItemWidth(80.0f);
                            ImGui::DragFloat(yid, cornerPtrs[k][1], 0.001f, -0.5f, 1.5f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
                        }
                        ImGui::TreePop();
                    }
                }
            }

            // ── Edge Blend Section (v3.4) ───────────────────────────────
            if (ImGui::CollapsingHeader(trLabel("Edge Blend###blend"))) {
                bool blendOn = slot->blendEnabled;
                if (ImGui::Checkbox(trLabel("Enable Blend"), &blendOn)) {
                    if (blendOn) mgr->enableBlend(slotId);
                    else         mgr->disableBlend(slotId);
                }
                ImGui::SameLine();
                if (ImGui::Button(trLabel("Reset Blend"))) {
                    slot->blendProfile.reset();
                }

                if (slot->blendEnabled || slot->blendProfile.isActive()) {
                    ImGui::SetNextItemWidth(200.0f);
                    ImGui::SliderFloat(trLabel("Left##bl"),   &slot->blendProfile.left,   0.0f, 0.5f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
                    ImGui::SetNextItemWidth(200.0f);
                    ImGui::SliderFloat(trLabel("Right##br"),  &slot->blendProfile.right,  0.0f, 0.5f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
                    ImGui::SetNextItemWidth(200.0f);
                    ImGui::SliderFloat(trLabel("Top##bt"),    &slot->blendProfile.top,    0.0f, 0.5f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
                    ImGui::SetNextItemWidth(200.0f);
                    ImGui::SliderFloat(trLabel("Bottom##bb"), &slot->blendProfile.bottom, 0.0f, 0.5f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
                    ImGui::SetNextItemWidth(200.0f);
                    ImGui::SliderFloat(trLabel("Gamma##bg"),  &slot->blendProfile.gamma,  1.0f, 3.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
                } else {
                    ImGui::TextDisabled(tr("(Enable blend to configure edges)"));
                }
            }

            // ── Grid Warp Section (v3.4 Lot K) ─────────────────────────────
            if (ImGui::CollapsingHeader(trLabel("Grid Warp (4x4)###gridwarp"))) {
                bool gwOn = slot->gridWarpEnabled;
                if (ImGui::Checkbox(trLabel("Enable Grid Warp##gwen"), &gwOn)) {
                    if (gwOn) mgr->enableGridWarp(slotId);
                    else      mgr->disableGridWarp(slotId);
                }
                ImGui::SameLine();
                if (ImGui::Button(trLabel("Reset Grid##gwreset"))) {
                    slot->gridWarpProfile.reset();
                }

                if (!slot->gridWarpEnabled) {
                    ImGui::TextDisabled(tr("(Enable grid warp to edit control points)"));
                } else {
                    if (slot->warpEnabled) ImGui::TextDisabled(tr("(The four corners are used instead: switch off Warp above)"));
                    // Canvas: show 4x4 grid of draggable handles on top of the preview
                    ImVec2 canvasSize(320.0f, 180.0f);
                    ImVec2 canvasPos = ImGui::GetCursorScreenPos();

                    // Background preview — zone-cropped
                    ImTextureID tex = mgr->getTextureID(*slot);
                    if (tex) {
                        const auto part = mgr->shownPart(*slot);
                        ImGui::Image(tex, canvasSize, part.from, part.to);
                    } else {
                        ImGui::Dummy(canvasSize);
                        ImDrawList* dl = ImGui::GetWindowDrawList();
                        dl->AddRectFilled(canvasPos,
                            {canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y},
                            IM_COL32(30, 30, 30, 255));
                    }

                    ImDrawList* dl = ImGui::GetWindowDrawList();
                    auto& gw = slot->gridWarpProfile;
                    constexpr int N = GridWarpProfile::N;

                    auto toCanvas = [&](float nx, float ny) -> ImVec2 {
                        return {canvasPos.x + nx * canvasSize.x,
                                canvasPos.y + ny * canvasSize.y};
                    };

                    // Draw grid lines (horizontal and vertical)
                    ImU32 lineCol = IM_COL32(180, 180, 180, 120);
                    for (int r = 0; r < N; ++r) {
                        for (int c = 0; c < N - 1; ++c) {
                            dl->AddLine(
                                toCanvas(gw.getX(r, c),   gw.getY(r, c)),
                                toCanvas(gw.getX(r, c+1), gw.getY(r, c+1)),
                                lineCol, 1.0f);
                        }
                    }
                    for (int c = 0; c < N; ++c) {
                        for (int r = 0; r < N - 1; ++r) {
                            dl->AddLine(
                                toCanvas(gw.getX(r,   c), gw.getY(r,   c)),
                                toCanvas(gw.getX(r+1, c), gw.getY(r+1, c)),
                                lineCol, 1.0f);
                        }
                    }

                    // Draggable handles for each control point
                    for (int r = 0; r < N; ++r) {
                        for (int c = 0; c < N; ++c) {
                            float px = gw.getX(r, c);
                            float py = gw.getY(r, c);
                            ImVec2 hPos = toCanvas(px, py);

                            // Color: corners=yellow, edges=cyan, interior=white
                            bool isCorner = (r == 0 || r == N-1) && (c == 0 || c == N-1);
                            bool isEdge   = !isCorner && (r == 0 || r == N-1 || c == 0 || c == N-1);
                            ImU32 hCol = isCorner ? IM_COL32(255,200,0,255)
                                       : isEdge   ? IM_COL32(0,200,255,255)
                                                  : IM_COL32(255,255,255,200);
                            dl->AddCircleFilled(hPos, 5.0f, hCol);
                            dl->AddCircle(hPos, 5.0f, IM_COL32(255,255,255,180), 8, 1.0f);

                            char btnId[24];
                            snprintf(btnId, sizeof(btnId), "##gw%d_%d_%d", slotId, r, c);
                            ImGui::SetCursorScreenPos({hPos.x - 7.0f, hPos.y - 7.0f});
                            ImGui::InvisibleButton(btnId, {14.0f, 14.0f});

                            if (ImGui::IsItemHovered()) {
                                ImGui::SetTooltip(tr("(%d,%d) src=(%.3f,%.3f)"), r, c, px, py);
                            }
                            if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0, 0.5f)) {
                                ImVec2 delta = ImGui::GetIO().MouseDelta;
                                float nx = std::clamp(px + delta.x / canvasSize.x, 0.0f, 1.0f);
                                float ny = std::clamp(py + delta.y / canvasSize.y, 0.0f, 1.0f);
                                gw.setPoint(r, c, nx, ny);
                            }
                            if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) {
                                // Reset to identity
                                gw.setPoint(r, c,
                                    static_cast<float>(c) / static_cast<float>(N - 1),
                                    static_cast<float>(r) / static_cast<float>(N - 1));
                            }
                        }
                    }
                    ImGui::SetCursorScreenPos({canvasPos.x, canvasPos.y + canvasSize.y + 4.0f});
                    ImGui::TextDisabled(tr("Drag handles to warp | Double-click to reset point"));
                }
            }

            // ── Texture Sharing Output (v3.4 Lot H + Lot N cross-platform) ──
            {
                if (ImGui::CollapsingHeader((std::string(getTextureShareLabel()) + "###texshare").c_str())) {
                    if (!isTextureShareAvailable()) {
                        ImGui::TextDisabled(tr("%s is not included in this version of BBFx: nothing is sent."), getTextureShareLabel());
                    }
                    ImGui::BeginDisabled(!isTextureShareAvailable() && !slot->textureShareEnabled);
                    bool texShareOn = slot->textureShareEnabled;
                    if (ImGui::Checkbox(trLabel("Enable##txs"), &texShareOn)) {
                        if (texShareOn) {
                            mgr->enableTextureShare(slotId, slot->textureShareSourceName);
                            ToastSystem::instance().toast(trWith("{} enabled on output {}", std::string(getTextureShareLabel()), slotId));
                        } else {
                            mgr->disableTextureShare(slotId);
                            ToastSystem::instance().toast(trWith("{} disabled on output {}", std::string(getTextureShareLabel()), slotId));
                        }
                    }
                    ImGui::EndDisabled();
                    if (slot->textureShareEnabled && isTextureShareAvailable()) {
                        ImGui::SameLine();
                        ImGui::TextColored(ImVec4(0.2f, 1.f, 0.2f, 1.f), tr("Active"));
                    }
                    char nameBuf[128] = {};
                    std::strncpy(nameBuf, slot->textureShareSourceName.c_str(), sizeof(nameBuf) - 1);
                    ImGui::SetNextItemWidth(220.f);
                    if (ImGui::InputText(trLabel("Source Name##txsn"), nameBuf, sizeof(nameBuf))) {
                        slot->textureShareSourceName = nameBuf;
                        if (slot->textureShareEnabled && slot->textureSender) {
                            slot->textureSender->setName(slot->textureShareSourceName);
                        }
                    }
                }
            }

            ImGui::PopID();
            ImGui::Separator();
        }
    }

    mgr->tellZones(mGesture.atStart());     // avant la fin du geste : l'annulation rend aussi la zone
    mGesture.end(*mgr);
    ImGui::End();
}

} // namespace bbfx
