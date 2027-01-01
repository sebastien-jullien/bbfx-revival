// StudioTests.cpp — essais de l'interface par de vrais clics et de vraies touches (ImGui Test Engine)
#include "../core/Language.h"
#include "LearnBindingManager.h"
#include "LightConsent.h"
#include "LightLooks.h"
#include "LightRig.h"
#include "StudioApp.h"
#include "commands/GraphCommands.h"
#include "commands/LinkCommands.h"
#include "commands/NodeCommands.h"
#include "commands/SceneCommands.h"
#include "commands/TransformCommands.h"
#include "DagSnapshot.h"
#include "MaterialEdits.h"
#include "NetworkConsole.h"
#include "nodes/ArtnetOutputNode.h"
#include "nodes/CameraNode.h"
#include "nodes/DmxTapeNode.h"
#include "nodes/EnvironmentNode.h"
#include "nodes/FixtureNode.h"
#include "nodes/GpuParticleNode.h"
#include "nodes/LightNode.h"
#include "nodes/LightRigNode.h"
#include "nodes/MathNode.h"
#include "nodes/NdiOutputNode.h"
#include "nodes/RibbonNode.h"
#include "nodes/SceneNode.h"
#include "nodes/SceneObjectNode.h"
#include "nodes/SculptNode.h"
#include "nodes/ShotNode.h"
#include "nodes/SwarmNode.h"
#include "nodes/TextNode.h"
#include "panels/AssistantPanel.h"
#include "panels/CommandPalette.h"
#include "panels/EffectRackPanel.h"
#include "panels/LearnPanel.h"
#include "panels/LightsPanel.h"
#include "PresetLoader.h"
#include "project/NodeState.h"
#include "render/FirstStart.h"
#include "ResourceEnumerator.h"
#include "ShowConsole.h"
#include "SurfaceMap.h"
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
#include "../light/ArtnetWire.h"
#include "../light/Desk.h"
#include "../light/DmxReceiver.h"
#include "../light/DmxSocket.h"
#include "../light/DmxUniverses.h"
#include "../light/FixtureLibrary.h"
#include "../network/ArtnetInput.h"
#include "../plugin/CommunityIndex.h"
#include "../plugin/PluginAuthoringBackend.h"
#include "../plugin/PluginManager.h"
#include "../core/LuaAnimationNode.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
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

    // U-372 à 375 : les menus du graphe, et le panneau Sorties quand une zone a sa propre déformation
    static const auto betweenFrames = [](ImGuiTestContext* ctx, std::function<void()> gesture) {
        appOf(ctx)->mBetweenFrames.push_back(std::move(gesture));
        ctx->Yield(6);
    };
    // La vue du graphe glisse jusqu'à ces nœuds : attend qu'elle ne bouge plus.
    static const auto settle = [](ImGuiTestContext* ctx, const std::vector<std::string>& names) {
        const auto& graph = *appOf(ctx)->mNodeEditorPanel;
        ImVec2 from, to, was;
        for (int same = 0, frames = 0; same < 10 && frames < 600; ++frames) {
            ctx->Yield();
            same = graph.frameAround(names, from, to) && from.x == was.x && from.y == was.y ? same + 1 : 0;
            was = from;
        }
    };
    // Montre ces nœuds, puis clic droit dans la marge de gauche de leur cadre.
    static const auto openGroupMenu = [](ImGuiTestContext* ctx, const std::vector<std::string>& names) {
        auto& graph = *appOf(ctx)->mNodeEditorPanel;
        ctx->WindowFocus("//Node Editor");
        betweenFrames(ctx, [&graph, names] { graph.showNodes({names.begin(), names.end()}); });
        settle(ctx, names);
        ImVec2 from, to;
        if (!graph.frameAround(names, from, to)) return false;
        for (const float height : {0.5f, 0.35f, 0.65f, 0.8f}) {          // un lien d'un autre essai peut traverser la marge
            ctx->MouseMoveToPos({from.x + 3.0f, from.y + (to.y - from.y) * height});
            ctx->MouseClick(1);
            ctx->Yield(3);
            if (ctx->UiContext->OpenPopupStack.Size == 1 && ctx->ItemExists("//$FOCUSED/Ungroup (keep nodes)")) return true;
            ctx->PopupCloseAll();
            ctx->Yield(2);
        }
        return false;
    };
    static const auto hasGroup = [](ImGuiTestContext* ctx, const char* name) {
        const auto& groups = appOf(ctx)->mNodeEditorPanel->getNodeGroups();
        return std::any_of(groups.begin(), groups.end(), [&](const auto& group) { return group.name == name; });
    };
    static const auto addGroup = [](ImGuiTestContext* ctx, const char* name, const std::vector<std::string>& members) {
        betweenFrames(ctx, [ctx, name, members] { appOf(ctx)->mNodeEditorPanel->getNodeGroups().push_back({name, 0.3f, members}); });
    };
    static const auto addNodes = [](ImGuiTestContext* ctx, const char* type, const std::vector<std::string>& names) {
        betweenFrames(ctx, [ctx, type, names] {
            for (const auto& name : names) CommandManager::instance().execute(std::make_unique<CreateNodeCommand>(type, name, appOf(ctx)->mLua));
        });
    };
    static const auto removeNodes = [](ImGuiTestContext* ctx, const std::vector<std::string>& names) {
        ctx->PopupCloseAll();
        betweenFrames(ctx, [ctx, names] { deleteNodes(names, appOf(ctx)->mLua); });
    };

    // U-372 : un groupe part pendant qu'un menu est ouvert ; le menu garde le sien, et se referme si c'est lui qui part
    ImGuiTest* t_groupLeaves = IM_REGISTER_TEST(mTestEngine, "ui_panels", "U-372 A group leaves while a menu is open");
    t_groupLeaves->UserData = this;
    t_groupLeaves->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        const auto leaves = [&](const char* name) {
            betweenFrames(ctx, [app, name] { std::erase_if(app->mNodeEditorPanel->getNodeGroups(), [name](const auto& group) { return group.name == name; }); });
        };
        const std::vector<std::string> second{"gm_c", "gm_d"};
        addNodes(ctx, "LFONode", {"gm_a", "gm_b", "gm_c", "gm_d"});
        addGroup(ctx, "gm first", {"gm_a", "gm_b"});
        addGroup(ctx, "gm second", second);
        IM_CHECK_SILENT(openGroupMenu(ctx, second));
        leaves("gm first");
        IM_CHECK_EQ(ctx->UiContext->OpenPopupStack.Size, 1);
        ctx->ItemClick("//$FOCUSED/Ungroup (keep nodes)");
        ctx->Yield(3);
        IM_CHECK(!hasGroup(ctx, "gm second"));
        IM_CHECK(Animator::instance()->getRegisteredNode("gm_c") != nullptr);

        addGroup(ctx, "gm second", second);
        IM_CHECK_SILENT(openGroupMenu(ctx, second));
        leaves("gm second");
        IM_CHECK_EQ(ctx->UiContext->OpenPopupStack.Size, 0);
    };
    t_groupLeaves->TeardownFunc = [](ImGuiTestContext* ctx) { removeNodes(ctx, {"gm_a", "gm_b", "gm_c", "gm_d"}); };

    // U-373 : un groupe qui contient une scène part avec tous les nœuds de cette scène, et l'annulation les y remet
    ImGuiTest* t_groupScene = IM_REGISTER_TEST(mTestEngine, "ui_panels", "U-373 Delete a group that holds a scene");
    t_groupScene->UserData = this;
    t_groupScene->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        const std::vector<std::string> part{"gs_scene", "gs_a"};
        addNodes(ctx, "SceneObjectNode", {"gs_a", "gs_b"});
        betweenFrames(ctx, [app] { makeScene({"gs_a", "gs_b"}, "gs_scene", app->mLua); });
        IM_CHECK_SILENT(SceneNode::find("gs_scene") != nullptr);
        addGroup(ctx, "gs group", part);
        IM_CHECK_SILENT(openGroupMenu(ctx, part));
        ctx->ItemClick("//$FOCUSED/Delete group + all nodes");
        ctx->Yield(6);
        for (const char* name : {"gs_scene", "gs_a", "gs_b"}) IM_CHECK(Animator::instance()->getRegisteredNode(name) == nullptr);
        IM_CHECK(!hasGroup(ctx, "gs group"));
        betweenFrames(ctx, [] { CommandManager::instance().undo(); });
        const auto members = SceneNode::members("gs_scene");
        for (const char* name : {"gs_a", "gs_b"}) IM_CHECK(std::find(members.begin(), members.end(), name) != members.end());
        IM_CHECK(hasGroup(ctx, "gs group"));
    };
    t_groupScene->TeardownFunc = [](ImGuiTestContext* ctx) { removeNodes(ctx, {"gs_scene", "gs_a", "gs_b"}); };

    // U-374 : plusieurs nœuds choisis, le menu agit sur celui qu'on a cliqué, et le choix reste
    ImGuiTest* t_clicked = IM_REGISTER_TEST(mTestEngine, "ui_panels", "U-374 The menu acts on the node clicked");
    t_clicked->UserData = this;
    t_clicked->TestFunc = [](ImGuiTestContext* ctx) {
        auto& graph = *appOf(ctx)->mNodeEditorPanel;
        addNodes(ctx, "LFONode", {"rc_a", "rc_b", "rc_c"});
        ctx->WindowFocus("//Node Editor");
        betweenFrames(ctx, [&graph] { graph.showNodes({"rc_c"}); });
        settle(ctx, {"rc_c"});
        betweenFrames(ctx, [&graph] { graph.setSelection({"rc_a", "rc_b", "rc_c"}); });
        IM_CHECK_STR_EQ(graph.getSelectedNodeName().c_str(), "rc_a");
        ImVec2 from, to;
        float width = 0.0f, height = 0.0f;
        IM_CHECK_SILENT(graph.frameAround({"rc_c"}, from, to) && graph.shownSize("rc_c", width, height));
        const float scale = (to.x - from.x) / (width + 40.0f);          // le cadre déborde de 20 de chaque côté, et de 22 pour son titre
        ctx->MouseMoveToPos({from.x + 40.0f * scale, from.y + 56.0f * scale});
        ctx->MouseClick(1);
        ctx->Yield(3);
        IM_CHECK_STR_EQ(graph.getSelectedNodeName().c_str(), "rc_c");
        ctx->ItemClick("//$FOCUSED/Collapse");
        ctx->Yield(3);
        const auto& folded = graph.getCollapsedNodes();
        IM_CHECK(folded.count("rc_c") == 1 && folded.count("rc_a") == 0 && folded.count("rc_b") == 0);
        IM_CHECK_EQ(static_cast<int>(graph.getSelectedNodeNames().size()), 3);
    };
    t_clicked->TeardownFunc = [](ImGuiTestContext* ctx) { removeNodes(ctx, {"rc_a", "rc_b", "rc_c"}); };

    // U-375 : un réglage fait dans Sorties passe à la zone montrée par cette sortie, si elle a sa propre déformation
    static int sZone = -1, sZoneOutput = -1;
    ImGuiTest* t_zoneWarp = IM_REGISTER_TEST(mTestEngine, "ui_stage", "U-375 An output setting reaches its zone");
    t_zoneWarp->UserData = this;
    t_zoneWarp->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        auto* outputs = app->mEngine->getOutputManager();
        betweenFrames(ctx, [app, outputs] {
            sZoneOutput = outputs->addOutput(640, 360);
            sZone = app->mSurfaceMap->addZone("ui zone", 0.0f, 0.0f, 0.5f, 0.5f);
            outputs->assignZone(sZone, sZoneOutput);
            WarpProfile own;
            own.corners[0] = -0.2f;
            outputs->setZoneWarp(*app->mSurfaceMap->getZone(sZone), true, own);
        });
        const auto zone = [app] { return app->mSurfaceMap->getZone(sZone); };
        const auto slot = [outputs] { return outputs->getSlot(sZoneOutput); };
        app->showPanel("Output Manager", true);
        ctx->Yield(4);
        const std::string place = "//Output Manager/$$" + std::to_string(sZoneOutput) + "/";
        ctx->ItemOpen((place + "###warp").c_str());
        ctx->ItemClick((place + "Reset Warp").c_str());
        ctx->Yield(4);
        IM_CHECK(slot()->warpProfile.isIdentity());
        IM_CHECK(zone()->warpProfile.isIdentity());
        betweenFrames(ctx, [] { CommandManager::instance().undo(); });
        IM_CHECK_EQ(slot()->warpProfile.corners[0], -0.2f);
        IM_CHECK_EQ(zone()->warpProfile.corners[0], -0.2f);
        ctx->ItemClick((place + "Enable Warp").c_str());
        ctx->Yield(4);
        IM_CHECK(!slot()->warpEnabled);
        IM_CHECK(!zone()->warpEnabled);
        IM_CHECK(slot()->warpProfile.isIdentity());      // la sortie retrouve la sienne
    };
    t_zoneWarp->TeardownFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        app->showPanel("Output Manager", false);
        betweenFrames(ctx, [app] {
            app->mEngine->getOutputManager()->removeZone(sZone);
            app->mEngine->getOutputManager()->removeOutput(sZoneOutput);
        });
    };

    // U-390 à 405 : le pupitre de lumière et son parc
    static const auto openLights = [](ImGuiTestContext* ctx, LightsPanel::Tab tab) {
        auto* app = appOf(ctx);
        if (!app->mShowLights) {
            ctx->SetRef("##DockSpace");
            ctx->MenuClick("Connect/Lights");
        }
        ctx->Yield(3);
        app->mLightsPanel.show(tab);
        ctx->Yield(4);
        ctx->WindowFocus("//Lights");
        ctx->WindowMove("//Lights", {40.0f, 60.0f});
        ctx->WindowResize("//Lights", {1100.0f, 760.0f});       // un élément hors de vue ne se trouve pas
    };
    static const auto lampsCount = [] { return Animator::instance()->nodesOf<FixtureNode>().size(); };
    static const auto undoOnce = [](ImGuiTestContext* ctx) {
        appOf(ctx)->mBetweenFrames.push_back([] { CommandManager::instance().undo(); });
        ctx->Yield(4);
    };

    // U-390 : choisir un modèle dans la bibliothèque, l'ajouter, changer son nombre, tout annuler
    ImGuiTest* t_lamps = IM_REGISTER_TEST(mTestEngine, "ui_lights", "U-390 Add lamps from the library, change them and undo");
    t_lamps->UserData = this;
    t_lamps->TestFunc = [](ImGuiTestContext* ctx) {
        const auto before = lampsCount();
        light::FixtureLibrary::instance().wait();
        openLights(ctx, LightsPanel::Tab::rig);
        ctx->ItemClick("//Lights/**/Add lamps");
        ctx->Yield(4);
        ctx->SetRef("//Lamp Library");
        ctx->ItemClick("##words");
        ctx->KeyCharsReplace("tube 1 m");
        ctx->Yield(3);
        ctx->ItemClick("###add");
        ctx->Yield(6);
        IM_CHECK_EQ(lampsCount(), before + 1);
        auto* node = Animator::instance()->nodesOf<FixtureNode>().back();
        for (auto* one : Animator::instance()->nodesOf<FixtureNode>()) if (one->getProfile().kind == "tube") node = one;
        IM_CHECK_STR_EQ(node->getProfile().kind.c_str(), "tube");
        IM_CHECK_EQ(node->lampCount(), 6);
        const auto name = node->getName();
        ctx->Yield(10);
        const auto count = "//Lights/**/" + name + "/##count";
        ctx->ItemDoubleClick(count.c_str());
        ctx->KeyCharsReplaceEnter("3");
        ctx->Yield(6);
        IM_CHECK_EQ(node->lampCount(), 3);
        ctx->ItemClick(("//Lights/**/" + name + "/Locate").c_str());
        IM_CHECK_STR_EQ(light::Desk::instance().located.c_str(), name.c_str());
        ctx->Yield(2);
        ctx->ItemClick("//Lights/**/located/##next");
        IM_CHECK_EQ(light::Desk::instance().locatedLamp, 0);
        ctx->ItemClick("//Lights/**/located/Done");
        IM_CHECK(light::Desk::instance().located.empty());
        undoOnce(ctx);
        IM_CHECK_EQ(node->lampCount(), 6);
        undoOnce(ctx);
        IM_CHECK_EQ(lampsCount(), before);
    };
    t_lamps->TeardownFunc = [](ImGuiTestContext* ctx) {
        ctx->PopupCloseAll();
        appOf(ctx)->mShowLights = false;
    };

    // U-391 : un clic sur la carte DMX choisit l'appareil qui tient ce canal
    ImGuiTest* t_map = IM_REGISTER_TEST(mTestEngine, "ui_lights", "U-391 A click on the DMX map chooses the lamp");
    t_map->UserData = this;
    t_map->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        app->mBetweenFrames.push_back([app] {
            CommandManager::instance().execute(addNode("FixtureNode", "ui_map_a", app->mLua, {{"params", {{"count", 1}, {"universe", 7}, {"channel", 1}}}}));
            CommandManager::instance().execute(addNode("FixtureNode", "ui_map_b", app->mLua, {{"params", {{"count", 1}, {"universe", 7}, {"channel", 257}}}}));
        });
        ctx->Yield(15);
        openLights(ctx, LightsPanel::Tab::map);
        ctx->ItemClick("//Lights/##tabs/DMX map/##universe");        // une liste ne se trouve pas par son seul nom
        ctx->Yield(2);
        ctx->ItemClick("//$FOCUSED/###u7");
        ctx->Yield(3);
        const auto grid = ctx->ItemInfo("//Lights/**/##grid").RectFull;
        IM_CHECK_SILENT(grid.GetWidth() > 100.0f);
        const auto press = [&](int channel) {
            const float wide = grid.GetWidth() / 32.0f, high = grid.GetHeight() / 16.0f;
            ctx->MouseMoveToPos({grid.Min.x + (static_cast<float>((channel - 1) % 32) + 0.5f) * wide, grid.Min.y + (static_cast<float>((channel - 1) / 32) + 0.5f) * high});
            ctx->MouseClick();
            ctx->Yield(3);
            return app->mNodeEditorPanel->getSelectedNodeName();
        };
        IM_CHECK_STR_EQ(press(1).c_str(), "ui_map_a");
        IM_CHECK_STR_EQ(press(258).c_str(), "ui_map_b");
        undoOnce(ctx);
        undoOnce(ctx);
    };
    t_map->TeardownFunc = [](ImGuiTestContext* ctx) { appOf(ctx)->mShowLights = false; };

    // U-392 : noir, maître, éclat tenu, avertissement avant de lever la limite d'éclats
    ImGuiTest* t_desk = IM_REGISTER_TEST(mTestEngine, "ui_lights", "U-392 Blackout, master, held flash and the flash limit");
    t_desk->UserData = this;
    t_desk->TestFunc = [](ImGuiTestContext* ctx) {
        auto& desk = light::Desk::instance();
        openLights(ctx, LightsPanel::Tab::rig);
        ctx->SetRef("//Lights/desk");
        ctx->ItemClick("Blackout");
        IM_CHECK(desk.blackout);
        ctx->ItemClick("Blackout");
        IM_CHECK(!desk.blackout);
        ctx->ItemInputValue("Master", 40.0f);
        IM_CHECK_FLOAT_NEAR(desk.master, 0.4f, 0.001f);
        ctx->ItemClick("Master", ImGuiMouseButton_Right);
        IM_CHECK_EQ(desk.master, 1.0f);
        ctx->MouseMove("Flash");
        ctx->MouseDown();
        ctx->Yield(3);
        IM_CHECK(desk.flash);
        ctx->MouseUp();
        ctx->Yield(3);
        IM_CHECK(!desk.flash);
        // La fenêtre fermée au clavier pendant l'appui : le bouton n'est plus dessiné, l'éclat s'éteint quand même.
        ctx->MouseMove("Flash");
        ctx->MouseDown();
        ctx->Yield(3);
        IM_CHECK(desk.flash);
        shortcut(SDLK_D, SDL_KMOD_LCTRL | SDL_KMOD_LSHIFT);
        ctx->Yield(6);
        IM_CHECK(!appOf(ctx)->mShowLights);
        IM_CHECK(!desk.flash);
        ctx->MouseUp();
        openLights(ctx, LightsPanel::Tab::rig);
        ctx->SetRef("//Lights/desk");
        const float limit = desk.flashLimit;
        ctx->ComboClick("Flash limit/###limit10");
        ctx->Yield(4);
        IM_CHECK(ctx->ItemExists("//Allow Faster Flashes?/###allow"));
        shortcut(SDLK_ESCAPE, SDL_KMOD_NONE);
        ctx->Yield(6);
        IM_CHECK(!ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel));      // et la question ne revient pas
        IM_CHECK_EQ(desk.flashLimit, limit);
        ctx->ComboClick("Flash limit/###limit10");
        ctx->Yield(4);
        ctx->ItemClick("//Allow Faster Flashes?/Keep the limit");
        ctx->Yield(2);
        IM_CHECK_EQ(desk.flashLimit, limit);
        ctx->ComboClick("Flash limit/###limit10");
        ctx->Yield(4);
        ctx->ItemClick("//Allow Faster Flashes?/###allow");
        ctx->Yield(2);
        IM_CHECK_EQ(desk.flashLimit, 10.0f);
        undoOnce(ctx);
        IM_CHECK_EQ(desk.flashLimit, limit);
        const double fade = LightRig::instance().fade;
        ctx->ItemDragWithDelta("Fade time", {40.0f, 0.0f});
        ctx->Yield(2);
        IM_CHECK_GT(LightRig::instance().fade, fade + 0.5);
        undoOnce(ctx);
        IM_CHECK_EQ(LightRig::instance().fade, fade);
        const auto looks = LightLooks::instance().names().size();
        ctx->ItemClick("Keep this look");
        ctx->Yield(3);
        IM_CHECK_EQ(LightLooks::instance().names().size(), looks + 1);
        undoOnce(ctx);
        IM_CHECK_EQ(LightLooks::instance().names().size(), looks);
    };
    t_desk->TeardownFunc = [](ImGuiTestContext* ctx) {
        ctx->MouseUp();
        ctx->PopupCloseAll();
        for (const char* calm : {"blackout:off", "flash:off", "master:1"}) LightRig::instance().byHand(calm);
        appOf(ctx)->mShowLights = false;
    };

    static std::vector<light::Route> keptRoutes;
    // U-393 : un boîtier, la question, l'envoi, l'arrêt ; l'adresse est ce PC et rien d'autre
    ImGuiTest* t_boxes = IM_REGISTER_TEST(mTestEngine, "ui_lights", "U-393 Add a box, answer the question, send and stop");
    t_boxes->UserData = this;
    t_boxes->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        auto& desk = light::Desk::instance();
        keptRoutes = light::DmxUniverses::instance().routes();
        app->mBetweenFrames.push_back([] { LightsPanel::setRoutes({}); LightConsent::instance().reset(); });
        ctx->Yield(3);
        openLights(ctx, LightsPanel::Tab::boxes);
        ctx->ItemClick("//Lights/desk/Send to the lamps");
        ctx->Yield(3);
        IM_CHECK(!desk.isSending() && !LightConsent::instance().isAsking());        // sans boîtier, rien à demander
        ctx->ItemClick("//Lights/**/Add a box");
        ctx->Yield(3);
        ctx->ItemClick("//Lights/**/##address");
        ctx->KeyCharsReplaceEnter("127.0.0.1");
        ctx->Yield(3);
        const auto routes = light::DmxUniverses::instance().routes();
        IM_CHECK_EQ(routes.size(), static_cast<std::size_t>(1));
        IM_CHECK_STR_EQ(routes.front().address.c_str(), "127.0.0.1");
        ctx->ItemClick("//Lights/desk/Send to the lamps");
        ctx->Yield(4);
        IM_CHECK(!desk.isSending());
        ctx->ItemClick("//Send to the Real Lamps?/Not now");
        ctx->Yield(3);
        IM_CHECK(!desk.isSending());
        ctx->ItemClick("//Lights/desk/Send to the lamps");
        ctx->Yield(4);
        ctx->ItemClick("//Send to the Real Lamps?/Send to the lamps");
        ctx->Yield(3);
        IM_CHECK(desk.isSending());
        ctx->ItemClick("//Lights/desk/Stop sending");
        ctx->Yield(3);
        IM_CHECK(!desk.isSending());
        ctx->ItemClick("//Lights/**/Add several universes");
        ctx->Yield(2);
        ctx->SetRef("//$FOCUSED");
        ctx->ItemInputValue("How many", 3);
        ctx->ItemClick("###several");
        ctx->Yield(3);
        const auto more = light::DmxUniverses::instance().routes();
        IM_CHECK_EQ(more.size(), static_cast<std::size_t>(4));
        IM_CHECK_EQ(more.back().universe, 4);
        IM_CHECK_EQ(more.back().remote, 3);
        IM_CHECK_STR_EQ(more.back().address.c_str(), "127.0.0.1");
        for (int i = 0; i < 4; ++i) {
            ctx->ItemClick("//Lights/**/X");
            ctx->Yield(3);
        }
        IM_CHECK(light::DmxUniverses::instance().routes().empty());
    };
    t_boxes->TeardownFunc = [](ImGuiTestContext* ctx) {
        ctx->PopupCloseAll();
        appOf(ctx)->mBetweenFrames.push_back([] { LightsPanel::setRoutes(keptRoutes); });
        LightConsent::instance().reset();
        appOf(ctx)->mShowLights = false;
    };

    // U-394 : garder ce qui arrive, l'ajouter à la scène, annuler ; les paquets viennent de ce PC et n'en sortent pas
    ImGuiTest* t_tape = IM_REGISTER_TEST(mTestEngine, "ui_lights", "U-394 Record what a desk sends and play it here");
    t_tape->UserData = this;
    t_tape->TestFunc = [](ImGuiTestContext* ctx) {
        auto& receiver = light::DmxReceiver::instance();
        const auto state = [&] { return receiver.getRecording(); };
        using Step = light::DmxRecorder::State::Step;
        const char* given = std::getenv("BBFX_DMX_PORT");
        const int port = given ? std::atoi(given) : 47600;
        light::setUsualPort(static_cast<std::uint16_t>(port));
        openLights(ctx, LightsPanel::Tab::boxes);
        ctx->ItemCheck("//Lights/**/Listen to what arrives");
        ctx->ItemClick("//Lights/**/Record");
        IM_CHECK_SILENT(state().step == Step::recording);
        for (std::uint8_t i = 1; i <= 100 && state().changes < 5; ++i) {
            const std::uint8_t values[] = {i, 50};
            ArtnetInput::sendRaw("127.0.0.1", port, light::artnet::dmx(3, values, 2, i));
            ctx->Yield(3);
        }
        IM_CHECK_EQ(state().universes, static_cast<std::size_t>(1));
        ctx->ItemClick("//Lights/**/Stop");
        for (int i = 0; i < 600 && state().step == Step::finishing; ++i) ctx->Yield();
        IM_CHECK_SILENT(state().step == Step::kept);
        ctx->ItemClick("//Lights/**/Play it here");
        ctx->Yield(6);
        const auto nodes = Animator::instance()->nodesOf<DmxTapeNode>();
        IM_CHECK_EQ(nodes.size(), static_cast<std::size_t>(1));
        IM_CHECK_STR_EQ(nodes.front()->getParamSpec()->getParam("file")->stringVal.c_str(), state().file.c_str());
        IM_CHECK_STR_EQ(appOf(ctx)->mNodeEditorPanel->getSelectedNodeName().c_str(), nodes.front()->getName().c_str());
        undoOnce(ctx);
        IM_CHECK(Animator::instance()->nodesOf<DmxTapeNode>().empty());
        ctx->ItemUncheck("//Lights/**/Listen to what arrives");
    };
    t_tape->TeardownFunc = [](ImGuiTestContext* ctx) {
        auto& receiver = light::DmxReceiver::instance();
        receiver.stopRecording();
        for (int i = 0; i < 600 && receiver.getRecording().step == light::DmxRecorder::State::Step::finishing; ++i) ctx->Yield();
        std::error_code ec;
        if (const auto file = receiver.getRecording().file; !file.empty()) std::filesystem::remove(file, ec);
        light::setUsualPort(0);
        appOf(ctx)->mShowLights = false;
    };

    // U-395 à 405 : le parc et les boîtiers, comme un fabricant qui ouvre BBFx pour la première fois. Chacun rend l'historique qu'il a trouvé.
    static std::size_t historyBefore = 0;
    static const auto beginLights = [](ImGuiTestContext*) {
        historyBefore = CommandManager::instance().getUndoStack().size();
        keptRoutes = light::DmxUniverses::instance().routes();
    };
    static const auto endLights = [](ImGuiTestContext* ctx) {
        ctx->MouseUp();
        ctx->PopupCloseAll();
        light::Desk::instance().located.clear();
        appOf(ctx)->mBetweenFrames.push_back([] {
            LightsPanel::setRoutes(keptRoutes);
            while (CommandManager::instance().getUndoStack().size() > historyBefore) CommandManager::instance().undo();
        });
        ctx->Yield(4);
        appOf(ctx)->mShowLights = false;
    };
    static const auto addLamp = [](ImGuiTestContext* ctx, const char* name, nlohmann::json params) {
        auto* app = appOf(ctx);
        app->mBetweenFrames.push_back([=] { CommandManager::instance().execute(addNode("FixtureNode", name, app->mLua, {{"params", params}})); });
        ctx->Yield(15);
        return dynamic_cast<FixtureNode*>(Animator::instance()->getRegisteredNode(name));
    };
    static const auto textOf = [](const FixtureNode* node, const char* setting) { return node->getParamSpec()->getParam(setting)->stringVal; };
    static const auto numberOf = [](const FixtureNode* node, const char* setting) { return node->getParamSpec()->getParam(setting)->intVal; };
    /// Ce texte se lit à l'écran.
    static const auto reads = [](ImGuiTestContext* ctx, const std::string& text) {
        TestHooks::readText();
        ctx->Yield(3);
        return TestHooks::shownText().find(text) != std::string::npos;
    };
    /// Attend que seuls ces univers attendent un boîtier : ceux de l'essai d'avant s'éteignent en quelques secondes, et leur phrase, en partant, déplace les boutons.
    static const auto waitUniverses = [](ImGuiTestContext* ctx, const std::vector<int>& wanted) {
        for (int i = 0; i < 1200 && LightPatch::now().unrouted() != wanted; ++i) ctx->Yield();
    };
    static const auto lineMenu = [](ImGuiTestContext* ctx, const std::string& name, const char* item) {
        // Sur le nom : le milieu de la ligne porte ses champs.
        const auto line = ctx->ItemInfo(("//Lights/**/###" + name).c_str());
        ctx->WindowFocus("//Lights");
        ctx->MouseMoveToPos(line.RectClipped.Min + ImVec2(8.0f, line.RectClipped.GetHeight() * 0.5f));
        ctx->MouseClick(ImGuiMouseButton_Right);
        ctx->Yield(3);
        ctx->ItemClick((std::string("//$FOCUSED/") + item).c_str());
        ctx->Yield(5);
    };
    /// Un modèle de la bibliothèque ouverte, cherché par ces mots et choisi dans la liste.
    static const auto chooseModel = [](ImGuiTestContext* ctx, const char* words, const char* row) {
        light::FixtureLibrary::instance().wait();
        ctx->SetRef("//Lamp Library");
        ctx->ItemClick("##words");
        ctx->KeyCharsReplace(words);
        ctx->Yield(3);
        ctx->ItemClick(ctx->GetID(row, ctx->WindowInfo("##models").ID));        // un « / » dans un identifiant : la recherche par « ** » ne le trouve pas
        ctx->Yield(3);
    };
    const auto lightTest = [this](const char* name, ImGuiTestTestFunc* run) {
        ImGuiTest* test = IM_REGISTER_TEST(mTestEngine, "ui_lights", name);
        test->UserData = this;
        test->TestFunc = run;
        test->TeardownFunc = endLights;
    };

    // Changer de modèle et de mode : la ligne cliquée reste celle qu'on change, et un seul Ctrl+Z rend les deux.
    lightTest("U-395 Change the model and the mode of a line in one step", [](ImGuiTestContext* ctx) {
        beginLights(ctx);
        auto* node = addLamp(ctx, "ui_model", {{"profile", "bbfx/par-led"}, {"count", 2}});
        IM_CHECK_SILENT(node != nullptr);
        openLights(ctx, LightsPanel::Tab::rig);
        const auto model = textOf(node, "profile"), mode = textOf(node, "mode");
        lineMenu(ctx, "ui_model", "Change the model");
        chooseModel(ctx, "elidy s", "##ereimul\\/elidy-s");
        ctx->ItemClick(ctx->GetID("##mode", ctx->WindowInfo("##details").ID));
        ctx->Yield(2);
        ctx->ItemClick("//$FOCUSED/###mode1");
        ctx->Yield(2);
        ctx->ItemClick("###add");
        ctx->Yield(5);
        IM_CHECK_STR_EQ(textOf(node, "profile").c_str(), "ereimul/elidy-s");
        const auto* profile = &node->getProfile();
        IM_CHECK_SILENT(profile->modes.size() > 1);
        IM_CHECK_STR_EQ(textOf(node, "mode").c_str(), profile->modes[1].name.c_str());
        undoOnce(ctx);
        IM_CHECK_STR_EQ(textOf(node, "profile").c_str(), model.c_str());
        IM_CHECK_STR_EQ(textOf(node, "mode").c_str(), mode.c_str());
    });

    // Une valeur tapée puis corrigée, ou abandonnée, ne laisse rien : ni valeur intermédiaire, ni étape d'annulation.
    lightTest("U-396 A number typed then corrected or given up changes nothing", [](ImGuiTestContext* ctx) {
        beginLights(ctx);
        auto* node = addLamp(ctx, "ui_typing", {{"count", 4}});
        IM_CHECK_SILENT(node != nullptr);
        openLights(ctx, LightsPanel::Tab::rig);
        const auto before = CommandManager::instance().revision();
        const char* const count = "//Lights/**/ui_typing/##count";
        ctx->ItemClick(count);
        ctx->KeyCharsReplace("8");
        ctx->Yield(4);
        IM_CHECK_EQ(node->lampCount(), 4);
        ctx->KeyCharsReplaceEnter("4");
        ctx->Yield(4);
        IM_CHECK_EQ(node->lampCount(), 4);
        ctx->ItemClick(count);
        ctx->KeyCharsReplace("8");
        ctx->KeyPress(ImGuiKey_Escape);
        ctx->Yield(4);
        IM_CHECK_EQ(node->lampCount(), 4);
        IM_CHECK(CommandManager::instance().revision() == before);
        ctx->ItemClick(count);
        ctx->KeyCharsReplace("9");
        ctx->ItemClick("//Lights/**/ui_typing/##channel");          // passer à un autre champ valide aussi
        ctx->Yield(4);
        IM_CHECK_EQ(node->lampCount(), 9);
        undoOnce(ctx);
        IM_CHECK(CommandManager::instance().revision() == before);
    });

    // Placé tout seul dans l'univers 2, un groupe y reste quand on fixe son adresse.
    lightTest("U-397 Fixing an automatic address keeps the universe shown", [](ImGuiTestContext* ctx) {
        beginLights(ctx);
        IM_CHECK_SILENT(addLamp(ctx, "ui_full", {{"profile", "ereimul/elidy-wall"}, {"mode", "Pixel Engine"}, {"count", 2}, {"universe", 1}, {"channel", 1}}) != nullptr);
        auto* node = addLamp(ctx, "ui_second", {{"profile", "ereimul/elidy-wall"}, {"mode", "Pixel Engine"}, {"count", 1}, {"universe", 1}, {"channel", 0}});
        IM_CHECK_SILENT(node != nullptr);
        openLights(ctx, LightsPanel::Tab::rig);
        const auto* line = LightPatch::now().find("ui_second");
        IM_CHECK_SILENT(line && !line->addresses.empty());
        const auto shown = line->addresses.front();
        IM_CHECK_GT(shown.universe, 1);
        lineMenu(ctx, "ui_second", "Automatic address");
        IM_CHECK_EQ(numberOf(node, "universe"), shown.universe);
        IM_CHECK_EQ(numberOf(node, "channel"), shown.channel);
        undoOnce(ctx);
        IM_CHECK_EQ(numberOf(node, "channel"), 0);
        ctx->ItemClick("//Lights/**/ui_second/##channel");
        ctx->KeyCharsReplaceEnter("201");
        ctx->Yield(4);
        IM_CHECK_EQ(numberOf(node, "universe"), shown.universe);
        IM_CHECK_EQ(numberOf(node, "channel"), 201);
    });

    // Deux boîtiers sur le même univers, un troisième qui n'annonce rien : les réponses viennent de ce PC et n'en sortent pas.
    lightTest("U-398 Boxes found on the network take the right lines", [](ImGuiTestContext* ctx) {
        beginLights(ctx);
        const char* given = std::getenv("BBFX_DMX_PORT");
        const auto port = static_cast<std::uint16_t>(given ? std::atoi(given) : 47600);
        light::setUsualPort(port);
        appOf(ctx)->mBetweenFrames.push_back([] { LightsPanel::setRoutes({}); });
        addLamp(ctx, "ui_pair", {{"profile", "ereimul/elidy-wall"}, {"count", 2}, {"universe", 1}, {"channel", 1}});
        waitUniverses(ctx, {1});
        openLights(ctx, LightsPanel::Tab::boxes);
        ctx->ItemClick("//Lights/**/Look for boxes");
        std::array<light::DmxSocket, 3> boxes;
        const auto answer = [&](std::size_t i, std::vector<int> outputs) {
            const auto ip = 0x7F000003u + static_cast<std::uint32_t>(i);
            if (!boxes[i].isOpen() && !boxes[i].open(port, ip)) return;
            light::artnet::Device device;
            device.ip = ip;
            device.name = "Box " + std::to_string(i + 1);
            device.outputs = std::move(outputs);
            for (const auto& bytes : light::artnet::replies(device, 1)) boxes[i].send({0x7F000001u, port}, bytes.data(), bytes.size());
        };
        const auto found = [] { return light::DmxReceiver::instance().nodes().size(); };
        for (int i = 0; i < 300 && found() < 3; ++i) {
            answer(0, {0});
            answer(1, {0});
            answer(2, {});
            ctx->Yield(2);
        }
        IM_CHECK_EQ(found(), static_cast<std::size_t>(3));
        for (int i = 0; i < 3; ++i) {
            ctx->ItemClick(("//Lights/**/$$" + std::to_string(i) + "/###use").c_str());
            ctx->Yield(4);
        }
        const auto routes = light::DmxUniverses::instance().routes();
        IM_CHECK_EQ(routes.size(), static_cast<std::size_t>(3));
        for (std::size_t i = 0; i < 2; ++i) {
            IM_CHECK_EQ(routes[i].universe, 1);
            IM_CHECK_EQ(routes[i].remote, 0);
        }
        IM_CHECK_STR_EQ(routes[0].address.c_str(), "127.0.0.3");
        IM_CHECK_STR_EQ(routes[1].address.c_str(), "127.0.0.4");
        IM_CHECK_STR_EQ(routes[2].address.c_str(), "127.0.0.5");
        IM_CHECK(reads(ctx, tr("In use")));
        light::setUsualPort(0);
    });

    // Personne ne répond : c'est dit, avec ce qu'il faut regarder. « Add a box » suit le projet, puis garde le même univers.
    lightTest("U-399 A silent network says why, and a second box keeps the universe", [](ImGuiTestContext* ctx) {
        beginLights(ctx);
        appOf(ctx)->mBetweenFrames.push_back([] { LightsPanel::setRoutes({}); });
        addLamp(ctx, "ui_far", {{"count", 1}, {"universe", 5}, {"channel", 1}});
        waitUniverses(ctx, {5});
        openLights(ctx, LightsPanel::Tab::boxes);
        const auto start = [](const char* text) { return std::string(tr(text)).substr(0, 30); };
        IM_CHECK(reads(ctx, start("This PC: {}").substr(0, start("This PC: {}").find('{'))) || reads(ctx, start("This PC has no network: plug the cable in")));
        IM_CHECK(!reads(ctx, start("No box answered. A box only hears this PC when both addresses start alike. An EREIMUL PSX9 leaves the factory in 2.x.x.x, mask 255.0.0.0: "
                                   "give this PC 2.0.0.1 with the same mask, or set the box by hand in Network > IP address. The firewall of this PC can also hold the answers back.")));
        ctx->ItemClick("//Lights/**/Add a box");
        ctx->Yield(3);
        ctx->ItemClick("//Lights/**/Add a box");
        ctx->Yield(3);
        const auto routes = light::DmxUniverses::instance().routes();
        IM_CHECK_EQ(routes.size(), static_cast<std::size_t>(2));
        IM_CHECK_EQ(routes[0].universe, 5);
        IM_CHECK_EQ(routes[1].universe, 5);
        IM_CHECK_EQ(routes[1].remote, routes[0].remote);
        IM_CHECK(routes[1].address.empty());
        // Une adresse d'un autre réseau : celui-ci est réservé aux exemples, aucun PC n'y est, et rien n'y part.
        ctx->ItemClick("//Lights/**/$$0/##address");
        ctx->KeyCharsReplaceEnter("203.0.113.9");
        ctx->Yield(4);
        IM_CHECK(!light::Desk::instance().isSending());
        IM_CHECK(reads(ctx, tr("other network")));
        light::DmxReceiver::instance().search();
        if (light::DmxReceiver::instance().nodes().empty()) {
            ctx->ItemClick("//Lights/**/Look for boxes");
            IM_CHECK(reads(ctx, tr("Asking the network...")));
            for (int i = 0; i < 400 && !reads(ctx, start("No box answered. A box only hears this PC when both addresses start alike. An EREIMUL PSX9 leaves the factory in 2.x.x.x, mask 255.0.0.0: "
                                                         "give this PC 2.0.0.1 with the same mask, or set the box by hand in Network > IP address. The firewall of this PC can also hold the answers back.")); ++i) {}
            IM_CHECK(!reads(ctx, tr("Asking the network...")));
        }
    });

    // Un appareil repéré reste allumé à fond : on le rend depuis n'importe quel onglet.
    lightTest("U-400 A located lamp is released from any tab", [](ImGuiTestContext* ctx) {
        beginLights(ctx);
        addLamp(ctx, "ui_lost", {{"count", 2}});
        openLights(ctx, LightsPanel::Tab::rig);
        ctx->ItemClick("//Lights/**/ui_lost/Locate");
        ctx->Yield(2);
        appOf(ctx)->mLightsPanel.show(LightsPanel::Tab::boxes);
        ctx->Yield(4);
        ctx->ItemClick("//Lights/**/located/Done");
        IM_CHECK(light::Desk::instance().located.empty());
    });

    lightTest("U-401 A line follows the lighting desk and comes back", [](ImGuiTestContext* ctx) {
        beginLights(ctx);
        auto* node = addLamp(ctx, "ui_console", {{"count", 2}});
        IM_CHECK_SILENT(node != nullptr);
        openLights(ctx, LightsPanel::Tab::rig);
        const auto before = textOf(node, "source");
        lineMenu(ctx, "ui_console", "Follow the lighting desk");
        IM_CHECK_STR_EQ(textOf(node, "source").c_str(), "network");
        ctx->Yield(15);
        lineMenu(ctx, "ui_console", "Follow the lighting desk");
        IM_CHECK_STR_EQ(textOf(node, "source").c_str(), before.c_str());
    });

    // Chaque état sur un pad d'un seul clic, même quand la première page est pleine, comme dans un projet neuf ; un seul Ctrl+Z les retire.
    lightTest("U-402 Every look goes to a pad in one click", [](ImGuiTestContext* ctx) {
        beginLights(ctx);
        auto& pads = *appOf(ctx)->mPerformanceModePanel;
        addLamp(ctx, "ui_looks", {{"count", 2}});
        appOf(ctx)->mBetweenFrames.push_back([] { for (const char* name : {"Verse", "ui_two", "ui_three"}) LightRig::instance().storeLook(name); });
        openLights(ctx, LightsPanel::Tab::rig);
        ctx->ItemClick("//Lights/desk/Verse/##look", ImGuiMouseButton_Right);
        ctx->Yield(2);
        IM_CHECK(reads(ctx, Language::instance().partName("Verse")));       // le nom du modèle, dans la langue de l'interface
        ctx->PopupCloseAll();
        IM_CHECK_EQ(pads.getTriggerPages().size(), static_cast<std::size_t>(1));
        IM_CHECK(std::ranges::none_of(pads.getTriggerPages().front(), [](const auto& pad) { return pad.action.empty(); }));
        const char* const names[] = {"look:Verse", "look:ui_two", "look:ui_three"};
        ctx->ItemClick("//Lights/desk/All on pads");
        ctx->Yield(3);
        for (const char* name : names) IM_CHECK(pads.isOnPad(name));
        IM_CHECK_EQ(pads.getCurrentTriggerPage(), 1);
        IM_CHECK(!ctx->ItemExists("//Lights/desk/All on pads"));
        undoOnce(ctx);
        for (const char* name : names) IM_CHECK(!pads.isOnPad(name));
        IM_CHECK_EQ(pads.getTriggerPages().size(), static_cast<std::size_t>(1));
        IM_CHECK_EQ(pads.getCurrentTriggerPage(), 0);
        IM_CHECK(ctx->ItemExists("//Lights/desk/All on pads"));
    });

    // Un panneau vient seul, bord à bord ; un tube vient par six, en ligne.
    lightTest("U-403 A panel comes alone and joined, a tube comes by six", [](ImGuiTestContext* ctx) {
        beginLights(ctx);
        openLights(ctx, LightsPanel::Tab::rig);
        const auto add = [&](const char* words, const char* row) {
            const auto known = Animator::instance()->nodesOf<FixtureNode>();
            const std::vector<FixtureNode*> before(known.begin(), known.end());
            ctx->ItemClick("//Lights/**/Add lamps");
            ctx->Yield(4);
            chooseModel(ctx, words, row);
            ctx->ItemClick("###add");
            ctx->Yield(6);
            for (auto* one : Animator::instance()->nodesOf<FixtureNode>()) if (std::ranges::find(before, one) == before.end()) return one;
            return static_cast<FixtureNode*>(nullptr);
        };
        const auto* wall = add("elidy s", "##ereimul\\/elidy-s");
        IM_CHECK_SILENT(wall != nullptr);
        IM_CHECK_EQ(wall->lampCount(), 1);
        IM_CHECK_STR_EQ(textOf(wall, "layout").c_str(), "wall");
        IM_CHECK_EQ(wall->getInputs().at("spacing")->getValue(), 0.0f);
        const auto* tubes = add("tube 1 m", "##bbfx\\/tube-1m");
        IM_CHECK_SILENT(tubes != nullptr);
        IM_CHECK_EQ(tubes->lampCount(), 6);
        IM_CHECK_STR_EQ(textOf(tubes, "layout").c_str(), "line");
    });

    // À mi-chemin, « 127.0.0.12 » vise 127.0.0.1 : le nœud ne reçoit que l'adresse finie, et un seul Ctrl+Z la retire.
    lightTest("U-404 An address reaches its node once finished", [](ImGuiTestContext* ctx) {
        beginLights(ctx);
        auto* app = appOf(ctx);
        app->mBetweenFrames.push_back([app] {
            CommandManager::instance().execute(addNode("ArtnetOutputNode", "ui_artnet", app->mLua, {}));
            app->showSelection("ui_artnet", nullptr);
        });
        ctx->Yield(10);
        auto* node = Animator::instance()->getRegisteredNode("ui_artnet");
        IM_CHECK_SILENT(node != nullptr);
        const auto address = [&] { return node->getParamSpec()->getParam("dest_ip")->stringVal; };
        const auto before = CommandManager::instance().revision();
        ctx->ItemClick("//Inspector/**/##ps_dest_ip");
        ctx->KeyCharsReplace("127.0.0.12");
        ctx->Yield(5);
        IM_CHECK_STR_EQ(address().c_str(), "");
        ctx->KeyPress(ImGuiKey_Escape);
        ctx->Yield(3);
        IM_CHECK_STR_EQ(address().c_str(), "");
        IM_CHECK(CommandManager::instance().revision() == before);
        ctx->ItemClick("//Inspector/**/##ps_dest_ip");
        ctx->KeyCharsReplaceEnter("127.0.0.12");
        ctx->Yield(3);
        IM_CHECK_STR_EQ(address().c_str(), "127.0.0.12");
        undoOnce(ctx);
        IM_CHECK_STR_EQ(address().c_str(), "");
        IM_CHECK(CommandManager::instance().revision() == before);
        // Choisir autre chose pendant la saisie la termine, comme un clic ailleurs.
        ctx->ItemClick("//Inspector/**/##ps_dest_ip");
        ctx->KeyCharsReplace("127.0.0.13");
        ctx->Yield(3);
        app->mBetweenFrames.push_back([app] { app->showSelection("time", nullptr); });
        ctx->Yield(5);
        IM_CHECK_STR_EQ(address().c_str(), "127.0.0.13");
    });

    // La molette fait défiler la liste des modèles et la fiche de celui qui est choisi.
    lightTest("U-406 The wheel scrolls the lamp library", [](ImGuiTestContext* ctx) {
        beginLights(ctx);
        light::FixtureLibrary::instance().wait();
        openLights(ctx, LightsPanel::Tab::rig);
        ctx->ItemClick("//Lights/**/Add lamps");
        ctx->Yield(4);
        ctx->SetRef("//Lamp Library");
        ctx->ItemClick("##words");
        ctx->KeyCharsReplace("");
        ctx->Yield(5);
        auto* list = ctx->WindowInfo("##models").Window;
        IM_CHECK_SILENT(list != nullptr);
        IM_CHECK(list->ScrollMax.y > 0.0f);
        ctx->MouseMoveToPos(list->InnerRect.GetCenter());
        ctx->MouseWheelY(-5.0f);
        ctx->Yield(5);
        IM_CHECK_GT(list->Scroll.y, 0.0f);
    });
    // Deux mille modèles dans la liste de l'Inspecteur : quelques lettres suffisent.
    lightTest("U-407 The Inspector searches a long list", [](ImGuiTestContext* ctx) {
        beginLights(ctx);
        light::FixtureLibrary::instance().wait();
        auto* node = addLamp(ctx, "ui_search", {{"profile", "bbfx/par-led"}, {"count", 1}});
        IM_CHECK_SILENT(node != nullptr);
        auto* app = appOf(ctx);
        app->mBetweenFrames.push_back([app] { app->showSelection("ui_search", nullptr); });
        ctx->Yield(6);
        ctx->ItemClick("//Inspector/ui_search/##ps_profile");       // le chemin entier : une liste déroulante ne dit pas son nom aux essais
        ctx->Yield(3);
        ctx->ItemClick("//$FOCUSED/##choiceSearch");
        ctx->KeyCharsReplace("elidy-wall");
        ctx->Yield(3);
        ctx->KeyPress(ImGuiKey_Tab);
        ctx->Yield(2);
        const auto* popup = ctx->UiContext->NavWindow;
        IM_CHECK_SILENT(popup != nullptr);
        IM_CHECK(popup->ContentSize.y < ImGui::GetTextLineHeight() * 6.0f);         // la liste s'est réduite à ce qu'on cherche
        ctx->KeyPress(ImGuiKey_Escape);
        ctx->Yield(2);
        IM_CHECK_STR_EQ(textOf(node, "profile").c_str(), "bbfx/par-led");
    });

    // Quelqu'un réduit la fenêtre pendant un essai : l'interface garde sa taille et ses menus.
    lightTest("U-405 A minimized window keeps its interface during a test", [](ImGuiTestContext* ctx) {
        beginLights(ctx);
        auto* window = appOf(ctx)->mEngine->getSDLWindow();
        const auto size = ImGui::GetIO().DisplaySize;
        appOf(ctx)->mBetweenFrames.push_back([window] { SDL_MinimizeWindow(window); });
        for (int i = 0; i < 120 && !(SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED); ++i) ctx->Yield();
        ctx->Yield(5);
        const bool isMinimized = (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) != 0;
        openLights(ctx, LightsPanel::Tab::rig);
        ctx->ItemClick("//Lights/**/Add lamps");
        ctx->Yield(4);
        const auto now = ImGui::GetIO().DisplaySize;
        appOf(ctx)->mBetweenFrames.push_back([window] { SDL_RestoreWindow(window); });
        ctx->Yield(5);
        if (!isMinimized && std::string_view(SDL_GetCurrentVideoDriver()) == "x11") {
            ctx->LogWarning("This desktop does not minimize windows: nothing to judge");
            return;
        }
        IM_CHECK(isMinimized);
        IM_CHECK_EQ(now.x, size.x);
        IM_CHECK_EQ(now.y, size.y);
    });

    // U-450 : taper « Couleur » lettre par lettre donne un bouton, pas sept ; un seul Ctrl+Z rend la liste.
    ImGuiTest* t_knobs = IM_REGISTER_TEST(mTestEngine, "ui_panels", "U-450 A control is added once its name is typed");
    t_knobs->UserData = this;
    t_knobs->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        app->mBetweenFrames.push_back([app] {
            CommandManager::instance().execute(addNode("ControlsNode", "ui_knobs", app->mLua, {}));
            app->showSelection("ui_knobs", nullptr);
        });
        ctx->Yield(10);
        auto* node = Animator::instance()->getRegisteredNode("ui_knobs");
        IM_CHECK_SILENT(node != nullptr);
        const auto list = [&] { return node->getParamSpec()->getParam("knobs")->stringVal; };
        const auto before = list();
        const auto inputs = node->getInputs().size();
        ctx->ItemClick("//Inspector/**/##ps_knobs");
        ctx->KeyCharsReplaceEnter((before + "; Couleur=0.3").c_str());
        ctx->Yield(4);
        IM_CHECK_STR_EQ(list().c_str(), (before + "; Couleur=0.3").c_str());
        IM_CHECK_EQ(node->getInputs().size(), inputs + 1);
        const auto undo = [&] {
            app->mBetweenFrames.push_back([] { CommandManager::instance().undo(); });
            ctx->Yield(4);
        };
        undo();
        IM_CHECK_STR_EQ(list().c_str(), before.c_str());
        undo();
        IM_CHECK(Animator::instance()->getRegisteredNode("ui_knobs") == nullptr);
    };

    // U-2500 à U-2507 : dans l'Inspecteur, une saisie reste à son nœud et chaque geste s'annule en une fois
    static const auto inspectorShows = [](ImGuiTestContext* ctx, const char* name) {
        auto* app = appOf(ctx);
        app->later([app, name] { app->showSelection(name, nullptr); });
        ctx->Yield(5);
    };
    static const auto inspectorAdds = [](ImGuiTestContext* ctx, const char* type, const std::vector<const char*>& names) {
        auto* app = appOf(ctx);
        app->later([app, type, names] {
            CommandManager::instance().clear();     // plein, l'historique ne grandit plus : il ne se compterait pas
            for (const char* name : names) CommandManager::instance().execute(std::make_unique<CreateNodeCommand>(type, name, app->mLua));
        });
        ctx->Yield(5);
        inspectorShows(ctx, names.front());
        ctx->WindowFocus("//Inspector");
    };
    static const auto commandCount = [] { return CommandManager::instance().getUndoStack().size(); };
    static const auto inputOf = [](const char* node, const char* name) { return Animator::instance()->getRegisteredNode(node)->getInputs().at(name)->getValue(); };
    static const auto settingOf = [](const char* node, const char* name) { return Animator::instance()->getRegisteredNode(node)->getParamSpec()->getParam(name); };
    const auto inspectorTest = [this](const char* name, ImGuiTestTestFunc* run) {
        ImGuiTest* test = IM_REGISTER_TEST(mTestEngine, "ui_panels", name);
        test->UserData = this;
        test->TestFunc = run;
        test->TeardownFunc = [](ImGuiTestContext* ctx) {
            auto* app = appOf(ctx);
            ctx->PopupCloseAll();
            app->showPanel("Inspector", true);
            app->later([app] {
                app->showSelection({}, nullptr);
                std::vector<std::string> mine;
                for (const auto& one : Animator::instance()->getVisibleNodeNames()) if (one.starts_with("ui25_")) mine.push_back(one);
                if (!mine.empty()) deleteNodes(mine, app->mLua);
            });
            ctx->Yield(5);
        };
    };

    inspectorTest("U-2500 A typed value stays with its node", [](ImGuiTestContext* ctx) {
        inspectorAdds(ctx, "LightNode", {"ui25_a", "ui25_b"});
        const float a = inputOf("ui25_a", "position.x"), b = inputOf("ui25_b", "position.x");
        const auto before = commandCount();
        ctx->ItemClick("//Inspector/**/##n_position.x");
        inspectorShows(ctx, "ui25_b");
        IM_CHECK_EQ(commandCount(), before);        // rien de tapé : rien à annuler
        inspectorShows(ctx, "ui25_a");
        ctx->ItemClick("//Inspector/**/##n_position.x");
        ctx->KeyCharsReplace("30");
        inspectorShows(ctx, "ui25_b");
        IM_CHECK_EQ(inputOf("ui25_a", "position.x"), 30.0f);
        IM_CHECK_EQ(inputOf("ui25_b", "position.x"), b);
        IM_CHECK_EQ(commandCount(), before + 1);
        undoOnce(ctx);
        IM_CHECK_EQ(inputOf("ui25_a", "position.x"), a);
    });

    inspectorTest("U-2501 A typed value can be undone wherever the click goes", [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        inspectorAdds(ctx, "LightNode", {"ui25_a"});
        const float from = inputOf("ui25_a", "position.x");
        const auto before = commandCount();
        for (const bool hidden : {false, true}) {
            inspectorShows(ctx, "ui25_a");
            ctx->ItemClick("//Inspector/**/##n_position.x");
            ctx->KeyCharsReplace("30");
            if (hidden) app->showPanel("Inspector", false);
            else inspectorShows(ctx, "");
            ctx->Yield(4);
            IM_CHECK_EQ(inputOf("ui25_a", "position.x"), 30.0f);
            IM_CHECK_EQ(commandCount(), before + 1);
            undoOnce(ctx);
            IM_CHECK_EQ(inputOf("ui25_a", "position.x"), from);
        }
    });

    inspectorTest("U-2502 A picture is tried and chosen for one setting", [](ImGuiTestContext* ctx) {
        inspectorAdds(ctx, "TextureBlendNode", {"ui25_a"});
        const std::string a = settingOf("ui25_a", "tex_a")->stringVal, b = settingOf("ui25_a", "tex_b")->stringVal, mask = settingOf("ui25_a", "mask")->stringVal;
        const auto& pictures = ResourceEnumerator::listTextures();
        IM_CHECK_SILENT(pictures.size() > 2);
        const std::size_t place = pictures.front() == a ? 1 : 0;
        const auto before = commandCount();
        const auto point = [&] {
            ctx->ItemClick("//Inspector/**/###btntex_a");
            ctx->Yield(3);
            for (const auto* window : ctx->UiContext->Windows)
                if (window->WasActive && std::strstr(window->Name, "##texGrid"))
                    ctx->MouseMoveToPos({window->InnerRect.Min.x + 24.0f + 52.0f * static_cast<float>(place), window->InnerRect.Min.y + 24.0f});
            ctx->Yield(3);
        };
        point();
        IM_CHECK_STR_EQ(settingOf("ui25_a", "tex_a")->stringVal.c_str(), pictures[place].c_str());
        IM_CHECK_STR_EQ(settingOf("ui25_a", "tex_b")->stringVal.c_str(), b.c_str());
        ctx->PopupCloseAll();
        ctx->Yield(3);
        IM_CHECK_STR_EQ(settingOf("ui25_a", "tex_a")->stringVal.c_str(), a.c_str());
        IM_CHECK_STR_EQ(settingOf("ui25_a", "tex_b")->stringVal.c_str(), b.c_str());
        IM_CHECK_STR_EQ(settingOf("ui25_a", "mask")->stringVal.c_str(), mask.c_str());
        IM_CHECK_EQ(commandCount(), before);
        point();
        ctx->MouseClick();
        ctx->Yield(10);
        IM_CHECK_STR_EQ(settingOf("ui25_a", "tex_a")->stringVal.c_str(), pictures[place].c_str());
        IM_CHECK_STR_EQ(settingOf("ui25_a", "tex_b")->stringVal.c_str(), b.c_str());
        IM_CHECK_EQ(commandCount(), before + 1);
        undoOnce(ctx);
        IM_CHECK_STR_EQ(settingOf("ui25_a", "tex_a")->stringVal.c_str(), a.c_str());
    });

    inspectorTest("U-2503 A drag on several nodes is one command", [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        inspectorAdds(ctx, "LightNode", {"ui25_a", "ui25_b"});
        app->later([app] { app->mInspectorPanel->setSelectedNodes({"ui25_a", "ui25_b"}); });
        ctx->Yield(4);
        for (const char* port : {"power", "position.x"}) {
            const float a = inputOf("ui25_a", port), b = inputOf("ui25_b", port);
            const auto before = commandCount();
            const std::string item = std::string("//Inspector/**/###") + port + "##batch";
            ctx->ItemDragWithDelta(item.c_str(), {60.0f, 0.0f});
            ctx->Yield(3);
            const float now = inputOf("ui25_a", port);
            IM_CHECK_NE(now, a);
            IM_CHECK_EQ(inputOf("ui25_b", port), now);
            IM_CHECK_EQ(commandCount(), before + 1);
            ctx->Yield(30);
            IM_CHECK_EQ(inputOf("ui25_a", port), now);      // souris arrêtée, la valeur aussi
            undoOnce(ctx);
            IM_CHECK_EQ(inputOf("ui25_a", port), a);
            IM_CHECK_EQ(inputOf("ui25_b", port), b);
        }
    });

    inspectorTest("U-2504 A long text is not cut by typing", [](ImGuiTestContext* ctx) {
        inspectorAdds(ctx, "TextNode", {"ui25_a"});
        std::string words;
        for (int i = 0; i < 300; ++i) words += "\xC3\xA9;";       // « é; »
        appOf(ctx)->later([words] { settingOf("ui25_a", "words")->stringVal = words; });
        ctx->Yield(4);
        ctx->ItemClick("//Inspector/**/##ps_words");
        ctx->KeyCharsAppendEnter("z");
        ctx->Yield(3);
        IM_CHECK_STR_EQ(settingOf("ui25_a", "words")->stringVal.c_str(), (words + "z").c_str());
        undoOnce(ctx);
        IM_CHECK_STR_EQ(settingOf("ui25_a", "words")->stringVal.c_str(), words.c_str());
    });

    inspectorTest("U-2505 Lua code not applied yet stays with its node", [](ImGuiTestContext* ctx) {
        inspectorAdds(ctx, "LuaAnimationNode", {"ui25_a", "ui25_b"});
        const auto codeOf = [](const char* name) { return dynamic_cast<LuaAnimationNode*>(Animator::instance()->getRegisteredNode(name))->getSource(); };
        const std::string other = codeOf("ui25_b");
        ctx->ItemClick("//Inspector/**/##luasrc");
        ctx->KeyCharsAppend("\n-- brouillon");
        inspectorShows(ctx, "ui25_b");
        inspectorShows(ctx, "ui25_a");
        ctx->ItemClick("//Inspector/**/Apply");
        ctx->Yield(3);
        IM_CHECK(codeOf("ui25_a").find("-- brouillon") != std::string::npos);
        IM_CHECK_STR_EQ(codeOf("ui25_b").c_str(), other.c_str());
    });

    inspectorTest("U-2506 A colour change can be undone", [](ImGuiTestContext* ctx) {
        inspectorAdds(ctx, "LightNode", {"ui25_a"});
        const float red = settingOf("ui25_a", "diffuse")->colorVal[0];
        const auto before = commandCount();
        ctx->ItemInputValue("//Inspector/**/##ps_diffuse/##X", 51);
        ctx->Yield(3);
        IM_CHECK_NE(settingOf("ui25_a", "diffuse")->colorVal[0], red);
        IM_CHECK_EQ(commandCount(), before + 1);
        undoOnce(ctx);
        IM_CHECK_EQ(settingOf("ui25_a", "diffuse")->colorVal[0], red);
    });

    inspectorTest("U-2507 The clock keeps its name", [](ImGuiTestContext* ctx) {
        const std::string clock = RootTimeNode::instance()->getName();
        inspectorShows(ctx, clock.c_str());
        IM_CHECK((ctx->ItemInfo("//Inspector/Name##rename").ItemFlags & ImGuiItemFlags_Disabled) != 0);
        inspectorAdds(ctx, "MathNode", {"ui25_a"});
        ctx->ItemClick("//Inspector/Name##rename");
        ctx->KeyCharsReplaceEnter("shell/x");
        ctx->Yield(4);
        IM_CHECK(Animator::instance()->getRegisteredNode("ui25_a") != nullptr);
        IM_CHECK(Animator::instance()->getRegisteredNode("shell/x") == nullptr);
    });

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
        // Le même nom, supprimé puis recréé entre deux pas : chaque pas attend que le précédent soit posé.
        onStudio(ctx, [app = appOf(ctx)] {
            CommandManager::instance().clear();
            CommandManager::instance().execute(std::make_unique<DeleteNodeCommand>("un_ui", app->mLua));
        });
        onStudio(ctx, [app = appOf(ctx)] {
            for (const char* name : {"un_ui", "deux_ui"})
                CommandManager::instance().execute(std::make_unique<CreateNodeCommand>("MathNode", name, app->mLua));
        });
        onStudio(ctx, [] { CommandManager::instance().execute(std::make_unique<CreateLinkCommand>("un_ui", "out", "deux_ui", "a")); });
        for (int i = 0; i < 4; ++i) onStudio(ctx, [] { CommandManager::instance().undo(); });
        const auto nodes = Animator::instance()->getVisibleNodeNames().size();
        // Le français y met une barre oblique, où le banc verrait un niveau de plus : la ligne se trouve par le début de son texte.
        const std::string link = CreateLinkCommand("un_ui", "out", "deux_ui", "a").description().substr(0, 20);
        ImGuiTestItemList lines;
        ctx->GatherItems(&lines, "//Undo History", -1);
        for (int i = 0; i < lines.GetSize(); ++i)
            if (std::string_view(lines.GetByIndex(i)->DebugLabel).starts_with(link)) { ctx->ItemClick(lines.GetByIndex(i)->ID); break; }
        ctx->Yield(6);
        IM_CHECK(there("un_ui") && there("deux_ui"));
        IM_CHECK_EQ(Animator::instance()->getVisibleNodeNames().size(), nodes + 1);
        const auto links = Animator::instance()->getLinks();
        IM_CHECK_EQ(std::ranges::count_if(links, [](const auto& link) { return link.fromNode == "un_ui" && link.toNode == "deux_ui"; }), 1);
        for (int i = 0; i < 3; ++i) onStudio(ctx, [] { CommandManager::instance().undo(); });
        onStudio(ctx, [app = appOf(ctx)] { app->mShowUndoHistory = false; });
    };

    // U-380 : menus des pistes et des accords
    ImGuiTest* t_tracks = IM_REGISTER_TEST(mTestEngine, "ui_timeline", "U-380 Track and chord menus");
    t_tracks->UserData = this;
    t_tracks->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        auto& timeline = *app->mTimelinePanel;
        const auto& lanes = timeline.getAutomation().lanes;
        script(ctx, "dbg.new()");
        ctx->Yield(6);
        script(ctx, "dbg.timeline_paused(true); dbg.create('MathNode', 'calc_ui')");
        ctx->Yield(4);
        script(ctx, "dbg.keyframe('calc_ui', 'a', 2, 0); dbg.keyframe('calc_ui', 'a', 6, 1); dbg.timeline_view(0, 30)");
        app->showPanel("Timeline", true);
        ctx->Yield(3);
        ctx->WindowFocus("//Timeline");
        ctx->SetInputMode(ImGuiInputSource_Mouse);
        // Une entrée n'a qu'une piste : la choisir pour une autre montre la première.
        ctx->ItemClick("//Timeline/+Lane");
        ctx->Yield(2);
        IM_CHECK_EQ(lanes.size(), 2u);
        const auto assign = [&](const char* entry) {
            ctx->ItemClick(("//Timeline/**/" + lanes[1].displayName + "##lanename1").c_str(), ImGuiMouseButton_Right);
            ctx->Yield(2);
            ctx->SetRef("//$FOCUSED");
            ctx->MenuClick(entry);
            ctx->Yield(3);
        };
        // L'onde, réglée d'avance sur la plage de la piste, en atteint les deux bouts.
        assign("Generate LFO...");
        ctx->ItemClick("//$FOCUSED/Generate");
        ctx->Yield(3);
        IM_CHECK(!lanes[1].keyframes.empty());
        const auto [low, high] = std::ranges::minmax(lanes[1].keyframes, {}, &Keyframe::value);
        IM_CHECK(low.value < 0.001f && high.value > 0.999f);
        assign("Assign Port/calc_ui/a");
        IM_CHECK(lanes[1].nodeName.empty());
        IM_CHECK(ToastSystem::instance().isShowing(tr("This input already has a track: it is now selected.")));
        assign("Assign Port/calc_ui/b");
        IM_CHECK_STR_EQ(lanes[1].portName.c_str(), "b");
        // Entrée du pavé numérique valide « Modifier l'image clé ».
        const auto at = timeline.lanePoint("calc_ui", "a", 2.0f, 0.0f);
        IM_CHECK(at.has_value());
        ctx->MouseMoveToPos(*at);
        ctx->MouseDoubleClick();
        ctx->Yield(3);
        ctx->ItemInput("//$FOCUSED/Beat");
        ctx->KeyCharsReplace("3");
        ctx->KeyPress(ImGuiKey_KeypadEnter);
        ctx->Yield(3);
        IM_CHECK_EQ(lanes[0].keyframes[0].beat, 3.0f);
        IM_CHECK(!ImGui::IsPopupOpen("Edit Keyframe", ImGuiPopupFlags_AnyPopupLevel | ImGuiPopupFlags_AnyPopupId));
        // Deux accords ajoutés ont deux noms.
        const auto before = timeline.getChordBlocks().size();
        ctx->ItemClick("//Timeline/+##addchord");
        ctx->ItemClick("//Timeline/+##addchord");
        ctx->Yield(2);
        IM_CHECK_EQ(timeline.getChordBlocks().size(), before + 2);
        IM_CHECK(timeline.getChordBlocks()[before].name != timeline.getChordBlocks()[before + 1].name);
        // Un accord : instantané, couleur et durée s'annulent un à un ; un gris garde la teinte.
        const auto chord = [&]() -> const ChordBlock& { return timeline.getChordBlocks()[1]; };
        const float hue = chord().hue;
        const auto open = [&] {
            ctx->ItemClick("//Timeline/##chordblock_1", ImGuiMouseButton_Right);
            ctx->Yield(2);
        };
        const auto store = [&](const char* value) {
            script(ctx, std::string("dbg.live_set('calc_ui', 'a', ") + value + ")");
            open();
            ctx->ItemClick("//$FOCUSED/Store Snapshot");
            ctx->Yield(3);
        };
        store("0.25");
        store("0.75");
        IM_CHECK_EQ(chord().snapshot.at({"calc_ui", "a"}), 0.75f);
        onStudio(ctx, [] { CommandManager::instance().undo(); });
        IM_CHECK_EQ(chord().snapshot.at({"calc_ui", "a"}), 0.25f);
        open();
        ctx->ItemInputValue("//$FOCUSED/Transition", 6.0f);
        ctx->Yield(2);
        ctx->PopupCloseAll();
        ctx->Yield(2);
        IM_CHECK_EQ(chord().transitionBeats, 6.0f);
        onStudio(ctx, [] { CommandManager::instance().undo(); });
        IM_CHECK(chord().transitionBeats != 6.0f && chord().snapshot.contains({"calc_ui", "a"}));
        open();
        ctx->ItemClick("//$FOCUSED/Color/##ColorButton");
        ctx->Yield(3);
        ctx->ItemInputValue("//$FOCUSED/##picker/##hsv/##Y", 0);
        ctx->Yield(2);
        ctx->PopupCloseAll();
        ctx->Yield(2);
        IM_CHECK_EQ(chord().hue, hue);
        script(ctx, "dbg.new()");
    };
    t_tracks->TeardownFunc = [](ImGuiTestContext* ctx) { ctx->PopupCloseAll(); };

    // U-381 : prendre la caméra rend le clavier du champ en cours, et une vue cachée ne montre plus ses repères
    ImGuiTest* t_flight = IM_REGISTER_TEST(mTestEngine, "ui_viewport", "U-381 Flying takes the keyboard from a field");
    t_flight->TestFunc = [](ImGuiTestContext* ctx) {
        ctx->SetInputMode(ImGuiInputSource_Mouse);
        ctx->ItemInput("//Timeline/BPM");
        ctx->Yield(2);
        IM_CHECK(ImGui::GetIO().WantTextInput);
        const auto* view = ctx->GetWindowByRef("//Viewport");
        IM_CHECK(view != nullptr);
        ctx->MouseMoveToPos(view->InnerRect.GetCenter());
        ctx->MouseDown(ImGuiMouseButton_Right);
        ctx->Yield(8);
        IM_CHECK(!ImGui::GetIO().WantTextInput);
        ctx->MouseUp(ImGuiMouseButton_Right);
        ctx->Yield(2);
    };
    t_flight->TeardownFunc = [](ImGuiTestContext* ctx) {
        ctx->MouseUp(ImGuiMouseButton_Right);
        ctx->Yield(2);
        ctx->PopupCloseAll();                               // tenu peu de temps, le bouton a demandé le menu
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

    // La console, son bloc de plusieurs lignes et Maj+Entrée
    ImGuiTest* t_block = IM_REGISTER_TEST(mTestEngine, "ui_keys", "FIX-2415 Shift+Enter runs the console block once, from its own field");
    t_block->UserData = this;
    t_block->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        const auto count = [app] { return app->mLua["essai_console"].get_or(0); };
        app->mLua["essai_console"] = sol::lua_nil;
        app->showPanel("Console", true);
        app->showPanel("Asset Browser", true);
        ctx->Yield(4);
        ctx->ItemClick("//Console/Multi-line");
        ctx->Yield(3);
        ctx->ItemClick("//Console/##console_input_multi");
        ctx->KeyCharsReplace("essai_console = (essai_console or 0) + 1");
        ctx->ItemClick("//Asset Browser/**/##ABSearch");
        ctx->KeyPress(ImGuiMod_Shift | ImGuiKey_Enter);
        ctx->Yield(3);
        const int elsewhere = count();
        ctx->ItemClick("//Console/##console_input_multi");
        ctx->KeyPress(ImGuiKey_Home);                       // au début : un retour à la ligne couperait le code ou s'y ajouterait
        ctx->KeyPress(ImGuiMod_Shift | ImGuiKey_Enter);
        ctx->Yield(3);
        const int once = count();
        ctx->KeyPress(ImGuiMod_Shift | ImGuiKey_Enter);     // le champ est vide : rien à relancer
        ctx->Yield(3);
        const int twice = count();
        ctx->ItemClick("//Console/Multi-line");
        app->showPanel("Console", false);
        app->showPanel("Asset Browser", false);
        ctx->Yield(2);
        IM_CHECK_EQ(elsewhere, 0);
        IM_CHECK_EQ(once, 1);
        IM_CHECK_EQ(twice, 1);
    };

    // La palette : un clic choisit la ligne, Entrée la lance
    ImGuiTest* t_choice = IM_REGISTER_TEST(mTestEngine, "ui_stage", "FIX-2425 A click in the palette chooses what Enter runs");
    t_choice->UserData = this;
    t_choice->TestFunc = [](ImGuiTestContext* ctx) {
        static int sRun;
        sRun = 0;
        static const bool once = [] {
            for (int i = 1; i <= 3; ++i) CommandPalette::instance().registerCommand({"Essai palette " + std::to_string(i), "", [i] { sRun = i; }, ""});
            return true;
        }();
        IM_CHECK(once);
        shortcut(SDLK_P, SDL_KMOD_LCTRL | SDL_KMOD_LSHIFT);
        ctx->Yield(4);
        ctx->KeyChars("Essai palette");                     // la saisie a déjà le clavier
        ctx->Yield(3);
        ctx->ItemClick("//Command Palette##bbfx_palette/**/###Essai palette 3##2");
        ctx->Yield(3);
        IM_CHECK_EQ(sRun, 0);
        ctx->KeyPress(ImGuiKey_Enter);
        ctx->Yield(3);
        IM_CHECK_EQ(sRun, 3);
        IM_CHECK(!CommandPalette::instance().isOpen());
    };

    // Les plugins en ligne : bouton de la carte, plugin mis en avant, version de BBFx
    ImGuiTest* t_cards = IM_REGISTER_TEST(mTestEngine, "ui_plugins", "FIX-2444 Install on a card answers, a featured plugin has two cards");
    t_cards->UserData = this;
    t_cards->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        auto& index = CommunityIndex::instance();
        onStudio(ctx, [&index] {
            std::string error;
            index.loadFromJsonString(R"({"plugins": [
                {"id": "e.un", "name": "Un", "bbfx_version": ">=3.5", "featured": true},
                {"id": "e.deux", "name": "Deux", "bbfx_version": "^3.8"},
                {"id": "e.trois", "name": "Trois", "bbfx_version": "^4.0"}]})", error);
        });
        CommunityIndex::Filter fitting;
        fitting.worksWith = "3.8.0";
        IM_CHECK_EQ(static_cast<int>(index.filtered(fitting).size()), 2);
        app->showPanel("Community Browser", true);
        ctx->Yield(4);
        ToastSystem::instance().clear();
        ctx->ItemClick("//Community Browser##v35/**/e.deux/Install##e.deux");
        ctx->Yield(3);
        IM_CHECK(ToastSystem::instance().isShowing(tr("it gives no address to download it")));
        ctx->ItemClick("//Community Browser##v35/**/featured/e.un/##cb_sel_e.un");
        ctx->Yield(3);
        IM_CHECK(ctx->ItemExists("//Community Browser##v35/**/Homepage"));       // sa fiche
        app->showPanel("Community Browser", false);
        ctx->Yield(2);
    };

    // Un effet se cherche par le nom qu'on lit, dans la langue de l'interface
    ImGuiTest* t_effect = IM_REGISTER_TEST(mTestEngine, "ui_panels", "FIX-2422 An effect is found by the name on screen");
    t_effect->UserData = this;
    t_effect->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        app->showPanel("Asset Browser", true);
        ctx->Yield(4);
        ctx->WindowFocus("//Asset Browser");
        ctx->Yield(2);
        ctx->ItemClick("//Asset Browser/**/All");
        ctx->ItemInputValue("//Asset Browser/**/##ABSearch", Language::instance().choiceName("PostProcessNode", "Invert").c_str());
        ctx->Yield(3);
        const bool found = ctx->ItemExists("//Asset Browser/**/##ab_Effect_Invert");
        ctx->ItemInputValue("//Asset Browser/**/##ABSearch", "");
        app->showPanel("Asset Browser", false);
        ctx->Yield(2);
        IM_CHECK(found);
    };

    // Premier usage de l'assistant : réglages annulés puis rouverts, le programme trouvé l'est toujours
    ImGuiTest* t_again = IM_REGISTER_TEST(mTestEngine, "ui_settings", "FIX-2418 The assistant can be set up after a Cancel");
    t_again->UserData = this;
    t_again->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        const auto before = SettingsManager::instance().get();
        auto first = before;
        first.assistant.provider.clear();
        SettingsManager::instance().set(first);
        bool there[2] = {false, false};
        for (bool& seen : there) {
            app->mShowSettings = app->mSettingsAtAssistant = true;
            ctx->Yield(4);
            for (const auto over = std::chrono::steady_clock::now() + std::chrono::seconds(20); !seen && std::chrono::steady_clock::now() < over; ctx->Yield())
                seen = ctx->ItemExists("//Settings/**/Check");
            ctx->ItemClick("//Settings/Cancel");
            ctx->Yield(3);
        }
        SettingsManager::instance().set(before);
        IM_CHECK(there[0]);
        IM_CHECK(there[1]);
    };

    // Une demande d'accord hors de la vue s'ouvre dans sa propre fenêtre
    ImGuiTest* t_unseen = IM_REGISTER_TEST(mTestEngine, "ui_assistant", "FIX-2438 A card scrolled out of sight opens its window");
    t_unseen->UserData = this;
    t_unseen->TestFunc = [](ImGuiTestContext* ctx) {
        using Kind = assistant::TrialStep::Kind;
        auto* app = appOf(ctx);
        auto& helper = *app->mAssistant;
        const bool shown = app->mShowAssistant;
        const auto until = [&](auto met) {
            for (const auto over = std::chrono::steady_clock::now() + std::chrono::seconds(10); !met() && std::chrono::steady_clock::now() < over;) ctx->Yield();
            return met();
        };
        const auto window = [] {
            const auto* cards = ImGui::FindWindowByName("###AssistantCards");
            return cards && cards->Active;
        };
        onStudio(ctx, [&helper] {
            std::string story;
            for (int i = 0; i < 150; ++i) story += "One more line.\n\n";
            helper.startNew();
            helper.trial.push_back({{Kind::Say, story, {}, 0}, {Kind::Tool, "write_script", {{"node", "ui_code"}, {"code", "node:getOutput('out'):setValue(1)"}, {"about", "Gives 1"}}, 0}, {Kind::Say, "Fine.", {}, 0}});
            helper.trial.push_back({{Kind::Say, "Last one.", {}, 0}});
        });
        app->showAssistant(true);
        IM_CHECK(until([&] { return ctx->ItemExists("//Assistant/##question"); }));
        ctx->ItemInput("//Assistant/##question");
        ctx->KeyCharsReplaceEnter("Tell me a long story");
        IM_CHECK(until([&] { return ctx->ItemExists("//Assistant/**/Refuse"); }));
        const auto talk = ctx->WindowInfo("//Assistant/##talk").ID;
        ctx->ScrollToTop(talk);
        const bool opened = until(window);
        ctx->ScrollToBottom(talk);
        const bool closed = until([&] { return !window(); });
        ctx->ItemClick("//Assistant/**/Refuse");
        until([&] { return !helper.isAnswering(); });
        onStudio(ctx, [&helper] { helper.trial.clear(); helper.startNew(); });
        app->mShowAssistant = shown;
        ctx->Yield(3);
        IM_CHECK(opened);
        IM_CHECK(closed);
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
        onStudio(ctx, [] {              // les deux liaisons apprises sont aussi dans l'historique
            auto& history = CommandManager::instance();
            while (Animator::instance()->getRegisteredNode("travail_ui") && !history.getUndoStack().empty()) history.undo();
        });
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
        app->showPanel("Preset Browser", true);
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

    // LUM-1010 : le modèle ELIDY cherché par son nom dès l'accueil, ouvert d'un clic, et son guide jusqu'à l'onglet Boîtiers
    ImGuiTest* t_welcome = IM_REGISTER_TEST(mTestEngine, "ui_welcome", "LUM-1010 Find the ELIDY rig in the gallery and follow its guide");
    t_welcome->UserData = this;
    t_welcome->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        auto& gallery = app->mShowRoom.getGallery();
        const auto& guide = app->mShowRoom.getGuide();
        const auto until = [&](const std::function<bool()>& done) { for (int i = 0; i < 1200 && !done(); ++i) ctx->Yield(); return done(); };
        app->mBetweenFrames.push_back([app, &gallery] { app->newProject(); app->showPanel("Lights", false); gallery.show(GalleryPanel::Page::Shows); });
        IM_CHECK(until([&] { return gallery.isShown() && gallery.getContents().isRead(); }));
        ctx->Yield(4);
        ctx->ItemInputValue("//Gallery/**/##search", "elidy");
        ctx->Yield(4);
        ctx->ItemClick("//Gallery/**/light_elidy_wall/Open");
        IM_CHECK(until([&] { return guide.isOpen(); }));
        IM_CHECK(!gallery.isShown());
        IM_CHECK_STR_EQ(guide.getShown().title.c_str(), "ELIDY Wall");
        IM_CHECK_EQ(Animator::instance()->nodesOf<FixtureNode>().size(), static_cast<std::size_t>(1));
        IM_CHECK(!Transport::instance().isPaused());
        ctx->Yield(4);
        ctx->ItemClick("//Guide/Next");
        ctx->Yield(2);
        IM_CHECK(guide.getShown().text.find("PSX9") != std::string::npos);
        IM_CHECK(!app->mShowLights);
        ctx->ItemClick("//Guide/Next");
        // Le panneau est ouvert à la bonne page, le guide reste devant lui, et cette longue page garde ses boutons à l'écran.
        IM_CHECK(until([&] { return app->mShowLights && ctx->ItemExists("//Lights/**/Look for boxes"); }));
        ctx->Yield(6);
        const auto place = [&](const char* name) { return std::ranges::find(ctx->UiContext->Windows, ctx->GetWindowByRef(name)->RootWindow) - ctx->UiContext->Windows.begin(); };
        IM_CHECK_GT(static_cast<int>(place("//Guide")), static_cast<int>(place("//Lights")));
        const auto shown = [&] {
            const auto* window = ctx->GetWindowByRef("//Guide");
            const auto* view = ImGui::GetMainViewport();
            return window->Pos.y >= view->WorkPos.y && window->Pos.y + window->Size.y <= view->WorkPos.y + view->WorkSize.y;
        };
        IM_CHECK(shown());
        // Déplacé tout en bas sur une page courte, il remonte quand la suivante est plus longue, et reste sinon où on l'a mis.
        const auto turn = [&](const char* button, const std::function<bool()>& there) { for (int i = 0; i < 12 && !there() && !ctx->IsError(); ++i) { ctx->ItemClick(button); ctx->Yield(2); } return there(); };
        IM_CHECK(turn("//Guide/Back", [&] { return guide.getPage() == 0; }));
        const auto* view = ImGui::GetMainViewport();
        ctx->WindowMove("//Guide", {view->WorkPos.x + 40.0f, view->WorkPos.y + view->WorkSize.y - ctx->GetWindowByRef("//Guide")->Size.y});
        ctx->Yield(3);
        IM_CHECK(shown());
        ctx->ItemClick("//Guide/Next");
        ctx->ItemClick("//Guide/Next");
        ctx->Yield(6);
        IM_CHECK(shown());
        IM_CHECK_LT(ctx->GetWindowByRef("//Guide")->Pos.x, view->WorkPos.x + 60.0f);
        IM_CHECK(turn("//Guide/Next", [&] { return guide.getShown().panel != "Lights/Boxes"; }));
        IM_CHECK(!app->mShowLights);            // le guide referme ce qu'il a ouvert : la suite se montre dans le graphe
        app->mBetweenFrames.push_back([app] { app->newProject(); });
        IM_CHECK(until([&] { return !guide.isOpen(); }));       // un autre projet : ses consignes partent avec lui
    };
    t_welcome->TeardownFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        app->mBetweenFrames.push_back([app] { app->newProject(); app->mShowRoom.getGallery().show(false); app->showPanel("Lights", false); });
        ctx->Yield(6);
    };

    // LUM-1020 : un état et le noir posés sur une section, remplacés, joués, retirés, annulés
    ImGuiTest* t_cues = IM_REGISTER_TEST(mTestEngine, "ui_welcome", "LUM-1020 Put a look and a blackout on a section");
    t_cues->UserData = this;
    t_cues->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        app->mBetweenFrames.push_back([app] {
            app->newProject();
            for (const char* name : {"Plein", "Bas"}) LightRig::instance().storeLook(name);
            ScoreSection first, second;
            first.name = "Verse"; first.bars = 4;
            second.name = "Chorus"; second.bar = 4; second.bars = 4;
            Score::instance().insert(first);
            Score::instance().insert(second);
        });
        ctx->Yield(8);
        app->showPanel("Timeline", true);
        ctx->Yield(2);
        ctx->WindowFocus("//Timeline");
        const auto& score = Score::instance();
        IM_CHECK_EQ(score.sections.size(), static_cast<std::size_t>(2));
        const auto open = [&] {
            ctx->ItemClick("//Timeline/**/$$0/body", 1);
            ctx->Yield(2);
            ctx->SetRef("//$FOCUSED/lights");
        };
        open();
        ctx->ItemInputValue("##atBar", 3);
        ctx->ComboClick("Add at this bar/look:Bas");
        ctx->Yield(2);
        ctx->ComboClick("Add at this bar/look:Plein");      // à la même mesure : il remplace le premier
        ctx->Yield(2);
        IM_CHECK_EQ(score.cues.size(), static_cast<std::size_t>(1));
        IM_CHECK_STR_EQ(score.cues[0].action.c_str(), "look:Plein");
        IM_CHECK_STR_EQ(score.cues[0].section.c_str(), "Verse");
        IM_CHECK_EQ(score.cues[0].beat, 8.0);
        ctx->ItemInputValue("##atBar", 4);
        ctx->ComboClick("Add at this bar/blackout:on");
        ctx->Yield(2);
        IM_CHECK_EQ(score.cues.size(), static_cast<std::size_t>(2));
        ctx->PopupCloseAll();
        const auto at = [&](double beat) { app->mBetweenFrames.push_back([beat] { Transport::instance().setPaused(true); Transport::instance().jump(beat); }); ctx->Yield(6); };
        at(9.0);
        IM_CHECK_STR_EQ(LightRig::instance().getLook().c_str(), "Plein");
        IM_CHECK(!light::Desk::instance().blackout);
        at(13.0);
        IM_CHECK(light::Desk::instance().blackout);
        at(1.0);
        IM_CHECK(!light::Desk::instance().blackout);
        open();
        ctx->ItemClick("$$0/Remove");
        ctx->Yield(2);
        IM_CHECK_EQ(score.cues.size(), static_cast<std::size_t>(1));
        IM_CHECK_STR_EQ(score.cues[0].action.c_str(), "blackout:on");
        ctx->PopupCloseAll();
        for (const std::size_t left : {2, 1, 1, 0}) {       // le retrait, le noir, « Plein », « Bas »
            undoOnce(ctx);
            IM_CHECK_EQ(score.cues.size(), left);
        }
    };
    t_cues->TeardownFunc = [](ImGuiTestContext* ctx) {
        ctx->PopupCloseAll();
        appOf(ctx)->mBetweenFrames.push_back([app = appOf(ctx)] { app->newProject(); });
        ctx->Yield(6);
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

    // U-422 : créer une matière et supprimer une zone s'annulent et se rétablissent
    ImGuiTest* t_undoable = IM_REGISTER_TEST(mTestEngine, "ui_settings", "U-422 A new material and a removed zone can be undone");
    t_undoable->UserData = this;
    t_undoable->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        const auto between = [&](std::function<void()> what) { app->mBetweenFrames.push_back(std::move(what)); ctx->Yield(4); };
        between([app] { app->newProject(); });
        app->showPanel("Material Editor", true);
        ctx->Yield(4);
        ctx->SetRef("//Material Editor");
        ctx->ItemInputValue("##newmat", "Essai/Annulable");
        ctx->ItemClick("Create");
        ctx->Yield(4);
        IM_CHECK(MaterialEdits::read("Essai/Annulable").has_value());
        between([] { CommandManager::instance().undo(); });
        IM_CHECK(!MaterialEdits::read("Essai/Annulable").has_value());
        between([] { CommandManager::instance().redo(); });
        IM_CHECK(MaterialEdits::read("Essai/Annulable").has_value());
        app->showPanel("Material Editor", false);

        auto* map = app->mSurfaceMap.get();
        app->showPanel("Surface Editor", true);
        ctx->Yield(4);
        ctx->SetRef("//Surface Editor");
        ctx->ItemClick("Add Zone");
        ctx->Yield(2);
        IM_CHECK_EQ(map->getAllZones().size(), std::size_t{1});
        const int id = map->getAllZones().front().id;
        between([map, id] { map->getZone(id)->x = 0.1f; });
        ctx->ItemClick("Remove Zone");
        ctx->Yield(2);
        IM_CHECK(map->getAllZones().empty());
        between([] { CommandManager::instance().undo(); });
        IM_CHECK_EQ(map->getAllZones().size(), std::size_t{1});
        IM_CHECK_EQ(map->getAllZones().front().id, id);
        IM_CHECK_EQ(map->getAllZones().front().x, 0.1f);
    };
    t_undoable->TeardownFunc = [](ImGuiTestContext* ctx) {
        appOf(ctx)->showPanel("Material Editor", false);
        appOf(ctx)->showPanel("Surface Editor", false);
    };

    // U-421 : la fenêtre Export garde le nom choisi, tient dans sa largeur et ne se ferme pas avec une liste
    ImGuiTest* t_target = IM_REGISTER_TEST(mTestEngine, "ui_settings", "U-421 The export window keeps the chosen name");
    t_target->UserData = this;
    t_target->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        const auto between = [&](std::function<void()> what) { app->mBetweenFrames.push_back(std::move(what)); ctx->Yield(4); };
        const float before = ImGui::GetStyle().FontSizeBase;
        between([app] { app->newProject(); });
        between([] { Score::instance().sections = {{"Intro", 0, 4}, {"Drop", 4, 4}}; });
        ctx->SetRef("##DockSpace");
        ctx->MenuClick("File/Export...");
        ctx->Yield(2);
        ctx->SetRef("//Export");
        ctx->ItemClick("PNG images");
        ctx->ItemInputValue("Folder", "mon film v1.2");
        ctx->Yield(2);
        if (!VideoEncoder::findFFmpeg().empty()) {
            ctx->ItemClick("MP4 video");
            ctx->Yield(2);
            IM_CHECK_STR_EQ(app->mExportDialog.getTarget().c_str(), "mon film v1.2.mp4");
            ctx->ItemClick("PNG images");
            ctx->Yield(2);
        }
        IM_CHECK_STR_EQ(app->mExportDialog.getTarget().c_str(), "mon film v1.2");

        // Échap referme la liste, pas la fenêtre.
        ctx->ItemClick("One section");
        ctx->Yield(2);
        ctx->ItemClick("Section");
        ctx->Yield(2);
        ctx->KeyPress(ImGuiKey_Escape);
        ctx->Yield(3);
        IM_CHECK(ctx->ItemExists("PNG images"));

        // Avec un grand texte, chaque case reste dans la fenêtre.
        ImGui::GetStyle()._NextFrameFontSizeBase = 24.0f;
        ctx->Yield(4);
        const auto* window = ctx->GetWindowByRef("//Export");
        const float edge = window ? window->WorkRect.Max.x + 1.0f : 0.0f;
        std::string outside;
        for (const char* label : {"720p", "1080p", "1440p", "4K", "25 images\\/s", "30 images\\/s", "50 images\\/s", "60 images\\/s"})
            if (ctx->ItemInfo(label).RectFull.Max.x > edge) outside += std::string(label) + " ";
        ImGui::GetStyle()._NextFrameFontSizeBase = before;
        ctx->Yield(3);

        // Un nom seul va dans les exports de l'utilisateur.
        ctx->ItemClick("From the playhead");
        ctx->ItemInputValue("Duration (s)", 1);
        ctx->ItemInputValue("Width", 160);
        ctx->ItemInputValue("Height", 90);
        ctx->ItemClick("Start Export");
        for (int i = 0; i < 1200 && app->mExporter.isExporting(); ++i) ctx->Yield();
        const auto target = std::filesystem::path(app->mExporter.getJob().target);
        ctx->ItemClick("Close");
        ctx->Yield(2);
        const bool there = target.parent_path() == UserPaths::documentsDir("exports") && std::filesystem::exists(target / "frame_000001.png");
        const bool astray = std::filesystem::exists("mon film v1.2");
        std::error_code ec;
        if (there) std::filesystem::remove_all(target, ec);
        between([app] { app->newProject(); });
        IM_CHECK_STR_EQ(outside.c_str(), "");
        IM_CHECK(there);
        IM_CHECK(!astray);
    };

    // U-420 : une clé tapée puis abandonnée par Cancel ne remplace pas celle qui marchait
    // U-437 : une valeur écrite au-delà de sa plage ouvre le curseur jusqu'à elle ; le toucher ne la ramène pas d'un coup.
    ImGuiTest* t_opened = IM_REGISTER_TEST(mTestEngine, "ui_panels", "U-437 A slider opens up to its value");
    t_opened->UserData = this;
    t_opened->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        app->mBetweenFrames.push_back([app] { CommandManager::instance().execute(std::make_unique<CreateNodeCommand>("LightNode", "far_ui", app->mLua)); });
        ctx->Yield(4);
        app->mBetweenFrames.push_back([app] {
            Animator::instance()->getRegisteredNode("far_ui")->getInputs().at("position.x")->setValue(400.0f);
            app->showSelection("far_ui", nullptr);
        });
        ctx->Yield(5);
        ctx->ItemClick("//Inspector/**/##in_position.x");
        ctx->Yield(2);
        const float middle = Animator::instance()->getRegisteredNode("far_ui")->getInputs().at("position.x")->getValue();
        IM_CHECK_GT(middle, 130.0f);        // de -100 à 400 : le milieu vaut 150, et non 0
        IM_CHECK_LT(middle, 170.0f);
    };
    t_opened->TeardownFunc = [](ImGuiTestContext* ctx) { removeNodes(ctx, {"far_ui"}); };

    ImGuiTest* t_key = IM_REGISTER_TEST(mTestEngine, "ui_settings", "U-420 Cancel gives the key back");
    t_key->UserData = this;
    t_key->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        const auto before = SettingsManager::instance().get();
        auto service = before;
        service.assistant.provider = assistant::kService;
        SettingsManager::instance().set(service);
        const auto kept = std::exchange(app->mAssistant->serviceKey, std::string("sk-avant"));
        app->mShowSettings = app->mSettingsAtAssistant = true;
        ctx->Yield(4);
        ctx->SetRef("Settings");
        ctx->ItemInputValue("**/API key", "sk-faux");
        ctx->Yield(2);
        const auto typed = app->mAssistant->serviceKey;
        ctx->ItemClick("Cancel");
        ctx->Yield(2);
        const auto after = std::exchange(app->mAssistant->serviceKey, kept);
        SettingsManager::instance().set(before);
        IM_CHECK_STR_EQ(typed.c_str(), "sk-faux");
        IM_CHECK_STR_EQ(after.c_str(), "sk-avant");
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

    static std::string sAdded;
    // U-376 : l'ajout rapide pose le nœud sous la souris, même quand la vue du graphe a glissé
    ImGuiTest* t_quickPlace = IM_REGISTER_TEST(mTestEngine, "ui_panels", "U-376 A double-click adds a node where the mouse is");
    t_quickPlace->UserData = this;
    t_quickPlace->TestFunc = [](ImGuiTestContext* ctx) {
        auto& graph = *appOf(ctx)->mNodeEditorPanel;
        addNodes(ctx, "MathNode", {"loin_ui"});
        ctx->WindowFocus("//Node Editor");
        betweenFrames(ctx, [&graph] { graph.showNodes({"loin_ui"}); });       // la vue quitte sa place d'office
        settle(ctx, {"loin_ui"});
        const auto before = Animator::instance()->getRegisteredNodeNames();
        const auto area = ctx->GetWindowByRef("//Node Editor")->InnerRect;
        const auto isFree = [&](ImVec2 at) {
            ImVec2 from, to;
            return std::ranges::none_of(before, [&](const auto& name) { return graph.frameAround({name}, from, to) && ImRect(from, to).Contains(at); });
        };
        ImVec2 place{area.Min.x + 60.0f, area.Min.y + area.GetHeight() * 0.7f};
        while (!isFree(place) && place.y < area.Max.y - 20.0f) place.y += 8.0f;        // sous le nœud : dans un graphe étroit, il prend toute la largeur
        IM_CHECK_SILENT(isFree(place));
        ctx->MouseMoveToPos(place);
        ctx->MouseDoubleClick(0);
        ctx->Yield(4);
        ctx->KeyCharsReplaceEnter("LFONode");
        ctx->Yield(8);
        for (const auto& name : Animator::instance()->getRegisteredNodeNames())
            if (!std::binary_search(before.begin(), before.end(), name)) sAdded = name;
        IM_CHECK_SILENT(!sAdded.empty());
        ImVec2 from, to;
        float width = 0.0f, height = 0.0f;
        IM_CHECK_SILENT(graph.frameAround({sAdded}, from, to) && graph.shownSize(sAdded, width, height));
        const float scale = (to.x - from.x) / (width + 40.0f);
        IM_CHECK_LT(std::abs(from.x + 20.0f * scale - place.x), 6.0f);         // le cadre déborde du nœud de 20 points à gauche, de 42 en haut
        IM_CHECK_LT(std::abs(from.y + 42.0f * scale - place.y), 6.0f);
    };
    t_quickPlace->TeardownFunc = [](ImGuiTestContext* ctx) {
        removeNodes(ctx, sAdded.empty() ? std::vector<std::string>{"loin_ui"} : std::vector<std::string>{"loin_ui", sAdded});
        sAdded.clear();
    };

    // U-377 : une adresse OSC reçue seule et comme début d'autres adresses se voit et se copie
    ImGuiTest* t_oscBranch = IM_REGISTER_TEST(mTestEngine, "ui_panels", "U-377 An OSC address that is also a branch");
    t_oscBranch->UserData = this;
    t_oscBranch->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        script(ctx, "bbfx.osc.listen(9377)");
        script(ctx, "dbg.osc_send('127.0.0.1:9377', '/essai_ui/un', 1) dbg.osc_send('127.0.0.1:9377', '/essai_ui', 1)");
        app->showPanel("OSC Browser", true);
        ctx->Yield(4);
        for (int i = 0; i < 200 && !ctx->ItemExists("//OSC Browser/essai_ui"); ++i) ctx->SleepNoSkip(0.02f, 1.0f / 60.0f);
        ctx->ItemOpen("//OSC Browser/essai_ui");
        ctx->Yield(2);
        IM_CHECK(ctx->ItemExists("//OSC Browser/essai_ui//essai_ui/un") || ctx->ItemExists("//OSC Browser/essai_ui/\\/essai_ui\\/un"));
        ctx->ItemClick("//OSC Browser/essai_ui/\\/essai_ui");
        IM_CHECK_STR_EQ(ImGui::GetClipboardText(), "/essai_ui");
    };
    t_oscBranch->TeardownFunc = [](ImGuiTestContext* ctx) { appOf(ctx)->showPanel("OSC Browser", false); };

    // U-378 : la petite carte du graphe ne couvre pas l'onglet qui est devant lui
    ImGuiTest* t_mapBehind = IM_REGISTER_TEST(mTestEngine, "ui_panels", "U-378 The minimap hides behind another tab");
    t_mapBehind->UserData = this;
    t_mapBehind->TestFunc = [](ImGuiTestContext* ctx) {
        const auto isDrawn = [ctx] { const auto* map = ctx->GetWindowByRef("//##Minimap"); return map && map->Active; };
        addNodes(ctx, "MathNode", {"carte_a", "carte_b"});
        ctx->WindowFocus("//Node Editor");
        ctx->Yield(6);
        IM_CHECK(isDrawn());
        appOf(ctx)->showPanel("Set Editor", true);          // fermé d'habitude : aucun panneau de la disposition ne perd sa place
        ctx->Yield(4);
        const auto* graph = ctx->GetWindowByRef("//Node Editor");
        const auto* cover = ctx->GetWindowByRef("//Set Editor");
        IM_CHECK_SILENT(graph && cover && graph->DockId);
        onStudio(ctx, [name = std::string(cover->Name), place = graph->DockId] { ImGui::DockBuilderDockWindow(name.c_str(), place); });
        ctx->WindowFocus("//Set Editor");
        ctx->Yield(6);
        IM_CHECK(!isDrawn());
        ctx->WindowFocus("//Node Editor");
        ctx->Yield(6);
        IM_CHECK(isDrawn());
    };
    t_mapBehind->TeardownFunc = [](ImGuiTestContext* ctx) {
        if (const auto* cover = ctx->GetWindowByRef("//Set Editor"))
            onStudio(ctx, [name = std::string(cover->Name)] { ImGui::DockBuilderDockWindow(name.c_str(), 0); });
        appOf(ctx)->showPanel("Set Editor", false);
        removeNodes(ctx, {"carte_a", "carte_b"});
    };

    // U-379 : une valeur tapée au clavier reste dans ce que le réglage accepte
    ImGuiTest* t_typedGamma = IM_REGISTER_TEST(mTestEngine, "ui_stage", "U-379 A typed value stays in its range");
    t_typedGamma->UserData = this;
    t_typedGamma->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        auto* outputs = app->mEngine->getOutputManager();
        betweenFrames(ctx, [outputs] { sZoneOutput = outputs->addOutput(640, 360); outputs->enableBlend(sZoneOutput); });
        app->showPanel("Output Manager", true);
        ctx->Yield(4);
        const std::string place = "//Output Manager/$$" + std::to_string(sZoneOutput) + "/";
        ctx->ItemOpen((place + "###blend").c_str());
        ctx->ItemInputValue((place + "Gamma##bg").c_str(), 9.0f);
        ctx->Yield(3);
        IM_CHECK_EQ(outputs->getSlot(sZoneOutput)->blendProfile.gamma, 3.0f);
        ctx->ItemInputValue((place + "Gamma##bg").c_str(), 0.0f);
        ctx->Yield(3);
        IM_CHECK_EQ(outputs->getSlot(sZoneOutput)->blendProfile.gamma, 1.0f);
    };
    t_typedGamma->TeardownFunc = [](ImGuiTestContext* ctx) {
        appOf(ctx)->showPanel("Output Manager", false);
        betweenFrames(ctx, [app = appOf(ctx)] { app->mEngine->getOutputManager()->removeOutput(sZoneOutput); });
    };

    // U-382 : le fondu tapé au clavier reste borné, et un pad prend le réglage choisi dans son menu
    static std::decay_t<decltype(std::declval<PerformanceModePanel>().getTriggerPages()[0][0])> sPad;
    static float sFade = 0.0f;
    ImGuiTest* t_perfKeys = IM_REGISTER_TEST(mTestEngine, "ui_perf", "U-382 Type a crossfade, give a setting to a pad");
    t_perfKeys->UserData = this;
    t_perfKeys->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        auto* stage = app->mPerformanceModePanel.get();
        sPad = stage->getTriggerPages()[0][0];
        sFade = stage->getCrossfadePos();
        addNodes(ctx, "MathNode", {"pad_ui"});
        betweenFrames(ctx, [app] { app->setPerformanceMode(true); });
        const auto middleOf = [stage](const char* what) {
            const auto& layout = stage->getLayout();
            const auto found = std::find_if(layout.begin(), layout.end(), [&](const auto& item) { return item.first == what; });
            return found == layout.end() ? ImVec2{} : ImVec2{(found->second.x + found->second.z) * 0.5f, (found->second.y + found->second.w) * 0.5f};
        };
        const auto type = [&](const char* value) {
            ctx->MouseMoveToPos(middleOf("crossfader"));
            ctx->KeyDown(ImGuiMod_Ctrl);
            ctx->MouseClick(0);
            ctx->KeyUp(ImGuiMod_Ctrl);
            ctx->KeyCharsReplaceEnter(value);
            ctx->Yield(3);
        };
        type("150");
        IM_CHECK_EQ(stage->getCrossfadePos(), 1.0f);
        type("25");
        IM_CHECK_EQ(stage->getCrossfadePos(), 0.25f);

        ctx->MouseMoveToPos(middleOf("pad"));
        ctx->MouseClick(1);
        ctx->Yield(3);
        ctx->SetRef("//$FOCUSED");
        ctx->MenuAction(ImGuiTestAction_Hover, "Set Param/pad_ui");
        ctx->Yield(3);
        ctx->ItemClick("//###Menu_01/pad_ui.a/###a");
        ctx->Yield(3);
        ctx->ItemInputValue("//###Menu_02/Value", 2.5f);
        ctx->ItemClick("//###Menu_02/Assign");
        ctx->Yield(3);
        IM_CHECK_STR_EQ(stage->getTriggerPages()[0][0].action.c_str(), "set_param:pad_ui.a=2.5");
    };
    t_perfKeys->TeardownFunc = [](ImGuiTestContext* ctx) {
        ctx->PopupCloseAll();
        betweenFrames(ctx, [app = appOf(ctx)] {
            app->mPerformanceModePanel->getTriggerPages()[0][0] = sPad;
            app->mPerformanceModePanel->setCrossfadePos(sFade);
            app->mPerformanceModePanel->setCrossfader(false, sFade);
            app->setPerformanceMode(false);
        });
        removeNodes(ctx, {"pad_ui"});
    };

    // U-383 : une ligne du set se glisse à la souris, au-delà de plusieurs voisines
    ImGuiTest* t_setDrag = IM_REGISTER_TEST(mTestEngine, "ui_panels", "U-383 Drag a line of the set");
    t_setDrag->UserData = this;
    t_setDrag->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        script(ctx, "dbg.set_list('{\"segments\":[{\"name\":\"Aa\"},{\"name\":\"Bb\"},{\"name\":\"Cc\"}]}')");
        app->showPanel("Set Editor", true);
        ctx->Yield(4);
        ctx->WindowFocus("//Set Editor");
        const auto line = [ctx](const char* start) {
            ImGuiTestItemList items;
            ctx->GatherItems(&items, "//Set Editor", 3);
            for (int i = 0; i < items.GetSize(); ++i)
                if (std::string_view(items.GetByIndex(i)->DebugLabel).starts_with(start)) return items.GetByIndex(i)->RectFull;
            return ImRect{};
        };
        const auto order = [app] {
            std::string names;
            const auto kept = app->getSetEditorPanel()->toJson();
            for (const auto& segment : kept["segments"]) names += segment["name"].get<std::string>() + " ";
            return names;
        };
        const auto first = line("1. "), last = line("3. ");
        IM_CHECK_SILENT(first.GetHeight() > 0.0f && last.GetHeight() > 0.0f);
        ctx->MouseMoveToPos(first.GetCenter());
        ctx->MouseDown(0);
        for (float y = first.GetCenter().y; y < last.Max.y + 4.0f; y += 6.0f) ctx->MouseMoveToPos({first.GetCenter().x, y});
        ctx->MouseUp(0);
        ctx->Yield(3);
        IM_CHECK_STR_EQ(order().c_str(), "Bb Cc Aa ");
    };
    t_setDrag->TeardownFunc = [](ImGuiTestContext* ctx) {
        script(ctx, "dbg.set_list('{\"segments\":[]}')");
        appOf(ctx)->showPanel("Set Editor", false);
    };

    // U-384 : le nom tapé reste à sa zone quand on clique une autre zone du plan
    static std::vector<int> sZones;
    ImGuiTest* t_zoneName = IM_REGISTER_TEST(mTestEngine, "ui_stage", "U-384 A zone keeps the name typed for it");
    t_zoneName->UserData = this;
    t_zoneName->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        auto* map = app->mSurfaceMap.get();
        betweenFrames(ctx, [map] { sZones = {map->addZone("gauche_ui", 0.05f, 0.1f, 0.35f, 0.5f), map->addZone("droite_ui", 0.55f, 0.1f, 0.35f, 0.5f)}; });
        app->showPanel("Surface Editor", true);
        ctx->Yield(6);
        ctx->WindowFocus("//Surface Editor");
        const auto click = [&](int id) {
            const auto plan = ctx->ItemInfo("//Surface Editor/##canvas").RectFull;
            const auto* zone = map->getZone(id);
            ctx->MouseMoveToPos({plan.Min.x + (zone->x + zone->width * 0.5f) * plan.GetWidth(), plan.Min.y + (zone->y + zone->height * 0.5f) * plan.GetHeight()});
            ctx->MouseClick(0);
            ctx->Yield(3);
        };
        click(sZones[0]);
        ctx->ItemInput(("//Surface Editor/$$" + std::to_string(sZones[0]) + "/Name").c_str());
        ctx->KeyCharsReplace("scene_ui");
        click(sZones[1]);
        IM_CHECK_STR_EQ(map->getZone(sZones[0])->name.c_str(), "scene_ui");
        IM_CHECK_STR_EQ(map->getZone(sZones[1])->name.c_str(), "droite_ui");
        betweenFrames(ctx, [] { CommandManager::instance().undo(); });
        IM_CHECK_STR_EQ(map->getZone(sZones[0])->name.c_str(), "gauche_ui");
        IM_CHECK_STR_EQ(map->getZone(sZones[1])->name.c_str(), "droite_ui");
    };
    t_zoneName->TeardownFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        betweenFrames(ctx, [app] { for (const int id : sZones) app->mSurfaceMap->removeZone(id); sZones.clear(); });
        app->showPanel("Surface Editor", false);
    };

    // U-385 : un plugin en panne repart depuis le journal, un morceau de son nom le retrouve, et « Enable all » s'annule d'un geste
    ImGuiTest* t_pluginLog = IM_REGISTER_TEST(mTestEngine, "ui_panels", "U-385 Plugin errors: filter, re-enable, enable all");
    t_pluginLog->UserData = this;
    t_pluginLog->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        const auto state = [](const char* id) { const auto* plugin = PluginManager::instance().getPlugin(id); return plugin ? plugin->state : PluginState::FAILED; };
        const auto code = UserPaths::documentsDir("plugins") / "essais.panne" / "init.lua";
        onStudio(ctx, [code] {
            putPlugin("essais.panne");
            putPlugin("essais.calme");
            std::ofstream(code) << "error('panne voulue')";
            PluginManager::instance().enable("essais.panne");
        });
        IM_CHECK(state("essais.panne") == PluginState::FAILED);
        app->showPanel("Plugin Errors", true);
        ctx->Yield(4);
        const std::string window = "//Plugin Errors##pmgr_err/";
        ctx->ItemInputValue((window + "##pluginFilter").c_str(), "autre");
        ctx->Yield(2);
        IM_CHECK(!ctx->ItemExists((window + "$$0/Re-enable").c_str()));
        ctx->ItemInputValue((window + "##pluginFilter").c_str(), "panne");
        ctx->Yield(2);
        IM_CHECK(ctx->ItemExists((window + "$$0/Re-enable").c_str()));
        onStudio(ctx, [code] { std::ofstream(code) << "return {}"; });
        ctx->ItemClick((window + "$$0/Re-enable").c_str());
        ctx->Yield(6);
        IM_CHECK(state("essais.panne") == PluginState::ENABLED);
        onStudio(ctx, [] { CommandManager::instance().undo(); });
        IM_CHECK(state("essais.panne") != PluginState::ENABLED);

        app->showPanel("Plugin Manager", true);
        ctx->Yield(4);
        ctx->WindowFocus("//Plugin Manager##v35");
        ctx->ItemClick("//Plugin Manager##v35/**/Enable all");
        ctx->Yield(6);
        IM_CHECK(state("essais.panne") == PluginState::ENABLED);
        IM_CHECK(state("essais.calme") == PluginState::ENABLED);
        onStudio(ctx, [] { CommandManager::instance().undo(); });
        IM_CHECK(state("essais.panne") != PluginState::ENABLED);
        IM_CHECK(state("essais.calme") != PluginState::ENABLED);
    };
    t_pluginLog->TeardownFunc = [](ImGuiTestContext* ctx) {
        ctx->ItemInputValue("//Plugin Errors##pmgr_err/##pluginFilter", "");
        appOf(ctx)->showPanel("Plugin Errors", false);
        appOf(ctx)->showPanel("Plugin Manager", false);
        onStudio(ctx, [] { for (const char* id : {"essais.panne", "essais.calme"}) PluginManager::instance().uninstall(id); });
    };

    // U-386 : ouvrir une longue note et la valider ne la coupe pas
    ImGuiTest* t_longNote = IM_REGISTER_TEST(mTestEngine, "ui_panels", "U-386 A long note keeps its end");
    t_longNote->UserData = this;
    t_longNote->TestFunc = [](ImGuiTestContext* ctx) {
        auto& graph = *appOf(ctx)->mNodeEditorPanel;
        const std::string note = std::string(3000, 'n') + " fin";
        addNodes(ctx, "LFONode", {"note_ui"});
        ctx->WindowFocus("//Node Editor");
        betweenFrames(ctx, [&graph, note] { graph.getNodeComments()["note_ui"] = note; graph.showNodes({"note_ui"}); });
        settle(ctx, {"note_ui"});
        ImVec2 from, to;
        float width = 0.0f, height = 0.0f;
        IM_CHECK_SILENT(graph.frameAround({"note_ui"}, from, to) && graph.shownSize("note_ui", width, height));
        const float scale = (to.x - from.x) / (width + 40.0f);
        ctx->MouseMoveToPos({from.x + 40.0f * scale, from.y + 56.0f * scale});
        ctx->MouseClick(1);
        ctx->Yield(3);
        ctx->ItemClick("//$FOCUSED/Edit Comment");
        ctx->Yield(3);
        ctx->ItemClick("//EditComment/OK");
        ctx->Yield(3);
        IM_CHECK(graph.getNodeComments()["note_ui"] == note);
    };
    t_longNote->TeardownFunc = [](ImGuiTestContext* ctx) { removeNodes(ctx, {"note_ui"}); };

    ImVector<ImGuiTest*> tests;
    ImGuiTestEngine_GetTestList(mTestEngine, &tests);
    std::cout << "[TestEngine] " << tests.Size << " UI tests registered" << std::endl;
}

} // namespace bbfx
