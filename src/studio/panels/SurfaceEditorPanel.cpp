#include "SurfaceEditorPanel.h"
#include "PanelText.h"
#include "../../core/KeptGlState.h"
#include "../../core/Language.h"
#include "PerformanceModePanel.h"
#include "../FileDialogs.h"
#include "../SurfaceMap.h"
#include "../OutputManager.h"
#include "../StudioEngine.h"
#include "../ToastSystem.h"
#include "../commands/CommandManager.h"
#include <imgui.h>
#include <imgui_internal.h>
#include <SDL3/SDL.h>
#include <OgreCamera.h>
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <memory>
#include <tuple>
#include <utility>

// stb_image for background image loading (header-only; implementation
// lives in src/media/stb_image_impl.cpp so multiple TUs can share it).
#include <stb_image.h>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#  include <GL/gl.h>
#else
#  include <GL/gl.h>
#endif

namespace bbfx {

// ── Zone colour palette ───────────────────────────────────────────────────────

const ImVec4 SurfaceEditorPanel::kZoneColors[] = {
    {0.2f, 0.6f, 1.0f, 0.55f},  // blue
    {0.2f, 1.0f, 0.4f, 0.55f},  // green
    {1.0f, 0.6f, 0.1f, 0.55f},  // orange
    {1.0f, 0.2f, 0.8f, 0.55f},  // magenta
    {0.8f, 1.0f, 0.2f, 0.55f},  // yellow-green
    {0.6f, 0.2f, 1.0f, 0.55f},  // purple
    {0.2f, 1.0f, 1.0f, 0.55f},  // cyan
    {1.0f, 0.4f, 0.4f, 0.55f},  // red
};
const int SurfaceEditorPanel::kNumZoneColors =
    static_cast<int>(sizeof(kZoneColors) / sizeof(kZoneColors[0]));

// ── Destructor ────────────────────────────────────────────────────────────────

SurfaceEditorPanel::~SurfaceEditorPanel() {
    if (mBgTexture) {
        GLuint id = static_cast<GLuint>(mBgTexture);
        glDeleteTextures(1, &id);
        mBgTexture = 0;
    }
}

// GL_CLAMP_TO_EDGE is OpenGL 1.2 — define if not exposed by the Windows GL1.1 header
#ifndef GL_CLAMP_TO_EDGE
#  define GL_CLAMP_TO_EDGE 0x812F
#endif

constexpr const char* kAssignFirst = trLater("(assign the zone to an output to see these)");

// ── Background texture loading ────────────────────────────────────────────────

/// Load (or reload) the background image into a GL texture.
/// Called when backgroundImagePath changes.
static ImTextureID loadBgTexture(const std::string& path) {
    int w = 0, h = 0, ch = 0;
    unsigned char* data = stbi_load(path.c_str(), &w, &h, &ch, 4); // force RGBA
    if (!data) {
        std::cerr << "[SurfaceEditor] Failed to load background image: " << path << std::endl;
        return 0;
    }
    GLuint texId = 0;
    glGenTextures(1, &texId);
    glBindTexture(GL_TEXTURE_2D, texId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    glBindTexture(GL_TEXTURE_2D, 0);
    stbi_image_free(data);
    std::cout << "[SurfaceEditor] Background loaded: " << path << " (" << w << "x" << h << ")" << std::endl;
    return static_cast<ImTextureID>(texId);
}

// ── Gestes annulables ─────────────────────────────────────────────────────────

SurfaceEditorPanel::Plan SurfaceEditorPanel::plan() const {
    Plan now{*mSurfaceMap, {}, {}};
    if (!mOutputManager) return now;
    now.projection = mOutputManager->getProjection();
    for (const auto& slot : mOutputManager->getAllSlots()) now.shown.emplace_back(slot.id, slot.zoneId);
    return now;
}

void SurfaceEditorPanel::put(const Plan& wanted) {
    *mSurfaceMap = wanted.map;
    if (!mOutputManager) return;
    for (const auto& zone : mSurfaceMap->getAllZones())
        if (zone.outputSlotId >= 0 && !mOutputManager->getSlot(zone.outputSlotId)) mSurfaceMap->getZone(zone.id)->outputSlotId = -1;     // sortie fermée depuis
    for (const auto& [output, zone] : wanted.shown)
        if (auto* slot = mOutputManager->getSlot(output)) slot->zoneId = zone;
    mOutputManager->setProjection(wanted.projection);
}

void SurfaceEditorPanel::change(const std::string& title, const std::function<void()>& gesture) {
    closeField();
    const auto before = std::make_shared<const Plan>(plan());
    gesture();
    const auto after = std::make_shared<const Plan>(plan());
    CommandManager::instance().execute(std::make_unique<LambdaCommand>(title, [this, after] { put(*after); }, [this, before] { put(*before); }));
    if (mOutputManager) mGesture.begin(*mOutputManager);        // déjà rangé : pas une seconde commande
}

void SurfaceEditorPanel::endGesture(const Zone& before, const Zone& zone) {
    const auto place = [](const Zone& z) { return std::tie(z.name, z.x, z.y, z.width, z.height, z.customCamera, z.camera); };
    if (zone.id != before.id || place(zone) == place(before)) return;
    const auto set = [map = mSurfaceMap](const Zone& wanted) {
        if (auto* z = map->getZone(wanted.id)) std::tie(z->name, z->x, z->y, z->width, z->height, z->customCamera, z->camera)
            = std::tie(wanted.name, wanted.x, wanted.y, wanted.width, wanted.height, wanted.customCamera, wanted.camera);
    };
    CommandManager::instance().execute(std::make_unique<LambdaCommand>(trWith("Edit zone '{}'", zone.name),
        [set, after = zone] { set(after); }, [set, before] { set(before); }));
}

void SurfaceEditorPanel::fieldGesture(const Zone& before, const Zone& zone) {
    if (ImGui::IsItemActivated()) mFieldBefore = before;
    if (ImGui::IsItemDeactivatedAfterEdit() && mFieldBefore) endGesture(*mFieldBefore, zone);
    if (ImGui::IsItemDeactivated()) mFieldBefore.reset();
}

void SurfaceEditorPanel::forget() {
    mSelectedZoneId = -1;
    mDragging = mResizing = false;
    mFieldBefore.reset();
    mSizeBefore.reset();
    mGesture = {};
}

void SurfaceEditorPanel::closeField() {
    if (!mFieldBefore) return;
    const Zone before = *std::exchange(mFieldBefore, std::nullopt);
    if (const auto* zone = mSurfaceMap->getZone(before.id)) endGesture(before, *zone);
}

void SurfaceEditorPanel::addZone(float x, float y, float w, float h) {
    change(tr("Add Zone"), [&] { mSelectedZoneId = mSurfaceMap->addZone("", x, y, w, h); });
    ToastSystem::instance().toast(tr("Zone added"));
}

void SurfaceEditorPanel::removeAllZones() {
    change(tr("Reset All"), [this] {
        if (mOutputManager) for (const auto& zone : mSurfaceMap->getAllZones()) mOutputManager->assignZone(zone.id, -1);
        mSurfaceMap->clear();
    });
    mSelectedZoneId = -1;
    ToastSystem::instance().toast(tr("All zones cleared"));
}

void SurfaceEditorPanel::setPicture(const std::string& path) {
    change(tr(path.empty() ? "Clear Background" : "Import Background"), [&] { mSurfaceMap->backgroundImagePath = path; });
}

// ── Main render ───────────────────────────────────────────────────────────────

void SurfaceEditorPanel::render(StudioEngine* engine) {
    ImGui::Begin(trLabel("Surface Editor"));

    if (!mSurfaceMap) {
        ImGui::TextDisabled(tr("No SurfaceMap available."));
        ImGui::End();
        return;
    }

    if (mSelectedZoneId >= 0 && !mSurfaceMap->getZone(mSelectedZoneId)) mSelectedZoneId = -1;      // partie avec son projet, ou par Ctrl+Z

    // Reload background GL texture if path changed
    if (mSurfaceMap->backgroundImagePath != mLoadedBgPath) {
        const KeptGlState kept;
        if (mBgTexture) {
            GLuint id = static_cast<GLuint>(mBgTexture);
            glDeleteTextures(1, &id);
        }
        mBgTexture = mSurfaceMap->backgroundImagePath.empty()
                   ? 0
                   : loadBgTexture(mSurfaceMap->backgroundImagePath);
        mLoadedBgPath = mSurfaceMap->backgroundImagePath;
        if (!mBgTexture && !mLoadedBgPath.empty())
            ToastSystem::instance().toast(trWith("This background image could not be read: {}", mLoadedBgPath), ToastSeverity::Warning, 8.0f);
    }

    if (mOutputManager) mGesture.begin(*mOutputManager);
    renderToolbar(engine);
    ImGui::Separator();

    // Split: canvas on left, properties on right.
    float availW = ImGui::GetContentRegionAvail().x;
    // La colonne des réglages garde sa place même vide : le plan ne bouge pas sous la souris quand une zone est choisie.
    const float propW = ImGui::CalcTextSize(tr(kAssignFirst)).x + 8.f;
    const float canvW = std::max(availW - propW - 8.f, 160.f);
    float canvH  = std::max(200.f, ImGui::GetContentRegionAvail().y - 30.f);

    ImVec2 canvasPos  = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = {canvW, canvH};

    renderCanvas(canvasPos, canvasSize);
    ImGui::SetCursorScreenPos({canvasPos.x + canvW + 8.f, canvasPos.y});
    ImGui::BeginGroup();
    if (mSelectedZoneId >= 0) renderProperties(engine);
    else ImGui::TextDisabled("%s", mSurfaceMap->size() > 0 ? tr("Click a zone to set it") : tr("Add a zone to begin"));
    ImGui::EndGroup();

    // Dimensions label.
    ImGui::SetCursorScreenPos({canvasPos.x, canvasPos.y + canvH + 4.f});
    ImGui::TextDisabled(tr("Canvas: %.1fm x %.1fm | Zones: %d"),
                        mSurfaceMap->canvasWidth, mSurfaceMap->canvasHeight,
                        mSurfaceMap->size());
    if (mOutputManager) mGesture.end(*mOutputManager);

    ImGui::End();
}

// ── Toolbar ───────────────────────────────────────────────────────────────────

void SurfaceEditorPanel::renderToolbar(StudioEngine* engine) {
    if (ImGui::Button(trLabel("Add Zone"))) {
        float cx = 0.25f + (mSurfaceMap->size() % 4) * 0.05f;
        float cy = 0.25f;
        addZone(cx, cy, 0.4f, 0.4f);
    }
    ImGui::SameLine();

    if (mSelectedZoneId >= 0) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.6f, 0.1f, 0.1f, 1.f));
        if (ImGui::Button(trLabel("Remove Zone"))) {
            removeSelectedZone();
        }
        ImGui::PopStyleColor();
        ImGui::SameLine();
    }

    if (ImGui::Button(trLabel("Reset All"))) {
        ImGui::OpenPopup("ConfirmResetAll");
    }
    if (ImGui::BeginPopup("ConfirmResetAll")) {
        ImGui::Text(tr("Remove ALL zones?"));
        if (ImGui::Button(trLabel("Yes"))) {
            removeAllZones();
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button(trLabel("Cancel"))) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }

    sameLineIfFits(tr("Capture Scene"));

    // Capture Scene button (v3.4 Lot O)
    if (ImGui::Button(trLabel("Capture Scene"))) {
        ImGui::OpenPopup("CaptureScenePopup");
    }
    if (ImGui::BeginPopup("CaptureScenePopup")) {
        if (mPerfPanel && mSurfaceMap) {
            const auto chords = chordNames ? chordNames() : std::vector<std::string>();
            if (chords.empty()) {
                ImGui::TextDisabled(tr("No chords - create chords in Timeline first"));
            } else {
                for (const auto& name : chords) {
                    bool hasScene = mPerfPanel->hasChordZoneSnapshot(name);
                    const auto shown = Language::instance().partName(name);
                    if (ImGui::MenuItem(((hasScene ? trWith("{} (has scene)", shown) : shown) + "###" + name).c_str())) {
                        Ogre::Camera* cam = nullptr;
                        if (engine)
                            cam = engine->getShownCamera();
                        mPerfPanel->captureChordZoneSnapshot(name, *mSurfaceMap, cam);
                        ToastSystem::instance().toast(trWith("Scene captured for chord '{}' ({} zones)", shown, mSurfaceMap->size()));
                    }
                }
            }
        } else {
            ImGui::TextDisabled(tr("Performance mode not available"));
        }
        ImGui::EndPopup();
    }

    sameLineIfFits(tr("Import Background"));

    if (ImGui::Button(trLabel("Import Background"))) {
        const auto picture = openFileDialog(nullptr, "Images (*.png;*.jpg)\0*.png;*.jpg\0All Files\0*.*\0", tr("Select Background Image"));
        if (!picture.empty()) {
            setPicture(picture);
            mLoadedBgPath.clear();      // relue même si c'est le même fichier
        }
    }

    if (!mSurfaceMap->backgroundImagePath.empty()) {
        sameLineIfFits(tr("Clear Background"));
        if (ImGui::Button(trLabel("Clear Background"))) {
            setPicture({});     // sa texture part à l'image suivante
        }
    }

    // Canvas size controls.
    const auto& style = ImGui::GetStyle();
    sameLineIfFits(ImGui::CalcTextSize("| x").x + ImGui::CalcTextSize(tr("Canvas:")).x + 120.0f + 4.0f * style.ItemSpacing.x);
    ImGui::TextDisabled("|");
    ImGui::SameLine();
    ImGui::TextDisabled(tr("Canvas:"));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(60.f);
    const auto sizeGesture = [this](std::pair<float, float> before) {
        const std::pair now{mSurfaceMap->canvasWidth, mSurfaceMap->canvasHeight};
        if (ImGui::IsItemActivated()) mSizeBefore = before;
        if (ImGui::IsItemDeactivatedAfterEdit() && mSizeBefore && *mSizeBefore != now) {
            const auto set = [map = mSurfaceMap](std::pair<float, float> size) { std::tie(map->canvasWidth, map->canvasHeight) = size; };
            CommandManager::instance().execute(std::make_unique<LambdaCommand>(tr("Canvas size"), [set, now] { set(now); }, [set, first = *mSizeBefore] { set(first); }));
        }
        if (ImGui::IsItemDeactivated()) mSizeBefore.reset();
    };
    std::pair size{mSurfaceMap->canvasWidth, mSurfaceMap->canvasHeight};
    ImGui::DragFloat("##cw", &mSurfaceMap->canvasWidth, 0.1f, 0.5f, 100.f, "%.1fm", ImGuiSliderFlags_AlwaysClamp);
    sizeGesture(size);
    ImGui::SameLine();
    ImGui::TextDisabled("x");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(60.f);
    size = {mSurfaceMap->canvasWidth, mSurfaceMap->canvasHeight};
    ImGui::DragFloat("##ch", &mSurfaceMap->canvasHeight, 0.1f, 0.5f, 50.f, "%.1fm", ImGuiSliderFlags_AlwaysClamp);
    sizeGesture(size);
}

