// StudioProject.cpp — projets : enregistrer, ouvrir, sauvegarde automatique, projet modifié
#include "LearnBindingManager.h"
#include "panels/PanelText.h"
#include "../core/Language.h"
#include "StudioApp.h"
#include "commands/GraphCommands.h"
#include "commands/NodeCommands.h"
#include "commands/SceneCommands.h"
#include "DagSnapshot.h"
#include "FileDialogs.h"
#include "MaterialEdits.h"
#include "NetworkConsole.h"
#include "nodes/ArtnetOutputNode.h"
#include "nodes/SculptNode.h"
#include "nodes/ShotNode.h"
#include "nodes/TextNode.h"
#include "PresetLoader.h"
#include "panels/EffectRackPanel.h"
#include "panels/LearnPanel.h"
#include "project/NodeState.h"
#include "render/FirstStart.h"
#include "ShowConsole.h"
#include "TestHooks.h"
#include "ToastSystem.h"
#include "ZoneSnapshot.h"
#include "../audio/BeatDetector.h"
#include "../audio/Music.h"
#include "../bindings/LuaJson.h"
#include "../core/Animator.h"
#include "../core/AssetManifest.h"
#include "../core/KnownCode.h"
#include "../core/Preload.h"
#include "../core/PrimitiveNodes.h"
#include "../core/Score.h"
#include "../core/Sha256.h"
#include "../core/Stage.h"
#include "../core/Transport.h"
#include "../core/UserPaths.h"
#include "../core/Version.h"
#include "../midi/MidiLearnManager.h"
#include "../timing/TempoManager.h"

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <imgui.h>
#include <imgui_internal.h>
#include <iostream>
#include <nlohmann/json.hpp>
#include <SDL3/SDL.h>
#include <set>
#include <utility>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#else
#  include <unistd.h>
#endif

