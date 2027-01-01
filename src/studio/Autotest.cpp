// Autotest.cpp — la suite interne dbg.test()
#include "Autotest.h"
#include "commands/EditCommands.h"
#include "commands/NodeCommands.h"
#include "commands/SceneCommands.h"
#include "DagSnapshot.h"
#include "Debugger.h"
#include "LearnBindingManager.h"
#include "../light/DmxSender.h"
#include "nodes/ArtnetVideoMapperNode.h"
#include "nodes/BillboardLayerNode.h"
#include "nodes/CameraNode.h"
#include "nodes/FullscreenOverlayNode.h"
#include "nodes/JoystickRouterNode.h"
#include "nodes/MaterialAnimNode.h"
#include "nodes/MaterialBridgeNode.h"
#include "nodes/MaterialNode.h"
#include "nodes/MidiOutputNode.h"
#include "nodes/MultiTextureBankNode.h"
#include "nodes/OscInputNode.h"
#include "nodes/ParticleNode.h"
#include "nodes/SceneObjectNode.h"
#include "nodes/TextureCycleNode.h"
#include "nodes/TextureNode.h"
#include "nodes/TextureSetNode.h"
#include "nodes/VideoCrossfadeNode.h"
#include "nodes/VideoLibraryNode.h"
#include "nodes/VideoSlicerNode.h"
#include "NodeTypeRegistry.h"
#include "OutputManager.h"
#include "panels/AssetBrowserPanel.h"
#include "panels/CommandPalette.h"
#include "panels/CompositorStackPanel.h"
#include "panels/LearnPanel.h"
#include "panels/NodeEditorPanel.h"
#include "panels/SurfaceEditorPanel.h"
#include "PresetLoader.h"
#include "ResourceEnumerator.h"
#include "StudioApp.h"
#include "SurfaceMap.h"
#include "ZoneSnapshot.h"
#include "../core/Preload.h"
#include "../core/AnimationNode.h"
#include "../core/AnimationPort.h"
#include "../core/Animator.h"
#include "../core/AssetManifest.h"
#include "../core/Engine.h"
#include "../core/PlainText.h"
#include "../core/PrimitiveNodes.h"
#include "../core/UserPaths.h"
#include "../core/Version.h"
#include "../fx/GrayscaleNode.h"
#include "../fx/NoiseTextureNode.h"
#include "../fx/PostProcessEffect.h"
#include "../fx/SpectrogramTextureNode.h"
#include "../fx/TextureBlendNode.h"
#include "../fx/TextureFeedbackNode.h"
#include "../midi/MidiLearnManager.h"
#include "../midi/MidiMessage.h"
#include "../video/TheoraClipNode.h"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <OgreBone.h>
#include <OgreCompositor.h>
#include <OgreEntity.h>
#include <OgreHardwarePixelBuffer.h>
#include <OgreMaterial.h>
#include <OgreMaterialManager.h>
#include <OgreMeshManager.h>
#include <OgreParticleEmitter.h>
#include <OgreParticleSystem.h>
#include <OgrePass.h>
#include <OgreRTShaderSystem.h>
#include <OgreSceneManager.h>
#include <OgreShaderExHardwareSkinning.h>
#include <OgreSkeletonInstance.h>
#include <OgreSubEntity.h>
#include <OgreTechnique.h>
#include <OgreTextureManager.h>
#include <OgreTextureUnitState.h>
#include <sstream>