// ── Canvas ────────────────────────────────────────────────────────────────────

ImVec2 SurfaceEditorPanel::canvasToNorm(ImVec2 canvasPos, ImVec2 canvasSize, ImVec2 screenPos) const {
    return {
        (screenPos.x - canvasPos.x) / canvasSize.x,
        (screenPos.y - canvasPos.y) / canvasSize.y
    };
}

int SurfaceEditorPanel::zoneAtPos(float nx, float ny) const {
    if (!mSurfaceMap) return -1;
    // Iterate in reverse to hit top-most zone first.
    const auto& zones = mSurfaceMap->getAllZones();
    for (int i = static_cast<int>(zones.size()) - 1; i >= 0; --i) {
        const auto& z = zones[i];
        if (nx >= z.x && nx <= z.x + z.width &&
            ny >= z.y && ny <= z.y + z.height) {
            return z.id;
        }
    }
    return -1;
}

void SurfaceEditorPanel::renderCanvas(ImVec2 canvasPos, ImVec2 canvasSize) {
    mPlanRect = {canvasPos.x, canvasPos.y, canvasSize.x, canvasSize.y};
    ImDrawList* dl = ImGui::GetWindowDrawList();

    // Canvas background.
    dl->AddRectFilled(canvasPos,
                      {canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y},
                      IM_COL32(30, 30, 35, 255));
    dl->AddRect(canvasPos,
                {canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y},
                IM_COL32(80, 80, 90, 255), 2.f);

    // Grid (1m spacing).
    float scaleX = canvasSize.x / mSurfaceMap->canvasWidth;
    float scaleY = canvasSize.y / mSurfaceMap->canvasHeight;
    ImU32 gridCol = IM_COL32(55, 55, 65, 255);
    for (float mx = 1.f; mx < mSurfaceMap->canvasWidth; mx += 1.f) {
        float px = canvasPos.x + mx * scaleX;
        dl->AddLine({px, canvasPos.y}, {px, canvasPos.y + canvasSize.y}, gridCol);
    }
    for (float my = 1.f; my < mSurfaceMap->canvasHeight; my += 1.f) {
        float py = canvasPos.y + my * scaleY;
        dl->AddLine({canvasPos.x, py}, {canvasPos.x + canvasSize.x, py}, gridCol);
    }

    // Background image (if any) — chargée via loadBgTexture() depuis
    // backgroundImagePath (cf. plus haut), dessinée ici en overlay teinté.
    if (mBgTexture) {
        dl->AddImage(mBgTexture, canvasPos,
                     {canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y},
                     {0, 0}, {1, 1}, IM_COL32(255, 255, 255, 120));
    }

    // Zones.
    const auto& zones = mSurfaceMap->getAllZones();
    for (size_t zi = 0; zi < zones.size(); ++zi) {
        const auto& z = zones[zi];
        ImVec4 colV = kZoneColors[zi % kNumZoneColors];
        if (z.outputSlotId < 0) { colV.x *= 0.4f; colV.y *= 0.4f; colV.z *= 0.4f; } // grey if unassigned

        ImVec2 zMin = {canvasPos.x + z.x * canvasSize.x,        canvasPos.y + z.y * canvasSize.y};
        ImVec2 zMax = {canvasPos.x + (z.x + z.width) * canvasSize.x, canvasPos.y + (z.y + z.height) * canvasSize.y};

        ImU32 fillCol   = ImGui::ColorConvertFloat4ToU32(colV);
        ImU32 borderCol = (z.id == mSelectedZoneId) ? IM_COL32(255, 255, 80, 255) : IM_COL32(180, 180, 200, 200);
        float borderW   = (z.id == mSelectedZoneId) ? 2.5f : 1.0f;

        dl->AddRectFilled(zMin, zMax, fillCol, 3.f);
        dl->AddRect(zMin, zMax, borderCol, 3.f, 0, borderW);

        // Zone name.
        char label[128];
        snprintf(label, sizeof(label), "%s", z.name.c_str());
        float cx = (zMin.x + zMax.x) * 0.5f;
        float cy = (zMin.y + zMax.y) * 0.5f;
        dl->AddText({cx - ImGui::CalcTextSize(label).x * 0.5f, cy - ImGui::GetTextLineHeight() * (z.outputSlotId >= 0 ? 1.0f : 0.5f)},
                    IM_COL32(255, 255, 255, 230), label);

        // Output assignment.
        if (z.outputSlotId >= 0) {
            char outLabel[32];
            snprintf(outLabel, sizeof(outLabel), tr("-> Out %d"), z.outputSlotId);
            dl->AddText({cx - ImGui::CalcTextSize(outLabel).x * 0.5f, cy},
                        IM_COL32(200, 230, 255, 200), outLabel);
        }

        // Resize handles (8 handles) for selected zone.
        if (z.id == mSelectedZoneId) {
            const float hs = 6.f; // handle size
            ImVec2 handles[8] = {
                {zMin.x, zMin.y},                         // TL
                {(zMin.x + zMax.x) * 0.5f, zMin.y},       // T
                {zMax.x, zMin.y},                          // TR
                {zMax.x, (zMin.y + zMax.y) * 0.5f},       // R
                {zMax.x, zMax.y},                          // BR
                {(zMin.x + zMax.x) * 0.5f, zMax.y},       // B
                {zMin.x, zMax.y},                          // BL
                {zMin.x, (zMin.y + zMax.y) * 0.5f},       // L
            };
            for (const auto& h : handles) {
                dl->AddRectFilled({h.x - hs, h.y - hs}, {h.x + hs, h.y + hs},
                                  IM_COL32(255, 255, 255, 200));
            }
        }
    }

    // Context menu (right-click on empty canvas).
    ImGui::SetCursorScreenPos(canvasPos);
    ImGui::InvisibleButton("##canvas", canvasSize,
                           ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
    // Un clic sur le plan termine d'abord le champ en cours : c'est un geste à part, sur la zone d'avant.
    if (ImGui::IsItemHovered() && (ImGui::IsMouseClicked(ImGuiMouseButton_Left) || ImGui::IsMouseClicked(ImGuiMouseButton_Right))) closeField();

    ImVec2 mousePos = ImGui::GetMousePos();
    ImVec2 normPos  = canvasToNorm(canvasPos, canvasSize, mousePos);

    // Right-click context menu.
    if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
        int hitId = zoneAtPos(normPos.x, normPos.y);
        if (hitId >= 0) {
            mSelectedZoneId = hitId;
            ImGui::OpenPopup("ZoneCtxMenu");
        } else {
            mMenuAt = normPos;
            ImGui::OpenPopup("CanvasCtxMenu");
        }
    }

    if (ImGui::BeginPopup("ZoneCtxMenu")) {
        auto* zone = mSurfaceMap->getZone(mSelectedZoneId);
        if (zone) {
            ImGui::TextDisabled(tr("Zone: %s"), zone->name.c_str());
            ImGui::Separator();
            if (ImGui::MenuItem(trLabel("Delete"))) {
                removeSelectedZone();
            }
        }
        ImGui::EndPopup();
    }

    if (ImGui::BeginPopup("CanvasCtxMenu")) {
        if (ImGui::MenuItem(trLabel("Add Zone Here"))) {
            float w = 0.3f, h = 0.3f;
            float x = std::clamp(mMenuAt.x - w * 0.5f, 0.f, 1.f - w);
            float y = std::clamp(mMenuAt.y - h * 0.5f, 0.f, 1.f - h);
            addZone(x, y, w, h);
        }
        ImGui::EndPopup();
    }

    // Left-click: check resize handles first, then select zone or start drag.
    if (ImGui::IsItemHovered()) {
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            // Check resize handles for the selected zone.
            bool startedResize = false;
            if (mSelectedZoneId >= 0) {
                auto* selZone = mSurfaceMap->getZone(mSelectedZoneId);
                if (selZone) {
                    float hx[8], hy[8];
                    float zx = selZone->x, zy = selZone->y;
                    float zw = selZone->width, zh = selZone->height;
                    hx[0] = zx;        hy[0] = zy;           // TL
                    hx[1] = zx+zw*0.5f; hy[1] = zy;          // T
                    hx[2] = zx+zw;     hy[2] = zy;           // TR
                    hx[3] = zx+zw;     hy[3] = zy+zh*0.5f;   // R
                    hx[4] = zx+zw;     hy[4] = zy+zh;        // BR
                    hx[5] = zx+zw*0.5f; hy[5] = zy+zh;       // B
                    hx[6] = zx;        hy[6] = zy+zh;        // BL
                    hx[7] = zx;        hy[7] = zy+zh*0.5f;   // L

                    constexpr float kReach = 8.0f;      // en pixels, dans les deux sens
                    for (int i = 0; i < 8; ++i) {
                        if (std::abs(normPos.x - hx[i]) * canvasSize.x <= kReach && std::abs(normPos.y - hy[i]) * canvasSize.y <= kReach) {
                            mBefore = *selZone;
                            mResizing     = true;
                            mResizeHandle = i;
                            mDragOriginX  = normPos.x;
                            mDragOriginY  = normPos.y;
                            mDragZoneX    = selZone->x;
                            mDragZoneY    = selZone->y;
                            mDragZoneW    = selZone->width;
                            mDragZoneH    = selZone->height;
                            startedResize = true;
                            break;
                        }
                    }
                }
            }

            if (!startedResize) {
                int hitId = zoneAtPos(normPos.x, normPos.y);
                mSelectedZoneId = hitId;
                if (hitId >= 0) {
                    auto* zone = mSurfaceMap->getZone(hitId);
                    if (zone) {
                        mBefore = *zone;
                        mDragging    = true;
                        mDragOriginX = normPos.x;
                        mDragOriginY = normPos.y;
                        mDragZoneX   = zone->x;
                        mDragZoneY   = zone->y;
                        mDragZoneW   = zone->width;
                        mDragZoneH   = zone->height;
                    }
                }
            }
        }
    }

    // Resize zone via handles.
    constexpr float kMinSize = 0.05f;
    if (mResizing && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        auto* zone = mSelectedZoneId >= 0 ? mSurfaceMap->getZone(mSelectedZoneId) : nullptr;
        if (zone) {
            float dx = normPos.x - mDragOriginX;
            float dy = normPos.y - mDragOriginY;
            float nx = mDragZoneX, ny = mDragZoneY;
            float nw = mDragZoneW, nh = mDragZoneH;

            switch (mResizeHandle) {
                case 0: nx += dx; ny += dy; nw -= dx; nh -= dy; break; // TL
                case 1:           ny += dy;           nh -= dy; break; // T
                case 2:           ny += dy; nw += dx; nh -= dy; break; // TR
                case 3:                     nw += dx;           break; // R
                case 4:                     nw += dx; nh += dy; break; // BR
                case 5:                               nh += dy; break; // B
                case 6: nx += dx;           nw -= dx; nh += dy; break; // BL
                case 7: nx += dx;           nw -= dx;           break; // L
            }

            // Enforce minimum size
            if (nw < kMinSize) { nw = kMinSize; nx = mDragZoneX + mDragZoneW - kMinSize; }
            if (nh < kMinSize) { nh = kMinSize; ny = mDragZoneY + mDragZoneH - kMinSize; }
            // Clamp to canvas bounds [0, 1]
            if (nx < 0.f) { nw += nx; nx = 0.f; }
            if (ny < 0.f) { nh += ny; ny = 0.f; }
            if (nx + nw > 1.f) nw = 1.f - nx;
            if (ny + nh > 1.f) nh = 1.f - ny;
            // Final min size check after clamping
            if (nw >= kMinSize && nh >= kMinSize) {
                zone->x = nx; zone->y = ny;
                zone->width = nw; zone->height = nh;
            }
        }
    }

    // Drag zone (move).
    if (mDragging && !mResizing && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        auto* zone = mSelectedZoneId >= 0 ? mSurfaceMap->getZone(mSelectedZoneId) : nullptr;
        if (zone) {
            float dx = normPos.x - mDragOriginX;
            float dy = normPos.y - mDragOriginY;
            zone->x = std::clamp(mDragZoneX + dx, 0.f, 1.f - zone->width);
            zone->y = std::clamp(mDragZoneY + dy, 0.f, 1.f - zone->height);
        }
    }
    if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
        if (const auto* zone = mDragging || mResizing ? mSurfaceMap->getZone(mSelectedZoneId) : nullptr) endGesture(mBefore, *zone);
        mDragging = false;
        mResizing = false;
        mResizeHandle = -1;
    }
}