namespace bbfx {

void StudioApp::clearUserGraph() {
    auto* animator = Animator::instance();
    if (!animator) return;
    gPendingDeletes.clear();
    for (const auto& name : animator->getRegisteredNodeNames()) {
        if (name == "time" || name.rfind("shell/", 0) == 0 ||
            name.rfind("_dbg_", 0) == 0 || name.rfind("_test_", 0) == 0) continue;
        destroyNodeNow(name);   // les panneaux et la vue 3D l'oublient d'abord (forgetNode)
    }
    if (mNodeEditorPanel) mNodeEditorPanel->syncFromDAG();
}

void StudioApp::resetScene() {
    mCameraConsent.reset();
    // Un nœud détruit ne doit plus être attendu par personne : l'historique part en premier.
    CommandManager::instance().clear();
    PresetLoader::clear();
    if (auto* gizmo = mViewportPanel->getGizmo(); gizmo && gizmo->isInKeyboardMode()) gizmo->cancelKeyboardTransform();
    clearUserGraph();
    mEngine->getPostProcessStack()->clear();        // effets allumés par un script
    Music::instance().unload();
    Score::instance().clear();
    Stages::instance().reset();
    mScoreRunner.reset();
    ShowCamera::instance().setFree(true);
    mEngine->setHdr(false);
    mEngine->getLook() = Look{};

    mTimelinePanel->reset();
    mPerformanceModePanel->reset();
    mChordFade.stop();
    mEffectRackPanel->fromJson({});
    mNodeEditorPanel->reset();
    mMaterialEditorPanel->setMaterial("");
    if (MaterialEdits::instance().restore()) mPreviewRenderer->invalidate();
    MidiLearnManager::instance().clearBindings();
    LearnBindingManager::instance().clearAll();
    TempoManager::instance().setSource(TempoManager::Source::MANUAL);
    auto& assets = AssetManifest::instance();
    assets.clearAll();
    for (const auto& [name, entry] : mDeliveredAssets) assets.addEntry(entry);
    mLua.safe_script("if ChordSystem then ChordSystem:reset() end", sol::script_pass_on_error);

    // Au démarrage, les zones du script d'accueil restent si le projet n'en définit pas.
    if (mSceneReady) mSurfaceMap->clear();
    mWarpWizard = WarpWizard{};
    if (auto* picker = mViewportPanel->getPicker()) picker->deselect();
    mViewportPanel->getCommonCameraController()->resetCamera();
    mInspectorPanel->setSelectedNode("");
    mInspectorPanel->setSelectedNodes({});
    if (mSceneHierarchyPanel) mSceneHierarchyPanel->selectNodeFromExternal("");

    if (auto* time = RootTimeNode::instance()) time->setBPM(SettingsManager::instance().get().defaultBPM);
    Transport::instance().rewind();
    mTimeSignature = "4/4";
    mDetectedTempo = 0.0f;
    mSerializer.forgetDocument();
    mShowLoadReport = false;
    mProjectPath.clear();
    mSceneTitle.clear();
    mRecovered = false;
    mSettling = 3;   // les nœuds se posent pendant les premières images
    mOpening = true;
    Preload::instance().setAtOnce(true);
}

void StudioApp::newProject() {
    resetScene();
    mEngine->setHdr(true);      // les projets d'avant gardent leur image ; les nouveaux ont la nouvelle
    updateTitle();
    writeSession();
    std::cout << "[Studio] New project - scene cleared" << std::endl;
}

void StudioApp::setPerformanceMode(bool on) {
    if (on == mPerformanceMode) return;
    if (on) mStageHash = documentMark().stage;
    if (on && !mPerformanceModePanel->isLive()) mPerformanceModePanel->captureRest();
    mRestRevision = CommandManager::instance().revision();   // les gestes du spectacle ne comptent pas
    mPerformanceMode = on;
    mShowAssistantLive = false;                 // fermé d'office : le spectacle a toute la place
    if (on) return;
    // Les zones déplacées par les scènes jouées ne sont pas une modification du projet.
    const std::size_t before = mStageHash, after = documentMark().stage;
    for (auto* mark : {&mSavedMark, &mAutosavedMark})
        if (*mark && (*mark)->stage == before) (*mark)->stage = after;
    mViewportPanel->invalidateSize();
}

void StudioApp::escape() {
    // 1. La question en cours, la fenêtre surgissante ou la saisie.
    if (mAfterLeave) {
        mLeaveAnswer = LeaveAnswer::Cancel;
        return;
    }
    if (const auto& popups = ImGui::GetCurrentContext()->OpenPopupStack; !popups.empty()) {
        mEscapedPopup = popups.back().PopupId;
        return;
    }
    if (ImGui::GetIO().WantTextInput) return;
    // 2. Le mode en cours.
    auto* gizmo = mViewportPanel->getGizmo();
    if (mWarpWizard.isActive()) {
        mWarpWizard.handleEscapeKey();
        mWarpWizard = WarpWizard{};
    } else if (mEffectRackPanel->cancelLearn()) {
    } else if (MidiLearnManager::instance().isLearning()) {
        MidiLearnManager::instance().cancelLearn();
    } else if (mLearnPanel && mLearnPanel->isLearning()) {
        mLearnPanel->cancelLearn();
    } else if (gizmo && gizmo->isInKeyboardMode()) {
        gizmo->cancelKeyboardTransform();
    } else if (mShowRoom.escape()) {
    } else if (mPerformanceMode) {
        setPerformanceMode(false);
    } else {
        // 3. La sélection.
        mNodeEditorPanel->clearSelection();
        showSelection({}, nullptr);
    }
}

void StudioApp::panic(bool all) {
    mSetEditorPanel->skipFade();   // l'image revient, sans fondu ni noir
    mSharedShow->tellPanic(all);
    mTakes->notePanic(all);
    auto run = [this, all] {
        const std::string title = tr(all ? "PANIC ALL" : "PANIC");
        auto command = mPerformanceModePanel->panicCommand(title);
        if (all) {
            auto before = std::make_shared<OutputManager::Projection>();
            auto shared = std::make_shared<std::vector<int>>();
            command->add(std::make_unique<LambdaCommand>(title, [this, before, shared] {
                auto* outputs = mEngine->getOutputManager();
                *before = outputs->getProjection();
                shared->clear();
                for (const auto& s : outputs->getAllSlots())
                    if (s.textureShareEnabled) shared->push_back(s.id);
                outputs->resetAllWarps();
                outputs->resetAllGridWarps();
                outputs->resetAllBlends();
                for (const int id : *shared) outputs->disableTextureShare(id);
                for (const auto& name : Animator::instance()->getRegisteredNodeNames()) {
                    auto* node = Animator::instance()->getRegisteredNode(name);
                    if (node->getTypeName() != "ArtnetOutputNode") continue;
                    for (auto& [port, input] : node->getInputs())
                        if (port.rfind("ch", 0) == 0) input->setValue(0.0f);
                }
            }, [this, before, shared] {
                auto* outputs = mEngine->getOutputManager();
                outputs->setProjection(*before);
                for (const int id : *shared) outputs->enableTextureShare(id);
            }));
        }
        // Ni le PANIC ni son annulation ne changent l'état de repos.
        const auto settle = [this] { mChordFade.stop(); mKeepRest = true; };
        command->add(std::make_unique<LambdaCommand>(title, settle, settle));
        CommandManager::instance().execute(std::move(command));
        ToastSystem::instance().toast(trWith("{} - Ctrl+Z to undo", title));
        std::cout << "[" << title << "] scene at rest" << std::endl;
    };
    // Des nœuds partent : jamais pendant le dessin de l'interface.
    if (ImGui::GetCurrentContext()->WithinFrameScope) mBetweenFrames.push_back(run);
    else run();
}

void StudioApp::followRestState() {
    const auto revision = CommandManager::instance().revision();
    if (std::exchange(mKeepRest, false)) mRestRevision = revision;
    if (mSettling > 0 || mPerformanceMode || revision == mRestRevision || mPerformanceModePanel->isLive()) return;
    mPerformanceModePanel->captureRest();
    mRestRevision = revision;
}

std::string luaErrorText(const sol::protected_function_result& result) {
    const sol::error error = result;
    return error.what();
}

void StudioApp::runTimelineAction(const std::string& action, float late) {
    const auto colon = action.find(':');
    const std::string kind = action.substr(0, colon);
    const std::string name = colon == std::string::npos ? "" : action.substr(colon + 1);
    const auto& chords = mTimelinePanel->getChordBlocks();
    const auto chord = std::find_if(chords.begin(), chords.end(), [&](const ChordBlock& c) { return c.name == name; });
    if (kind == "chord_jump") {     // une prise rejouée garde ses propres sauts
        if (chord != chords.end() && !mTakes->isPlaying()) RootTimeNode::instance()->seekToBeat(chord->startBeat);
        return;
    }
    if (kind == "chord_on" || kind == "chord_off") {
        StageState::setChord(*mPerformanceModePanel, name, kind == "chord_on");
        return;
    }
    if (kind == "pad_on" || kind == "pad_off") {
        int page = 0, slot = 0;
        if (std::sscanf(name.c_str(), "%d.%d", &page, &slot) == 2) StageState::setPad(*mPerformanceModePanel, page - 1, slot - 1, kind == "pad_on");
        return;
    }
    if (kind == "panic") {
        panic(name == "all");
        return;
    }
    if (kind == "preset") {
        Debugger::queuePreset(name);
        return;
    }
    if (kind == "scene") {
        StageState::showScene(name, late);
        return;
    }
    if (kind == "shot") {
        mScoreRunner.launch(name, late);
        return;
    }
    mPerformanceModePanel->executeTriggerAction(action);
    // Un accord posé sur la timeline a ses propres valeurs.
    if (kind == "chord" && chord != chords.end() && !chord->snapshot.empty() && mPerformanceModePanel->isChordActive(name))
        mChordFade.start(chord->snapshot, chord->transitionBeats, late);
}

void StudioApp::followDetectedTempo() {
    auto* animator = Animator::instance();
    auto* time = RootTimeNode::instance();
    if (!animator || !time || Music::instance().isReady() || Transport::instance().isFollowing()) return;      // le tempo est déjà donné
    float detected = 0.0f;
    if (const auto& all = animator->nodesOf<BeatDetectorNode>(); !all.empty()) detected = all.front()->getOutputs().at("bpm")->getValue();
    // Seule une nouvelle estimation compte : une saisie tient jusqu'à la suivante.
    if (detected > 20.0f && detected != mDetectedTempo) time->setBPM(detected);
    mDetectedTempo = detected;
}

bool StudioApp::openSceneScript(const std::string& path, const std::string& title) {
    auto loaded = mLua.safe_script_file(path, sol::script_pass_on_error);
    if (!loaded.valid() || loaded.get_type() != sol::type::table) {
        reportUnopened(title, loaded.valid() ? tr("the file does not return a table") : luaErrorText(loaded));
        return false;
    }
    return openSceneTable(loaded.get<sol::table>(), path, title);
}

void StudioApp::reportUnopened(const std::string& title, const std::string& why) {
    std::cerr << "[Studio] Cannot open " << title << ": " << why << std::endl;
    ToastSystem::instance().toast(trWith("Cannot open {}: {}", title, why), ToastSeverity::Error, 8.0f);
}

bool StudioApp::openSceneTable(const sol::table& scene, const std::string& path, const std::string& title) {
    if (scene["graph"].get_type() == sol::type::table) {      // un show : le projet entier, écrit en Lua
        ProjectSerializer::Document document;
        if (!mSerializer.read(luaToJson(scene), document)) {
            reportUnopened(title, mSerializer.getLastError());
            return false;
        }
        placeDocument(document, path);
        CommandManager::instance().clear();
        mSceneTitle = title;
        updateTitle();
        writeSession();
        std::cout << "[Studio] Opened " << title << std::endl;
        return true;
    }
    resetScene();
    if (auto* time = RootTimeNode::instance()) time->setBPM(scene.get_or("bpm", 120.0f));
    if (sol::optional<sol::protected_function> setup = scene["setup"]) {
        auto result = (*setup)();
        if (!result.valid()) {
            const std::string why = luaErrorText(result);
            std::cerr << "[Studio] " << path << " : " << why << std::endl;
            ToastSystem::instance().toast(title + ": " + why, ToastSeverity::Error, 6.0f);
        }
    }
    if (sol::optional<sol::function> flush = mLua["_dbg_process_pending"]) (*flush)();
    CommandManager::instance().clear();   // la construction de la scène ne s'annule pas
    mSceneTitle = title;    // sans nom de fichier : rien n'écrase un contenu livré
    updateTitle();
    writeSession();
    std::cout << "[Studio] Opened " << title << std::endl;
    return true;
}

void StudioApp::openTemplate(const std::string& name) {
    mBetweenFrames.push_back([this, name] {
        openSceneScript("lua/templates/" + name + ".lua", "template: " + name);
    });
}

void StudioApp::openDemo(const std::string& name) {
    mBetweenFrames.push_back([this, name] {
        openSceneScript("lua/demos/projects/" + name + "_builder.lua", "demo: " + name);
    });
}

std::string StudioApp::deliveredScript(const std::string& name) {
    if (name.find_first_of("/\\:.") != std::string::npos) return {};      // un nom, pas un chemin
    for (const auto& path : {"lua/shows/" + name + ".lua", "lua/demos/projects/" + name + "_builder.lua"})
        if (std::filesystem::exists(path)) return path;
    return {};
}

void StudioApp::openShow(const std::string& name, bool play) {
    mBetweenFrames.push_back([this, name, play] {
        if (!openSceneScript("lua/shows/" + name + ".lua", "show: " + name) || !play) return;
        Transport::instance().rewind();
        Transport::instance().setPaused(false);
    });
}

// ── État du projet hors graphe ───────────────────────────────────────────────

ProjectSerializer::ProjectState StudioApp::captureState() {
    ProjectSerializer::ProjectState state;
    for (const auto& p : mNodeEditorPanel->getNodePositions()) state.nodePositions.push_back({p.name, p.x, p.y});
    if (auto* time = RootTimeNode::instance()) state.bpm = time->getBPM();
    state.timeSignature = mTimeSignature;

    for (const auto& cb : mTimelinePanel->getChordBlocks())
        state.chords.push_back({cb.name, cb.startBeat, cb.endBeat, cb.hue, cb.snapshot, cb.transitionBeats});
    state.automation = mTimelinePanel->getAutomation();

    const auto& faders = mPerformanceModePanel->getFaders();
    for (int i = 0; i < 8; ++i)
        if (faders[i].lent.empty()) state.faders[i] = {faders[i].nodeName, faders[i].portName, faders[i].minVal, faders[i].maxVal};
    for (const auto& page : mPerformanceModePanel->getTriggerPages()) {
        auto& saved = state.triggerPages.emplace_back();
        for (const auto& t : page) saved.push_back({t.label, t.action, t.momentary, t.hue, t.macroActions});
    }
    for (const auto& [name, snapshot] : mPerformanceModePanel->getChordSnapshots()) state.chordSnapshots[name] = snapshot.getData();
    for (const auto& [name, zones] : mPerformanceModePanel->getChordZoneSnapshots()) state.chordZoneSnapshotsJson[name] = zones.toJson();
    state.wheelPresets = mPerformanceModePanel->getWheelPresets();
    state.crossfadeJson = mPerformanceModePanel->crossfaderToJson();
    state.compositorStack = mCompositorStackPanel->getStackOrder();

    state.musicJson = Music::instance().toJson();
    if (!Score::instance().empty()) state.scoreJson = Score::instance().toJson();
    if (mEngine->isHdr()) {
        state.renderJson = mEngine->getLook().toJson();
        state.renderJson["pipeline"] = "hdr";
    }
    state.midiMappings = MidiLearnManager::instance().toJson();
    if (auto* outputs = mEngine->getOutputManager()) state.outputsJson = outputs->toJson();
    auto& extra = state.extraJson;
    extra["surfaceMap"] = mSurfaceMap->toJson();
    extra["network"] = mSharedShow->toJson();
    extra["clock"] = TempoManager::sourceName(TempoManager::instance().getSource());
    extra["effectRack"] = mEffectRackPanel->toJson();
    extra["learnBindings"] = LearnBindingManager::instance().toJson();
    extra["nodeEditor"] = mNodeEditorPanel->annotationsToJson();
    if (auto materials = MaterialEdits::instance().toJson(); !materials.empty()) extra["materials"] = std::move(materials);
    AssetManifest own;   // les entrées livrées reviennent d'elles-mêmes au démarrage
    for (const auto& [name, entry] : AssetManifest::instance().getEntries())
        if (const auto it = mDeliveredAssets.find(name); it == mDeliveredAssets.end() || !(it->second == entry)) own.addEntry(entry);
    if (own.entryCount() > 0) extra["assetManifest"] = own.toJson();
    if (const auto* camera = mViewportPanel->getCommonCameraController()) {
        const auto c = camera->getOrbitState();
        extra["camera"] = {{"yaw", c.yaw}, {"pitch", c.pitch}, {"distance", c.distance},
                           {"centerX", c.center.x}, {"centerY", c.center.y}, {"centerZ", c.center.z}};
    }
    return state;
}

void StudioApp::applyState(const ProjectSerializer::ProjectState& state) {
    // Une partie illisible est signalée et n'empêche pas les autres.
    const auto restore = [this](const char* part, const std::function<void()>& step) {
        try { step(); }
        catch (const std::exception& e) { mSerializer.addProblem(std::string(part) + ": " + e.what()); }
    };
    const auto extra = [&](const char* key, const std::function<void(const nlohmann::json&)>& step) {
        if (const auto it = state.extraJson.find(key); it != state.extraJson.end()) restore(key, [&] { step(*it); });
    };

    if (auto* time = RootTimeNode::instance()) time->setBPM(state.bpm);
    mTimeSignature = state.timeSignature;

    // `--default` garde la disposition personnelle de l'éditeur, si elle existe.
    if (mSceneReady || !mForceDefault || mForceReset || !std::filesystem::exists("node_editor.json")) {
        std::vector<NodeEditorPanel::NodePosition> positions;
        for (const auto& p : state.nodePositions) positions.push_back({p.name, p.x, p.y});
        mNodeEditorPanel->setNodePositions(positions);
    }

    std::vector<ChordBlock> chords;
    for (const auto& c : state.chords) {
        ChordBlock block;
        block.name = c.name; block.startBeat = c.startBeat; block.endBeat = c.endBeat; block.hue = c.hue;
        block.snapshot = c.snapshot; block.transitionBeats = c.transitionBeats;
        chords.push_back(std::move(block));
    }
    mTimelinePanel->setChordBlocks(chords);
    mTimelinePanel->getAutomation() = state.automation;

    auto& faders = mPerformanceModePanel->getFaders();
    for (int i = 0; i < 8; ++i) {
        faders[i].lent.clear();
        faders[i].nodeName = state.faders[i].nodeName;
        faders[i].portName = state.faders[i].portName;
        faders[i].minVal = state.faders[i].minVal;
        faders[i].maxVal = state.faders[i].maxVal;
        if (const auto* port = findInput({faders[i].nodeName, faders[i].portName})) faders[i].value = port->getValue();
    }
    if (!state.triggerPages.empty()) {
        auto& pages = mPerformanceModePanel->getTriggerPages();
        pages.assign(state.triggerPages.size(), {});
        for (std::size_t p = 0; p < pages.size(); ++p)
            for (std::size_t i = 0; i < std::min(pages[p].size(), state.triggerPages[p].size()); ++i) {
                const auto& saved = state.triggerPages[p][i];
                auto& slot = pages[p][i];
                slot.label = saved.label; slot.action = saved.action; slot.momentary = saved.momentary;
                slot.hue = saved.hue; slot.macroActions = saved.macroActions;
            }
    }
    mPerformanceModePanel->getWheelPresets() = state.wheelPresets;
    restore("crossfader", [&] { mPerformanceModePanel->crossfaderFromJson(state.crossfadeJson); });
    mCompositorStackPanel->restoreOrder(state.compositorStack);
    std::map<std::string, DagSnapshot> snapshots;
    for (const auto& [name, values] : state.chordSnapshots) snapshots[name].setData(values);
    mPerformanceModePanel->setChordSnapshots(snapshots);
    restore("chordZoneSnapshots", [&] {
        std::map<std::string, ZoneSnapshot> zones;
        for (const auto& [name, saved] : state.chordZoneSnapshotsJson.items()) zones[name].fromJson(saved);
        mPerformanceModePanel->setChordZoneSnapshots(zones);
    });

    if (state.musicJson.is_object()) restore("music", [&] {
        Music::instance().fromJson(state.musicJson);
        if (const auto& path = Music::instance().getPath(); !std::filesystem::is_regular_file(path))
            throw std::runtime_error(trWith("the track is missing: {}", path));
    });
    if (state.renderJson.is_object()) restore("render", [&] {
        mEngine->setHdr(state.renderJson.value("pipeline", "classic") == "hdr");
        mEngine->getLook() = Look::fromJson(state.renderJson);
    });
    if (state.scoreJson.is_object()) restore("score", [&] { Score::instance() = Score::fromJson(state.scoreJson); });
    restore("midi_mappings", [&] { MidiLearnManager::instance().fromJson(state.midiMappings); });
    // Un projet qui ne définit aucune sortie laisse en place les projecteurs déjà réglés.
    restore("outputs", [&] {
        if (auto* outputs = mEngine->getOutputManager(); outputs && state.outputsJson.is_array() && !state.outputsJson.empty())
            outputs->fromJson(state.outputsJson);
    });
    extra("surfaceMap", [this](const auto& j) {
        mSurfaceMap->fromJson(j);
        // Le lien se retrouve des deux côtés, même dans un projet où seule la zone le connaît.
        for (const auto& zone : mSurfaceMap->getAllZones())
            if (auto* slot = mEngine->getOutputManager()->getSlot(zone.outputSlotId)) slot->zoneId = zone.id;
    });
    extra("network", [this](const auto& j) { mSharedShow->fromJson(j); });
    extra("clock", [](const auto& j) { TempoManager::instance().setSource(TempoManager::sourceFromString(j.template get<std::string>())); });
    extra("effectRack", [this](const auto& j) { mEffectRackPanel->fromJson(j); });
    extra("learnBindings", [](const auto& j) { LearnBindingManager::instance().fromJson(j); });
    extra("nodeEditor", [this](const auto& j) { mNodeEditorPanel->annotationsFromJson(j); });
    extra("assetManifest", [](const auto& j) {
        AssetManifest own;
        own.fromJson(j);
        for (const auto& [name, entry] : own.getEntries()) AssetManifest::instance().addEntry(entry);
    });
    extra("camera", [this](const auto& j) {
        auto* camera = mViewportPanel->getCommonCameraController();
        ViewportCameraController::OrbitState s;
        s.yaw = j.value("yaw", 0.0f);
        s.pitch = j.value("pitch", 30.0f);
        s.distance = j.value("distance", 50.0f);
        s.center = {j.value("centerX", 0.0f), j.value("centerY", 0.0f), j.value("centerZ", 0.0f)};
        camera->setOrbitState(s);
    });
}

// ── Ouvrir et enregistrer ────────────────────────────────────────────────────

bool StudioApp::openDocument(const std::string& path) {
    ProjectSerializer::Document document;
    if (!mSerializer.read(path, document)) {
        std::cerr << "[Studio] Load failed: " << path << ": " << mSerializer.getLastError() << std::endl;
        ToastSystem::instance().toast(trWith("Cannot open {}: {}", path, mSerializer.getLastError()), ToastSeverity::Error, 8.0f);
        return false;
    }
    placeDocument(document, path);
    std::cout << "[Studio] Loaded: " << path << std::endl;
    return true;
}

void StudioApp::placeDocument(ProjectSerializer::Document& document, const std::string& path) {
    resetScene();
    if (auto& music = document.state.musicJson; music.is_object())
        music["path"] = findBeside(music.value("path", ""), path);
    // Avant les nœuds, qui peuvent porter une matière créée pour ce projet.
    if (const auto materials = document.state.extraJson.find("materials"); materials != document.state.extraJson.end()) {
        try { MaterialEdits::instance().fromJson(*materials); }
        catch (const std::exception& e) { mSerializer.addProblem(trWith("materials: {}", e.what())); }
    }
    mSerializer.build(document, mLua);
    applyState(document.state);
    mPerformanceModePanel->captureRest();
}

bool StudioApp::loadProject(const std::string& path) {
    if (path.empty() || !openDocument(path)) return false;
    mProjectPath = path;
    rememberProject(path);
    updateTitle();
    writeSession();
    askAboutCode();
    mCameraConsent.opened(path);
    return true;
}

std::vector<LuaAnimationNode*> StudioApp::heldCode() {
    std::vector<LuaAnimationNode*> held;
    auto* animator = Animator::instance();
    for (const auto& name : animator->getRegisteredNodeNames())
        if (auto* node = dynamic_cast<LuaAnimationNode*>(animator->getRegisteredNode(name)); node && node->isHeld()) held.push_back(node);
    return held;
}

void StudioApp::askAboutCode() {
    const auto held = heldCode();
    if (held.empty()) return;
    std::cout << "[Studio] " << held.size() << " node(s) hold Lua code never allowed on this PC: it does not run" << std::endl;
    // Pendant un spectacle, une question cacherait l'image de commande : un message suffit.
    if (mPerformanceMode)
        ToastSystem::instance().toast(trCounted(static_cast<long long>(held.size()),
            "%d Lua node does not run: its code was never allowed on this PC. Leave Performance mode and select it to allow it",
            "%d Lua nodes do not run: their code was never allowed on this PC. Leave Performance mode and select them to allow it"),
                                      ToastSeverity::Warning, 8.0f);
    else mShowCodeDialog = true;
}

void StudioApp::allowCode() {
    for (auto* node : heldCode()) node->setSource(mLua, std::string(node->getSource()));
    KnownCode::instance().keep();
}

void StudioApp::renderCodeDialog() {
    static const char* const kTitle = trLater("Lua Code in This Project");
    if (std::exchange(mShowCodeDialog, false)) ImGui::OpenPopup(kTitle);
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, {0.5f, 0.5f});
    mAskingCode = ImGui::BeginPopupModal(trLabel(kTitle), nullptr, ImGuiWindowFlags_AlwaysAutoResize);
    if (!mAskingCode) return;
    const auto held = heldCode();
    if (held.empty()) ImGui::CloseCurrentPopup();   // autre projet ouvert entre-temps
    ImGui::TextColored({1.0f, 0.8f, 0.0f, 1.0f}, tr("This project contains Lua code that was never allowed on this PC."));
    ImGui::Spacing();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextUnformatted(tr("Such code can read, change and delete your files. Allow it only if you know who made this project. "
                           "Until then these nodes do nothing, and the rest of the project works."));
    ImGui::PopTextWrapPos();
    ImGui::Spacing();
    for (std::size_t i = 0; i < held.size() && i < 8; ++i) ImGui::BulletText("%s", held[i]->getName().c_str());
    if (held.size() > 8) ImGui::TextDisabled(tr("and %d more"), static_cast<int>(held.size()) - 8);
    ImGui::Spacing();
    ImGui::TextDisabled(tr("Select a node to read its code in the Inspector."));
    ImGui::Separator();
    if (ImGui::Button(trLabel("Keep it off"))) ImGui::CloseCurrentPopup();
    ImGui::SetItemDefaultFocus();
    ImGui::SameLine();
    if (ImGui::Button(trLabel("Allow this code"))) {
        mBetweenFrames.push_back([this] { allowCode(); });
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
}

bool StudioApp::saveProject(const std::string& path) {
    if (path.empty()) return false;
    if (!mSerializer.save(path, captureState())) {
        std::cerr << "[Studio] Save failed: " << path << ": " << mSerializer.getLastError() << std::endl;
        ToastSystem::instance().toast(trWith("Not saved: {}: {}", path, mSerializer.getLastError()), ToastSeverity::Error, 8.0f);
        return false;
    }
    mProjectPath = path;
    mRecovered = false;
    markSaved();
    mCameraConsent.saved(path);
    discardAutosave();
    rememberProject(path);
    updateTitle();
    writeSession();
    ImGui::SaveIniSettingsToDisk(ImGui::GetIO().IniFilename);
    std::cout << "[Studio] Saved: " << path << std::endl;
    return true;
}

bool StudioApp::saveCurrent() { return mProjectPath.empty() ? saveAs() : saveProject(mProjectPath); }

bool StudioApp::saveAs() {
    const auto path = chooseFile(true);
    return !path.empty() && saveProject(path);
}

std::string StudioApp::chooseFile(bool save) {
    ++mFileDialogCount;
    if (!mFileChoices.empty()) {
        auto path = std::move(mFileChoices.front());
        mFileChoices.erase(mFileChoices.begin());
        return path;
    }
    static const char* filter = "BBFx Project (*.bbfx-project)\0*.bbfx-project\0All Files\0*.*\0";
    if (!save) return openFileDialog(mEngine->getSDLWindow(), filter, tr("Open BBFx Project"));
    return saveFileDialog(mEngine->getSDLWindow(), filter, tr("Save BBFx Project As"),
                          mProjectPath.empty() ? "project.bbfx-project" : mProjectPath.c_str());
}

std::string StudioApp::pickFile(const char* filter, const char* title) {
    ++mFileDialogCount;
    if (mFileChoices.empty()) return openFileDialog(mEngine->getSDLWindow(), filter, title);
    auto path = std::move(mFileChoices.front());
    mFileChoices.erase(mFileChoices.begin());
    return path;
}

std::string StudioApp::chooseSetFile(bool save) {
    ++mFileDialogCount;
    if (!mFileChoices.empty()) {
        auto path = std::move(mFileChoices.front());
        mFileChoices.erase(mFileChoices.begin());
        return path;
    }
    static const char* filter = "BBFx Set (*.bbfx-set)\0*.bbfx-set\0All Files\0*.*\0";
    if (!save) return openFileDialog(mEngine->getSDLWindow(), filter, tr("Open BBFx Set"));
    return saveFileDialog(mEngine->getSDLWindow(), filter, tr("Save BBFx Set As"), (UserPaths::documentsDir("sets") / "set.bbfx-set").string().c_str());
}

void StudioApp::openSegment(const SetEditorPanel::Segment& segment) {
    if (!segment.source.empty()) {
        // Un nom seul désigne un projet du dossier personnel.
        std::filesystem::path path = segment.source;
        std::error_code ec;
        for (const auto& candidate : {path, UserPaths::documentsDir("projects") / path,
                                      UserPaths::documentsDir("projects") / (segment.source + ".bbfx-project")})
            if (std::filesystem::is_regular_file(candidate, ec)) { path = candidate; break; }
        loadProject(path.string());
    }
    if (auto* time = RootTimeNode::instance(); time && Music::instance().getPath().empty()) time->setBPM(segment.bpm);
}

void StudioApp::rememberProject(const std::string& path) {
    // Les contenus livrés et les fichiers de test ne sont pas des projets de l'utilisateur.
    std::string plain = path;
    std::replace(plain.begin(), plain.end(), '\\', '/');
    for (const char* folder : {"output/test_", "lua/demos/projects/", "data/templates/"})
        if (plain.find(folder) != std::string::npos) return;
    // Un chemin relatif ne voudrait plus rien dire depuis un autre dossier.
    std::error_code ec;
    const auto absolute = std::filesystem::absolute(path, ec);
    const std::string kept = ec ? path : absolute.lexically_normal().string();
    std::erase(mRecentProjects, kept);
    mRecentProjects.insert(mRecentProjects.begin(), kept);
    if (mRecentProjects.size() > 10) mRecentProjects.resize(10);
    auto& settings = SettingsManager::instance();
    auto s = settings.get();
    s.lastProjectPath = kept;
    s.recentProjects = mRecentProjects;
    settings.set(s);
    settings.save();
}

void StudioApp::updateTitle() {
    std::string title = "BBFx Studio v" + std::string(BBFX_VERSION_STRING) + " - ";
    title += !mProjectPath.empty() ? mProjectPath : !mSceneTitle.empty() ? mSceneTitle : tr("Untitled");
    if (mModified) title += " *";
    if (title == mWindowTitle) return;
    mWindowTitle = title;
    SDL_SetWindowTitle(mEngine->getSDLWindow(), title.c_str());
}

// ── Projet modifié ───────────────────────────────────────────────────────────

/// Le projet tel qu'il compte : la place des sorties à part, la mise en scène.
std::pair<std::string, std::string> StudioApp::documentText() {
    auto j = ProjectSerializer::stateToJson(captureState());
    std::string stage = j.value("outputs", nlohmann::json()).dump() + j["extra"]["surfaceMap"].dump();
    // Regarder la scène, changer de réseau ou suivre un tempo ne modifie pas le projet.
    j.erase("outputs");
    j["timeline"].erase("bpm");
    if (j.contains("music")) j["music"].erase("sha256");     // l'empreinte du morceau arrive après sa lecture
    for (const char* key : {"surfaceMap", "camera", "network", "assetManifest"}) j["extra"].erase(key);
    std::string content = j.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
    // Nœuds et liens posés sans commande : presets, console, plugins.
    auto* animator = Animator::instance();
    for (const auto& name : animator->getRegisteredNodeNames())
        if (name.rfind("shell/", 0) != 0) content += '\n' + name + ' ' + animator->getRegisteredNode(name)->getTypeName();
    std::set<std::string> links;
    for (const auto& l : animator->getLinks())
        if (l.fromNode.rfind("shell/", 0) != 0 && l.toNode.rfind("shell/", 0) != 0)
            links.insert(l.fromNode + '.' + l.fromPort + '>' + l.toNode + '.' + l.toPort);
    for (const auto& link : links) content += '\n' + link;
    return {std::move(content), std::move(stage)};
}

StudioApp::DocumentMark StudioApp::documentMark() {
    const auto hash = [](const std::string& text) { return std::hash<std::string>{}(text); };
    const auto [content, stage] = documentText();
    return {CommandManager::instance().revision(), hash(content), mPerformanceMode ? mStageHash : hash(stage)};
}

std::string StudioApp::modifiedBy() {
    if (!mSavedMark) return "never saved";
    const auto now = documentMark();
    std::string what;
    if (!(now.commands == mSavedMark->commands)) what += "commands ";
    if (now.content != mSavedMark->content) what += "content ";
    if (now.stage != mSavedMark->stage) what += "stage ";
    return what;
}

void StudioApp::markSaved() {
    mSavedMark = documentMark();
    mAutosavedMark.reset();
    mSettling = 0;
    mModified = false;
}

bool StudioApp::isModified() {
    mModified = mRecovered || (mSettling == 0 && (!mSavedMark || !(*mSavedMark == documentMark())));
    mLastModifiedCheck = std::chrono::steady_clock::now();
    mInputSeen = false;
    return mModified;
}

void StudioApp::followProjectState() {
    if (mSettling > 0 && --mSettling == 0) {
        // Un fichier manquant n'est parfois découvert qu'à la première image du nœud.
        auto* animator = Animator::instance();
        const auto& known = mSerializer.problems();
        for (const auto& name : animator->getRegisteredNodeNames()) {
            const auto* node = animator->getRegisteredNode(name);
            const auto start = trWith("Node '{}': {}", name, "");
            for (const auto& missing : missingResources(*node)) mSerializer.addProblem(start + missing);
            const auto error = node->getErrorText();
            if (!error.empty() && std::none_of(known.begin(), known.end(), [&](const auto& p) { return p.rfind(start, 0) == 0; }))
                mSerializer.addProblem(start + error);
        }
        if (!known.empty()) {
            mShowLoadReport = true;
            ToastSystem::instance().toast(trCounted(static_cast<long long>(known.size()), "%d item could not be restored", "%d items could not be restored"), ToastSeverity::Warning, 6.0f);
        }
        markSaved();
        mPerformanceModePanel->captureRest();
        mRestRevision = CommandManager::instance().revision();
    }
    followRestState();
    if (mPerformanceMode) return;      // relire tout le projet ferait sauter une image ; la question se repose avant de le quitter
    const auto elapsed = std::chrono::steady_clock::now() - mLastModifiedCheck;
    if (elapsed > std::chrono::seconds(5) || (mInputSeen && elapsed > std::chrono::milliseconds(500))) isModified();
    updateTitle();
}

void StudioApp::leaveProject(std::function<void()> next) {
    auto leave = [this, next = std::move(next)] {
        discardAutosave();
        next();
    };
    if (isModified()) mAfterLeave = std::move(leave);
    else mBetweenFrames.push_back(std::move(leave));
}

void StudioApp::renderLeaveDialog() {
    if (!mAfterLeave) return;
    static constexpr const char* kTitle = trLater("Unsaved changes");
    if (!ImGui::IsPopupOpen(kTitle)) ImGui::OpenPopup(kTitle);
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, {0.5f, 0.5f});
    if (!ImGui::BeginPopupModal(trLabel(kTitle), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) return;
    ImGui::Text(tr("Save the changes made to this project?"));
    ImGui::TextDisabled("%s", mProjectPath.empty() ? tr("(never saved)") : mProjectPath.c_str());
    ImGui::Spacing();
    auto answer = std::exchange(mLeaveAnswer, LeaveAnswer::None);
    if (wideButton(trLabel("Save"), 130.0f)) answer = LeaveAnswer::Save;
    ImGui::SetItemDefaultFocus();
    ImGui::SameLine();
    if (wideButton(trLabel("Don't save"), 130.0f)) answer = LeaveAnswer::Discard;
    ImGui::SameLine();
    if (wideButton(trLabel("Cancel"), 130.0f)) answer = LeaveAnswer::Cancel;
    if (answer != LeaveAnswer::None) {
        const auto next = std::exchange(mAfterLeave, nullptr);
        ImGui::CloseCurrentPopup();
        if (answer == LeaveAnswer::Discard) mBetweenFrames.push_back(next);
        if (answer == LeaveAnswer::Save) mBetweenFrames.push_back([this, next] { if (saveCurrent()) next(); });
    }
    ImGui::EndPopup();
}

void StudioApp::renderLoadReport() {
    if (!mShowLoadReport) return;
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, {0.5f, 0.5f});
    ImGui::SetNextWindowSize({640, 280}, ImGuiCond_Appearing);
    if (ImGui::Begin(trLabel("Loading report"), &mShowLoadReport, ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings)) {
        ImGui::TextWrapped(tr("These elements could not be restored. The rest of the project is loaded, and saving keeps "
                           "their settings and links."));
        ImGui::Separator();
        if (ImGui::BeginChild("##problems", {0, -ImGui::GetFrameHeightWithSpacing()}))
            for (const auto& problem : mSerializer.problems()) {
                ImGui::Bullet();
                ImGui::TextWrapped("%s", problem.c_str());
            }
        ImGui::EndChild();
        if (wideButton(trLabel("Close"), 120.0f)) mShowLoadReport = false;
        auto& music = Music::instance();
        if (!music.getPath().empty() && !music.isLoading() && !music.isReady()) {
            ImGui::SameLine();
            if (ImGui::Button(trLabel("Find the track...")))
                if (const auto path = pickFile(AudioClip::kFileFilter, tr("Find the track")); !path.empty()) {
                    // Même place dans le projet : retard, volume et grille corrigée restent.
                    auto j = music.toJson();
                    const std::string expected = j.value("sha256", "");
                    j["path"] = path;
                    music.fromJson(j);
                    if (!expected.empty() && Sha256::hashFile(path) != expected)
                        ToastSystem::instance().toast(tr("This is not the same recording: check that the grid still fits."), ToastSeverity::Warning, 8.0f);
                    CommandManager::instance().touch();
                }
        }
    }
    ImGui::End();
}

