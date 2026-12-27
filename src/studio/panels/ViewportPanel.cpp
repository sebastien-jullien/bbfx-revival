#include "ViewportPanel.h"
#include "../../core/Animator.h"
#include "../../core/ParamSpec.h"
#include "../../core/Stage.h"
#include "../../core/Meter.h"
#include "../nodes/SceneNode.h"
#include "../nodes/SceneObjectNode.h"
#include "../ResourceEnumerator.h"
#include "../SettingsManager.h"
#include "../Debugger.h"
#include "../commands/NodeCommands.h"
#include "../commands/CommandManager.h"
#include "../commands/EditCommands.h"
#include <imgui.h>
#include <OgreRoot.h>
#include <OgreFrameListener.h>
#include <OgrePlane.h>
#include <OgreEntity.h>
#include <OgreSubEntity.h>
#include <OgreMaterial.h>
#include "../nodes/ShotNode.h"
#include <OgreMaterialManager.h>
#include <OgreTechnique.h>
#include <OgrePass.h>
#include <OgreTextureUnitState.h>
#include <SDL3/SDL.h>
#include <cmath>

namespace bbfx {

ViewportPanel::ViewportPanel(StudioEngine* engine)
    : mEngine(engine)
{
    // Les outils d'un décor partent avant lui : ils ont des objets dedans.
    Stage::sGoing = [this](const Stage& stage) {
        mViews.erase(&stage);
        if (mViewed != &stage) return;
        mCameraController = nullptr; mPicker = nullptr; mGrid = nullptr; mGizmo = nullptr;
        followStage();
    };
    followStage();
}

ViewportPanel::~ViewportPanel() { Stage::sGoing = nullptr; }

void ViewportPanel::followStage() {
    const auto& stages = Stages::instance();
    const auto shown = stages.getMix().to;
    if (mViewed != shown.get() || !mCameraController) {
        const std::string selected = mPicker ? mPicker->getSelectedNodeName() : std::string();
        if (mPicker) mPicker->selectByDAGName({});
        if (mGizmo) mGizmo->clearTarget();
        mViewed = shown.get();
        auto& view = mViews[mViewed];
        if (!view.camera) {
            auto* camera = mEngine->getShownCamera();
            auto* scene = camera->getSceneManager();
            view.camera = std::make_unique<ViewportCameraController>(scene, camera);
            view.picker = std::make_unique<ViewportPicker>(scene, camera);
            view.grid = std::make_unique<ViewportGrid>(scene);
            view.gizmo = std::make_unique<ViewportGizmo>(scene, camera);
            view.camera->setMode(mCameraMode);
            view.picker->setSelectionCallback([this](const std::string& name) { if (mSelectionFn) mSelectionFn(name); });
            if (const auto* node = shown ? SceneNode::find(shown->getName()) : nullptr)
                view.camera->setView(node->getParamSpec()->getParam("view")->stringVal);
        }
        mCameraController = view.camera.get();
        mPicker = view.picker.get();
        mGrid = view.grid.get();
        mGizmo = view.gizmo.get();
        const auto* node = selected.empty() ? nullptr : Animator::instance()->getRegisteredNode(selected);
        if (node && node->getStage() == shown) showSelected(selected);
    }
    if (const auto* scene = shown ? SceneNode::find(shown->getName()) : nullptr)
        scene->getParamSpec()->getParam("view")->stringVal = mCameraController->getView();
}

void ViewportPanel::setCameraMode(ViewportCameraController::Mode mode) {
    mCameraMode = mode;
    for (auto& [stage, view] : mViews) if (view.camera) view.camera->setMode(mode);
}

void ViewportPanel::setSelectionCallback(std::function<void(const std::string&)> fn) { mSelectionFn = std::move(fn); }

void ViewportPanel::updateOgreRender() {
    if (!mEngine) return;
    followStage();
    syncSize();

    auto* root = Ogre::Root::getSingletonPtr();
    if (!root) return;

    Ogre::FrameEvent evt;
    const auto* time = RootTimeNode::instance();
    evt.timeSinceLastEvent = evt.timeSinceLastFrame = time ? time->getOutputs().at("dt")->getValue() : 0.0f;
    root->_fireFrameStarted(evt);

    mEngine->updateRenderTarget();

    root->_fireFrameRenderingQueued(evt);   // compte l'image : textures animées et particules avancent
    root->_fireFrameEnded(evt);
}

void ViewportPanel::syncSize() {
    // The RT uses the main window size as reference — not the panel size.
    // This gives outputs and performance mode a consistent, high-res source.
    // The viewport panel displays the RT in "cover" mode (see render()).
    int winW = 0, winH = 0;
    SDL_GetWindowSize(mEngine->getSDLWindow(), &winW, &winH);
    const auto& settings = SettingsManager::instance().get();
    float scale = std::clamp(settings.viewportScale, 0.25f, 2.0f);
    if (settings.adaptiveScale) scale *= mAdaptive.advance(Meter::instance().getGpu(), ImGui::GetIO().DeltaTime);
    else mAdaptive.reset();
    const auto w = static_cast<uint32_t>(static_cast<float>(winW > 0 ? winW : 1280) * scale);
    const auto h = static_cast<uint32_t>(static_cast<float>(winH > 0 ? winH : 720) * scale);
    mEngine->resizeRenderTexture(w, h);
    mLastWidth  = w;
    mLastHeight = h;
}

std::string ViewportPanel::objectUnderDrop(const ImVec2& imageMin, const ImVec2& imageMax) {
    if (!mPicker) return {};
    const std::string chosen = mPicker->getSelectedNodeName();
    const ImVec2 mouse = ImGui::GetMousePos();
    const float width = imageMax.x - imageMin.x, height = imageMax.y - imageMin.y;
    if (width > 0.0f && height > 0.0f)
        if (auto* hit = mPicker->pick((mouse.x - imageMin.x) / width, (mouse.y - imageMin.y) / height))
            mPicker->select(hit);
    // Un objet sans nœud (copie d'un effet Perlin) laisse la place au choix précédent.
    const std::string under = mPicker->getSelectedNodeName();
    return under.empty() ? chosen : under;
}

void ViewportPanel::render() {
    ImGui::Begin("Viewport", nullptr,
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    ImVec2 panelSize = ImGui::GetContentRegionAvail();
    if (panelSize.x < 1.0f) panelSize.x = 1.0f;
    if (panelSize.y < 1.0f) panelSize.y = 1.0f;

    // Render toolbar at the top
    mToolbar.render();

    // Un plan existe dans ce décor : qui conduit la caméra ?
    auto& show = ShowCamera::instance();
    if (const auto* shot = show.getShot(mEngine->getShownCamera()->getSceneManager())) {
        ImGui::SameLine();
        const std::string label = (show.isFree() ? std::string("Free camera") : "Shot: " + shot->getName()) + "###show_camera";
        if (ImGui::SmallButton(label.c_str())) show.setFree(!show.isFree());
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", show.isFree() ? "You are holding the camera. Click to see what the show sees."
                                                                          : "The show holds the camera. Click, or move the view, to take it.");
    }

    // Sync toolbar state to grid
    if (mGrid) {
        mGrid->setVisible(mToolbar.isGridOn() && mToolbar.areOverlaysOn());
    }

    // Recalculate available size after toolbar
    panelSize = ImGui::GetContentRegionAvail();
    if (panelSize.x < 1.0f) panelSize.x = 1.0f;
    if (panelSize.y < 1.0f) panelSize.y = 1.0f;

    mPendingW = static_cast<uint32_t>(panelSize.x);
    mPendingH = static_cast<uint32_t>(panelSize.y);

    const ImTextureID texId = mEngine->getRenderTextureID();
    if (texId) {
        // Cover mode: fill the panel without distortion, cropping edges that overflow.
        // Like CSS background-size:cover — no bars, no stretch.
        float rtW = static_cast<float>(mLastWidth);
        float rtH = static_cast<float>(mLastHeight);
        float panelRatio = panelSize.x / panelSize.y;
        float rtRatio    = rtW / rtH;

        float uMin = 0.0f, vMin = 0.0f, uMax = 1.0f, vMax = 1.0f;
        if (panelRatio < rtRatio) {
            // Panel is more portrait than RT → crop left/right
            float visibleFrac = panelRatio / rtRatio;
            float margin = (1.0f - visibleFrac) * 0.5f;
            uMin = margin;
            uMax = 1.0f - margin;
        } else if (panelRatio > rtRatio) {
            // Panel is more landscape than RT → crop top/bottom
            float visibleFrac = rtRatio / panelRatio;
            float margin = (1.0f - visibleFrac) * 0.5f;
            vMin = margin;
            vMax = 1.0f - margin;
        }

        ImGui::Image(texId, panelSize, {uMin, vMin}, {uMax, vMax});
    } else {
        ImGui::TextDisabled("(OGRE RenderTexture not ready)");
    }

    // Store viewport image rect for picking during drag-drop
    ImVec2 mImgRectMin = ImGui::GetItemRectMin();
    ImVec2 mImgRectMax = ImGui::GetItemRectMax();

    // ── Viewport interaction ──────────────────────────────────────────────────
    mIsHovered = ImGui::IsItemHovered();

    auto& io = ImGui::GetIO();
    bool rightDown  = ImGui::IsMouseDown(ImGuiMouseButton_Right);
    bool altDown    = io.KeyAlt;

    // Detect right-click start/end for mouse capture
    bool wasRightDown = mRightMouseDown;
    mRightMouseDown = rightDown;

    // Lock cursor when right-click starts on viewport, restore position when released
    if (rightDown && !wasRightDown && mIsHovered) {
        mFpsCaptured = true;
        mFpsFirstFrame = true; // skip first delta (relative mode produces garbage)
        mSavedMouseX = io.MousePos.x;
        mSavedMouseY = io.MousePos.y;
        mLookTravel = mLookTime = 0.0f;
        SDL_SetWindowRelativeMouseMode(mEngine->getSDLWindow(), true);
        io.ConfigFlags |= ImGuiConfigFlags_NoMouse;
    }
    if (!rightDown && wasRightDown && mFpsCaptured) {
        mFpsCaptured = false;
        io.ConfigFlags &= ~ImGuiConfigFlags_NoMouse;
        SDL_SetWindowRelativeMouseMode(mEngine->getSDLWindow(), false);
        SDL_WarpMouseInWindow(mEngine->getSDLWindow(),
                              mSavedMouseX, mSavedMouseY);
        // Un clic bref et sans mouvement demande le menu ; tenir le bouton fait regarder autour.
        if (mLookTravel < 6.0f && mLookTime < 0.35f) openMenu({mSavedMouseX, mSavedMouseY}, mImgRectMin, mImgRectMax);
    }

    // Les poignées suivent la barre d'outils et l'objet choisi, où que soit la souris.
    if (mGizmo) {
        const auto tool = mToolbar.getTool();
        mGizmo->setTool(tool == ViewportToolbar::Tool::Rotate ? ViewportGizmo::Tool::Rotate
                        : tool == ViewportToolbar::Tool::Scale ? ViewportGizmo::Tool::Scale : ViewportGizmo::Tool::Translate);
        mGizmo->setSpace(mToolbar.getSpace() == ViewportToolbar::Space::Local ? ViewportGizmo::Space::Local : ViewportGizmo::Space::World);
        mGizmo->setSnap(mToolbar.isSnapOn() || io.KeyCtrl, mToolbar.getSnapSize());
        mGizmo->update();
    }

    // Hovered interactions (picking, gizmo, orbit, pan, zoom)
    if (mIsHovered && mCameraController) {
        float dx = io.MouseDelta.x;
        float dy = io.MouseDelta.y;
        bool leftDown   = ImGui::IsMouseDown(ImGuiMouseButton_Left);
        bool middleDown = ImGui::IsMouseDown(ImGuiMouseButton_Middle);

        // Compute normalized viewport coordinates
        ImVec2 mousePos = ImGui::GetMousePos();
        ImVec2 rectMin  = ImGui::GetItemRectMin();
        ImVec2 rectMax  = ImGui::GetItemRectMax();
        float w = rectMax.x - rectMin.x;
        float h = rectMax.y - rectMin.y;
        float nx = (w > 0) ? (mousePos.x - rectMin.x) / w : 0;
        float ny = (h > 0) ? (mousePos.y - rectMin.y) / h : 0;

        // Gizmo mouse events (highest priority)
        bool gizmoConsumed = false;
        if (mGizmo && mGizmo->hasTarget()) {
            // Keyboard mode (G/R/S): LMB confirms, mouse moves apply
            if (mGizmo->isInKeyboardMode()) {
                gizmoConsumed = mGizmo->handleMouseMove(nx, ny, dx, dy, io.KeyCtrl);
                if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
                    mGizmo->confirmKeyboardTransform();
                    gizmoConsumed = true;
                }
            }
            // Normal drag mode
            else {
                if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !altDown) {
                    gizmoConsumed = mGizmo->handleMouseDown(nx, ny, 0);
                }
                if (mGizmo->isDragging()) {
                    gizmoConsumed = mGizmo->handleMouseMove(nx, ny, dx, dy, io.KeyCtrl);
                }
                if (ImGui::IsMouseReleased(ImGuiMouseButton_Left) && mGizmo->isDragging()) {
                    mGizmo->handleMouseUp(0);
                    gizmoConsumed = true;
                }
            }
        }

