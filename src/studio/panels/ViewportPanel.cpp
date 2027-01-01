#include "ViewportPanel.h"
#include "../../core/Language.h"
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
#include <imgui_internal.h>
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
        // Une vue cachée ne garde l'adresse de rien : ses objets peuvent partir sans elle.
        if (mGizmo) {
            mGizmo->settle();
            mGizmo->clearTarget();
        }
        if (mCameraController) mCameraController->setOrbitLockTarget(nullptr);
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
    mPicker->followEntity();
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
    // Particules et textures animées avancent au premier dessin qui suit le compte de l'image. Compter juste avant
    // celui-ci : un dessin fait à part (aperçu, sortie, relevé) ne prend jamais leur pas (REL-216).
    root->_fireFrameRenderingQueued(evt);

    mEngine->updateRenderTarget();

    root->_fireFrameEnded(evt);
}

void ViewportPanel::syncSize() {
    // Jamais la taille du panneau : sorties et mode Performance montrent la même image, et la vue 3D
    // la remplit sans la déformer (render).
    int winW = 0, winH = 0;
    SDL_GetWindowSize(mEngine->getSDLWindow(), &winW, &winH);
    const PictureSize window{static_cast<uint32_t>(winW > 0 ? winW : 1280), static_cast<uint32_t>(winH > 0 ? winH : 720)};
    const auto* outputs = mEngine->getOutputManager();
    const auto& settings = SettingsManager::instance().get();
    auto size = PictureSize::wanted(settings.pictureSize, window, outputs ? outputs->largestOutput() : PictureSize{},
                                    std::clamp(settings.viewportScale, 0.25f, 2.0f));
    if (settings.adaptiveScale) size = size.scaled(mAdaptive.advance(Meter::instance().getGpu(), ImGui::GetIO().DeltaTime));
    else mAdaptive.reset();
    mEngine->resizeRenderTexture(size.width, size.height);
    mLastWidth  = mEngine->getRenderWidth();
    mLastHeight = mEngine->getRenderHeight();
}

ImVec2 ViewportPanel::pointOnImage(const ImVec2& at, const ImVec2& imageMin, const ImVec2& imageMax) const {
    const float width = imageMax.x - imageMin.x, height = imageMax.y - imageMin.y;
    if (width <= 0.0f || height <= 0.0f) return {0.5f, 0.5f};
    const CoveringPart part(static_cast<float>(mLastWidth), static_cast<float>(mLastHeight), width, height);
    return {part.from.x + (at.x - imageMin.x) / width * (part.to.x - part.from.x),
            part.from.y + (at.y - imageMin.y) / height * (part.to.y - part.from.y)};
}

std::string ViewportPanel::objectUnderDrop(const ImVec2& imageMin, const ImVec2& imageMax) {
    if (!mPicker) return {};
    const auto mouse = pointOnImage(ImGui::GetMousePos(), imageMin, imageMax);
    // Rien, ou un objet sans nœud (copie d'un effet) : le choix reste ce qu'il est.
    if (auto* hit = mPicker->pick(mouse.x, mouse.y); hit && !mPicker->findDAGNodeForEntity(hit).empty()) {
        mPicker->select(hit);
        showSelected(mPicker->getSelectedNodeName());
    }
    return mPicker->getSelectedNodeName();
}

void ViewportPanel::releaseMouse() {
    if (!mFpsCaptured) return;
    mFpsCaptured = mRightMouseDown = false;
    ImGui::GetIO().ConfigFlags &= ~ImGuiConfigFlags_NoMouse;
    SDL_SetWindowRelativeMouseMode(mEngine->getSDLWindow(), false);
    SDL_WarpMouseInWindow(mEngine->getSDLWindow(), mSavedMouseX, mSavedMouseY);
}