// ── Sauvegarde automatique et récupération ───────────────────────────────────

namespace {

std::filesystem::path sessionFile() { return UserPaths::settingsDir() / "session.json"; }

unsigned long processId() {
#ifdef _WIN32
    return GetCurrentProcessId();
#else
    return static_cast<unsigned long>(getpid());
#endif
}

/// Un autre Studio de ce PC, encore ouvert, porte ce numéro.
bool isRunningStudio(unsigned long pid) {
#ifdef _WIN32
    if (pid == 0 || pid == GetCurrentProcessId()) return false;
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, FALSE, pid);
    if (!process) return false;
    wchar_t theirs[1024] = {}, ours[1024] = {};
    DWORD size = 1024;
    const bool alive = WaitForSingleObject(process, 0) == WAIT_TIMEOUT
        && QueryFullProcessImageNameW(process, 0, theirs, &size) && GetModuleFileNameW(nullptr, ours, 1024)
        && std::filesystem::path(theirs).filename() == std::filesystem::path(ours).filename();
    CloseHandle(process);
    return alive;
#else
    if (pid == 0 || pid == processId()) return false;
    std::error_code ec;
    const auto theirs = std::filesystem::read_symlink("/proc/" + std::to_string(pid) + "/exe", ec);
    return !ec && theirs.filename() == UserPaths::programFile().filename();
#endif
}

} // namespace