        // Picking — left click without Alt (only if gizmo didn't consume)
        if (!gizmoConsumed && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !altDown && mPicker) {
            if (w > 0 && h > 0) {
                auto* hit = mPicker->pick(nx, ny);
                if (hit) {
                    mPicker->select(hit);
                    showSelected(mPicker->getSelectedNodeName());
                } else {
                    mPicker->deselect();
                    showSelected({});
                }
            }
        }

        // Camera interaction (non-FPS: orbit, pan)
        if (!mFpsCaptured && (dx != 0 || dy != 0)) {
            mCameraController->handleMouseMove(dx, dy, leftDown, rightDown, middleDown, altDown);
        }

        // Mouse wheel — zoom (only in orbit mode, not FPS)
        if (!mFpsCaptured && io.MouseWheel != 0) {
            mCameraController->handleMouseWheel(io.MouseWheel, 0, 0);
        }
    }

    // FPS mode: camera look + ZQSD movement (works even when mouse leaves viewport)
    if (mFpsCaptured && mCameraController) {
        float dx = io.MouseDelta.x;
        float dy = io.MouseDelta.y;

        // Skip first frame delta (relative mouse mode produces a jump)
        if (mFpsFirstFrame) {
            mFpsFirstFrame = false;
            dx = dy = 0;
        }
        mLookTravel += std::abs(dx) + std::abs(dy);
        mLookTime += io.DeltaTime;

        bool ctrl = io.KeyCtrl;
        if (!ctrl) {
            mWasLockOn = false;
            if (dx != 0 || dy != 0) {
                mCameraController->handleMouseMove(dx, dy, false, true, false, false);
            }
            mCameraController->handleKeyboard(io.DeltaTime);
        } else {
            bool entering = !mWasLockOn;
            mWasLockOn = true;
            // On entering lock-on, auto-pick what's at screen center
            if (entering && mPicker) {
                auto* hit = mPicker->pick(0.5f, 0.5f);
                // La caméra suit la place d'un nœud, qui prévient quand il s'en va ; le reste donne un point fixe.
                if (auto* place = hit ? sceneNodeOf(Animator::instance()->getRegisteredNode(mPicker->findDAGNodeForEntity(hit))) : nullptr) {
                    mCameraController->setOrbitLockTarget(place);
                } else if (hit && hit->getParentSceneNode()) {
                    mCameraController->setOrbitLockTarget(nullptr);
                    mCameraController->setLockOnCenter(hit->getParentSceneNode()->_getDerivedPosition());
                } else {
                    // Nothing hit — lock onto ground plane intersection
                    auto* cam = mCameraController->getCamera();
                    if (cam) {
                        auto ray = cam->getCameraToViewportRay(0.5f, 0.5f);
                        if (std::abs(ray.getDirection().y) > 0.001f) {
                            float t = -ray.getOrigin().y / ray.getDirection().y;
                            if (t > 0) {
                                auto groundPt = ray.getPoint(t);
                                mCameraController->setOrbitLockTarget(nullptr);
                                mCameraController->setLockOnCenter(groundPt);
                            }
                        }
                    }
                }
            }
            mCameraController->handleLockOn(io.DeltaTime, dx, dy, entering);
        }
        // Scroll wheel adjusts FPS move speed while RMB held
        if (io.MouseWheel != 0) {
            mCameraController->adjustMoveSpeed(io.MouseWheel);
            // Consume the wheel so other panels (node editor zoom) don't react
            io.MouseWheel = 0;
            io.MouseWheelH = 0;
        }
    }

    // Update smooth transitions
    if (mCameraController) {
        mCameraController->update(ImGui::GetIO().DeltaTime);
    }

    // ── Axis indicator (bottom-left corner) ──────────────────────────────────
    if (mToolbar.areOverlaysOn() && mCameraController) {
        auto* cam = mCameraController->getCamera();
        if (cam) {
            ImVec2 rectMin = ImGui::GetItemRectMin();
            ImVec2 rectMax = ImGui::GetItemRectMax();
            float cx = rectMin.x + 50.0f;
            float cy = rectMax.y - 50.0f;
            float len = 30.0f;

            // Get camera orientation (view matrix rotation)
            auto viewMat = cam->getViewMatrix();
            auto rot = viewMat.linear(); // 3x3 rotation part

            // Project world axes through view rotation
            Ogre::Vector3 axisX = rot * Ogre::Vector3::UNIT_X;
            Ogre::Vector3 axisY = rot * Ogre::Vector3::UNIT_Y;
            Ogre::Vector3 axisZ = rot * Ogre::Vector3::UNIT_Z;

            auto* dl = ImGui::GetWindowDrawList();
            auto drawAxis = [&](Ogre::Vector3 a, ImU32 col, const char* label) {
                float sx = cx + a.x * len;
                float sy = cy - a.y * len; // screen Y is inverted
                dl->AddLine({cx, cy}, {sx, sy}, col, 2.0f);
                dl->AddText({sx + 2, sy - 6}, col, label);
            };

            drawAxis(axisX, IM_COL32(220, 60, 60, 255), "X");
            drawAxis(axisY, IM_COL32(60, 220, 60, 255), "Y");
            drawAxis(axisZ, IM_COL32(60, 60, 220, 255), "Z");
        }
    }

    // ── Drag-drop target ──────────────────────────────────────────────────────
    if (ImGui::BeginDragDropTarget()) {
        // Accept mesh drag from Preset Browser
        if (auto* payload = ImGui::AcceptDragDropPayload("MESH_NAME")) {
            std::string meshName(static_cast<const char*>(payload->Data));
            ImVec2 mousePos = ImGui::GetMousePos();
            ImVec2 rectMin = ImGui::GetItemRectMin();
            ImVec2 rectMax = ImGui::GetItemRectMax();
            float w = rectMax.x - rectMin.x;
            float h = rectMax.y - rectMin.y;
            float nx = (w > 0) ? (mousePos.x - rectMin.x) / w : 0.5f;
            float ny = (h > 0) ? (mousePos.y - rectMin.y) / h : 0.5f;
            auto dropPos = viewportDropPosition(nx, ny);
            if (mCreateSceneObjectFn)
                mCreateSceneObjectFn(meshName, dropPos.x, dropPos.y, dropPos.z);
        }
        // Un preset déposé charge ses nœuds dans la scène ; sans objet 3D à lui, il habille l'objet visé.
        if (auto* payload = ImGui::AcceptDragDropPayload("PRESET_NAME"))
            Debugger::queuePreset(static_cast<const char*>(payload->Data), objectUnderDrop(mImgRectMin, mImgRectMax));
        // Une texture, une matière ou un shader se pose sur l'objet visé.
        for (const auto& [kind, type] : {std::pair{"TEXTURE_NAME", "TextureNode"}, {"MATERIAL_NAME", "MaterialNode"},
                                         {"SHADER_NAME", "ShaderFxNode"}, {"VIDEO_NAME", "TheoraClipNode"}})
            if (auto* payload = ImGui::AcceptDragDropPayload(kind)) {
                const std::string file(static_cast<const char*>(payload->Data));
                const std::string object = objectUnderDrop(mImgRectMin, mImgRectMax);
                if (mCreateNodeFn) mCreateNodeFn(type, file, object);
            }
        // Accept particle drag → create ParticleNode
        if (auto* payload = ImGui::AcceptDragDropPayload("PARTICLE_NAME")) {
            std::string particleName(static_cast<const char*>(payload->Data));
            if (mCreateNodeFn) {
                mCreateNodeFn("ParticleNode", particleName, "");
            }
        }
        // Un effet déposé crée son nœud
        if (auto* payload = ImGui::AcceptDragDropPayload("COMPOSITOR_NAME")) {
            std::string compName(static_cast<const char*>(payload->Data));
            if (mCreateNodeFn) {
                mCreateNodeFn("PostProcessNode", compName, "");
            }
        }
        ImGui::EndDragDropTarget();
    }

    // ── Menu du clic droit : l'objet visé, ou l'ajout d'un objet dans le vide ──
    const auto placeMenu = [&] { ImGui::SetNextWindowPos(mMenuPos, ImGuiCond_Appearing); };
    placeMenu();
    if (ImGui::BeginPopup("ObjectContextMenu")) {
        std::string selectedName = mPicker ? mPicker->getSelectedNodeName() : "";
        auto* _anim488 = Animator::instance(); // C6 — garde null
        auto* selectedNode = (selectedName.empty() || !_anim488) ? nullptr : _anim488->getRegisteredNode(selectedName);

        if (ImGui::BeginMenu("Apply FX")) {
            for (auto& fxType : {"PerlinFxNode", "ShaderFxNode", "WaveVertexShader"}) {
                if (ImGui::MenuItem(fxType)) {
                    if (mCreateNodeFn && !selectedName.empty())
                        mCreateNodeFn(fxType, "", selectedName);
                }
            }
            ImGui::EndMenu();
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Duplicate", "Ctrl+D")) {
            if (mDuplicateFn && !selectedName.empty())
                mDuplicateFn(selectedName);
        }
        if (ImGui::MenuItem("Delete", "Del")) {
            if (!selectedName.empty())
                mDeleteFn(selectedName);
        }
        if (ImGui::MenuItem("Focus", "F")) {
            focusSelected();
        }
        ImGui::Separator();
        if (selectedNode) {
            bool vis = selectedNode->isUserVisible();
            if (ImGui::MenuItem(vis ? "Hide" : "Show", "H")) toggleNodesVisible({selectedName});
            bool locked = selectedNode->isLocked();
            if (ImGui::MenuItem(locked ? "Unlock" : "Lock")) {
                selectedNode->setLocked(!locked);
            }
        }
        ImGui::EndPopup();
    }

    placeMenu();
    if (ImGui::BeginPopup("ViewportAddMenu")) {
        if (ImGui::BeginMenu("Add Object")) {
            for (const auto& mesh : ResourceEnumerator::listMeshes()) {
                if (ImGui::MenuItem(mesh.c_str())) {
                    const auto dropPos = viewportDropPosition(mMenuAt.x, mMenuAt.y);
                    if (mCreateSceneObjectFn)
                        mCreateSceneObjectFn(mesh, dropPos.x, dropPos.y, dropPos.z);
                }
            }
            ImGui::EndMenu();
        }
        ImGui::EndPopup();
    }

    // ── Overlay (tied to toolbar overlays toggle) ───────────────────────────
    if (mToolbar.areOverlaysOn()) {
        ImVec2 overlayPos = ImGui::GetItemRectMin();
        overlayPos.x += 8.0f;
        overlayPos.y += 8.0f;
        ImGui::SetNextWindowPos(overlayPos);
        ImGui::SetNextWindowBgAlpha(0.45f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {6.0f, 4.0f});
        ImGui::Begin("##vpOverlay", nullptr,
            ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
            ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
            ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoInputs);
        ImGui::Text("%.0f FPS", ImGui::GetIO().Framerate);
        ImGui::Text("%u\xc3\x97%u", mPendingW, mPendingH);
        ImGui::TextColored({0.0f, 1.0f, 1.0f, 1.0f}, "Design Mode");
        ImGui::End();
        ImGui::PopStyleVar();
    }

    ImGui::End();
}