// ── Properties panel ─────────────────────────────────────────────────────────

void SurfaceEditorPanel::renderProperties(StudioEngine* engine) {
    auto* zone = mSurfaceMap ? mSurfaceMap->getZone(mSelectedZoneId) : nullptr;
    if (!zone) return;

    ImGui::PushID(mSelectedZoneId);
    ImGui::TextDisabled(tr("Zone Properties"));
    ImGui::Separator();
    const Zone before = *zone;      // telle qu'elle était au début de cette image

    // Name.
    char nameBuf[128];
    std::strncpy(nameBuf, zone->name.c_str(), sizeof(nameBuf) - 1);
    nameBuf[sizeof(nameBuf) - 1] = '\0';
    ImGui::SetNextItemWidth(208.f);
    if (ImGui::InputText(trLabel("Name"), nameBuf, sizeof(nameBuf))) zone->name = nameBuf;
    fieldGesture(before, *zone);

    // Position.
    ImGui::SetNextItemWidth(100.f);
    ImGui::DragFloat("X##zx", &zone->x, 0.005f, 0.f, 1.f - zone->width, "%.3f", ImGuiSliderFlags_AlwaysClamp);
    fieldGesture(before, *zone);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100.f);
    ImGui::DragFloat("Y##zy", &zone->y, 0.005f, 0.f, 1.f - zone->height, "%.3f", ImGuiSliderFlags_AlwaysClamp);
    fieldGesture(before, *zone);

    // Size.
    ImGui::SetNextItemWidth(100.f);
    ImGui::DragFloat("W##zw", &zone->width, 0.005f, 0.05f, 1.f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
    fieldGesture(before, *zone);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100.f);
    ImGui::DragFloat("H##zh", &zone->height, 0.005f, 0.05f, 1.f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
    fieldGesture(before, *zone);
    zone->width  = std::clamp(zone->width, 0.01f, 1.f);
    zone->height = std::clamp(zone->height, 0.01f, 1.f);
    zone->x = std::clamp(zone->x, 0.f, 1.f - zone->width);
    zone->y = std::clamp(zone->y, 0.f, 1.f - zone->height);

    ImGui::Separator();

    // Output slot assignment.
    ImGui::TextDisabled(tr("Output:"));
    if (ImGui::Button(trLabel("None##out")) && mOutputManager) mOutputManager->assignZone(zone->id, -1);
    if (mOutputManager) {
        for (const auto& slot : mOutputManager->getAllSlots()) {
            const std::string label = trWith("Out {}", slot.id);
            sameLineIfFits(label.c_str());
            const bool selected = zone->outputSlotId == slot.id;
            if (selected) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.5f, 0.9f, 1.f));
            if (ImGui::Button((label + "##outbtn").c_str())) mOutputManager->assignZone(zone->id, slot.id);
            if (selected) ImGui::PopStyleColor();
        }
    }

    ImGui::Separator();

    // Camera section.
    ImGui::TextDisabled(tr("Camera:"));
    const auto* sceneView = engine ? engine->getShownCamera() : nullptr;
    if (ImGui::Checkbox(trLabel("Custom Camera"), &zone->customCamera) && zone->customCamera && !zone->camera)
        zone->camera = sceneView ? ZoneCamera::of(*sceneView) : ZoneCamera{};
    fieldGesture(before, *zone);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("The output of this zone shows the scene from its own point of view,\ninstead of its part of the common image"));
    if (zone->customCamera && zone->camera) {
        auto& camera = *zone->camera;
        ImGui::SetNextItemWidth(200.f);
        ImGui::DragFloat3(trLabel("Position##zcam"), camera.position, 0.5f);
        fieldGesture(before, *zone);
        ImGui::SetNextItemWidth(96.f);
        ImGui::DragFloat(trLabel("Turn##zcam"), &camera.yaw, 0.5f, -180.f, 180.f, "%.1f deg");
        fieldGesture(before, *zone);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(96.f);
        ImGui::DragFloat(trLabel("Tilt##zcam"), &camera.pitch, 0.5f, -89.f, 89.f, "%.1f deg");
        fieldGesture(before, *zone);
        ImGui::SetNextItemWidth(96.f);
        ImGui::DragFloat(trLabel("Lens##zcam"), &camera.fov, 0.5f, 5.f, 170.f, "%.1f deg");
        fieldGesture(before, *zone);
        if (sceneView && ImGui::Button(trLabel("Take the view of the scene"))) {
            camera = ZoneCamera::of(*sceneView);
            endGesture(before, *zone);
        }
    }

    ImGui::Separator();

    renderZoneProjection(*zone);
    ImGui::PopID();
}