void StudioApp::tickAutoSave() {
    const auto now = std::chrono::steady_clock::now();
    const int interval = std::max(1, SettingsManager::instance().get().autoSaveInterval);
    if (now - mLastAutoSave < std::chrono::seconds(interval)) return;
    mLastAutoSave = now;
    autoSaveNow();
}

void StudioApp::autoSaveNow() {
    if (!isModified()) return;
    const auto mark = documentMark();
    if (mAutosavedMark && *mAutosavedMark == mark) return;
    // Un second Studio garde ses copies à part : elles n'écrasent pas celles du premier.
    std::string own;
    if (!mOwnsSession) own = "." + std::to_string(processId());
    std::string path = mProjectPath + own + ".autosave";
    if (mProjectPath.empty()) {
        const auto folder = UserPaths::documentsDir() / "autosave";
        std::error_code ec;
        std::filesystem::create_directories(folder, ec);
        path = (folder / ("untitled" + own + ".bbfx-project")).string();
    }
    if (!mSerializer.save(path, captureState(), ProjectSerializer::SaveKind::Autosave)) {
        std::cerr << "[Studio] Auto-save failed: " << path << ": " << mSerializer.getLastError() << std::endl;
        ToastSystem::instance().toast(trWith("Auto-save failed: {}", mSerializer.getLastError()), ToastSeverity::Warning, 6.0f);
        return;
    }
    mAutosavedMark = mark;
    mAutosavePath = path;
    writeSession();
    std::cout << "[Studio] Auto-saved -> " << path << std::endl;
}

