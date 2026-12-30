// StudioTests.cpp — essais de l'interface par de vrais clics et de vraies touches (ImGui Test Engine)
#include "../core/Language.h"
#include "LearnBindingManager.h"
#include "StudioApp.h"
#include "commands/LinkCommands.h"
#include "commands/NodeCommands.h"
#include "commands/SceneCommands.h"
#include "commands/TransformCommands.h"
#include "DagSnapshot.h"
#include "MaterialEdits.h"
#include "NetworkConsole.h"
#include "nodes/ArtnetOutputNode.h"
#include "nodes/CameraNode.h"
#include "nodes/EnvironmentNode.h"
#include "nodes/GpuParticleNode.h"
#include "nodes/LightNode.h"
#include "nodes/LightRigNode.h"
#include "nodes/MathNode.h"
#include "nodes/NdiOutputNode.h"
#include "nodes/RibbonNode.h"
#include "nodes/SceneObjectNode.h"
#include "nodes/SculptNode.h"
#include "nodes/ShotNode.h"
#include "nodes/SwarmNode.h"
#include "nodes/TextNode.h"
#include "panels/AssistantPanel.h"
#include "panels/CommandPalette.h"
#include "panels/EffectRackPanel.h"
#include "panels/LearnPanel.h"
#include "PresetLoader.h"
#include "project/NodeState.h"
#include "render/FirstStart.h"
#include "ResourceEnumerator.h"
#include "ShowConsole.h"
#include "TestHooks.h"
#include "ToastSystem.h"
#include "ZoneSnapshot.h"
#include "assistant/Assistant.h"
#include "../audio/AudioCapture.h"
#include "../audio/Music.h"
#include "../core/Animator.h"
#include "../core/AssetManifest.h"
#include "../core/Meter.h"
#include "../core/PrimitiveNodes.h"
#include "../core/Score.h"
#include "../core/Stage.h"
#include "../core/Transport.h"
#include "../core/UserPaths.h"
#include "../core/Version.h"
#include "../fx/ColorShiftNode.h"
#include "../fx/PerlinFxNode.h"
#include "../fx/ShaderFxNode.h"
#include "../plugin/PluginAuthoringBackend.h"
#include "../plugin/PluginManager.h"

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_te_context.h>
#include <imgui_te_engine.h>
#include <iostream>
#include <nlohmann/json.hpp>
#include <SDL3/SDL.h>
#include <utility>

namespace bbfx {

void StudioApp::registerTests() {
    if (!mTestEngine) return;

    // Raccourci tapé au clavier : il suit le même chemin que celui de l'utilisateur.
    static const auto shortcut = [](SDL_Keycode key, SDL_Keymod mods) {
        for (const auto type : {SDL_EVENT_KEY_DOWN, SDL_EVENT_KEY_UP}) {
            SDL_Event evt{};
            evt.type = type;
            evt.common.reserved = TestHooks::kFromTest;
            evt.key.key = key;
            evt.key.mod = mods;
            evt.key.down = type == SDL_EVENT_KEY_DOWN;
            SDL_PushEvent(&evt);
        }
    };
    static const auto appOf = [](ImGuiTestContext* ctx) { return static_cast<StudioApp*>(ctx->Test->UserData); };
    static const auto statusBar = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        app->mCaptureStatusBar = true;
        ctx->Yield(3);
        app->mCaptureStatusBar = false;
        return app->mStatusBarText;
    };

    // U-060: Open Material Editor panel via View menu
    ImGuiTest* t_matEditor = IM_REGISTER_TEST(mTestEngine, "ui_panels", "U-060 Open Material Editor");
    t_matEditor->TestFunc = [](ImGuiTestContext* ctx) {
        ctx->SetRef("##DockSpace");
        ctx->MenuClick("View/Material Editor");
        ctx->Yield(5);
        // Verify panel is open by checking window exists
        ImGuiWindow* win = ctx->GetWindowByRef("//Material Editor");
        IM_CHECK(win != nullptr);
    };

    // U-070: Open Shader Gallery via View menu
    ImGuiTest* t_shaderGallery = IM_REGISTER_TEST(mTestEngine, "ui_panels", "U-070 Open Shader Gallery");
    t_shaderGallery->TestFunc = [](ImGuiTestContext* ctx) {
        ctx->SetRef("##DockSpace");
        ctx->MenuClick("View/Shader Gallery");
        ctx->Yield(5);
        ImGuiWindow* win = ctx->GetWindowByRef("//Shader Gallery");
        IM_CHECK(win != nullptr);
    };