void ViewportPanel::render() {
    if (!ImGui::Begin(trLabel("Viewport"), nullptr, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
        // Un autre onglet est devant : rien à montrer, la caméra finit seulement son mouvement.
        releaseMouse();
        if (mCameraController) mCameraController->update(ImGui::GetIO().DeltaTime);
        ImGui::End();
        return;
    }

    ImVec2 panelSize = ImGui::GetContentRegionAvail();
    if (panelSize.x < 1.0f) panelSize.x = 1.0f;
    if (panelSize.y < 1.0f) panelSize.y = 1.0f;

    // Render toolbar at the top
    mToolbar.render();

    // Un plan existe dans ce décor : qui conduit la caméra ?
    auto& show = ShowCamera::instance();
    if (const auto* shot = show.getShot(mEngine->getShownCamera()->getSceneManager())) {
        ImGui::SameLine();
        const std::string label = (show.isFree() ? std::string(tr("Free camera")) : trWith("Shot: {}", shot->getName())) + "###show_camera";
        if (ImGui::SmallButton(label.c_str())) show.setFree(!show.isFree());
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", show.isFree() ? tr("You are holding the camera. Click to see what the show sees.")
                                                                          : tr("The show holds the camera. Click, or move the view, to take it."));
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
        const CoveringPart part(static_cast<float>(mLastWidth), static_cast<float>(mLastHeight), panelSize.x, panelSize.y);
        ImGui::Image(texId, panelSize, part.from, part.to);
    } else {
        ImGui::TextDisabled(tr("(OGRE RenderTexture not ready)"));
    }

    // Store viewport image rect for picking during drag-drop
    mImageMin = ImGui::GetItemRectMin();
    mImageMax = ImGui::GetItemRectMax();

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
        ImGui::ClearActiveID();     // un champ de saisie rend le clavier : les touches conduisent la caméra
    }
    if (!rightDown && wasRightDown && mFpsCaptured) {
        releaseMouse();
        // Un clic bref et sans mouvement demande le menu ; tenir le bouton fait regarder autour.
        if (mLookTravel < 6.0f && mLookTime < 0.35f) openMenu({mSavedMouseX, mSavedMouseY}, mImageMin, mImageMax);
    }

    // Les poignées suivent la barre d'outils et l'objet choisi, où que soit la souris.
    if (mGizmo) {
        // Pendant un geste aux touches G, R ou S, c'est la touche qui dit l'outil.
        if (const auto tool = mToolbar.getTool(); !mGizmo->isInKeyboardMode())
            mGizmo->setTool(tool == ViewportToolbar::Tool::Rotate ? ViewportGizmo::Tool::Rotate
                            : tool == ViewportToolbar::Tool::Scale ? ViewportGizmo::Tool::Scale : ViewportGizmo::Tool::Translate);
        mGizmo->setSpace(mToolbar.getSpace() == ViewportToolbar::Space::Local ? ViewportGizmo::Space::Local : ViewportGizmo::Space::World);
        mGizmo->setSnap(mToolbar.isSnapOn() || io.KeyCtrl, mToolbar.getSnapSize());
        mGizmo->update();
    }

    // Un geste commencé sur l'image se suit et se termine même au-dehors.
    if (mGizmo && mGizmo->isDragging() && !mIsHovered) {
        const auto [nx, ny] = pointOnImage(ImGui::GetMousePos(), mImageMin, mImageMax);
        if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) mGizmo->handleMouseMove(nx, ny, io.MouseDelta.x, io.MouseDelta.y, io.KeyCtrl);
        else mGizmo->settle();
    }

    // Hovered interactions (picking, gizmo, orbit, pan, zoom)
    if (mIsHovered && mCameraController) {
        float dx = io.MouseDelta.x;
        float dy = io.MouseDelta.y;
        bool leftDown   = ImGui::IsMouseDown(ImGuiMouseButton_Left);
        bool middleDown = ImGui::IsMouseDown(ImGuiMouseButton_Middle);

        // Compute normalized viewport coordinates
        const auto [nx, ny] = pointOnImage(ImGui::GetMousePos(), mImageMin, mImageMax);

        // Gizmo mouse events (highest priority)
        bool gizmoConsumed = false;
        if (mGizmo && mGizmo->hasTarget()) {
            // Keyboard mode (G/R/S): LMB confirms, mouse moves apply
            if (mGizmo->isInKeyboardMode()) {
                gizmoConsumed = mGizmo->handleMouseMove(nx, ny, dx, dy, io.KeyCtrl);
                if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
                    mGizmo->settle();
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
                if (!ImGui::IsMouseDown(ImGuiMouseButton_Left) && mGizmo->isDragging()) {
                    mGizmo->handleMouseUp(0);
                    gizmoConsumed = true;
                }
            }
        }

        // Picking — left click without Alt (only if gizmo didn't consume)
        if (!gizmoConsumed && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !altDown && mPicker) {
            if (auto* hit = mPicker->pick(nx, ny)) {
                mPicker->select(hit);
                showSelected(mPicker->getSelectedNodeName());
            } else {
                mPicker->deselect();
                showSelected({});
            }
        }

        // Camera interaction (non-FPS: orbit, pan) ; un bouton droit tenu depuis un autre panneau n'y a pas de rôle
        if (!mFpsCaptured && (dx != 0 || dy != 0)) {
            mCameraController->handleMouseMove(dx, dy, leftDown, false, middleDown, altDown);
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
            const auto at = pointOnImage(ImGui::GetMousePos(), mImageMin, mImageMax);
            auto dropPos = viewportDropPosition(at.x, at.y);
            if (mCreateSceneObjectFn)
                mCreateSceneObjectFn(meshName, dropPos.x, dropPos.y, dropPos.z);
        }
        // Un preset déposé charge ses nœuds dans la scène ; sans objet 3D à lui, il habille l'objet visé.
        if (auto* payload = ImGui::AcceptDragDropPayload("PRESET_NAME"))
            Debugger::queuePreset(static_cast<const char*>(payload->Data), objectUnderDrop(mImageMin, mImageMax));
        // Une texture, une matière ou un shader se pose sur l'objet visé.
        for (const auto& [kind, type] : {std::pair{"TEXTURE_NAME", "TextureNode"}, {"MATERIAL_NAME", "MaterialNode"},
                                         {"SHADER_NAME", "ShaderFxNode"}, {"VIDEO_NAME", "TheoraClipNode"}})
            if (auto* payload = ImGui::AcceptDragDropPayload(kind)) {
                const std::string file(static_cast<const char*>(payload->Data));
                const std::string object = objectUnderDrop(mImageMin, mImageMax);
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

        if (ImGui::BeginMenu(trLabel("Apply FX"))) {
            for (auto& fxType : {"PerlinFxNode", "ShaderFxNode", "WaveVertexShader"}) {
                if (ImGui::MenuItem(Language::instance().nodeLabel(fxType).c_str())) {
                    if (mCreateNodeFn && !selectedName.empty())
                        mCreateNodeFn(fxType, "", selectedName);
                }
            }
            ImGui::EndMenu();
        }
        ImGui::Separator();
        if (ImGui::MenuItem(trLabel("Duplicate"), trKeys("Ctrl+D"))) {
            if (mDuplicateFn && !selectedName.empty())
                mDuplicateFn(selectedName);
        }
        if (ImGui::MenuItem(trLabel("Delete"), trKeys("Del"))) {
            if (!selectedName.empty())
                mDeleteFn(selectedName);
        }
        if (ImGui::MenuItem(trLabel("Focus"), "F")) {
            focusSelected();
        }
        ImGui::Separator();
        if (selectedNode) {
            bool vis = selectedNode->isUserVisible();
            if (ImGui::MenuItem(vis ? trLabel("Hide") : trLabel("Show"), "H")) toggleNodesVisible({selectedName});
            bool locked = selectedNode->isLocked();
            if (ImGui::MenuItem(locked ? trLabel("Unlock") : trLabel("Lock"))) toggleNodesLocked({selectedName});
        }
        ImGui::EndPopup();
    }

    placeMenu();
    if (ImGui::BeginPopup("ViewportAddMenu")) {
        if (ImGui::BeginMenu(trLabel("Add Object"))) {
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
        ImGui::Text(tr("%.0f FPS"), ImGui::GetIO().Framerate);
        ImGui::Text("%u\xc3\x97%u", mPendingW, mPendingH);
        ImGui::TextColored({0.0f, 1.0f, 1.0f, 1.0f}, tr("Design Mode"));
        ImGui::End();
        ImGui::PopStyleVar();
    }

    ImGui::End();
}

void ViewportPanel::showSelected(const std::string& nodeName) {
    auto* node = nodeName.empty() ? nullptr : Animator::instance()->getRegisteredNode(nodeName);
    // Le geste en cours est pour l'objet d'avant : il s'arrête là.
    if (mGizmo && mGizmo->getNode() != node) mGizmo->settle();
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
    mMenuAt = pointOnImage(at, imageMin, imageMax);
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
    // Au-dessus de l'horizon, ou trop loin : devant la caméra, sous la souris, à la distance de ce qu'elle regarde.
    const float away = mCameraController && cam == mCameraController->getCamera() ? mCameraController->getOrbitState().distance
                                                                                  : cam->getDerivedPosition().length();
    return ray.getPoint(std::clamp(away, 20.0f, 1000.0f));
}

} // namespace bbfx