void ViewportPanel::showSelected(const std::string& nodeName) {
    auto* node = nodeName.empty() ? nullptr : Animator::instance()->getRegisteredNode(nodeName);
    if (mPicker) mPicker->selectByDAGName(node && node->getStage().get() != mViewed ? std::string() : nodeName);
    // Un objet d'une autre scène est choisi, sans poignées : il n'est pas à l'image.
    auto* sceneNode = node && node->getStage().get() == mViewed ? sceneNodeOf(node) : nullptr;
    if (mGizmo && sceneNode) mGizmo->setTarget(sceneNode, node);
    else if (mGizmo) mGizmo->clearTarget();
    if (mCameraController) mCameraController->setOrbitLockTarget(sceneNode);
}

Ogre::Vector3 ViewportPanel::getCameraPosition() const {
    return mEngine->getShownCamera()->getDerivedPosition();
}

void ViewportPanel::focusSelected() {
    auto* node = mPicker ? Animator::instance()->getRegisteredNode(mPicker->getSelectedNodeName()) : nullptr;
    if (auto* sceneNode = sceneNodeOf(node); sceneNode && mCameraController) mCameraController->focusOn(sceneNode);
}

void ViewportPanel::openMenu(const ImVec2& at, const ImVec2& imageMin, const ImVec2& imageMax) {
    const float w = imageMax.x - imageMin.x, h = imageMax.y - imageMin.y;
    if (!mPicker || w <= 0.0f || h <= 0.0f) return;
    mMenuPos = at;
    mMenuAt = {(at.x - imageMin.x) / w, (at.y - imageMin.y) / h};
    // Le menu d'un objet porte sur celui qui est sous la souris.
    auto* hit = mPicker->pick(mMenuAt.x, mMenuAt.y);
    if (hit && hit != mPicker->getSelected()) {
        mPicker->select(hit);
        showSelected(mPicker->getSelectedNodeName());
    }
    ImGui::OpenPopup(hit && !mPicker->getSelectedNodeName().empty() ? "ObjectContextMenu" : "ViewportAddMenu");
}

Ogre::Vector3 ViewportPanel::viewportDropPosition(float nx, float ny) const {
    auto* cam = mEngine->getShownCamera();
    if (!cam) return Ogre::Vector3::ZERO;

    auto ray = cam->getCameraToViewportRay(nx, ny);
    Ogre::Plane xzPlane(Ogre::Vector3::UNIT_Y, 0);
    auto result = ray.intersects(xzPlane);
    if (result.first && result.second > 0 && result.second < 1000.0f) {
        return ray.getPoint(result.second);
    }
    // Fallback: 10 units in front of camera, Y=0
    auto* camNode = cam->getParentSceneNode();
    if (camNode) {
        auto pos = camNode->_getDerivedPosition() + camNode->_getDerivedOrientation() * Ogre::Vector3(0, 0, -10.0f);
        pos.y = 0;
        return pos;
    }
    return Ogre::Vector3::ZERO;
}

} // namespace bbfx