void StudioApp::discardAutosave() {
    if (mAutosavePath.empty()) return;
    std::error_code ec;
    std::filesystem::remove(mAutosavePath, ec);
    mAutosavePath.clear();
    mAutosavedMark.reset();
}

void StudioApp::openSession() {
    std::error_code ec;
    if (std::ifstream file(sessionFile()); file) {
        const auto previous = nlohmann::json::parse(file, nullptr, false);
        if (previous.is_object()) {
            if (isRunningStudio(previous.value("pid", 0ul))) return;   // sa séance reste la sienne
            const Recovery found{previous.value("project", std::string()), previous.value("autosave", std::string())};
            const bool orphan = found.project.empty() || !std::filesystem::exists(found.project, ec);
            if (!found.autosave.empty() && std::filesystem::exists(found.autosave, ec) &&
                (orphan || std::filesystem::last_write_time(found.autosave, ec) > std::filesystem::last_write_time(found.project, ec))) {
                mRecovery = found;
                mShowRecoveryDialog = true;
                std::cout << "[Studio] Interrupted session: " << found.autosave << " can be recovered" << std::endl;
            }
        }
    }
    mOwnsSession = true;
    writeSession();
}

void StudioApp::writeSession() {
    if (!mOwnsSession) return;
    std::error_code ec;
    std::filesystem::create_directories(UserPaths::settingsDir(), ec);
    // Tant que la récupération proposée n'a pas eu de réponse, elle reste à proposer.
    const bool waiting = !mRecovery.autosave.empty() && mAutosavePath.empty();
    std::ofstream(sessionFile()) << nlohmann::json{{"pid", processId()},
        {"project", waiting ? mRecovery.project : mProjectPath},
        {"autosave", waiting ? mRecovery.autosave : mAutosavePath}}.dump(2, ' ', false, nlohmann::json::error_handler_t::replace);
}

void StudioApp::closeSession() {
    if (!mOwnsSession) return;
    std::error_code ec;
    std::filesystem::remove(sessionFile(), ec);
}

void StudioApp::recover() {
    const auto found = std::exchange(mRecovery, {});
    if (!openDocument(found.autosave)) return;
    // Le projet reprend son nom ; son fichier n'est remplacé que par un enregistrement.
    mProjectPath = found.project;
    mAutosavePath = found.autosave;
    mRecovered = true;
    if (!mProjectPath.empty()) rememberProject(mProjectPath);
    updateTitle();
    writeSession();
    std::cout << "[Studio] Recovered from " << found.autosave << std::endl;
    askAboutCode();
}

} // namespace bbfx