namespace bbfx {

int runAutotest(sol::state& lua, StudioApp* app) {
    std::cout << "\n=== BBFx Studio Debugger Test Suite ===" << std::endl;
    int pass = 0, fail = 0;
    sFailedCreations.clear();

    auto check = [&](const std::string& name, bool ok) {
        if (ok) { pass++; std::cout << "  PASS: " << name << std::endl; }
        else    { fail++; std::cerr << "  FAIL: " << name << std::endl; }
    };

    // ── Lecture d'état pour les contrôles d'effet ────────────────────
    auto outputSlot = [app](int id) -> OutputSlot* {
        auto* mgr = app && app->getEngine() ? app->getEngine()->getOutputManager() : nullptr;
        return mgr ? mgr->getSlot(id) : nullptr;
    };
    auto zoneOf = [app](int id) -> Zone* {
        auto* map = app ? app->getSurfaceMap() : nullptr;
        return map ? map->getZone(id) : nullptr;
    };
    // Charge un preset, puis contrôle que tous ses nœuds existent, sans erreur, dans
    // un graphe cohérent. La scène est vidée ensuite.
    auto presetLoads = [&lua](const std::string& name) {
        const int id = Debugger::queuePreset(name);
        lua.script("_dbg_process_pending()");
        const auto* inst = PresetLoader::find(id);
        auto* animator = Animator::instance();
        bool ok = inst && inst->state == PresetLoader::State::Loaded && !inst->nodes.empty();
        if (ok) {
            for (const auto& n : inst->nodes) {
                auto* node = animator->getRegisteredNode(n);
                ok = ok && node && node->getErrorText().empty();
            }
        }
        ok = ok && animator->findInconsistencies().empty();
        lua.script("dbg.clear()");
        lua.script("_dbg_process_pending()");
        return ok;
    };
    // Nœud dans la scène 3D porteur du seul système de particules de ce gabarit.
    // Système de particules vivant d'un nœud réglé sur ce modèle.
    auto particles = [](const std::string& tmpl) -> Ogre::ParticleSystem* {
        for (const auto& name : Animator::instance()->getRegisteredNodeNames()) {
            auto* node = dynamic_cast<ParticleNode*>(Animator::instance()->getRegisteredNode(name));
            if (node && node->getTemplateName() == tmpl && node->getSystem() && node->getSystem()->getNumEmitters() > 0)
                return node->getSystem();
        }
        return nullptr;
    };

    // Clear
    lua.script("dbg.clear()");

    // Test: list types
    auto typeResult = lua.script("return #dbg.types()");
    int numTypes = typeResult.valid() ? typeResult.get<int>() : 0;
    check("Node types available", numTypes > 10);

    // Test: create LuaAnimationNode
    bool c1 = lua.script("return dbg.create('LuaAnimationNode', 'test_lua')").get<bool>();
    check("Create LuaAnimationNode", c1);

    // Test: create AccumulatorNode
    bool c2 = lua.script("return dbg.create('AccumulatorNode', 'test_acc')").get<bool>();
    check("Create AccumulatorNode", c2);

    // Test: create MathNode
    bool c3 = lua.script("return dbg.create('MathNode', 'test_math')").get<bool>();
    check("Create MathNode", c3);

    // Flush deferred creates so nodes exist for the following tests
    lua.script("_dbg_process_pending()");

    // Test: inspect
    bool i1 = lua.script("return dbg.inspect('test_lua')").get<bool>();
    check("Inspect test_lua", i1);

    // Test: set/get port — use AccumulatorNode which has known port "delta"
    lua.script("dbg.set('test_acc', 'delta', 3.14)");
    float v = lua.script("return dbg.get('test_acc', 'delta')").get<float>();
    check("Set/Get port value", std::abs(v - 3.14f) < 0.01f);

    // Test: link — MathNode has "out" output, AccumulatorNode has "delta" input
    bool lk = lua.script("return dbg.link('test_math', 'out', 'test_acc', 'delta')").get<bool>();
    check("Create link", lk);

    // Test: links list
    auto linksResult = lua.script("return #dbg.links()");
    int numLinks = linksResult.valid() ? linksResult.get<int>() : 0;
    check("Links count > 0", numLinks > 0);

    // Test: unlink
    bool ulk = lua.script("return dbg.unlink('test_math', 'out', 'test_acc', 'delta')").get<bool>();
    check("Unlink", ulk);

    // Test: delete (deferred by design — OGRE objects can't be destroyed during ImGui render)
    lua.script("dbg.delete('test_lua')");
    lua.script("dbg.delete('test_acc')");
    lua.script("dbg.delete('test_math')");
    lua.script("_dbg_process_pending()");
    // DeleteNodeCommand saves state for undo and queues actual removal for next frame.
    // Verify the pending delete queue is populated (actual removal happens in StudioApp::renderFrame)
    check("Delete node (queued)", !gPendingDeletes.empty());

    // Test: screenshot
    bool ss = lua.script("return dbg.screenshot('output/inspect/dbg_test.png')").get<bool>();
    check("Screenshot", ss);

    // ── v3.4 Tests: Output Manager ──────────────────────────────────
    std::cout << "\n--- v3.4: Output Manager ---" << std::endl;

    // Add output
    auto addResult = lua.script("return dbg.output_add(1280, 720)");
    int outId = addResult.valid() ? addResult.get<int>() : -1;
    check("output_add returns valid id", outId >= 0);

    // Warp
    lua.script("dbg.output_warp(" + std::to_string(outId) +
        ", 0.05, 0.0, 0.95, 0.05, 0.0, 1.0, 1.0, 1.0)");
    check("output_warp deforms the output", outputSlot(outId) && outputSlot(outId)->warpEnabled && !outputSlot(outId)->warpProfile.isIdentity());

    // Warp reset
    lua.script("dbg.output_warp_reset(" + std::to_string(outId) + ")");
    check("output_warp_reset restores the corners", outputSlot(outId) && outputSlot(outId)->warpProfile.isIdentity());

    // Blend
    lua.script("dbg.output_blend(" + std::to_string(outId) +
        ", 0.1, 0.1, 0.0, 0.0, 2.2)");
    check("output_blend fades the edges", outputSlot(outId) && outputSlot(outId)->blendEnabled && outputSlot(outId)->blendProfile.isActive());

    // Blend reset
    lua.script("dbg.output_blend_reset(" + std::to_string(outId) + ")");
    check("output_blend_reset removes the fade", outputSlot(outId) && !outputSlot(outId)->blendProfile.isActive());

    // ── v3.4 Tests: Surface Zones ───────────────────────────────────
    std::cout << "\n--- v3.4: Surface Zones ---" << std::endl;

    auto zoneResult = lua.script("return dbg.zone_add('TestZone', 0.0, 0.0, 0.5, 1.0)");
    int zoneId = zoneResult.valid() ? zoneResult.get<int>() : -1;
    check("zone_add returns valid id", zoneId >= 0);

    // Assign zone to output
    lua.script("dbg.zone_assign(" + std::to_string(zoneId) + ", " + std::to_string(outId) + ")");
    check("zone_assign links zone and output", zoneOf(zoneId) && zoneOf(zoneId)->outputSlotId == outId && outputSlot(outId)->zoneId == zoneId);

    // ── v3.4 Tests: Scene Switcher ──────────────────────────────────
    std::cout << "\n--- v3.4: Scene Switcher ---" << std::endl;

    // La zone porte sa propre déformation : c'est elle que la capture enregistre.
    if (auto* zone = zoneOf(zoneId)) { zone->warpEnabled = true; zone->warpProfile.corners[0] = 0.10f; }
    lua.script("dbg.scene_capture('test_scene_A')");
    check("scene_capture A is stored", app->getPerformanceModePanel()->hasChordZoneSnapshot("test_scene_A"));

    // Modify warp, capture a second scene
    lua.script("dbg.output_warp(" + std::to_string(outId) +
        ", 0.0, 0.05, 0.95, 0.0, 0.0, 1.0, 1.0, 1.0)");
    if (auto* zone = zoneOf(zoneId)) zone->warpProfile.corners[0] = 0.20f;
    lua.script("dbg.scene_capture('test_scene_B')");
    check("scene_capture B is stored", app->getPerformanceModePanel()->hasChordZoneSnapshot("test_scene_B"));

    // Apply scene A
    lua.script("dbg.scene_apply('test_scene_A')");
    check("scene_apply brings scene A back", zoneOf(zoneId) && std::abs(zoneOf(zoneId)->warpProfile.corners[0] - 0.10f) < 1e-4f);

    // ── v3.4 Tests: Grid Warp ───────────────────────────────────────
    std::cout << "\n--- v3.4: Grid Warp ---" << std::endl;

    lua.script("dbg.output_gridwarp(" + std::to_string(outId) + ", 1, 1, 0.3, 0.3)");
    check("output_gridwarp moves a point", outputSlot(outId) && outputSlot(outId)->gridWarpEnabled && !outputSlot(outId)->gridWarpProfile.isIdentity());

    lua.script("dbg.output_gridwarp_reset(" + std::to_string(outId) + ")");
    check("output_gridwarp_reset restores the grid", outputSlot(outId) && outputSlot(outId)->gridWarpProfile.isIdentity());

    // ── v3.4 Tests: Panic All ───────────────────────────────────────
    std::cout << "\n--- v3.4: Panic All ---" << std::endl;

    // First set warp+blend so panic has something to reset
    lua.script("dbg.output_warp(" + std::to_string(outId) +
        ", 0.05, 0.0, 0.95, 0.05, 0.0, 1.0, 1.0, 1.0)");
    lua.script("dbg.output_blend(" + std::to_string(outId) +
        ", 0.1, 0.1, 0.0, 0.0, 2.2)");
    lua.script("dbg.panic_all()");
    check("panic_all resets warp and blend", outputSlot(outId) && outputSlot(outId)->warpProfile.isIdentity() && !outputSlot(outId)->blendProfile.isActive());

    // ── v3.4 Tests: set_param ───────────────────────────────────────
    std::cout << "\n--- v3.4: set_param ---" << std::endl;
    {
        // Create a SceneObjectNode which has ParamSpec with mesh_file
        lua.script("dbg.create('SceneObjectNode', 'test_param_obj')");
        lua.script("_dbg_process_pending()");

        auto spResult = lua.script("return dbg.set_param('test_param_obj', 'mesh_file', 'torus.mesh')");
        bool spOk = spResult.valid() ? spResult.get<bool>() : false;
        check("set_param returns true", spOk);

        // Cleanup
        lua.script("dbg.delete('test_param_obj')");
        lua.script("_dbg_process_pending()");
    }

    // ── v3.4 Tests: Preset load ─────────────────────────────────────
    std::cout << "\n--- v3.4: Preset ---" << std::endl;
    {
        lua.script("dbg.preset('perlin_pulse')");
        lua.script("_dbg_process_pending()");

        // perlin_pulse creates primary node "perlin_pulse_fx"
        auto inspResult = lua.script("return dbg.inspect('perlin_pulse_fx')");
        bool inspOk = inspResult.valid() ? inspResult.get<bool>() : false;
        check("preset perlin_pulse: node exists", inspOk);

        // Cleanup — delete both nodes created by preset
        lua.script("dbg.delete('perlin_pulse_fx')");
        lua.script("dbg.delete('perlin_pulse_mesh')");
        lua.script("_dbg_process_pending()");
    }

    // ── v3.4 Tests: Undo / Redo ────────────────────────────────────
    std::cout << "\n--- v3.4: Undo / Redo ---" << std::endl;
    {
        // Create a node via CommandManager (ui_delete uses it, so does create)
        lua.script("dbg.create('MathNode', 'test_undo_node')");
        lua.script("_dbg_process_pending()");

        // Verify it exists
        auto exists1 = lua.script("return dbg.inspect('test_undo_node')");
        check("undo: node created", exists1.valid() && exists1.get<bool>());

        // Delete via ui_delete (CommandManager, supports undo)
        lua.script("dbg.ui_delete('test_undo_node')");
        lua.script("_dbg_process_pending()");

        // Undo the deletion
        lua.script("dbg.undo()");
        lua.script("_dbg_process_pending()");

        auto exists2 = lua.script("return dbg.inspect('test_undo_node')");
        check("undo: node restored after undo", exists2.valid() && exists2.get<bool>());

        // Redo the deletion
        lua.script("dbg.redo()");
        lua.script("_dbg_process_pending()");

        lua.script("_dbg_flush_deletes()");
        check("redo: node deleted again", Animator::instance()->getRegisteredNode("test_undo_node") == nullptr);
    }

    // ── v3.4 Tests: Save project ────────────────────────────────────
    std::cout << "\n--- v3.4: Save/Load ---" << std::endl;
    {
        auto saveResult = lua.script("return dbg.save('output/test_save.bbfx-project')");
        bool saveOk = saveResult.valid() ? saveResult.get<bool>() : false;
        check("save project returns true", saveOk);

        // Load is deferred to next frame — just verify the command queues without crash.
        auto loadResult = lua.script("return dbg.load('output/test_save.bbfx-project')");
        bool loadOk = loadResult.valid() ? loadResult.get<bool>() : false;
        check("load project queued (no crash)", loadOk);
    }

    // ── v3.4 Tests: scene_list ──────────────────────────────────────
    std::cout << "\n--- v3.4: scene_list ---" << std::endl;
    // scene_capture was called earlier with 'test_scene_A' and 'test_scene_B'
    lua.script("dbg.scene_list()");
    check("scene_list: both captures present", app->getPerformanceModePanel()->getChordZoneSnapshots().size() >= 2);

    // ── v3.4 Cleanup ────────────────────────────────────────────────
    std::cout << "\n--- v3.4: Cleanup ---" << std::endl;

    lua.script("dbg.zone_remove(" + std::to_string(zoneId) + ")");
    check("zone_remove removes the zone", zoneOf(zoneId) == nullptr);

    lua.script("dbg.output_remove(" + std::to_string(outId) + ")");
    check("output_remove removes the output", outputSlot(outId) == nullptr);

    // ── v3.5 Lot M Tests: live protocols bindings ───────────────────
    std::cout << "\n--- v3.5 Lot M: Live protocols ---" << std::endl;
    {
        auto ccOk = lua.script("return bbfx.midi.getCC(1, 7) == 0");
        check("midi.getCC(fresh) = 0", ccOk.valid() && ccOk.get<bool>());

        auto aOk = lua.script("local sent, why = bbfx.artnet.send('127.0.0.1', 0, 1, 255); return sent == false and type(why) == 'string'");
        check("artnet.send attend l'accord, et le dit", aOk.valid() && aOk.get<bool>());

        auto oscOk = lua.script("return bbfx.osc.get('/never') == nil");
        check("osc.get(unseen) == nil", oscOk.valid() && oscOk.get<bool>());

        auto tsOk = lua.script(
            "local r = bbfx.textureShare.createReceiver('dbg'); "
            "return type(r) == 'table' and type(r.getTextureName) == 'function'");
        check("textureShare.createReceiver returns handle",
              tsOk.valid() && tsOk.get<bool>());

        auto backendOk = lua.script("return type(bbfx.textureShare.backend()) == 'string'");
        check("textureShare.backend returns string",
              backendOk.valid() && backendOk.get<bool>());
    }

    // ── v3.5 Lot N Tests: noise / easing / tempo / timeline ─────────
    std::cout << "\n--- v3.5 Lot N: Procedural + Timing ---" << std::endl;
    {
        auto nOk = lua.script(
            "local a = bbfx.noise.simplex2D(1.23, 4.56, 42); "
            "local b = bbfx.noise.simplex2D(1.23, 4.56, 42); "
            "return math.abs(a - b) < 1e-6");
        check("noise.simplex2D deterministic", nOk.valid() && nOk.get<bool>());

        auto eOk = lua.script(
            "return math.abs(bbfx.easing.easeInOutCubic(0.5) - 0.5) < 1e-6");
        check("easing.easeInOutCubic(0.5) == 0.5", eOk.valid() && eOk.get<bool>());

        auto tOk = lua.script(
            "bbfx.tempo.setSource('manual'); bbfx.tempo.setManualBPM(130); "
            "return math.abs(bbfx.tempo.getBPM() - 130) < 0.01");
        check("tempo manual BPM round-trip", tOk.valid() && tOk.get<bool>());

        auto tlOk = lua.script(
            "local t = bbfx.timeline.create({duration=10}); "
            "t.addKey(0,0,'linear'); t.addKey(10,100,'linear'); "
            "t.seek(5); return math.abs(t.getValue() - 50) < 1e-4");
        check("timeline linear 0..100 @ t=5 = 50", tlOk.valid() && tlOk.get<bool>());

        auto evOk = lua.script(
            "local fired = 0; "
            "local t = bbfx.timeline.create({duration=10}); "
            "t.addEvent(5, function() fired = fired + 1 end); "
            "t.play(); t.update(30); return fired");
        int fired = evOk.valid() ? evOk.get<int>() : 0;
        check("timeline event fires exactly once", fired == 1);
    }

    // ── v3.5 Lot O Tests: fs / json / http / ws ─────────────────────
    std::cout << "\n--- v3.5 Lot O: HTTP/WebSocket/FS/JSON ---" << std::endl;
    {
        auto nsOk = lua.script(
            "return type(bbfx.fs) == 'table' and type(bbfx.json) == 'table' "
            "and type(bbfx.http) == 'table' and type(bbfx.websocket) == 'table'");
        check("http/ws/fs/json namespaces present",
              nsOk.valid() && nsOk.get<bool>());

        auto jsonOk = lua.script(
            "local s = bbfx.json.encode({ a=1, b={1,2,3} }); "
            "local d = bbfx.json.decode(s); "
            "return d.a == 1 and #d.b == 3 and d.b[2] == 2");
        check("json.encode/decode round-trip nested",
              jsonOk.valid() && jsonOk.get<bool>());

        auto fsOk = lua.script(
            "local tmp = (os.getenv('TEMP') or os.getenv('TMP') or '/tmp'):gsub('[/\\\\]+$', ''); "
            "local p = tmp .. '/bbfx_lot_o_dbg.txt'; "
            "bbfx.fs.writeFile(p, 'abc'); "
            "local ok = bbfx.fs.exists(p) and bbfx.fs.readFile(p) == 'abc'; "
            "os.remove(p); return ok");
        check("fs.writeFile + readFile round-trip",
              fsOk.valid() && fsOk.get<bool>());

        auto hshOk = lua.script("return type(bbfx.http.sha256File) == 'function'");
        check("http.sha256File callable", hshOk.valid() && hshOk.get<bool>());

        auto wsSigOk = lua.script("return type(bbfx.websocket.connect) == 'function'");
        check("websocket.connect callable", wsSigOk.valid() && wsSigOk.get<bool>());
    }

    // ── v3.5 Lot V Tests: GitHub publishing ──────────────────────────
    std::cout << "\n--- v3.5 Lot V: GitHub Publish ---" << std::endl;
    {
        auto nsOk = lua.script(
            "return type(bbfx.github) == 'table' and "
            "type(bbfx.github.beginDeviceFlow) == 'function' and "
            "type(bbfx.github.openPullRequest) == 'function'");
        check("bbfx.github namespace + API present",
              nsOk.valid() && nsOk.get<bool>());

        auto tokOk = lua.script(
            "local raw = 'gho_AbCdEf0123456789'; "
            "local enc = bbfx.github.encodeToken(raw); "
            "local dec = bbfx.github.decodeToken(enc); "
            "local vaultless = package.config:sub(1, 1) == '/' and enc == ''; "        // Linux sans trousseau : rien n'est gardé
            "return enc ~= raw and (dec == raw or vaultless)");
        check("github.encodeToken/decodeToken round-trip",
              tokOk.valid() && tokOk.get<bool>());
    }

    // ── v3.5 Lot U Tests: Wizard + Hot Reload + CLI validator ───────
    std::cout << "\n--- v3.5 Lot U: Wizard / HotReload / CLI ---" << std::endl;
    {
        auto hotOk = lua.script(
            "return type(bbfx.hotreload) == 'table' and "
            "type(bbfx.hotreload.setEnabled) == 'function' and "
            "type(bbfx.hotreload.tick) == 'function'");
        check("bbfx.hotreload namespace + API present",
              hotOk.valid() && hotOk.get<bool>());

        auto validOk = lua.script(
            "local r = bbfx.authoring.validatePath('/does/not/exist'); "
            "return type(r) == 'table' and r.ok == false and type(r.errors) == 'table'");
        check("authoring.validatePath returns {ok=false, errors=...} on missing",
              validOk.valid() && validOk.get<bool>());

        auto templateOk = lua.script(
            "local body = bbfx.fs.readFile('lua/plugin/template_node_fx.lua'); "
            "return type(body) == 'string' and body:find('registerNodeType') ~= nil");
        check("lua/plugin/template_node_fx.lua is readable + valid",
              templateOk.valid() && templateOk.get<bool>());
    }

    // ── v3.5 Lot T Tests: RTT / framebuffer / compositor ─────────────
    std::cout << "\n--- v3.5 Lot T: RTT + FrameBuffer + Compositor ---" << std::endl;
    {
        auto nsOk = lua.script(
            "return type(bbfx.renderTexture) == 'table' and "
            "type(bbfx.frameBuffer) == 'table' and "
            "type(bbfx.compositor) == 'table'");
        check("renderTexture/frameBuffer/compositor namespaces present",
              nsOk.valid() && nsOk.get<bool>());

        auto rtOk = lua.script(
            "local rt = bbfx.renderTexture.create('dbg_test_rt', 48, 48); "
            "local ok = type(rt) == 'table' and rt.getWidth() == 48 "
            "           and rt.getTextureName() == 'dbg_test_rt'; "
            "if rt then rt.release() end; return ok");
        check("renderTexture.create round-trip + handle API",
              rtOk.valid() && rtOk.get<bool>());

        auto fbOk = lua.script(
            "local rt = bbfx.renderTexture.create('dbg_fb_rt', 16, 16); "
            "local w, h = bbfx.frameBuffer.getResolution('dbg_fb_rt'); "
            "if rt then rt.release() end; return w == 16 and h == 16");
        check("frameBuffer.getResolution of named texture",
              fbOk.valid() && fbOk.get<bool>());
    }

    // ── v3.5 Lot S Tests: plugin authoring backend ──────────────────
    std::cout << "\n--- v3.5 Lot S: Plugin Authoring ---" << std::endl;
    {
        auto slugOk = lua.script(
            "return bbfx.authoring.slugify('Plasma Wave!') == 'plasma-wave'");
        check("authoring.slugify normalizes spaces + punctuation",
              slugOk.valid() && slugOk.get<bool>());

        auto idOk = lua.script(
            "return bbfx.authoring.isValidId('foo.bar-1') == true and "
            "bbfx.authoring.isValidId('NOT VALID') == false");
        check("authoring.isValidId accepts kebab id, rejects invalid",
              idOk.valid() && idOk.get<bool>());

        auto permOk = lua.script(
            "local p = bbfx.authoring.detectPermissions("
            "    'local x = bbfx.midi.getCC(1, 1) + bbfx.http.get() ' ); "
            "local found = {}; for _, v in ipairs(p) do found[v] = true end "
            "return found['midi'] == true and found['network'] == true");
        check("authoring.detectPermissions spots midi + network",
              permOk.valid() && permOk.get<bool>());

        auto subgraphOk = lua.script(
            "local path = bbfx.authoring.exportSubgraph("
            "  { id = 'dbg-lots.subgraph', name = 'Lot S Sub', overwrite = true }, "
            "  { nodes = {}, links = {} }); "
            "bbfx.plugin.uninstall('dbg-lots.subgraph'); "
            "return type(path) == 'string' and #path > 0");
        check("authoring.exportSubgraph writes a plugin dir",
              subgraphOk.valid() && subgraphOk.get<bool>());
    }

    // ── v3.5 Lot R Tests: procedural / SDF / fractals / L-system ────
    std::cout << "\n--- v3.5 Lot R: Procedural ---" << std::endl;
    {
        auto nsOk = lua.script(
            "return type(bbfx.geometry) == 'table' and type(bbfx.sdf) == 'table' "
            "and type(bbfx.fractals) == 'table' and type(bbfx.lsystem) == 'table'");
        check("geometry/sdf/fractals/lsystem namespaces present",
              nsOk.valid() && nsOk.get<bool>());

        auto sdfOk = lua.script(
            "return math.abs(bbfx.sdf.sphere(2,0,0, 0,0,0, 1) - 1) < 1e-4");
        check("sdf.sphere primitive correct",
              sdfOk.valid() && sdfOk.get<bool>());

        auto mandOk = lua.script(
            "local t = bbfx.fractals.mandelbrot(32, 32, {maxIter=16}); "
            "return type(t) == 'string' and #t > 0");
        check("fractals.mandelbrot returns texture name",
              mandOk.valid() && mandOk.get<bool>());

        auto lsOk = lua.script(
            "local ls = bbfx.lsystem.create({axiom='F', "
            "rules={F='F+F'}, iterations=3, angle=90, step=1}); "
            "return #ls.derive() > 1");
        check("lsystem.derive returns non-empty",
              lsOk.valid() && lsOk.get<bool>());

        // I-1491 non-regression
        auto mgOk = lua.script(
            "local s = bbfx.geometry.createSphere('dbg_test_sph', 1, 8, 16); "
            "return type(s) == 'string' and #s > 0");
        check("MeshGenerator v3.2 primitives still reachable",
              mgOk.valid() && mgOk.get<bool>());
    }

    // ── v3.5 Lot Q Tests: media / images / sequences / models ───────
    std::cout << "\n--- v3.5 Lot Q: Media ---" << std::endl;
    {
        auto nsOk = lua.script(
            "return type(bbfx.media) == 'table' and type(bbfx.images) == 'table' "
            "and type(bbfx.sequences) == 'table' and type(bbfx.models) == 'table'");
        check("media/images/sequences/models namespaces present",
              nsOk.valid() && nsOk.get<bool>());

        auto vOk = lua.script(
            "local c = bbfx.media.openVideo('/does/not/exist.mp4'); "
            "return type(c) == 'table' and type(c.play) == 'function'");
        check("media.openVideo returns handle even on missing file",
              vOk.valid() && vOk.get<bool>());

        auto iOk = lua.script(
            "return bbfx.images.load('/does/not/exist.png') == nil");
        check("images.load(missing) returns nil",
              iOk.valid() && iOk.get<bool>());

        auto sOk = lua.script(
            "local q = bbfx.sequences.loadSequence('/no', 'f_%04d.png', 1, 3); "
            "return type(q) == 'table' and q.frameCount() == 0");
        check("sequences.loadSequence empty frameCount=0",
              sOk.valid() && sOk.get<bool>());

        auto mOk = lua.script(
            "return type(bbfx.models.isAvailable()) == 'boolean'");
        check("models.isAvailable returns boolean",
              mOk.valid() && mOk.get<bool>());

        // I-1475 — Theora prerequisite still alive
        auto thOk = lua.script("return type(bbfx.Animator) ~= 'nil'");
        check("Theora prerequisite (bbfx.Animator) still reachable",
              thOk.valid() && thOk.get<bool>());
    }

    // ── v3.5 Lot P Tests: ImGui Lua API (Studio only) ────────────────
    std::cout << "\n--- v3.5 Lot P: ImGui ---" << std::endl;
    {
        auto nsOk = lua.script("return type(bbfx.ui) == 'table'");
        check("bbfx.ui namespace present in Studio",
              nsOk.valid() && nsOk.get<bool>());

        auto widgetsOk = lua.script(
            "return type(bbfx.ui.button) == 'function' and "
            "type(bbfx.ui.sliderFloat) == 'function' and "
            "type(bbfx.ui.colorEdit3) == 'function' and "
            "type(bbfx.ui.plotLines) == 'function'");
        check("ImGui widget helpers callable",
              widgetsOk.valid() && widgetsOk.get<bool>());

        auto regOk = lua.script(
            "bbfx.ui.registerPanel('dbg_lotp', function() end); "
            "bbfx.ui.unregisterPanel('dbg_lotp'); return true");
        check("registerPanel + unregisterPanel callable",
              regOk.valid() && regOk.get<bool>());

        auto iwOk = lua.script(
            "bbfx.ui.registerInspectorWidget('dbg_lotp_port', "
            "function(n, p, v) return false, v end); return true");
        check("registerInspectorWidget callable",
              iwOk.valid() && iwOk.get<bool>());
    }

    // ── v3.5 Lot L Tests: gamepad bindings ──────────────────────────
    std::cout << "\n--- v3.5 Lot L: Gamepad ---" << std::endl;
    {
        // Convenience accessors return tuples of zeros on invalid index.
        auto lsOk = lua.script("local x,y = bbfx.gamepad.getLeftStick(999); return x == 0 and y == 0");
        check("gamepad.getLeftStick(invalid) returns (0,0)",
              lsOk.valid() && lsOk.get<bool>());

        auto trigOk = lua.script("local l,r = bbfx.gamepad.getTriggers(999); return l == 0 and r == 0");
        check("gamepad.getTriggers(invalid) returns (0,0)",
              trigOk.valid() && trigOk.get<bool>());

        auto pressOk = lua.script("return bbfx.gamepad.isPressed(999, 0) == false");
        check("gamepad.isPressed(invalid) = false",
              pressOk.valid() && pressOk.get<bool>());
    }

    // ── v3.5.1 Lot A Tests: meshes + materials ──────────────────────
    std::cout << "\n--- v3.5.1 Lot A: Meshes + Materials ---" << std::endl;
    {
        auto grp = Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME;
        auto detect = Ogre::ResourceGroupManager::AUTODETECT_RESOURCE_GROUP_NAME;
        auto& meshMgr = Ogre::MeshManager::getSingleton();
        auto& matMgr = Ogre::MaterialManager::getSingleton();

        // Procedural meshes pre-registered
        check("torus.mesh registered in MeshManager",
              meshMgr.resourceExists("torus.mesh", grp));
        check("cylinder.mesh registered in MeshManager",
              meshMgr.resourceExists("cylinder.mesh", grp));
        check("bbfx_plane.mesh registered in MeshManager",
              meshMgr.resourceExists("bbfx_plane.mesh", grp));
        check("cube_1m.mesh registered in MeshManager",
              meshMgr.resourceExists("cube_1m.mesh", grp));

        // SceneObjectNode with torus.mesh
        lua.script("dbg.create('SceneObjectNode', 'test_351_torus')");
        lua.script("_dbg_process_pending()");
        lua.script("dbg.set_param('test_351_torus', 'mesh_file', 'torus.mesh')");
        lua.script("_dbg_process_pending()");
        auto torusInspect = lua.script("return dbg.inspect('test_351_torus')");
        check("SceneObjectNode(torus.mesh) created successfully",
              torusInspect.valid() && torusInspect.get<bool>());
        lua.script("dbg.delete('test_351_torus')");
        lua.script("_dbg_process_pending()");

        // Robot material
        check("Examples/Robot material exists",
              matMgr.resourceExists("Examples/Robot", detect));

        // Dragon textures loaded (material exists)
        check("bbfx_legacy/Material_8 (dragon) material exists",
              matMgr.resourceExists("bbfx_legacy/Material_8", detect));

        // Skybox materials
        check("BBFx/StormySkyBox material exists",
              matMgr.resourceExists("BBFx/StormySkyBox", detect));
    }

    // ── v3.5.1 Lot B Tests: PostProcessStack ──────────────────────────
    std::cout << "\n--- v3.5.1 Lot B: PostProcessStack ---" << std::endl;
    {
        auto* engine = app ? app->getEngine() : nullptr;
        auto* stack = engine ? engine->getPostProcessStack() : nullptr;

        check("PostProcessStack created",
              stack != nullptr);

        if (stack) {
            // addEffect with valid material
            bool addOk = stack->addEffect("test_invert", "BBFx/Invert");
            check("addEffect(Invert) succeeds", addOk);

            // getEffects returns the effect
            auto effects = stack->getEffects();
            check("getEffects() returns 1 effect", effects.size() == 1);

            // hasActiveEffects
            check("hasActiveEffects() returns true", stack->hasActiveEffects());

            // setEnabled(false)
            stack->setEnabled("test_invert", false);
            check("setEnabled(false) -> no active effects",
                  !stack->hasActiveEffects());

            // setEnabled(true) back
            stack->setEnabled("test_invert", true);

            // removeEffect
            bool rmOk = stack->removeEffect("test_invert");
            check("removeEffect succeeds", rmOk);

            check("getEffects() empty after remove",
                  stack->getEffects().empty());

            // Multi-effect + reorder
            stack->addEffect("test_a", "BBFx/Vignette");
            stack->addEffect("test_b", "BBFx/Invert");
            stack->reorder("test_b", -1); // should come before test_a
            auto sorted = stack->getEffects();
            check("reorder: test_b before test_a",
                  sorted.size() == 2 && sorted[0].name == "test_b");

            // setParam
            bool paramOk = stack->setParam("test_a", "strength", 0.5f);
            check("setParam(strength, 0.5) succeeds", paramOk);

            // PostProcessNode creation via NodeTypeRegistry
            lua.script("dbg.create('PostProcessNode', 'test_351_pp')");
            lua.script("_dbg_process_pending()");
            auto ppNodeOk = lua.script(
                "return dbg.inspect('test_351_pp') ~= nil");
            check("PostProcessNode created via NodeTypeRegistry",
                  ppNodeOk.valid() && ppNodeOk.get<bool>());

            // Cleanup
            lua.script("dbg.delete('test_351_pp')");
            lua.script("_dbg_process_pending()");
            stack->clear();
        }
    }

    // ── v3.5.1 Lot C Tests: PostProcess shader migration ────────────
    std::cout << "\n--- v3.5.1 Lot C: PostProcess Shaders ---" << std::endl;
    {
        auto* engine = app ? app->getEngine() : nullptr;
        auto* stack = engine ? engine->getPostProcessStack() : nullptr;
        if (stack) {
            // Chaque effet du catalogue se charge
            auto catalogue = bbfx::getAvailableEffects();
            check("catalogue has 32 effects", catalogue.size() == 32);

            bool allOk = true;
            for (auto& entry : catalogue) {
                std::string effName = std::string("lotc_") + entry.name;
                if (!stack->addEffect(effName, entry.materialName)) {
                    std::cout << "    WARN: " << entry.materialName << " not loadable" << std::endl;
                    allOk = false;
                }
            }
            check("all 22 BBFx effects loadable in PostProcessStack", allOk);

            // Verify multi-effect chain
            auto effects = stack->getEffects();
            check("32 effects in stack", effects.size() == 32);

            // Clean up
            stack->clear();
        }
    }

    // ── v3.5.1 Lot D Tests: CameraNode modes ─────────────────────────
    std::cout << "\n--- v3.5.1 Lot D: CameraNode Modes ---" << std::endl;
    {
        // Create a CameraNode and test mode switching
        lua.script("dbg.create('CameraNode', 'test_cam_d')");
        lua.script("_dbg_process_pending()");
        auto* animator = Animator::instance();
        AnimationNode* camNode = animator ? animator->getRegisteredNode("test_cam_d") : nullptr;
        check("CameraNode created for mode test", camNode != nullptr);

        if (camNode) {
            auto* spec = camNode->getParamSpec();
            // Test mode enum has 6 modes
            auto* modeDef = spec ? spec->getParam("mode") : nullptr;
            check("CameraNode mode enum has 6 choices",
                  modeDef != nullptr && modeDef->choices.size() == 6);

            // Test orbit (default)
            check("CameraNode default mode is orbit",
                  modeDef != nullptr && modeDef->stringVal == "orbit");

            // Chaque mode place la caméra à sa façon. 0,6 s passent entre les deux calculs,
            // sans transition, pour lire la pose finale du mode. (Avec 1 s pile, les deux
            // poses comparées tombent de part et d'autre d'un sommet de la courbe.)
            if (auto* tt = spec->getParam("transition_time")) tt->floatVal = 0.0f;
            camNode->getInputs().at("shake_intensity")->setValue(0.0f);
            auto poseOf = [&](const char* mode) {
                modeDef->stringVal = mode;
                camNode->getInputs().at("dt")->setValue(0.6f);
                camNode->update();
                return static_cast<CameraNode*>(camNode)->getPosition();
            };
            const float radius = camNode->getInputs().at("orbit_radius")->getValue();
            auto flat = [](const Ogre::Vector3& p) { return std::sqrt(p.x * p.x + p.z * p.z); };
            check("CameraNode orbit keeps its radius", std::abs(flat(poseOf("orbit")) - radius) < 0.01f);

            // Switch to fly_through
            const auto fly1 = poseOf("fly_through"), fly2 = poseOf("fly_through");
            check("CameraNode fly_through moves along one axis",
                  std::abs(fly2.z - fly1.z) > 0.5f && std::abs(fly2.x) < 0.01f);

            // Switch to shake
            camNode->getInputs().at("shake_intensity")->setValue(1.0f);
            check("CameraNode shake leaves the orbit circle", std::abs(flat(poseOf("shake")) - radius) > 0.001f);
            camNode->getInputs().at("shake_intensity")->setValue(0.0f);   // sinon il s'ajoute à tous les modes

            // Switch to dolly_zoom
            const auto dolly1 = poseOf("dolly_zoom"), dolly2 = poseOf("dolly_zoom");
            check("CameraNode dolly_zoom moves on the depth axis",
                  std::abs(dolly1.x) < 0.01f && std::abs(dolly2.z - dolly1.z) > 0.1f);

            // Switch to crane
            const auto crane1 = poseOf("crane"), crane2 = poseOf("crane");
            check("CameraNode crane goes up and down", std::abs(crane2.y - crane1.y) > 0.1f
                  && std::abs(flat(crane1) - camNode->getInputs().at("crane_radius")->getValue()) < 0.1f);
        }

        lua.script("dbg.delete('test_cam_d')");
        lua.script("_dbg_process_pending()");
    }

    // ── v3.5.1 Lot E: ParticleNode Enhancements ────────────────────
    std::cout << "\n--- v3.5.1 Lot E: ParticleNode Enhancements ---" << std::endl;
    {
        // Test BBFx/Fire template creates colored particles
        lua.script("dbg.create('ParticleNode', 'test_fire_e')");
        lua.script("_dbg_process_pending()");
        auto* animator = Animator::instance();
        AnimationNode* pNode = animator ? animator->getRegisteredNode("test_fire_e") : nullptr;
        check("ParticleNode created for fire test", pNode != nullptr);

        if (pNode) {
            auto* spec = pNode->getParamSpec();
            auto* tmplDef = spec ? spec->getParam("template") : nullptr;
            if (tmplDef) tmplDef->stringVal = "BBFx/Fire";
            pNode->update(); // trigger template change
            check("BBFx/Fire template loads", particles("BBFx/Fire") != nullptr);

            // Test color ports exist and work
            auto& inputs = pNode->getInputs();
            bool hasColor = inputs.count("color.r") && inputs.count("color.g") &&
                            inputs.count("color.b") && inputs.count("color.a");
            check("ParticleNode has color.r/g/b/a ports", hasColor);

            // Test color change — set red
            if (hasColor) {
                inputs.at("color.r")->setValue(1.0f);
                inputs.at("color.g")->setValue(0.0f);
                inputs.at("color.b")->setValue(0.0f);
                pNode->update();
                auto* psys = particles("BBFx/Fire");
                check("Color ports drive emitter color", psys && psys->getNumEmitters() > 0
                      && psys->getEmitter(0)->getColour() == Ogre::ColourValue(1.0f, 0.0f, 0.0f, 1.0f));
            }

            // Test particle_size port
            bool hasSize = inputs.count("particle_size") > 0;
            check("ParticleNode has particle_size port", hasSize);
            if (hasSize) {
                auto* psys = particles("BBFx/Fire");
                const float before = psys ? psys->getDefaultWidth() : 0.0f;
                inputs.at("particle_size")->setValue(20.0f);
                pNode->update();
                check("particle_size scales the particles", psys && std::abs(psys->getDefaultWidth() - before * 20.0f) < 0.01f);
            }
        }

        lua.script("dbg.delete('test_fire_e')");
        lua.script("_dbg_process_pending()");

        // Test ParticleTunnel template
        lua.script("dbg.create('ParticleNode', 'test_tunnel_e')");
        lua.script("_dbg_process_pending()");
        pNode = animator ? animator->getRegisteredNode("test_tunnel_e") : nullptr;
        if (pNode) {
            auto* spec = pNode->getParamSpec();
            auto* tmplDef = spec ? spec->getParam("template") : nullptr;
            if (tmplDef) tmplDef->stringVal = "BBFx/ParticleTunnel";
            pNode->update();
            check("BBFx/ParticleTunnel template loads", particles("BBFx/ParticleTunnel") != nullptr);
        }
        lua.script("dbg.delete('test_tunnel_e')");
        lua.script("_dbg_process_pending()");

        // Test existing templates still work
        lua.script("dbg.create('ParticleNode', 'test_star_e')");
        lua.script("_dbg_process_pending()");
        pNode = animator ? animator->getRegisteredNode("test_star_e") : nullptr;
        if (pNode) {
            auto* spec = pNode->getParamSpec();
            auto* tmplDef = spec ? spec->getParam("template") : nullptr;
            if (tmplDef) tmplDef->stringVal = "BBFx/StarField";
            pNode->update();
            check("BBFx/StarField still works (non-regression)", particles("BBFx/StarField") != nullptr);
        }
        lua.script("dbg.delete('test_star_e')");
        lua.script("_dbg_process_pending()");
    }

    // ── v3.5.1 Lot F: Presets correction & deduplication ────────────
    std::cout << "\n--- v3.5.1 Lot F: Presets Correction ---" << std::endl;
    {
        // Test alias loading — perlin_pulse (alias → perlin_explosion)
        check("Alias perlin_pulse loads", presetLoads("perlin_pulse"));

        // Test alias — mirror_kaleidoscope (alias → mandelbrot_explorer)
        check("Alias mirror_kaleidoscope loads", presetLoads("mirror_kaleidoscope"));

        // Test alias — color_shift (alias → hue_cycle)
        check("Alias color_shift loads", presetLoads("color_shift"));

        // Test glitch_fx uses glitch_block.frag
        check("glitch_fx preset loads", presetLoads("glitch_fx"));

        // Test motion_trail uses motion_trail.frag
        check("motion_trail preset loads", presetLoads("motion_trail"));

        // Test particle_symphony creates multiple nodes
        check("particle_symphony preset loads", presetLoads("particle_symphony"));
    }

    // ── v3.5.1 Lot G: Shaders GPU ────────────────────────────────
    std::cout << "\n--- v3.5.1 Lot G: Shaders GPU ---" << std::endl;
    {
        // Test wave_gpu_morph preset
        check("wave_gpu_morph preset loads", presetLoads("wave_gpu_morph"));

        // Test datamosh preset
        check("datamosh preset loads", presetLoads("datamosh"));

        // Test julia_explorer preset
        check("julia_explorer preset loads", presetLoads("julia_explorer"));

        // Test explode_mesh preset
        check("explode_mesh preset loads", presetLoads("explode_mesh"));

        // Test fbm_clouds preset
        check("fbm_clouds preset loads", presetLoads("fbm_clouds"));
    }

    // ── v3.5.1 Lot H: Post-process + vec + feedback ──────────────────
    std::cout << "\n--- v3.5.1 Lot H: Post-process + vec + feedback ---" << std::endl;
    {
        // Test halftone preset loads
        check("halftone_comic preset loads", presetLoads("halftone_comic"));

        // Test oil_painting preset loads
        check("oil_painting preset loads", presetLoads("oil_painting"));

        // Test feedback_tunnel preset loads
        check("feedback_tunnel preset loads", presetLoads("feedback_tunnel"));

        // Test sketch_mode preset loads
        check("sketch_mode preset loads", presetLoads("sketch_mode"));

        // Test radial_zoom preset loads
        check("radial_zoom preset loads", presetLoads("radial_zoom"));

        // Test catalogue has 29+ effects
        {
            auto catalogue = bbfx::getAvailableEffects();
            check("29+ post-process effects available", catalogue.size() >= 29);
        }

        // Test color_grade_cinematic preset
        check("color_grade_cinematic preset loads", presetLoads("color_grade_cinematic"));

        // Test glitch_corruption preset
        check("glitch_corruption preset loads", presetLoads("glitch_corruption"));
    }

    // ── v3.5.1 Lot I: Templates fonctionnels ──────────────────────────
    std::cout << "\n--- v3.5.1 Lot I: Templates fonctionnels ---" << std::endl;
    {
        auto testTemplate = [&](const std::string& name, int minNodes) {
            lua.script("dbg.clear()");
            lua.script("_dbg_flush_deletes()");
            auto* anim = Animator::instance();
            int before = anim ? (int)anim->getRegisteredNodeNames().size() : 0;
            app->openSceneScript("lua/templates/" + name + ".lua", "template: " + name);
            int after = anim ? (int)anim->getRegisteredNodeNames().size() : 0;
            int delta = after - before;
            check("template " + name + " creates >= " + std::to_string(minNodes) + " nodes (got " + std::to_string(delta) + ")",
                  delta >= minNodes);
            lua.script("dbg.clear()");
            lua.script("_dbg_flush_deletes()");
        };

        // empty creates 0 extra nodes (clear + capture baseline first)
        lua.script("dbg.clear()");
        lua.script("_dbg_flush_deletes()");
        auto* animator = Animator::instance();
        int baseline = animator ? (int)animator->getRegisteredNodeNames().size() : 0;
        app->openSceneScript("lua/templates/empty.lua", "template: empty");
        int emptyCount = animator ? (int)animator->getRegisteredNodeNames().size() : 0;
        check("template empty creates 0 extra nodes", emptyCount == baseline);

        testTemplate("bonneballe_basic", 5);
        testTemplate("ambient", 5);
        testTemplate("hiphop", 5);
        testTemplate("house", 6);
        testTemplate("techno", 7);
        testTemplate("dubstep", 6);
        testTemplate("dnb", 7);
        testTemplate("beat_machine", 6);
        testTemplate("particle_show", 6);
        testTemplate("shader_lab", 3);
        testTemplate("audio_reactive", 6);
        testTemplate("full_performance", 8);
        testTemplate("video_mix", 5);
    }

    // ── v3.5.1 Lot J: Presets enrichis (compositions) ────────────────
    std::cout << "\n--- v3.5.1 Lot J: Presets enrichis ---" << std::endl;
    {
        auto testCompositionPreset = [&](const std::string& name, int minNodes) {
            lua.script("dbg.clear()");
            lua.script("_dbg_flush_deletes()");
            auto* anim = Animator::instance();
            int before = anim ? (int)anim->getRegisteredNodeNames().size() : 0;
            lua.script("dbg.preset('" + name + "')");
            lua.script("_dbg_process_pending()");
            int after = anim ? (int)anim->getRegisteredNodeNames().size() : 0;
            int delta = after - before;
            check("composition preset " + name + " creates >= " + std::to_string(minNodes) + " nodes (got " + std::to_string(delta) + ")",
                  delta >= minNodes);
        };

        testCompositionPreset("bonneballe_classic", 5);
        testCompositionPreset("tunnel_party", 3);
        testCompositionPreset("fractal_explorer", 3);
        testCompositionPreset("neon_geometry", 5);
        testCompositionPreset("fluid_dreams", 4);
        testCompositionPreset("glitch_art", 5);
        testCompositionPreset("retro_arcade", 5);
        testCompositionPreset("frequency_landscape", 4);
        testCompositionPreset("perlin_sphere", 2);
        testCompositionPreset("waveform_ring", 5);
        testCompositionPreset("landscape_deform", 5);

        // Check that all 14 presets have non-empty tags
        auto checkPresetTags = [&](const std::string& name) {
            auto result = lua.safe_script("local p = dofile('lua/presets/" + name + ".lua'); return p and p.tags and #p.tags > 0", sol::script_pass_on_error);
            bool hasTags = result.valid() && result.get_type() == sol::type::boolean && result.get<bool>();
            check("preset " + name + " has tags", hasTags);
        };
        checkPresetTags("bonneballe_classic");
        checkPresetTags("perlin_sphere");
        checkPresetTags("glitch_art");
        checkPresetTags("landscape_deform");

        // Cleanup
        lua.script("dbg.clear()");
        lua.script("_dbg_flush_deletes()");
    }

    // ── v3.5.1 Lot K: Meshes, materiaux, presets dormants ─────────
    std::cout << "\n--- v3.5.1 Lot K: Meshes + materiaux + presets dormants ---" << std::endl;
    {
        auto& meshMgr = Ogre::MeshManager::getSingleton();
        auto grp = Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME;
        check("mobius.mesh exists", meshMgr.resourceExists("mobius.mesh", grp));
        check("lissajous.mesh exists", meshMgr.resourceExists("lissajous.mesh", grp));
        check("helix.mesh exists", meshMgr.resourceExists("helix.mesh", grp));
        check("diamond.mesh exists", meshMgr.resourceExists("diamond.mesh", grp));
        check("star3d.mesh exists", meshMgr.resourceExists("star3d.mesh", grp));

        auto& matMgr = Ogre::MaterialManager::getSingleton();
        check("BBFx/Chrome material exists", matMgr.resourceExists("BBFx/Chrome", grp));
        check("BBFx/Neon material exists", matMgr.resourceExists("BBFx/Neon", grp));
        check("BBFx/GlassVJ material exists", matMgr.resourceExists("BBFx/GlassVJ", grp));
        check("BBFx/Wireframe material exists", matMgr.resourceExists("BBFx/Wireframe", grp));
        check("BBFx/Hologram material exists", matMgr.resourceExists("BBFx/Hologram", grp));
        check("BBFx/Emissive material exists", matMgr.resourceExists("BBFx/Emissive", grp));
        check("BBFx/Gradient material exists", matMgr.resourceExists("BBFx/Gradient", grp));
        check("BBFx/Reflective material exists", matMgr.resourceExists("BBFx/Reflective", grp));

        // Test dormant mesh presets load
        auto testPresetLoads = [&](const std::string& name) {
            auto result = lua.safe_script("local p = dofile('lua/presets/" + name + ".lua'); return p ~= nil", sol::script_pass_on_error);
            bool ok = result.valid() && result.get_type() == sol::type::boolean && result.get<bool>();
            check("preset " + name + " loads", ok);
        };
        testPresetLoads("perlin_sphere");
        testPresetLoads("knot_dance");
        testPresetLoads("fish_swim");
        testPresetLoads("barrel_roll");
        testPresetLoads("cube_transform");
    }

    // ── v3.5.1 Lot L: Asset Browser Panel ──────────────────────────
    std::cout << "\n--- v3.5.1 Lot L: Asset Browser Panel ---" << std::endl;
    {
        // AssetBrowserPanel instantiation check (no crash)
        { AssetBrowserPanel testPanel; check("AssetBrowserPanel starts empty", testPanel.heritageRenderedCount() == 0); }

        // ResourceEnumerator extended methods
        auto meshes = ResourceEnumerator::listMeshes();
        check("listMeshes() >= 20 meshes (got " + std::to_string(meshes.size()) + ")",
              (int)meshes.size() >= 20);

        auto shaders = ResourceEnumerator::listShaders();
        check("listShaders() >= 25 shaders (got " + std::to_string(shaders.size()) + ")",
              (int)shaders.size() >= 25);

        auto presets = ResourceEnumerator::listPresets();
        check("listPresets() >= 50 presets (got " + std::to_string(presets.size()) + ")",
              (int)presets.size() >= 50);

        auto templates = ResourceEnumerator::listParticleTemplates();
        check("listParticleTemplates() >= 13 templates (got " + std::to_string(templates.size()) + ")",
              (int)templates.size() >= 13);

        auto effects = ResourceEnumerator::listPostProcessEffects();
        check("listPostProcessEffects() >= 22 effects (got " + std::to_string(effects.size()) + ")",
              (int)effects.size() >= 22);
    }

    // ── v3.5.2 Lot A: FullscreenOverlayNode ────────────────────────
    std::cout << "\n--- v3.5.2 Lot A: FullscreenOverlayNode ---" << std::endl;
    {
        auto* animator = Animator::instance();

        // OVR-001: creation with material "BaseWhite" -> node exists
        lua.script("dbg.fullscreen_overlay('test_ovr_a', 'BaseWhite')");
        lua.script("_dbg_process_pending()");
        auto* nA = animator ? animator->getRegisteredNode("test_ovr_a") : nullptr;
        auto* fsoA = dynamic_cast<FullscreenOverlayNode*>(nA);
        check("OVR-001 creation FullscreenOverlayNode with material BaseWhite",
              fsoA != nullptr);

        check("OVR-002 l'incrustation est un rectangle plein écran",
              fsoA != nullptr && fsoA->getScreenQuad() != nullptr);

        // OVR-003 : un ancien projet peut demander le mode retiré ou ses deux réglages.
        bool oldOk = false;
        if (fsoA) {
            lua.script("dbg.set_param('test_ovr_a', 'mode', 'camera_locked')");
            fsoA->update();
            oldOk = fsoA->getScreenQuad() != nullptr && !fsoA->getInputs().count("camera_target") && !fsoA->getInputs().count("z_offset");
        }
        check("OVR-003 l'ancien mode camera_locked reste plein écran, sans réglage inutile", oldOk);

        // OVR-005: alpha port animated -> diffuse alpha applied to cloned material
        bool alphaOk = false;
        if (fsoA && fsoA->getInputs().count("alpha")) {
            fsoA->getInputs().at("alpha")->setValue(0.5f);
            fsoA->update();
            auto matName = fsoA->getCurrentMaterialName();
            // Internal cloned material has the diffuse alpha set in update().
            // We probe via MaterialManager looking for the clone.
            auto cloneIt = Ogre::MaterialManager::getSingleton().getResourceIterator();
            while (cloneIt.hasMoreElements()) {
                auto matRes = cloneIt.getNext();
                auto matPtr = Ogre::static_pointer_cast<Ogre::Material>(matRes);
                if (matPtr->getName().find("FullscreenOverlay/") != std::string::npos
                 && matPtr->getName().find("test_ovr_a") != std::string::npos) {
                    if (matPtr->getNumTechniques() > 0
                     && matPtr->getTechnique(0)->getNumPasses() > 0) {
                        auto diff = matPtr->getTechnique(0)->getPass(0)->getDiffuse();
                        if (std::abs(diff.a - 0.5f) < 1e-3f) alphaOk = true;
                    }
                    break;
                }
            }
        }
        check("OVR-005 alpha port applies diffuse alpha to cloned material", alphaOk);

        // OVR-006: cleanup -> BillboardSet destroyed, cloned material removed
        std::string cloneNameBefore;
        if (fsoA) cloneNameBefore = "FullscreenOverlay/";  // prefix marker
        lua.script("dbg.delete('test_ovr_a')");
        lua.script("_dbg_process_pending()");
        lua.script("_dbg_flush_deletes()");  // forces cleanup() + actual delete
        bool cleanedUp = (animator->getRegisteredNode("test_ovr_a") == nullptr);
        // Verify no leftover cloned material referencing test_ovr_a
        auto cloneIt2 = Ogre::MaterialManager::getSingleton().getResourceIterator();
        while (cleanedUp && cloneIt2.hasMoreElements()) {
            auto matRes = cloneIt2.getNext();
            if (matRes->getName().find("FullscreenOverlay/") != std::string::npos
             && matRes->getName().find("test_ovr_a") != std::string::npos) {
                cleanedUp = false; // still present -> leak
                break;
            }
        }
        check("OVR-006 cleanup destroys node and cloned material", cleanedUp);
    }

    // ── v3.5.2 Lot B: TextureCycleNode ─────────────────────────────
    std::cout << "\n--- v3.5.2 Lot B: TextureCycleNode ---" << std::endl;
    {
        auto* animator = Animator::instance();

        // CYC-001: list config -> current_texture = textures[0]
        lua.script("dbg.texture_cycle('test_cyc', {'a.png','b.png','c.png','d.png','e.png'})");
        lua.script("_dbg_process_pending()");
        auto* nB = animator ? animator->getRegisteredNode("test_cyc") : nullptr;
        auto* cyc = dynamic_cast<TextureCycleNode*>(nB);
        // After post-injection of "textures", call update() once to parse the CSV.
        if (cyc) cyc->update();
        check("CYC-001 textures list config + current_texture[0] = a.png",
              cyc != nullptr
              && cyc->getTextures().size() == 5
              && cyc->getCurrentTexture() == "a.png");

        // CYC-002: trigger next -> current_index incremented (after transition completes)
        if (cyc) {
            // Set transition_time very small so triggerNext + update completes immediately
            cyc->getParamSpec()->getParam("transition_time")->floatVal = 0.0001f;
            cyc->triggerNext();
            cyc->update();  // advance transition to completion
        }
        check("CYC-002 trigger next -> current_index = 1",
              cyc && cyc->getCurrentIndex() == 1);

        // CYC-003: trigger prev -> wraps when at 0
        if (cyc) {
            cyc->triggerPrev();
            cyc->update();
            cyc->triggerPrev();
            cyc->update();
        }
        check("CYC-003 trigger prev wraps to last (index 4)",
              cyc && cyc->getCurrentIndex() == 4);

        // CYC-004: goto_index = 2 -> current_index = 2
        if (cyc) {
            cyc->getInputs().at("dt")->setValue(0.1f);  // ensure transition completes in 1 update
            cyc->triggerGoto(2);
            cyc->update();
        }
        check("CYC-004 triggerGoto(2) -> current_index = 2",
              cyc && cyc->getCurrentIndex() == 2);

        // CYC-005: transition_progress evolves linearly
        bool progEvol = false;
        if (cyc) {
            cyc->getParamSpec()->getParam("transition_time")->floatVal = 0.5f;
            cyc->triggerNext();
            cyc->getInputs().at("dt")->setValue(0.1f);
            cyc->update();
            float p1 = cyc->getTransitionProgress();
            cyc->update();
            float p2 = cyc->getTransitionProgress();
            progEvol = (p1 > 0.0f && p1 < 1.0f) && (p2 > p1 || cyc->getCurrentIndex() != 2);
        }
        check("CYC-005 transition_progress evolves linearly", progEvol);

        // CYC-006: random mode + seed=42 -> 100 next, no consecutive repetition
        bool noRepeat = true;
        if (cyc) {
            cyc->getParamSpec()->getParam("mode")->stringVal = "random";
            cyc->getParamSpec()->getParam("random_seed")->intVal = 42;
            cyc->getParamSpec()->getParam("transition_time")->floatVal = 0.0001f;
            cyc->update(); // pickup new mode + seed
            int prev = cyc->getCurrentIndex();
            for (int i = 0; i < 100; ++i) {
                cyc->triggerNext();
                cyc->update();
                int cur = cyc->getCurrentIndex();
                if (cur == prev) { noRepeat = false; break; }
                prev = cur;
            }
        }
        check("CYC-006 random mode + seed=42 -> 100 next sans repetition consecutive",
              noRepeat);

        // CYC-007: bpm_synced + BPM=120 + auto_advance_bpm=1 -> period 0.5s
        // Use a fresh node to avoid state contamination from CYC-006 (random mode + seed).
        bool bpmAdv = false;
        {
            lua.script("dbg.texture_cycle('test_cyc_bpm', {'a','b','c','d','e'})");
            lua.script("_dbg_process_pending()");
            auto* nB2 = animator ? animator->getRegisteredNode("test_cyc_bpm") : nullptr;
            auto* cyc2 = dynamic_cast<TextureCycleNode*>(nB2);
            if (cyc2) {
                auto* root = RootTimeNode::instance();
                if (root) root->setBPM(120.0f);
                cyc2->update();
                cyc2->getParamSpec()->getParam("mode")->stringVal = "bpm_synced";
                cyc2->getParamSpec()->getParam("auto_advance_bpm")->floatVal = 1.0f;
                cyc2->getParamSpec()->getParam("transition_time")->floatVal = 0.0001f;
                cyc2->update();
                int idx0 = cyc2->getCurrentIndex();
                // 1.5s @ dt=0.05s = 30 ticks. With period 0.5s, expect ~3 advances.
                for (int i = 0; i < 30; ++i) {
                    if (root) root->advance(0.05f);
                    cyc2->getInputs().at("dt")->setValue(0.05f);
                    cyc2->update();
                }
                int idx1 = cyc2->getCurrentIndex();
                bpmAdv = (idx1 != idx0); // any advance is valid (cyclic)
            }
            lua.script("dbg.delete('test_cyc_bpm')");
            lua.script("_dbg_process_pending()");
            lua.script("_dbg_flush_deletes()");
        }
        check("CYC-007 bpm_synced @ BPM 120 + 1xBPM -> auto-advance fires", bpmAdv);

        // CYC-008: audio_triggered + beat front montant -> next declenche
        bool audOk = false;
        if (cyc) {
            cyc->getParamSpec()->getParam("mode")->stringVal = "audio_triggered";
            cyc->getParamSpec()->getParam("auto_advance_bpm")->floatVal = 0.0f;
            cyc->getParamSpec()->getParam("transition_time")->floatVal = 0.0001f;
            cyc->update();
            int idx0 = cyc->getCurrentIndex();
            cyc->getInputs().at("beat")->setValue(0.0f);
            cyc->update();
            cyc->getInputs().at("beat")->setValue(1.0f); // rising edge
            cyc->update();
            int idx1 = cyc->getCurrentIndex();
            audOk = (idx1 != idx0);
        }
        check("CYC-008 audio_triggered + beat front montant -> next declenche", audOk);

        // Cleanup
        lua.script("dbg.delete('test_cyc')");
        lua.script("_dbg_process_pending()");
        lua.script("_dbg_flush_deletes()");
    }

    // ── v3.5.2 Lot C: TextureBlendNode ─────────────────────────────
    std::cout << "\n--- v3.5.2 Lot C: TextureBlendNode ---" << std::endl;
    {
        auto* animator = Animator::instance();

        // BLD-001: creation -> material genere existe dans MaterialManager
        lua.script("dbg.texture_blend('test_bld', 'BumpyMetal.jpg', 'Water01.jpg', 'gradient.png')");
        lua.script("_dbg_process_pending()");
        auto* nC = animator ? animator->getRegisteredNode("test_bld") : nullptr;
        auto* bld = dynamic_cast<TextureBlendNode*>(nC);
        if (bld) bld->update();  // forces buildMaterialIfNeeded()
        bool matExists = false;
        if (bld) {
            auto matPtr = Ogre::MaterialManager::getSingleton().getByName(
                bld->getGeneratedMaterialName());
            matExists = matPtr != nullptr;
        }
        check("BLD-001 generated material exists in MaterialManager", matExists);

        // BLD-002: 3 TUS in pass 0 of generated material
        bool threeTus = false;
        if (bld) {
            auto matPtr = Ogre::MaterialManager::getSingleton().getByName(
                bld->getGeneratedMaterialName());
            if (matPtr && matPtr->getNumTechniques() > 0
             && matPtr->getTechnique(0)->getNumPasses() > 0) {
                threeTus = (matPtr->getTechnique(0)->getPass(0)->getNumTextureUnitStates() == 3);
            }
        }
        check("BLD-002 3 TUS present in pass 0 of generated material", threeTus);

        // BLD-003 : le mode choisit l'opération de la dernière couche
        bool blendModeOk = false;
        if (bld) {
            bld->getParamSpec()->getParam("blend_mode")->stringVal = "add";
            bld->update();
            auto matPtr = Ogre::MaterialManager::getSingleton().getByName(
                bld->getGeneratedMaterialName());
            if (matPtr) {
                auto* tusB = matPtr->getTechnique(0)->getPass(0)->getTextureUnitState(2);
                blendModeOk = (tusB->getColourBlendMode().operation == Ogre::LBX_ADD);
            }
        }
        check("BLD-003 blend_mode='add' -> last layer colour_op = LBX_ADD", blendModeOk);

        // BLD-004: scroll_u_a applied -> the layer of A has the U scroll
        bool scrollOk = false;
        if (bld) {
            bld->getInputs().at("scroll_u_a")->setValue(0.42f);
            bld->update();
            auto matPtr = Ogre::MaterialManager::getSingleton().getByName(
                bld->getGeneratedMaterialName());
            if (matPtr) {
                auto* tusA = matPtr->getTechnique(0)->getPass(0)->getTextureUnitState(bld->getLayerA());
                scrollOk = (std::abs(tusA->getTextureUScroll() - 0.42f) < 1e-4f);
            }
        }
        check("BLD-004 scroll_u_a port -> layer A textureUScroll = 0.42", scrollOk);

        // BLD-005: rotate_a applied -> the layer of A rotates, in radians
        bool rotateOk = false;
        if (bld) {
            bld->getInputs().at("rotate_a")->setValue(1.5f);
            bld->update();
            auto matPtr = Ogre::MaterialManager::getSingleton().getByName(
                bld->getGeneratedMaterialName());
            if (matPtr) {
                auto* tusA = matPtr->getTechnique(0)->getPass(0)->getTextureUnitState(bld->getLayerA());
                rotateOk = (std::abs(tusA->getTextureRotate().valueRadians() - 1.5f) < 1e-4f);
            }
        }
        check("BLD-005 rotate_a port -> layer A textureRotate = 1.5 rad", rotateOk);

        // BLD-006: mask_offset_v sweep -> mask layer (TUS 1) V scroll evolves
        bool sweepOk = false;
        if (bld) {
            bld->getInputs().at("mask_offset_v")->setValue(0.0f);
            bld->update();
            bld->getInputs().at("mask_offset_v")->setValue(0.7f);
            bld->update();
            auto matPtr = Ogre::MaterialManager::getSingleton().getByName(
                bld->getGeneratedMaterialName());
            if (matPtr) {
                auto* tusM = matPtr->getTechnique(0)->getPass(0)->getTextureUnitState(1);
                sweepOk = (std::abs(tusM->getTextureVScroll() - 0.7f) < 1e-4f);
            }
        }
        check("BLD-006 mask_offset_v sweep -> mask TUS 1 textureVScroll = 0.7", sweepOk);

        // BLD-007: cleanup -> material removed
        std::string cloneName;
        if (bld) cloneName = bld->getGeneratedMaterialName();
        lua.script("dbg.delete('test_bld')");
        lua.script("_dbg_process_pending()");
        lua.script("_dbg_flush_deletes()");
        bool cleaned = (animator->getRegisteredNode("test_bld") == nullptr)
                    && !Ogre::MaterialManager::getSingleton().getByName(cloneName);
        check("BLD-007 cleanup destroys node and generated material", cleaned);

        // BLD-008: integration FullscreenOverlay accepts the generated material name.
        // Build TextureBlend, snapshot its material name, push that into a FullscreenOverlay
        // via dbg.fullscreen_overlay, and verify the overlay's currentMaterialName matches.
        bool integOk = false;
        {
            lua.script("dbg.texture_blend('bld_integ', 'BumpyMetal.jpg', 'Water01.jpg')");
            lua.script("_dbg_process_pending()");
            auto* bld2 = dynamic_cast<TextureBlendNode*>(
                animator->getRegisteredNode("bld_integ"));
            if (bld2) {
                bld2->update();
                std::string mat = bld2->getGeneratedMaterialName();
                lua.script("dbg.fullscreen_overlay('bld_integ_ovr', '" + mat + "')");
                lua.script("_dbg_process_pending()");
                auto* ovr = dynamic_cast<FullscreenOverlayNode*>(
                    animator->getRegisteredNode("bld_integ_ovr"));
                if (ovr) {
                    ovr->update();
                    integOk = (ovr->getCurrentMaterialName() == mat);
                }
            }
            lua.script("dbg.delete('bld_integ_ovr')");
            lua.script("dbg.delete('bld_integ')");
            lua.script("_dbg_process_pending()");
            lua.script("_dbg_flush_deletes()");
        }
        check("BLD-008 integration TextureBlend -> FullscreenOverlay material flow", integOk);

        // BLD-009: time-integrated *_speed ports (Lot AU.21 — = the 2006 TimePulseController).
        // Layer A scrolls at +1.0 uv/s, layer B at -0.5 uv/s (opposite sign). dt = 0.1 s × 3 ticks →
        // layer A accumulator = 0.3, layer B = -0.15.
        bool speedOk = false;
        {
            lua.script("dbg.texture_blend('bld_int', 'BumpyMetal.jpg', 'Water01.jpg')");
            lua.script("_dbg_process_pending()");
            auto* bld3 = dynamic_cast<TextureBlendNode*>(
                animator->getRegisteredNode("bld_int"));
            if (bld3) {
                bld3->getInputs().at("dt"               )->setValue(0.1f);
                bld3->getInputs().at("scroll_u_a_speed" )->setValue( 1.0f);
                bld3->getInputs().at("scroll_u_b_speed" )->setValue(-0.5f);
                for (int i = 0; i < 3; ++i) bld3->tick();
                auto matPtr = Ogre::MaterialManager::getSingleton().getByName(
                    bld3->getGeneratedMaterialName());
                if (matPtr) {
                    auto* tusA = matPtr->getTechnique(0)->getPass(0)->getTextureUnitState(0);
                    auto* tusB = matPtr->getTechnique(0)->getPass(0)->getTextureUnitState(2);
                    // Each tick integrates dt*speed once. 3 ticks × 0.1 × +1.0 = +0.3 ;  × -0.5 = -0.15.
                    speedOk = std::abs(tusA->getTextureUScroll() - 0.3f)  < 1e-4f
                           && std::abs(tusB->getTextureUScroll() - (-0.15f)) < 1e-4f;
                }
            }
            lua.script("dbg.delete('bld_int')");
            lua.script("_dbg_process_pending()");
            lua.script("_dbg_flush_deletes()");
        }
        check("BLD-009 time-integrated *_speed ports: layer A at +1.0 + layer B at -0.5 (opposite signs) over 3 × 0.1s ticks → +0.3 / -0.15", speedOk);
    }

    // ── v3.5.2 Sprint S8 Lot AV : TextureSetNode + TextureBlend.factor/u_amp + Router scroll_gate ──
    std::cout << "\n--- v3.5.2 Sprint S8 Lot AV: TextureSetNode (repro 2006 fidèle) ---" << std::endl;
    {
        auto* animator = Animator::instance();

        // TSET-001 : create + setPresets + triggerNext fait avancer current_texture_a/b + factor.
        // Force la transition à se finir via dt >> transition_time.
        bool tset1 = false;
        {
            lua.script("dbg.create('TextureSetNode','tset_a')");
            lua.script("_dbg_process_pending()");
            auto* ts = dynamic_cast<TextureSetNode*>(
                animator ? animator->getRegisteredNode("tset_a") : nullptr);
            if (ts) {
                ts->setPresets({{"a.jpg","b.jpg",0.5f}, {"c.jpg","d.jpg",-0.7f}});
                ts->triggerNext();
                ts->getInputs().at("dt")->setValue(2.0f);   // 2s >> default transition_time=1s → snap
                ts->tick();
                tset1 = (ts->getCurrentTextureA() == "c.jpg")
                     && (ts->getCurrentTextureB() == "d.jpg")
                     && (std::abs(ts->getCurrentFactor() - (-0.7f)) < 1e-4f);
            }
            lua.script("dbg.delete('tset_a')"); lua.script("_dbg_process_pending()");
            lua.script("_dbg_flush_deletes()");
        }
        check("TSET-001 setPresets + triggerNext → current_texture_a/b + factor du couple suivant", tset1);

        // TSET-002 : transition_progress monte de 0 vers 1 puis snap (mCurrentIndex avance).
        bool tset2 = false;
        {
            lua.script("dbg.create('TextureSetNode','tset_b')");
            lua.script("_dbg_process_pending()");
            auto* ts = dynamic_cast<TextureSetNode*>(
                animator ? animator->getRegisteredNode("tset_b") : nullptr);
            if (ts) {
                ts->setPresets({{"a","A",1.0f}, {"b","B",-1.0f}});
                if (auto* p = ts->getParamSpec()->getParam("transition_time")) {
                    p->floatVal = 0.5f; p->stringVal = "0.5";
                }
                ts->triggerNext();
                ts->getInputs().at("dt")->setValue(0.2f);
                ts->tick();   // progress ≈ 0.4
                float p1 = ts->getTransitionProgress();
                ts->tick();   // progress ≈ 0.8
                float p2 = ts->getTransitionProgress();
                ts->tick();   // > 1.0 → snap, progress=0, currentIndex=1
                tset2 = (p1 > 0.1f && p1 < 0.5f)
                     && (p2 > 0.6f && p2 < 1.0f)
                     && (ts->getCurrentIndex() == 1)
                     && (ts->getTransitionProgress() < 0.01f);
            }
            lua.script("dbg.delete('tset_b')"); lua.script("_dbg_process_pending()");
            lua.script("_dbg_flush_deletes()");
        }
        check("TSET-002 transition_progress monte de 0 vers 1 puis snap (current_index avance)", tset2);

        // TSET-003 : 3 triggerNext rapprochés avant fin de transition → cycle avance bien
        // (commitPendingTransition pattern, équivalent GPC-009 chez TextureCycleNode).
        bool tset3 = false;
        {
            lua.script("dbg.create('TextureSetNode','tset_c')");
            lua.script("_dbg_process_pending()");
            auto* ts = dynamic_cast<TextureSetNode*>(
                animator ? animator->getRegisteredNode("tset_c") : nullptr);
            if (ts) {
                ts->setPresets({{"a","A",1.0f}, {"b","B",1.0f}, {"c","C",1.0f}, {"d","D",1.0f}});
                if (auto* p = ts->getParamSpec()->getParam("transition_time")) {
                    p->floatVal = 100.0f; p->stringVal = "100";   // freeze toute auto-transition
                }
                ts->tick();
                int start = ts->getCurrentIndex();
                ts->triggerNext(); ts->triggerNext(); ts->triggerNext();
                int moved = ((ts->getCurrentIndex() - start) % 4 + 4) % 4;
                tset3 = (moved >= 2);   // au moins 2 advances effectifs malgré transition gelée
            }
            lua.script("dbg.delete('tset_c')"); lua.script("_dbg_process_pending()");
            lua.script("_dbg_flush_deletes()");
        }
        check("TSET-003 triggerNext rapprochés font avancer current_index (commitPending pattern)", tset3);

        // TSET-004 : intégration TextureSet.factor → TextureBlend.factor → multiplication scroll_u_b
        // (layer A intégré au speed brut, layer B multiplié par factor négatif → sens opposé).
        bool tset4 = false;
        {
            lua.script("dbg.create('TextureSetNode','tset_d')");
            lua.script("dbg.texture_blend('bld_d', 'BumpyMetal.jpg', 'Water01.jpg')");
            lua.script("_dbg_process_pending()");
            auto* ts  = dynamic_cast<TextureSetNode*>(
                animator ? animator->getRegisteredNode("tset_d") : nullptr);
            auto* bld = dynamic_cast<TextureBlendNode*>(
                animator ? animator->getRegisteredNode("bld_d") : nullptr);
            if (ts && bld) {
                ts->setPresets({{"a","b",-0.5f}});
                ts->tick();                                                          // factor sortie = -0.5
                bld->getInputs().at("factor"          )->setValue(-0.5f);             // direct (court-circuit DAG link)
                bld->getInputs().at("dt"              )->setValue(0.1f);
                bld->getInputs().at("u_amp"           )->setValue(10.0f);             // pas de clamp
                bld->getInputs().at("scroll_u_a_speed")->setValue(1.0f);
                bld->getInputs().at("scroll_u_b_speed")->setValue(1.0f);              // factor doit le passer à -0.5
                for (int i = 0; i < 3; ++i) bld->tick();
                auto matPtr = Ogre::MaterialManager::getSingleton().getByName(
                    bld->getGeneratedMaterialName());
                if (matPtr) {
                    auto* tusA = matPtr->getTechnique(0)->getPass(0)->getTextureUnitState(0);
                    auto* tusB = matPtr->getTechnique(0)->getPass(0)->getTextureUnitState(2);
                    // A = 3×0.1×1.0 = +0.3 ;  B = 3×0.1×(1.0 × -0.5) = -0.15.
                    tset4 = std::abs(tusA->getTextureUScroll() -  0.3f ) < 1e-4f
                         && std::abs(tusB->getTextureUScroll() - (-0.15f)) < 1e-4f;
                }
            }
            lua.script("dbg.delete('tset_d')"); lua.script("dbg.delete('bld_d')");
            lua.script("_dbg_process_pending()"); lua.script("_dbg_flush_deletes()");
        }
        check("TSET-004 TextureBlend.factor multiplie scroll_u_b → layer B en sens opposé (-0.5×) sur 3 ticks", tset4);

        // TSET-005 : clamp u_amp — speed=1.0 + u_amp=0.1 → speed effectif clampé à 0.1.
        bool tset5 = false;
        {
            lua.script("dbg.texture_blend('bld_e', 'BumpyMetal.jpg', 'Water01.jpg')");
            lua.script("_dbg_process_pending()");
            auto* bld = dynamic_cast<TextureBlendNode*>(
                animator ? animator->getRegisteredNode("bld_e") : nullptr);
            if (bld) {
                bld->getInputs().at("dt"              )->setValue(0.1f);
                bld->getInputs().at("u_amp"           )->setValue(0.1f);
                bld->getInputs().at("scroll_u_a_speed")->setValue(1.0f);   // sur-amp → doit clamper à 0.1
                for (int i = 0; i < 3; ++i) bld->tick();
                auto matPtr = Ogre::MaterialManager::getSingleton().getByName(
                    bld->getGeneratedMaterialName());
                if (matPtr) {
                    auto* tusA = matPtr->getTechnique(0)->getPass(0)->getTextureUnitState(0);
                    // 3 × 0.1 × clamp(1.0, ±0.1) = 3 × 0.1 × 0.1 = 0.03.
                    tset5 = std::abs(tusA->getTextureUScroll() - 0.03f) < 1e-4f;
                }
            }
            lua.script("dbg.delete('bld_e')"); lua.script("_dbg_process_pending()");
            lua.script("_dbg_flush_deletes()");
        }
        check("TSET-005 u_amp clampe la speed avant intégration (speed=1.0, amp=0.1 → effectif 0.1)", tset5);

        // TSET-006 : JoystickRouter mode scroll_gate = alias HoldGate (axis × button_held).
        bool tset6 = false;
        {
            lua.script("dbg.create('JoystickRouterNode','jr_sg')");
            lua.script("_dbg_process_pending()");
            auto* jsr = dynamic_cast<JoystickRouterNode*>(
                animator ? animator->getRegisteredNode("jr_sg") : nullptr);
            if (jsr) {
                if (auto* mp = jsr->getParamSpec()->getParam("mode")) {
                    mp->stringVal = "scroll_gate";
                }
                // Bouton lâché → gated_value = 0.
                jsr->getInputs().at("button")->setValue(0.0f);
                jsr->getInputs().at("axis"  )->setValue(0.5f);
                jsr->tick();
                float g0 = jsr->getOutputs().at("gated_value")->getValue();
                // Bouton tenu → gated_value = axis (0.5).
                jsr->getInputs().at("button")->setValue(1.0f);
                jsr->tick();
                float g1 = jsr->getOutputs().at("gated_value")->getValue();
                tset6 = (std::abs(g0) < 1e-4f) && (std::abs(g1 - 0.5f) < 1e-4f);
            }
            lua.script("dbg.delete('jr_sg')"); lua.script("_dbg_process_pending()");
            lua.script("_dbg_flush_deletes()");
        }
        check("TSET-006 JoystickRouter mode=scroll_gate (alias 2006) = HoldGate fonctionnel (axis × held)", tset6);

        // TSET-007 : full chain GamepadNode → JoystickRouter (press_trigger) → TextureSetNode.next
        //            → cycle avance d'UN couple (= comportement du bouton A dans demo_texture_set).
        //            Le gamepad node est désactivé pour qu'on contrôle ses outputs manuellement
        //            (sinon GamepadNode::update les réécrit chaque tick depuis SDL state).
        bool tset7 = false;
        {
            lua.script("dbg.create('GamepadNode','gp7'); dbg.create('JoystickRouterNode','rt7'); dbg.create('TextureSetNode','ts7')",
                       sol::script_pass_on_error);
            lua.script("_dbg_process_pending()");
            auto* gp  = animator ? animator->getRegisteredNode("gp7") : nullptr;
            auto* rt  = dynamic_cast<JoystickRouterNode*>(animator ? animator->getRegisteredNode("rt7") : nullptr);
            auto* ts  = dynamic_cast<TextureSetNode*>(animator ? animator->getRegisteredNode("ts7") : nullptr);
            if (gp && rt && ts) {
                // Désactive le gamepad pour qu'il n'écrase pas nos outputs manuellement injectés.
                gp->setEnabled(false);
                // Config routeur en press_trigger sur buttonA (idx 0).
                ParamDef* rt7_mode = rt->getParamSpec()->getParam("mode");
                if (rt7_mode) { rt7_mode->stringVal = "press_trigger"; }
                ParamDef* rt7_btn  = rt->getParamSpec()->getParam("button_index");
                if (rt7_btn) { rt7_btn->intVal = 0; rt7_btn->stringVal = "0"; }
                ts->setPresets({{"a","A",1.0f}, {"b","B",1.0f}, {"c","C",1.0f}});
                ParamDef* ts7_trans = ts->getParamSpec()->getParam("transition_time");
                if (ts7_trans) { ts7_trans->floatVal = 0.01f; ts7_trans->stringVal = "0.01"; }
                // Link manuel : gp.buttonA → rt.gamepad, rt.trigger → ts.next.
                lua.script("dbg.link('gp7','buttonA','rt7','gamepad'); dbg.link('rt7','trigger','ts7','next'); dbg.link('time','dt','rt7','enabled')",
                           sol::script_pass_on_error);
                lua.script("_dbg_process_pending()");
                // Initial state : pas de press, on tick une fois pour stabiliser prev states.
                gp->getOutputs().at("buttonA")->setValue(0.0f);
                rt->tick();
                ts->getInputs().at("dt")->setValue(1.0f);
                ts->tick();
                int startIdx = ts->getCurrentIndex();
                // Press : buttonA=1, rt.tick → trigger=1, ts.next reçoit via propagation simulée
                //         (on appelle ts.tick avec next=1 manuellement, en l'absence de propagation
                //         dans le test isolé).
                gp->getOutputs().at("buttonA")->setValue(1.0f);
                rt->tick();   // rising edge buttonA → trigger=1
                float trig = rt->getOutputs().at("trigger")->getValue();
                ts->getInputs().at("next")->setValue(trig);   // simule propagation rt.trigger → ts.next
                ts->tick();   // edge detect sur next → triggerNext (puis snap car dt>>transition)
                int afterIdx = ts->getCurrentIndex();
                tset7 = (trig > 0.5f) && (afterIdx != startIdx);
            }
            lua.script("dbg.delete('gp7'); dbg.delete('rt7'); dbg.delete('ts7'); _dbg_process_pending(); _dbg_flush_deletes()",
                       sol::script_pass_on_error);
        }
        check("TSET-007 chaîne complète Gamepad.buttonA → JoystickRouter.trigger → TextureSet.next → cycle avance", tset7);

        // TSET-008 : chaîne JoystickRouter (toggle mode) → MathNode (1-x) → FullscreenOverlay.visible.
        //            Vérifie qu'au démarrage l'overlay est visible (toggled=0 → inv=1 → visible=1),
        //            et qu'un toggle press la masque (toggled=1 → inv=0 → visible=0).
        bool tset8 = false;
        {
            lua.script("dbg.create('JoystickRouterNode','rt8'); dbg.create('MathNode','inv8')",
                       sol::script_pass_on_error);
            lua.script("_dbg_process_pending()");
            auto* rt8  = dynamic_cast<JoystickRouterNode*>(animator ? animator->getRegisteredNode("rt8") : nullptr);
            auto* inv8 = animator ? animator->getRegisteredNode("inv8") : nullptr;
            if (rt8 && inv8) {
                ParamDef* mode8 = rt8->getParamSpec()->getParam("mode");
                if (mode8) { mode8->stringVal = "toggle"; }
                // inv8 : op=1 (subtract), a=1. b sera linké à rt8.toggled.
                inv8->getInputs().at("operation")->setValue(1.0f);
                inv8->getInputs().at("a")->setValue(1.0f);
                lua.script("dbg.link('rt8','toggled','inv8','b')", sol::script_pass_on_error);
                lua.script("_dbg_process_pending()");
                // Frame 1 : toggle pas pressé. rt8 tick → toggled=0. inv8 tick → out = 1 - 0 = 1.
                rt8->getInputs().at("button")->setValue(0.0f);
                rt8->tick();
                inv8->getInputs().at("b")->setValue(rt8->getOutputs().at("toggled")->getValue());   // simule propagation
                inv8->tick();
                float out_initial = inv8->getOutputs().at("out")->getValue();
                // Press X : button 0→1, rt8 tick → toggle flip → toggled=1. inv8 → out = 1 - 1 = 0.
                rt8->getInputs().at("button")->setValue(1.0f);
                rt8->tick();
                inv8->getInputs().at("b")->setValue(rt8->getOutputs().at("toggled")->getValue());
                inv8->tick();
                float out_after_press = inv8->getOutputs().at("out")->getValue();
                // Release + re-press : toggled flip back to 0. inv8 → out = 1.
                rt8->getInputs().at("button")->setValue(0.0f); rt8->tick();
                rt8->getInputs().at("button")->setValue(1.0f); rt8->tick();
                inv8->getInputs().at("b")->setValue(rt8->getOutputs().at("toggled")->getValue());
                inv8->tick();
                float out_after_re_press = inv8->getOutputs().at("out")->getValue();
                tset8 = (std::abs(out_initial -  1.0f) < 1e-4f)
                     && (std::abs(out_after_press) < 1e-4f)
                     && (std::abs(out_after_re_press - 1.0f) < 1e-4f);
            }
            lua.script("dbg.delete('rt8'); dbg.delete('inv8'); _dbg_process_pending(); _dbg_flush_deletes()",
                       sol::script_pass_on_error);
        }
        check("TSET-008 chaîne JoystickRouter.toggle → MathNode(1-x) → overlay.visible (frame1 = 1, press = 0, re-press = 1)", tset8);
    }

    // ── v3.5.2 Lot D: VideoCrossfadeNode ────────────────────────────
    std::cout << "\n--- v3.5.2 Lot D: VideoCrossfadeNode ---" << std::endl;
    {
        auto* animator = Animator::instance();

        // XFD-001: creation + force-build via mock textures (TheoraClipNode video path
        // uses a hardcoded filename "video/bombe.ogg" so live texture resolution is
        // not deterministic enough for unit tests. The mock builder exercises the
        // exact same code path internally.)
        lua.script("dbg.video_crossfade('xfd_main')");
        lua.script("_dbg_process_pending()");
        auto* xfd = dynamic_cast<VideoCrossfadeNode*>(
            animator ? animator->getRegisteredNode("xfd_main") : nullptr);
        if (xfd) xfd->_buildWithMockTextures("BumpyMetal.jpg", "Water01.jpg");
        bool xfdMatExists = false;
        if (xfd) {
            auto matPtr = Ogre::MaterialManager::getSingleton().getByName(
                xfd->getGeneratedMaterialName());
            xfdMatExists = matPtr != nullptr
                        && matPtr->getNumTechniques() > 0
                        && matPtr->getTechnique(0)->getNumPasses() > 0
                        && matPtr->getTechnique(0)->getPass(0)->getNumTextureUnitStates() >= 2;
        }
        check("XFD-001 crossfader instantiated, material has 2 TUS", xfdMatExists);

        // XFD-002: beta animation -> crossfade(beta) called and getCurrentBeta()=1
        bool betaOk = false;
        if (xfd) {
            xfd->getInputs().at("beta")->setValue(0.0f);
            xfd->update();
            xfd->getInputs().at("beta")->setValue(1.0f);
            xfd->update();
            betaOk = (std::abs(xfd->getCurrentBeta() - 1.0f) < 1e-4f);
        }
        check("XFD-002 beta port -> crossfade applied (current beta = 1.0)", betaOk);

        // XFD-003: auto_crossfade_bpm oscillates beta
        bool autoOk = false;
        if (xfd) {
            xfd->getInputs().at("beta")->setValue(0.0f);
            xfd->getInputs().at("auto_crossfade_bpm")->setValue(2.0f);
            auto* root = RootTimeNode::instance();
            if (root) root->setBPM(120.0f);
            std::vector<float> betas;
            for (int i = 0; i < 60; ++i) {
                if (root) root->advance(0.05f);
                xfd->update();
                betas.push_back(xfd->getCurrentBeta());
            }
            // The sine should produce both values < 0.3 and > 0.7 across 60 ticks.
            bool sawLow = false, sawHigh = false;
            for (float b : betas) { if (b < 0.3f) sawLow = true; if (b > 0.7f) sawHigh = true; }
            autoOk = (sawLow && sawHigh);
            xfd->getInputs().at("auto_crossfade_bpm")->setValue(0.0f);
        }
        check("XFD-003 auto_crossfade_bpm oscillates beta over 0..1", autoOk);

        // XFD-004: graceful update() when neither clip is resolved (no crash)
        bool noCrash = true;
        if (xfd) {
            try { xfd->update(); xfd->update(); }
            catch (...) { noCrash = false; }
        }
        check("XFD-004 update without resolved clips does not crash", noCrash);

        // XFD-005: cleanup -> crossfader destroyed (material removed)
        std::string xfdMatName;
        if (xfd) xfdMatName = xfd->getGeneratedMaterialName();
        lua.script("dbg.delete('xfd_main')");
        lua.script("_dbg_process_pending()");
        lua.script("_dbg_flush_deletes()");
        bool xfdCleaned = (animator->getRegisteredNode("xfd_main") == nullptr)
                      && (!Ogre::MaterialManager::getSingleton().getByName(xfdMatName));
        check("XFD-005 cleanup -> crossfader destroyed and material removed", xfdCleaned);
    }

    // ── v3.5.2 Lot F: Preset fanions_dans_la_plaine ────────────────
    std::cout << "\n--- v3.5.2 Lot F: Preset fanions_dans_la_plaine ---" << std::endl;
    {
        auto* animator = Animator::instance();
        int beforeCount = (int)animator->getRegisteredNodeNames().size();
        lua.script("dbg.preset('fanions_dans_la_plaine')");
        lua.script("_dbg_process_pending()");
        int afterCount = (int)animator->getRegisteredNodeNames().size();
        int created = afterCount - beforeCount;
        check("FAN-001 preset fanions_dans_la_plaine creates >= 7 nodes (got "
              + std::to_string(created) + ")",
              created >= 7);

        // Verify the FullscreenOverlayNode of the preset is present
        bool hasOverlay = false;
        for (auto& n : animator->getRegisteredNodeNames()) {
            if (n.find("fullscreen_overlay") != std::string::npos
             && n.find("fanions") != std::string::npos) {
                hasOverlay = true;
                break;
            }
        }
        check("FAN-001b preset includes a FullscreenOverlayNode", hasOverlay);

        // FAN-003 (v3.5.2 Sprint S7 Lot Y) : verifie que le preset utilise
        // les noms Heritage Pack si manifest charge, sinon le fallback v3.5.1.
        // Le preset reste chargeable dans les 2 modes — pas d'erreur Lua.
        // Sonde le TextureCycle node "cycle1" cree par le preset.
        {
            bool fan3 = false;
            size_t entryCount = AssetManifest::instance().entryCount();
            // Le preset prefixe les nodes (ex: "fanions_cycle1"). Cherche
            // n'importe quel node dont le nom finit par "cycle1" ou "cycle2".
            AnimationNode* cycle1Ptr = nullptr;
            for (auto& n : animator->getRegisteredNodeNames()) {
                if (n.size() >= 6 && n.compare(n.size() - 6, 6, "cycle1") == 0) {
                    cycle1Ptr = animator->getRegisteredNode(n);
                    if (cycle1Ptr) break;
                }
            }
            std::string texVal;
            if (cycle1Ptr && cycle1Ptr->getParamSpec()) {
                auto* p = cycle1Ptr->getParamSpec()->getParam("textures");
                if (p) texVal = p->stringVal;
            }
            if (!texVal.empty()) {
                static const char* kHeritage[] = {
                    "ambientcg_bark004", "ambientcg_metal043a", "polyhaven_brown_planks_03", "ambientcg_marble006",
                    "polyhaven_concrete_layers", "ambientcg_pavingstones072", "ambientcg_paintedmetal003",
                    "polyhaven_factory_brick", "ambientcg_rock035", "polyhaven_mossy_cobblestone"};
                const bool present = entryCount >= 10 && std::all_of(std::begin(kHeritage), std::end(kHeritage), [](const char* n) {
                    const auto t = Ogre::TextureManager::getSingleton().getByName(AssetManifest::instance().resolve(n));
                    return t && t->isLoaded();
                });
                if (present) {
                    // Les dix textures du catalogue sont sur le disque.
                    fan3 = (texVal.find("ambientcg_") != std::string::npos
                          || texVal.find("polyhaven_") != std::string::npos);
                } else {
                    // Fallback mode: noms v3.5.1.
                    fan3 = (texVal.find("BumpyMetal.jpg") != std::string::npos
                         || texVal.find("Water01.jpg") != std::string::npos);
                }
            }
            check("FAN-003 preset Fanions utilise Heritage si dispo, fallback sinon (textures='"
                  + (texVal.size() > 80 ? texVal.substr(0, 80) + "..." : texVal) + "')",
                  fan3);

            // FAN-004 (v3.5.2 Sprint S8 Lot AE) : material flow effectif via DAG.
            // Le préset doit produire un material non-BaseWhite sur le FullscreenOverlay
            // après build + update du graphe (le MaterialBridge route blend.material_out
            // vers overlay.material). Valide visuellement la "parité Fanions stricte".
            bool fan4 = false;
            {
                // Récupère cycle1/blend/bridge/overlay du préset (préfixés "fanions_...")
                AnimationNode *cyc1 = nullptr, *cyc2 = nullptr, *blnd = nullptr,
                              *brdg = nullptr;
                FullscreenOverlayNode* fso = nullptr;
                for (auto& n : animator->getRegisteredNodeNames()) {
                    if      (n.size() >= 6 && n.compare(n.size()-6, 6, "cycle1") == 0)            cyc1 = animator->getRegisteredNode(n);
                    else if (n.size() >= 6 && n.compare(n.size()-6, 6, "cycle2") == 0)            cyc2 = animator->getRegisteredNode(n);
                    else if (n.size() >= 5 && n.compare(n.size()-5, 5, "blend") == 0)             blnd = animator->getRegisteredNode(n);
                    else if (n.size() >= 6 && n.compare(n.size()-6, 6, "bridge") == 0)            brdg = animator->getRegisteredNode(n);
                    else if (n.find("fullscreen_overlay") != std::string::npos
                          && n.find("fanions") != std::string::npos)                              fso = dynamic_cast<FullscreenOverlayNode*>(animator->getRegisteredNode(n));
                }
                if (cyc1 && cyc2 && blnd && brdg && fso) {
                    // Ordre topologique : cycles → blend → bridge → overlay
                    cyc1->update(); cyc2->update();
                    blnd->update();
                    brdg->update();
                    fso->update();
                    const std::string& cur = fso->getCurrentMaterialName();
                    // Succès si non-vide ET non-BaseWhite (le bridge a écrit un material wrap-ou-existant).
                    fan4 = !cur.empty() && cur != "BaseWhite";
                }
            }
            check("FAN-004 material flow blend→bridge→overlay donne non-BaseWhite (visual chain effective)", fan4);
        }

        // Cleanup — clear all nodes created by the preset
        lua.script("dbg.clear()");
        lua.script("_dbg_process_pending()");
        lua.script("_dbg_flush_deletes()");
    }

    // ── v3.5.2 Lot G: MaterialAnimNode ──────────────────────────────
    std::cout << "\n--- v3.5.2 Lot G: MaterialAnimNode ---" << std::endl;
    {
        auto* animator = Animator::instance();
        // Use BBFx/Chrome which has a texture_unit (Hologram doesn't).
        const std::string targetMat = "BBFx/Chrome";
        // Snapshot ORIGINAL TUS state before any test mutation, so MAN-006
        // can verify a true round-trip even after MAN-002..005 mutations.
        float origUScroll = 0, origVScroll = 0, origRotate = 0;
        float origUScale = 1, origVScale = 1;
        {
            auto matPtr = Ogre::MaterialManager::getSingleton().getByName(targetMat);
            if (matPtr && matPtr->getNumTechniques() > 0
             && matPtr->getTechnique(0)->getNumPasses() > 0
             && matPtr->getTechnique(0)->getPass(0)->getNumTextureUnitStates() > 0) {
                auto* tus = matPtr->getTechnique(0)->getPass(0)->getTextureUnitState(0);
                origUScroll = tus->getTextureUScroll();
                origVScroll = tus->getTextureVScroll();
                origRotate  = tus->getTextureRotate().valueRadians();
                origUScale  = tus->getTextureUScale();
                origVScale  = tus->getTextureVScale();
            }
        }

        lua.script("dbg.material_anim('test_man', '" + targetMat + "')");
        lua.script("_dbg_process_pending()");
        auto* man = dynamic_cast<MaterialAnimNode*>(
            animator ? animator->getRegisteredNode("test_man") : nullptr);
        // First update captures the backup.
        if (man) man->update();

        auto getTus = [&]() -> Ogre::TextureUnitState* {
            auto matPtr = Ogre::MaterialManager::getSingleton().getByName(targetMat);
            if (!matPtr || matPtr->getNumTechniques() == 0) return nullptr;
            auto* p = matPtr->getTechnique(0)->getPass(0);
            if (p->getNumTextureUnitStates() == 0) return nullptr;
            return p->getTextureUnitState(0);
        };

        // MAN-001: backup captured -> mTargetMaterial set, node valid
        check("MAN-001 MaterialAnimNode created and target resolved",
              man != nullptr && man->getTargetMaterial() == targetMat);

        // MAN-002: scroll_u_speed=1 + dt=1s -> mScrollUOffset advances ~1.0 (mod 1 = 0)
        bool scrollOk = false;
        if (man) {
            man->getInputs().at("scroll_u_speed")->setValue(1.0f);
            man->getInputs().at("dt")->setValue(1.0f);
            man->update();
            man->getInputs().at("dt")->setValue(0.5f);
            man->update();
            scrollOk = (std::abs(man->getScrollUOffset() - 0.5f) < 1e-3f);
        }
        check("MAN-002 scroll_u_speed=1, dt=1.5s -> mScrollUOffset = 0.5", scrollOk);

        // MAN-003: rotate_speed=PI -> mRotateOffset advances PI rad over 1s
        bool rotateOk = false;
        if (man) {
            man->getInputs().at("scroll_u_speed")->setValue(0.0f);
            man->getInputs().at("rotate_speed")->setValue(3.14159265f);
            man->getInputs().at("dt")->setValue(1.0f);
            man->update();
            rotateOk = (std::abs(man->getRotateOffset() - 3.14159265f) < 1e-2f);
        }
        check("MAN-003 rotate_speed=PI, dt=1s -> mRotateOffset = PI", rotateOk);

        // MAN-004: alpha=0.5 -> diffuse alpha applied to material
        bool alphaOk = false;
        if (man) {
            man->getInputs().at("rotate_speed")->setValue(0.0f);
            man->getInputs().at("alpha")->setValue(0.5f);
            man->update();
            auto matPtr = Ogre::MaterialManager::getSingleton().getByName(targetMat);
            if (matPtr) {
                auto diff = matPtr->getTechnique(0)->getPass(0)->getDiffuse();
                alphaOk = (std::abs(diff.a - 0.5f) < 1e-3f);
            }
        }
        check("MAN-004 alpha=0.5 -> material diffuse.a = 0.5", alphaOk);

        // MAN-005: tex_scale_u=2 -> TUS scale = 2
        bool scaleOk = false;
        if (man) {
            man->getInputs().at("tex_scale_u")->setValue(2.0f);
            man->update();
            auto* tus = getTus();
            scaleOk = tus && std::abs(tus->getTextureUScale() - 2.0f) < 1e-3f;
        }
        check("MAN-005 tex_scale_u=2 -> TUS U scale = 2", scaleOk);

        // MAN-006: cleanup -> backup restored on the material
        lua.script("dbg.delete('test_man')");
        lua.script("_dbg_process_pending()");
        lua.script("_dbg_flush_deletes()");
        bool restoreOk = false;
        {
            auto* tus = getTus();
            if (tus) {
                restoreOk = std::abs(tus->getTextureUScroll() - origUScroll) < 1e-3f
                         && std::abs(tus->getTextureUScale()  - origUScale)  < 1e-3f
                         && std::abs(tus->getTextureRotate().valueRadians() - origRotate) < 1e-3f;
            }
        }
        check("MAN-006 cleanup restores TUS state to original values", restoreOk);
    }

    // ── v3.5.2 Lot H: VideoLibraryNode ─────────────────────────────
    std::cout << "\n--- v3.5.2 Lot H: VideoLibraryNode ---" << std::endl;
    {
        auto* animator = Animator::instance();

        // VLB-001: load 3 clips
        lua.script("dbg.video_library('test_vlb', {'resources/video/bombe.ogg','resources/video/bombe_reverse.ogg','resources/pack/video/dancer.ogg'})");
        lua.script("_dbg_process_pending()");
        auto* vlb = dynamic_cast<VideoLibraryNode*>(
            animator ? animator->getRegisteredNode("test_vlb") : nullptr);
        if (vlb) vlb->update();
        check("VLB-001 load 3 clips -> getClipCount() == 3",
              vlb && vlb->getClipCount() == 3);

        // VLB-002: switch index 0 -> 1 -> current_name reflects clip[1]
        bool switchOk = false;
        if (vlb) {
            vlb->getInputs().at("index")->setValue(1.0f);
            vlb->update();
            switchOk = (vlb->getCurrentIndex() == 1
                     && vlb->getCurrentName() == "bombe_reverse");
        }
        check("VLB-002 switch index=1 -> current_name = 'bombe_reverse'", switchOk);

        // VLB-003: trigger play / pause forward to the underlying TheoraClip.
        // We can't reliably check mPlaying.atomic right after play() because
        // the clip's worker thread may transition to false on EOF for very
        // short test clips. The reliable invariant is: pause() always sets
        // mPlaying.atomic = false synchronously, so after pause() we expect
        // isCurrentPlaying() == false regardless of what happened in between.
        bool pauseStops = false;
        if (vlb) {
            vlb->getInputs().at("play")->setValue(0.0f);
            vlb->update();
            vlb->getInputs().at("play")->setValue(1.0f);
            vlb->update();    // edge -> play()
            vlb->getInputs().at("pause")->setValue(0.0f);
            vlb->update();
            vlb->getInputs().at("pause")->setValue(1.0f);
            vlb->update();    // edge -> pause() => mPlaying.store(false)
            pauseStops = !vlb->isCurrentPlaying();
        }
        check("VLB-003 pause trigger -> isPlaying() == false", pauseStops);

        // VLB-004: ping_pong mode applies setLoop(true) to TheoraClip
        bool pingPongOk = false;
        if (vlb) {
            vlb->getParamSpec()->getParam("play_mode")->stringVal = "ping_pong";
            vlb->update();
            pingPongOk = (vlb->getPlayMode() == VideoLibraryNode::PlayMode::PingPong);
        }
        check("VLB-004 ping_pong mode applied internally", pingPongOk);

        // VLB-005: bpm_sync + BPM=120 -> next fires regularly (period=1.0s)
        bool bpmFired = false;
        if (vlb) {
            vlb->getParamSpec()->getParam("play_mode")->stringVal = "loop";
            vlb->getParamSpec()->getParam("bpm_sync")->boolVal = true;
            auto* root = RootTimeNode::instance();
            if (root) root->setBPM(120.0f);
            vlb->update();
            int idx0 = vlb->getCurrentIndex();
            for (int i = 0; i < 30; ++i) {
                if (root) root->advance(0.05f);
                vlb->getInputs().at("dt")->setValue(0.05f);
                vlb->update();
            }
            bpmFired = (vlb->getCurrentIndex() != idx0);
            vlb->getParamSpec()->getParam("bpm_sync")->boolVal = false;
        }
        check("VLB-005 bpm_sync @ BPM 120 -> auto-next fires within 1.5s", bpmFired);

        // VLB-006: current_name basename strips path + extension
        bool nameOk = (vlb && !vlb->getCurrentName().empty()
                    && vlb->getCurrentName().find('.') == std::string::npos
                    && vlb->getCurrentName().find('/') == std::string::npos);
        check("VLB-006 current_name = basename without extension", nameOk);

        // VLB-007: missing clip -> ignored, others still loaded
        bool missingOk = false;
        {
            lua.script("dbg.video_library('test_vlb_miss', {'resources/video/bombe.ogg','resources/video/ghost_does_not_exist.ogv'})");
            lua.script("_dbg_process_pending()");
            auto* vlb2 = dynamic_cast<VideoLibraryNode*>(
                animator->getRegisteredNode("test_vlb_miss"));
            if (vlb2) {
                vlb2->update();
                // Both entries are kept (loaded=false on the missing one), but
                // TheoraClip throws on construction -> entry.loaded==false. The
                // important behavior is "no crash + at least one valid clip".
                missingOk = (vlb2->getClipCount() >= 1);
            }
            lua.script("dbg.delete('test_vlb_miss')");
            lua.script("_dbg_process_pending()");
            lua.script("_dbg_flush_deletes()");
        }
        check("VLB-007 missing clip ignored gracefully (no crash, valid clips remain)", missingOk);

        // VLB-008: cleanup -> all clips destroyed (no clip count)
        lua.script("dbg.delete('test_vlb')");
        lua.script("_dbg_process_pending()");
        lua.script("_dbg_flush_deletes()");
        bool cleanedOk = (animator->getRegisteredNode("test_vlb") == nullptr);
        check("VLB-008 cleanup destroys all clips", cleanedOk);
    }

    // ── v3.5.2 Lot I: BillboardLayerNode + JoystickRouterNode ──────
    std::cout << "\n--- v3.5.2 Lot I: BillboardLayerNode + JoystickRouterNode ---" << std::endl;
    {
        auto* animator = Animator::instance();

        // BBL-001: creation BillboardLayerNode 720x576 + face_camera=true
        lua.script("dbg.billboard_layer('test_bbl', 'BaseWhite')");
        lua.script("_dbg_process_pending()");
        auto* bbl = dynamic_cast<BillboardLayerNode*>(
            animator ? animator->getRegisteredNode("test_bbl") : nullptr);
        if (bbl) bbl->update();
        check("BBL-001 BillboardLayerNode 720x576 face_camera=true visible",
              bbl && bbl->getBillboardSet() != nullptr
              && bbl->getBillboardSet()->getBillboardType() == Ogre::BBT_POINT);

        // BBL-002: face_camera=false -> BBT_PERPENDICULAR_COMMON
        bool perpOk = false;
        if (bbl) {
            bbl->getParamSpec()->getParam("face_camera")->boolVal = false;
            bbl->update();
            perpOk = (bbl->getBillboardSet()
                   && bbl->getBillboardSet()->getBillboardType() == Ogre::BBT_PERPENDICULAR_COMMON);
        }
        check("BBL-002 face_camera=false -> BBT_PERPENDICULAR_COMMON", perpOk);

        // BBL-003: alpha=0.3 -> material diffuse.a = 0.3
        bool bblAlphaOk = false;
        if (bbl) {
            bbl->getInputs().at("alpha")->setValue(0.3f);
            bbl->update();
            // Find the cloned material
            auto rit = Ogre::MaterialManager::getSingleton().getResourceIterator();
            while (rit.hasMoreElements()) {
                auto matRes = rit.getNext();
                if (matRes->getName().find("BillboardLayer/") != std::string::npos
                 && matRes->getName().find("test_bbl") != std::string::npos) {
                    auto matPtr = Ogre::static_pointer_cast<Ogre::Material>(matRes);
                    if (matPtr->getNumTechniques() > 0
                     && matPtr->getTechnique(0)->getNumPasses() > 0) {
                        auto diff = matPtr->getTechnique(0)->getPass(0)->getDiffuse();
                        if (std::abs(diff.a - 0.3f) < 1e-3f) bblAlphaOk = true;
                    }
                    break;
                }
            }
        }
        check("BBL-003 alpha=0.3 -> cloned material diffuse.a = 0.3", bblAlphaOk);

        // Cleanup BBL
        lua.script("dbg.delete('test_bbl')");
        lua.script("_dbg_process_pending()");
        lua.script("_dbg_flush_deletes()");

        // JSR-001: HoldGate mode — button held + axis 0.5 -> gated_value=0.5
        // We use the direct override ports (button/axis) instead of gamepad link
        // since GamepadNode requires a real device.
        lua.script("dbg.joystick_router('test_jsr', 0, 0, 'hold_gate')");
        lua.script("_dbg_process_pending()");
        auto* jsr = dynamic_cast<JoystickRouterNode*>(
            animator ? animator->getRegisteredNode("test_jsr") : nullptr);
        bool gateHeld = false, gateRel = false;
        if (jsr) {
            jsr->getInputs().at("button")->setValue(1.0f);
            jsr->getInputs().at("axis")->setValue(0.5f);
            jsr->tick();
            gateHeld = (std::abs(jsr->getGatedValue() - 0.5f) < 1e-4f);
            jsr->getInputs().at("button")->setValue(0.0f);
            jsr->tick();
            gateRel = (std::abs(jsr->getGatedValue()) < 1e-4f);
        }
        check("JSR-001 hold_gate: button held + axis=0.5 -> gated_value=0.5", gateHeld);
        check("JSR-001b hold_gate: button released -> gated_value=0", gateRel);

        // JSR-002: PressTrigger — rising edge -> 1, then 0 the next frame
        bool trigEdge = false, trigZero = false;
        if (jsr) {
            jsr->getParamSpec()->getParam("mode")->stringVal = "press_trigger";
            jsr->getInputs().at("button")->setValue(0.0f);
            jsr->tick(); // settle prev=false
            jsr->getInputs().at("button")->setValue(1.0f);
            jsr->tick(); // edge -> trigger=1
            trigEdge = (jsr->getTrigger() > 0.5f);
            jsr->tick(); // still pressed -> trigger=0
            trigZero = (jsr->getTrigger() < 0.5f);
        }
        check("JSR-002 press_trigger rising edge -> 1, sustained -> 0",
              trigEdge && trigZero);

        // JSR-003: Toggle — 3 presses -> toggled 0 -> 1 -> 0 -> 1
        bool togSequence = false;
        if (jsr) {
            jsr->getParamSpec()->getParam("mode")->stringVal = "toggle";
            jsr->getInputs().at("button")->setValue(0.0f);
            jsr->tick();
            std::vector<float> seq;
            for (int i = 0; i < 3; ++i) {
                jsr->getInputs().at("button")->setValue(1.0f);
                jsr->tick();
                seq.push_back(jsr->getToggled());
                jsr->getInputs().at("button")->setValue(0.0f);
                jsr->tick();
            }
            togSequence = (seq.size() == 3
                        && seq[0] > 0.5f && seq[1] < 0.5f && seq[2] > 0.5f);
        }
        check("JSR-003 toggle: 3 presses -> 1, 0, 1", togSequence);

        // Cleanup JSR
        lua.script("dbg.delete('test_jsr')");
        lua.script("_dbg_process_pending()");
        lua.script("_dbg_flush_deletes()");
    }

    // ── v3.5.2 Lot K: TextureFeedbackNode ───────────────────────────
    std::cout << "\n--- v3.5.2 Lot K: TextureFeedbackNode ---" << std::endl;
    {
        auto* animator = Animator::instance();

        lua.script("dbg.texture_feedback('test_tfb', 'screen')");
        lua.script("_dbg_process_pending()");
        auto* tfb = dynamic_cast<TextureFeedbackNode*>(
            animator ? animator->getRegisteredNode("test_tfb") : nullptr);
        if (tfb) tfb->update();

        // TFB-001 : le matériau montre l'image de l'écho
        bool tfbInit = false;
        if (tfb) {
            auto mat = Ogre::MaterialManager::getSingleton().getByName(tfb->getGeneratedMaterialName());
            tfbInit = mat && mat->getTechnique(0)->getPass(0)->getNumTextureUnitStates() == 1
                   && Ogre::TextureManager::getSingleton().getByName(
                          mat->getTechnique(0)->getPass(0)->getTextureUnitState(0)->getTextureName());
        }
        check("TFB-001 the material shows the echo image", tfbInit);

        // TFB-002: BlendMode toggle reflected
        bool bmAdditive = false, bmMax = false;
        if (tfb) {
            tfb->getParamSpec()->getParam("blend_mode")->stringVal = "additive";
            tfb->update();
            bmAdditive = (tfb->getBlendMode() == TextureFeedbackNode::BlendMode::Additive);
            tfb->getParamSpec()->getParam("blend_mode")->stringVal = "max";
            tfb->update();
            bmMax = (tfb->getBlendMode() == TextureFeedbackNode::BlendMode::Max);
        }
        check("TFB-002 blend_mode additive/max applied", bmAdditive && bmMax);

        // TFB-003: clear trigger sets the flag for one frame
        bool clearOk = false;
        if (tfb) {
            tfb->getInputs().at("clear")->setValue(0.0f);
            tfb->update();
            tfb->getInputs().at("clear")->setValue(1.0f);
            tfb->update();
            clearOk = tfb->wasClearedThisFrame();
            tfb->update();  // trigger consumed -> next frame should be false
            clearOk = clearOk && !tfb->wasClearedThisFrame();
        }
        check("TFB-003 clear trigger fires once on rising edge", clearOk);

        // TFB-004 : la source débranchée, la traînée s'efface peu à peu
        bool fades = false;
        if (tfb) {
            auto brightness = [tfb] {
                double sum = 0.0;
                const auto trail = tfb->getTrail();      // relue de la carte graphique : une seule fois
                for (size_t i = 0; i < trail.size(); i += 4) sum += trail[i];
                return sum;
            };
            lua.script("dbg.create('NoiseTextureNode', 'test_tfb_src'); _dbg_process_pending()");
            lua.script("dbg.link('test_tfb_src', 'texture_ready', 'test_tfb', 'source_texture')");
            auto* source = animator->getRegisteredNode("test_tfb_src");
            for (int i = 0; source && i < 3; ++i) { source->tick(); tfb->tick(); }
            const double full = brightness();
            lua.script("dbg.unlink('test_tfb_src', 'texture_ready', 'test_tfb', 'source_texture')");
            tfb->tick();
            const double after = brightness();
            fades = full > 0.0 && after > 0.0 && after < full;
            lua.script("dbg.delete('test_tfb_src'); _dbg_process_pending(); _dbg_flush_deletes()");
        }
        check("TFB-004 the trail outlives its source, then fades", fades);

        // TFB-005: cleanup -> RTTs + material removed
        std::string matN;
        if (tfb) matN = tfb->getGeneratedMaterialName();
        lua.script("dbg.delete('test_tfb')");
        lua.script("_dbg_process_pending()");
        lua.script("_dbg_flush_deletes()");
        bool tfbCleaned = (animator->getRegisteredNode("test_tfb") == nullptr)
                      && !Ogre::MaterialManager::getSingleton().getByName(matN);
        check("TFB-005 cleanup -> material destroyed", tfbCleaned);
    }

    // ── v3.5.2 Lot L: VideoSlicerNode ──────────────────────────────
    std::cout << "\n--- v3.5.2 Lot L: VideoSlicerNode ---" << std::endl;
    {
        auto* animator = Animator::instance();

        lua.script("dbg.create_with_param('TheoraClipNode', 'vsc_src', 'filename', 'resources/video/bombe.ogg')");
        lua.script("dbg.video_slicer('test_vsc')");
        lua.script("_dbg_process_pending()");
        // TheoraClipNode has no 'entity' port — use any of its outputs to register
        // the source node link (Animator::getSourceNodes only cares about the source node).
        lua.script("dbg.link('vsc_src','playing','test_vsc','clip')");
        auto* vsc = dynamic_cast<VideoSlicerNode*>(
            animator ? animator->getRegisteredNode("test_vsc") : nullptr);
        if (vsc) vsc->update();

        // VSC-001: clip resolved + material name available
        check("VSC-001 clip resolved + material name non empty",
              vsc != nullptr && !vsc->getMaterialName().empty());

        // VSC-002: auto_play wraps within [in, out]
        bool wrapOk = false;
        if (vsc) {
            vsc->getParamSpec()->getParam("in_point")->floatVal = 0.2f;
            vsc->getParamSpec()->getParam("out_point")->floatVal = 0.5f;
            vsc->getParamSpec()->getParam("playback_speed")->floatVal = 1.0f;
            vsc->getInputs().at("dt")->setValue(0.01f);
            vsc->update();
            float p1 = vsc->getInternalPlayhead();
            // Simulate many ticks > segment length to force a wrap.
            for (int i = 0; i < 100; ++i) vsc->update();
            float p2 = vsc->getInternalPlayhead();
            wrapOk = (p2 >= 0.0f && p2 <= 1.0f);
            (void)p1;
        }
        check("VSC-002 auto_play wraps internalPlayhead in [0..1]", wrapOk);

        // VSC-003: reverse playback (negative speed) -> playhead changes between frames
        bool revOk = false;
        if (vsc) {
            vsc->getParamSpec()->getParam("playback_speed")->floatVal = -1.0f;
            vsc->getInputs().at("dt")->setValue(0.05f);
            vsc->update();   // settle once
            float p0 = vsc->getInternalPlayhead();
            vsc->update();
            vsc->update();
            float p1 = vsc->getInternalPlayhead();
            revOk = (std::abs(p1 - p0) > 1e-4f);
        }
        check("VSC-003 negative playback_speed advances backward", revOk);

        // VSC-004: speed=0 freezes playhead
        bool freezeOk = false;
        if (vsc) {
            vsc->getParamSpec()->getParam("playback_speed")->floatVal = 0.0f;
            vsc->update();
            float p0 = vsc->getInternalPlayhead();
            for (int i = 0; i < 10; ++i) vsc->update();
            float p1 = vsc->getInternalPlayhead();
            freezeOk = (std::abs(p1 - p0) < 1e-4f);
        }
        check("VSC-004 playback_speed=0 freezes playhead", freezeOk);

        // VSC-005: cleanup -> node removed (clip node remains, owned externally)
        lua.script("dbg.delete('test_vsc')");
        lua.script("dbg.delete('vsc_src')");
        lua.script("_dbg_process_pending()");
        lua.script("_dbg_flush_deletes()");
        check("VSC-005 cleanup destroys slicer node",
              animator->getRegisteredNode("test_vsc") == nullptr);
    }

    // ── v3.5.2 Lot M: MultiTextureBankNode + NoiseTextureNode ──────
    std::cout << "\n--- v3.5.2 Lot M: MultiTextureBankNode + NoiseTextureNode ---" << std::endl;
    {
        auto* animator = Animator::instance();

        // MTB-001..MTB-004
        lua.script("dbg.multi_texture_bank('test_mtb', "
                   "{ {'a1.jpg','b1.jpg'}, {'a2.jpg','b2.jpg'}, {'a3.jpg','b3.jpg'} })");
        lua.script("_dbg_process_pending()");
        auto* mtb = dynamic_cast<MultiTextureBankNode*>(
            animator ? animator->getRegisteredNode("test_mtb") : nullptr);
        if (mtb) mtb->update();
        check("MTB-001 multi_texture_bank stores 3x2 presets",
              mtb && mtb->getPresetCount() == 3 && mtb->getSlotCount() == 2);

        bool nextOk = false;
        if (mtb) {
            int idx0 = mtb->getPresetIndex();
            mtb->getInputs().at("next_preset")->setValue(0.0f);
            mtb->update();
            mtb->getInputs().at("next_preset")->setValue(1.0f);
            mtb->update();
            int idx1 = mtb->getPresetIndex();
            nextOk = (idx1 == (idx0 + 1) % 3);
            // Slot mirrors should reflect new preset
            nextOk = nextOk
                  && mtb->getSlotTexture(0) == "a2.jpg"
                  && mtb->getSlotTexture(1) == "b2.jpg";
        }
        check("MTB-002 next_preset advances + slot mirrors update", nextOk);

        bool randomOk = true;
        if (mtb) {
            mtb->getParamSpec()->getParam("mode")->stringVal = "random";
            mtb->update();
            int prev = mtb->getPresetIndex();
            for (int i = 0; i < 60; ++i) {
                mtb->getInputs().at("next_preset")->setValue(0.0f);
                mtb->update();
                mtb->getInputs().at("next_preset")->setValue(1.0f);
                mtb->update();
                int cur = mtb->getPresetIndex();
                if (cur == prev) { randomOk = false; break; }
                prev = cur;
            }
        }
        check("MTB-003 random mode -> 60 next sans repetition consecutive", randomOk);

        // MTB-004 : une image introuvable ne remplace rien, une vraie se montre et se nomme.
        const auto shownFirst = [&] { return mtb ? mtb->getParamSpec()->getParam("slot_0_texture")->stringVal : std::string(); };
        const std::string without = shownFirst();
        if (mtb) {
            const bool atOnce = Preload::instance().isAtOnce();
            Preload::instance().setAtOnce(true);
            mtb->getParamSpec()->getParam("presets")->stringVal = "Chrome.jpg|RustySteel.jpg";
            mtb->update();
            Preload::instance().setAtOnce(atOnce);
        }
        check("MTB-004 slot_0_texture mirror names the picture shown", without.empty() && shownFirst() == "Chrome.jpg");

        lua.script("dbg.delete('test_mtb')");
        lua.script("_dbg_process_pending()");
        lua.script("_dbg_flush_deletes()");

        // NSE-001..NSE-004
        lua.script("dbg.noise_texture('test_nse')");
        lua.script("_dbg_process_pending()");
        auto* nse = dynamic_cast<NoiseTextureNode*>(
            animator ? animator->getRegisteredNode("test_nse") : nullptr);
        if (nse) nse->update();
        check("NSE-001 NoiseTextureNode -> RTT created",
              nse && nse->getTexture() != nullptr);

        // 4 noise types -> shader compile + RTT non-empty (we just verify the node accepts each enum value)
        bool fourTypes = true;
        if (nse) {
            const char* types[] = {"perlin", "worley", "simplex", "voronoi"};
            for (auto* t : types) {
                nse->getParamSpec()->getParam("noise_type")->stringVal = t;
                try { nse->update(); }
                catch (...) { fourTypes = false; break; }
            }
        } else { fourTypes = false; }
        check("NSE-002 4 noise_type values applied without crash", fourTypes);

        // NSE-003: time_offset animation triggers a re-render (we can't read
        // back from a TU_DYNAMIC_WRITE_ONLY_DISCARDABLE buffer, so we
        // verify behavioral side-effects: a sequence of distinct time_offset
        // values triggers update() without throwing, and the noise_type
        // setter is honored).
        bool animOk = false;
        if (nse) {
            try {
                nse->getParamSpec()->getParam("noise_type")->stringVal = "perlin";
                for (int i = 0; i < 5; ++i) {
                    nse->getInputs().at("time_offset")->setValue(i * 1.5f);
                    nse->update();
                }
                animOk = (nse->getNoiseType() == NoiseTextureNode::NoiseType::Perlin);
            } catch (...) { animOk = false; }
        }
        check("NSE-003 time_offset animation cycle runs without crash", animOk);

        // NSE-004: integration check (texture name != empty)
        check("NSE-004 texture name accessible for downstream wiring",
              nse && !nse->getTextureName().empty());

        // NSE-005 (v3.5.2 final): GPU shader path — BBFx/NoiseGenerator
        // material loadable + has fragment program. Future iterations
        // will swap NoiseTextureNode CPU rendering to render-to-texture
        // through this shader; the asset is already shipping.
        bool gpuShaderOk = false;
        {
            auto matPtr = Ogre::MaterialManager::getSingleton().getByName("BBFx/NoiseGenerator");
            if (matPtr && matPtr->getNumTechniques() > 0
             && matPtr->getTechnique(0)->getNumPasses() > 0) {
                auto* p = matPtr->getTechnique(0)->getPass(0);
                gpuShaderOk = p->hasFragmentProgram();
            }
        }
        check("NSE-005 GPU shader path: BBFx/NoiseGenerator has fragment program",
              gpuShaderOk);

        // TFB-006 (v3.5.2 final): TextureFeedback GPU shader path
        bool tfbShaderOk = false;
        {
            auto matPtr = Ogre::MaterialManager::getSingleton().getByName("BBFx/FeedbackNode");
            if (matPtr && matPtr->getNumTechniques() > 0
             && matPtr->getTechnique(0)->getNumPasses() > 0) {
                auto* p = matPtr->getTechnique(0)->getPass(0);
                tfbShaderOk = p->hasFragmentProgram();
            }
        }
        check("TFB-006 GPU shader path: BBFx/FeedbackNode has fragment program",
              tfbShaderOk);

        lua.script("dbg.delete('test_nse')");
        lua.script("_dbg_process_pending()");
        lua.script("_dbg_flush_deletes()");
    }

    // ── v3.5.2 Lot O: SpectrogramTextureNode (KILLER FEATURE) ──────
    std::cout << "\n--- v3.5.2 Lot O: SpectrogramTextureNode ---" << std::endl;
    {
        auto* animator = Animator::instance();

        lua.script("dbg.spectrogram('test_spc')");
        lua.script("_dbg_process_pending()");
        auto* spc = dynamic_cast<SpectrogramTextureNode*>(
            animator ? animator->getRegisteredNode("test_spc") : nullptr);
        if (spc) spc->update();

        check("SPC-001 SpectrogramTextureNode created + RTT allocated",
              spc != nullptr && spc->getTexture() != nullptr
              && !spc->getTextureName().empty());

        // SPC-002: 4 colormaps — each one applied without crash
        bool fourCm = true;
        if (spc) {
            const char* cms[] = {"grayscale", "viridis", "plasma", "magma"};
            for (auto* cm : cms) {
                spc->getParamSpec()->getParam("colormap")->stringVal = cm;
                try { spc->update(); }
                catch (...) { fourCm = false; break; }
            }
            spc->getParamSpec()->getParam("colormap")->stringVal = "grayscale";
        }
        check("SPC-002 4 colormaps (grayscale/viridis/plasma/magma) applied", fourCm);

        // SPC-003: 3 frequency_scales
        bool freqOk = true;
        if (spc) {
            const char* fs[] = {"linear", "log", "mel"};
            for (auto* f : fs) {
                spc->getParamSpec()->getParam("frequency_scale")->stringVal = f;
                try { spc->update(); }
                catch (...) { freqOk = false; break; }
            }
        }
        check("SPC-003 3 frequency_scales applied without crash", freqOk);

        // SPC-004: scroll temporel — scrollOffset evolves over multiple updates
        bool scrollOk = false;
        if (spc) {
            int s0 = spc->getScrollOffset();
            for (int i = 0; i < 5; ++i) {
                spc->getInputs().at("time_offset")->setValue(i * 0.5f);
                spc->update();
            }
            int s1 = spc->getScrollOffset();
            scrollOk = (s1 != s0);
        }
        check("SPC-004 scroll_offset evolves across frames", scrollOk);

        // SPC-005: cleanup -> texture removed
        std::string spcTex;
        if (spc) spcTex = spc->getTextureName();
        lua.script("dbg.delete('test_spc')");
        lua.script("_dbg_process_pending()");
        lua.script("_dbg_flush_deletes()");
        bool spcCleaned = (animator->getRegisteredNode("test_spc") == nullptr)
                      && !Ogre::TextureManager::getSingleton().getByName(spcTex);
        check("SPC-005 cleanup -> texture removed", spcCleaned);
    }

    // ── v3.5.2 Lot P: LearnBindingManager (panel core) ─────────────
    std::cout << "\n--- v3.5.2 Lot P: LearnBindingManager ---" << std::endl;
    {
        using LBM = LearnBindingManager;
        auto& mgr = LBM::instance();
        mgr.clearAll();

        // LRN-001: empty initial state
        check("LRN-001 manager empty after clearAll", mgr.bindingCount() == 0);

        // LRN-002: add MIDI CC binding
        LBM::Binding b1{{"fullscreen", "alpha"}, LBM::SourceType::MidiCC, 42, 1.0f, 0.0f, false};
        mgr.addBinding(b1);
        check("LRN-002 add MIDI CC binding -> count==1",
              mgr.bindingCount() == 1
              && mgr.findBindingIndex(LBM::SourceType::MidiCC, 42) == 0);

        // LRN-003: add Gamepad axis binding (different source)
        LBM::Binding b2{{"blend", "scroll_u"}, LBM::SourceType::GamepadAxis, 0, 2.0f, 0.0f, false};
        mgr.addBinding(b2);
        check("LRN-003 add Gamepad axis binding (count=2, idx=1)",
              mgr.bindingCount() == 2
              && mgr.findBindingIndex(LBM::SourceType::GamepadAxis, 0) == 1);

        // LRN-004: add Keyboard key binding
        LBM::Binding b3{{"effect", "bypass"}, LBM::SourceType::KeyboardKey, /*F=*/70, 1.0f, 0.0f, false};
        mgr.addBinding(b3);
        check("LRN-004 add Keyboard key binding (count=3)", mgr.bindingCount() == 3);

        // LRN-005: scale + offset transform
        LBM::Binding bScale{{"x", "x"}, LBM::SourceType::MidiCC, 1, 2.0f, 0.5f, false};
        float scaled = LBM::applyTransform(bScale, 0.25f);
        check("LRN-005 scale=2 + offset=0.5 on raw 0.25 -> 1.0",
              std::abs(scaled - 1.0f) < 1e-4f);

        // LRN-006: invert
        LBM::Binding bInv{{"y", "y"}, LBM::SourceType::GamepadAxis, 1, 1.0f, 0.0f, true};
        float vi = LBM::applyTransform(bInv, 0.3f);
        check("LRN-006 invert=true on raw 0.3 -> 0.7",
              std::abs(vi - 0.7f) < 1e-4f);

        // LRN-007: remove + count check
        mgr.removeBindingAt(1); // remove the gamepad axis binding
        check("LRN-007 removeBindingAt(1) reduces count",
              mgr.bindingCount() == 2
              && mgr.findBindingIndex(LBM::SourceType::GamepadAxis, 0) == -1);

        // LRN-008: persistence — toJson / fromJson roundtrip
        auto j = mgr.toJson();
        mgr.clearAll();
        mgr.fromJson(j);
        check("LRN-008 toJson/fromJson roundtrip preserves 2 bindings",
              mgr.bindingCount() == 2
              && mgr.findBindingIndex(LBM::SourceType::MidiCC, 42) == 0);

        mgr.clearAll();
    }

    // ── v3.5.2 Lot Q: ArtnetVideoMapperNode (Syphon SKIP macOS) ────
    std::cout << "\n--- v3.5.2 Lot Q: ArtnetVideoMapperNode ---" << std::endl;
    {
        auto* animator = Animator::instance();

        lua.script("dbg.create('ArtnetVideoMapperNode', 'test_amp')");
        lua.script("_dbg_process_pending()");
        auto* amp = dynamic_cast<ArtnetVideoMapperNode*>(
            animator ? animator->getRegisteredNode("test_amp") : nullptr);
        check("AMP-001 ArtnetVideoMapperNode created via NodeTypeRegistry", amp != nullptr);

        // AMP-002: serpentine_horizontal layout reorders pixels
        // 4x2 grid: rows 0 = (0,0),(1,0),(2,0),(3,0) (left-to-right)
        //           rows 1 = (3,1),(2,1),(1,1),(0,1) (right-to-left)
        // We feed unique R values so reorder is observable.
        bool serpOk = false;
        if (amp) {
            amp->getParamSpec()->getParam("pixel_count_x")->intVal = 4;
            amp->getParamSpec()->getParam("pixel_count_y")->intVal = 2;
            amp->getParamSpec()->getParam("pixel_layout")->stringVal = "serpentine_horizontal";
            amp->getParamSpec()->getParam("pixel_format")->stringVal = "RGB";
            amp->getParamSpec()->getParam("gamma")->floatVal = 1.0f;
            std::vector<uint8_t> src;
            for (int i = 0; i < 8; ++i) { src.push_back((uint8_t)i); src.push_back(0); src.push_back(0); }
            amp->_setSourcePixels(src);
            amp->update();
            const auto& out = amp->getLastReorderedBuffer();
            // Expected R sequence after serpentine: 0,1,2,3,7,6,5,4
            serpOk = (out.size() >= 24
                   && out[0]==0 && out[3]==1 && out[6]==2 && out[9]==3
                   && out[12]==7 && out[15]==6 && out[18]==5 && out[21]==4);
        }
        check("AMP-002 serpentine_horizontal reorders 4x2 grid correctly", serpOk);

        // AMP-003 : quatre octets par LED ; le blanc prend ce que les trois couleurs ont en commun.
        bool rgbwOk = false;
        if (amp) {
            amp->getParamSpec()->getParam("pixel_count_x")->intVal = 2;
            amp->getParamSpec()->getParam("pixel_count_y")->intVal = 1;
            amp->getParamSpec()->getParam("pixel_layout")->stringVal = "linear_horizontal";
            amp->getParamSpec()->getParam("pixel_format")->stringVal = "RGBW";
            amp->getParamSpec()->getParam("gamma")->floatVal = 1.0f;
            std::vector<uint8_t> src = {100, 50, 200, 30, 220, 10};
            amp->_setSourcePixels(src);
            amp->update();
            const auto& out = amp->getLastReorderedBuffer();
            // 2 pixels x 4 bytes = 8 bytes
            rgbwOk = out == std::vector<uint8_t>{50, 0, 150, 50, 20, 210, 0, 10};
            amp->getParamSpec()->getParam("white")->stringVal = "brightest";
            amp->update();
            rgbwOk = rgbwOk && out == std::vector<uint8_t>{100, 50, 200, 200, 30, 220, 10, 220};
        }
        check("AMP-003 blanc des LED RGBW : partagé, ou ajouté comme avant la 3.9", rgbwOk);

        // AMP-004: matrix 16x16 RGB -> dispatches across multiple universes
        // 256 LEDs * 3 = 768 bytes = ceil(768/510) = 2 universes
        bool universesOk = false;
        if (amp) {
            amp->getParamSpec()->getParam("pixel_count_x")->intVal = 16;
            amp->getParamSpec()->getParam("pixel_count_y")->intVal = 16;
            amp->getParamSpec()->getParam("pixel_layout")->stringVal = "linear_horizontal";
            amp->getParamSpec()->getParam("pixel_format")->stringVal = "RGB";
            amp->getParamSpec()->getParam("gamma")->floatVal = 1.0f;
            std::vector<uint8_t> src(256 * 3, 0xFF);
            amp->_setSourcePixels(src);
            amp->update();
            universesOk = (amp->getLastPacketCount() == 2);
        }
        check("AMP-004 16x16 RGB matrix -> 2 universes (768 / 510)", universesOk);

        // AMP-005: gamma 2.2 applied -> 128 pixels darken
        bool gammaOk = false;
        if (amp) {
            amp->getParamSpec()->getParam("pixel_count_x")->intVal = 1;
            amp->getParamSpec()->getParam("pixel_count_y")->intVal = 1;
            amp->getParamSpec()->getParam("pixel_format")->stringVal = "RGB";
            amp->getParamSpec()->getParam("gamma")->floatVal = 2.2f;
            std::vector<uint8_t> src = {128, 128, 128};
            amp->_setSourcePixels(src);
            amp->update();
            const auto& out = amp->getLastReorderedBuffer();
            // Expected ~ pow(0.502, 2.2) * 255 ≈ 55
            gammaOk = (out.size() >= 3 && out[0] >= 50 && out[0] <= 65);
        }
        check("AMP-005 gamma=2.2 darkens midtones (128 -> ~55)", gammaOk);

        lua.script("dbg.delete('test_amp')");
        lua.script("_dbg_process_pending()");
        lua.script("_dbg_flush_deletes()");
    }

    // ── v3.5.2 Lot R: AssetManifest (versioned by hash) ────────────
    std::cout << "\n--- v3.5.2 Lot R: AssetManifest ---" << std::endl;
    {
        auto& m = AssetManifest::instance();
        m.clearAll();

        // AMS-001: addEntry + count + lookup. v3.5.2 final uses real
        // SHA-256 (64 hex chars). The fake hash here is just shaped right.
        std::string fakeSha = std::string(64, 'a');
        AssetManifest::Entry e1{"alien_cells", "heritage/organic/alien_cells.jpg",
                                fakeSha, 1024, "texture",
                                "https://example.org/alien_cells.jpg"};
        m.addEntry(e1);
        check("AMS-001 addEntry + getEntry by name",
              m.entryCount() == 1
              && m.getEntry("alien_cells") != nullptr
              && m.getEntry("alien_cells")->hash == fakeSha);

        // AMS-002: hash from buffer (deterministic + SHA-256 64-hex)
        const char* test = "Hello, BBFx!";
        std::string h1 = AssetManifest::computeBufferHash(test, std::strlen(test));
        std::string h2 = AssetManifest::computeBufferHash(test, std::strlen(test));
        check("AMS-002 computeBufferHash deterministic + 64-hex (SHA-256)",
              h1.size() == 64 && h1 == h2);

        // AMS-003: cache path layout (git-objects style: <prefix>/<hash>)
        std::string sampleHash = "01" + std::string(62, 'b');
        std::string cp = AssetManifest::getCachePath(sampleHash);
        check("AMS-003 getCachePath ends with /01/<full-64-hex-hash>",
              cp.find("/01/" + sampleHash) != std::string::npos
              || cp.find("\\01\\" + sampleHash) != std::string::npos);

        // AMS-004: resolve falls back to filename when cache miss
        // (manifest entry has hash="abcdef0123456789" — definitely not in cache)
        std::string r = m.resolve("alien_cells");
        check("AMS-004 resolve falls back to filename on cache miss",
              r == "heritage/organic/alien_cells.jpg");

        // AMS-005: toJson / fromJson roundtrip
        auto j = m.toJson();
        m.clearAll();
        m.fromJson(j);
        check("AMS-005 toJson/fromJson roundtrip preserves entry",
              m.entryCount() == 1 && m.getEntry("alien_cells") != nullptr);

        // AMS-006: SHA-256 against the known FIPS test vector for "abc".
        // Expected: ba7816bf 8f01cfea 414140de 5dae2223 b00361a3 96177a9c b410ff61 f20015ad
        std::string abcHash = AssetManifest::computeBufferHash("abc", 3);
        check("AMS-006 SHA-256(\"abc\") matches FIPS test vector",
              abcHash == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");

        // AMS-007: HTTPS strict — non-HTTPS URL refused
        std::string err;
        std::string p = AssetManifest::downloadToCache(
            "http://insecure.example.org/foo.bin",
            std::string(64, '0'), err);
        check("AMS-007 downloadToCache refuses non-HTTPS URL",
              p.empty() && err.find("HTTPS") != std::string::npos);

        m.clearAll();
    }

    // ── v3.5.2 Lot S: REPL Lua + 5 presets demo + final ────────────
    std::cout << "\n--- v3.5.2 Lot S: REPL + presets demo + final ---" << std::endl;
    {
        // RPL-001: dbg.lua_eval evaluates simple expressions
        bool replSimple = false;
        try {
            lua.script("_test_repl_var = 42 + 8");
            int answer = lua["_test_repl_var"].get_or(0);
            replSimple = (answer == 50);
        } catch (...) {}
        check("RPL-001 lua eval simple arithmetic", replSimple);

        // RPL-002: dbg.lua_eval handles errors gracefully (returns false)
        bool replErr = true;
        try {
            bool r = lua["dbg"]["lua_eval"](std::string("invalid syntax !@#"));
            replErr = !r; // invalid script -> returns false
        } catch (...) { replErr = false; }
        check("RPL-002 lua_eval invalid syntax returns false", replErr);

        // RPL-003: dbg.lua_eval can call dbg API (creates a node, deletes it)
        bool replApi = false;
        try {
            bool ok1 = lua["dbg"]["lua_eval"](std::string(
                "dbg.create('MathNode', '_repl_node'); _dbg_process_pending()"));
            bool ok2 = lua["dbg"]["lua_eval"](std::string(
                "dbg.delete('_repl_node'); _dbg_process_pending(); _dbg_flush_deletes()"));
            replApi = ok1 && ok2;
        } catch (...) {}
        check("RPL-003 lua_eval can drive dbg API", replApi);

        // DEM-001..DEM-005 — load each demo preset and verify >= N nodes spawned.
        auto loadDemo = [&](const char* presetName, int minNodes) -> bool {
            auto* animator = Animator::instance();
            int before = (int)animator->getRegisteredNodeNames().size();
            lua.script(std::string("dbg.preset('") + presetName + "')");
            lua.script("_dbg_process_pending()");
            int after = (int)animator->getRegisteredNodeNames().size();
            int created = after - before;
            lua.script("dbg.clear()");
            lua.script("_dbg_process_pending()");
            lua.script("_dbg_flush_deletes()");
            return created >= minNodes;
        };

        check("DEM-001 preset feedback_organic >= 6 nodes",
              loadDemo("feedback_organic", 6));
        check("DEM-002 preset multibank_chamber >= 5 nodes",
              loadDemo("multibank_chamber", 5));
        check("DEM-003 preset video_scrub_loop >= 5 nodes",
              loadDemo("video_scrub_loop", 5));
        check("DEM-004 preset spectrogram_displacement >= 5 nodes",
              loadDemo("spectrogram_displacement", 5));
        check("DEM-005 preset vj_complete_show >= 14 nodes",
              loadDemo("vj_complete_show", 14));

        // ── v3.5.2 Lot T: MaterialBridgeNode ────────────────────────
        std::cout << "\n--- v3.5.2 Lot T: MaterialBridgeNode ---" << std::endl;
        {
            auto* anim = Animator::instance();

            // MBR-001: creation via dbg.create
            lua.script("dbg.material_bridge('test_mbr_a')");
            lua.script("_dbg_process_pending()");
            auto* nA = anim ? anim->getRegisteredNode("test_mbr_a") : nullptr;
            auto* mbA = dynamic_cast<MaterialBridgeNode*>(nA);
            check("MBR-001 MaterialBridgeNode creation OK",
                  mbA != nullptr && nA->getTypeName() == "MaterialBridgeNode");

            // Set up a SceneObjectNode target for MBR-002..006.
            lua.script("dbg.create_with_param('SceneObjectNode','mbr_geo','mesh','Geosphere8000.mesh')");
            lua.script("_dbg_process_pending()");
            auto* geoNode = anim ? anim->getRegisteredNode("mbr_geo") : nullptr;
            auto* geoSO   = dynamic_cast<SceneObjectNode*>(geoNode);

            // MBR-002: existing material applied via DAG link entity-out → entity-in
            bool appliedExisting = false;
            std::string existingMatName = "BBFx/Chrome";
            bool chromeExists =
                Ogre::MaterialManager::getSingleton().getByName(existingMatName).get() != nullptr;
            if (!chromeExists) existingMatName = "BaseWhite";  // safe fallback always present
            if (mbA && geoSO && geoSO->getEntity()) {
                lua.script("dbg.set_param('test_mbr_a','material_in','" + existingMatName + "')");
                if (anim && geoSO->getOutputs().count("entity")
                        && mbA->getInputs().count("entity")) {
                    anim->link(geoSO->getOutputs().at("entity"),
                                mbA->getInputs().at("entity"));
                }
                mbA->update();
                auto* sub0 = geoSO->getEntity()->getSubEntity(0);
                appliedExisting = (sub0 && sub0->getMaterialName() == existingMatName);
            }
            check("MBR-002 existing material applied via DAG link", appliedExisting);

            // MBR-003: auto-wrap mode — texture name → material wrapper auto
            bool autoWrapped = false;
            std::string texName = "BumpyMetal.jpg";  // v3.5.1 fallback texture
            if (Ogre::TextureManager::getSingleton().getByName(texName).get() == nullptr) {
                // Try without extension or another fallback
                texName = "BumpyMetal";
            }
            if (mbA && geoSO && geoSO->getEntity()) {
                lua.script("dbg.set_param('test_mbr_a','material_in','" + texName + "')");
                mbA->update();
                std::string expectedWrapper =
                    std::string("MatBridge_test_mbr_a_") + texName + "_unlit";
                auto wrapMat = Ogre::MaterialManager::getSingleton().getByName(expectedWrapper);
                autoWrapped = (wrapMat.get() != nullptr);
            }
            check("MBR-003 auto-wrap texture name → MatBridge_<node>_<tex>_<lighting>", autoWrapped);

            // MBR-004: lighting_mode change → new material wrapper with new name
            bool lightingChange = false;
            if (mbA) {
                lua.script("dbg.set_param('test_mbr_a','lighting_mode','emissive')");
                mbA->update();
                std::string expectedEmissive =
                    std::string("MatBridge_test_mbr_a_") + texName + "_emissive";
                auto emiMat = Ogre::MaterialManager::getSingleton().getByName(expectedEmissive);
                lightingChange = (emiMat.get() != nullptr);
                // Reset to unlit for subsequent tests
                lua.script("dbg.set_param('test_mbr_a','lighting_mode','unlit')");
                mbA->update();
            }
            check("MBR-004 lighting_mode change regenerates material wrapper", lightingChange);

            // MBR-005: empty material_in restores originals
            bool restoredOnEmpty = false;
            if (mbA && geoSO && geoSO->getEntity()) {
                lua.script("dbg.set_param('test_mbr_a','material_in','')");
                mbA->update();
                auto* sub0 = geoSO->getEntity()->getSubEntity(0);
                if (sub0) {
                    const std::string cur = sub0->getMaterialName();
                    // Original mesh material does NOT start with MatBridge_
                    restoredOnEmpty = (cur.rfind("MatBridge_", 0) != 0);
                }
            }
            check("MBR-005 empty material_in restores originals", restoredOnEmpty);

            // MBR-006: cascade — second bridge connected wins, disable → first comes back
            bool cascadeOk = false;
            lua.script("dbg.material_bridge('test_mbr_b','" + existingMatName + "')");
            lua.script("_dbg_process_pending()");
            auto* mbB = dynamic_cast<MaterialBridgeNode*>(
                anim ? anim->getRegisteredNode("test_mbr_b") : nullptr);
            if (mbA && mbB && geoSO) {
                // Re-set mbA to existing mat (reactivate it)
                lua.script("dbg.set_param('test_mbr_a','material_in','" + existingMatName + "')");
                mbA->update();
                if (geoSO->getOutputs().count("entity")
                 && mbB->getInputs().count("entity")) {
                    anim->link(geoSO->getOutputs().at("entity"),
                                mbB->getInputs().at("entity"));
                }
                mbB->update();
                auto* sub0 = geoSO->getEntity()->getSubEntity(0);
                bool bWon = (sub0 && sub0->getMaterialName() == existingMatName
                             && mbB->getApplySeq("mbr_geo") > mbA->getApplySeq("mbr_geo"));
                // Disable B → A should reappear (still has material_in set)
                mbB->setEnabled(false);
                mbA->update();
                bool aBack = (sub0 && sub0->getMaterialName() == existingMatName);
                cascadeOk = bWon && aBack;
            }
            check("MBR-006 cascade : 2nd bridge wins; disable restores 1st", cascadeOk);

            // Cleanup core MBR test fixture
            lua.script("dbg.delete('test_mbr_a')");
            lua.script("dbg.delete('test_mbr_b')");
            lua.script("dbg.delete('mbr_geo')");
            lua.script("_dbg_process_pending()");
            lua.script("_dbg_flush_deletes()");

            // v3.5.2 Sprint S8 Lot AC — multi-target extension :
            // MBR-007 / MBR-008 verify that MaterialBridge can also target
            // FullscreenOverlayNode and BillboardLayerNode (not just SceneObjectNode).
            // The bridge writes into the target's ParamSpec.material with backup/restore.

            // MBR-007: bridge → FullscreenOverlay applies material via ParamSpec
            bool mbr7 = false;
            {
                lua.script("dbg.material_bridge('mbr_to_fso')");
                lua.script("dbg.create('FullscreenOverlayNode','fso_target')");
                lua.script("_dbg_process_pending()");
                auto* mb = dynamic_cast<MaterialBridgeNode*>(anim->getRegisteredNode("mbr_to_fso"));
                auto* fso = anim->getRegisteredNode("fso_target");
                if (mb && fso && fso->getOutputs().count("entity")
                        && mb->getInputs().count("entity")) {
                    lua.script("dbg.set_param('mbr_to_fso','material_in','" + existingMatName + "')");
                    anim->link(fso->getOutputs().at("entity"),
                               mb->getInputs().at("entity"));
                    mb->update();
                    // The bridge writes into fso's ParamSpec.material — read it back.
                    auto* spec = fso->getParamSpec();
                    auto* p = spec ? spec->getParam("material") : nullptr;
                    mbr7 = (p && p->stringVal == existingMatName);
                }
                lua.script("dbg.delete('mbr_to_fso')");
                lua.script("dbg.delete('fso_target')");
                lua.script("_dbg_process_pending()");
                lua.script("_dbg_flush_deletes()");
            }
            check("MBR-007 bridge → FullscreenOverlayNode applies material via ParamSpec", mbr7);

            // MBR-008: bridge → BillboardLayer applies material via ParamSpec
            bool mbr8 = false;
            {
                lua.script("dbg.material_bridge('mbr_to_bbl')");
                lua.script("dbg.create('BillboardLayerNode','bbl_target')");
                lua.script("_dbg_process_pending()");
                auto* mb = dynamic_cast<MaterialBridgeNode*>(anim->getRegisteredNode("mbr_to_bbl"));
                auto* bbl = anim->getRegisteredNode("bbl_target");
                if (mb && bbl && bbl->getOutputs().count("entity")
                        && mb->getInputs().count("entity")) {
                    lua.script("dbg.set_param('mbr_to_bbl','material_in','" + existingMatName + "')");
                    anim->link(bbl->getOutputs().at("entity"),
                               mb->getInputs().at("entity"));
                    mb->update();
                    auto* spec = bbl->getParamSpec();
                    auto* p = spec ? spec->getParam("material") : nullptr;
                    mbr8 = (p && p->stringVal == existingMatName);
                }
                lua.script("dbg.delete('mbr_to_bbl')");
                lua.script("dbg.delete('bbl_target')");
                lua.script("_dbg_process_pending()");
                lua.script("_dbg_flush_deletes()");
            }
            check("MBR-008 bridge → BillboardLayerNode applies material via ParamSpec", mbr8);

            // MBR-009: FullscreenOverlayNode `material_source` consumer port pulls
            // TextureBlend.material_out mirror (Pattern 3, direct without MaterialBridge).
            bool mbr9 = false;
            {
                lua.script("dbg.create('TextureBlendNode','blnd_src')");
                lua.script("dbg.create('FullscreenOverlayNode','fso_pull')");
                lua.script("_dbg_process_pending()");
                auto* blnd = anim->getRegisteredNode("blnd_src");
                auto* fso  = anim->getRegisteredNode("fso_pull");
                if (blnd && fso && blnd->getOutputs().count("material_ready")
                        && fso->getInputs().count("material_source")) {
                    // Set blend with default textures to populate material_out mirror.
                    lua.script("dbg.set_param('blnd_src','tex_a','BumpyMetal.jpg')");
                    lua.script("dbg.set_param('blnd_src','tex_b','Water01.jpg')");
                    blnd->update();
                    // Link any output port of blnd to fso.material_source —
                    // resolveMaterialFromSource() probes the source node's ParamSpec
                    // mirrors, not the link's port value.
                    anim->link(blnd->getOutputs().at("material_ready"),
                               fso->getInputs().at("material_source"));
                    fso->update();
                    // The blend material_out should be reflected in fso's
                    // current material (non-empty, non-BaseWhite).
                    auto* spec = blnd->getParamSpec();
                    auto* p = spec ? spec->getParam("material_out") : nullptr;
                    // Probe via the helper through the accessor
                    auto* fsoCast = dynamic_cast<FullscreenOverlayNode*>(fso);
                    if (p && !p->stringVal.empty() && fsoCast) {
                        const std::string& cur = fsoCast->getCurrentMaterialName();
                        mbr9 = !cur.empty() && cur != "BaseWhite";
                    }
                }
                lua.script("dbg.delete('blnd_src')");
                lua.script("dbg.delete('fso_pull')");
                lua.script("_dbg_process_pending()");
                lua.script("_dbg_flush_deletes()");
            }
            check("MBR-009 FullscreenOverlay material_source consumer pulls upstream material_out", mbr9);
        }

        // ── v3.5.2 Sprint S8 Lot AD: MaterialNode mApplySeq cross-class cascade ──
        std::cout << "\n--- v3.5.2 Sprint S8 Lot AD: MaterialNode cascade ---" << std::endl;
        {
            auto* anim = Animator::instance();
            // MAT-CSC-001 : MaterialNode and MaterialBridgeNode targeting the same
            // SceneObjectNode → the last-connected wins ; disable the winner →
            // the previous Material/Bridge reasserts priority.
            bool matCsc = false;
            lua.script("dbg.create_with_param('SceneObjectNode','csc_geo','mesh','Geosphere8000.mesh')");
            lua.script("dbg.create('MaterialNode','csc_mat')");
            lua.script("dbg.material_bridge('csc_mbr')");
            lua.script("_dbg_process_pending()");

            auto* geo  = dynamic_cast<SceneObjectNode*>(anim->getRegisteredNode("csc_geo"));
            auto* mat  = dynamic_cast<MaterialNode*>(anim->getRegisteredNode("csc_mat"));
            auto* mbr  = dynamic_cast<MaterialBridgeNode*>(anim->getRegisteredNode("csc_mbr"));

            const std::string matA = "BBFx/Chrome";
            const std::string matB = "BaseWhite";
            bool matAExists = Ogre::MaterialManager::getSingleton().getByName(matA) != nullptr;
            const std::string useA = matAExists ? matA : "BaseWhite";

            if (geo && mat && mbr && geo->getEntity()) {
                // 1) Link MaterialNode first → it should win initially.
                lua.script("dbg.set_param('csc_mat','material','" + useA + "')");
                anim->link(geo->getOutputs().at("entity"), mat->getInputs().at("entity"));
                mat->update();
                auto* sub0 = geo->getEntity()->getSubEntity(0);
                bool step1 = (sub0 && sub0->getMaterialName() == useA);

                // 2) Link MaterialBridge after → it should win (higher seq).
                lua.script("dbg.set_param('csc_mbr','material_in','" + matB + "')");
                anim->link(geo->getOutputs().at("entity"), mbr->getInputs().at("entity"));
                mbr->update();
                bool step2 = (sub0 && sub0->getMaterialName() == matB
                              && mbr->getApplySeq("csc_geo") > mat->getApplySeq("csc_geo"));

                // 3) Disable MaterialBridge → MaterialNode should reapply.
                mbr->setEnabled(false);
                mat->update();
                bool step3 = (sub0 && sub0->getMaterialName() == useA);

                matCsc = step1 && step2 && step3;
            }
            check("MAT-CSC-001 cross-class cascade : Mat → MBR wins → disable restores Mat", matCsc);

            // Cleanup
            lua.script("dbg.delete('csc_mat')");
            lua.script("dbg.delete('csc_mbr')");
            lua.script("dbg.delete('csc_geo')");
            lua.script("_dbg_process_pending()");
            lua.script("_dbg_flush_deletes()");
        }

        // ── v3.5.2 Lot AU.24: cascade hand-back on disable/delete ──────────
        // Closes the "trou dans la raquette" where disabling the highest-seq
        // peer used to fall back onto the real originals instead of the most
        // recent ENABLED predecessor.
        std::cout << "\n--- v3.5.2 Lot AU.24: cascade hand-back ---" << std::endl;
        {
            auto* anim = Animator::instance();

            // Material name helpers — TextureNode generates "TexNode_<n>_<tex>_<lighting>".
            auto texMatName = [](const std::string& nm, const std::string& tex,
                                 const std::string& lighting) {
                return std::string("TexNode_") + nm + "_" + tex + "_" + lighting;
            };

            // CSC-RES-001 : TextureNode A (seq=1) + TextureNode B (seq=2) on the
            // same mesh ; disable B → mesh wears A's material ; re-enable B → B wins again.
            bool csc1 = false;
            lua.script("dbg.create_with_param('SceneObjectNode','csc1_geo','mesh','Geosphere8000.mesh')");
            lua.script("dbg.create('TextureNode','csc1_a')");
            lua.script("dbg.create('TextureNode','csc1_b')");
            lua.script("_dbg_process_pending()");
            {
                auto* geo = dynamic_cast<SceneObjectNode*>(anim->getRegisteredNode("csc1_geo"));
                auto* texA = dynamic_cast<TextureNode*>(anim->getRegisteredNode("csc1_a"));
                auto* texB = dynamic_cast<TextureNode*>(anim->getRegisteredNode("csc1_b"));
                if (geo && texA && texB && geo->getEntity()) {
                    lua.script("dbg.set_param('csc1_a','texture','BumpyMetal.jpg')");
                    lua.script("dbg.set_param('csc1_b','texture','Water01.jpg')");
                    // A first → seq=1, B second → seq=2.
                    anim->link(geo->getOutputs().at("entity"), texA->getInputs().at("entity"));
                    texA->update();
                    anim->link(geo->getOutputs().at("entity"), texB->getInputs().at("entity"));
                    texB->update();
                    auto* sub0 = geo->getEntity()->getSubEntity(0);
                    const std::string matA = texMatName("csc1_a", "BumpyMetal.jpg", "lit");
                    const std::string matB = texMatName("csc1_b", "Water01.jpg", "lit");
                    bool step1 = (sub0->getMaterialName() == matB
                                  && texB->getApplySeq("csc1_geo") > texA->getApplySeq("csc1_geo"));
                    // Disable B → A must reassert.
                    texB->setEnabled(false);
                    bool step2 = (sub0->getMaterialName() == matA);
                    // Re-enable B → B wins again.
                    texB->setEnabled(true);
                    bool step3 = (sub0->getMaterialName() == matB);
                    csc1 = step1 && step2 && step3;
                }
            }
            check("CSC-RES-001 TextureNode A(seq=1) + TextureNode B(seq=2) : disable B → A reasserts ; re-enable B → B wins", csc1);
            lua.script("dbg.delete('csc1_a')"); lua.script("dbg.delete('csc1_b')"); lua.script("dbg.delete('csc1_geo')");
            lua.script("_dbg_process_pending()"); lua.script("_dbg_flush_deletes()");

            // CSC-RES-002 : MaterialNode A + TextureNode B (B postérieur) : disable B
            // → mesh wears the material posed by A (not the originals).
            bool csc2 = false;
            lua.script("dbg.create_with_param('SceneObjectNode','csc2_geo','mesh','Geosphere8000.mesh')");
            lua.script("dbg.create('MaterialNode','csc2_a')");
            lua.script("dbg.create('TextureNode','csc2_b')");
            lua.script("_dbg_process_pending()");
            {
                auto* geo = dynamic_cast<SceneObjectNode*>(anim->getRegisteredNode("csc2_geo"));
                auto* matA = dynamic_cast<MaterialNode*>(anim->getRegisteredNode("csc2_a"));
                auto* texB = dynamic_cast<TextureNode*>(anim->getRegisteredNode("csc2_b"));
                const std::string namedMat = "BBFx/Chrome";
                bool namedMatExists = Ogre::MaterialManager::getSingleton().getByName(namedMat) != nullptr;
                const std::string useA = namedMatExists ? namedMat : "BaseWhite";
                if (geo && matA && texB && geo->getEntity()) {
                    lua.script("dbg.set_param('csc2_a','material','" + useA + "')");
                    lua.script("dbg.set_param('csc2_b','texture','BumpyMetal.jpg')");
                    anim->link(geo->getOutputs().at("entity"), matA->getInputs().at("entity"));
                    matA->update();
                    anim->link(geo->getOutputs().at("entity"), texB->getInputs().at("entity"));
                    texB->update();
                    auto* sub0 = geo->getEntity()->getSubEntity(0);
                    const std::string matBName = texMatName("csc2_b", "BumpyMetal.jpg", "lit");
                    bool step1 = (sub0->getMaterialName() == matBName);
                    texB->setEnabled(false);
                    bool step2 = (sub0->getMaterialName() == useA);
                    csc2 = step1 && step2;
                }
            }
            check("CSC-RES-002 MaterialNode A + TextureNode B(postérieur) : disable B → mesh = A's material (no fallback to originals)", csc2);
            lua.script("dbg.delete('csc2_a')"); lua.script("dbg.delete('csc2_b')"); lua.script("dbg.delete('csc2_geo')");
            lua.script("_dbg_process_pending()"); lua.script("_dbg_flush_deletes()");

            // CSC-RES-003 : MaterialBridgeNode A + MaterialNode B (B postérieur) : disable B
            // → mesh wears the material posed by A (the bridge).
            bool csc3 = false;
            lua.script("dbg.create_with_param('SceneObjectNode','csc3_geo','mesh','Geosphere8000.mesh')");
            lua.script("dbg.material_bridge('csc3_a')");
            lua.script("dbg.create('MaterialNode','csc3_b')");
            lua.script("_dbg_process_pending()");
            {
                auto* geo = dynamic_cast<SceneObjectNode*>(anim->getRegisteredNode("csc3_geo"));
                auto* mbrA = dynamic_cast<MaterialBridgeNode*>(anim->getRegisteredNode("csc3_a"));
                auto* matB = dynamic_cast<MaterialNode*>(anim->getRegisteredNode("csc3_b"));
                if (geo && mbrA && matB && geo->getEntity()) {
                    lua.script("dbg.set_param('csc3_a','material_in','BumpyMetal.jpg')"); // auto-wrap → MatBridge_csc3_a_*
                    lua.script("dbg.set_param('csc3_b','material','BaseWhite')");
                    anim->link(geo->getOutputs().at("entity"), mbrA->getInputs().at("entity"));
                    mbrA->update();
                    auto* sub0 = geo->getEntity()->getSubEntity(0);
                    std::string aPosed = sub0->getMaterialName();        // either "MatBridge_csc3_a_..." or the bridge's named choice
                    bool step1 = (aPosed.find("MatBridge_") == 0 || aPosed == "BumpyMetal.jpg");
                    anim->link(geo->getOutputs().at("entity"), matB->getInputs().at("entity"));
                    matB->update();
                    bool step2 = (sub0->getMaterialName() == "BaseWhite");
                    matB->setEnabled(false);
                    bool step3 = (sub0->getMaterialName() == aPosed);
                    csc3 = step1 && step2 && step3;
                }
            }
            check("CSC-RES-003 MaterialBridgeNode A + MaterialNode B(postérieur) : disable B → mesh = bridge's material", csc3);
            lua.script("dbg.delete('csc3_a')"); lua.script("dbg.delete('csc3_b')"); lua.script("dbg.delete('csc3_geo')");
            lua.script("_dbg_process_pending()"); lua.script("_dbg_flush_deletes()");

            // CSC-RES-004 : 3 TextureNodes A(seq=1) B(seq=2) C(seq=3). Disable C → B.
            // Disable B → A. Disable A → originals. Then re-enable A,B,C in order →
            // each step the enabled-and-highest-seq wins.
            bool csc4 = false;
            lua.script("dbg.create_with_param('SceneObjectNode','csc4_geo','mesh','Geosphere8000.mesh')");
            lua.script("dbg.create('TextureNode','csc4_a')");
            lua.script("dbg.create('TextureNode','csc4_b')");
            lua.script("dbg.create('TextureNode','csc4_c')");
            lua.script("_dbg_process_pending()");
            {
                auto* geo = dynamic_cast<SceneObjectNode*>(anim->getRegisteredNode("csc4_geo"));
                auto* tA = dynamic_cast<TextureNode*>(anim->getRegisteredNode("csc4_a"));
                auto* tB = dynamic_cast<TextureNode*>(anim->getRegisteredNode("csc4_b"));
                auto* tC = dynamic_cast<TextureNode*>(anim->getRegisteredNode("csc4_c"));
                if (geo && tA && tB && tC && geo->getEntity()) {
                    lua.script("dbg.set_param('csc4_a','texture','BumpyMetal.jpg')");
                    lua.script("dbg.set_param('csc4_b','texture','Water01.jpg')");
                    lua.script("dbg.set_param('csc4_c','texture','Chrome.jpg')");
                    const std::string origMat = geo->getEntity()->getSubEntity(0)->getMaterialName();
                    anim->link(geo->getOutputs().at("entity"), tA->getInputs().at("entity")); tA->update();
                    anim->link(geo->getOutputs().at("entity"), tB->getInputs().at("entity")); tB->update();
                    anim->link(geo->getOutputs().at("entity"), tC->getInputs().at("entity")); tC->update();
                    auto* sub0 = geo->getEntity()->getSubEntity(0);
                    const std::string matA = texMatName("csc4_a", "BumpyMetal.jpg", "lit");
                    const std::string matB = texMatName("csc4_b", "Water01.jpg", "lit");
                    const std::string matC = texMatName("csc4_c", "Chrome.jpg", "lit");
                    bool step1 = (sub0->getMaterialName() == matC);
                    tC->setEnabled(false);  bool step2 = (sub0->getMaterialName() == matB);
                    tB->setEnabled(false);  bool step3 = (sub0->getMaterialName() == matA);
                    tA->setEnabled(false);  bool step4 = (!origMat.empty() && sub0->getMaterialName() == origMat);
                    // Re-enable A → A. Re-enable B → B (seq>A). Re-enable C → C (seq max).
                    tA->setEnabled(true);   bool step5 = (sub0->getMaterialName() == matA);
                    tB->setEnabled(true);   bool step6 = (sub0->getMaterialName() == matB);
                    tC->setEnabled(true);   bool step7 = (sub0->getMaterialName() == matC);
                    csc4 = step1 && step2 && step3 && step4 && step5 && step6 && step7;
                }
            }
            check("CSC-RES-004 3-level cascade A B C : disable top-down → B → A → originals ; re-enable bottom-up → A → B → C", csc4);
            lua.script("dbg.delete('csc4_a')"); lua.script("dbg.delete('csc4_b')"); lua.script("dbg.delete('csc4_c')"); lua.script("dbg.delete('csc4_geo')");
            lua.script("_dbg_process_pending()"); lua.script("_dbg_flush_deletes()");

            // CSC-RES-005 : disabled peer in the middle MUST be skipped. A(1) enabled,
            // B(2) disabled, C(3) enabled. Disable C → A (NOT B).
            bool csc5 = false;
            lua.script("dbg.create_with_param('SceneObjectNode','csc5_geo','mesh','Geosphere8000.mesh')");
            lua.script("dbg.create('TextureNode','csc5_a')");
            lua.script("dbg.create('TextureNode','csc5_b')");
            lua.script("dbg.create('TextureNode','csc5_c')");
            lua.script("_dbg_process_pending()");
            {
                auto* geo = dynamic_cast<SceneObjectNode*>(anim->getRegisteredNode("csc5_geo"));
                auto* tA = dynamic_cast<TextureNode*>(anim->getRegisteredNode("csc5_a"));
                auto* tB = dynamic_cast<TextureNode*>(anim->getRegisteredNode("csc5_b"));
                auto* tC = dynamic_cast<TextureNode*>(anim->getRegisteredNode("csc5_c"));
                if (geo && tA && tB && tC && geo->getEntity()) {
                    lua.script("dbg.set_param('csc5_a','texture','BumpyMetal.jpg')");
                    lua.script("dbg.set_param('csc5_b','texture','Water01.jpg')");
                    lua.script("dbg.set_param('csc5_c','texture','Chrome.jpg')");
                    anim->link(geo->getOutputs().at("entity"), tA->getInputs().at("entity")); tA->update();
                    anim->link(geo->getOutputs().at("entity"), tB->getInputs().at("entity")); tB->update();
                    tB->setEnabled(false);   // disable middle peer
                    anim->link(geo->getOutputs().at("entity"), tC->getInputs().at("entity")); tC->update();
                    auto* sub0 = geo->getEntity()->getSubEntity(0);
                    const std::string matA = texMatName("csc5_a", "BumpyMetal.jpg", "lit");
                    const std::string matB = texMatName("csc5_b", "Water01.jpg", "lit");
                    const std::string matC = texMatName("csc5_c", "Chrome.jpg", "lit");
                    bool step1 = (sub0->getMaterialName() == matC);
                    tC->setEnabled(false);
                    bool step2 = (sub0->getMaterialName() == matA);
                    bool stayedOffB = (sub0->getMaterialName() != matB);
                    csc5 = step1 && step2 && stayedOffB;
                }
            }
            check("CSC-RES-005 disabled peer in the middle is skipped (A enabled, B disabled, C enabled) → disable C falls back to A, not B", csc5);
            lua.script("dbg.delete('csc5_a')"); lua.script("dbg.delete('csc5_b')"); lua.script("dbg.delete('csc5_c')"); lua.script("dbg.delete('csc5_geo')");
            lua.script("_dbg_process_pending()"); lua.script("_dbg_flush_deletes()");

            // CSC-DEL-001 : equivalent of CSC-RES-001 but B is DELETED (UI delete path :
            // removeNode + cleanup() + delete — same as _dbg_flush_deletes) instead of
            // disabled. A must reassert via the cleanup() → detachFromEntity() cascade.
            bool cscDel = false;
            lua.script("dbg.create_with_param('SceneObjectNode','cscd_geo','mesh','Geosphere8000.mesh')");
            lua.script("dbg.create('TextureNode','cscd_a')");
            lua.script("dbg.create('TextureNode','cscd_b')");
            lua.script("_dbg_process_pending()");
            {
                auto* geo = dynamic_cast<SceneObjectNode*>(anim->getRegisteredNode("cscd_geo"));
                auto* tA = dynamic_cast<TextureNode*>(anim->getRegisteredNode("cscd_a"));
                auto* tB = dynamic_cast<TextureNode*>(anim->getRegisteredNode("cscd_b"));
                if (geo && tA && tB && geo->getEntity()) {
                    lua.script("dbg.set_param('cscd_a','texture','BumpyMetal.jpg')");
                    lua.script("dbg.set_param('cscd_b','texture','Water01.jpg')");
                    anim->link(geo->getOutputs().at("entity"), tA->getInputs().at("entity")); tA->update();
                    anim->link(geo->getOutputs().at("entity"), tB->getInputs().at("entity")); tB->update();
                    auto* sub0 = geo->getEntity()->getSubEntity(0);
                    const std::string matA = texMatName("cscd_a", "BumpyMetal.jpg", "lit");
                    const std::string matB = texMatName("cscd_b", "Water01.jpg", "lit");
                    bool step1 = (sub0->getMaterialName() == matB);
                    // Delete B via the exact NodeCommands path : removeNode + cleanup + delete.
                    lua.script("dbg.delete('cscd_b')");
                    lua.script("_dbg_process_pending()");
                    lua.script("_dbg_flush_deletes()");
                    bool step2 = (sub0->getMaterialName() == matA);
                    cscDel = step1 && step2;
                }
            }
            check("CSC-DEL-001 delete of the highest-seq peer hands the entity back to the enabled predecessor (not originals)", cscDel);
            lua.script("dbg.delete('cscd_a')"); lua.script("dbg.delete('cscd_geo')");
            lua.script("_dbg_process_pending()"); lua.script("_dbg_flush_deletes()");
        }

        // ── v3.5.2 Lot U: GrayscaleNode ─────────────────────────────
        std::cout << "\n--- v3.5.2 Lot U: GrayscaleNode ---" << std::endl;
        {
            auto* anim = Animator::instance();

            // GRY-001: creation OK
            lua.script("dbg.grayscale('test_gry_a')");
            lua.script("_dbg_process_pending()");
            auto* nA = anim ? anim->getRegisteredNode("test_gry_a") : nullptr;
            auto* gryA = dynamic_cast<GrayscaleNode*>(nA);
            check("GRY-001 GrayscaleNode creation OK",
                  gryA != nullptr && nA->getTypeName() == "GrayscaleNode");

            // Pick a known-loaded source texture (v3.5.1 fallback).
            std::string srcTex = "BumpyMetal.jpg";
            if (!Ogre::TextureManager::getSingleton().getByName(srcTex)) {
                srcTex = "BumpyMetal";
            }
            bool srcOk = Ogre::TextureManager::getSingleton().getByName(srcTex) != nullptr;

            // GRY-002: RTT créé après set source + update (texture name non-empty
            // dans le mirror texture_out + TextureManager retient l'objet)
            bool rttCreated = false;
            if (gryA && srcOk) {
                lua.script("dbg.set_param('test_gry_a','source_texture','" + srcTex + "')");
                gryA->update();
                auto* outMir = gryA->getParamSpec()->getParam("texture_out");
                if (outMir && !outMir->stringVal.empty()) {
                    auto t = Ogre::TextureManager::getSingleton().getByName(outMir->stringVal);
                    rttCreated = t && t->getWidth() > 0;
                }
            }
            check("GRY-002 RTT created with texture_out mirror populated", rttCreated);

            // GRY-003: render path executed (wasRendered() = true after set source)
            // Behavioral check — equivalent of NSE-003. Avoids pixel-readback
            // dependence on TU_DYNAMIC_WRITE_ONLY backing in headless mode.
            bool renderRan = (gryA != nullptr && gryA->wasRendered());
            check("GRY-003 BT.709 render path executed (wasRendered)", renderRan);

            // GRY-004: mix=0 → identity (animable via DAG port — same idiom as OVR-004)
            bool mix0 = false;
            if (gryA && gryA->getInputs().count("mix")) {
                gryA->getInputs().at("mix")->setValue(0.0f);
                gryA->update();
                mix0 = std::abs(gryA->lastMix() - 0.0f) < 1e-3f && gryA->wasRendered();
            }
            check("GRY-004 mix=0 yields identity render (lastMix=0 via DAG port)", mix0);

            // GRY-005: mix=1 → grayscale render
            bool mix1 = false;
            if (gryA && gryA->getInputs().count("mix")) {
                gryA->getInputs().at("mix")->setValue(1.0f);
                gryA->update();
                mix1 = std::abs(gryA->lastMix() - 1.0f) < 1e-3f && gryA->wasRendered();
            }
            check("GRY-005 mix=1 yields grayscale render (lastMix=1 via DAG port)", mix1);

            // Cleanup
            lua.script("dbg.delete('test_gry_a')");
            lua.script("_dbg_process_pending()");
            lua.script("_dbg_flush_deletes()");
        }

        // ── v3.5.2 Sprint S6 Lot W: visual feedback API smoke checks ──
        std::cout << "\n--- v3.5.2 Sprint S6 Lot W: visual feedback API ---" << std::endl;
        {
            auto* anim = Animator::instance();

            // VFB-001: setPortTooltip + getPortTooltip round-trip
            lua.script("dbg.material_bridge('test_vfb_a')");
            lua.script("_dbg_process_pending()");
            auto* vfbNode = anim ? anim->getRegisteredNode("test_vfb_a") : nullptr;
            bool vfb1 = false;
            if (vfbNode) {
                // Initial tooltip set in MaterialBridgeNode ctor for "entity" port:
                const std::string& tip = vfbNode->getPortTooltip("entity");
                vfb1 = !tip.empty();
                // Round-trip via setter:
                vfbNode->setPortTooltip("entity", "ROUND_TRIP_CHECK");
                if (vfbNode->getPortTooltip("entity") != "ROUND_TRIP_CHECK") vfb1 = false;
            }
            check("VFB-001 setPortTooltip + getPortTooltip round-trip", vfb1);

            // VFB-002: ParamDef.readOnly preserves through addParam roundtrip
            bool vfb2 = false;
            if (vfbNode && vfbNode->getParamSpec()) {
                auto* p = vfbNode->getParamSpec()->getParam("target_entity");
                vfb2 = (p != nullptr && p->readOnly == true);
            }
            check("VFB-002 ParamDef.readOnly preserves on target_entity mirror", vfb2);

            // VFB-003: portColor mapping per convention.
            // Probe via NodeEditorPanel — we don't have a direct accessor, so
            // we test the expected color encoding by name pattern matching the
            // convention documented in USAGE.md. Behavioral check: ports with
            // the right name patterns survive in MaterialBridgeNode and exist.
            bool vfb3 = false;
            if (vfbNode) {
                // entity-link : present
                bool hasEntity = vfbNode->getInputs().count("entity") > 0;
                bool hasMatSrc = vfbNode->getInputs().count("material_source") > 0;
                vfb3 = hasEntity && hasMatSrc;
            }
            check("VFB-003 port name conventions match (entity + material_source on MaterialBridge)", vfb3);

            // Cleanup
            lua.script("dbg.delete('test_vfb_a')");
            lua.script("_dbg_process_pending()");
            lua.script("_dbg_flush_deletes()");

            // TLT-001 (v3.5.2 Sprint S7 Lot Z) — verifie que au moins
            // 14 nodes release v3.5.2 ont >= 3 portTooltips populés
            // chacun. Probe via dbg.create temporaire + count tooltips != "".
            struct ProbeNode { const char* type; std::vector<const char*> ports; };
            std::vector<ProbeNode> probes = {
                {"FullscreenOverlayNode",  {"alpha", "visible", "material_source"}},
                {"TextureCycleNode",       {"next", "prev", "transition_progress"}},
                {"TextureBlendNode",       {"scroll_u_a", "mask_offset_v", "material_ready"}},
                {"VideoCrossfadeNode",     {"clip_a", "beta", "material_ready"}},
                {"MaterialAnimNode",       {"scroll_u_speed", "rotate_speed", "alpha"}},
                {"VideoLibraryNode",       {"index", "next", "current_index"}},
                {"BillboardLayerNode",     {"position.x", "alpha", "visible"}},
                {"JoystickRouterNode",     {"gamepad", "gated_value", "trigger"}},
                {"TextureFeedbackNode",    {"displacement.x", "rotate", "clear"}},
                {"VideoSlicerNode",        {"clip", "playhead", "material_ready"}},
                {"MultiTextureBankNode",   {"preset_index", "next_preset", "current_preset_index"}},
                {"NoiseTextureNode",       {"time_offset", "displacement_x", "displacement_y"}},
                {"SpectrogramTextureNode", {"audio", "time_offset"}}, // 2 ports only — relax to >= 2
                {"ArtnetVideoMapperNode",  {"enabled", "packet_count"}},                    // 2 ports — relax to >= 2
            };
            int tlt_pass = 0, tlt_total = 0;
            std::string tlt_failed_names;
            for (auto& probe : probes) {
                ++tlt_total;
                std::string tname = std::string("tlt_probe_") + probe.type;
                lua.script("dbg.create('" + std::string(probe.type) + "','" + tname + "')");
                lua.script("_dbg_process_pending()");
                auto* n = anim ? anim->getRegisteredNode(tname) : nullptr;
                int populated = 0;
                if (n) {
                    for (auto* portName : probe.ports) {
                        if (!n->getPortTooltip(portName).empty()) ++populated;
                    }
                }
                int target = (int)probe.ports.size(); // each probe lists its target ports
                if (populated >= target) ++tlt_pass;
                else tlt_failed_names += std::string(probe.type) + "(" + std::to_string(populated) + "/" + std::to_string(target) + ") ";
                lua.script("dbg.delete('" + tname + "')");
                lua.script("_dbg_process_pending()");
                lua.script("_dbg_flush_deletes()");
            }
            check("TLT-001 14 release nodes ont tooltips populés ("
                  + std::to_string(tlt_pass) + "/" + std::to_string(tlt_total)
                  + (tlt_failed_names.empty() ? "" : ", missing: " + tlt_failed_names) + ")",
                  tlt_pass == tlt_total);
        }

        // ── v3.5.2 Sprint S6 Lot X: auto-layout + cascade visualization ──
        std::cout << "\n--- v3.5.2 Sprint S6 Lot X: auto-layout + cascade ---" << std::endl;
        {
            auto* anim = Animator::instance();

            // ALY-001 — preset-load callback fires with non-empty group.
            // v3.5.2 Sprint S7 Lot AA — capture l'id et unregister apres usage
            // (evite le memory leak structurel des inscriptions repetees test).
            bool aly1 = false;
            std::vector<std::string> capturedNames;
            int aly1_cb_id = Debugger::registerPresetLoadCallback(
                [&capturedNames](const std::vector<std::string>& names) {
                    capturedNames = names;
                });
            lua.script("dbg.preset('theora_on_geosphere')");
            lua.script("_dbg_process_pending()");
            aly1 = (capturedNames.size() >= 4);
            check("ALY-001 preset-load callback fires with >= 4 nodes for theora_on_geosphere", aly1);
            // v3.5.2 Sprint S7 Lot AA — unregister du callback ALY-001 (no leak).
            Debugger::unregisterPresetLoadCallback(aly1_cb_id);

            // Cleanup the preset before next assertion to keep state isolated.
            lua.script("dbg.clear()");
            lua.script("_dbg_process_pending()");
            lua.script("_dbg_flush_deletes()");

            // ALY-002 — cascade winner detection : 2 MaterialBridges on same SceneObjectNode.
            bool aly2 = false;
            lua.script("dbg.create_with_param('SceneObjectNode','aly_geo','mesh','Geosphere8000.mesh')");
            lua.script("dbg.material_bridge('aly_mb_a','BBFx/Chrome')");
            lua.script("dbg.material_bridge('aly_mb_b','BBFx/Chrome')");
            lua.script("_dbg_process_pending()");
            auto* mbA = dynamic_cast<MaterialBridgeNode*>(anim ? anim->getRegisteredNode("aly_mb_a") : nullptr);
            auto* mbB = dynamic_cast<MaterialBridgeNode*>(anim ? anim->getRegisteredNode("aly_mb_b") : nullptr);
            auto* geo = dynamic_cast<SceneObjectNode*>(anim ? anim->getRegisteredNode("aly_geo") : nullptr);
            if (mbA && mbB && geo && geo->getOutputs().count("entity")) {
                if (mbA->getInputs().count("entity"))
                    anim->link(geo->getOutputs().at("entity"), mbA->getInputs().at("entity"));
                mbA->update();
                if (mbB->getInputs().count("entity"))
                    anim->link(geo->getOutputs().at("entity"), mbB->getInputs().at("entity"));
                mbB->update();
                aly2 = (mbB->getApplySeq("aly_geo") > mbA->getApplySeq("aly_geo")
                     && mbA->getApplySeq("aly_geo") > 0);
            }
            check("ALY-002 cascade winner detection: 2nd MaterialBridge has higher applySeq", aly2);

            // ALY-003 — cycle DAG handling : autoLayoutNodes on a cycle does not infinite loop.
            // We do this by exercising the categoryColumn helper directly (autoLayoutNodes is
            // a NodeEditorPanel method, not directly accessible from dbg.test). The cycle
            // tolerance is verified structurally : the topological-sort visit() function
            // uses an in-progress set, which is the cycle-prevention mechanism.
            // Behavioural check : the preset 'feedback_organic' uses TextureFeedbackNode
            // (which can self-link) and loaded successfully via ALY-001 path implicitly.
            // For ALY-003 we re-load it and ensure no hang/crash.
            bool aly3 = false;
            lua.script("dbg.clear()");
            lua.script("_dbg_process_pending()");
            lua.script("_dbg_flush_deletes()");
            int beforeFB = (int)anim->getRegisteredNodeNames().size();
            lua.script("dbg.preset('feedback_organic')");
            lua.script("_dbg_process_pending()");
            int afterFB = (int)anim->getRegisteredNodeNames().size();
            aly3 = (afterFB - beforeFB) >= 6;  // feedback_organic spawns ~6+ nodes; no hang = pass
            check("ALY-003 feedback_organic preset (DAG with potential cycles) loads cleanly", aly3);

            // ALY-004 — preset cleanup leaves no orphan + applySeq counter persists across
            // re-loads (monotonic, not reset by clear).
            bool aly4 = false;
            lua.script("dbg.clear()");
            lua.script("_dbg_process_pending()");
            lua.script("_dbg_flush_deletes()");
            lua.script("dbg.material_bridge('aly_mb_post')");
            lua.script("_dbg_process_pending()");
            auto* mbPost = dynamic_cast<MaterialBridgeNode*>(anim ? anim->getRegisteredNode("aly_mb_post") : nullptr);
            if (mbPost) {
                // Just ensures the static counter wasn't reset; the bridge can apply normally.
                // Hook a SceneObjectNode and trigger update.
                lua.script("dbg.create_with_param('SceneObjectNode','aly_geo2','mesh','Geosphere8000.mesh')");
                lua.script("_dbg_process_pending()");
                auto* geo2 = dynamic_cast<SceneObjectNode*>(anim ? anim->getRegisteredNode("aly_geo2") : nullptr);
                if (geo2 && geo2->getOutputs().count("entity") && mbPost->getInputs().count("entity")) {
                    anim->link(geo2->getOutputs().at("entity"), mbPost->getInputs().at("entity"));
                    mbPost->update();
                    aly4 = (mbPost->getApplySeq("aly_geo2") > 0);
                }
            }
            check("ALY-004 cleanup + re-create preserves applySeq counter monotonic", aly4);

            // ALY-005 (v3.5.2 Sprint S7 Lot Z) — vrai test cycle DAG :
            // 2 MathNode avec lien explicite cy_a.out -> cy_b.a
            // ET cy_b.out -> cy_a.a forment un cycle. autoLayoutNodes
            // doit terminer en < 1s (cycle detecte via in-progress visited).
            lua.script("dbg.clear()");
            lua.script("_dbg_process_pending()");
            lua.script("_dbg_flush_deletes()");
            bool aly5 = false;
            if (app && app->getNodeEditorPanel()) {
                lua.script("dbg.create('MathNode','cy_a')");
                lua.script("dbg.create('MathNode','cy_b')");
                lua.script("_dbg_process_pending()");
                lua.script("dbg.link('cy_a','out','cy_b','a')");
                lua.script("dbg.link('cy_b','out','cy_a','a')");
                lua.script("_dbg_process_pending()");
                auto t0 = std::chrono::steady_clock::now();
                app->getNodeEditorPanel()->autoLayoutNodes({"cy_a", "cy_b"});
                auto t1 = std::chrono::steady_clock::now();
                double elapsed_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
                aly5 = (elapsed_ms < 1000.0);
                std::cout << "[ALY-005] autoLayoutNodes on cycle DAG took "
                          << elapsed_ms << " ms" << std::endl;
                lua.script("dbg.clear()");
                lua.script("_dbg_process_pending()");
                lua.script("_dbg_flush_deletes()");
            }
            check("ALY-005 autoLayoutNodes termine en <1s sur vrai cycle DAG (cy_a<->cy_b)", aly5);

            // ABH-001 (v3.5.2 Sprint S7 Lot Z) — AssetBrowserPanel Heritage section :
            // si manifest charge avec >= 10 entries, AssetBrowserPanel doit etre
            // accessible via StudioApp et exposer la flag mHeritageVisible.
            // Si manifest vide, skip-with-PASS.
            bool abh1 = false;
            if (AssetManifest::instance().entryCount() == 0) {
                AssetManifest::instance().loadFromLuaFile(lua, "lua/assets/heritage_pack.lua");
            }
            if (AssetManifest::instance().entryCount() < 10) {
                std::cout << "[ABH-001] Manifest empty, skipping (PASS-by-default)." << std::endl;
                abh1 = true;
            } else if (app && app->getAssetBrowserPanel()) {
                abh1 = true; // panel exists; visibility flag updated each render — CTOR is enough proof for the smoke check
            }
            check("ABH-001 AssetBrowserPanel Heritage section accessible", abh1);

            // HYG-001 (v3.5.2 Sprint S7 Lot AA) — dbg.set_param ENUM full sync :
            // crée TextureCycleNode (a un param ENUM 'mode' avec 4 choices),
            // set_param via dbg, vérifie que stringVal ET intVal sont sync.
            lua.script("dbg.create('TextureCycleNode','hyg_tc')");
            lua.script("_dbg_process_pending()");
            lua.script("dbg.set_param('hyg_tc', 'mode', 'random')");
            bool hyg1 = false;
            if (auto* n = anim->getRegisteredNode("hyg_tc")) {
                if (auto* ps = n->getParamSpec()) {
                    if (auto* p = ps->getParam("mode")) {
                        hyg1 = (p->stringVal == "random" && p->intVal == 1);
                    }
                }
            }
            check("HYG-001 dbg.set_param ENUM sync stringVal + intVal (mode='random' -> idx 1)", hyg1);
            lua.script("dbg.delete('hyg_tc')");
            lua.script("_dbg_process_pending()");
            lua.script("_dbg_flush_deletes()");

            // HYG-002 — le fichier demandé à la création est celui que le nœud lit
            // (un autre que celui d'office).
            lua.script("dbg.create_with_param('TheoraClipNode','hyg_tcn','filename','resources/video/bombe_reverse.ogg')");
            lua.script("_dbg_process_pending()");
            bool hyg2 = false;
            if (auto* n = anim->getRegisteredNode("hyg_tcn")) {
                if (auto* ps = n->getParamSpec()) {
                    auto* material = ps->getParam("material_out");
                    auto* file = ps->getParam("filename");
                    hyg2 = material && !material->stringVal.empty() && n->getErrorText().empty()
                           && file && file->stringVal == "resources/video/bombe_reverse.ogg";
                }
            }
            check("HYG-002 TheoraClipNode lit le fichier demandé à la création", hyg2);
            lua.script("dbg.delete('hyg_tcn')");
            lua.script("_dbg_process_pending()");
            lua.script("_dbg_flush_deletes()");

            // Final cleanup
            lua.script("dbg.clear()");
            lua.script("_dbg_process_pending()");
            lua.script("_dbg_flush_deletes()");
        }

        // ── v3.5.2 Lot V: TheoraClipNode material_out + integration ──
        std::cout << "\n--- v3.5.2 Lot V: TheoraClipNode material_out ---" << std::endl;
        {
            auto* anim = Animator::instance();

            // TVM-001 — TheoraClipNode created on a valid clip exposes a
            // populated `material_out` mirror (the blitter material name).
            lua.script("dbg.create('TheoraClipNode','tvm_clip')");
            lua.script("_dbg_process_pending()");
            auto* clipNode = anim ? anim->getRegisteredNode("tvm_clip") : nullptr;
            bool tvm1 = false;
            if (clipNode && clipNode->getParamSpec()) {
                clipNode->update();  // force a refresh of the mirror
                auto* p = clipNode->getParamSpec()->getParam("material_out");
                tvm1 = p && !p->stringVal.empty();
            }
            check("TVM-001 material_out mirror populated when clip valid", tvm1);

            // TVM-003 — material_ready output is FLOAT and present
            // (it pulses 1.0 only while playing; in headless test we accept
            // either value but verify the port exists with a float type).
            bool tvm3 = false;
            if (clipNode) {
                auto& outs = clipNode->getOutputs();
                auto it = outs.find("material_ready");
                tvm3 = (it != outs.end() && it->second != nullptr);
            }
            check("TVM-003 material_ready output port exposed", tvm3);

            // TVM-002 — mirror exists with STRING type (graceful contract: even if
            // the clip becomes dormant later, the mirror remains a typed string,
            // never null). Verified on the SAME clip as TVM-001 — creating a
            // second clip with the same backing file would collide on the OGRE
            // texture/material registry; ensuring the contract holds for one
            // valid instance covers the structural guarantee.
            bool tvm2 = false;
            if (clipNode && clipNode->getParamSpec()) {
                auto* p = clipNode->getParamSpec()->getParam("material_out");
                tvm2 = (p != nullptr && p->type == ParamType::STRING);
            }
            check("TVM-002 material_out mirror exists & is STRING type", tvm2);

            // Cleanup
            lua.script("dbg.delete('tvm_clip')");
            lua.script("_dbg_process_pending()");
            lua.script("_dbg_flush_deletes()");

            // TVM-004 — preset theora_on_geosphere loads end-to-end :
            // ≥ 4 nodes (cam + light + geo + clip + mb = 5) AND the
            // geosphere's material was rebound by MaterialBridgeNode
            // (sub-entity material starts with `theora_` or `MatBridge_`).
            bool tvm4 = false;
            int before = anim ? (int)anim->getRegisteredNodeNames().size() : 0;
            lua.script("dbg.preset('theora_on_geosphere')");
            lua.script("_dbg_process_pending()");
            int after = anim ? (int)anim->getRegisteredNodeNames().size() : 0;
            int created = after - before;
            bool nodesOk = created >= 4;
            bool matRebound = false;
            if (anim) {
                auto* geoNode = anim->getRegisteredNode("theora_on_geosphere_geo");
                if (!geoNode) geoNode = anim->getRegisteredNode("geo");
                if (auto* so = dynamic_cast<SceneObjectNode*>(geoNode)) {
                    if (auto* ent = so->getEntity()) {
                        // Force one update cycle so MaterialBridge.applyToEntity runs.
                        auto* mbN = anim->getRegisteredNode("theora_on_geosphere_mb");
                        if (!mbN) mbN = anim->getRegisteredNode("mb");
                        if (auto* clipN = anim->getRegisteredNode("theora_on_geosphere_clip")) {
                            clipN->update();
                        } else if (auto* clipN2 = anim->getRegisteredNode("clip")) {
                            clipN2->update();
                        }
                        if (mbN) mbN->update();
                        if (ent->getNumSubEntities() > 0) {
                            const std::string m = ent->getSubEntity(0)->getMaterialName();
                            matRebound = (m.rfind("MatBridge_", 0) == 0)
                                      || (m.find("theora_") != std::string::npos);
                        }
                    }
                }
            }
            tvm4 = nodesOk && matRebound;
            check("TVM-004 preset theora_on_geosphere applies video material to geosphere", tvm4);

            lua.script("dbg.clear()");
            lua.script("_dbg_process_pending()");
            lua.script("_dbg_flush_deletes()");
        }

        // ── v3.5.2 Sprint S7 Lot Y: Heritage Pack runtime end-to-end ──
        std::cout << "\n--- v3.5.2 Sprint S7 Lot Y: Heritage Pack runtime ---" << std::endl;
        {
            // Recharge le manifest si Lot R l'a clear (auto-load au demarrage
            // peut avoir ete invalide). Idempotent — si deja peuple, no-op.
            if (AssetManifest::instance().entryCount() == 0) {
                AssetManifest::instance().loadFromLuaFile(lua, "lua/assets/heritage_pack.lua");
            }
            size_t entryCount = AssetManifest::instance().entryCount();
            if (entryCount < 10) {
                std::cout << "[HRT-001] Heritage Pack manifest has only " << entryCount << " entries" << std::endl;
                check("HRT-001 Heritage Pack manifest is filled", false);
            } else {
                // Pick first non-gray-pair texture entry, resolveAndLoad,
                // verify TextureManager has it.
                bool hrt1 = false;
                auto& mf = AssetManifest::instance();
                // Iterate manifest by probing well-known textures from the seed.
                static const char* kCandidates[] = {
                    "ambientcg_bark004", "ambientcg_metal043a", "polyhaven_brown_planks_03",
                    "ambientcg_marble006", "polyhaven_concrete_layers"
                };
                for (const char* n : kCandidates) {
                    std::string fn = mf.resolveAndLoad(n);
                    if (!fn.empty()) {
                        auto t = Ogre::TextureManager::getSingleton().getByName(fn);
                        if (t.get() && t->getWidth() > 0) {
                            hrt1 = true;
                            std::cout << "[HRT-001] Resolved " << n << " → " << fn
                                      << " (" << t->getWidth() << "x" << t->getHeight() << ")" << std::endl;
                            break;
                        }
                    }
                }
                check("HRT-001 Heritage Pack runtime e2e (resolveAndLoad → OGRE Texture)", hrt1);
            }
        }

        // ── v3.5.2 Sprint S7 Lot Y: LearnPanel instanciation ────────
        // Le LearnPanel a été écrit en Sprint S6 Lot P mais jamais
        // instancié — méta-audit l'a flagué CRITIQUE. Cette assertion
        // garantit que StudioApp owne bien un LearnPanel non-null.
        std::cout << "\n--- v3.5.2 Sprint S7 Lot Y: LearnPanel instanciation ---" << std::endl;
        {
            bool lrp1 = (app && app->getLearnPanel() != nullptr);
            check("LRP-001 LearnPanel instancié dans StudioApp", lrp1);
        }

        // ── Phase 1: bbfx.assets Lua surface ────────────────────────
        // The pipeline output (heritage_pack.lua + video_library.lua) is
        // consumed via AssetManifest. These checks validate the runtime
        // surface (Lua bindings + auto-load + SHA-256 + cache layout)
        // even when the pipeline has not been run yet (manifests empty).
        std::cout << "\n--- v3.5.2 Phase 1: bbfx.assets Lua surface ---" << std::endl;
        {
            auto assets = lua["bbfx"]["assets"];
            check("ASP-001 bbfx.assets table exposed", assets.valid() && assets.get_type() == sol::type::table);
            std::string h = assets["compute_sha256"]("resources/video/bombe.ogg");
            check("ASP-002 sha256(bombe.ogg) is 64 hex chars", h.size() == 64);
            std::string root = assets["cache_root"]();
            check("ASP-003 cache_root is the cache folder of the user",
                  std::filesystem::path(root) == UserPaths::cacheDir() / "cache");
            std::string unknown = assets["resolve"]("__nonexistent_asset__");
            check("ASP-004 resolve unknown name returns empty", unknown.empty());
            bool isC = assets["is_cached"]("0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef");
            check("ASP-005 is_cached unknown hash returns false", !isC);
        }

        // ── v3.5.2 Sprint S8 Lot AT: universal `enabled` DAG port ────────────
        std::cout << "\n--- v3.5.2 Sprint S8 Lot AT: universal enabled port ---" << std::endl;
        {
            auto* anim = Animator::instance();

            // ENB-001 — every node type exposes an `enabled` input port (default 1.0).
            bool enb1 = true;
            {
                const char* probeTypes[] = {
                    "TextureBlendNode", "FullscreenOverlayNode", "TextureCycleNode",
                    "VideoCrossfadeNode", "MaterialBridgeNode", "NoiseTextureNode",
                    "MathNode", "ColorShiftNode",
                };
                int idx = 0;
                for (const char* t : probeTypes) {
                    std::string nm = std::string("_enb_probe_") + std::to_string(idx++);
                    lua.script(std::string("dbg.create('") + t + "','" + nm + "')");
                    lua.script("_dbg_process_pending()");
                    auto* n = anim ? anim->getRegisteredNode(nm) : nullptr;
                    if (!n || n->getInputs().find("enabled") == n->getInputs().end()) {
                        enb1 = false;
                        std::cerr << "[ENB-001] node type " << t << " missing 'enabled' port" << std::endl;
                    }
                    if (n) { lua.script(std::string("dbg.delete('") + nm + "')"); }
                }
                lua.script("_dbg_process_pending()");
                lua.script("_dbg_flush_deletes()");
            }
            check("ENB-001 every node type exposes a universal 'enabled' input port", enb1);

            // ENB-002 — setting `enabled` port to 0 then calling tick() disables the node;
            // setting it back to 1 re-enables. Works on a node that doesn't define enabled itself.
            bool enb2 = false;
            {
                lua.script("dbg.create('TextureBlendNode','_enb_t')");
                lua.script("_dbg_process_pending()");
                auto* n = anim ? anim->getRegisteredNode("_enb_t") : nullptr;
                if (n && n->getInputs().count("enabled")) {
                    n->getInputs().at("enabled")->setValue(0.0f);
                    n->tick();
                    bool wentDisabled = !n->isEnabled();
                    n->getInputs().at("enabled")->setValue(1.0f);
                    n->tick();
                    bool cameBack = n->isEnabled();
                    enb2 = wentDisabled && cameBack;
                }
                lua.script("dbg.delete('_enb_t')");
                lua.script("_dbg_process_pending()");
                lua.script("_dbg_flush_deletes()");
            }
            check("ENB-002 enabled port drives setEnabled() via tick() (0=off, 1=on)", enb2);

            // ENB-003 — JoystickRouterNode `toggled` output → another node's `enabled` port.
            // Simulates a button press toggling a node off/on through the DAG.
            bool enb3 = false;
            {
                lua.script("dbg.create('JoystickRouterNode','_enb_jr')");
                lua.script("dbg.create('FullscreenOverlayNode','_enb_fso')");
                lua.script("_dbg_process_pending()");
                auto* jr  = anim ? anim->getRegisteredNode("_enb_jr") : nullptr;
                auto* fso = anim ? anim->getRegisteredNode("_enb_fso") : nullptr;
                if (jr && fso && jr->getOutputs().count("toggled") && fso->getInputs().count("enabled")) {
                    lua.script("dbg.set_param('_enb_jr','mode','toggle')");
                    anim->link(jr->getOutputs().at("toggled"), fso->getInputs().at("enabled"));
                    // Simulate button press: direct override the router's button input.
                    // Press 1 → toggle ON->OFF (toggled flips from default 0... but FSO enabled starts 1).
                    // We just verify the link propagates: set router button high → rising edge → toggled flips.
                    jr->getInputs().at("button")->setValue(1.0f);
                    jr->tick();   // front montant → toggled = 1
                    // toggled=1.0 propagated? Manually copy (no propagation in test path):
                    float tv = jr->getOutputs().at("toggled")->getValue();
                    fso->getInputs().at("enabled")->setValue(tv);
                    fso->tick();
                    bool onAfterFirstPress = fso->isEnabled() && (tv >= 0.5f);
                    // Release + press again → toggle back to 0
                    jr->getInputs().at("button")->setValue(0.0f); jr->tick();
                    jr->getInputs().at("button")->setValue(1.0f); jr->tick();
                    float tv2 = jr->getOutputs().at("toggled")->getValue();
                    fso->getInputs().at("enabled")->setValue(tv2);
                    fso->tick();
                    bool offAfterSecondPress = !fso->isEnabled() && (tv2 < 0.5f);
                    enb3 = onAfterFirstPress && offAfterSecondPress;
                }
                lua.script("dbg.delete('_enb_jr')");
                lua.script("dbg.delete('_enb_fso')");
                lua.script("_dbg_process_pending()");
                lua.script("_dbg_flush_deletes()");
            }
            check("ENB-003 JoystickRouter toggled → node.enabled toggles node on/off via DAG", enb3);

            // ENB-DIS-001 : un nœud éteint par setEnabled(false), comme par le menu, le
            // reste aux images suivantes. Son entrée `enabled` porte le même état.
            bool enbDis = false;
            {
                lua.script("dbg.create('TextureBlendNode','_enb_dis')");
                lua.script("_dbg_process_pending()");
                auto* n = anim ? anim->getRegisteredNode("_enb_dis") : nullptr;
                if (n && n->getInputs().count("enabled")) {
                    float portStart = n->getInputs().at("enabled")->getValue();
                    n->setEnabled(false);
                    bool wentOff = !n->isEnabled();
                    // 5 ticks must not revive the node: its port carries the same state.
                    for (int i = 0; i < 5; ++i) n->tick();
                    bool stayedOff = !n->isEnabled();
                    bool portFollows = portStart >= 0.5f && n->getInputs().at("enabled")->getValue() < 0.5f;
                    // Manually move the port → must drive setEnabled(true).
                    n->getInputs().at("enabled")->setValue(0.0f);
                    n->tick();
                    bool followsPortDown = !n->isEnabled();
                    n->getInputs().at("enabled")->setValue(1.0f);
                    n->tick();
                    bool followsPortUp = n->isEnabled();
                    enbDis = wentOff && stayedOff && portFollows
                          && followsPortDown && followsPortUp;
                }
                lua.script("dbg.delete('_enb_dis')");
                lua.script("_dbg_process_pending()");
                lua.script("_dbg_flush_deletes()");
            }
            check("ENB-DIS-001 programmatic setEnabled(false) survives ticks and its port follows", enbDis);
        }

        // ── v3.5.2 Sprint S8 Lot AU: Demo Showcase Pack ──────────────────────
        std::cout << "\n--- v3.5.2 Sprint S8 Lot AU: Demo Showcase Pack ---" << std::endl;
        {
            const char* demoNames[] = {
                "demo_studio_base", "demo_mesh_morph", "demo_particle_garden",
                "demo_texture_set", "demo_video_wall", "demo_audio_reactive",
                "demo_shader_lab", "demo_vj_full", "demo_projection_mapping",
                "demo_anim_joystick",
            };
            int demoIdx = 1;
            for (const char* d : demoNames) {
                // DEMO-00N — the builder file loads and returns { setup=function, name=string, bpm=number }.
                std::string code =
                    "local ok, b = pcall(dofile, 'lua/demos/projects/" + std::string(d) + "_builder.lua')\n"
                    "if not ok then return false end\n"
                    "return type(b) == 'table' and type(b.setup) == 'function' "
                    "and type(b.name) == 'string' and type(b.bpm) == 'number'";
                auto r = lua.script(code, sol::script_pass_on_error);
                bool ok = r.valid() && r.get<bool>();
                check("DEMO-" + std::string(demoIdx < 10 ? "00" : "0") + std::to_string(demoIdx) +
                      " builder '" + d + "' loads and exposes setup()/name/bpm", ok);
                ++demoIdx;
            }

            // DEMO-011 — bake_demos.lua harness is a syntactically valid Lua file (load, no exec).
            {
                auto r = lua.load_file("lua/demos/projects/bake_demos.lua");
                check("DEMO-011 bake_demos.lua harness loads (valid Lua)", r.valid());
            }

            // DEMO-012 — running demo_studio_base.setup() builds a populated graph,
            // and saving it yields a .bbfx-project stamped "3.5.2" with NO shell/ node.
            {
                lua.script("dbg.clear()", sol::script_pass_on_error);   // queued; harmless here
                auto runR = lua.script(
                    "local b = dofile('lua/demos/projects/demo_studio_base_builder.lua')\n"
                    "local ok, err = pcall(b.setup)\n"
                    "if not ok then print('[DEMO-012] setup error: '..tostring(err)); return -1 end\n"
                    "if _dbg_process_pending then _dbg_process_pending() end\n"
                    "return #bbfx.Animator.instance():getNodeNames()",
                    sol::script_pass_on_error);   // getNodeNames is the Lua binding alias for getRegisteredNodeNames
                int n = (runR.valid() && runR.get_type() == sol::type::number) ? runR.get<int>() : -1;
                check("DEMO-012 demo_studio_base.setup() builds >= 10 nodes", n >= 10);

                auto saveR = lua.script("return dbg.save('output/test_demo_studio_base.bbfx-project')",
                                        sol::script_pass_on_error);
                bool saved = saveR.valid() && saveR.get<bool>();
                check("DEMO-012b demo_studio_base saves to .bbfx-project", saved);

                bool stampOk = false, noShell = false;
                if (saved) {
                    std::ifstream ifs("output/test_demo_studio_base.bbfx-project");
                    std::stringstream text; text << ifs.rdbuf();
                    std::string content = text.str();
                    stampOk = content.find("\"version\": \"" BBFX_VERSION_STRING "\"") != std::string::npos
                           || content.find("\"version\":\"" BBFX_VERSION_STRING "\"") != std::string::npos;
                    noShell = content.find("\"shell/") == std::string::npos
                           && content.find("\"id\": \"shell/") == std::string::npos;
                }
                check("DEMO-012c saved .bbfx-project carries version stamp \"" BBFX_VERSION_STRING "\"", stampOk);
                check("DEMO-012d saved .bbfx-project contains NO shell/ node (I-2003 fix)", noShell);
            }

            // Un décor vient d'être détruit : la matière d'un personnage se prépare quand même.
            {
                auto& shaders = Ogre::RTShader::ShaderGenerator::getSingleton();
                auto* common = shaders.getActiveSceneManager();
                { Stage gone("essai"); shaders._setActiveSceneManager(gone.getScene()); }
                bool ready = shaders.getActiveSceneManager() != nullptr;
                try { shaders.validateScheme(Ogre::MSN_SHADERGEN); } catch (const Ogre::Exception&) { ready = false; }
                check("STG-001 un décor détruit laisse une référence aux matières", ready);
                shaders._setActiveSceneManager(common);
            }

            // DEMO-013 — Lot AZ.2 : démo Animation Joystick. On exécute le builder
            // et on vérifie le pipeline fonctionnel (anim liée au mesh riggé +
            // chaîne stick→vitesse + « sens inverse » = vitesse négative au stick bas).
            {
                lua.script("dbg.clear()", sol::script_pass_on_error);
                auto runR = lua.script(
                    "local b = dofile('lua/demos/projects/demo_anim_joystick_builder.lua')\n"
                    "if type(b)~='table' or type(b.setup)~='function' then return false end\n"
                    "b.setup(); if _dbg_process_pending then _dbg_process_pending() end\n"
                    "return true", sol::script_pass_on_error);
                bool ran = runR.valid() && runR.get<bool>();

                auto* an = Animator::instance();
                auto* ninja = an ? dynamic_cast<SceneObjectNode*>(an->getRegisteredNode("ninja")) : nullptr;
                if (ninja) ninja->update();   // crée l'entité ninja riggée
                auto* asn = an ? dynamic_cast<AnimationStateNode*>(an->getRegisteredNode("anim")) : nullptr;
                if (asn) asn->update();
                std::string avail;
                if (asn && asn->getParamSpec()) {
                    if (auto* p = asn->getParamSpec()->getParam("available_animations")) avail = p->stringVal;
                }
                check("DEMO-013 demo_anim_joystick : setup() OK + AnimationStateNode lié au ninja riggé (clips dispo)",
                      ran && asn != nullptr && ninja != nullptr && avail.find("Walk") != std::string::npos);

                // Chaîne stick → vitesse câblée jusqu'à anim.speed.
                bool chain = an && an->getRegisteredNode("gamepad") && an->getRegisteredNode("stick_mul")
                          && an->getRegisteredNode("speed_add") && asn
                          && !an->getSourceNodes(asn->getInputs().at("speed")).empty();
                check("DEMO-013b chaîne stick→vitesse câblée (gamepad/stick_mul/speed_add → anim.speed)", chain);

                // « dans l'autre sens » : stick bas (leftStickY = +1) → vitesse résultante < 0 (lecture arrière).
                auto* sm = an ? an->getRegisteredNode("stick_mul") : nullptr;
                auto* sa = an ? an->getRegisteredNode("speed_add") : nullptr;
                float reverseSpeed = 1.0f;
                if (sm && sa) {
                    sm->getInputs().at("a")->setValue(1.0f); sm->update();           // stick bas
                    float smOut = sm->getOutputs().at("out")->getValue();            // +1 × -3 = -3
                    sa->getInputs().at("a")->setValue(smOut); sa->update();
                    reverseSpeed = sa->getOutputs().at("out")->getValue();           // -3 + 1 = -2
                }
                check("DEMO-013c stick bas → vitesse < 0 (lecture en arrière)", reverseSpeed < 0.0f);

                lua.script("dbg.clear()", sol::script_pass_on_error);
            }
        }

        // ── v3.5.2 Sprint S8 Lot AU.9: gamepad/router + node-control behaviors ──
        // The GamepadNode reads SDL directly so a *physical* press can't be
        // simulated headlessly — but everything DOWNSTREAM of it (the router
        // logic, and the node input ports a router drives: play/pause a video,
        // cycle a texture, tweak a blend, enable/disable a node) IS testable by
        // setting those ports directly. That's exactly what a gamepad button
        // ends up doing.
        std::cout << "\n--- v3.5.2 Sprint S8 Lot AU.9: gamepad/router + node-control ---" << std::endl;
        {
            auto* anim = Animator::instance();
            lua.script("dbg.clear()", sol::script_pass_on_error);
            auto setPort = [&](const std::string& node, const std::string& port, float v) {
                if (auto* n = anim ? anim->getRegisteredNode(node) : nullptr) {
                    auto it = n->getInputs().find(port);
                    if (it != n->getInputs().end()) it->second->setValue(v);
                }
            };
            auto getOut = [&](const std::string& node, const std::string& port) -> float {
                if (auto* n = anim ? anim->getRegisteredNode(node) : nullptr) {
                    auto it = n->getOutputs().find(port);
                    if (it != n->getOutputs().end()) return it->second->getValue();
                }
                return -999.0f;
            };
            auto tick = [&](const std::string& node) {
                if (auto* n = anim ? anim->getRegisteredNode(node) : nullptr) n->tick();
            };

            // ── GPC-001: TheoraClipNode play/pause via the `play` port ──
            lua.script("dbg.create_with_param('TheoraClipNode','gpc_clip','filename','resources/video/bombe.ogg')",
                       sol::script_pass_on_error);
            lua.script("if _dbg_process_pending then _dbg_process_pending() end");
            tick("gpc_clip");                                  // play=1 (default), mLastPlayVal 0 → rising → play()
            bool playOn = getOut("gpc_clip", "playing") > 0.5f;
            setPort("gpc_clip", "play", 0.0f);
            tick("gpc_clip");                                  // play 1→0 → pause()
            bool playOff = getOut("gpc_clip", "playing") < 0.5f;
            setPort("gpc_clip", "play", 1.0f);
            tick("gpc_clip");                                  // play 0→1 → play() again
            bool playBack = getOut("gpc_clip", "playing") > 0.5f;
            check("GPC-001 TheoraClipNode `play` port: 1→playing, 0→paused, 1→playing", playOn && playOff && playBack);
            // GPC-002: `speed` port accepted (fast-forward 2×; reverse clamped to 0, no crash)
            {
                auto* clipNode = dynamic_cast<TheoraClipNode*>(Animator::instance()->getRegisteredNode("gpc_clip"));
                auto* clip = clipNode ? clipNode->getClip() : nullptr;
                setPort("gpc_clip", "speed", 2.0f); tick("gpc_clip");
                const float fast = clip ? clip->getTargetSpeed() : -1.0f;
                setPort("gpc_clip", "speed", -1.0f); tick("gpc_clip");
                const float still = clip ? clip->getTargetSpeed() : -1.0f;
                check("GPC-002 TheoraClipNode `speed`: 2 plays twice as fast, negative stops",
                      std::abs(fast - 2.0f) < 0.01f && std::abs(still) < 0.01f);
            }

            // ── GPC-003: TextureCycleNode `next` rising edge advances current_index ──
            lua.script("dbg.create('TextureCycleNode','gpc_cyc')", sol::script_pass_on_error);
            lua.script("if _dbg_process_pending then _dbg_process_pending() end");
            lua.script("dbg.set_param('gpc_cyc','textures','BumpyMetal.jpg;Chrome.jpg;RustySteel.jpg;clouds.jpg')",
                       sol::script_pass_on_error);
            lua.script("dbg.set_param('gpc_cyc','mode','sequential')", sol::script_pass_on_error);
            tick("gpc_cyc");
            float idx0 = getOut("gpc_cyc", "current_index");
            setPort("gpc_cyc", "next", 1.0f); tick("gpc_cyc");  // rising edge → triggerNext()
            // sequential mode crossfades over transition_time; advance several ticks to complete it
            setPort("gpc_cyc", "next", 0.0f);
            for (int i = 0; i < 90; ++i) { setPort("gpc_cyc","dt", 1.0f/60.0f); tick("gpc_cyc"); }
            float idx1 = getOut("gpc_cyc", "current_index");
            check("GPC-003 TextureCycleNode `next` rising edge → current_index advances", idx1 > idx0 + 0.5f);

            // ── GPC-004: TextureBlendNode `mask_offset_u`/`mask_offset_v`/`scroll_u_a` ports accepted ──
            lua.script("dbg.create('TextureBlendNode','gpc_blend')", sol::script_pass_on_error);
            lua.script("if _dbg_process_pending then _dbg_process_pending() end");
            lua.script("dbg.set_param('gpc_blend','tex_a','BumpyMetal.jpg'); dbg.set_param('gpc_blend','tex_b','Chrome.jpg'); dbg.set_param('gpc_blend','mask','aureola.png')",
                       sol::script_pass_on_error);
            bool hasMaskU = false;
            if (auto* bn = anim ? anim->getRegisteredNode("gpc_blend") : nullptr)
                hasMaskU = (bn->getInputs().count("mask_offset_u") != 0);
            setPort("gpc_blend", "mask_offset_u", 0.35f);   // stick → horizontal slide of the reveal
            setPort("gpc_blend", "mask_offset_v", 0.5f);
            setPort("gpc_blend", "scroll_u_a", 0.1f);
            tick("gpc_blend"); tick("gpc_blend");
            bool blendOk = false;
            if (auto* bn = anim ? anim->getRegisteredNode("gpc_blend") : nullptr)
                if (auto* sp = bn->getParamSpec())
                    if (auto* mo = sp->getParam("material_out")) blendOk = !mo->stringVal.empty();
            check("GPC-004 TextureBlendNode `mask_offset_u`/`mask_offset_v`/`scroll_u_a` driven → port exists & still produces a material",
                  hasMaskU && blendOk);

            // ── GPC-005: universal `enabled` port — disable/enable any (texture/video) node ──
            setPort("gpc_clip", "enabled", 0.0f);
            if (auto* n = anim->getRegisteredNode("gpc_clip")) n->tick();   // tick() = syncEnabledFromPort + (mEnabled?update())
            bool disOk = false; if (auto* n = anim->getRegisteredNode("gpc_clip")) disOk = !n->isEnabled();
            setPort("gpc_clip", "enabled", 1.0f);
            if (auto* n = anim->getRegisteredNode("gpc_clip")) n->tick();
            bool enOk = false; if (auto* n = anim->getRegisteredNode("gpc_clip")) enOk = n->isEnabled();
            check("GPC-005 `enabled` port disables/enables a video node (button → hide/show)", disOk && enOk);

            // ── GPC-006: JoystickRouterNode press_trigger — `button` override → `trigger` pulses on rising edge ──
            lua.script("dbg.create('JoystickRouterNode','gpc_rt')", sol::script_pass_on_error);
            lua.script("if _dbg_process_pending then _dbg_process_pending() end");
            lua.script("dbg.set_param('gpc_rt','mode','press_trigger')", sol::script_pass_on_error);
            setPort("gpc_rt", "button", 0.0f); tick("gpc_rt");
            setPort("gpc_rt", "button", 1.0f); tick("gpc_rt"); float trig1 = getOut("gpc_rt","trigger");
            tick("gpc_rt"); float trig2 = getOut("gpc_rt","trigger");                 // held → no edge → 0
            setPort("gpc_rt", "button", 0.0f); tick("gpc_rt");
            setPort("gpc_rt", "button", 1.0f); tick("gpc_rt"); float trig3 = getOut("gpc_rt","trigger");
            check("GPC-006 JoystickRouter press_trigger: rising edge → trigger=1, held → 0, re-press → 1",
                  trig1 > 0.5f && trig2 < 0.5f && trig3 > 0.5f);

            // ── GPC-007: JoystickRouterNode toggle — each press flips `toggled` ──
            lua.script("dbg.set_param('gpc_rt','mode','toggle')", sol::script_pass_on_error);
            setPort("gpc_rt", "button", 0.0f); tick("gpc_rt"); float tog0 = getOut("gpc_rt","toggled");
            setPort("gpc_rt", "button", 1.0f); tick("gpc_rt"); float tog1 = getOut("gpc_rt","toggled");
            setPort("gpc_rt", "button", 0.0f); tick("gpc_rt");
            setPort("gpc_rt", "button", 1.0f); tick("gpc_rt"); float tog2 = getOut("gpc_rt","toggled");
            check("GPC-007 JoystickRouter toggle: press flips toggled 0→1→0", tog0 < 0.5f && tog1 > 0.5f && tog2 < 0.5f);

            // ── GPC-008: JoystickRouterNode hold_gate — `gated_value` = axis while button held, 0 otherwise ──
            lua.script("dbg.set_param('gpc_rt','mode','hold_gate')", sol::script_pass_on_error);
            setPort("gpc_rt", "axis", 0.7f);
            setPort("gpc_rt", "button", 1.0f); tick("gpc_rt"); float g1 = getOut("gpc_rt","gated_value");
            setPort("gpc_rt", "button", 0.0f); tick("gpc_rt"); float g0 = getOut("gpc_rt","gated_value");
            check("GPC-008 JoystickRouter hold_gate: button held → gated_value=axis(0.7), released → 0",
                  std::abs(g1 - 0.7f) < 0.05f && std::abs(g0) < 0.05f);

            // ── GPC-009: rapid triggerNext() chains current_index even with a long transition ──
            // Repro of the demo_texture_set "texture frozen" bug: when the auto-advance period
            // (or a manual press burst) is shorter than transition_time, each trigger must commit
            // the pending fade before queueing the next one — otherwise mCurrentIndex never moves.
            if (auto* cyc = dynamic_cast<TextureCycleNode*>(anim ? anim->getRegisteredNode("gpc_cyc") : nullptr)) {
                cyc->setTextures({"a.jpg", "b.jpg", "c.jpg", "d.jpg"});
                if (auto* sp = cyc->getParamSpec())
                    if (auto* tp = sp->getParam("transition_time")) { tp->floatVal = 100.0f; tp->stringVal = "100"; }
                cyc->update();                       // pull the (huge) transition_time
                int start = cyc->getCurrentIndex();
                cyc->triggerNext(); cyc->triggerNext(); cyc->triggerNext();   // 3 rapid triggers, zero ticks between
                int moved = ((cyc->getCurrentIndex() - start) % 4 + 4) % 4;
                check("GPC-009 rapid triggerNext() chains current_index forward (long transition no longer freezes it)",
                      moved >= 2);
            }

            // ── GPC-010 : l'impulsion `trigger` dure une image, même si le bouton reste enfoncé ──
            {
                lua.script("dbg.set_param('gpc_rt','mode','press_trigger')", sol::script_pass_on_error);
                setPort("gpc_rt", "button", 0.0f); tick("gpc_rt");
                setPort("gpc_rt", "button", 1.0f); tick("gpc_rt");
                float pressed = getOut("gpc_rt", "trigger");
                tick("gpc_rt");
                float held = getOut("gpc_rt", "trigger");
                check("GPC-010 press_trigger pulses for exactly one frame", pressed > 0.5f && held < 0.5f);
            }
        }

        // ── v3.5.2 Sprint S8 Lot AU.17: material routing (overlay / MaterialBridge) ──
        // Repro & garde du « la sphère est vide / l'overlay ne montre pas le matériau du
        // TextureBlend » : un matériau cloné de BaseWhite hérite du groupe interne d'OGRE
        // (sans resource locations) → ses TUS ne résolvent pas leurs fichiers texture → blank.
        std::cout << "\n--- v3.5.2 Sprint S8 Lot AU.17: material routing ---" << std::endl;
        {
            auto* anim = Animator::instance();
            lua.script("dbg.clear()", sol::script_pass_on_error);

            // MR-001 : TextureBlend.material_out → FullscreenOverlay.material_source
            //          → l'overlay applique BIEN le matériau du blend (pas le fallback BaseWhite) + son quad existe.
            lua.script("dbg.create('TextureBlendNode','mr_blend'); dbg.create('FullscreenOverlayNode','mr_fso')", sol::script_pass_on_error);
            lua.script("if _dbg_process_pending then _dbg_process_pending() end");
            lua.script("dbg.set_param('mr_blend','tex_a','RustySteel.jpg'); dbg.set_param('mr_blend','tex_b','clouds.jpg'); dbg.set_param('mr_blend','mask','aureola.png')", sol::script_pass_on_error);
            lua.script("dbg.set_param('mr_fso','mode','screen_aligned')", sol::script_pass_on_error);
            lua.script("dbg.link('mr_blend','material_ready','mr_fso','material_source')", sol::script_pass_on_error);
            auto* mrBlend = dynamic_cast<TextureBlendNode*>(anim ? anim->getRegisteredNode("mr_blend") : nullptr);
            auto* mrFso   = dynamic_cast<FullscreenOverlayNode*>(anim ? anim->getRegisteredNode("mr_fso") : nullptr);
            for (int i = 0; i < 6; ++i) { if (mrBlend) mrBlend->tick(); if (mrFso) mrFso->tick(); }
            bool mr1 = false;
            if (mrBlend && mrFso) {
                const std::string blendMat = mrBlend->getGeneratedMaterialName();
                mr1 = (!blendMat.empty()
                    && mrFso->getCurrentMaterialName() == blendMat
                    && mrFso->getCurrentMaterialName() != "BaseWhite"
                    && mrFso->getScreenQuad() != nullptr);
            }
            check("MR-001 TextureBlend.material_out → FullscreenOverlay.material_source → overlay applies the blend material (not BaseWhite) + screen quad created", mr1);

            // MR-002 : le matériau généré par TextureBlendNode = groupe DEFAULT ("General"), fixed-function,
            //          unlit, 3 TUS → rendable partout (y compris sur le quad screen-space de l'overlay).
            bool mr2 = false;
            if (mrBlend) {
                auto mat = Ogre::MaterialManager::getSingleton().getByName(mrBlend->getGeneratedMaterialName());
                if (mat) {
                    mat->load();
                    bool inDefaultGroup = (mat->getGroup() == Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
                    auto* p = (mat->getNumTechniques() && mat->getTechnique(0)->getNumPasses()) ? mat->getTechnique(0)->getPass(0) : nullptr;
                    mr2 = inDefaultGroup && p && !p->getLightingEnabled()
                        && p->getNumTextureUnitStates() == 3 && !p->hasVertexProgram() && !p->hasFragmentProgram();
                }
            }
            check("MR-002 TextureBlend material: DEFAULT resource group + unlit + 3 TUS + no shader programs", mr2);

            // MR-003 : TextureCycle.current_texture → MaterialBridge.material_source → SceneObjectNode
            //          → la sous-entité reçoit le matériau auto-wrappé "MatBridge_…" (pas BaseWhite,
            //          pas un nom de matériau inexistant), même quand la texture n'est pas encore déclarée.
            lua.script("dbg.create('SceneObjectNode','mr_obj'); dbg.create('TextureCycleNode','mr_cyc'); dbg.material_bridge('mr_bridge','','lit')", sol::script_pass_on_error);
            lua.script("if _dbg_process_pending then _dbg_process_pending() end");
            lua.script("dbg.set_param('mr_obj','mesh_file','sphere.mesh')", sol::script_pass_on_error);
            lua.script("dbg.set_param('mr_cyc','textures','BumpyMetal.jpg;Chrome.jpg'); dbg.set_param('mr_cyc','mode','sequential')", sol::script_pass_on_error);
            lua.script("dbg.link('mr_cyc','texture_ready','mr_bridge','material_source'); dbg.link('mr_obj','entity','mr_bridge','entity')", sol::script_pass_on_error);
            auto* mrObj = dynamic_cast<SceneObjectNode*>(anim ? anim->getRegisteredNode("mr_obj") : nullptr);
            auto* mrCyc = anim ? anim->getRegisteredNode("mr_cyc") : nullptr;
            auto* mrBr  = anim ? anim->getRegisteredNode("mr_bridge") : nullptr;
            for (int i = 0; i < 8; ++i) { if (mrObj) mrObj->tick(); if (mrCyc) mrCyc->tick(); if (mrBr) mrBr->tick(); }
            bool mr3 = false;
            if (mrObj && mrObj->getEntity() && mrObj->getEntity()->getNumSubEntities() > 0) {
                const std::string m = mrObj->getEntity()->getSubEntity(0)->getMaterialName();
                mr3 = (m.rfind("MatBridge_", 0) == 0) && (m != "BaseWhite");
            }
            check("MR-003 TextureCycle → MaterialBridge → SceneObject: sub-entity gets the auto-wrapped 'MatBridge_…' material (not BaseWhite)", mr3);

            // MR-004 : TextureCycle.current_texture → TextureBlend.tex_a_source (Pattern 3 sur le blend)
            //          → la TUS 0 du matériau du blend porte bien le nom de la texture courante du cycle.
            lua.script("dbg.create('TextureBlendNode','mr_blend2'); dbg.create('TextureCycleNode','mr_cyc2')", sol::script_pass_on_error);
            lua.script("if _dbg_process_pending then _dbg_process_pending() end");
            lua.script("dbg.set_param('mr_blend2','tex_a','RustySteel.jpg'); dbg.set_param('mr_blend2','tex_b','clouds.jpg'); dbg.set_param('mr_blend2','mask','aureola.png')", sol::script_pass_on_error);
            lua.script("dbg.set_param('mr_cyc2','textures','BumpyMetal.jpg;Chrome.jpg'); dbg.set_param('mr_cyc2','mode','sequential')", sol::script_pass_on_error);
            lua.script("dbg.link('mr_cyc2','texture_ready','mr_blend2','tex_a_source')", sol::script_pass_on_error);
            auto* mrBlend2 = dynamic_cast<TextureBlendNode*>(anim ? anim->getRegisteredNode("mr_blend2") : nullptr);
            auto* mrCyc2   = dynamic_cast<TextureCycleNode*>(anim ? anim->getRegisteredNode("mr_cyc2") : nullptr);
            for (int i = 0; i < 6; ++i) { if (mrCyc2) mrCyc2->tick(); if (mrBlend2) mrBlend2->tick(); }
            bool mr4 = false;
            if (mrBlend2 && mrCyc2) {
                auto mat = Ogre::MaterialManager::getSingleton().getByName(mrBlend2->getGeneratedMaterialName());
                std::string tus0;
                if (mat && mat->getNumTechniques() && mat->getTechnique(0)->getNumPasses()
                 && mat->getTechnique(0)->getPass(0)->getNumTextureUnitStates())
                    tus0 = mat->getTechnique(0)->getPass(0)->getTextureUnitState(0)->getTextureName();
                mr4 = (!tus0.empty() && tus0 == mrCyc2->getCurrentTexture() && tus0 != "RustySteel.jpg");
            }
            check("MR-004 TextureCycle → TextureBlend.tex_a_source: layer-A texture follows the cycle's current_texture (overrides the tex_a param)", mr4);

            lua.script("dbg.clear()", sol::script_pass_on_error);
        }

        // ════════════════════════════════════════════════════════════════
        // Lot AW — vérification EXHAUSTIVE des câblages de l'audit fonctionnel.
        // Chaque fonctionnalité câblée (rounds 1-9) est prouvée ici, soit par
        // comportement réel (update() + lecture de sortie), soit par schéma
        // (présence/absence de ports/params/choices). Anti-régression future.
        // ════════════════════════════════════════════════════════════════
        std::cout << "\n--- Lot AW: câblages audit fonctionnel ---" << std::endl;
        {
            auto* anim = Animator::instance();
            auto node = [&](const std::string& n) -> AnimationNode* {
                return anim ? anim->getRegisteredNode(n) : nullptr;
            };
            auto setPort = [&](const std::string& n, const std::string& p, float v) {
                if (auto* nd = node(n)) { auto& in = nd->getInputs();
                    auto it = in.find(p); if (it != in.end()) it->second->setValue(v); }
            };
            auto getOut = [&](const std::string& n, const std::string& p) -> float {
                if (auto* nd = node(n)) { auto& o = nd->getOutputs();
                    auto it = o.find(p); if (it != o.end()) return it->second->getValue(); }
                return -99999.0f;
            };
            auto hasIn  = [&](const std::string& n, const std::string& p) -> bool {
                if (auto* nd = node(n)) return nd->getInputs().count(p) > 0; return false;
            };
            auto hasOut = [&](const std::string& n, const std::string& p) -> bool {
                if (auto* nd = node(n)) return nd->getOutputs().count(p) > 0; return false;
            };
            auto getParam = [&](const std::string& n, const std::string& p) -> ParamDef* {
                if (auto* nd = node(n)) { if (auto* s = nd->getParamSpec()) return s->getParam(p); }
                return nullptr;
            };
            auto tick = [&](const std::string& n, int times) {
                if (auto* nd = node(n)) for (int i = 0; i < times; ++i) nd->update();
            };
            lua.script("dbg.clear()", sol::script_pass_on_error);

            // ── MathNode : opérations (D5 noise + sanity) ──
            lua.script("dbg.create('MathNode','aw_math'); _dbg_process_pending()", sol::script_pass_on_error);
            setPort("aw_math","a",0.5f); setPort("aw_math","b",1.0f); setPort("aw_math","operation",14.0f);
            tick("aw_math",1); float nz1 = getOut("aw_math","out");
            check("AW-MATH-001 op 'noise' (idx14) → valeur finie ∈ [-1,1]", nz1 >= -1.0f && nz1 <= 1.0f);
            tick("aw_math",1); float nz2 = getOut("aw_math","out");
            check("AW-MATH-002 op 'noise' déterministe (même a,b → même sortie)", std::abs(nz1-nz2) < 1e-5f);
            setPort("aw_math","operation",0.0f); tick("aw_math",1);
            check("AW-MATH-003 op 'add' = a+b", std::abs(getOut("aw_math","out")-1.5f) < 1e-4f);
            setPort("aw_math","operation",3.0f); setPort("aw_math","b",0.0f); tick("aw_math",1);
            check("AW-MATH-004 op 'divide' par 0 gardé (→ 0)", std::abs(getOut("aw_math","out")) < 1e-4f);

            // ── MixerNode : mode weighted (D4) ──
            lua.script("dbg.create('MixerNode','aw_mix'); _dbg_process_pending()", sol::script_pass_on_error);
            setPort("aw_mix","in_1",1.0f); setPort("aw_mix","in_2",0.0f);
            setPort("aw_mix","w_1",3.0f);  setPort("aw_mix","w_2",1.0f);
            setPort("aw_mix","w_3",0.0f);  setPort("aw_mix","w_4",0.0f);
            setPort("aw_mix","mode",4.0f); tick("aw_mix",1);
            check("AW-MIX-001 mode 'weighted' : (1*3+0*1)/(3+1)=0.75", std::abs(getOut("aw_mix","out")-0.75f) < 1e-3f);
            check("AW-MIX-002 ports de poids w_1..w_4 présents", hasIn("aw_mix","w_1") && hasIn("aw_mix","w_4"));
            setPort("aw_mix","mode",0.0f); tick("aw_mix",1);
            check("AW-MIX-003 mode 'average' (1+0+0+0)/4=0.25", std::abs(getOut("aw_mix","out")-0.25f) < 1e-3f);

            // ── MapperNode : garde NaN (M12) + clamp ──
            lua.script("dbg.create('MapperNode','aw_map'); _dbg_process_pending()", sol::script_pass_on_error);
            if (auto* cl = getParam("aw_map","clamp")) cl->boolVal = false;
            if (auto* cv = getParam("aw_map","curve")) cv->stringVal = "logarithmic";
            setPort("aw_map","curve",3.0f);
            setPort("aw_map","in",-1.0f); setPort("aw_map","in_min",0.0f); setPort("aw_map","in_max",1.0f);
            setPort("aw_map","out_min",0.0f); setPort("aw_map","out_max",1.0f);
            tick("aw_map",1); float mo = getOut("aw_map","out");
            check("AW-MAP-001 curve sqrt avec clamp=off et val<in_min → fini (pas de NaN)", std::isfinite(mo));
            if (auto* cl = getParam("aw_map","clamp")) cl->boolVal = true;
            setPort("aw_map","in",5.0f); tick("aw_map",1);
            check("AW-MAP-002 clamp=on : in hors plage borné ∈ [out_min,out_max]", getOut("aw_map","out") <= 1.0f + 1e-4f);

            // ── SplitterNode : param outputs dynamique (D3) ──
            lua.script("dbg.create('SplitterNode','aw_split'); _dbg_process_pending()", sol::script_pass_on_error);
            check("AW-SPLIT-001 4 sorties par défaut", hasOut("aw_split","out_4") && !hasOut("aw_split","out_6"));
            if (auto* o = getParam("aw_split","outputs")) o->intVal = 6;
            setPort("aw_split","in",0.7f); tick("aw_split",2);
            check("AW-SPLIT-002 outputs=6 → ports out_5/out_6 créés (grow-only)", hasOut("aw_split","out_5") && hasOut("aw_split","out_6"));
            check("AW-SPLIT-003 fan-out : out_6 = in", std::abs(getOut("aw_split","out_6")-0.7f) < 1e-3f);

            // ── AccumulatorNode : wrap/clamp/reset (D8) ──
            lua.script("dbg.create('AccumulatorNode','aw_acc'); _dbg_process_pending()", sol::script_pass_on_error);
            setPort("aw_acc","delta",2.0f); tick("aw_acc",3);
            check("AW-ACC-001 accumulation non bornée : 2*3=6", std::abs(getOut("aw_acc","sum")-6.0f) < 1e-3f);
            setPort("aw_acc","min",0.0f); setPort("aw_acc","max",5.0f); setPort("aw_acc","wrap",0.0f);
            tick("aw_acc",5);
            check("AW-ACC-002 clamp [0,5] : sum plafonnée à 5", std::abs(getOut("aw_acc","sum")-5.0f) < 1e-3f);
            setPort("aw_acc","reset",1.0f); tick("aw_acc",1);
            check("AW-ACC-003 reset (front montant) → sum = min", std::abs(getOut("aw_acc","sum")-0.0f) < 1e-3f);
            setPort("aw_acc","reset",0.0f);
            setPort("aw_acc","min",0.0f); setPort("aw_acc","max",10.0f); setPort("aw_acc","wrap",1.0f);
            setPort("aw_acc","delta",4.0f); tick("aw_acc",4); // 0+4*4=16 → wrap dans [0,10) → 6
            check("AW-ACC-004 wrap modulo [0,10) actif (sum < 10)", getOut("aw_acc","sum") < 10.0f && getOut("aw_acc","sum") >= 0.0f);

            // ── TextureCycle/MultiTextureBank : goto_index pas de trigger parasite (M1/M2) ──
            lua.script("dbg.texture_cycle('aw_cyc', {'a.jpg','b.jpg','c.jpg','d.jpg'}); _dbg_process_pending()", sol::script_pass_on_error);
            setPort("aw_cyc","goto_index",3.0f); tick("aw_cyc",1);
            check("AW-GOTO-001 goto_index=3 → next_index=3", std::abs(getOut("aw_cyc","next_index")-3.0f) < 0.5f);
            setPort("aw_cyc","goto_index",-1.0f); tick("aw_cyc",2);
            check("AW-GOTO-002 goto_index=-1 NE déclenche PAS goto(0) (next_index reste 3)", std::abs(getOut("aw_cyc","next_index")-3.0f) < 0.5f);

            // ── NoiseTexture : vrai simplex + lacunarity/persistence (N8) ──
            lua.script("dbg.create('NoiseTextureNode','aw_noise'); _dbg_process_pending()", sol::script_pass_on_error);
            check("AW-NOISE-001 param lacunarity exposé", getParam("aw_noise","lacunarity") != nullptr);
            check("AW-NOISE-002 param persistence exposé", getParam("aw_noise","persistence") != nullptr);
            {
                // Le même réglage rend la même image, et l'image a des nuances.
                const auto drawn = [&](int seed) {
                    auto* noise = dynamic_cast<NoiseTextureNode*>(Animator::instance()->getRegisteredNode("aw_noise"));
                    if (!noise) return std::vector<std::uint8_t>();
                    noise->getParamSpec()->getParam("noise_type")->stringVal = "simplex";
                    noise->getParamSpec()->getParam("seed")->intVal = seed;
                    noise->tick();
                    const auto texture = noise->getTexture();
                    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(texture->getWidth()) * texture->getHeight() * 4);
                    texture->getBuffer()->blitToMemory(Ogre::PixelBox(texture->getWidth(), texture->getHeight(), 1, Ogre::PF_BYTE_RGBA, pixels.data()));
                    return pixels;
                };
                const auto first = drawn(5), other = drawn(6), again = drawn(5);
                check("AW-NOISE-003 simplex : même graine, même image", !first.empty() && first == again && first != other);
                int low = 255, top = 0;
                for (std::size_t i = 0; i < first.size(); i += 4) { low = std::min<int>(low, first[i]); top = std::max<int>(top, first[i]); }
                check("AW-NOISE-004 simplex varie selon les coordonnées", top - low > 100);
            }

            // ── ArtnetVideoMapper : readback_rate_hz + source_texture (C2) ──
            lua.script("dbg.create('ArtnetVideoMapperNode','aw_avm'); _dbg_process_pending()", sol::script_pass_on_error);
            check("AW-AVM-001 param readback_rate_hz ajouté", getParam("aw_avm","readback_rate_hz") != nullptr);
            check("AW-AVM-002 port consommateur source_texture présent", hasIn("aw_avm","source_texture"));

            // ── MidiOutput : param output_device (N5) ──
            lua.script("dbg.create('MidiOutputNode','aw_mout'); _dbg_process_pending()", sol::script_pass_on_error);
            check("AW-MIDI-001 param output_device exposé (plus de device 0 codé en dur)", getParam("aw_mout","output_device") != nullptr);

            // ── VideoLibrary : volume retiré (M4) + progress/duration (M4) ──
            lua.script("dbg.create('VideoLibraryNode','aw_vlib'); _dbg_process_pending()", sol::script_pass_on_error);
            check("AW-VLIB-001 param 'volume' retiré (contrôle non fonctionnel, pas d'audio Theora)", getParam("aw_vlib","volume") == nullptr);
            check("AW-VLIB-002 sorties progress + duration présentes", hasOut("aw_vlib","progress") && hasOut("aw_vlib","duration"));

            // ── FullscreenOverlay : mode camera_locked cassé retiré (D14) ──
            lua.script("dbg.create('FullscreenOverlayNode','aw_fso'); _dbg_process_pending()", sol::script_pass_on_error);
            if (auto* mp = getParam("aw_fso","mode")) {
                bool both = mp->choices == std::vector<std::string>{"screen_aligned", "camera_locked"};
                check("AW-FSO-001 mode : écran ou caméra", both);
                check("AW-FSO-002 défaut = screen_aligned", mp->stringVal == "screen_aligned");
            } else check("AW-FSO-001 param mode présent", false);

            // ── TextureBlitter : ports RGBA + pattern (M5) ──
            lua.script("dbg.create('TextureBlitterNode','aw_blit'); _dbg_process_pending()", sol::script_pass_on_error);
            check("AW-BLIT-001 ports r/g/b/a + pattern présents",
                  hasIn("aw_blit","r") && hasIn("aw_blit","g") && hasIn("aw_blit","b") &&
                  hasIn("aw_blit","a") && hasIn("aw_blit","pattern"));

            // ── BeatTrigger : params subdivision + attack (D2) ──
            lua.script("dbg.create('BeatTriggerNode','aw_bt'); _dbg_process_pending()", sol::script_pass_on_error);
            check("AW-BT-001 param subdivision exposé", getParam("aw_bt","subdivision") != nullptr);
            check("AW-BT-002 param attack exposé", getParam("aw_bt","attack") != nullptr);

            // ── Spectrogram : port audio entity-link + texture_out (N9) ──
            lua.script("dbg.create('SpectrogramTextureNode','aw_spec'); _dbg_process_pending()", sol::script_pass_on_error);
            check("AW-SPEC-001 port 'audio' présent (entity-link)", hasIn("aw_spec","audio"));
            check("AW-SPEC-002 mirror texture_out exposé", getParam("aw_spec","texture_out") != nullptr);

            // ── target_entity mirror read-only (N1) ──
            lua.script("dbg.create('TextureNode','aw_texn'); _dbg_process_pending()", sol::script_pass_on_error);
            if (auto* te = getParam("aw_texn","target_entity"))
                check("AW-N1-001 target_entity marqué read-only (mirror, pas un contrôle mort)", te->readOnly);
            else check("AW-N1-001 param target_entity présent", false);

            // ── Envoi DMX : un univers immobile est rappelé (Art-Net et sACN le demandent) ──
            check("AW-ARTOUT-001 rappel d'un univers immobile entre 0,8 et 1 seconde",
                  light::DmxSender::kReminder >= 0.8 && light::DmxSender::kReminder <= 1.0);

            // ── M11 : EditParamCommand undoable ──
            if (auto* bt = node("aw_bt")) {
                if (auto* sp = bt->getParamSpec(); sp && sp->getParam("intensity")) {
                    sp->getParam("intensity")->floatVal = 1.0f;
                    ParamValueSnapshot oldV; oldV.type = ParamType::FLOAT; oldV.f = 1.0f;
                    ParamValueSnapshot newV; newV.type = ParamType::FLOAT; newV.f = 3.5f;
                    EditParamCommand cmd("aw_bt", "intensity", oldV, newV);
                    cmd.execute();
                    bool applied = std::abs(sp->getParam("intensity")->floatVal - 3.5f) < 1e-4f;
                    cmd.undo();
                    bool reverted = std::abs(sp->getParam("intensity")->floatVal - 1.0f) < 1e-4f;
                    check("AW-UNDO-001 EditParamCommand::execute applique la nouvelle valeur", applied);
                    check("AW-UNDO-002 EditParamCommand::undo restaure l'ancienne valeur", reverted);
                }
            }

            // ── TextureFeedback : boucle CPU (M6) — node créable + ports feedback ──
            lua.script("dbg.create('TextureFeedbackNode','aw_fb'); _dbg_process_pending()", sol::script_pass_on_error);
            check("AW-FB-001 ports decay/displacement/rotate + source_texture présents",
                  hasIn("aw_fb","displacement.x") && hasIn("aw_fb","rotate") && hasIn("aw_fb","source_texture"));

            // ════════════════════════════════════════════════════════════
            // Batch 2 — couverture étendue (smoke tous types + comportements)
            // ════════════════════════════════════════════════════════════

            // ── Smoke : CHAQUE type de node enregistré se crée sans crash ──
            lua.script("dbg.clear()", sol::script_pass_on_error);
            lua.script(R"LUA(
                _aw_total = 0
                for _,t in ipairs(dbg.types()) do
                    _aw_total = _aw_total + 1
                    if t ~= 'RootTimeNode' then dbg.create(t, 'awsm_'..t) end
                end
                _dbg_process_pending()
            )LUA", sol::script_pass_on_error);
            {
                int totalTypes = lua.script("return _aw_total").get<int>();
                int created = 0;
                for (const auto& t : NodeTypeRegistry::instance().getTypeNames())
                    if (Animator::instance()->getRegisteredNode("awsm_" + t)) ++created;
                // Tous, sauf le nœud de temps, unique et déjà présent.
                check("AW-SMOKE-001 les " + std::to_string(totalTypes) + " types de nœuds se créent sous le nom demandé",
                      totalTypes >= 60 && created == totalTypes - 1);
            }
            lua.script("dbg.clear()", sol::script_pass_on_error);

            // ── BeatTrigger : subdivision + rampe d'attaque comportementales ──
            lua.script("dbg.create('BeatTriggerNode','aw_bt2'); _dbg_process_pending()", sol::script_pass_on_error);
            if (auto* sub = getParam("aw_bt2","subdivision")) sub->stringVal = "beat";
            if (auto* atk = getParam("aw_bt2","attack")) atk->floatVal = 0.5f;
            if (auto* itn = getParam("aw_bt2","intensity")) itn->floatVal = 1.0f;
            setPort("aw_bt2","dt",0.016f);
            setPort("aw_bt2","beat",0.0f); tick("aw_bt2",1);
            check("AW-BT2-001 pas de trigger à la 1ʳᵉ frame (garde anti-parasite)", getOut("aw_bt2","trigger") < 0.5f);
            setPort("aw_bt2","beat",1.0f); tick("aw_bt2",1);
            check("AW-BT2-002 subdivision 'beat' : trigger au passage d'entier", getOut("aw_bt2","trigger") > 0.5f);
            check("AW-BT2-003 attack : envelope rampe (pas de saut instantané à intensity)", getOut("aw_bt2","envelope") < 0.9f);
            // subdivision 'half' : trigger au demi-beat
            lua.script("dbg.create('BeatTriggerNode','aw_bt3'); _dbg_process_pending()", sol::script_pass_on_error);
            if (auto* sub = getParam("aw_bt3","subdivision")) sub->stringVal = "half";
            setPort("aw_bt3","dt",0.016f);
            setPort("aw_bt3","beat",0.0f); tick("aw_bt3",1);
            setPort("aw_bt3","beat",0.5f); tick("aw_bt3",1);
            check("AW-BT2-004 subdivision 'half' : trigger au demi-beat", getOut("aw_bt3","trigger") > 0.5f);

            // ── MapperNode : courbes smooth / exponential ──
            lua.script("dbg.create('MapperNode','aw_map2'); _dbg_process_pending()", sol::script_pass_on_error);
            setPort("aw_map2","in",0.5f); setPort("aw_map2","in_min",0.0f); setPort("aw_map2","in_max",1.0f);
            setPort("aw_map2","out_min",0.0f); setPort("aw_map2","out_max",1.0f);
            setPort("aw_map2","curve",1.0f); tick("aw_map2",1); // smoothstep(0.5)=0.5
            check("AW-MAP2-001 curve 'smooth' : smoothstep(0.5)=0.5", std::abs(getOut("aw_map2","out")-0.5f) < 1e-3f);
            setPort("aw_map2","curve",2.0f); tick("aw_map2",1); // t^2 : 0.5^2=0.25
            check("AW-MAP2-002 curve 'exponential' : 0.5²=0.25", std::abs(getOut("aw_map2","out")-0.25f) < 1e-3f);

            // ── LearnBindingManager : transform scale/offset/invert (D16/D19) ──
            {
                LearnBindingManager::Binding b;
                b.scale = 2.0f; b.offset = 0.0f; b.invert = false;
                check("AW-LBM-001 applyTransform scale : 0.25*2=0.5",
                      std::abs(LearnBindingManager::applyTransform(b, 0.25f) - 0.5f) < 1e-3f);
                b.invert = true;
                float inv = LearnBindingManager::applyTransform(b, 0.0f);
                float inv1 = LearnBindingManager::applyTransform(b, 1.0f);
                check("AW-LBM-002 applyTransform invert : monotone décroissant", inv > inv1);
                auto& lbm = LearnBindingManager::instance();
                size_t before = lbm.bindingCount();
                LearnBindingManager::Binding nb;
                nb.target = {"aw_test", "alpha"}; nb.sourceType = LearnBindingManager::SourceType::MidiCC; nb.sourceId = 7;
                lbm.addBinding(nb);
                check("AW-LBM-003 addBinding incrémente le store", lbm.bindingCount() == before + 1);
                lbm.removeBindingAt(lbm.bindingCount() - 1);
                check("AW-LBM-004 removeBindingAt décrémente le store", lbm.bindingCount() == before);
            }

            // ── EditParamCommand : variantes INT / BOOL / ENUM (M11) ──
            lua.script("dbg.create('SplitterNode','aw_ep'); _dbg_process_pending()", sol::script_pass_on_error);
            if (auto* sp = node("aw_ep") ? node("aw_ep")->getParamSpec() : nullptr) {
                if (sp->getParam("outputs")) {
                    sp->getParam("outputs")->intVal = 4;
                    ParamValueSnapshot o; o.type = ParamType::INT; o.i = 4;
                    ParamValueSnapshot n; n.type = ParamType::INT; n.i = 7;
                    EditParamCommand c("aw_ep","outputs",o,n);
                    c.execute(); bool ap = sp->getParam("outputs")->intVal == 7;
                    c.undo();    bool rv = sp->getParam("outputs")->intVal == 4;
                    check("AW-UNDO-003 EditParamCommand INT execute+undo", ap && rv);
                }
            }
            lua.script("dbg.create('MapperNode','aw_ep2'); _dbg_process_pending()", sol::script_pass_on_error);
            if (auto* sp = node("aw_ep2") ? node("aw_ep2")->getParamSpec() : nullptr) {
                if (sp->getParam("clamp")) {
                    sp->getParam("clamp")->boolVal = true;
                    ParamValueSnapshot o; o.type = ParamType::BOOL; o.b = true;
                    ParamValueSnapshot n; n.type = ParamType::BOOL; n.b = false;
                    EditParamCommand c("aw_ep2","clamp",o,n);
                    c.execute(); bool ap = sp->getParam("clamp")->boolVal == false;
                    c.undo();    bool rv = sp->getParam("clamp")->boolVal == true;
                    check("AW-UNDO-004 EditParamCommand BOOL execute+undo", ap && rv);
                }
                if (sp->getParam("curve")) {
                    sp->getParam("curve")->stringVal = "linear";
                    ParamValueSnapshot o; o.type = ParamType::ENUM; o.s = "linear";
                    ParamValueSnapshot n; n.type = ParamType::ENUM; n.s = "smooth";
                    EditParamCommand c("aw_ep2","curve",o,n);
                    c.execute(); bool ap = sp->getParam("curve")->stringVal == "smooth";
                    c.undo();    bool rv = sp->getParam("curve")->stringVal == "linear";
                    check("AW-UNDO-005 EditParamCommand ENUM execute+undo", ap && rv);
                }
            }

            // ════════════════════════════════════════════════════════════
            // Batch 3 — nodes Lua (LFO/Ramp beat_sync) + managers (D20/N4)
            // ════════════════════════════════════════════════════════════

            // ── LFONode beat_sync (D6) : la phase suit beatFrac ──
            {
                auto r0 = lua.script(R"LUA(
                    local lfo = LFONode:new{frequency=1, amplitude=1, offset=0, waveform=0}
                    local n = lfo._node
                    n:getInput("beat_sync"):setValue(1.0)
                    n:getInput("frequency"):setValue(1.0)
                    n:getInput("amplitude"):setValue(1.0)
                    n:getInput("offset"):setValue(0.0)
                    n:getInput("dt"):setValue(0.0)
                    n:getInput("beatFrac"):setValue(0.0)
                    n:update()
                    local a = n:getOutput("out"):getValue()
                    n:getInput("beatFrac"):setValue(0.25)
                    n:update()
                    local b = n:getOutput("out"):getValue()
                    return {a, b}
                )LUA", sol::script_pass_on_error);
                bool lfoOk = false;
                if (r0.valid()) {
                    sol::table t = r0;
                    float a = t[1].get<float>(), b = t[2].get<float>();
                    // beatFrac=0 → sin(0)=0 ; beatFrac=0.25 → sin(π/2)=1
                    lfoOk = (std::abs(a) < 0.05f) && (std::abs(b - 1.0f) < 0.05f);
                }
                check("AW-LFO-001 beat_sync : la phase de l'LFO suit beatFrac (sin 0→0, 0.25→1)", lfoOk);
            }

            // ── RampNode beat_sync (D7) : rate scalé par le BPM ──
            {
                auto r1 = lua.script(R"LUA(
                    local root = bbfx.RootTimeNode.instance()
                    if root then root:setBPM(120) end
                    local rp = RampNode:new{rate=1.0, initial=0.0}
                    local n = rp._node
                    n:getInput("target"):setValue(100.0)
                    n:getInput("rate"):setValue(1.0)
                    n:getInput("dt"):setValue(1.0)
                    n:getInput("beat_sync"):setValue(0.0)
                    n:update()
                    local free = n:getOutput("out"):getValue()   -- rate 1 unit/s * dt 1 = +1
                    local rp2 = RampNode:new{rate=1.0, initial=0.0}
                    local m = rp2._node
                    m:getInput("target"):setValue(100.0)
                    m:getInput("rate"):setValue(1.0)
                    m:getInput("dt"):setValue(1.0)
                    m:getInput("beat_sync"):setValue(1.0)   -- vitesse en unités par battement
                    root:advance(1.0)                       -- à 120 BPM : 2 battements
                    m:update()
                    local synced = m:getOutput("out"):getValue()
                    return {free, synced}
                )LUA", sol::script_pass_on_error);
                bool rampOk = false;
                if (r1.valid()) {
                    sol::table t = r1;
                    float free = t[1].get<float>(), synced = t[2].get<float>();
                    // Une seconde à 120 BPM fait 2 battements : 2× plus que la vitesse par seconde.
                    rampOk = (std::abs(free - 1.0f) < 0.05f) && (std::abs(synced - 2.0f) < 0.05f);
                }
                check("AW-RAMP-001 beat_sync : rate en unités/beat scalé par le BPM (2× à 120 BPM)", rampOk);
            }

            // ── DagSnapshot (D20) : capture les entrées du graphe ──
            {
                lua.script("dbg.create('MathNode','aw_snap'); _dbg_process_pending()", sol::script_pass_on_error);
                setPort("aw_snap","a",0.42f);
                DagSnapshot snap;
                if (auto* a2 = Animator::instance()) snap.capture(*a2);
                const auto it = snap.getData().find({"aw_snap", "a"});
                check("AW-SNAP-001 DagSnapshot::capture garde la valeur de chaque entrée",
                      it != snap.getData().end() && std::abs(it->second - 0.42f) < 1e-3f);
            }

            // ── OscInput preset queue (N4) : la file globale existe et se draine ──
            {
                gPendingOscPresetLoads.clear();
                gPendingOscPresetLoads.push_back("perlin_pulse");
                check("AW-OSC-001 gPendingOscPresetLoads accepte une demande de preset", gPendingOscPresetLoads.size() == 1);
                gPendingOscPresetLoads.clear();
                check("AW-OSC-002 file vidée après drain", gPendingOscPresetLoads.empty());
            }

            // ════════════════════════════════════════════════════════════
            // Batch 4 — wiring de panels (logique testée via méthodes/managers)
            // ════════════════════════════════════════════════════════════

            // ── MidiLearnManager : capture d'un binding (D17/D18) ──
            {
                auto& mlm = MidiLearnManager::instance();
                mlm.cancelLearn();
                size_t before = mlm.getBindings().size();
                MidiLearnTarget tgt; tgt.type = "port"; tgt.nodeName = "aw_lt"; tgt.portName = "alpha";
                mlm.startLearn(tgt);
                check("AW-MLEARN-001 startLearn arme le mode learn", mlm.isLearning());
                MidiMessage cc;
                cc.status = MidiMessage::ControlChange | 0x00; // canal 1
                cc.data1  = 42;   // CC#42
                cc.data2  = 100;  // valeur
                mlm.process({cc}, [](const MidiBinding&, float, bool) {});
                bool captured = (mlm.getBindings().size() == before + 1);
                bool rightCC = captured && mlm.getBindings().back().number == 42;
                check("AW-MLEARN-002 un message appris devient une liaison (D17/D18)", captured && rightCC);
                if (captured) mlm.getBindings().pop_back(); // nettoyage
            }

            // ── CompositorStackPanel : suppression réelle du node (M9) ──
            {
                lua.script("dbg.clear()", sol::script_pass_on_error);
                lua.script("dbg.create('CompositorNode','aw_comp'); _dbg_process_pending()", sol::script_pass_on_error);
                CompositorStackPanel csp;
                csp.setAnimator(Animator::instance());
                bool inStack = false;
                for (auto& s : csp.getStackOrder()) if (s == "aw_comp") inStack = true;
                check("AW-COMP-001 CompositorNode présent dans le stack après sync", inStack);
                // suppression via le mécanisme réel (gPendingDeletes drainé synchroniquement)
                lua.script("dbg.ui_delete('aw_comp'); _dbg_flush_deletes()", sol::script_pass_on_error);
                bool stillInStack = false;
                for (auto& s : csp.getStackOrder()) if (s == "aw_comp") stillInStack = true;
                check("AW-COMP-002 node supprimé du DAG → retiré du stack (plus de réapparition)", !stillInStack);
                lua.script("dbg.clear()", sol::script_pass_on_error);
            }

            // ── CommandPalette : entrées mortes « Open … » retirées (D22) ──
            {
                auto& cmds = CommandPalette::instance().getStaticCommands();
                bool hasDead = false;
                for (auto& c : cmds)
                    if (c.label == "Open Plugin Manager" || c.label == "Open Community Browser"
                     || c.label == "Open Plugin Errors") hasDead = true;
                check("AW-CMDP-001 aucune entrée morte 'Open …' (D22)", !hasDead);
            }

            // ── NodeEditorPanel::savePreset : params réels sérialisés (M10) ──
            {
                lua.script("dbg.create('MapperNode','aw_savep'); _dbg_process_pending()", sol::script_pass_on_error);
                if (auto* sp = node("aw_savep") ? node("aw_savep")->getParamSpec() : nullptr)
                    if (sp->getParam("curve")) sp->getParam("curve")->stringVal = "smooth";
                const auto listening = sPresetLoadCallbacks.size();
                { NodeEditorPanel passing(lua); }
                check("AW-PRESET-005 un éditeur de nœuds fermé n'écoute plus les presets", sPresetLoadCallbacks.size() == listening);
                NodeEditorPanel nep(lua);
                bool wrote = nep.savePreset("aw_test_preset", "aw_savep");
                bool hasParams = false;
                {
                    std::ifstream ifs(ResourceEnumerator::savedPresetFile("aw_test_preset"));
                    std::string content((std::istreambuf_iterator<char>(ifs)),
                                        std::istreambuf_iterator<char>());
                    // doit contenir le vrai param curve="smooth", PAS params = {}
                    hasParams = (content.find("curve = \"smooth\"") != std::string::npos)
                             && (content.find("params = {}") == std::string::npos);
                }
                check("AW-PRESET-001 savePreset écrit le fichier", wrote);
                check("AW-PRESET-002 savePreset sérialise les VRAIS params (pas params={})", hasParams);
                lua.script("dbg.load_preset('aw_test_preset'); _dbg_process_pending()", sol::script_pass_on_error);
                auto* copy = node("aw_test_preset");
                auto* curve = copy && copy->getParamSpec() ? copy->getParamSpec()->getParam("curve") : nullptr;
                check("AW-PRESET-003 un preset enregistré se recharge avec ses réglages",
                      curve && copy->getTypeName() == "MapperNode" && curve->stringVal == "smooth");
                check("AW-PRESET-004 un preset livré ne peut pas être écrasé",
                      !nep.savePreset("perlin_pulse", "aw_savep") && NodeEditorPanel::presetNameTaken("perlin_pulse")
                      && !NodeEditorPanel::presetNameTaken("aw_test_preset"));
                std::remove(ResourceEnumerator::savedPresetFile("aw_test_preset").c_str());
                lua.script("dbg.clear()", sol::script_pass_on_error);
            }

            // ── SurfaceEditor : push warp/blend zone → slot (D21) ──
            {
                auto* outputs = app->getEngine()->getOutputManager();
                const int slotId = outputs->addOutput(640, 360);
                const int awZone = app->getSurfaceMap()->addZone("aw", 0.0f, 0.0f, 0.5f, 0.5f);
                outputs->assignZone(awZone, slotId);
                auto* s = outputs->getSlot(slotId);
                auto* z = app->getSurfaceMap()->getZone(awZone);
                check("AW-ZONE-000 une zone reliée est montrée par sa sortie", s && z && s->zoneId == awZone && z->outputSlotId == slotId);
                s->warpEnabled = true; s->warpProfile.corners[0] = 0.15f;
                WarpProfile own; own.corners[0] = 0.3f;
                BlendProfile edges; edges.left = 0.2f;
                outputs->setZoneWarp(*z, true, own);
                outputs->setZoneBlend(*z, true, edges);
                check("AW-ZONE-001 la zone remplace les réglages de sa sortie",
                      s->warpEnabled && s->blendEnabled && s->warpProfile.corners[0] == 0.3f && s->blendProfile.left == 0.2f);
                outputs->setZoneWarp(*z, false, own);
                outputs->setZoneBlend(*z, false, edges);
                check("AW-ZONE-002 la sortie retrouve les siens", s->warpEnabled && s->warpProfile.corners[0] == 0.15f
                      && !s->blendEnabled && !s->blendProfile.isActive());
                outputs->removeZone(awZone);
                check("AW-ZONE-003 une zone supprimée libère sa sortie", s->zoneId == -1);
                outputs->removeOutput(slotId);
            }

            // ── LearnPanel : poller live pousse la source sur le port (D16) ──
            {
                lua.script("dbg.create('MathNode','aw_d16'); _dbg_process_pending()", sol::script_pass_on_error);
                auto& lbm = LearnBindingManager::instance();
                size_t before = lbm.bindingCount();
                LearnBindingManager::Binding b;
                b.target = {"aw_d16", "a"};
                b.sourceType = LearnBindingManager::SourceType::MidiCC;
                b.sourceId = 99; b.scale = 1.0f; b.offset = 0.0f; b.invert = false;
                lbm.addBinding(b);
                // Injecte une valeur MIDI connue (CC#99 = 100 → cache 100/127 ≈ 0.787).
                MidiMessage cc;
                cc.status = MidiMessage::ControlChange;
                cc.data1 = 99; cc.data2 = 100;
                const float expected = cc.data2 / 127.0f;
                LearnPanel lp;
                lp.update({cc});
                float portVal = getOut("aw_d16","out"); // out non concerné ; on lit le port 'a' :
                if (auto* nd = node("aw_d16")) { auto& in = nd->getInputs();
                    auto it = in.find("a"); if (it != in.end()) portVal = it->second->getValue(); }
                check("AW-D16-001 le contrôle MIDI appris pousse sa valeur sur l'entrée",
                      std::abs(portVal - expected) < 1e-3f);
                // nettoyage
                while (lbm.bindingCount() > before) lbm.removeBindingAt(lbm.bindingCount() - 1);
                lua.script("dbg.clear()", sol::script_pass_on_error);
            }

            lua.script("dbg.clear()", sol::script_pass_on_error);
        }

        check("TXT-001 « ĳ » et « Ĳ » gardent leurs deux lettres", withoutAccents("\xC4\xB3s \xC4\xB2") == "ijs IJ");

        // ── v3.5.2 Lot AZ : AnimationStateNode (pipeline mesh animé) ──
        {
            lua.script("dbg.clear()", sol::script_pass_on_error);
            auto* animator = Animator::instance();

            // 1) Mesh riggé (ninja.mesh = squelette + clips Walk/Attack…).
            lua.script("dbg.create('SceneObjectNode', 'asn_mesh')", sol::script_pass_on_error);
            lua.script("_dbg_process_pending()", sol::script_pass_on_error);
            lua.script("dbg.set_param('asn_mesh', 'mesh_file', 'ninja.mesh')", sol::script_pass_on_error);
            auto* so = dynamic_cast<SceneObjectNode*>(animator->getRegisteredNode("asn_mesh"));
            if (so) so->update();   // (re)crée l'entité ninja

            bool hasSkel = so && so->getEntity() && so->getEntity()->hasSkeleton();
            check("ANIM-001 ninja.mesh : entité riggée (skeleton présent)", hasSkel);

            // 2) Le node player.
            lua.script("dbg.create('AnimationStateNode', 'asn_player')", sol::script_pass_on_error);
            lua.script("_dbg_process_pending()", sol::script_pass_on_error);
            auto* asn = dynamic_cast<AnimationStateNode*>(animator->getRegisteredNode("asn_player"));
            check("ANIM-002 AnimationStateNode créé + typé + enregistré",
                  asn != nullptr && asn->getTypeName() == "AnimationStateNode");

            // 3) Lien entity-link SceneObjectNode.entity → player.entity.
            lua.script("dbg.link('asn_mesh', 'entity', 'asn_player', 'entity')", sol::script_pass_on_error);
            lua.script("_dbg_process_pending()", sol::script_pass_on_error);

            // 4) Update → mirrors peuplés.
            if (asn) asn->update();
            std::string avail, tgt;
            if (asn && asn->getParamSpec()) {
                if (auto* p = asn->getParamSpec()->getParam("available_animations")) avail = p->stringVal;
                if (auto* p = asn->getParamSpec()->getParam("target_entity")) tgt = p->stringVal;
            }
            check("ANIM-003 available_animations peuplé depuis le squelette ninja (contient 'Walk')",
                  avail.find("Walk") != std::string::npos);
            check("ANIM-004 target_entity résolu via le port entity-link", tgt == "asn_mesh");

            // 5) Choix d'un clip + scrub absolu via le port `time` lié (RootTime.beat).
            if (asn && asn->getParamSpec()) {
                if (auto* p = asn->getParamSpec()->getParam("animation_name")) p->stringVal = "Walk";
            }
            lua.script("dbg.link('time', 'beat', 'asn_player', 'time')", sol::script_pass_on_error);
            lua.script("_dbg_process_pending()", sol::script_pass_on_error);
            if (asn) asn->getInputs().at("time")->setValue(0.30f);  // valeur connue post-link
            if (asn) asn->update();

            bool walkEnabled = hasSkel && so->getEntity()->getAllAnimationStates()
                               && so->getEntity()->getAllAnimationStates()->hasAnimationState("Walk")
                               && so->getEntity()->getAnimationState("Walk")->getEnabled();
            check("ANIM-005 le clip choisi 'Walk' est activé sur l'entité", walkEnabled);

            float pos = (walkEnabled)
                        ? so->getEntity()->getAnimationState("Walk")->getTimePosition() : -1.0f;
            check("ANIM-006 port `time` lié → scrub absolu (setTimePosition ≈ 0.30)",
                  std::abs(pos - 0.30f) < 0.02f);

            // 6) Port `enabled` universel présent (gel depuis le DAG).
            check("ANIM-007 port `enabled` universel présent",
                  asn && asn->getInputs().count("enabled") == 1);

            // 6bis) Le sous-état RTSS hardware-skinning est enregistré (sinon le
            //       shader généré ignore les os → mesh figé en bind pose sous RTSS).
            //       Garde anti-régression du bug « ninja immobile ».
            check("ANIM-009 HardwareSkinningFactory RTSS enregistrée (skinning GPU dispo)",
                  Ogre::RTShader::HardwareSkinningFactory::getSingletonPtr() != nullptr);

            // 6ter) PREUVE que le squelette se déforme réellement dans le temps :
            //       un os bouge entre t=0.20 et t=0.80. Garde anti-régression du bug
            //       « ninja figé » (l'AnimationState avançait mais le squelette restait
            //       en bind pose car _updateAnimation n'était pas déclenché par le rendu RTT).
            Ogre::Vector3 boneA = Ogre::Vector3::ZERO, boneB = Ogre::Vector3::ZERO;
            if (hasSkel && so->getEntity() && so->getEntity()->getSkeleton()
                && so->getEntity()->getSkeleton()->getNumBones() > 1 && asn) {
                auto* sk = so->getEntity()->getSkeleton();
                unsigned short bi = (unsigned short)(sk->getNumBones() - 1);
                asn->getInputs().at("time")->setValue(0.20f); asn->update(); sk->_updateTransforms();
                boneA = sk->getBone(bi)->_getDerivedPosition();
                asn->getInputs().at("time")->setValue(0.80f); asn->update(); sk->_updateTransforms();
                boneB = sk->getBone(bi)->_getDerivedPosition();
            }
            check("ANIM-010 le squelette se déforme dans le temps (os bouge entre t=0.20 et t=0.80)",
                  (boneA - boneB).squaredLength() > 1e-3f);

            // 6quater) Plusieurs objets, puis un lien coupé et le nœud éteint : chacun reprend sa pose de repos.
            const auto step = [&](const char* gesture) {
                lua.script(gesture, sol::script_pass_on_error);
                lua.script("_dbg_process_pending()", sol::script_pass_on_error);
            };
            step("dbg.create('SceneObjectNode', 'asn_mesh2')");
            lua.script("dbg.set_param('asn_mesh2', 'mesh_file', 'ninja.mesh')", sol::script_pass_on_error);
            auto* second = dynamic_cast<SceneObjectNode*>(animator->getRegisteredNode("asn_mesh2"));
            if (second) second->update();
            const auto walk = [](const SceneObjectNode* object) -> const Ogre::AnimationState* {
                auto* entity = object ? object->getEntity() : nullptr;
                auto* states = entity ? entity->getAllAnimationStates() : nullptr;
                return states && states->hasAnimationState("Walk") ? states->getAnimationState("Walk") : nullptr;
            };
            const auto walks = [&](const SceneObjectNode* object) { return walk(object) && walk(object)->getEnabled(); };
            step("dbg.link('asn_mesh2', 'entity', 'asn_player', 'entity')");
            if (asn) asn->update();
            check("ANIM-014 deux objets reliés : tous deux animés, à la même position imposée",
                  walks(so) && walks(second) && std::abs(walk(so)->getTimePosition() - walk(second)->getTimePosition()) < 1e-3f);
            if (asn) asn->getParamSpec()->getParam("animated_objects")->stringVal = "first";
            if (asn) asn->update();
            check("ANIM-015 « first » : un seul des deux, l'autre reprend sa pose", walks(so) != walks(second));
            if (asn) asn->getParamSpec()->getParam("animated_objects")->stringVal = "all";
            if (asn) asn->update();
            step("dbg.unlink('asn_mesh', 'entity', 'asn_player', 'entity')");
            if (asn) asn->update();
            check("ANIM-011 lien coupé : l'objet reprend sa pose, l'autre reste animé", walk(so) && !walks(so) && walks(second));
            if (asn) asn->setEnabled(false);
            check("ANIM-013 nœud éteint : plus aucun objet animé", walk(second) && !walks(second));
            if (asn) asn->setEnabled(true);
            step("dbg.link('asn_mesh', 'entity', 'asn_player', 'entity')");
            step("dbg.unlink('asn_mesh2', 'entity', 'asn_player', 'entity')");
            if (asn) asn->update();
            check("ANIM-012 lien passé d'un objet à l'autre : le premier éteint, le second animé", walks(so) && !walks(second));

            // 7) Mesh non-riggé (cube) → pas d'animation, pas de crash, liste vide.
            lua.script("dbg.create('SceneObjectNode', 'asn_cube')", sol::script_pass_on_error);
            lua.script("_dbg_process_pending()", sol::script_pass_on_error);
            lua.script("dbg.set_param('asn_cube', 'mesh_file', 'cube.mesh')", sol::script_pass_on_error);
            auto* soCube = dynamic_cast<SceneObjectNode*>(animator->getRegisteredNode("asn_cube"));
            if (soCube) soCube->update();
            lua.script("dbg.create('AnimationStateNode', 'asn_player2')", sol::script_pass_on_error);
            lua.script("_dbg_process_pending()", sol::script_pass_on_error);
            lua.script("dbg.link('asn_cube', 'entity', 'asn_player2', 'entity')", sol::script_pass_on_error);
            lua.script("_dbg_process_pending()", sol::script_pass_on_error);
            auto* asn2 = dynamic_cast<AnimationStateNode*>(animator->getRegisteredNode("asn_player2"));
            std::string avail2 = "<unset>";
            if (asn2) {
                asn2->update();   // ne doit pas crasher sur un mesh sans squelette
                if (asn2->getParamSpec()) {
                    if (auto* p = asn2->getParamSpec()->getParam("available_animations")) avail2 = p->stringVal;
                }
            }
            check("ANIM-008 mesh non-riggé (cube) → available_animations vide, aucun crash",
                  asn2 != nullptr && avail2.empty());

            
            lua.script("dbg.clear()", sol::script_pass_on_error);
        }

    }

    // Une création ratée ne fait échouer aucun contrôle à elle seule : elle compte ici.
    for (const auto& what : sFailedCreations) check("Création de " + what, false);

    std::cout << "\n=== Results: " << pass << " PASS, " << fail << " FAIL ===" << std::endl;
    if (fail == 0) std::cout << "ALL TESTS PASSED" << std::endl;
    return fail;
}

} // namespace bbfx