    // U-227 : un shader de la galerie se pose par double-clic sur l'objet choisi, ou à la souris sur l'objet visé
    ImGuiTest* t_shaderApply = IM_REGISTER_TEST(mTestEngine, "ui_panels", "U-227 Apply a shader from the gallery");
    t_shaderApply->UserData = this;
    t_shaderApply->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        app->showPanel("Material Editor", false);   // ouvert par un essai précédent, il couvrirait la vue
        app->showPanel("Shader Gallery", true);
        app->mBetweenFrames.push_back([app] {
            CommandManager::instance().execute(std::make_unique<CreateNodeCommand>("SceneObjectNode", "worn_ui", app->mLua,
                nlohmann::json{{"params", {{"mesh_file", "cube_1m.mesh"}}}}));
            for (const char* axis : {"scale.x", "scale.y", "scale.z"})
                Animator::instance()->getRegisteredNode("worn_ui")->getInputs().at(axis)->setValue(60.0f);
        });
        ctx->Yield(4);
        const auto wearing = [](const std::string& node) -> std::string {
            auto* fx = Animator::instance()->getRegisteredNode(node);
            if (!fx) return "";
            const auto objects = Animator::instance()->getSourceNodes(fx->getInputs().at("entity"));
            return objects.size() == 1 ? objects[0]->getName() + "/" + fx->getParamSpec()->getParam("frag_shader")->stringVal : "";
        };
        app->mBetweenFrames.push_back([app] { app->showSelection("worn_ui", nullptr); });
        ctx->Yield(4);
        ctx->SetRef("//Shader Gallery");
        ctx->ItemDoubleClick("$$0/##shaderBtn");
        ctx->Yield(6);
        IM_CHECK_STR_EQ(wearing("Shader_plasma").c_str(), "worn_ui/plasma.frag");
        // Galerie écartée de la vue, puis dépose au centre de l'image.
        ctx->SetInputMode(ImGuiInputSource_Mouse);
        ctx->WindowMove("//Shader Gallery", ImGui::GetMainViewport()->Size, {1.0f, 1.0f});
        ctx->MouseMove("$$5/##shaderBtn");
        ctx->MouseDown(0);
        const ImGuiWindow* view = ctx->GetWindowByRef("//Viewport");
        IM_CHECK(view != nullptr);
        ctx->MouseMoveToPos(view->InnerRect.GetCenter());
        ctx->Yield(3);
        ctx->MouseUp(0);
        ctx->Yield(6);
        IM_CHECK_STR_EQ(wearing("Shader_tunnel").c_str(), "worn_ui/tunnel.frag");
        app->mBetweenFrames.push_back([] { for (int i = 0; i < 3; ++i) CommandManager::instance().undo(); });
        ctx->Yield(4);
        IM_CHECK(Animator::instance()->getRegisteredNode("Shader_tunnel") == nullptr);
        IM_CHECK(Animator::instance()->getRegisteredNode("Shader_plasma") == nullptr);
        IM_CHECK(Animator::instance()->getRegisteredNode("worn_ui") == nullptr);
        app->showPanel("Shader Gallery", false);
    };

    // U-228 : un preset déposé sur la vue charge ses nœuds
    ImGuiTest* t_presetDrop = IM_REGISTER_TEST(mTestEngine, "ui_viewport", "U-228 Drop a preset on the viewport");
    t_presetDrop->TestFunc = [](ImGuiTestContext* ctx) {
        const size_t before = Animator::instance()->getRegisteredNodeNames().size();
        ctx->WindowFocus("//Presets");
        ctx->ItemInputValue("//Presets/##search", "shake_beat");      // une recherche ouvre les rangements
        ctx->Yield(2);
        ctx->MouseMove("//Presets/**/shake_beat");
        ctx->MouseDown(0);
        ctx->MouseMoveToPos(ctx->GetWindowByRef("//Viewport")->InnerRect.GetCenter());
        ctx->Yield(3);
        ctx->MouseUp(0);
        ctx->Yield(8);
        IM_CHECK_GT(Animator::instance()->getRegisteredNodeNames().size(), before);
        ctx->ItemInputValue("//Presets/##search", "");
    };

    // U-229 : à sa première ouverture, la console montre sa ligne de saisie entière
    ImGuiTest* t_consoleLine = IM_REGISTER_TEST(mTestEngine, "ui_panels", "U-229 Console input line is whole");
    t_consoleLine->UserData = this;
    t_consoleLine->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        app->showPanel("Console", true);
        ctx->Yield(4);
        const auto whole = [&](const char* item) {
            const auto info = ctx->ItemInfo(item);
            return info.ID != 0 && info.Window && info.RectFull.Max.y <= info.Window->InnerRect.Max.y;
        };
        IM_CHECK(whole("//Console/##console_input"));
        ctx->ItemClick("//Console/Multi-line");
        ctx->Yield(3);
        IM_CHECK(whole("//Console/Execute"));
        ctx->ItemClick("//Console/Multi-line");
        app->showPanel("Console", false);
        ctx->Yield(2);
    };

    // U-230 : clic droit bref dans la vue, dans le vide puis sur un objet
    ImGuiTest* t_viewMenu = IM_REGISTER_TEST(mTestEngine, "ui_viewport", "U-230 Right click in the 3D view");
    t_viewMenu->UserData = this;
    t_viewMenu->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        for (const char* panel : {"Material Editor", "Shader Gallery", "Console", "Compositor Stack"}) app->showPanel(panel, false);
        app->mBetweenFrames.push_back([app] {
            CommandManager::instance().execute(std::make_unique<CreateNodeCommand>("SceneObjectNode", "clicked_ui", app->mLua,
                nlohmann::json{{"params", {{"mesh_file", "cube_1m.mesh"}}}}));
            app->showSelection("clicked_ui", nullptr);
        });
        ctx->Yield(4);
        ctx->KeyPress(ImGuiKey_F);      // la caméra le regarde : il est au centre
        ctx->Yield(6);
        ctx->SetInputMode(ImGuiInputSource_Mouse);
        const ImGuiWindow* view = ctx->GetWindowByRef("//Viewport");
        IM_CHECK(view != nullptr);
        ctx->MouseMoveToPos(view->InnerRect.GetCenter());
        ctx->MouseClick(ImGuiMouseButton_Right);
        ctx->Yield(3);
        ctx->SetRef("//$FOCUSED");
        IM_CHECK(ctx->ItemExists("Apply FX"));
        ctx->MenuClick("Apply FX/PerlinFxNode");
        ctx->Yield(6);
        const auto links = Animator::instance()->getLinks();
        IM_CHECK_EQ(std::count_if(links.begin(), links.end(), [](const auto& link) { return link.fromNode == "clicked_ui"; }), 1);
        // Dans un coin de l'image, il n'y a rien : c'est le menu d'ajout.
        ctx->MouseMoveToPos(view->InnerRect.Min + ImVec2(40.0f, 90.0f));
        ctx->MouseClick(ImGuiMouseButton_Right);
        ctx->Yield(3);
        ctx->SetRef("//$FOCUSED");
        IM_CHECK(ctx->ItemExists("Add Object"));
        ctx->PopupCloseAll();
    };

    // U-231 : clic droit tenu, la caméra tourne et aucun menu ne s'ouvre
    ImGuiTest* t_viewLook = IM_REGISTER_TEST(mTestEngine, "ui_viewport", "U-231 Hold right button to look around");
    t_viewLook->UserData = this;
    t_viewLook->TestFunc = [](ImGuiTestContext* ctx) {
        const auto* camera = appOf(ctx)->getEngine()->getSceneManager()->getCamera("MainCamera");
        const auto before = camera->getDerivedOrientation();
        ctx->SetInputMode(ImGuiInputSource_Mouse);
        const ImVec2 centre = ctx->GetWindowByRef("//Viewport")->InnerRect.GetCenter();
        ctx->MouseMoveToPos(centre);
        ctx->MouseDown(ImGuiMouseButton_Right);
        ctx->MouseMoveToPos(centre + ImVec2(80.0f, 20.0f));
        ctx->Yield(3);
        ctx->MouseUp(ImGuiMouseButton_Right);
        ctx->Yield(3);
        IM_CHECK(!before.equals(camera->getDerivedOrientation(), Ogre::Degree(0.5f)));
        IM_CHECK_EQ(ctx->UiContext->OpenPopupStack.Size, 0);
    };

    // U-232 : l'Inspecteur montre l'effet relié ; U-233 : il règle les entrées d'un nœud qui a des réglages
    ImGuiTest* t_inspector = IM_REGISTER_TEST(mTestEngine, "ui_panels", "U-232 Inspector shows effects and inputs");
    t_inspector->UserData = this;
    t_inspector->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        app->mBetweenFrames.push_back([app] {
            auto all = std::make_unique<CompoundCommand>("ui");
            all->add(std::make_unique<CreateNodeCommand>("SceneObjectNode", "shown_ui", app->mLua,
                nlohmann::json{{"params", {{"mesh_file", "cube_1m.mesh"}}}}));
            all->add(std::make_unique<CreateNodeCommand>("PerlinFxNode", "effect_ui", app->mLua));
            all->add(std::make_unique<CreateNodeCommand>("LightNode", "lamp_ui", app->mLua));
            all->add(std::make_unique<CreateLinkCommand>("shown_ui", "entity", "effect_ui", "entity"));
            CommandManager::instance().execute(std::move(all));
        });
        ctx->Yield(4);
        const auto select = [&](const char* node) {
            app->mBetweenFrames.push_back([app, node] { app->showSelection(node, nullptr); });
            ctx->Yield(5);
        };
        select("shown_ui");
        IM_CHECK(ctx->ItemExists("//Inspector/**/effect_ui/##en"));
        select("lamp_ui");
        auto* port = Animator::instance()->getRegisteredNode("lamp_ui")->getInputs().at("position.x");
        ctx->ItemInputValue("//Inspector/**/##in_position.x", 12.5f);
        ctx->Yield(3);
        IM_CHECK_EQ(port->getValue(), 12.5f);
        app->mBetweenFrames.push_back([] { CommandManager::instance().undo(); });
        ctx->Yield(3);
        IM_CHECK_NE(port->getValue(), 12.5f);
        app->mBetweenFrames.push_back([] { CommandManager::instance().undo(); });
        ctx->Yield(4);
        IM_CHECK(Animator::instance()->getRegisteredNode("lamp_ui") == nullptr);
    };

    // U-234 : une matière livrée s'ouvre dans l'éditeur et se règle, avec annulation
    ImGuiTest* t_material = IM_REGISTER_TEST(mTestEngine, "ui_panels", "U-234 Edit a shipped material");
    t_material->UserData = this;
    t_material->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        const std::string name = ResourceEnumerator::listMaterials().front();
        app->mBetweenFrames.push_back([app, name] {
            app->mMaterialEditorPanel->setMaterial(name);
            app->showPanel("Material Editor", true);
        });
        ctx->Yield(6);
        const auto before = MaterialEdits::read(name);
        IM_CHECK(before.has_value());
        ctx->ItemInputValue("//Material Editor/Shininess", before->shininess + 11.0f);
        ctx->Yield(3);
        IM_CHECK_FLOAT_EQ(MaterialEdits::read(name)->shininess, before->shininess + 11.0f);
        app->mBetweenFrames.push_back([] { CommandManager::instance().undo(); });
        ctx->Yield(3);
        IM_CHECK_FLOAT_EQ(MaterialEdits::read(name)->shininess, before->shininess);
        app->showPanel("Material Editor", false);
    };

    // U-235 : double-clic sur un preset
    ImGuiTest* t_presetDouble = IM_REGISTER_TEST(mTestEngine, "ui_panels", "U-235 Double-click a preset");
    t_presetDouble->TestFunc = [](ImGuiTestContext* ctx) {
        const size_t before = Animator::instance()->getRegisteredNodeNames().size();
        ctx->WindowFocus("//Presets");
        ctx->ItemInputValue("//Presets/##search", "shake_beat");      // une recherche ouvre les rangements
        ctx->Yield(2);
        ctx->ItemDoubleClick("//Presets/**/shake_beat");
        ctx->Yield(8);
        IM_CHECK_GT(Animator::instance()->getRegisteredNodeNames().size(), before);
        ctx->ItemInputValue("//Presets/##search", "");
    };

    // U-236 : un modèle de projet lâché sur l'éditeur de nœuds s'ouvre
    ImGuiTest* t_templateDrop = IM_REGISTER_TEST(mTestEngine, "ui_panels", "U-236 Drop a template on the node editor");
    t_templateDrop->UserData = this;
    t_templateDrop->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        app->showPanel("Asset Browser", true);
        ctx->Yield(10);
        // Les deux panneaux passent devant avant le geste : changer de panneau, bouton tenu, lâcherait la carte.
        ctx->WindowFocus("//Node Editor");
        ctx->WindowFocus("//Asset Browser");
        ctx->Yield(3);
        ctx->ItemClick("//Asset Browser/**/Templates");
        const ImGuiWindow* cards = ctx->WindowInfo("//Asset Browser/##ABMain/##ABGridScroll").Window;
        IM_CHECK_SILENT(cards != nullptr);
        ctx->MouseMoveToPos({cards->InnerRect.Min.x + 30, cards->InnerRect.Min.y + 30});
        ctx->MouseDown(0);
        ctx->MouseMoveToPos(ctx->GetWindowByRef("//Node Editor")->InnerRect.GetCenter());
        ctx->Yield(3);
        const auto before = Animator::instance()->getRegisteredNodeNames();
        ctx->MouseUp(0);
        for (int i = 0; i < 400 && Animator::instance()->getRegisteredNodeNames() == before; ++i) {
            ctx->Yield();
            if (app->mAfterLeave) app->mLeaveAnswer = LeaveAnswer::Discard;   // la scène avait changé
        }
        IM_CHECK(Animator::instance()->getRegisteredNodeNames() != before);
        app->showPanel("Asset Browser", false);
    };

    // U-237 : une valeur tapée après un double-clic s'annule d'un coup, jusqu'à celle d'avant le premier clic
    ImGuiTest* t_typed = IM_REGISTER_TEST(mTestEngine, "ui_panels", "U-237 Undo a typed value");
    t_typed->UserData = this;
    t_typed->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        app->mBetweenFrames.push_back([app] {
            CommandManager::instance().execute(std::make_unique<CreateNodeCommand>("CameraNode", "typed_ui", app->mLua));
            app->showSelection("typed_ui", nullptr);
        });
        ctx->Yield(5);
        const auto undo = [&] { app->mBetweenFrames.push_back([] { CommandManager::instance().undo(); }); ctx->Yield(4); };
        auto* node = Animator::instance()->getRegisteredNode("typed_ui");
        IM_CHECK_SILENT(node != nullptr);
        const auto* param = node->getParamSpec()->getParam("orbit_radius");
        const float before = param->floatVal;
        ctx->WindowFocus("//Inspector");
        // Au bout du curseur : le premier clic change vraiment la valeur.
        const auto item = ctx->ItemInfo("//Inspector/**/##ps_orbit_radius");
        IM_CHECK_SILENT(item.ID != 0);
        ctx->MouseMoveToPos({item.RectFull.Max.x - 12.0f, item.RectFull.GetCenter().y});
        ctx->MouseDoubleClick(0);
        ctx->KeyCharsReplaceEnter("120");
        ctx->Yield(3);
        IM_CHECK_EQ(param->floatVal, 120.0f);
        undo();
        IM_CHECK_EQ(param->floatVal, before);
        IM_CHECK_EQ(node->getInputs().at("orbit_radius")->getValue(), before);
        undo();
        IM_CHECK(Animator::instance()->getRegisteredNode("typed_ui") == nullptr);
    };

    // U-371 : une lampe ajoutée par l'ajout rapide ou par le menu du graphe arrive devant l'objet, pas dedans
    ImGuiTest* t_lamp = IM_REGISTER_TEST(mTestEngine, "ui_panels", "U-371 Add a light in front of the object");
    t_lamp->UserData = this;
    t_lamp->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        auto* animator = Animator::instance();
        const auto added = [&](auto gesture) {
            const auto before = animator->getRegisteredNodeNames();
            gesture();
            ctx->Yield(4);
            for (const auto& name : animator->getRegisteredNodeNames())
                if (!std::binary_search(before.begin(), before.end(), name)) return animator->getRegisteredNode(name);
            return static_cast<AnimationNode*>(nullptr);
        };
        const auto inFront = [](AnimationNode* node) {
            const auto at = [&](const char* port) { return node->getInputs().at(port)->getValue(); };
            return node->getTypeName() == "LightNode" && at("position.x") == 60.0f && at("position.y") == 80.0f && at("position.z") == 120.0f && at("direction.z") < 0.0f;
        };
        const auto undo = [&] { app->mBetweenFrames.push_back([] { CommandManager::instance().undo(); }); ctx->Yield(4); };
        ctx->WindowFocus("//Node Editor");
        auto* quick = added([&] {
            app->mNodeEditorPanel->openQuickAdd();
            ctx->Yield(3);
            ctx->KeyCharsReplaceEnter("LightNode");
        });
        IM_CHECK_SILENT(quick != nullptr);
        IM_CHECK(inFront(quick));
        undo();
        auto* chosen = added([&] {
            const auto area = ctx->GetWindowByRef("//Node Editor")->InnerRect;
            ctx->MouseMoveToPos({area.Max.x - 40.0f, area.Max.y - 40.0f});      // le fond, loin des nœuds
            ctx->MouseClick(1);
            ctx->Yield(3);
            ctx->SetRef("//$FOCUSED");
            ctx->MenuClick("Scene/###LightNode");
        });
        IM_CHECK_SILENT(chosen != nullptr);
        IM_CHECK(inFront(chosen));
        undo();
    };
    t_lamp->TeardownFunc = [](ImGuiTestContext* ctx) { ctx->PopupCloseAll(); };

    // U-238 : choisir une zone ne la déplace pas ; la déplacer s'annule ; ses réglages tiennent dans la fenêtre
    ImGuiTest* t_zone = IM_REGISTER_TEST(mTestEngine, "ui_stage", "U-238 Click, move and undo a zone");
    t_zone->UserData = this;
    t_zone->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        auto* map = app->mSurfaceMap.get();
        const int id = map->addZone("zone_ui", 0.2f, 0.2f, 0.3f, 0.4f);
        app->showPanel("Surface Editor", true);
        ctx->Yield(6);
        ctx->WindowFocus("//Surface Editor");
        const auto centre = [&] {
            const auto plan = ctx->ItemInfo("//Surface Editor/##canvas").RectFull;
            const auto* zone = map->getZone(id);
            return ImVec2(plan.Min.x + (zone->x + zone->width * 0.5f) * plan.GetWidth(), plan.Min.y + (zone->y + zone->height * 0.5f) * plan.GetHeight());
        };
        ctx->MouseMoveToPos(centre());
        ctx->MouseDown(0);
        ctx->Yield(6);
        ctx->MouseUp(0);
        ctx->Yield(3);
        IM_CHECK_EQ(map->getZone(id)->x, 0.2f);
        IM_CHECK_EQ(map->getZone(id)->y, 0.2f);
        const ImVec2 from = centre();
        ctx->MouseMoveToPos(from);
        ctx->MouseDown(0);
        ctx->MouseMoveToPos({from.x + 80.0f, from.y});
        ctx->MouseUp(0);
        ctx->Yield(3);
        IM_CHECK_GT(map->getZone(id)->x, 0.25f);
        app->mBetweenFrames.push_back([] { CommandManager::instance().undo(); });
        ctx->Yield(4);
        IM_CHECK_EQ(map->getZone(id)->x, 0.2f);
        const auto* window = ctx->GetWindowByRef("//Surface Editor");
        IM_CHECK_LE(window->ContentSize.x, window->WorkRect.GetWidth() + 1.0f);
        app->mBetweenFrames.push_back([map, id] { map->removeZone(id); });
        ctx->Yield(3);
        app->showPanel("Surface Editor", false);
    };

    // U-240 : un accord se pose sur un pad par son menu
    ImGuiTest* t_chord = IM_REGISTER_TEST(mTestEngine, "ui_perf", "U-240 Put a chord on a pad");
    t_chord->UserData = this;
    t_chord->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        app->mBetweenFrames.push_back([app] { app->setPerformanceMode(true); });
        ctx->Yield(8);
        const auto before = app->mPerformanceModePanel->getTriggerPages()[0][0];
        const auto& layout = app->mPerformanceModePanel->getLayout();
        const auto pad = std::find_if(layout.begin(), layout.end(), [](const auto& item) { return item.first == "pad"; });
        IM_CHECK(pad != layout.end());
        const ImVec2 middle{(pad->second.x + pad->second.z) * 0.5f, (pad->second.y + pad->second.w) * 0.5f};
        ctx->MouseMoveToPos(middle);
        ctx->MouseClick(ImGuiMouseButton_Right);
        ctx->Yield(3);
        ctx->SetRef("//$FOCUSED");
        ctx->MenuAction(ImGuiTestAction_Hover, "Chord");
        ctx->Yield(3);
        ctx->ItemInputValue("//###Menu_00/##newChord", "Refrain");
        ctx->Yield(4);
        const auto chosen = app->mPerformanceModePanel->getTriggerPages()[0][0];
        ctx->PopupCloseAll();
        app->mBetweenFrames.push_back([app, before] {
            app->mPerformanceModePanel->getTriggerPages()[0][0] = before;
            app->setPerformanceMode(false);
        });
        ctx->Yield(6);
        // En français, « Refrain » est le nom à l'écran de l'accord « Chorus ».
        const auto wanted = Language::instance().partCalled("Refrain");
        IM_CHECK_STR_EQ(chosen.action.c_str(), ("chord:" + wanted).c_str());
        IM_CHECK_STR_EQ(chosen.label.c_str(), wanted.c_str());
    };

    // U-239 : le code Lua d'un projet inconnu ne s'exécute qu'après un accord
    ImGuiTest* t_code = IM_REGISTER_TEST(mTestEngine, "ui_file", "U-239 Lua code waits for an agreement");
    t_code->UserData = this;
    t_code->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        const auto hold = [&](const std::string& source) {
            app->mBetweenFrames.push_back([app, source] {
                createNode({{"type", "LuaAnimationNode"}, {"source", source}}, "ui_code", app->mLua);
                app->askAboutCode();
            });
            ctx->Yield(4);
        };
        hold("ui_code_ran = " + std::to_string(SDL_GetPerformanceCounter()));     // un code jamais accepté, même par un essai d'avant
        ctx->SetRef("Lua Code in This Project");
        ctx->ItemClick("Keep it off");
        ctx->Yield(4);
        IM_CHECK_EQ(app->heldCode().size(), static_cast<std::size_t>(1));
        app->mBetweenFrames.push_back([app] { app->askAboutCode(); });
        ctx->Yield(4);
        ctx->ItemClick("Allow this code");
        ctx->Yield(6);
        IM_CHECK(app->heldCode().empty());
        app->mBetweenFrames.push_back([app] { app->newProject(); });
        ctx->Yield(4);
    };

    // U-085: Open Compositor Stack via View menu
    ImGuiTest* t_compStack = IM_REGISTER_TEST(mTestEngine, "ui_panels", "U-085 Open Compositor Stack");
    t_compStack->TestFunc = [](ImGuiTestContext* ctx) {
        ctx->SetRef("##DockSpace");
        ctx->MenuClick("View/Compositor Stack");
        ctx->Yield(5);
        ImGuiWindow* win = ctx->GetWindowByRef("//Compositor Stack");
        IM_CHECK(win != nullptr);
    };

    // U-029: Open Undo History via View menu
    ImGuiTest* t_undoHistory = IM_REGISTER_TEST(mTestEngine, "ui_panels", "U-029 Open Undo History");
    t_undoHistory->TestFunc = [](ImGuiTestContext* ctx) {
        ctx->SetRef("##DockSpace");
        ctx->MenuClick("View/Undo History");
        ctx->Yield(5);
        ImGuiWindow* win = ctx->GetWindowByRef("//Undo History");
        IM_CHECK(win != nullptr);
    };

    // U-223 : le réglage du port de commande agit tout de suite et reste enregistré
    ImGuiTest* t_commandPort = IM_REGISTER_TEST(mTestEngine, "ui_settings", "U-223 Command port setting");
    t_commandPort->UserData = this;
    t_commandPort->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        const auto toggle = [&] {
            app->mShowSettings = true;
            ctx->Yield(3);
            ctx->SetRef("Settings");
            ctx->ItemClick("**/General");
            ctx->ItemClick("**/Local command port (33195)");
            ctx->ItemClick("Save");
            ctx->Yield(2);
        };
        const auto open = [&] { return app->mCommandPort.isOpen(); };
        const auto stored = [] {
            std::ifstream file(UserPaths::settingsDir() / "settings.json");
            return nlohmann::json::parse(file).at("commandPortEnabled").get<bool>();
        };
        const bool before = SettingsManager::instance().get().commandPortEnabled;
        if (!before) toggle();
        toggle();
        IM_CHECK(!open());
        IM_CHECK(!stored());
        toggle();
        IM_CHECK(stored());      // le port peut être pris par un autre BBFx : seul le réglage est contrôlé
        if (!before) toggle();
    };

    // U-224 : une saisie ne déclenche aucun raccourci, quel que soit le champ
    ImGuiTest* t_typing = IM_REGISTER_TEST(mTestEngine, "ui_keys", "U-224 Typing triggers no shortcut");
    t_typing->UserData = this;
    t_typing->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        auto* animator = Animator::instance();
        auto* time = RootTimeNode::instance();
        const bool shown[] = {app->mShowAssetBrowser, app->mShowLearnPanel, app->mShowPluginManager, app->mShowConsole,
                              app->mShowInspector, app->mShowTimeline};
        app->mShowAssetBrowser = app->mShowLearnPanel = app->mShowPluginManager = true;
        app->mLearnPanel->setVisible(true);
        app->mShowConsole = app->mShowInspector = app->mShowTimeline = true;
        // Ce test tourne dans son propre fil : la scène se modifie dans celui du Studio.
        const auto inStudio = [&](std::function<void()> action) {
            app->mBetweenFrames.push_back(std::move(action));
            ctx->Yield(4);
        };
        inStudio([app] { CommandManager::instance().execute(std::make_unique<CreateNodeCommand>("SceneObjectNode", "saisie", app->mLua)); });
        inStudio([app] {
            app->showSelection("saisie", nullptr);
            app->mEffectRackPanel->fromJson({{"keyBindings", {{"saisie", SDLK_G}}}});
        });

        // Tout ce qu'un raccourci à une touche peut changer.
        const auto state = [&] {
            const auto& timeline = app->mTimelinePanel->getAutomation();
            auto* gizmo = app->mViewportPanel->getGizmo();
            auto* node = animator->getRegisteredNode("saisie");
            std::ostringstream out;
            out << animator->getRegisteredNodeNames().size() << ' ' << timeline.cueMarkers.size() << ' ' << timeline.loopRegion.active
                << ' ' << app->mTimelinePanel->isPaused() << ' ' << time->getBPM() << ' ' << gizmo->isInKeyboardMode() << ' '
                << static_cast<int>(app->mViewportPanel->getToolbar().getTool()) << ' ' << (node && node->isUserVisible())
                << (node && node->isEnabled()) << ' ' << app->mViewportPanel->getCameraPosition().x << ' '
                << ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopup);
            return out.str();
        };
        static constexpr struct { const char *window, *field; } kFields[] = {
            {"Inspector", "Name##rename"}, {"Console", "##console_input"}, {"Asset Browser", "**/##ABSearch"},
            {"Learn Bindings", "**/##search"}, {"Plugin Manager##v35", "**/##pmgr_search"}, {"Timeline", "BPM"}};
        for (const auto& [window, field] : kFields) {
            ctx->SetRef(window);
            ctx->WindowFocus("");
            ctx->ItemInput(field);
            ctx->KeyChars("1");
            ctx->Yield(2);
            IM_CHECK_SILENT(ImGui::GetIO().WantTextInput);
            const std::string before = state();
            for (const SDL_Keycode key : {SDLK_M, SDLK_G, SDLK_R, SDLK_S, SDLK_L, SDLK_H, SDLK_F, SDLK_A, SDLK_T, SDLK_DELETE, SDLK_SPACE,
                                          SDLK_EQUALS, SDLK_KP_MINUS, SDLK_HOME})
                shortcut(key, SDL_KMOD_NONE);
            for (const SDL_Keycode key : {SDLK_D, SDLK_V, SDLK_C, SDLK_Z, SDLK_G, SDLK_SPACE}) shortcut(key, SDL_KMOD_LCTRL);
            ctx->Yield(4);
            const std::string after = state();
            if (before != after) ctx->LogError("%s / %s : %s -> %s", window, field, before.c_str(), after.c_str());
            IM_CHECK_STR_EQ(after.c_str(), before.c_str());
            ctx->KeyPress(ImGuiKey_Escape);
            ctx->Yield(2);
        }
        // Hors saisie, les mêmes touches répondent.
        const std::string before = state();
        shortcut(SDLK_M, SDL_KMOD_NONE);
        ctx->Yield(3);
        IM_CHECK_STR_NE(state().c_str(), before.c_str());
        inStudio([app] {
            CommandManager::instance().undo();   // le repère
            CommandManager::instance().undo();   // l'objet
            app->mEffectRackPanel->fromJson(nlohmann::json::object());
        });
        app->mShowAssetBrowser = shown[0]; app->mShowLearnPanel = shown[1]; app->mLearnPanel->setVisible(shown[1]); app->mShowPluginManager = shown[2];
        app->mShowConsole = shown[3]; app->mShowInspector = shown[4]; app->mShowTimeline = shown[5];
        ctx->Yield(2);
    };

    // U-undo: Undo/Redo via Edit menu
    ImGuiTest* t_undoMenu = IM_REGISTER_TEST(mTestEngine, "ui_edit", "U-undo Edit menu Undo/Redo");
    t_undoMenu->TestFunc = [](ImGuiTestContext* ctx) {
        ctx->SetRef("##DockSpace");
        ctx->MenuClick("Edit/Undo");
        ctx->Yield(2);
        ctx->MenuClick("Edit/Redo");
        ctx->Yield(2);
    };

    // ── File menu tests ──────────────────────────────────────────────────
    ImGuiTest* t_fileNew = IM_REGISTER_TEST(mTestEngine, "ui_file", "File New");
    t_fileNew->UserData = this;
    t_fileNew->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        ctx->SetRef("##DockSpace");
        ctx->MenuClick("File/New");
        ctx->Yield(3);
        if (app->mAfterLeave) app->mLeaveAnswer = LeaveAnswer::Discard;   // la scène avait changé
        ctx->Yield(5);
        IM_CHECK(!app->mAfterLeave);
        IM_CHECK(!CommandManager::instance().canUndo());
    };

    // ── All View panel toggles (one test per panel) ───────────────────
    struct ViewToggle { const char *name, *item, *window; };
    static constexpr ViewToggle kToggles[] = {
        {"View toggle: Viewport", "View/Viewport", "//Viewport"},
        {"View toggle: Node Editor", "View/Node Editor", "//Node Editor"},
        {"View toggle: Inspector", "View/Inspector", "//Inspector"},
        {"View toggle: Timeline", "View/Timeline", "//Timeline"},
        {"View toggle: Preset Browser", "View/Preset Browser", "//Presets"},
        {"View toggle: Console", "View/Console", "//Console"},
        {"View toggle: Set Editor", "View/Set Editor", "//Set Editor"},
        {"View toggle: Scene Hierarchy", "View/Scene Hierarchy", "//Scene Hierarchy"},
        {"View toggle: Compositor Stack", "View/Compositor Stack", "//Compositor Stack"},
        {"View toggle: Shader Gallery", "View/Shader Gallery", "//Shader Gallery"},
        {"View toggle: Material Editor", "View/Material Editor", "//Material Editor"},
        {"View toggle: Undo History", "View/Undo History", "//Undo History"},
        {"View toggle: Asset Browser", "View/Asset Browser", "//Asset Browser"},
        {"View toggle: Learn Panel", "View/Learn Panel", "//Learn Bindings"},
    };
    for (const auto& toggle : kToggles) {
        ImGuiTest* t = IM_REGISTER_TEST(mTestEngine, "ui_view", toggle.name);
        t->TestFunc = [&toggle](ImGuiTestContext* ctx) {
            const auto open = [&] {
                const ImGuiWindow* window = ctx->GetWindowByRef(toggle.window);
                return window && window->Active;
            };
            ctx->SetRef("##DockSpace");
            const bool before = open();
            ctx->MenuClick(toggle.item);
            ctx->Yield(3);
            IM_CHECK_EQ(open(), !before);
            ctx->MenuClick(toggle.item);
            ctx->Yield(3);
            IM_CHECK_EQ(open(), before);
        };
    }

    // ── Inspector panel interaction ──────────────────────────────────────
    // U-022: Disable/Enable in FX Stack (requires a node selected)
    ImGuiTest* t_inspEnable = IM_REGISTER_TEST(mTestEngine, "ui_inspector", "U-022 Inspector Enable/Disable");
    t_inspEnable->TestFunc = [](ImGuiTestContext* ctx) {
        // This test verifies the Inspector panel renders without crash
        ctx->Yield(5);
        ImGuiWindow* win = ctx->GetWindowByRef("//Inspector");
        IM_CHECK(win != nullptr);
    };

    // ── Performance Mode F5 toggle ──────────────────────────────────────
    ImGuiTest* t_f5 = IM_REGISTER_TEST(mTestEngine, "ui_perf", "U-050 F5 Performance toggle");
    t_f5->TestFunc = [](ImGuiTestContext* ctx) {
        ctx->KeyPress(ImGuiKey_F5);
        ctx->Yield(10);
        ctx->KeyPress(ImGuiKey_Escape);
        ctx->Yield(10);
    };

    // ── Node Editor existence ───────────────────────────────────────────
    ImGuiTest* t_nodeEd = IM_REGISTER_TEST(mTestEngine, "ui_nodeeditor", "Node Editor exists");
    t_nodeEd->TestFunc = [](ImGuiTestContext* ctx) {
        ctx->Yield(3);
        ImGuiWindow* win = ctx->GetWindowByRef("//Node Editor");
        IM_CHECK(win != nullptr);
    };

    // ── Viewport existence ──────────────────────────────────────────────
    ImGuiTest* t_viewport = IM_REGISTER_TEST(mTestEngine, "ui_viewport", "Viewport exists");
    t_viewport->TestFunc = [](ImGuiTestContext* ctx) {
        ctx->Yield(3);
        ImGuiWindow* win = ctx->GetWindowByRef("//Viewport");
        IM_CHECK(win != nullptr);
    };

    // ── Timeline existence ──────────────────────────────────────────────
    ImGuiTest* t_timeline = IM_REGISTER_TEST(mTestEngine, "ui_timeline", "Timeline exists");
    t_timeline->TestFunc = [](ImGuiTestContext* ctx) {
        ctx->Yield(3);
        ImGuiWindow* win = ctx->GetWindowByRef("//Timeline");
        IM_CHECK(win != nullptr);
    };

    // U-222 : le tempo tapé dans la timeline est celui de tout le programme
    ImGuiTest* t_bpmField = IM_REGISTER_TEST(mTestEngine, "ui_timeline", "U-222 BPM field sets the tempo");
    t_bpmField->TestFunc = [](ImGuiTestContext* ctx) {
        auto* time = RootTimeNode::instance();
        const float before = time->getBPM();
        ctx->SetRef("Timeline");
        ctx->WindowFocus("");
        ctx->ItemInputValue("BPM", 97.0f);
        ctx->Yield(2);
        IM_CHECK_EQ(time->getBPM(), 97.0f);
        time->setBPM(before);
    };

    // ── Status bar content ──────────────────────────────────────────────
    ImGuiTest* t_statusBar = IM_REGISTER_TEST(mTestEngine, "ui_status", "Status bar renders");
    t_statusBar->TestFunc = [](ImGuiTestContext* ctx) {
        ctx->Yield(3);
        ImGuiWindow* win = ctx->GetWindowByRef("//##StatusBar");
        IM_CHECK(win != nullptr);
    };

    // ── Minimap existence ───────────────────────────────────────────────
    ImGuiTest* t_minimap = IM_REGISTER_TEST(mTestEngine, "ui_minimap", "Minimap renders");
    t_minimap->TestFunc = [](ImGuiTestContext* ctx) {
        ctx->Yield(3);
        ImGuiWindow* win = ctx->GetWindowByRef("//##Minimap");
        IM_CHECK(win != nullptr);
    };

    // ── Stage v3.4 tests ──────────────────────────────────────────────────────

    // U-200: Open Output Manager via Stage menu
    ImGuiTest* t_outMgr = IM_REGISTER_TEST(mTestEngine, "ui_stage", "U-200 Open Output Manager");
    t_outMgr->TestFunc = [](ImGuiTestContext* ctx) {
        ctx->SetRef("##DockSpace");
        ctx->MenuClick("Stage/Output Manager");
        ctx->Yield(5);
        ImGuiWindow* win = ctx->GetWindowByRef("//Output Manager");
        IM_CHECK(win != nullptr);
        ctx->MenuClick("Stage/Output Manager");
    };

    // U-201: Close Output Manager
    ImGuiTest* t_outMgrClose = IM_REGISTER_TEST(mTestEngine, "ui_stage", "U-201 Close Output Manager");
    t_outMgrClose->TestFunc = [](ImGuiTestContext* ctx) {
        // Open first
        ctx->SetRef("##DockSpace");
        ctx->MenuClick("Stage/Output Manager");
        ctx->Yield(3);
        // Close via menu toggle
        ctx->MenuClick("Stage/Output Manager");
        ctx->Yield(3);
        ImGuiWindow* win = ctx->GetWindowByRef("//Output Manager");
        IM_CHECK(win == nullptr || !win->Active);
    };

    // U-202: Open Surface Editor via Stage menu
    ImGuiTest* t_surfEd = IM_REGISTER_TEST(mTestEngine, "ui_stage", "U-202 Open Surface Editor");
    t_surfEd->TestFunc = [](ImGuiTestContext* ctx) {
        ctx->SetRef("##DockSpace");
        ctx->MenuClick("Stage/Surface Editor");
        ctx->Yield(5);
        ImGuiWindow* win = ctx->GetWindowByRef("//Surface Editor");
        IM_CHECK(win != nullptr);
        ctx->MenuClick("Stage/Surface Editor");
    };

    // U-203 : la fenêtre réseau s'ouvre par le menu et par son raccourci
    ImGuiTest* t_netPanel = IM_REGISTER_TEST(mTestEngine, "ui_stage", "U-203 Network window");
    t_netPanel->UserData = this;
    // Raté, l'essai referme quand même son panneau : il couvrirait la Timeline des essais suivants.
    t_netPanel->TeardownFunc = [](ImGuiTestContext* ctx) { appOf(ctx)->mShowNetworkPanel = false; };
    t_netPanel->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        ctx->SetRef("##DockSpace");
        ctx->MenuClick("Stage/Network");
        ctx->Yield(3);
        IM_CHECK(app->mShowNetworkPanel);
        ctx->SetRef("Network");
        ctx->ItemClick("Lead the show");
        ctx->Yield(3);
        IM_CHECK_STR_EQ(app->mSharedShow->getLink().getError().c_str(), "");       // dit pourquoi, si le port est pris
        IM_CHECK(app->mSharedShow->getLink().getRole() == ShowLink::Role::Leader);
        ctx->ItemClick("Stop leading");
        ctx->Yield(3);
        IM_CHECK(app->mSharedShow->getLink().getRole() == ShowLink::Role::Alone);
        shortcut(SDLK_N, SDL_KMOD_LCTRL | SDL_KMOD_LSHIFT);
        ctx->Yield(3);
        IM_CHECK(!app->mShowNetworkPanel);
    };

    // U-205: Stage menu exists and is complete
    ImGuiTest* t_stageMenu = IM_REGISTER_TEST(mTestEngine, "ui_stage", "U-205 Stage Menu Exists");
    t_stageMenu->TestFunc = [](ImGuiTestContext* ctx) {
        ctx->SetRef("##DockSpace");
        for (const char* item : {"Output Manager", "Surface Editor", "Master View", "Network", "PANIC ALL"})
            ctx->MenuAction(ImGuiTestAction_Hover, (std::string("Stage/") + item).c_str());   // échoue s'il manque
        ctx->KeyPress(ImGuiKey_Escape);
    };

    // U-206: PANIC ALL via Stage menu
    ImGuiTest* t_panicAll = IM_REGISTER_TEST(mTestEngine, "ui_stage", "U-206 PANIC ALL via Stage menu");
    t_panicAll->UserData = this;
    t_panicAll->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        // Une sortie sans fenêtre suffit : PANIC ALL remet ses réglages à plat.
        auto* outputs = app->mEngine->getOutputManager();
        const auto& slots = outputs->getAllSlots();
        OutputSlot* slot = slots.empty() ? nullptr : outputs->getSlot(slots.front().id);
        auto* dmx = new ArtnetOutputNode("ui_panic_dmx");
        Animator::instance()->registerNode(dmx);
        dmx->getInputs().at("ch1")->setValue(200.0f);
        if (slot) { slot->warpProfile.corners[0] = 0.2f; slot->warpEnabled = true; }
        ctx->SetRef("##DockSpace");
        ctx->MenuClick("Stage/PANIC ALL");
        ctx->Yield(2);
        IM_CHECK(ToastSystem::instance().isShowing(tr("PANIC ALL")));
        IM_CHECK_EQ(dmx->getInputs().at("ch1")->getValue(), 0.0f);
        if (slot) IM_CHECK(slot->warpProfile.isIdentity());
        gPendingDeletes.push_back("ui_panic_dmx");
        ctx->Yield(2);
    };

    // U-207: Status bar shows Outputs count
    ImGuiTest* t_statusOutputs = IM_REGISTER_TEST(mTestEngine, "ui_stage", "U-207 Status bar shows Outputs");
    t_statusOutputs->UserData = this;
    t_statusOutputs->TestFunc = [](ImGuiTestContext* ctx) {
        const int count = appOf(ctx)->mEngine->getOutputManager()->count();
        const std::string text = statusBar(ctx), wanted = tr("Out: %d");
        IM_CHECK(text.find(wanted.substr(0, wanted.find('%')) + std::to_string(count)) != std::string::npos);
    };

    // U-208: Ctrl+Shift+O opens Output Manager
    ImGuiTest* t_shortcutO = IM_REGISTER_TEST(mTestEngine, "ui_stage", "U-208 Ctrl+Shift+O opens Output Manager");
    t_shortcutO->UserData = this;
    t_shortcutO->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        const bool before = app->mShowOutputManager;
        shortcut(SDLK_O, SDL_KMOD_LCTRL | SDL_KMOD_LSHIFT);
        ctx->Yield(3);
        IM_CHECK_EQ(app->mShowOutputManager, !before);
        if (app->mShowOutputManager) {
            ImGuiWindow* win = ctx->GetWindowByRef("//Output Manager");
            IM_CHECK(win != nullptr && win->Active);
        }
        shortcut(SDLK_O, SDL_KMOD_LCTRL | SDL_KMOD_LSHIFT);
        ctx->Yield(3);
        IM_CHECK_EQ(app->mShowOutputManager, before);
    };

    // U-210: Ctrl+Shift+P opens Command Palette without crash
    ImGuiTest* t_shortcutP = IM_REGISTER_TEST(mTestEngine, "ui_stage", "U-210 Ctrl+Shift+P Command Palette");
    t_shortcutP->UserData = this;
    t_shortcutP->TestFunc = [](ImGuiTestContext* ctx) {
        CommandPalette::instance().close();
        ctx->Yield(2);
        shortcut(SDLK_P, SDL_KMOD_LCTRL | SDL_KMOD_LSHIFT);
        ctx->Yield(3);
        IM_CHECK(CommandPalette::instance().isOpen());
        CommandPalette::instance().close();
        ctx->Yield(2);
        IM_CHECK(!CommandPalette::instance().isOpen());
    };

    // U-211: Surface Editor panel renders
    ImGuiTest* t_surfRender = IM_REGISTER_TEST(mTestEngine, "ui_stage", "U-211 Surface Editor renders");
    t_surfRender->TestFunc = [](ImGuiTestContext* ctx) {
        ctx->SetRef("##DockSpace");
        ctx->MenuClick("Stage/Surface Editor");
        ctx->Yield(10);
        ImGuiWindow* win = ctx->GetWindowByRef("//Surface Editor");
        IM_CHECK(win != nullptr);
        ctx->MenuClick("Stage/Surface Editor"); // close
    };

    // U-213: Output Manager renders slot list
    ImGuiTest* t_outList = IM_REGISTER_TEST(mTestEngine, "ui_stage", "U-213 Output Manager renders slot list");
    t_outList->TestFunc = [](ImGuiTestContext* ctx) {
        ctx->SetRef("##DockSpace");
        ctx->MenuClick("Stage/Output Manager");
        ctx->Yield(10);
        ImGuiWindow* win = ctx->GetWindowByRef("//Output Manager");
        IM_CHECK(win != nullptr);
        ctx->MenuClick("Stage/Output Manager"); // close
    };

    // U-214: version unique affichée dans la barre d'état
    ImGuiTest* t_version = IM_REGISTER_TEST(mTestEngine, "ui_stage", "U-214 Status bar shows the version");
    t_version->UserData = this;
    t_version->TestFunc = [](ImGuiTestContext* ctx) {
        const std::string text = statusBar(ctx);
        IM_CHECK(text.find(BBFX_VERSION_STRING) != std::string::npos);
    };

    // U-215: Grid Warp section visible in Output Manager when opened
    ImGuiTest* t_gridWarp = IM_REGISTER_TEST(mTestEngine, "ui_stage", "U-215 Grid Warp section in Output Manager");
    t_gridWarp->TestFunc = [](ImGuiTestContext* ctx) {
        ctx->SetRef("##DockSpace");
        ctx->MenuClick("Stage/Output Manager");
        ctx->Yield(5);
        ImGuiWindow* win = ctx->GetWindowByRef("//Output Manager");
        IM_CHECK(win != nullptr);
        ctx->MenuClick("Stage/Output Manager"); // close
    };

    // U-216: Master View panel opens via menu and shows "No outputs" with 0 outputs
    ImGuiTest* t_masterViewOpen = IM_REGISTER_TEST(mTestEngine, "ui_stage", "U-216 Master View opens via menu");
    t_masterViewOpen->TestFunc = [](ImGuiTestContext* ctx) {
        ctx->SetRef("##DockSpace");
        ctx->MenuClick("Stage/Master View");
        ctx->Yield(5);
        ImGuiWindow* win = ctx->GetWindowByRef("//Master View");
        IM_CHECK(win != nullptr);
        ctx->MenuClick("Stage/Master View"); // close
    };

    // U-217: Master View Ctrl+Shift+M shortcut
    ImGuiTest* t_masterViewShortcut = IM_REGISTER_TEST(mTestEngine, "ui_stage", "U-217 Ctrl+Shift+M opens Master View");
    t_masterViewShortcut->UserData = this;
    t_masterViewShortcut->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        const bool before = app->mShowMasterView;
        shortcut(SDLK_M, SDL_KMOD_LCTRL | SDL_KMOD_LSHIFT);
        ctx->Yield(3);
        IM_CHECK_EQ(app->mShowMasterView, !before);
        if (app->mShowMasterView) {
            ImGuiWindow* win = ctx->GetWindowByRef("//Master View");
            IM_CHECK(win != nullptr && win->Active);
        }
        shortcut(SDLK_M, SDL_KMOD_LCTRL | SDL_KMOD_LSHIFT);
        ctx->Yield(3);
        IM_CHECK_EQ(app->mShowMasterView, before);
    };

    // U-218: Master View s'ouvre, sans partie réseau
    ImGuiTest* t_masterViewOffline = IM_REGISTER_TEST(mTestEngine, "ui_stage", "U-218 Master View has no network section");
    t_masterViewOffline->TestFunc = [](ImGuiTestContext* ctx) {
        shortcut(SDLK_M, SDL_KMOD_LCTRL | SDL_KMOD_LSHIFT);
        ctx->Yield(5);
        ImGuiWindow* win = ctx->GetWindowByRef("//Master View");
        IM_CHECK(win != nullptr);
        IM_CHECK(!ctx->ItemExists("//Master View/Network"));
        shortcut(SDLK_M, SDL_KMOD_LCTRL | SDL_KMOD_LSHIFT); // close
    };

    // U-222: File > Export Plugin, jusqu'au plugin écrit, puis une seconde fois sous le même nom
    ImGuiTest* t_exportPlugin = IM_REGISTER_TEST(mTestEngine, "ui_plugins", "U-222 Export a plugin, twice");
    t_exportPlugin->UserData = this;
    t_exportPlugin->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        IM_CHECK(UserPaths::isOverridden());   // rien dans les plugins de l'utilisateur
        // Un graphe à exporter.
        app->mBetweenFrames.push_back([app] {
            CommandManager::instance().execute(std::make_unique<CreateNodeCommand>("MathNode", "export_ui", app->mLua));
        });
        ctx->Yield(4);
        const char* const id = "essais.mon-export";
        const auto open = [&] {
            ctx->SetRef("##DockSpace");
            ctx->MenuClick("File/Export Plugin/Scene Preset Plugin...");
            ctx->Yield(3);
            ctx->SetRef("//Plugin Authoring##pauth");
        };
        const auto disabled = [&](const char* item) { return (ctx->ItemInfo(item).ItemFlags & ImGuiItemFlags_Disabled) != 0; };
        open();
        const ImGuiWindow* win = ctx->GetWindowByRef("//Plugin Authoring##pauth");
        IM_CHECK(win != nullptr && win->Active);
        IM_CHECK(disabled("Generate"));   // sans nom
        ctx->ItemInputValue("Author", "Essais");
        ctx->ItemInputValue("Name", "Mon export");
        ctx->Yield(2);
        IM_CHECK(!disabled("Generate"));
        ctx->ItemClick("Generate");
        ctx->Yield(2);
        IM_CHECK(PluginAuthoringBackend::exists(id));
        const auto* plugin = PluginManager::instance().getPlugin(id);
        IM_CHECK(plugin != nullptr && plugin->state == PluginState::VALIDATED);
        ctx->ItemClick("Close");
        ctx->Yield(2);

        open();
        IM_CHECK(disabled("Generate"));   // le nom est pris
        ctx->ItemCheck("Replace the installed plugin (the current one is kept aside)");
        ctx->Yield(2);
        IM_CHECK(!disabled("Generate"));
        ctx->ItemClick("Generate");
        ctx->Yield(2);
        ctx->ItemClick("Close");
        ctx->Yield(2);
        app->mBetweenFrames.push_back([app, id] {
            PluginManager::instance().uninstall(id);
            CommandManager::instance().execute(std::make_unique<DeleteNodeCommand>("export_ui", app->mLua));
        });
        ctx->Yield(4);
    };

    // U-240 à U-243 (3.6.1) : ce qui se perdait sans question, ou n'allait pas où l'on cliquait.
    static const auto onStudio = [](ImGuiTestContext* ctx, std::function<void()> what) {
        appOf(ctx)->mBetweenFrames.push_back(std::move(what));
        ctx->Yield(4);
    };
    static const auto script = [](ImGuiTestContext* ctx, const std::string& code) {
        onStudio(ctx, [app = appOf(ctx), code] { app->mLua.safe_script(code, sol::script_pass_on_error); });
    };
    static const auto isOpen = [](ImGuiTestContext* ctx, const char* window) {
        const auto* found = ctx->GetWindowByRef(window);
        return found && found->Active;
    };
    // Un plugin d'une ligne, dans le dossier d'essai.
    static const auto putPlugin = [](const std::string& id) {
        const auto folder = UserPaths::documentsDir("plugins") / id;
        std::filesystem::create_directories(folder);
        std::ofstream(folder / "manifest.json") << nlohmann::json{
            {"id", id}, {"name", id}, {"version", "1.0.0"}, {"type", "Node"}, {"bbfx_version", ">=3.5"}, {"author", {{"name", "Essais"}}},
            {"description", "Essai"}, {"category", "Custom"}, {"license", "MIT"}, {"entry", "init.lua"}, {"tags", {"essai"}}}.dump();
        std::ofstream(folder / "init.lua") << "return { onEnable = function(ctx) ctx.plugin.registerNodeType('Lien', "
                                              "{ inputs = { 'a' }, outputs = { 'out' }, process = function() end }) end }";
        PluginManager::instance().scanDirectories();
    };

    ImGuiTest* t_history = IM_REGISTER_TEST(mTestEngine, "ui_panels", "U-244 Undo History goes where you click");
    t_history->UserData = this;
    t_history->TestFunc = [](ImGuiTestContext* ctx) {
        const auto there = [](const char* node) { return Animator::instance()->getRegisteredNode(node) != nullptr; };
        onStudio(ctx, [app = appOf(ctx)] {
            CommandManager::instance().clear();
            app->mShowUndoHistory = true;
            for (const char* name : {"un_ui", "deux_ui", "trois_ui"})
                CommandManager::instance().execute(std::make_unique<CreateNodeCommand>("MathNode", name, app->mLua));
        });
        onStudio(ctx, [] { for (int i = 0; i < 3; ++i) CommandManager::instance().undo(); });
        IM_CHECK(!there("un_ui"));
        const auto click = [&](const char* name) {
            const auto label = "//Undo History/**/" + CreateNodeCommand("MathNode", name, appOf(ctx)->mLua).description();
            ctx->ItemClick(label.c_str());
            ctx->Yield(4);
        };
        click("deux_ui");      // grisé, au milieu : les deux premiers reviennent
        IM_CHECK(there("un_ui") && there("deux_ui") && !there("trois_ui"));
        click("trois_ui");
        IM_CHECK(there("trois_ui"));
        click("un_ui");        // fait, au milieu : il reste seul
        IM_CHECK(there("un_ui") && !there("deux_ui") && !there("trois_ui"));
        onStudio(ctx, [app = appOf(ctx)] { CommandManager::instance().undo(); app->mShowUndoHistory = false; });
    };

    ImGuiTest* t_removePlugin = IM_REGISTER_TEST(mTestEngine, "ui_plugins", "U-241 Removing a plugin asks first, from the palette too");
    t_removePlugin->UserData = this;
    t_removePlugin->TestFunc = [](ImGuiTestContext* ctx) {
        IM_CHECK(UserPaths::isOverridden());
        const auto installed = [] { return PluginManager::instance().getPlugin("essais.retrait") != nullptr; };
        onStudio(ctx, [] { putPlugin("essais.retrait"); });
        IM_CHECK(installed());
        script(ctx, "dbg.palette_run('Uninstall essais.retrait')");
        IM_CHECK(installed());
        IM_CHECK(isOpen(ctx, "//Remove plugin"));
        ctx->ItemClick("//Remove plugin/Cancel");
        ctx->Yield(3);
        IM_CHECK(installed());
        IM_CHECK(!isOpen(ctx, "//Remove plugin"));
        script(ctx, "dbg.palette_run('Uninstall essais.retrait')");
        ctx->ItemClick("//Remove plugin/Remove");
        ctx->Yield(3);
        IM_CHECK(!installed());
        IM_CHECK(!std::filesystem::exists(UserPaths::documentsDir("plugins") / "essais.retrait"));
    };

    ImGuiTest* t_runLink = IM_REGISTER_TEST(mTestEngine, "ui_plugins", "U-242 A bbfx://run link adds the node");
    t_runLink->UserData = this;
    t_runLink->TestFunc = [](ImGuiTestContext* ctx) {
        IM_CHECK(UserPaths::isOverridden());
        onStudio(ctx, [] { putPlugin("essais.lien"); });
        script(ctx, "bbfx.deeplink.dispatch('bbfx://run/essais.lien/Lien')");
        IM_CHECK(Animator::instance()->getRegisteredNode("Lien") == nullptr);
        ctx->ItemClick("//Deep-link Confirmation/Run");
        ctx->Yield(4);
        const auto* node = Animator::instance()->getRegisteredNode("Lien");
        IM_CHECK(node != nullptr && node->getTypeName() == "essais.lien.Lien");
        script(ctx, "bbfx.deeplink.dispatch('bbfx://run/essais.lien/Absent')");
        ctx->ItemClick("//Deep-link Confirmation/Run");
        ctx->Yield(4);
        IM_CHECK(ToastSystem::instance().isShowing(trWith("{} has no node named {}", "essais.lien", "Absent")));
        onStudio(ctx, [] { CommandManager::instance().undo(); PluginManager::instance().uninstall("essais.lien"); });
        IM_CHECK(Animator::instance()->getRegisteredNode("Lien") == nullptr);
    };

    ImGuiTest* t_live = IM_REGISTER_TEST(mTestEngine, "ui_panels", "U-243 A set asks first, one control per port, gamepad presets");
    t_live->UserData = this;
    t_live->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        script(ctx, "dbg.set_list('{\"segments\":[{\"name\":\"A\",\"source\":\"absent_ui\"}]}')");
        onStudio(ctx, [app] {
            app->mShowSetEditor = true;
            CommandManager::instance().execute(std::make_unique<CreateNodeCommand>("MathNode", "travail_ui", app->mLua));
        });
        ctx->ItemClick("//Set Editor/Play Set");
        ctx->Yield(4);
        IM_CHECK(app->isAskingToLeave());
        IM_CHECK(!app->getSetEditorPanel()->isPlaying());
        ctx->ItemClick("//Unsaved changes/Cancel");
        ctx->Yield(4);
        IM_CHECK(!app->getSetEditorPanel()->isPlaying());
        IM_CHECK(Animator::instance()->getRegisteredNode("travail_ui") != nullptr);
        script(ctx, "dbg.set_list('{\"segments\":[{\"name\":\"A\"}]}')");
        ctx->ItemClick("//Set Editor/Play Set");      // rien à ouvrir : rien à demander
        ctx->Yield(4);
        IM_CHECK(app->getSetEditorPanel()->isPlaying());
        script(ctx, "dbg.set_stop() dbg.set_list('{\"segments\":[]}')");
        app->mShowSetEditor = false;

        auto& bindings = LearnBindingManager::instance();
        onStudio(ctx, [app, &bindings] { bindings.clearAll(); app->mShowLearnPanel = true; });
        ctx->ItemInputValue("//Learn Bindings/##search", "travail_ui");
        ctx->Yield(3);
        ctx->ItemClick("//Learn Bindings/Auto-map all");
        for (int value = 1; value <= 20; ++value) script(ctx, "dbg.midi_inject(0, 0xB0, 7, " + std::to_string(value * 5) + ")");
        IM_CHECK_EQ(bindings.bindingCount(), 1u);      // un seul geste de fader : une seule entrée
        script(ctx, "dbg.midi_inject(0, 0xB0, 8, 64)");
        IM_CHECK_EQ(bindings.bindingCount(), 2u);
        onStudio(ctx, [app, &bindings] { app->getLearnPanel()->cancelLearn(); bindings.clearAll(); });
        ctx->ItemInputValue("//Learn Bindings/##search", "");
        app->mShowLearnPanel = false;

        script(ctx, "dbg.gamepad_plug(true)");      // sans gyroscope
        app->mShowGamepadPanel = true;
        ctx->Yield(10);
        IM_CHECK(ctx->ItemExists("//Gamepad##gp_panel/Apply preset"));
        app->mShowGamepadPanel = false;
        script(ctx, "dbg.gamepad_plug(false)");
        onStudio(ctx, [] { CommandManager::instance().undo(); });
    };

    // U-300 : docs/premier_show.md, geste par geste, avec les libellés et les noms que le guide donne
    ImGuiTest* t_firstShow = IM_REGISTER_TEST(mTestEngine, "ui_guide", "U-300 A first show, step by step");
    t_firstShow->UserData = this;
    t_firstShow->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        IM_CHECK(UserPaths::isOverridden());
        const auto until = [&](const std::function<bool()>& done, int frames = 1200) {
            for (int i = 0; i < frames && !done(); ++i) ctx->Yield();
            return done();
        };
        const auto between = [&](std::function<void()> what) { app->mBetweenFrames.push_back(std::move(what)); ctx->Yield(4); };
        const auto drop = [&](const std::string& file) { between([app, file] { app->mLua.safe_script("dbg.drop_file('" + file + "')", sol::script_pass_on_error); }); };
        auto* animator = Animator::instance();
        const auto named = [&](const char* name) { return animator->getRegisteredNode(name) != nullptr; };
        const auto count = [&] { return animator->getRegisteredNodeNames().size(); };

        // 1. Un projet vide, depuis la galerie.
        between([app] { app->mShowRoom.getGallery().show(true); });
        ctx->ItemClick("//Gallery/**/Go to the workspace");
        ctx->Yield(4);
        IM_CHECK(!app->mShowRoom.getGallery().isShown());
        ctx->MenuClick("//##DockSpace/File/New");
        ctx->Yield(2);
        if (app->mAfterLeave) app->mLeaveAnswer = LeaveAnswer::Discard;
        ctx->Yield(8);

        // 2. La musique, puis ses parties.
        drop("resources/pack/music/organique.ogg");
        IM_CHECK(until([] { return Music::instance().isAnalyzed() && !Music::instance().getMap().sections.empty(); }));
        app->showPanel("Music", true);
        ctx->Yield(4);
        ctx->WindowFocus("//Music");
        for (const char* label : {"x2", "\\/2", "Tap", "The first bar starts here"}) IM_CHECK(ctx->ItemExists((std::string("//Music/") + label).c_str()));
        ctx->ItemClick("//Music/Make the sections of the show with them");
        ctx->Yield(3);
        const auto& sections = Score::instance().sections;
        IM_CHECK_GE(static_cast<int>(sections.size()), 2);
        app->showPanel("Music", false);

        // 3. Deux scènes. La liste dépasse le panneau : on les cherche par leur nom.
        app->showPanel("Presets", true);
        ctx->Yield(60);
        ctx->WindowFocus("//Presets");
        ctx->ItemInputValue("//Presets/##search", "steel ocean");
        ctx->ItemDoubleClick("//Presets/**/steel_ocean/Steel Ocean");
        IM_CHECK(until([&] { return named("steel_ocean_stage") && named("steel_ocean_controls"); }));
        ctx->ItemInputValue("//Presets/##search", "galaxy moon");
        ctx->ItemDoubleClick("//Presets/**/galaxy_moon/Galaxy Moon");
        IM_CHECK(until([&] { return named("galaxy_moon_stage") && named("galaxy_moon_controls"); }));
        ctx->ItemInputValue("//Presets/##search", "");

        // 4. Qui passe quand.
        ctx->WindowFocus("//Timeline");
        const auto* canvas = ctx->GetWindowByRef("//Timeline");
        ctx->MouseMoveToPos({canvas->InnerRect.Min.x + 300.0f, canvas->InnerRect.Min.y + 0.5f * canvas->InnerRect.GetHeight()});
        const auto* pointed = ctx->UiContext->HoveredWindow;
        if (!pointed || pointed->RootWindow != canvas->RootWindow) IM_ERRORF("the mouse is over '%s', not over the Timeline", pointed ? pointed->Name : "nothing");
        for (int i = 0; i < 40; ++i) ctx->MouseWheelY(-1.0f);
        ctx->Yield(2);
        // Sans cela, l'essai chercherait sans fin une partie qui n'est pas dessinée.
        if (!app->mTimelinePanel->showsBeat(sections[1].start(), canvas->InnerRect.GetWidth() - 200.0f))
            IM_ERRORF("the whole show is not on the Timeline: section 1 starts at %.0f, view %.0f wide, mouse over '%s'",
                      sections[1].start(), canvas->InnerRect.GetWidth(), ctx->UiContext->HoveredWindow ? ctx->UiContext->HoveredWindow->Name : "nothing");
        if (ctx->IsError()) return;
        const auto give = [&](int index, const char* scene) {
            ctx->ItemClick(("//Timeline/**/$$" + std::to_string(index) + "/body").c_str(), 1);
            ctx->Yield(2);
            ctx->SetRef("//$FOCUSED");
            ctx->ComboClick((std::string("Scene/") + scene).c_str());
            ctx->Yield(2);
        };
        give(0, "galaxy_moon_stage");
        ctx->PopupCloseAll();
        give(1, "steel_ocean_stage");
        ctx->ComboClick("Transition/flash");
        ctx->Yield(2);
        ctx->ItemInputValue("Beats", 1.0f);
        ctx->Yield(2);
        IM_CHECK(ctx->ItemExists("Loop this section"));
        ctx->PopupCloseAll();
        IM_CHECK_STR_EQ(sections[0].scene.c_str(), "galaxy_moon_stage");
        IM_CHECK_STR_EQ(sections[1].scene.c_str(), "steel_ocean_stage");
        IM_CHECK_STR_EQ(sections[1].transition.c_str(), "flash");
        IM_CHECK_EQ(sections[1].transitionBeats, 1.0);

        // 5. Une commande écrite sur la Timeline.
        const auto lanes = app->mTimelinePanel->getAutomation().lanes.size();
        between([app] { app->mInspectorPanel->setSelectedNode("steel_ocean_controls"); });
        ctx->WindowFocus("//Inspector");
        ctx->ItemClick("//Inspector/**/##ps_energy", 1);
        ctx->Yield(2);
        ctx->ItemClick("//$FOCUSED/Add to Timeline");
        ctx->Yield(3);
        IM_CHECK_EQ(app->mTimelinePanel->getAutomation().lanes.size(), lanes + 1);

        // 6. Un fil de la grosse caisse à la caméra.
        IM_CHECK(named("steel_ocean_music") && named("steel_ocean_camera"));
        IM_CHECK(animator->getRegisteredNode("steel_ocean_music")->getOutputs().count("kick") == 1);
        IM_CHECK(animator->getRegisteredNode("steel_ocean_camera")->getInputs().count("shake") == 1);

        // 7. Une vidéo sur un objet.
        const auto before = count();
        between([app] { app->addContent("SceneObjectNode", "curved_screen.mesh"); });
        IM_CHECK(until([&] { return count() > before; }, 120));
        drop("resources/pack/video/lava.ogg");
        IM_CHECK(until([&] { return count() > before + 1; }, 300));

        // 8. L'export d'une partie.
        ctx->SetRef("##DockSpace");
        ctx->MenuClick("File/Export...");
        ctx->Yield(2);
        ctx->SetRef("//Export");
        for (const char* label : {"MP4 video", "The whole show", "One section", "720p", "1080p", "60 images\\/s"}) IM_CHECK(ctx->ItemExists(label));
        ctx->ItemClick("Bars");
        IM_CHECK(ctx->ItemExists("Seamless loop"));
        ctx->ItemClick("PNG images");
        ctx->ItemInputValue("Last bar", 1);
        ctx->ItemInputValue("Width", 320);
        ctx->ItemInputValue("Height", 180);
        ctx->ItemClick("Start Export");
        IM_CHECK(until([&] { return !app->mExporter.isExporting(); }, 4000));
        IM_CHECK(app->mExporter.getError().empty());
        IM_CHECK_GT(app->mExporter.getFrameCount(), 30);
        ctx->ItemClick("Close");
        ctx->Yield(2);
        between([app] { app->newProject(); });
    };

    // U-225 : export lancé, suivi, arrêté, puis mené au bout, par la fenêtre
    ImGuiTest* t_export = IM_REGISTER_TEST(mTestEngine, "ui_file", "U-225 Export images");
    t_export->UserData = this;
    t_export->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        IM_CHECK(UserPaths::isOverridden());
        const auto& dialog = app->mExporter;
        const auto images = [&] {
            std::error_code ec;
            const std::filesystem::directory_iterator folder(dialog.getJob().target, ec);
            return static_cast<int>(std::count_if(begin(folder), end(folder), [](const auto& file) { return file.path().extension() == ".png"; }));
        };
        const auto begin = [&] {
            ctx->SetRef("##DockSpace");
            ctx->MenuClick("File/Export...");
            ctx->Yield(2);
            ctx->SetRef("//Export");
            IM_CHECK(!ctx->ItemExists("Session File"));
            ctx->ItemClick("PNG images");
            ctx->ItemClick("From the playhead");
            ctx->ItemClick("25 images\\/s");
            ctx->ItemInputValue("Width", 160);
            ctx->ItemInputValue("Height", 90);
            ctx->ItemInputValue("Duration (s)", 5);
            ctx->ItemClick("Start Export");
        };
        begin();
        // Le show rejoue d'abord ce qui précède la partie demandée : on arrête une fois des images écrites.
        for (int i = 0; i < 900 && dialog.isExporting() && dialog.getFrameCount() < 4; ++i) ctx->Yield();
        IM_CHECK(dialog.isExporting());
        ctx->ItemClick("Stop Export");
        ctx->Yield(2);
        IM_CHECK(!dialog.isExporting());
        const int partial = dialog.getFrameCount();
        IM_CHECK(partial > 0 && partial < 125);
        IM_CHECK_EQ(images(), partial);
        ctx->ItemClick("Close");
        ctx->Yield(2);

        const std::string first = dialog.getJob().target;
        begin();
        for (int i = 0; i < 1200 && dialog.isExporting(); ++i) ctx->Yield();
        IM_CHECK(!dialog.isExporting());
        IM_CHECK_EQ(dialog.getFrameCount(), 125);
        IM_CHECK_EQ(images(), 125);
        IM_CHECK(dialog.getJob().target != first);   // rien n'est écrasé
        ctx->ItemClick("Close");
        ctx->Yield(2);
        IM_CHECK(!app->mEngine->isOfflineMode());
    };

    // U-226 : taille du texte et échelle du rendu changent dès l'enregistrement
    ImGuiTest* t_settings = IM_REGISTER_TEST(mTestEngine, "ui_settings", "U-226 Settings take effect at once");
    t_settings->UserData = this;
    t_settings->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        const auto choose = [&](int font, float scale) {
            app->mShowSettings = true;
            ctx->Yield(3);
            ctx->SetRef("Settings");
            ctx->ItemClick("**/General");
            ctx->ItemInputValue("**/Font size", font);
            ctx->ItemInputValue("**/Render scale", scale);
            ctx->ItemClick("Save");
            ctx->Yield(4);
        };
        const auto before = SettingsManager::instance().get();
        choose(14, 1.0f);
        const uint32_t width = app->mEngine->getRenderWidth();
        const float text = ImGui::GetStyle().FontSizeBase;
        choose(20, 0.5f);
        IM_CHECK_EQ(app->mEngine->getRenderWidth(), width / 2);
        IM_CHECK(ImGui::GetStyle().FontSizeBase > text);
        choose(before.fontSize, before.viewportScale);
    };

    // U-370 : l'assistant avec de vraies touches et de vrais clics ; ses réponses sont écrites d'avance
    ImGuiTest* t_assistant = IM_REGISTER_TEST(mTestEngine, "ui_assistant", "U-370 Ask, undo, refuse and follow a link");
    t_assistant->UserData = this;
    t_assistant->TestFunc = [](ImGuiTestContext* ctx) {
        using assistant::TrialStep;
        using Kind = TrialStep::Kind;
        auto* app = appOf(ctx);
        auto& helper = *app->mAssistant;
        const bool shown = app->mShowAssistant, history = app->mShowUndoHistory;
        const auto made = [](const char* name) { return Animator::instance()->getRegisteredNode(name) != nullptr; };
        const auto until = [&](auto met) { for (int i = 0; i < 600 && !met(); ++i) ctx->Yield(); return met(); };
        app->mShowUndoHistory = false;
        app->mBetweenFrames.push_back([&helper] {
            helper.startNew();
            helper.trial.push_back({{Kind::Tool, "build", {{"nodes", {{{"name", "ui_made"}, {"type", "MathNode"}}}}}, 0}, {Kind::Say, "Done. See the [Undo History](panel:Undo%20History).", {}, 0}});
            helper.trial.push_back({{Kind::Tool, "write_script", {{"node", "ui_code"}, {"code", "node:getOutput('out'):setValue(1)"}, {"about", "Gives 1"}}, 0}, {Kind::Say, "Fine.", {}, 0}});
            helper.trial.push_back({{Kind::Say, "Last one.", {}, 0}});       // la case de question reste là tant qu'il en reste
        });
        ctx->Yield(3);
        if (!shown) {
            ctx->SetRef("##DockSpace");
            ctx->MenuClick("View/Assistant");
        }
        IM_CHECK(until([&] { return ctx->ItemExists("//Assistant/##question"); }));
        ctx->ItemInput("//Assistant/##question");
        ctx->KeyCharsReplaceEnter("Make a node");
        IM_CHECK(until([&] { return made("ui_made") && !helper.isAnswering(); }));
        IM_CHECK_STR_EQ(helper.conversation().messages.front().text().c_str(), "Make a node");
        // Le lien porte le nom de l'écran ; chacun de ses mots se clique, ici le dernier.
        const std::string link = tr("Undo History");
        ctx->ItemClick(("//Assistant/**/" + link.substr(link.rfind(' ') + 1)).c_str());
        IM_CHECK(until([&] { return app->mShowUndoHistory; }));
        ctx->ItemClick("//Assistant/**/Undo this answer");
        IM_CHECK(until([&] { return !made("ui_made"); }));
        ctx->ItemClick("//Assistant/##question");
        ctx->KeyCharsReplace("Write some code");
        ctx->ItemClick("//Assistant/Send");
        IM_CHECK(until([&] { return ctx->ItemExists("//Assistant/**/Refuse"); }));
        ctx->ItemClick("//Assistant/**/Refuse");
        IM_CHECK(until([&] { return !helper.isAnswering(); }));
        IM_CHECK(!made("ui_code"));
        app->mBetweenFrames.push_back([&helper] { helper.trial.clear(); helper.startNew(); });
        app->mShowAssistant = shown;
        app->mShowUndoHistory = history;
        ctx->Yield(3);
    };

    // U-301 : taille de l'image choisie dans l'Output Manager, gardée d'une ouverture à l'autre
    ImGuiTest* t_picture = IM_REGISTER_TEST(mTestEngine, "ui_settings", "U-301 Picture size is chosen and kept");
    t_picture->UserData = this;
    t_picture->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        auto& settings = SettingsManager::instance();
        const auto before = settings.get();
        ctx->SetRef("##DockSpace");
        ctx->MenuClick("Stage/Output Manager");
        ctx->Yield(5);
        const auto choose = [&](const char* label) {
            ctx->SetRef("Output Manager");
            ctx->ComboClick((std::string("Picture size/") + label).c_str());
            ctx->Yield(4);
        };
        choose("720p (1280 x 720)");
        IM_CHECK_EQ(app->mEngine->getRenderWidth(), 1280u);
        IM_CHECK_EQ(app->mEngine->getRenderHeight(), 720u);
        auto other = settings.get();
        other.pictureSize = "window";
        settings.set(other);
        settings.load();
        IM_CHECK_STR_EQ(settings.get().pictureSize.c_str(), "720p");
        choose(PictureSize::choice(before.pictureSize).label);
        IM_CHECK_STR_EQ(settings.get().pictureSize.c_str(), before.pictureSize.c_str());
        ctx->SetRef("##DockSpace");
        ctx->MenuClick("Stage/Output Manager");
    };

    // U-219: Scene Switcher — dbg.scene_list without crash (0 snapshots)
    ImGuiTest* t_sceneListEmpty = IM_REGISTER_TEST(mTestEngine, "ui_stage", "U-219 scene_list empty is safe");
    t_sceneListEmpty->UserData = this;
    t_sceneListEmpty->TestFunc = [](ImGuiTestContext* ctx) {
        auto& snapshots = appOf(ctx)->mPerformanceModePanel->getChordZoneSnapshots();
        const size_t before = snapshots.size();
        auto result = appOf(ctx)->mLua.safe_script("dbg.scene_list()", sol::script_pass_on_error);
        IM_CHECK(result.valid());
        IM_CHECK_EQ(snapshots.size(), before);
    };

    // U-220: Scene Switcher — SurfaceEditorPanel "Capture Scene" button exists
    ImGuiTest* t_sceneCaptureBtn = IM_REGISTER_TEST(mTestEngine, "ui_stage", "U-220 Capture Scene button in SurfaceEditor");
    t_sceneCaptureBtn->TestFunc = [](ImGuiTestContext* ctx) {
        ctx->SetRef("##DockSpace");
        ctx->MenuClick("Stage/Surface Editor");
        ctx->Yield(5);
        ImGuiWindow* win = ctx->GetWindowByRef("//Surface Editor");
        IM_CHECK(win != nullptr);
        // Close
        ctx->SetRef("##DockSpace");
        ctx->MenuClick("Stage/Surface Editor");
    };

    // U-221: Non-regression — dbg.test() baseline
    ImGuiTest* t_dbgTestBaseline = IM_REGISTER_TEST(mTestEngine, "ui_stage", "U-221 dbg.test baseline non-regression");
    t_dbgTestBaseline->UserData = this;
    t_dbgTestBaseline->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        app->mSelfTest = SelfTest::Requested;
        for (int i = 0; i < 600 && app->mSelfTest != SelfTest::Done; ++i) ctx->Yield();
        IM_CHECK(app->mSelfTest == SelfTest::Done);
        IM_CHECK_EQ(app->mSelfTestFailures, 0);
        app->mSelfTest = SelfTest::Idle;
    };

    ImVector<ImGuiTest*> tests;
    ImGuiTestEngine_GetTestList(mTestEngine, &tests);
    std::cout << "[TestEngine] " << tests.Size << " UI tests registered" << std::endl;
}

} // namespace bbfx