void SurfaceEditorPanel::renderZoneProjection(Zone& zone) {
    if (!mOutputManager) return;
    const auto* slot = mOutputManager->getSlot(zone.outputSlotId);
    if (!slot) ImGui::TextColored(ImVec4(0.9f, 0.7f, 0.2f, 1.0f), "%s", tr(kAssignFirst));

    // Un réglage encore neutre part de celui de la sortie : cocher la case ne fait rien sauter à l'écran.
    ImGui::TextDisabled(tr("Per-Zone Warp:"));
    bool warp = zone.warpEnabled;
    WarpProfile shape = zone.warpProfile;
    bool changed = ImGui::Checkbox(trLabel("Enable##zonewarp"), &warp);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Replaces the warp of the output, which comes back when you untick it"));
    if (changed && warp && slot && shape.isIdentity()) shape = slot->warpProfile;
    if (warp) {
        ImGui::SameLine();
        if (ImGui::Button(trLabel("Reset##zwreset"))) { shape.reset(); changed = true; }
        static constexpr const char* kCorners[4] = {trLater("Top left"), trLater("Top right"), trLater("Bottom left"), trLater("Bottom right")};
        for (int i = 0; i < 4; ++i) {
            ImGui::SetNextItemWidth(160.0f);
            changed |= ImGui::DragFloat2(trLabel(kCorners[i]), &shape.corners[i * 2], 0.002f, -0.5f, 1.5f, "%.3f");
        }
    }
    if (changed) mOutputManager->setZoneWarp(zone, warp, shape);

    ImGui::TextDisabled(tr("Per-Zone Blend:"));
    bool blend = zone.blendEnabled;
    BlendProfile edges = zone.blendProfile;
    changed = ImGui::Checkbox(trLabel("Enable##zoneblend"), &blend);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Replaces the edge blend of the output, which comes back when you untick it"));
    if (changed && blend && slot && !edges.isActive()) edges = slot->blendProfile;
    if (blend) {
        ImGui::SameLine();
        if (ImGui::Button(trLabel("Reset##zbreset"))) { edges.reset(); changed = true; }
        const auto side = [&](const char* label, float& value, float lo, float hi) {
            ImGui::SetNextItemWidth(160.0f);
            changed |= ImGui::SliderFloat(label, &value, lo, hi, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        };
        side(trLabel("Left##zb"), edges.left, 0.0f, 0.5f);
        side(trLabel("Right##zb"), edges.right, 0.0f, 0.5f);
        side(trLabel("Top##zb"), edges.top, 0.0f, 0.5f);
        side(trLabel("Bottom##zb"), edges.bottom, 0.0f, 0.5f);
        side(trLabel("Gamma##zb"), edges.gamma, 1.0f, 3.0f);
    }
    if (changed) mOutputManager->setZoneBlend(zone, blend, edges);
}

void SurfaceEditorPanel::removeSelectedZone() {
    const auto* zone = mSurfaceMap->getZone(mSelectedZoneId);
    if (!zone) return;
    CommandManager::instance().execute(std::make_unique<LambdaCommand>(tr("Remove Zone"),
        [map = mSurfaceMap, outputs = mOutputManager, id = zone->id] { if (outputs) outputs->removeZone(id); else map->removeZone(id); },
        [map = mSurfaceMap, outputs = mOutputManager, kept = *zone] {
            map->putBack(kept);
            if (outputs && outputs->getSlot(kept.outputSlotId)) outputs->assignZone(kept.id, kept.outputSlotId);
        }));
    mSelectedZoneId = -1;
    ToastSystem::instance().toast(tr("Zone removed"));
}

} // namespace bbfx
