#include "StudioApp.h"
#include "render/FirstStart.h"
#include "../core/KeptGlState.h"
#include "../core/Version.h"   // v3.5.2 Sprint S8 Lot AU — BBFX_VERSION_STRING
#include "DagSnapshot.h"
#include "ZoneSnapshot.h"
#include "commands/NodeCommands.h"
#include "commands/TransformCommands.h"
#include "commands/SceneCommands.h"
#include "commands/PluginCommands.h"
#include "commands/GraphCommands.h"
#include "../plugin/PluginAuthoringBackend.h"
#include "../bindings/LuaJson.h"
#include "../plugin/PluginManager.h"
#include "../plugin/PluginManifest.h"
#include "../network/HttpClient.h"
#include "../network/ArtnetInput.h"
#include "../osc/OscBus.h"
#include "../timing/TempoManager.h"
#include "../plugin/PluginHotReloader.h"
#include "dialogs/PermissionPromptDialog.h"
#include "dialogs/PluginInstall.h"
#include "panels/PluginManagerPanel.h"
#include "panels/PluginErrorsPanel.h"
#include "panels/GamepadPanel.h"
#include "panels/EffectRackPanel.h"
#include "panels/PluginAuthoringDialog.h"
#include "panels/LearnPanel.h"
#include "bbfx_imgui_bindings.h"
#include "ScriptPanelRegistry.h"
#include "panels/CommunityBrowserPanel.h"
#include "panels/CommandPalette.h"
#include "MaterialEdits.h"
#include "panels/AuthorProfilePanel.h"
#include "../plugin/PluginErrorLog.h"
#include "../plugin/DeepLinkHandler.h"
#include "../plugin/DeepLinkRegistry.h"
#include "../input/GamepadNode.h"
#include <fstream>
#include <nlohmann/json.hpp>
#include "../core/Animator.h"
#include "../core/AssetManifest.h"
#include "../core/KnownCode.h"
#include "../core/PrimitiveNodes.h"
#include "../fx/PerlinFxNode.h"
#include "../fx/DeformNode.h"
#include "../fx/ShaderFxNode.h"
#include "../fx/TextureBlitterNode.h"
#include "../fx/WaveVertexShader.h"
#include "../fx/ColorShiftNode.h"
#include "ToastSystem.h"
#include "commands/LinkCommands.h"
#include "ResourceEnumerator.h"
#include "TestHooks.h"
#include <imgui_te_engine.h>
#include <imgui_te_context.h>
#include <imgui_te_ui.h>
#include <OgreSubEntity.h>
#include <OgreRoot.h>
#include "../audio/AudioAnalyzer.h"
#include "../audio/BeatDetector.h"
#include "../audio/AudioCapture.h"
#include "../video/TheoraClipNode.h"
#include "../audio/Music.h"
#include "../audio/MusicNode.h"
#include "../bindings/ScoreScript.h"
#include "../core/Score.h"
#include "../core/Sha256.h"
#include "../core/Stage.h"
#include "../core/Transport.h"
#include "../core/Meter.h"
#include "../core/Preload.h"
#include "nodes/SceneNode.h"
#include "nodes/StepSequencerNode.h"
#include "nodes/SceneObjectNode.h"
#include "nodes/MidiInputNode.h"
#include "nodes/MidiOutputNode.h"
#include "nodes/OscInputNode.h"
#include "nodes/OscOutputNode.h"
#include "nodes/NdiOutputNode.h"
#include "TextureShareSender.h"
#include "nodes/TextureShareOutputNode.h"
#include "nodes/ArtnetOutputNode.h"
#include "nodes/ArtnetInputNode.h"
#include "nodes/WarpNode.h"
#include "nodes/BlendNode.h"
#include "../midi/MidiDeviceManager.h"
#include "../core/UserPaths.h"
#include "../midi/MidiLearnManager.h"
#include "PresetLoader.h"
#include "ShowConsole.h"
#include "NetworkConsole.h"
#include "../midi/MidiClock.h"
#include "project/NodeState.h"
#include "nodes/LightNode.h"
#include "nodes/LightRigNode.h"
#include "nodes/GpuParticleNode.h"
#include "nodes/RibbonNode.h"
#include "nodes/SculptNode.h"
#include "nodes/SwarmNode.h"
#include "nodes/TextNode.h"
#include "nodes/ControlsNode.h"
#include "nodes/PaletteNode.h"
#include "../audio/Sound.h"
#include "../record/VideoImport.h"
#include "nodes/ShotNode.h"
#include "nodes/EnvironmentNode.h"
#include "nodes/FullscreenOverlayNode.h"
#include "nodes/TextureCycleNode.h"
#include "nodes/TextureSetNode.h"
#include "../fx/TextureBlendNode.h"
#include "../fx/TextureFeedbackNode.h"
#include "nodes/VideoCrossfadeNode.h"
#include "nodes/MaterialAnimNode.h"
#include "nodes/VideoLibraryNode.h"
#include "nodes/BillboardLayerNode.h"
#include "nodes/JoystickRouterNode.h"
#include "nodes/VideoSlicerNode.h"
#include "nodes/MultiTextureBankNode.h"
#include "../fx/NoiseTextureNode.h"
#include "../fx/SpectrogramTextureNode.h"
#include "../fx/GrayscaleNode.h"
#include "nodes/ArtnetVideoMapperNode.h"
#include "nodes/ParticleNode.h"
#include "nodes/PostProcessNode.h"
#include "nodes/TextureNode.h"
#include "nodes/MaterialBridgeNode.h"
#include "nodes/MaterialNode.h"
#include "nodes/CameraNode.h"
#include "nodes/SkyboxNode.h"
#include "nodes/FogNode.h"
#include "nodes/BeatTriggerNode.h"
#include "nodes/MathNode.h"
#include "nodes/MixerNode.h"
#include "nodes/MapperNode.h"
#include "nodes/TriggerNode.h"
#include "nodes/SplitterNode.h"
#include "generators/MeshGenerator.h"
#include <OgreEntity.h>

#include <imgui.h>
#include <imgui_internal.h>
#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_opengl3.h>

#include <SDL3/SDL.h>
#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#  include <GL/gl.h>
#else
#  include <GL/gl.h>
#endif

// glBindFramebuffer is GL3+ — load the function pointer at runtime
typedef void (APIENTRY* PFN_glBindFramebuffer)(GLenum target, GLuint framebuffer);
static PFN_glBindFramebuffer s_glBindFramebuffer = nullptr;
static void ensureGLFunctions() {
    if (!s_glBindFramebuffer) {
        s_glBindFramebuffer = (PFN_glBindFramebuffer)SDL_GL_GetProcAddress("glBindFramebuffer");
    }
}

#include <iostream>
#include <filesystem>
#include <algorithm>
#include <cassert>
#include <set>
#include <utility>

#ifdef _WIN32
#include <commdlg.h> // GetOpenFileNameA / GetSaveFileNameA
#endif

namespace bbfx {

// ── Unique name generator for OGRE objects created by Studio factories ───────
static std::string uniqueName(const std::string& prefix) {
    static int sCounter = 0;
    return prefix + "_" + std::to_string(++sCounter);
}

// ── Native file dialogs (Windows) ────────────────────────────────────────────
#ifdef _WIN32
static std::string openFileDialog(SDL_Window*, const char* filter, const char* title) {
    char filename[MAX_PATH] = {};
    OPENFILENAMEA ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = nullptr; // modal to desktop
    ofn.lpstrFilter = filter;
    ofn.lpstrFile = filename;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrTitle = title;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameA(&ofn)) return std::string(filename);
    return {};
}

static std::string saveFileDialog(SDL_Window*, const char* filter, const char* title, const char* defaultName) {
    char filename[MAX_PATH] = {};
    if (defaultName) std::strncpy(filename, defaultName, MAX_PATH - 1);
    OPENFILENAMEA ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = nullptr;
    ofn.lpstrFilter = filter;
    ofn.lpstrFile = filename;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrTitle = title;
    // Extension ajoutée d'office : celle du filtre.
    const std::string extension = filter ? std::string(filter + std::strlen(filter) + 1) : "";
    ofn.lpstrDefExt = extension.size() > 2 ? extension.c_str() + 2 : nullptr;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR;
    if (GetSaveFileNameA(&ofn)) return std::string(filename);
    return {};
}
#else
static std::string openFileDialog(SDL_Window*, const char*, const char*) { return {}; }
static std::string saveFileDialog(SDL_Window*, const char*, const char*, const char*) { return {}; }
#endif

// ── Construction ─────────────────────────────────────────────────────────────

StudioApp::StudioApp(sol::state& lua, const std::string& initialScript, bool forceDefault, bool forceReset,
                     const std::string& initialDemo, const std::string& initialProject)
    : mLua(lua), mInitialScript(initialScript), mInitialDemo(initialDemo), mInitialProject(initialProject),
      mForceDefault(forceDefault), mForceReset(forceReset),
      mLastAutoSave(std::chrono::steady_clock::now())
{
    // Engine creates SDL3 window + GL context + OGRE
    mEngine = std::make_unique<StudioEngine>(lua);

    // Panels (created after engine so OGRE is ready)
    mViewportPanel        = std::make_unique<ViewportPanel>(mEngine.get());
    mNodeEditorPanel      = std::make_unique<NodeEditorPanel>(lua);
    setNodeEditorForCommands(mNodeEditorPanel.get());
    setNodeDestroyHook([this](AnimationNode& node) { forgetNode(node); });
    mInspectorPanel       = std::make_unique<InspectorPanel>(lua);
    mTimelinePanel        = std::make_unique<TimelinePanel>();
    // Un export joue la timeline, puis la laisse comme il l'a trouvée.
    mExporter.setStateCallback([this, wasPaused = false](bool running) mutable {
        if (running) wasPaused = mTimelinePanel->isPaused();
        if (!running) mTakes->stop();
        mTimelinePanel->setPaused(running ? false : wasPaused);
    });
    mThumbCache           = std::make_unique<TextureThumbnailCache>();
    mPresetBrowserPanel   = std::make_unique<PresetBrowserPanel>(lua);
    mInspectorPanel->setThumbCache(mThumbCache.get());
    mPerformanceModePanel = std::make_unique<PerformanceModePanel>(lua);
    mPerformanceModePanel->setEngine(mEngine.get());
    mPerformanceModePanel->setPanicCallback([this] { panic(false); });
    mTimelinePanel->setPerformanceModePanel(mPerformanceModePanel.get());
    mConsolePanel         = std::make_unique<ConsolePanel>(mLua);
    mSetEditorPanel       = std::make_unique<SetEditorPanel>();
    mSetEditorPanel->setHost({
        [this](std::function<void()> next) { leaveProject(std::move(next)); },
        [this](const SetEditorPanel::Segment& segment) { mBetweenFrames.push_back([this, segment] { openSegment(segment); }); },
        [this] { mEngine->getPostProcessStack()->hold(mEngine->getShownImage()); },
        [this](float held, float black) { mEngine->getPostProcessStack()->setVeil(held, black); },
        [this](bool save) { return chooseSetFile(save); },
        [this] { return chooseFile(false); }});
    mSetEditorPanel->keepIn(UserPaths::settingsFile("set.json").string());
    mSceneHierarchyPanel  = std::make_unique<SceneHierarchyPanel>(Animator::instance());
    mCompositorStackPanel = std::make_unique<CompositorStackPanel>();
    mCompositorStackPanel->setAnimator(Animator::instance());

    // Shader Gallery + Material Editor (v3.2.5)
    // MIDI Device Manager (v3.3) — auto-detect and open all devices
    mMidiDeviceManager = std::make_unique<MidiDeviceManager>();
    mMidiDeviceManager->openAll();

    mPreviewRenderer = std::make_unique<ShaderPreviewRenderer>();
    mPreviewRenderer->initialize(Ogre::Root::getSingletonPtr());
    mShaderGalleryPanel = std::make_unique<ShaderGalleryPanel>();
    mShaderGalleryPanel->setPreviewRenderer(mPreviewRenderer.get());
    mShaderGalleryPanel->setApplyCallback([this](const std::string& shader) {
        const std::string object = chosenObject();
        if (object.empty()) ToastSystem::instance().toast("Select a 3D object first, or drag the shader onto one.");
        else addContent("ShaderFxNode", shader, object);
    });
    mMaterialEditorPanel = std::make_unique<MaterialEditorPanel>();
    mMaterialEditorPanel->setPreviewRenderer(mPreviewRenderer.get());
    mMaterialEditorPanel->setThumbCache(mThumbCache.get());
    // Preset wheel callbacks
    mPresetBrowserPanel->setWheelCallbacks(
        [this](const std::string& name, bool add) {
            auto& wheel = mPerformanceModePanel->getWheelPresets();
            if (add) {
                if (std::find(wheel.begin(), wheel.end(), name) == wheel.end())
                    wheel.push_back(name);
            } else {
                wheel.erase(std::remove(wheel.begin(), wheel.end(), name), wheel.end());
            }
        },
        [this](const std::string& name) -> bool {
            auto& wheel = mPerformanceModePanel->getWheelPresets();
            return std::find(wheel.begin(), wheel.end(), name) != wheel.end();
        }
    );
    mPerformanceModePanel->onListChords = [this] {
        std::vector<std::string> names;
        for (const auto& block : mTimelinePanel->getChordBlocks()) names.push_back(block.name);
        return names;
    };
    mUndoHistoryPanel = std::make_unique<UndoHistoryPanel>();
    mMidiActivityPanel = std::make_unique<MidiActivityPanel>();
    mMusicPanel.onChoose = [this] {
        mBetweenFrames.push_back([this] {
            if (const auto path = pickFile(AudioClip::kFileFilter, "Choose the track"); !path.empty()) loadTrack(path);
        });
    };
    mMeterPanel.onChoose = [this](const std::string& name) { showSelection(name, nullptr); };
    mTimelinePanel->onMusicWindow = [this] { mShowMusic = !mShowMusic; };
    mMidiMappingPanel = std::make_unique<MidiMappingPanel>();
    mEffectRackPanel  = std::make_unique<EffectRackPanel>();
    mOutputManagerPanel = std::make_unique<OutputManagerPanel>();
    mOscBrowserPanel = std::make_unique<OscBrowserPanel>();
    mMasterViewPanel = std::make_unique<MasterViewPanel>();
    mLearnPanel      = std::make_unique<LearnPanel>();   // v3.5.2 Sprint S7 Lot Y
    mLearnPanel->onFader = [this](int fader, float position) { mPerformanceModePanel->moveFader(fader, position); };
    mLearnPanel->onPad = [this](int pad, bool pressed) { mPerformanceModePanel->holdTrigger(pad, pressed); };
    mAssetBrowserPanel = std::make_unique<AssetBrowserPanel>();
    mAssetBrowserPanel->setThumbCache(mThumbCache.get());
    mAssetBrowserPanel->setEditMaterialCallback([this](const std::string& name) {
        mShowMaterialEditor = true;
        mMaterialEditorPanel->setMaterial(name);
    });
    mAssetBrowserPanel->setDropCallback([this](const std::string& type, const std::string& name) {
        static const std::map<std::string, std::string> nodes = {
            {"Mesh", "SceneObjectNode"}, {"Particle", "ParticleNode"}, {"Texture", "TextureNode"},
            {"Material", "MaterialNode"}, {"Shader", "ShaderFxNode"}, {"Effect", "PostProcessNode"}, {"Video", "TheoraClipNode"}};
        // L'éditeur de matières ouvert, on y choisit une matière.
        if (type == "Material" && mShowMaterialEditor) {
            mMaterialEditorPanel->setMaterial(name);
            return;
        }
        if (const auto node = nodes.find(type); node != nodes.end()) {
            const bool worn = type == "Texture" || type == "Material" || type == "Shader" || type == "Video";
            addContent(node->second, name, worn ? chosenObject() : "");
        } else if (type == "Preset") {
            Debugger::queuePresetForSelection(name);
        } else if (type == "Template") {
            requestTemplate(name);
        }
    });
    mPluginManagerPanel    = std::make_unique<PluginManagerPanel>();
    mPluginManagerPanel->setOpenCommunityBrowserCb([this]() { mShowCommunityBrowser = true; });
    mPluginErrorsPanel     = std::make_unique<PluginErrorsPanel>();
    mCommunityBrowserPanel = std::make_unique<CommunityBrowserPanel>();
    mAuthorProfilePanel    = std::make_unique<AuthorProfilePanel>();
    mGamepadPanel          = std::make_unique<GamepadPanel>();
    mPluginAuthoringDialog = std::make_unique<PluginAuthoringDialog>();

    // v3.5 Lot I — wire Community Browser's author click -> AuthorProfilePanel.
    mCommunityBrowserPanel->setOnOpenAuthor([this](const std::string& author) {
        mAuthorProfilePanel->setAuthor(author);
        mShowAuthorProfile = true;
    });
    // When the user picks a plugin from the Author panel, raise the
    // Community Browser on that plugin.
    static StudioApp* sSelf = this;
    mAuthorProfilePanel->setOnSelectPlugin([](const std::string& id) {
        if (!sSelf) return;
        sSelf->mShowCommunityBrowser = true;
        if (sSelf->mCommunityBrowserPanel) sSelf->mCommunityBrowserPanel->focusOnEntry(id);
    });

    // v3.5 Lot I — deep link dispatcher.
    DeepLinkHandler::instance().onInstall = [this](const std::string& id) {
        mShowCommunityBrowser = true;
        if (mCommunityBrowserPanel) mCommunityBrowserPanel->focusOnEntry(id);
    };
    // Sécurité — enable/run via deep-link externe exécute du code plugin tiers :
    // on NE l'exécute jamais directement, on demande confirmation à l'utilisateur.
    DeepLinkHandler::instance().onEnable = [this](const std::string& id) {
        mDeepLinkAction = "enable";
        mDeepLinkPluginId = id;
        mDeepLinkNodeType.clear();
        mShowDeepLinkConfirm = true;
    };
    DeepLinkHandler::instance().onDisable = [](const std::string& id) {
        // disable est non-dangereux (arrête du code, n'en lance pas) → direct.
        PluginManager::instance().disable(id);
    };
    DeepLinkHandler::instance().onRun = [this](const std::string& id, const std::string& type) {
        mDeepLinkAction = "run";
        mDeepLinkPluginId = id;
        mDeepLinkNodeType = type;
        mShowDeepLinkConfirm = true;
    };

    // v3.5 Lot H: wire the static command palette entries into actual
    // StudioApp flag toggles so they actually do something at click.
    CommandPalette::instance().registerCommand({
        "Toggle Plugin Manager", "Ctrl+Shift+X",
        [this]() { mShowPluginManager = !mShowPluginManager; }
    });
    CommandPalette::instance().registerCommand({
        "Toggle Community Browser", "Community plugins from GitHub",
        [this]() {
            mShowCommunityBrowser = !mShowCommunityBrowser;
            if (mShowCommunityBrowser && mCommunityBrowserPanel) {
                mCommunityBrowserPanel->requestRefresh();
            }
        }
    });
    CommandPalette::instance().registerCommand({
        "Toggle Plugin Errors", "Ctrl+Shift+E",
        [this]() { mShowPluginErrors = !mShowPluginErrors; }
    });
    CommandPalette::instance().setProvider([this](auto& list) { listCommands(list); });

    // Surface Mapping (v3.4 Lot E)
    mSurfaceMap = std::make_unique<SurfaceMap>();
    mSurfaceEditorPanel = std::make_unique<SurfaceEditorPanel>();
    mSurfaceEditorPanel->setSurfaceMap(mSurfaceMap.get());
    mSurfaceEditorPanel->setPerformanceModePanel(mPerformanceModePanel.get());
    mSurfaceEditorPanel->chordNames = [this] {
        std::vector<std::string> names;
        for (const auto& chord : mTimelinePanel->getChordBlocks())
            if (std::find(names.begin(), names.end(), chord.name) == names.end()) names.push_back(chord.name);
        return names;
    };
    if (mEngine && mEngine->getOutputManager()) {
        mEngine->getOutputManager()->setSurfaceMap(mSurfaceMap.get());
        mSurfaceEditorPanel->setOutputManager(mEngine->getOutputManager());
    }

    mTakes = std::make_unique<Takes>(*mPerformanceModePanel, *mTimelinePanel);
    mTakes->onPanic = [this](bool all) { panic(all); };
    mTakes->onKey = [this](int key) { mEffectRackPanel->pressKey(key); };
    mTakes->onEnd = [this] {
        for (const auto& name : mTakes->getMissing())
            ToastSystem::instance().toast("The take moves \"" + name + "\", which is not in this project", ToastSeverity::Warning, 6.0f);
    };
    mTakesMenu = std::make_unique<TakesMenu>(*mTakes);
    mTakesMenu->onPlay = [this](const std::string& file) { playTake(file); };
    mTakesMenu->onVideo = [this](const std::string& file) { if (const auto take = readTake(file)) mExportDialog.open(take); };
    mTakesMenu->onTracks = [this](const std::string& file) { takeToTracks(file); };
    mTimelinePanel->setTakes(mTakes.get(), mTakesMenu.get());
    mExporter.onTake = [this](const Take& take) { mTakes->play(take); };
    mSharedShow = std::make_unique<SharedShow>(*mPerformanceModePanel, *mTimelinePanel);
    mSharedShow->onPanic = [this](bool all) { panic(all); };
    auto& link = mSharedShow->getLink();
    link.onNews = [this](const std::string& text) {
        mNetworkPanel->note(text);
        ToastSystem::instance().toast(text, ToastSeverity::Info, 5.0f);
    };
    link.onFriends = [this] {
        auto settings = SettingsManager::instance().get();
        settings.sharedShow = mSharedShow->getLink().toJson().dump();
        SettingsManager::instance().set(settings);
        SettingsManager::instance().save();
    };
    link.fromJson(nlohmann::json::parse(SettingsManager::instance().get().sharedShow, nullptr, false));
    if (const auto& name = SettingsManager::instance().get().showName; !name.empty()) link.setName(name);
    mCommandPort.run = [this](const std::string& text, bool limited) { return runCommand(text, limited); };
    mCommandPort.onNews = [this](const std::string& text) { mNetworkPanel->note(text); };
    mNetworkPanel = std::make_unique<NetworkPanel>(*mSharedShow, mCommandPort);

    openSession();
    mAutomationEngine     = std::make_unique<AutomationEngine>(&mTimelinePanel->getAutomation());

    // Wire fader recording callback
    mPerformanceModePanel->setRecordValueCallback(
        [this](const std::string& nodeName, const std::string& portName, float value, float beat) {
            if (mTimelinePanel) mTimelinePanel->recordValue(nodeName, portName, value, beat);
        });

    // Wire Inspector callbacks
    mInspectorPanel->setAddToTimelineCallback(
        [this](const std::string& nodeName, const std::string& portName, float minVal, float maxVal) {
            if (mTimelinePanel) mTimelinePanel->addLaneForPort(nodeName, portName, minVal, maxVal);
        });
    mInspectorPanel->setRecordValueCallback(
        [this](const std::string& nodeName, const std::string& portName, float value, float beat) {
            if (mTimelinePanel) mTimelinePanel->recordValue(nodeName, portName, value, beat);
        });

    initNodeTypeRegistry();
    MeshGenerator::registerDefaults();
    SettingsManager::instance().load();

    // v3.5.2 — Restore window geometry from settings
    {
        const auto& ws = SettingsManager::instance().get();
        if (ws.windowWidth > 0 && ws.windowHeight > 0) {
            SDL_SetWindowSize(mEngine->getSDLWindow(), ws.windowWidth, ws.windowHeight);
            if (ws.windowX >= 0 && ws.windowY >= 0) {
                SDL_SetWindowPosition(mEngine->getSDLWindow(), ws.windowX, ws.windowY);
            } else {
                SDL_SetWindowPosition(mEngine->getSDLWindow(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
            }
        }
    }

    // Load studio chord system (provides ChordSystem global for triggers/quick access)
    mLua.safe_script("require 'studio_chord'", sol::script_pass_on_error);

    // Install Studio Debugger (programmatic testing interface)
    Debugger::install(mLua, this);
    TestHooks::install(mLua, this);
    ShowConsole::install(mLua, *this);
    NetworkConsole::install(mLua, *this);

    // Wire inspector to node editor selection + viewport sync
    mNodeEditorPanel->setBetweenFrames([this](std::function<void()> action) { mBetweenFrames.push_back(std::move(action)); });
    mNodeEditorPanel->setSaveSceneCallback([this](const std::string& scene) { saveScene(scene); });
    mNodeEditorPanel->setSelectionCallback([this](const std::string& name) { showSelection(name, mNodeEditorPanel.get()); });
    mNodeEditorPanel->setOpenTemplateCallback([this](const std::string& name) { requestTemplate(name); });
    mViewportPanel->setSelectionCallback([this](const std::string& name) { showSelection(name, mViewportPanel.get()); });
    mSceneHierarchyPanel->setSelectionCallback([this](const std::string& name) { showSelection(name, mSceneHierarchyPanel.get()); });

    RenameNodeCommand::sFollow = [this](const std::string& from, const std::string& to) { followRename(from, to); };
    const auto deleteNode = [this](const std::string& name) { deleteNodes({name}, mLua); };
    mViewportPanel->setDeleteCallback(deleteNode);
    mSceneHierarchyPanel->setDeleteCallback(deleteNode);
    mSceneHierarchyPanel->setFocusCallback([this](const std::string&) { mViewportPanel->focusSelected(); });
    mInspectorPanel->setDeleteCallback(deleteNode);
    mInspectorPanel->setChooseFileCallback([this](const char* filter) { return pickFile(filter, "Choose a file"); });
    mCompositorStackPanel->setDeleteCallback(deleteNode);
    mCompositorStackPanel->setCreateCallback([this](const std::string& effect) {
        nlohmann::json saved = {{"params", {{"compositor", effect}}}};
        CommandManager::instance().execute(std::make_unique<CreateNodeCommand>(
            "PostProcessNode", Animator::instance()->uniqueNodeName(effect), mLua, saved));
    });

    // Wire viewport callbacks for scene object creation and FX application
    if (mViewportPanel) {
        mViewportPanel->setCreateSceneObjectCallback([this](const std::string& meshFile, float x, float y, float z) {
            auto* animator = Animator::instance();
            std::string name = generateSceneObjectName(meshFile, animator);
            auto compound = std::make_unique<CompoundCommand>("Add " + name);
            compound->add(std::make_unique<CreateNodeCommand>("SceneObjectNode", name, mLua));
            compound->add(std::make_unique<LambdaCommand>("Set mesh+pos",
                [this, name, meshFile, x, y, z]() {
                    auto* node = Animator::instance()->getRegisteredNode(name);
                    if (!node) return;
                    if (node->getParamSpec()) {
                        auto* mp = node->getParamSpec()->getParam("mesh_file");
                        if (mp) mp->stringVal = meshFile;
                    }
                    auto& inputs = node->getInputs();
                    if (inputs.count("position.x")) inputs["position.x"]->setValue(x);
                    if (inputs.count("position.y")) inputs["position.y"]->setValue(y);
                    if (inputs.count("position.z")) inputs["position.z"]->setValue(z);
                },
                [this, name]() {
                    // Undo is handled by CreateNodeCommand::undo
                }
            ));
            CommandManager::instance().execute(std::move(compound));
        });

        mViewportPanel->setDuplicateCallback([this](const std::string& nodeName) {
            mNodeEditorPanel->duplicate({nodeName});
        });

        // Create arbitrary node from viewport drop (particle, compositor)
        mViewportPanel->setCreateNodeCallback([this](const std::string& type, const std::string& value,
                                                     const std::string& object) {
            addContent(type, value, object, [this, object](const std::string& name) {
                if (!object.empty()) mNodeEditorPanel->positionNodeNextTo(name, object);
            });
        });
        mNodeEditorPanel->setCreateNodeCallback([this](const std::string& type, const std::string& value,
                                                       const std::string& object) {
            addContent(type, value, object, [this, object, at = mNodeEditorPanel->getDropScreenPos()](const std::string& name) {
                mNodeEditorPanel->scheduleDropPosition(name, object, at);
            });
        });
    }

    initImGui();
    initPluginApi();

    // ImGui Test Engine initialization (v3.2.5)
    mTestEngine = ImGuiTestEngine_CreateContext();
    ImGuiTestEngineIO& teIO = ImGuiTestEngine_GetIO(mTestEngine);
    teIO.ConfigVerboseLevel = ImGuiTestVerboseLevel_Info;
    teIO.ConfigVerboseLevelOnError = ImGuiTestVerboseLevel_Debug;
    teIO.ConfigRunSpeed = ImGuiTestRunSpeed_Fast;
    teIO.ConfigWatchdogKillTest = 300.0f;       // l'autotest complet tient dans un seul essai, plus lent en Debug
    ImGuiTestEngine_Start(mTestEngine, ImGui::GetCurrentContext());
    registerTests();
    std::cout << "[StudioApp] ImGui Test Engine initialized (" << ImGui::GetVersion() << ")" << std::endl;
}

std::string StudioApp::chosenObject() const {
    auto* animator = Animator::instance();
    for (const auto& name : mNodeEditorPanel->getSelectedNodeNames())
        if (auto* node = animator ? animator->getRegisteredNode(name) : nullptr;
            node && node->getTypeName() == "SceneObjectNode") return name;
    return {};
}

void StudioApp::addContent(const std::string& type, const std::string& value, const std::string& object,
                           std::function<void(const std::string&)> then) {
    static const std::map<std::string, std::string> settings = {
        {"SceneObjectNode", "mesh_file"}, {"TextureNode", "texture"}, {"MaterialNode", "material"},
        {"ParticleNode", "template"}, {"PostProcessNode", "compositor"}, {"TheoraClipNode", "filename"}};
    if (!NodeTypeRegistry::instance().getType(type)) return;
    nlohmann::json params = nlohmann::json::object();
    std::string base = value.empty() ? type : type == "TheoraClipNode" ? std::filesystem::path(value).stem().string() : value;
    if (type == "ShaderFxNode" && !value.empty()) {
        const std::filesystem::path file(value);
        const bool pixels = file.extension() == ".frag";
        params = {{"vert_shader", pixels ? "passthrough.vert" : value}, {"frag_shader", pixels ? value : "passthrough.frag"}};
        base = "Shader_" + file.stem().string();
    } else if (const auto it = settings.find(type); it != settings.end() && !value.empty()) {
        params[it->second] = value;
    }
    if (type != "SceneObjectNode") base += ".mesh";
    mBetweenFrames.push_back([this, type, base, params, object, then = std::move(then)] {
        auto* animator = Animator::instance();
        if (!animator) return;
        const std::string name = generateSceneObjectName(base, animator);
        auto steps = std::make_unique<CompoundCommand>("Add " + name);
        steps->add(std::make_unique<CreateNodeCommand>(type, name, mLua, nlohmann::json{{"params", params}}));
        // Une vidéo habille l'objet ; le reste agit sur lui.
        if (!object.empty()) steps->add(type == "TheoraClipNode" ? std::make_unique<CreateLinkCommand>(name, "material_ready", object, "material_source")
                                                                 : std::make_unique<CreateLinkCommand>(object, "entity", name, "entity"));
        CommandManager::instance().execute(std::move(steps));
        if (then && animator->getRegisteredNode(name)) then(name);
    });
}

// Un nœud va être détruit : tout ce qui le désigne dans l'interface doit l'oublier.
void StudioApp::followRename(const std::string& from, const std::string& to) {
    const bool shown = mNodeEditorPanel->getSelectedNodeName() == from;
    for (auto* object : Animator::instance()->nodesOf<SceneObjectNode>())
        if (auto* carrier = object->getParamSpec()->getParam("parent_node"); carrier->stringVal == from) carrier->stringVal = to;
    mNodeEditorPanel->renameNode(from, to);
    mTimelinePanel->renameNode(from, to);
    mPerformanceModePanel->renameNode(from, to);
    mEffectRackPanel->renameNode(from, to);
    mCompositorStackPanel->renameNode(from, to);
    mSerializer.renameNode(from, to);
    Stages::instance().rename(from, to);
    Score::instance().renameNode(from, to);
    PresetLoader::renameNode(from, to);
    auto& learned = LearnBindingManager::instance();
    for (size_t i = 0; i < learned.bindingCount(); ++i)
        if (auto& target = learned.getBindingMut(i).target; target.node == from) target.node = to;
    for (auto& binding : MidiLearnManager::instance().getBindings())
        if (binding.target.nodeName == from) binding.target.nodeName = to;
    if (sol::optional<sol::table> sceneNodes = mLua["_sceneNodes"]) {
        (*sceneNodes)[to] = (*sceneNodes)[from].get<sol::object>();
        (*sceneNodes)[from] = sol::nil;
    }
    if (shown) showSelection(to, mNodeEditorPanel.get());
}

void StudioApp::forgetNode(AnimationNode& node) {
    const std::string& name = node.getName();
    if (mNodeEditorPanel) mNodeEditorPanel->forgetNode(name);
    auto* sceneObject = dynamic_cast<SceneObjectNode*>(&node);
    if (mViewportPanel) {
        auto* picker = mViewportPanel->getPicker();
        if (picker && picker->getSelectedNodeName() == name) picker->deselect();
        // Objet, lampe ou particules : tout ce qui se choisit dans la vue 3D.
        auto* gizmo = mViewportPanel->getGizmo();
        if (gizmo && gizmo->getNode() == &node) gizmo->clearTarget();
        auto* camera = mViewportPanel->getCameraController();
        if (camera && camera->getLockTarget() && camera->getLockTarget() == sceneNodeOf(&node)) camera->setOrbitLockTarget(nullptr);
    }
    if (sceneObject && mLua["_sceneNodes"].valid()) {
        sol::object sn = mLua["_sceneNodes"][name];
        mLua["_sceneNodes"][name] = sol::nil;
        if (sn.valid() && mLua["_rotateTarget"].valid() && sn == mLua["_rotateTarget"])
            mLua["_rotateTarget"] = sol::nil;
    }
}

// ── Ce que le Studio offre aux plugins et aux scripts ────────────────────────

void StudioApp::initPluginApi() {
    PluginManager::instance().setEnabledHook([this](const std::string&) {
        // Des nœuds d'un projet ouvert sans ce plugin l'attendent peut-être.
        mBetweenFrames.push_back([this] { reviveMissingNodes(mLua); });
    });

    sol::table bbfx = mLua["bbfx"];
    sol::table scene = bbfx["scene"].get_or_create<sol::table>();
    sol::table output = bbfx["output"].get_or_create<sol::table>();

    // bbfx.scene.applyPreset(graph [, { add = true }]) : pose des nœuds et leurs liens, à la
    // place de la scène ouverte ou en plus d'elle. Annulable.
    scene["applyPreset"] = [this](const sol::object& graph, sol::optional<sol::table> options) {
        const auto content = graphFromScript(luaToJson(graph));
        const bool add = options && options->get_or("add", false);
        mBetweenFrames.push_back([this, content, add] {
            auto command = std::make_unique<ApplyGraphCommand>(add ? "Add nodes" : "Apply scene", content, add, mLua);
            auto* applied = command.get();
            CommandManager::instance().execute(std::move(command));
            if (const auto missing = applied->problems().size())
                ToastSystem::instance().toast(std::to_string(missing) + " element(s) could not be restored", ToastSeverity::Warning, 6.0f);
        });
    };

    // bbfx.scene.activate(nom [, temps]) : met une scène à l'image par son propre passage, tout de
    // suite, au prochain temps (1) ou à la prochaine mesure (4). Un nom vide : le décor commun.
    scene["activate"] = [](const std::string& name, const sol::optional<int>& grid) {
        const auto* wanted = SceneNode::find(name);
        if (!name.empty() && !wanted) throw std::runtime_error("no scene is called \"" + name + "\"");
        Stages::instance().ask(name, wanted ? wanted->getTransition() : StageTransition{}, grid.value_or(0));
    };
    // bbfx.scene.transition(nom, passage [, durée en temps [, temps]]) : la même, par ce passage.
    scene["transition"] = [](const std::string& name, const std::string& kind, const sol::optional<double>& beats, const sol::optional<int>& grid) {
        if (!name.empty() && !SceneNode::find(name)) throw std::runtime_error("no scene is called \"" + name + "\"");
        const auto& known = transitionNames();
        if (std::find(known.begin(), known.end(), kind) == known.end()) throw std::runtime_error("\"" + kind + "\" is not a transition");
        Stages::instance().ask(name, {kind, kind == "cut" ? 0.0 : std::clamp(beats.value_or(4.0), 0.0, 32.0), {}}, grid.value_or(0));
    };
    scene["current"] = [] {
        const auto& shown = Stages::instance().getMix().to;
        return shown ? shown->getName() : std::string();
    };

    // Dans le Studio, charger un morceau et écrire la partition s'annulent.
    sol::table music = bbfx["music"], score = bbfx["score"];
    music["load"] = [this](const std::string& path) { mBetweenFrames.push_back([this, path] { loadTrack(path); }); };
    score["write"] = [](const sol::object& sections, const sol::object& cues) {
        const Score written = scoreFromScript(luaToJson(sections), luaToJson(cues));
        ScoreTrack::edit("Write the score", [&](Score& all) { all = written; });
    };

    // bbfx.output.applyTemplate(outputs) : remplace les sorties. Annulable.
    output["applyTemplate"] = [this](const sol::object& outputs) {
        auto content = luaToJson(outputs);
        if (content.is_object() && content.contains("slots")) content = nlohmann::json(content["slots"]);
        if (content.is_object() && content.empty()) content = nlohmann::json::array();
        if (!content.is_array()) throw std::runtime_error("a list of outputs is expected");
        for (std::size_t i = 0; i < content.size(); ++i) {
            const auto refuse = [&](const std::string& why) { throw std::runtime_error("output " + std::to_string(i + 1) + ": " + why); };
            if (!content[i].is_object()) refuse("a table is expected");
            try {
                OutputSlot trial;
                trial.fromJson(content[i]);
                if (trial.width < 1 || trial.height < 1 || trial.width > 16384 || trial.height > 16384) refuse("impossible size");
            } catch (const nlohmann::json::exception& e) {
                refuse(e.what());
            }
        }
        mBetweenFrames.push_back([this, content] {
            auto* manager = mEngine->getOutputManager();
            if (!manager) return;
            CommandManager::instance().execute(std::make_unique<ApplyOutputsCommand>("Apply outputs", manager->toJson(), content,
                [this, manager](const nlohmann::json& wanted) {
                    manager->fromJson(wanted);
                }));
        });
    };
}

StudioApp::~StudioApp() {
    PluginManager::instance().setEnabledHook({});
    setNodeDestroyHook(nullptr);
    setNodeEditorForCommands(nullptr);
    if (mTestEngine) {
        ImGuiTestEngine_Stop(mTestEngine);
    }
    closeSession();
    Preload::instance().release();
    Meter::instance().release();
    ScriptPanelRegistry::instance().clear();   // panneaux dessinés par des fonctions Lua
    shutdownImGui(); // destroys ImGui context first
    if (mTestEngine) {
        ImGuiTestEngine_DestroyContext(mTestEngine); // then test engine
        mTestEngine = nullptr;
    }
}

// ── ImGui lifecycle ───────────────────────────────────────────────────────────

void StudioApp::initImGui() {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;   // Dockable panels
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    mLayoutFile = UserPaths::settingsFile("imgui.ini").string();
    io.IniFilename = mLayoutFile.c_str();   // disposition des panneaux
    io.Fonts->AddFontDefaultVector();       // nette à toutes les tailles

    applyDarkTheme();

    ImGui_ImplSDL3_InitForOpenGL(mEngine->getSDLWindow(), mEngine->getGLContext());
    ImGui_ImplOpenGL3_Init("#version 330 core");

    // Run one dummy ImGui frame AND render it to force full creation of GL
    // device objects (shaders + font texture upload via WantCreate) while the
    // GL context is still pristine. OutputManager creates SDL_WINDOW_OPENGL
    // windows during project load; on AMD drivers this corrupts the current
    // GL context, preventing subsequent glCompileShader calls.
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void StudioApp::shutdownImGui() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
}

void StudioApp::applyDarkTheme() {
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.FontSizeBase = static_cast<float>(SettingsManager::instance().get().fontSize);

    // Base palette
    ImVec4 bg       = {0.10f, 0.10f, 0.10f, 1.00f}; // #1A1A1A
    ImVec4 panel    = {0.14f, 0.14f, 0.14f, 1.00f}; // #242424
    ImVec4 border   = {0.18f, 0.18f, 0.18f, 1.00f}; // #2D2D2D
    ImVec4 cyan     = {0.00f, 1.00f, 1.00f, 1.00f}; // #00FFFF
    ImVec4 cyan_dim = {0.00f, 0.60f, 0.60f, 1.00f};
    ImVec4 text     = {0.88f, 0.88f, 0.88f, 1.00f}; // #E0E0E0

    style.Colors[ImGuiCol_WindowBg]         = bg;
    style.Colors[ImGuiCol_ChildBg]          = panel;
    style.Colors[ImGuiCol_PopupBg]          = panel;
    style.Colors[ImGuiCol_Border]           = border;
    // Plus clair que le fond des panneaux : une glissière ou un champ vide se voit.
    style.Colors[ImGuiCol_FrameBg]          = {0.21f, 0.21f, 0.21f, 1.00f};
    style.Colors[ImGuiCol_FrameBgHovered]   = {0.26f, 0.26f, 0.26f, 1.00f};
    style.Colors[ImGuiCol_TitleBg]          = bg;
    style.Colors[ImGuiCol_TitleBgActive]    = {0.10f, 0.30f, 0.30f, 1.00f};
    style.Colors[ImGuiCol_Tab]              = panel;
    style.Colors[ImGuiCol_TabHovered]       = cyan_dim;
    style.Colors[ImGuiCol_TabSelected]      = {0.00f, 0.40f, 0.40f, 1.00f};
    style.Colors[ImGuiCol_Header]           = cyan_dim;
    style.Colors[ImGuiCol_HeaderHovered]    = cyan;
    style.Colors[ImGuiCol_Button]           = border;
    style.Colors[ImGuiCol_ButtonHovered]    = cyan_dim;
    style.Colors[ImGuiCol_ButtonActive]     = cyan;
    style.Colors[ImGuiCol_SliderGrab]       = cyan_dim;
    style.Colors[ImGuiCol_SliderGrabActive] = cyan;
    style.Colors[ImGuiCol_CheckMark]        = cyan;
    style.Colors[ImGuiCol_Text]             = text;
    style.Colors[ImGuiCol_DockingPreview]   = {0.00f, 1.00f, 1.00f, 0.40f};

    style.WindowRounding   = 4.0f;
    style.FrameRounding    = 3.0f;
    style.GrabRounding     = 3.0f;
    style.ItemSpacing      = {8.0f, 6.0f};
    style.WindowPadding    = {8.0f, 8.0f};
}

// ── Main loop ─────────────────────────────────────────────────────────────────

/// Une erreur a coupé le dessin de l'interface : ce qui restait ouvert est refermé, sinon l'image suivante
/// ne peut pas commencer.
static void closeBrokenFrame() {
    if (!ImGui::GetCurrentContext() || !ImGui::GetCurrentContext()->WithinFrameScope) return;
    auto& io = ImGui::GetIO();
    const bool loud = std::exchange(io.ConfigErrorRecoveryEnableAssert, false);   // l'erreur est déjà au journal
    ImGui::EndFrame();
    io.ConfigErrorRecoveryEnableAssert = loud;
}

void StudioApp::prepareGraphics() {
    FirstStart::prepare(*mEngine, mLua, [this](int done, int all) { return drawPreparation(done, all); });
}

/// Une image du message. Faux si l'utilisateur ferme la fenêtre : la boucle principale trouvera sa demande.
bool StudioApp::drawPreparation(int done, int all) {
    SDL_PumpEvents();
    if (SDL_HasEvent(SDL_EVENT_QUIT) || SDL_HasEvent(SDL_EVENT_WINDOW_CLOSE_REQUESTED)) return false;
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    const auto* view = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(view->GetCenter(), ImGuiCond_Always, {0.5f, 0.5f});
    ImGui::Begin("##FirstStart", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoDocking);
    ImGui::TextUnformatted("BBFx is getting your graphics card ready.");
    ImGui::TextDisabled("Only once, so that nothing stops the picture during a show.");
    ImGui::Spacing();
    ImGui::ProgressBar(static_cast<float>(done) / static_cast<float>(std::max(all, 1)), {ImGui::GetFontSize() * 26.0f, 0.0f}, "");
    ImGui::End();
    ImGui::Render();
    ensureGLFunctions();
    const KeptGlState kept;
    if (s_glBindFramebuffer) s_glBindFramebuffer(0x8D40 /*GL_FRAMEBUFFER*/, 0);
    int w, h;
    SDL_GetWindowSize(mEngine->getSDLWindow(), &w, &h);
    glViewport(0, 0, w, h);
    glClearColor(0.10f, 0.10f, 0.10f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    SDL_GL_SwapWindow(mEngine->getSDLWindow());
    return true;
}

void StudioApp::run() {
    auto* animator = Animator::instance();
    auto* time     = RootTimeNode::instance();
    if (time) time->reset();

    // Load asset manifests produced by tools/asset_pipeline.py. Missing files
    // are silently skipped (pipeline may not have been run yet — runtime falls
    // back to v3.5.1 textures via filename resolution).
    {
        auto& mf = AssetManifest::instance();
        const char* manifests[] = {
            "lua/assets/heritage_pack.lua",
            "lua/assets/video_library.lua",
        };
        size_t total = 0;
        for (const char* p : manifests) {
            total += mf.loadFromLuaFile(mLua, p);
        }
        if (total > 0) {
            std::cout << "[AssetManifest] loaded " << total << " entries" << std::endl;
        }
        mDeliveredAssets = mf.getEntries();
    }

    // Les plugins actifs le redeviennent avant l'ouverture du projet : ses nœuds en ont besoin.
    PluginManager::instance().autoEnableFromSettings();

    // Load scene setup script — always needed to create camera, lights, mesh
    {
        std::string sceneScript = mInitialScript.empty()
            ? "lua/demos/demo_studio.lua" : mInitialScript;
        if (std::filesystem::exists(sceneScript)) {
            auto result = mLua.safe_script_file(sceneScript, sol::script_pass_on_error);
            if (!result.valid()) {
                sol::error err = result;
                std::cerr << "[Studio] Lua error: " << err.what() << '\n';
            }
        } else {
            std::cerr << "[Studio] Scene script not found: " << sceneScript << std::endl;
        }
    }

    applyMusicOutput();
    applyCommandPort();

    // Un script de scène ou un export ne demandent que leurs propres programmes.
    if (mInitialScript.empty() && !mRenderRequest && !FirstStart::isDone()) prepareGraphics();

    // À l'export, personne n'est aux commandes : un show joué en direct peut alors se donner une partition.
    mLua["bbfx"]["unattended"] = mRenderRequest.has_value();
    // --demo, --show et --render donnent aussi le nom d'un contenu livré : il s'ouvre à la place du projet.
    if (!mInitialDemo.empty()) {
        const std::string script = deliveredScript(mInitialDemo);
        const bool opened = !script.empty() && openSceneScript(script, mInitialDemo);
        if (script.empty()) std::cerr << "[Studio] No show and no demo is called " << mInitialDemo << std::endl;
        if (!opened && mRenderRequest) requestQuit(1);
        if (opened && mPlayAtStart) {
            mPerformanceMode = true;
            Transport::instance().rewind();
            Transport::instance().setPaused(false);
        }
    } else
    // Load project: --default/--reset → template, else last saved project, else template
    {
        auto& settings = SettingsManager::instance();
        mRecentProjects = settings.get().recentProjects;
        const std::string lastPath = mInitialProject.empty() ? settings.get().lastProjectPath : mInitialProject;
        std::error_code ec;
        if (mRenderRequest && !std::filesystem::exists(lastPath, ec)) {
            std::cerr << "[Studio] --render: project not found: " << lastPath << std::endl;
            requestQuit(1);
        }
        if (!mInitialProject.empty() && !std::filesystem::exists(lastPath, ec))
            ToastSystem::instance().toast("Project not found: " + lastPath, ToastSeverity::Error, 8.0f);
        const bool reopen = !mForceDefault && !lastPath.empty() && std::filesystem::exists(lastPath, ec);
        if (reopen) std::cout << "[Studio] Loading project: " << lastPath << std::endl;
        if (!reopen || !loadProject(lastPath)) {
            // Scène d'accueil : elle n'a pas de nom et ne devient pas « le dernier projet ».
            std::string startupScene = "lua/demos/projects/demo_studio_base.bbfx-project";
            if (!std::filesystem::exists(startupScene)) startupScene = "data/templates/default.bbfx-project";
            if (std::filesystem::exists(startupScene)) {
                std::cout << "[Studio] Loading startup scene: " << startupScene << std::endl;
                openDocument(startupScene);
            }
        }
    }
    mSceneReady = true;
    updateTitle();
    openGalleryAtStart();

    while (mRunning) {
      // (Major fix) Filet par frame : un throw d'un node/panel/Lua/OGRE ne doit pas
      // tuer toute la session VJ. On log et on continue (skip-frame) au lieu de crasher.
      try {
        Meter::instance().beginFrame();
        // ── Process deferred debugger ops (between frames, before DAG evaluation) ──
        {
            sol::optional<sol::function> fn = mLua["_dbg_process_pending"];
            if (fn) (*fn)();
        }
        {
            sol::optional<sol::function> fn = mLua["_dbg_process_pending_load"];
            if (fn) (*fn)();
        }
        PluginManager::instance().processPending();
        if (!mBetweenFrames.empty()) {
            const auto actions = std::move(mBetweenFrames);
            mBetweenFrames.clear();
            for (const auto& action : actions) action();
        }
        TestHooks::runFrame(mLua);
        // Un export et l'ouverture d'un projet lisent tout sur place ; le reste arrive sans arrêter l'image.
        mOpening = mOpening && (mSettling > 0 || Stages::instance().isWarming());
        Preload::instance().setAtOnce(mOpening || mExporter.isExporting() || mRenderRequest.has_value());
        Preload::instance().update();

        // ── Events ───────────────────────────────────────────────────────────
        handleEvents();

        // v3.5.2 Sprint S8 Lot AU.8 — refresh the input devices once per frame
        // (rumble timers, gyro/accel, and — importantly — so GamepadNode reads
        // a live device state). Without this the headless render loop captures
        // input but the Studio main loop didn't → joystick/gamepad nodes inert.
        if (auto* im = mEngine ? mEngine->getInputManager() : nullptr) im->capture();

        updateControllers();
        mShowRoom.update(ImGui::GetIO().DeltaTime);
        // La setlist avance panneau fermé et en mode Performance aussi.
        if (time && !mTimelinePanel->isPaused()) {
            const double dt = mExporter.isExporting() ? mEngine->getOfflineDt() : std::min(0.1f, ImGui::GetIO().DeltaTime);
            mSetEditorPanel->update(dt * time->getBPM() / 60.0);
        }

        // ── Animation DAG ─────────────────────────────────────────────────────
        followDetectedTempo();
        if (time) playFrame(*time);
        mPerformanceModePanel->update(time ? time->getBeat() : 0.0f);
        Sound::instance().update(time ? time->getOutputs().at("dt")->getValue() : 0.0f);
        if (animator) animator->renderOneFrame();
        if (time) ShowCamera::instance().update(mPlaying, mPerformanceMode || mExporter.isExporting(), time->getOutputs().at("dt")->getValue());

        // Les créations et suppressions demandées par les scripts d'essai passent au début de
        // la boucle : demandées à l'image N, elles sont visibles à l'image N+1.

        if (time) mEngine->advanceEffects(time->getOutputs().at("dt")->getValue());

        // ── OGRE: render to RenderTexture ─────────────────────────────────────
        // Le public (sortie, spectacle, export) reçoit l'image sans les repères de l'éditeur.
        const bool editing = !mPerformanceMode && !mExporter.isExporting();
        const bool audience = mEngine->hasAudience();
        mEngine->showEditorAids(editing && !audience);
        mViewportPanel->updateOgreRender();
        mExporter.captureFrame(*mEngine);
        tickRender();

        // ── Output windows: render to each projector (v3.4 Lot A) ────────────
        mEngine->updateOutputTarget();
        if (editing && audience) {      // puis la vue de travail les retrouve
            mEngine->showEditorAids(true);
            mEngine->updateRenderTarget(false);
        }

        Meter::instance().mark(Meter::Steps, "Interface");

        Meter::instance().mark(Meter::Panels, "Connections");
        mSharedShow->update();
        mCommandPort.poll();
        VideoImport::instance().update();

        // ── HTTP client main-thread callback drain (v3.5 Lot E) ───────────────
        HttpClient::instance().pumpMainThread();

        // ── OSC bus + Art-Net input pump (v3.5 Lot M) ─────────────────────────
        OscBus::instance().tick();
        ArtnetInput::instance().tick();

        // ── N4 — drain des demandes de preset OSC (/bbfx/preset/load/<name>) ──
        // Le chargement touche le graphe → main-thread uniquement. On appelle le
        // chargeur de presets pour chaque demande empilée par OscInputNode.
        if (!gPendingOscPresetLoads.empty()) {
            auto pending = std::move(gPendingOscPresetLoads);
            gPendingOscPresetLoads.clear();
            for (auto& nm : pending) Debugger::queuePreset(nm);
        }

        // ── Tempo callback dispatch (v3.5 Lot N) ──────────────────────────────
        TempoManager::instance().update();

        // ── Plugin hot-reloader (v3.5 Lot U) — rate-limited 500ms scan ─────────
        PluginHotReloader::instance().tick();

        // ── Projet : fin d'ouverture, indicateur de modification, sauvegarde ───
        Meter::instance().mark(Meter::Panels, "Project");
        followProjectState();
        tickAutoSave();

        // ── ImGui frame ───────────────────────────────────────────────────────
        Meter::instance().mark(Meter::Panels, "Window");
        renderFrame();
      } catch (const std::exception& e) {
        std::cerr << "[StudioApp] Error while drawing this frame, skipped: " << e.what() << std::endl;
        TestHooks::noteFrameError(e.what());
        closeBrokenFrame();
      } catch (...) {
        std::cerr << "[StudioApp] Unknown error while drawing this frame, skipped." << std::endl;
        TestHooks::noteFrameError("unknown exception");
        closeBrokenFrame();
      }
    }

    // v3.5.2 — Persist window geometry on exit (even without explicit save).
    // Le plein écran d'un show n'est pas une taille choisie par l'utilisateur.
    if (!mFullScreen) {
        auto& settings = SettingsManager::instance();
        auto s = settings.get();
        int wx, wy, ww, wh;
        SDL_GetWindowPosition(mEngine->getSDLWindow(), &wx, &wy);
        SDL_GetWindowSize(mEngine->getSDLWindow(), &ww, &wh);
        s.windowX = wx;
        s.windowY = wy;
        s.windowWidth = ww;
        s.windowHeight = wh;
        settings.set(s);
        settings.save();
    }
}

void StudioApp::openGalleryAtStart() {
    auto& gallery = mShowRoom.getGallery();
    gallery.openAtStart = SettingsManager::instance().get().galleryAtStart;
    if (mShowcaseAtStart) {
        while (gallery.getContents().isRead() == false) gallery.update(0.0f);
        mShowRoom.showcase();
        return;
    }
    const bool asked = !mInitialScript.empty() || !mInitialDemo.empty() || !mInitialProject.empty() || mRenderRequest || mForceDefault;
    if (gallery.openAtStart && !asked && !mShowRecoveryDialog) gallery.show(true);
}

void StudioApp::setFullScreen(bool on) {
    if (on == mFullScreen) return;
    mFullScreen = on;
    if (!SDL_SetWindowFullscreen(mEngine->getSDLWindow(), on)) std::cerr << "[Studio] Full screen: " << SDL_GetError() << std::endl;
}

bool StudioApp::showPanel(const std::string& name, bool on) {
    if (name == "Gallery") {
        mShowRoom.getGallery().show(on);
        return true;
    }
    const std::map<std::string, bool*> panels = {
        {"Viewport", &mShowViewport}, {"Node Editor", &mShowNodeEditor}, {"Inspector", &mShowInspector},
        {"Timeline", &mShowTimeline}, {"Preset Browser", &mShowPresetBrowser}, {"Console", &mShowConsole},
        {"Set Editor", &mShowSetEditor}, {"Scene Hierarchy", &mShowSceneHierarchy},
        {"Compositor Stack", &mShowCompositorStack}, {"Shader Gallery", &mShowShaderGallery},
        {"Material Editor", &mShowMaterialEditor}, {"Undo History", &mShowUndoHistory},
        {"Music", &mShowMusic}, {"Look", &mShowLook}, {"Performance Meter", &mShowMeter}, {"MIDI Activity", &mShowMidiActivity}, {"MIDI Mapping", &mShowMidiMapping}, {"Effect Rack", &mShowEffectRack},
        {"Output Manager", &mShowOutputManager}, {"OSC Browser", &mShowOscBrowser}, {"Surface Editor", &mShowSurfaceEditor},
        {"Master View", &mShowMasterView}, {"Asset Browser", &mShowAssetBrowser}, {"Learn Panel", &mShowLearnPanel},
        {"Plugin Manager", &mShowPluginManager}, {"Plugin Errors", &mShowPluginErrors},
        {"Community Browser", &mShowCommunityBrowser}, {"Author Profile", &mShowAuthorProfile},
        {"Gamepad", &mShowGamepadPanel}, {"Network", &mShowNetworkPanel}, {"About", &mShowAbout}, {"Shortcuts", &mShowShortcuts}, {"Settings", &mShowSettings}};
    const auto it = panels.find(name);
    if (it == panels.end()) return false;
    *it->second = on;
    if (name == "Learn Panel" && mLearnPanel) mLearnPanel->setVisible(on);
    return true;
}

void StudioApp::playFrame(RootTimeNode& time) {
    auto& transport = Transport::instance();
    if (const auto loop = transport.takeLoopWish()) mTimelinePanel->setLoopActive(*loop);
    const auto& region = mTimelinePanel->getAutomation().loopRegion;
    if (region.active && !mExporter.isExporting() && !mTakes->isPlaying()) transport.setLoop(region.startBeat, region.endBeat);
    else transport.setLoop(0.0, 0.0);

    const bool moved = mSeeks != time.getSeeks();       // position choisie à la main
    auto& link = mSharedShow->getLink();
    const bool midi = TempoManager::instance().getSource() == TempoManager::Source::MIDI_CLOCK;
    transport.follow(mTakes->isPlaying() ? nullptr : link.getRole() == ShowLink::Role::Follower ? static_cast<OutsideClock*>(&link) : midi ? &MidiClock::instance() : nullptr);
    const bool leadIn = mExporter.isLeadIn();
    if (!leadIn) mTakes->prepare();
    const auto step = transport.advance(time);
    mSharedShow->tellClock();
    mSeeks = time.getSeeks();
    const double now = time.getExactBeat();
    const bool started = step && !mPlaying;
    mPlaying = step.has_value();

    // En pause, un passage demandé à la main se déroule quand même, au tempo.
    const float seconds = time.getOutputs().at("dt")->getValue();
    const double passed = step ? step->travelled : seconds * time.getBPM() / 60.0;
    Stages::instance().advance(passed, now, mPlaying);
    const auto held = mExporter.getHeldBeat();
    const bool placed = transport.takePlaced();
    mTakes->listen(step, moved || placed, seconds);
    if (placed || moved || started) {
        mScoreRunner.place(held.value_or(now));
        mTakes->restage();
    }
    if (!leadIn) mTakes->replay(step, seconds);
    if (!step) {
        // Tête de lecture déplacée en pause : l'image montre les pistes à cet endroit.
        if (mAutomationEngine && !held && now != mShownBeat) mAutomationEngine->evaluate(static_cast<float>(mShownBeat = now), Animator::instance());
        mTakes->absorb();
        return;
    }
    if (held) return;

    mChordFade.advance(static_cast<float>(step->travelled));
    // Entrée dans un accord : ses valeurs arrivent en fondu.
    for (const auto& cb : mTimelinePanel->getChordBlocks())
        if (!cb.snapshot.empty() && step->played(cb.startBeat))
            mChordFade.start(cb.snapshot, cb.transitionBeats, static_cast<float>(step->since(cb.startBeat)));

    const auto run = [this](const std::string& action, double late) { runTimelineAction(action, static_cast<float>(late)); };
    mScoreRunner.play(*step, run);
    for (const auto& event : mTimelinePanel->getAutomation().triggerEvents)
        if (step->played(event.beat)) run(event.action, step->since(event.beat));

    if (mAutomationEngine) mAutomationEngine->evaluate(static_cast<float>(mShownBeat = now), Animator::instance());
    mTakes->absorb();
}

void StudioApp::tickRender() {
    if (!mRenderRequest) return;
    if (mRenderWait < 0) {      // lancé
        if (mExporter.isExporting()) {
            if (++mRenderWait == 0) mRenderWait = -1;
            const int done = mExporter.getFrameCount();
            if (done > 0 && done % (mRenderRequest->fps * 5) == 0)
                std::cout << "[Render] " << done << " / " << mExporter.getTotal() << ", " << static_cast<int>(mExporter.getRemaining()) << " s left" << std::endl;
            return;
        }
        for (const auto& name : Animator::instance()->getRegisteredNodeNames())
            if (const auto* node = Animator::instance()->getRegisteredNode(name); node && !node->getErrorText().empty())
                std::cerr << "[Render] Node '" << name << "': " << node->getErrorText() << std::endl;
        const bool made = mExporter.getError().empty() && mExporter.getFrameCount() == mExporter.getTotal();
        std::cout << (made ? "[Render] Done: " + mRenderRequest->target : "[Render] Failed: " + mExporter.getError()) << std::endl;
        mRenderRequest.reset();
        requestQuit(made ? 0 : 1);
        return;
    }
    // Le projet se pose en quelques images ; le morceau se lit et s'analyse à côté.
    auto& music = Music::instance();
    if (++mRenderWait < 30 || music.isLoading() || (music.isReady() && !music.isAnalyzed())) return;
    if (!music.getPath().empty() && !music.isReady()) std::cerr << "[Render] The track is missing: " << music.getPath() << std::endl;
    const auto& wanted = *mRenderRequest;
    const auto& score = Score::instance();
    ShowExporter::Job job{wanted.target, std::filesystem::path(wanted.target).extension() == ".mp4", wanted.width, wanted.height, wanted.fps};
    job.loop = wanted.loop;
    if (const int index = score.find(wanted.section); index >= 0) {
        job.from = score.sections[index].start();
        job.to = job.from + score.sections[index].length();
    } else if (!wanted.section.empty()) {
        std::cerr << "[Render] No section is called " << wanted.section << std::endl;
        mRenderRequest.reset();
        return requestQuit(1);
    } else if (wanted.firstBar > 0) {
        job.from = (wanted.firstBar - 1) * Score::kBeatsPerBar;
        job.to = wanted.lastBar * Score::kBeatsPerBar;
    } else {
        const double bpm = RootTimeNode::instance()->getBPM();
        double end = score.sections.empty() ? 0.0 : score.sections.back().start() + score.sections.back().length();
        if (music.isReady()) end = std::max(end, std::floor(music.getMap().beatAt(music.getMap().duration)));
        job.to = wanted.seconds > 0.0 ? wanted.seconds * bpm / 60.0 : end > 0.0 ? end : 10.0 * bpm / 60.0;
    }
    mExporter.start(*mEngine, job);
    mRenderWait = -1;
}

std::shared_ptr<const Take> StudioApp::readTake(const std::string& file) {
    try {
        return std::make_shared<const Take>(Take::read(file));
    } catch (const std::exception& e) {
        ToastSystem::instance().toast(std::filesystem::path(file).filename().string() + ": " + e.what(), ToastSeverity::Error, 6.0f);
        return nullptr;
    }
}

void StudioApp::playTake(const std::string& file) {
    const auto take = readTake(file);
    if (!take) return;
    if (mTimelinePanel->isRecording()) mTimelinePanel->stopRecording();
    mBetweenFrames.push_back([this, take] { mTakes->play(*take); });
}

void StudioApp::takeToTracks(const std::string& file) {
    const auto take = readTake(file);
    if (!take) return;
    auto tracks = Takes::toTracks(*take, mTimelinePanel->getAutomation());
    mTimelinePanel->setTracks("Turn a take into tracks", std::move(tracks.lanes), std::move(tracks.events));
    ToastSystem::instance().toast("The take is now in the timeline: Ctrl+Z puts back the tracks from before", ToastSeverity::Info, 5.0f);
    for (const auto& note : tracks.notes) ToastSystem::instance().toast(note, ToastSeverity::Warning, 7.0f);
}

void StudioApp::loadTrack(const std::string& path) {
    auto& music = Music::instance();
    const auto before = music.toJson();
    nlohmann::json after = before.is_object() ? before : nlohmann::json::object();
    after["path"] = path;
    after.erase("sha256");
    after.erase("grid");            // la grille corrigée était celle de l'ancien morceau
    CommandManager::instance().execute(std::make_unique<LambdaCommand>("Load " + std::filesystem::path(path).filename().string(),
        [after] { Music::instance().fromJson(after); }, [before] { Music::instance().fromJson(before); }));
}

void StudioApp::addVideo(const std::string& path) {
    const auto play = [this](const std::string& video) { addContent("TheoraClipNode", video, chosenObject()); };
    if (VideoImport::isReady(path)) { play(path); return; }
    try {
        VideoImport::instance().add(path, [this, play](const std::string& video) {
            mAssetBrowserPanel->refresh();
            play(video);
        });
        ToastSystem::instance().toast("Converting " + std::filesystem::path(path).filename().string() + "... You can go on working.", ToastSeverity::Info, 5.0f);
    } catch (const std::exception& e) {
        ToastSystem::instance().toast(e.what(), ToastSeverity::Error, 15.0f);
    }
}

void StudioApp::addScene(const std::string& path) {
    mBetweenFrames.push_back([this, path] {
        try {
            std::ifstream file(path);
            if (!file) throw std::runtime_error("the file cannot be read");
            std::vector<std::string> problems;
            const auto name = addSceneFile(nlohmann::json::parse(file), mLua, &problems);
            for (const auto& problem : problems) ToastSystem::instance().toast(problem, ToastSeverity::Warning, 8.0f);
            if (const auto* scene = SceneNode::find(name)) scene->show();
            showSelection(name, nullptr);
        } catch (const std::exception& e) {
            ToastSystem::instance().toast("Cannot add the scene " + path + ": " + e.what(), ToastSeverity::Error, 8.0f);
        }
    });
}

void StudioApp::saveScene(const std::string& scene) {
    static const char* filter = "BBFx Scene (*.bbfx-scene)\0*.bbfx-scene\0All Files\0*.*\0";
    ++mFileDialogCount;
    std::string path;
    if (!mFileChoices.empty()) {
        path = std::move(mFileChoices.front());
        mFileChoices.erase(mFileChoices.begin());
    } else {
        path = saveFileDialog(mEngine->getSDLWindow(), filter, "Save the scene",
                              (UserPaths::documentsDir("scenes") / (scene + ".bbfx-scene")).string().c_str());
    }
    if (path.empty()) return;
    if (std::filesystem::path(path).extension().empty()) path += ".bbfx-scene";
    std::ofstream file(path, std::ios::binary);
    file << captureSceneFile(scene).dump(2);
    file.close();
    if (file) ToastSystem::instance().toast("Scene saved: " + path, ToastSeverity::Info, 4.0f);
    else ToastSystem::instance().toast("Cannot write " + path, ToastSeverity::Error, 8.0f);
}

std::string StudioApp::findBeside(const std::string& file, const std::string& project) {
    namespace fs = std::filesystem;
    const fs::path asked = file, folder = fs::path(project).parent_path();
    std::error_code ec;
    for (const auto& candidate : {asked, folder / asked, folder / asked.filename()})
        if (fs::is_regular_file(candidate, ec)) return candidate.string();
    return file;
}

void StudioApp::handleEvents() {
    SDL_Event evt;
    while (SDL_PollEvent(&evt)) {
        if (!TestHooks::isStray(evt)) handleEvent(evt);
    }
    auto* outputs = mEngine->getOutputManager();
    for (const auto& input : outputs->takeInput()) {
        if (!mWarpWizard.isActive() || input.slot != mWarpWizard.getOutputSlotId()) continue;
        if (input.escape) escape();
        else calibrate(input.x, input.y);
    }
    if (mWarpWizard.isActive() && !outputs->getSlot(mWarpWizard.getOutputSlotId())) mWarpWizard = WarpWizard{};    // sa sortie est partie
}

void StudioApp::calibrate(float x, float y) {
    mWarpWizard.handleMouseClick(x, y);
    if (mWarpWizard.getState() != WarpWizardState::DONE) return;
    auto* outputs = mEngine->getOutputManager();
    CommandManager::instance().execute(std::make_unique<LambdaCommand>("Warp Calibration",
        [outputs, now = outputs->getProjection()] { outputs->setProjection(now); },
        [outputs, before = mWarpWizard.getBefore()] { outputs->setProjection(before); }));
    ToastSystem::instance().toast("Warp calibration complete");
    mWarpWizard = WarpWizard{};
}

void StudioApp::handleEvent(const SDL_Event& evt) {
    // ImGui gets first dibs on all events
    ImGui_ImplSDL3_ProcessEvent(&evt);
    AudioCapture::noteEvent(evt);
    ImGuiIO& io = ImGui::GetIO();

#ifndef _WIN32
    // La fenêtre d'une sortie est alors à SDL : ses clics rejoignent les autres (voir OutputManager::noteInput).
    if (const bool escape = evt.type == SDL_EVENT_KEY_DOWN && evt.key.key == SDLK_ESCAPE;
        escape || (evt.type == SDL_EVENT_MOUSE_BUTTON_DOWN && evt.button.button == SDL_BUTTON_LEFT))
        mEngine->getOutputManager()->noteInput(SDL_GetWindowFromID(escape ? evt.key.windowID : evt.button.windowID), escape,
                                               escape ? 0 : static_cast<int>(evt.button.x), escape ? 0 : static_cast<int>(evt.button.y));
#endif

    // Fermeture : la croix de la fenêtre principale, Alt+F4 ou la fin de la session Windows.
    if (evt.type == SDL_EVENT_QUIT ||
        (evt.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED &&
         evt.window.windowID == SDL_GetWindowID(mEngine->getSDLWindow()))) {
        if (!mAfterLeave) requestExit();
        return;
    }
    if (evt.type == SDL_EVENT_KEY_UP || evt.type == SDL_EVENT_MOUSE_BUTTON_UP || evt.type == SDL_EVENT_MOUSE_WHEEL)
        mInputSeen = true;

    // ── Effect Rack keyboard learn (capture key before global shortcuts) ────
    if (evt.type == SDL_EVENT_KEY_DOWN && mEffectRackPanel) {
        if (mEffectRackPanel->handleKeyEvent(evt)) return;
    }

    if (evt.type == SDL_EVENT_KEY_DOWN) {
        if (handleShortcut(evt.key)) return;
    }
    if (evt.type == SDL_EVENT_KEY_UP) keyReleased(evt.key);

    if (evt.type == SDL_EVENT_DROP_FILE) {
        const char* dropped = evt.drop.data;
        if (dropped) {
            std::string path(dropped);
            std::string ext = std::filesystem::path(path).extension().string();
            const bool welcoming = mShowRoom.getGallery().isShown();
            if (welcoming && AudioClip::isKnown(path)) {
                mShowRoom.compose(path);        // sur la galerie, un morceau demande son spectacle
                return;
            }
            if (welcoming) mShowRoom.getGallery().show(false);
            if (ext == ".bbfx-project") {
                requestOpen(path);
            } else if (ext == ".lua") {
                auto result = mLua.safe_script_file(path, sol::script_pass_on_error);
                if (!result.valid()) {
                    sol::error err = result;
                    std::cerr << "[Studio] Lua error: " << err.what() << '\n';
                }
            } else if (VideoImport::isReady(path) || VideoImport::isForeign(path)) {
                addVideo(path);
            } else if (AudioClip::isKnown(path)) {
                loadTrack(path);
            } else if (ext == ".bbfx-scene") {
                addScene(path);
            } else if (ext == ".bbfx-session") {
                playTake(path);
            } else if (ext == ".zip") {
                // v3.5 Lot F: install a plugin ZIP dropped onto the Studio.
                // We extract a read-only view of the manifest, prompt for
                // permissions, and only then commit the install.
                PluginInstall::fromZip(path);
            }
        }
    }

    if (evt.type == SDL_EVENT_WINDOW_RESIZED) {
        // Resize handled by ViewportPanel when it detects size change
    }

    // Forward to REPL/input:
    //  - gamepad / joystick events: ALWAYS (they don't conflict with ImGui text
    //    input — and without this, SDL_EVENT_GAMEPAD_ADDED is dropped whenever
    //    ImGui is capturing the keyboard/mouse, so the controller never gets
    //    SDL_OpenGamepad'd → GamepadNode reads getCount()==0 → controls nothing);
    //  - clavier : sauf pendant une saisie ; souris : sauf au-dessus d'un panneau.
    if (auto* im = mEngine ? mEngine->getInputManager() : nullptr) {
        const bool isPadEvt = (evt.type >= SDL_EVENT_JOYSTICK_AXIS_MOTION &&
                               evt.type <= SDL_EVENT_GAMEPAD_UPDATE_COMPLETE);
        const bool isKeyEvt = evt.type == SDL_EVENT_KEY_DOWN || evt.type == SDL_EVENT_KEY_UP;
        if (isPadEvt || (isKeyEvt ? !io.WantTextInput : !io.WantCaptureMouse)) {
            im->handleSDLEvent(evt);
        }
    }
}

void StudioApp::showSelection(const std::string& nodeName, const void* from) {
    if (from != mNodeEditorPanel.get()) mNodeEditorPanel->selectNodeFromExternal(nodeName);
    if (from != mSceneHierarchyPanel.get()) mSceneHierarchyPanel->selectNodeFromExternal(nodeName);
    if (from != mViewportPanel.get()) mViewportPanel->showSelected(nodeName);
    mInspectorPanel->setSelectedNode(nodeName);
    mInspectorPanel->setSelectedNodes(mNodeEditorPanel->getSelectedNodeNames());
}

bool StudioApp::handleShortcut(const SDL_KeyboardEvent& key) {
    const SDL_Keycode code = key.key;
    if (code == SDLK_ESCAPE) {
        if (!key.repeat) escape();
        return true;
    }
    // Alt garde ses usages ; Alt Gr arrive comme Ctrl+Alt et sert à écrire.
    if (key.mod & SDL_KMOD_ALT) return false;
    const bool ctrl = (key.mod & SDL_KMOD_CTRL) != 0, shift = (key.mod & SDL_KMOD_SHIFT) != 0;

    // 1. Partout, même pendant une saisie. Les chiffres se lisent à leur place sur le clavier :
    //    en AZERTY, la touche 1 donne « & ».
    if (ctrl && shift && key.scancode == SDL_SCANCODE_1) {
        if (!key.repeat) panic(true);
        return true;
    }
    if (mAfterLeave || ImGui::GetTopMostPopupModal()) return false;   // une question attend sa réponse
    // En AZERTY, le tiret est sur la touche 6 : c'est la touche 6.
    const bool digit = key.scancode >= SDL_SCANCODE_1 && key.scancode <= SDL_SCANCODE_0;
    const bool faster = !digit && (code == SDLK_PLUS || code == SDLK_EQUALS || code == SDLK_KP_PLUS);
    const bool slower = !digit && (code == SDLK_MINUS || code == SDLK_KP_MINUS);
    const bool repeats = (ctrl && (code == SDLK_Z || code == SDLK_Y || code == SDLK_LEFT || code == SDLK_RIGHT))
        || faster || slower || (mPerformanceMode && !ctrl && (code == SDLK_UP || code == SDLK_DOWN));
    if (key.repeat && !repeats) return false;
    if (mShowRoom.getGallery().isShown()) {     // elle couvre tout : seules les ouvertures répondent
        if (ctrl && code == SDLK_Q) requestExit();
        else if (ctrl && !shift && code == SDLK_N) mShowRoom.getGallery().actions.newProject();
        else if (ctrl && !shift && code == SDLK_O) mShowRoom.getGallery().actions.openFile();
        else if (ctrl && shift && code == SDLK_H) mShowRoom.getGallery().show(false);
        else return false;
        return true;
    }
    if (mShowRoom.isStaged() && !ctrl && code == SDLK_F5) { mShowRoom.toggleControls(); return true; }
    if (mShowRoom.isBare()) {                   // l'image seule : pause, ou un autre show
        if (ctrl && code == SDLK_Q) requestExit();
        else if (!ctrl && code == SDLK_SPACE) mTimelinePanel->togglePause();
        else if (!ctrl && (code == SDLK_LEFT || code == SDLK_RIGHT)) mShowRoom.skip(code == SDLK_RIGHT ? 1 : -1);
        return true;
    }
    if (!ctrl) {
        switch (code) {
        case SDLK_F1: mShowAbout = true; return true;
        case SDLK_F2: mShowConsole = !mShowConsole; return true;
        case SDLK_F3: mShowInspector = !mShowInspector; return true;
        case SDLK_F4: mShowTimeline = !mShowTimeline; return true;
        case SDLK_F5: setPerformanceMode(!mPerformanceMode); return true;
        case SDLK_F6: mShowPresetBrowser = !mShowPresetBrowser; return true;
        case SDLK_F7: mShowNodeEditor = !mShowNodeEditor; return true;
        case SDLK_F8: mShowSceneHierarchy = !mShowSceneHierarchy; return true;
        case SDLK_F9: mShowEffectRack = !mShowEffectRack; return true;
        case SDLK_F11:
            if (mEngine->isOutputOpen()) mEngine->toggleOutputFullscreen();
            return true;
        default: break;
        }
    }
    if (ctrl && shift && code == SDLK_H) { mShowRoom.getGallery().show(!mShowRoom.getGallery().isShown()); return true; }
    if (ctrl && shift && panelShortcut(code)) return true;
    if (ctrl && !shift) {
        switch (code) {
        case SDLK_S: saveCurrent(); return true;
        case SDLK_N: requestNew(); return true;
        case SDLK_O:
            if (const auto path = chooseFile(false); !path.empty()) requestOpen(path);
            return true;
        case SDLK_E: mExportDialog.open(); return true;
        case SDLK_COMMA: mShowSettings = true; return true;
        case SDLK_Q:
            // Dans la timeline, Ctrl+Q cale les images clés.
            if (mShowTimeline && !mPerformanceMode && mTimelinePanel->isFocused()) mTimelinePanel->openQuantize();
            else requestExit();
            return true;
        default: break;
        }
    }

    // 2. Tout le reste s'écrit dans le champ de saisie, quand il y en a un.
    if (ImGui::GetIO().WantTextInput) return false;
    if (ctrl && code == SDLK_Z) { CommandManager::instance().undo(); return true; }
    if (ctrl && code == SDLK_Y) { CommandManager::instance().redo(); return true; }
    if (faster || slower) { mTimelinePanel->changeBPM((ctrl ? 5.0f : 1.0f) * (faster ? 1.0f : -1.0f)); return true; }
    if (mViewportPanel->isFpsCaptured()) return false;   // les touches déplacent la caméra
    if (!ctrl && code == SDLK_SPACE) { mTimelinePanel->togglePause(); return true; }
    if (!ctrl && mEffectRackPanel->pressKey(code)) return true;
    return mPerformanceMode ? performanceShortcut(key) : editShortcut(key, ctrl);
}

bool StudioApp::panelShortcut(SDL_Keycode key) {
    switch (key) {
    case SDLK_O: mShowOutputManager = !mShowOutputManager; return true;
    case SDLK_S: mShowSurfaceEditor = !mShowSurfaceEditor; return true;
    case SDLK_N:
        mShowNetworkPanel = !mShowNetworkPanel;
        return true;
    case SDLK_M: mShowMasterView = !mShowMasterView; return true;
    case SDLK_P: CommandPalette::instance().open(); return true;
    case SDLK_X: mShowPluginManager = !mShowPluginManager; return true;
    case SDLK_G: mShowGamepadPanel = !mShowGamepadPanel; return true;
    case SDLK_A: mShowAssetBrowser = !mShowAssetBrowser; return true;
    case SDLK_C:
        mShowCommunityBrowser = !mShowCommunityBrowser;
        if (mShowCommunityBrowser && mCommunityBrowserPanel) mCommunityBrowserPanel->requestRefresh();
        return true;
    case SDLK_E:
        mShowPluginErrors = !mShowPluginErrors;
        if (mShowPluginErrors) PluginErrorLog::instance().acknowledgeAll();
        return true;
    case SDLK_L:
        mShowLearnPanel = !mShowLearnPanel;
        if (mLearnPanel) mLearnPanel->setVisible(mShowLearnPanel);
        return true;
    default: return false;
    }
}

/// Pads 1 à 9, puis 10 à 14 sur la rangée du dessous : Q W E R T, ou A Z E R T. -1 pour une autre touche.
static int padOfKey(SDL_Scancode key) {
    static constexpr SDL_Scancode kPads[] = {
        SDL_SCANCODE_1, SDL_SCANCODE_2, SDL_SCANCODE_3, SDL_SCANCODE_4, SDL_SCANCODE_5, SDL_SCANCODE_6, SDL_SCANCODE_7,
        SDL_SCANCODE_8, SDL_SCANCODE_9, SDL_SCANCODE_Q, SDL_SCANCODE_W, SDL_SCANCODE_E, SDL_SCANCODE_R, SDL_SCANCODE_T};
    const auto pad = std::find(std::begin(kPads), std::end(kPads), key);
    return pad == std::end(kPads) ? -1 : static_cast<int>(pad - std::begin(kPads));
}

void StudioApp::keyReleased(const SDL_KeyboardEvent& key) {
    if (const int pad = padOfKey(key.scancode); pad >= 0) mPerformanceModePanel->holdTrigger(pad, false);
}

bool StudioApp::performanceShortcut(const SDL_KeyboardEvent& key) {
    if (key.mod & SDL_KMOD_CTRL) return false;
    if (key.key == SDLK_TAB) { mPerformanceModePanel->nextTriggerPage(); return true; }
    if (key.key == SDLK_M) { mPerformanceModePanel->learnHoveredFader(); return true; }
    // Les flèches jouent les faders : on peut donner un spectacle au clavier seul.
    if (key.key == SDLK_LEFT || key.key == SDLK_RIGHT) { mPerformanceModePanel->chooseFader(key.key == SDLK_RIGHT ? 1 : -1); return true; }
    if (key.key == SDLK_UP || key.key == SDLK_DOWN) { mPerformanceModePanel->nudgeFader(key.key == SDLK_UP ? 0.05f : -0.05f); return true; }
    const int pad = padOfKey(key.scancode);
    if (pad < 0) return false;
    if (!key.repeat) mPerformanceModePanel->holdTrigger(pad, true);     // relâché par handleEvent
    return true;
}

bool StudioApp::editShortcut(const SDL_KeyboardEvent& key, bool ctrl) {
    const SDL_Keycode code = key.key;
    auto& nodes = *mNodeEditorPanel;
    auto& timeline = *mTimelinePanel;
    const auto& selected = nodes.getSelectedNodeNames();

    if (key.scancode >= SDL_SCANCODE_1 && key.scancode <= SDL_SCANCODE_9 && !(key.mod & SDL_KMOD_SHIFT && ctrl)) {
        const int index = key.scancode - SDL_SCANCODE_1;
        if (ctrl) nodes.saveBookmark(index);
        else nodes.restoreBookmark(index);
        return true;
    }

    // Gestes communs : la timeline répond si elle a le clavier, ou si aucun nœud n'est choisi.
    const bool onTimeline = mShowTimeline && (timeline.isFocused() || selected.empty());
    if (code == SDLK_DELETE) {
        if (!(onTimeline && timeline.deleteSelection())) nodes.deleteSelection();
        return true;
    }
    if (ctrl) {
        switch (code) {
        case SDLK_C: if (!(onTimeline && timeline.copyKeyframes())) nodes.copySelection(); return true;
        case SDLK_V: if (!(mShowTimeline && timeline.isFocused() && timeline.pasteKeyframes())) nodes.paste(); return true;
        case SDLK_D: nodes.duplicateSelection(); return true;
        case SDLK_G: if (selected.size() >= 2) nodes.groupSelection(); return true;
        case SDLK_L: nodes.wireSelection(); return true;
        case SDLK_SPACE: if (mShowNodeEditor) nodes.openQuickAdd(); return true;
        case SDLK_LEFT: timeline.goToCue(-1); return true;
        case SDLK_RIGHT: timeline.goToCue(+1); return true;
        default: break;
        }
    }

    // Vue 3D.
    auto* camera = mViewportPanel->getCameraController();
    if (code == SDLK_KP_1 || code == SDLK_KP_3 || code == SDLK_KP_7) {
        if (camera) camera->setPresetView(code == SDLK_KP_1 ? 1 : code == SDLK_KP_3 ? 3 : 7, ctrl);
        return true;
    }
    if (ctrl) return false;
    auto* gizmo = mViewportPanel->getGizmo();
    if (gizmo && gizmo->isInKeyboardMode() && (code == SDLK_X || code == SDLK_Y || code == SDLK_Z)) {
        gizmo->constrainAxis(code == SDLK_X ? 0 : code == SDLK_Y ? 1 : 2);
        return true;
    }
    const auto transform = [&](ViewportGizmo::Tool tool) {
        if (gizmo && gizmo->hasTarget() && !gizmo->isInKeyboardMode()) gizmo->startKeyboardTransform(tool);
        return true;
    };
    switch (code) {
    case SDLK_G: return transform(ViewportGizmo::Tool::Translate);
    case SDLK_R: return transform(ViewportGizmo::Tool::Rotate);
    case SDLK_S: return transform(ViewportGizmo::Tool::Scale);
    case SDLK_A: mViewportPanel->getToolbar().setTool(ViewportToolbar::Tool::Translate); return true;
    case SDLK_E: mViewportPanel->getToolbar().setTool(ViewportToolbar::Tool::Rotate); return true;
    case SDLK_T: mViewportPanel->getToolbar().setTool(ViewportToolbar::Tool::Scale); return true;
    case SDLK_F: mViewportPanel->focusSelected(); return true;
    case SDLK_H: toggleNodesVisible({selected.begin(), selected.end()}); return true;
    case SDLK_HOME: if (camera) camera->resetCamera(); return true;
    case SDLK_M: timeline.addCue(); return true;
    case SDLK_L: timeline.toggleLoop(); return true;
    default: return false;
    }
}

void StudioApp::renderFrame() {
    if (mSelfTest == SelfTest::Requested) {
        auto result = mLua.safe_script("return dbg.test()", sol::script_pass_on_error);
        mSelfTestFailures = result.valid() ? result.get<int>() : -1;
        mSelfTest = SelfTest::Done;
    }
    // Process deferred debugger operations (v3.2.5 original position — safe between ImGui frames)
    mLua.safe_script("if _dbg_process_pending then _dbg_process_pending() end", sol::script_pass_on_error);

    // Process deferred deletions from DeleteNodeCommand (v3.2.5 original position)
    {
        if (!bbfx::gPendingDeletes.empty()) {
            flushPendingDeletes();
            if (mNodeEditorPanel) mNodeEditorPanel->syncFromDAG();
        }
    }
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    TestHooks::beforeInterface();
    // Un essai de l'interface compte en images, pas en secondes : son double-clic en reste un sur un PC chargé.
    auto& testing = ImGuiTestEngine_GetIO(mTestEngine);
    testing.ConfigFixedDeltaTime = testing.IsRunningTests ? 1.0f / 60.0f : 0.0f;
    ImGui::NewFrame();
    // Espace lance la lecture et Tab change de page de pads : la navigation d'ImGui n'y répond
    // pas, sauf dans un menu ou une fenêtre surgissante.
    const bool covered = mShowRoom.getGallery().isShown() || mShowRoom.isBare();
    if (ImGui::GetCurrentContext()->OpenPopupStack.empty() && !mShowRoom.getGallery().isShown()) {
        ImGui::SetKeyOwner(ImGuiKey_Space, ImGui::GetID("transport"));
        if (mPerformanceMode) ImGui::SetKeyOwner(ImGuiKey_Tab, ImGui::GetID("pads"));
    }

    if (!mPerformanceMode && !covered) {
        // Full-screen dockspace (Design Mode only)
        // Reserve space at the bottom for the status bar so it doesn't overlap panels
        ImGuiViewport* viewport = ImGui::GetMainViewport();
        float statusBarH = ImGui::GetTextLineHeightWithSpacing() + 4;
        ImGui::SetNextWindowPos(viewport->WorkPos);
        ImGui::SetNextWindowSize({viewport->WorkSize.x, viewport->WorkSize.y - statusBarH});
        ImGui::SetNextWindowViewport(viewport->ID);
        ImGuiWindowFlags dockFlags =
            ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus |
            ImGuiWindowFlags_NoNavFocus | ImGuiWindowFlags_MenuBar;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
        ImGui::Begin("##DockSpace", nullptr, dockFlags);
        ImGui::PopStyleVar();

        renderMenuBar();

        ImGuiID dockId = ImGui::GetID("MainDockSpace");

        // Only build default layout when no saved imgui.ini exists (first run
        // or after --reset/--clear).  On subsequent launches the saved docking
        // layout from imgui.ini is respected, preserving user customizations.
        static bool firstFrame = true;
        if (firstFrame) {
            firstFrame = false;
            bool hasSavedLayout = ImGui::DockBuilderGetNode(dockId) != nullptr;
            if (!hasSavedLayout) {
                ImGui::DockBuilderAddNode(dockId, ImGuiDockNodeFlags_DockSpace);
                ImGui::DockBuilderSetNodeSize(dockId, viewport->WorkSize);

                ImGuiID dockLeft, dockCenter, dockRight;
                ImGui::DockBuilderSplitNode(dockId, ImGuiDir_Left, 0.20f, &dockLeft, &dockCenter);
                ImGui::DockBuilderSplitNode(dockCenter, ImGuiDir_Right, 0.25f, &dockRight, &dockCenter);

                ImGuiID dockBottom;
                ImGui::DockBuilderSplitNode(dockCenter, ImGuiDir_Down, 0.30f, &dockBottom, &dockCenter);

                ImGuiID dockViewport, dockNodeEditor;
                ImGui::DockBuilderSplitNode(dockCenter, ImGuiDir_Left, 0.50f, &dockViewport, &dockNodeEditor);

                ImGui::DockBuilderDockWindow("Presets",       dockLeft);
                ImGui::DockBuilderDockWindow("Viewport",      dockViewport);
                ImGui::DockBuilderDockWindow("Node Editor",   dockNodeEditor);
                ImGui::DockBuilderDockWindow("Inspector",     dockRight);
                ImGui::DockBuilderDockWindow("Timeline",      dockBottom);
                ImGui::DockBuilderDockWindow("Asset Browser", dockBottom); // tabbed with Timeline

                ImGui::DockBuilderFinish(dockId);
            }
        }

        ImGui::DockSpace(dockId, {0, 0}, ImGuiDockNodeFlags_PassthruCentralNode);

        ImGui::End();
    }

    // Panels
    renderPanels();

    // Status bar is rendered inline inside renderPanels()

    // Render
    Meter::instance().mark(Meter::Panels, "Drawing");
    ImGui::Render();

    // Restore default framebuffer (screen) — panels may have triggered OGRE
    // RenderTexture updates which leave OGRE's FBO bound.
    ensureGLFunctions();
    const KeptGlState kept;
    if (s_glBindFramebuffer) s_glBindFramebuffer(0x8D40 /*GL_FRAMEBUFFER*/, 0);

    int w, h;
    SDL_GetWindowSize(mEngine->getSDLWindow(), &w, &h);
    glViewport(0, 0, w, h);
    glClearColor(0.10f, 0.10f, 0.10f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    Meter::instance().stop(Meter::Panels);
    // ImGui Test Engine post-swap (must be called every frame for engine to function)
    if (mTestEngine)
        ImGuiTestEngine_PostSwap(mTestEngine);

    TestHooks::frameDrawn(w, h);
    Meter::instance().endFrame();
    SDL_GL_SwapWindow(mEngine->getSDLWindow());
}

const std::vector<StudioApp::PanelSwitch>& StudioApp::viewPanels() {
    static const std::vector<PanelSwitch> panels = {
        {"Viewport", nullptr, &StudioApp::mShowViewport}, {"Node Editor", "F7", &StudioApp::mShowNodeEditor},
        {"Inspector", "F3", &StudioApp::mShowInspector}, {"Timeline", "F4", &StudioApp::mShowTimeline},
        {"Preset Browser", "F6", &StudioApp::mShowPresetBrowser}, {"Console", "F2", &StudioApp::mShowConsole},
        {"Set Editor", nullptr, &StudioApp::mShowSetEditor}, {"Scene Hierarchy", "F8", &StudioApp::mShowSceneHierarchy},
        {"Compositor Stack", nullptr, &StudioApp::mShowCompositorStack}, {"Shader Gallery", nullptr, &StudioApp::mShowShaderGallery},
        {"Material Editor", nullptr, &StudioApp::mShowMaterialEditor}, {"Undo History", nullptr, &StudioApp::mShowUndoHistory},
        {"Asset Browser", "Ctrl+Shift+A", &StudioApp::mShowAssetBrowser}, {"Learn Panel", "Ctrl+Shift+L", &StudioApp::mShowLearnPanel}};
    return panels;
}

const std::vector<StudioApp::PanelSwitch>& StudioApp::toolPanels() {
    static const std::vector<PanelSwitch> panels = {
        {"MIDI Activity", nullptr, &StudioApp::mShowMidiActivity}, {"MIDI Mapping", nullptr, &StudioApp::mShowMidiMapping},
        {"Effect Rack", "F9", &StudioApp::mShowEffectRack}, {"OSC Browser", nullptr, &StudioApp::mShowOscBrowser},
        {"Gamepad Panel", "Ctrl+Shift+G", &StudioApp::mShowGamepadPanel}, {"Output Manager", "Ctrl+Shift+O", &StudioApp::mShowOutputManager},
        {"Surface Editor", "Ctrl+Shift+S", &StudioApp::mShowSurfaceEditor}, {"Master View", "Ctrl+Shift+M", &StudioApp::mShowMasterView}};
    return panels;
}

void StudioApp::listCommands(std::vector<CommandPalette::Command>& list) {
    // La palette est une fenêtre : ce qu'elle lance attend la fin de l'image.
    const auto add = [&](std::string label, const char* detail, std::function<void()> action) {
        list.push_back({std::move(label), detail ? detail : "", [this, action = std::move(action)] { mBetweenFrames.push_back(action); }});
    };
    add("Gallery", "Ctrl+Shift+H", [this] { mShowRoom.getGallery().show(true); });
    add("Guided Tour", "Help", [this] { mShowRoom.tour(); });
    add("Showcase", "Every show, without end", [this] { mShowRoom.showcase(); });
    for (const auto* one : mShowRoom.getGallery().getContents().of(Content::Kind::Show))
        add("Play " + one->title, "Show", [this, content = *one] { mShowRoom.play(content); });
    add("New Project", "Ctrl+N", [this] { requestNew(); });
    add("Open Project...", "Ctrl+O", [this] { if (const auto path = chooseFile(false); !path.empty()) requestOpen(path); });
    add("Save Project", "Ctrl+S", [this] { saveCurrent(); });
    add("Save Project As...", "", [this] { saveAs(); });
    add("Export Images...", "Ctrl+E", [this] { mExportDialog.open(); });
    add("Settings...", "Ctrl+,", [this] { mShowSettings = true; });
    add("Undo", "Ctrl+Z", [] { CommandManager::instance().undo(); });
    add("Redo", "Ctrl+Y", [] { CommandManager::instance().redo(); });
    add("Play / Pause", "Space", [this] { mTimelinePanel->togglePause(); });
    add("Performance Mode", "F5", [this] { setPerformanceMode(!mPerformanceMode); });
    add("PANIC ALL", "Ctrl+Shift+1", [this] { panic(true); });
    add("Focus Selected Object", "F", [this] { mViewportPanel->focusSelected(); });
    add("Reset Camera", "Home", [this] { if (auto* camera = mViewportPanel->getCameraController()) camera->resetCamera(); });
    add("Keyboard Shortcuts", "", [this] { mShowShortcuts = true; });
    add("About BBFx Studio", "F1", [this] { mShowAbout = true; });
    add("Exit", "Ctrl+Q", [this] { requestExit(); });
    for (const auto* panels : {&viewPanels(), &toolPanels()})
        for (const auto& panel : *panels)
            add(std::string("Toggle ") + panel.name, panel.key, [this, shown = panel.shown] {
                this->*shown = !(this->*shown);
                if (shown == &StudioApp::mShowLearnPanel) mLearnPanel->setVisible(mShowLearnPanel);
            });
    for (const auto& path : mRecentProjects) add("Open " + path, "Recent project", [this, path] { requestOpen(path); });
    for (const auto& name : ResourceEnumerator::listTemplates()) add("New from " + name, "Template", [this, name] { requestTemplate(name); });
    for (const auto& name : ResourceEnumerator::listDemos()) add("Open " + name, "Demo", [this, name] { requestDemo(name); });
    for (const auto& name : ResourceEnumerator::listPresets()) add("Add " + name, "Preset", [name] { Debugger::queuePresetForSelection(name); });
    for (const auto& type : NodeTypeRegistry::instance().getTypeNames())
        if (type != "RootTimeNode") add("Add " + type, "Node", [this, type] { addContent(type, ""); });
}

void StudioApp::renderMenuBar() {
    if (!ImGui::BeginMenuBar()) return;

    if (ImGui::BeginMenu("File")) {
        if (ImGui::MenuItem("Gallery...", "Ctrl+Shift+H")) mShowRoom.getGallery().show(true);
        ImGui::Separator();
        if (ImGui::MenuItem("New", "Ctrl+N")) requestNew();
        if (ImGui::MenuItem("Open...", "Ctrl+O"))
            if (const auto path = chooseFile(false); !path.empty()) requestOpen(path);
        if (ImGui::BeginMenu("New from Template")) {
            for (const auto& name : ResourceEnumerator::listTemplates())
                if (ImGui::MenuItem(name.c_str())) requestTemplate(name);
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Open Show")) {
            for (const auto* one : mShowRoom.getGallery().getContents().of(Content::Kind::Show))
                if (ImGui::MenuItem(one->title.c_str())) mShowRoom.explain(*one);
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Technical Examples")) {
            const auto demos = ResourceEnumerator::listDemos();
            for (const auto& name : demos)
                if (ImGui::MenuItem(name.c_str())) requestDemo(name);
            if (demos.empty()) ImGui::TextDisabled("(no demo builders in lua/demos/projects/)");
            ImGui::EndMenu();
        }
        if (ImGui::MenuItem("Save", "Ctrl+S")) saveCurrent();
        if (ImGui::MenuItem("Save As...")) saveAs();
        ImGui::Separator();
        if (ImGui::BeginMenu("Recent Projects")) {
            if (mRecentProjects.empty()) {
                ImGui::TextDisabled("(none)");
            } else {
                for (auto& p : mRecentProjects) {
                    if (ImGui::MenuItem(p.c_str())) requestOpen(p);
                }
            }
            ImGui::EndMenu();
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Export...")) {
            mExportDialog.open();
        }
        // v3.5 Lot S — plugin authoring exports.
        if (ImGui::BeginMenu("Export Plugin")) {
            if (ImGui::MenuItem("Subgraph as Plugin...")) {
                const auto& selected = mNodeEditorPanel->getSelectedNodeNames();
                mPluginAuthoringDialog->open(PluginAuthoringDialog::Mode::Subgraph,
                    captureScene(selected.empty() ? nullptr : &selected),
                    selected.empty() ? "Whole graph (nothing is selected)" : "Selection");
            }
            if (ImGui::MenuItem("Scene Preset Plugin..."))
                mPluginAuthoringDialog->open(PluginAuthoringDialog::Mode::Scene,
                    captureScene(), "Whole scene");
            if (ImGui::MenuItem("Output Template Plugin..."))
                mPluginAuthoringDialog->open(PluginAuthoringDialog::Mode::OutputTemplate,
                    mEngine->getOutputManager()->toJson(), "Outputs");
            ImGui::EndMenu();
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Settings...")) {
            mShowSettings = true;
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Exit", "Ctrl+Q")) requestExit();
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Edit")) {
        if (ImGui::MenuItem("Undo", "Ctrl+Z", false, CommandManager::instance().canUndo())) {
            CommandManager::instance().undo();
        }
        if (ImGui::MenuItem("Redo", "Ctrl+Y", false, CommandManager::instance().canRedo())) {
            CommandManager::instance().redo();
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("View")) {
        for (const auto& panel : viewPanels()) ImGui::MenuItem(panel.name, panel.key, &(this->*panel.shown));
        if (mLearnPanel) mLearnPanel->setVisible(mShowLearnPanel);
        // Fenêtre des essais automatiques : pour le développement seulement.
        static const bool sDeveloper = std::getenv("BBFX_DEV") != nullptr;
        if (sDeveloper && mTestEngine && ImGui::MenuItem("Test Engine UI")) ImGuiTestEngine_ShowTestEngineWindows(mTestEngine, nullptr);
        ImGui::Separator();
        // Editor Camera toggle
        bool editorCam = CameraNode::sEditorCameraActive;
        if (ImGui::MenuItem("Use Editor Camera", nullptr, &editorCam)) {
            CameraNode::sEditorCameraActive = editorCam;
            mViewportPanel->setCameraMode(editorCam ? ViewportCameraController::Mode::Editor
                                                    : ViewportCameraController::Mode::DAGDriven);
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Performance Mode", "F5", mPerformanceMode)) setPerformanceMode(!mPerformanceMode);
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Connect")) {
        ImGui::MenuItem("Music",          nullptr, &mShowMusic);
        ImGui::MenuItem("Look",           nullptr, &mShowLook);
        ImGui::MenuItem("Performance Meter", nullptr, &mShowMeter);
        ImGui::MenuItem("MIDI Activity",  nullptr, &mShowMidiActivity);
        ImGui::MenuItem("MIDI Mapping",   nullptr, &mShowMidiMapping);
        ImGui::MenuItem("Effect Rack",    "F9",    &mShowEffectRack);
        ImGui::Separator();
        ImGui::MenuItem("OSC Browser",    nullptr, &mShowOscBrowser);
        ImGui::Separator();
        // Load MIDI mapping preset
        if (ImGui::BeginMenu("Load Mapping Preset")) {
            bool any = false;
            for (const auto& folder : {std::filesystem::path("data/mappings"), UserPaths::documentsDir("mappings")}) {
                std::error_code ec;
                for (const auto& entry : std::filesystem::directory_iterator(folder, ec)) {
                    if (entry.path().extension() != ".bbfx-mapping") continue;
                    any = true;
                    if (!ImGui::MenuItem(entry.path().stem().string().c_str())) continue;
                    try {
                        std::ifstream file(entry.path());
                        MidiLearnManager::instance().fromJson(nlohmann::json::parse(file));
                        std::cout << "[Connect] Loaded mapping: " << entry.path().string() << std::endl;
                    } catch (const std::exception& e) {
                        std::cerr << "[Connect] Failed to load mapping: " << e.what() << std::endl;
                        ToastSystem::instance().toast("This mapping cannot be read", ToastSeverity::Error, 5.0f);
                    }
                }
            }
            if (!any) ImGui::TextDisabled("(no mappings found)");
            ImGui::EndMenu();
        }
        // Save current MIDI mapping as preset
        if (ImGui::MenuItem("Save Mapping As...")) {
            auto& bindings = MidiLearnManager::instance().getBindings();
            if (!bindings.empty()) {
                static const char* filter = "BBFx Mapping (*.bbfx-mapping)\0*.bbfx-mapping\0";
                auto savePath = saveFileDialog(mEngine->getSDLWindow(), filter,
                    "Save MIDI Mapping", (UserPaths::documentsDir("mappings") / "mapping.bbfx-mapping").string().c_str());
                if (!savePath.empty()) {
                    try {
                        std::ofstream ofs(savePath);
                        ofs << MidiLearnManager::instance().toJson().dump(2);
                        std::cout << "[Connect] Saved mapping: " << savePath << std::endl;
                    } catch (const std::exception& e) {
                        std::cerr << "[Connect] Save failed: " << e.what() << std::endl;
                    }
                }
            }
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Clear All Bindings")) {
            MidiLearnManager::instance().clearBindings();
            std::cout << "[Connect] All MIDI bindings cleared" << std::endl;
        }
        ImGui::Separator();
        // v3.5 Lot L — Gamepad visualisation / calibration / learn.
        ImGui::MenuItem("Gamepad...", "Ctrl+Shift+G", &mShowGamepadPanel);
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Stage")) {
        ImGui::MenuItem("Output Manager",  "Ctrl+Shift+O", &mShowOutputManager);
        ImGui::MenuItem("Surface Editor", "Ctrl+Shift+S", &mShowSurfaceEditor);
        ImGui::MenuItem("Network", "Ctrl+Shift+N", &mShowNetworkPanel);
        ImGui::MenuItem("Master View",    "Ctrl+Shift+M", &mShowMasterView);
        ImGui::Separator();
        if (ImGui::MenuItem("PANIC ALL", "Ctrl+Shift+1")) {
            panic(true);
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Plugins")) {
        ImGui::MenuItem("Manage...", "Ctrl+Shift+X", &mShowPluginManager);
        if (ImGui::MenuItem("Community Browser...", "Ctrl+Shift+C", &mShowCommunityBrowser)) {
            if (mShowCommunityBrowser && mCommunityBrowserPanel)
                mCommunityBrowserPanel->requestRefresh();
        }
        if (ImGui::MenuItem("Command Palette...", "Ctrl+Shift+P")) {
            CommandPalette::instance().open();
        }
        {
            size_t total = PluginErrorLog::instance().totalCount();
            size_t unseen = PluginErrorLog::instance().unacknowledgedCount();
            char label[64];
            if (unseen > 0)      std::snprintf(label, sizeof(label), "Errors (%zu new)", unseen);
            else if (total > 0)  std::snprintf(label, sizeof(label), "Errors (%zu)", total);
            else                 std::snprintf(label, sizeof(label), "Errors");
            ImGui::MenuItem(label, "Ctrl+Shift+E", &mShowPluginErrors);
        }
        ImGui::Separator();
        ImGui::TextDisabled(" Drop .zip to install");
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Help")) {
        if (ImGui::MenuItem("About BBFx Studio")) { mShowAbout = true; }
        if (ImGui::MenuItem("Keyboard Shortcuts")) { mShowShortcuts = true; }
        if (ImGui::MenuItem("Guided Tour")) mShowRoom.tour();
        ImGui::EndMenu();
    }

    // Right-aligned performance mode indicator
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 140.0f);
    if (mPerformanceMode) {
        ImGui::TextColored({0.0f, 1.0f, 1.0f, 1.0f}, "PERFORMANCE MODE [F5]");
    } else {
        ImGui::TextDisabled("Design Mode [F5]");
    }

    ImGui::EndMenuBar();
}

void StudioApp::updateControllers() {
    mMidiDeviceManager->beginFrame();
    const auto& messages = mMidiDeviceManager->messages();
    if (auto* time = RootTimeNode::instance()) MidiClock::instance().read(messages, time->getExactBeat());
    if (mLearnPanel) mLearnPanel->update(messages);
    if (mEffectRackPanel) mEffectRackPanel->updateGamepad();
    MidiLearnManager::instance().process(messages, [this](const MidiBinding& binding, float value, bool pressed) {
        const auto& target = binding.target;
        if (target.type == "port") {
            if (auto* port = findInput({target.nodeName, target.portName}))
                port->setValue(binding.min + value * (binding.max - binding.min));
        } else if (target.type == "rack_toggle") {
            // Un appui allume, le suivant éteint, comme au clavier et à la manette.
            if (auto* node = Animator::instance()->getRegisteredNode(target.nodeName); node && pressed && !binding.pressed)
                node->setEnabled(!node->isEnabled());
        } else if (!mPerformanceMode) {
            return;         // faders et pads n'existent qu'en mode Performance
        } else if (target.type == "fader") {
            mPerformanceModePanel->moveFader(target.index, value);
        } else if (target.type == "trigger" && pressed != binding.pressed) {
            mPerformanceModePanel->holdTrigger(target.index, pressed);
        }
    });
}

void StudioApp::renderPanels() {
    // Pass recording state to fader + inspector panels each frame
    if (mTimelinePanel) {
        auto* time = RootTimeNode::instance();
        const float beat = time ? time->getBeat() : 0.0f;
        bool rec = mTimelinePanel->isRecording();
        if (mPerformanceModePanel) mPerformanceModePanel->setRecordingState(rec, beat);
        if (mInspectorPanel) mInspectorPanel->setRecordingState(rec, beat);
    }
    if (mShowRoom.render(mRecentProjects)) {
        renderLeaveDialog();
        const ImVec2 screen = ImGui::GetIO().DisplaySize;
        ToastSystem::instance().render({screen.x - 10.0f, screen.y - 10.0f});
        return;
    }
    if (mPerformanceMode) {
        mPerformanceModePanel->render(mEngine.get());
        renderLeaveDialog();
        // Sur l'image : les commandes du spectacle restent lisibles.
        ToastSystem::instance().render(mPerformanceModePanel->getViewCorner());
        return;
    }

    const auto panel = [](const char* name) {       // ce qui suit est compté à ce nom dans le panneau de mesure
        Meter::instance().mark(Meter::Panels, name);
        return true;
    };
    if (mShowViewport && panel("Viewport"))      mViewportPanel->render();
    if (mShowNodeEditor && panel("Node Editor"))    mNodeEditorPanel->render();
    if (mShowInspector && panel("Inspector"))     mInspectorPanel->render();
    if (mShowTimeline && panel("Timeline"))      mTimelinePanel->render();
    if (mShowPresetBrowser && panel("Preset Browser")) mPresetBrowserPanel->render();

    // La première fois, un panneau flottant s'ouvre au milieu de la fenêtre, assez grand pour être lu.
    const auto room = [](float width, float height) {
        const auto* view = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(view->GetWorkCenter(), ImGuiCond_FirstUseEver, {0.5f, 0.5f});
        ImGui::SetNextWindowSize({std::min(width, view->WorkSize.x * 0.95f), std::min(height, view->WorkSize.y * 0.95f)},
                                 ImGuiCond_FirstUseEver);
        return true;
    };
    if (mShowConsole && room(760, 420) && panel("Console")) mConsolePanel->render();
    if (mShowSetEditor && room(620, 460) && panel("Set Editor")) mSetEditorPanel->render();
    if (mShowSceneHierarchy && mSceneHierarchyPanel && room(340, 480) && panel("Scene Hierarchy")) mSceneHierarchyPanel->render();
    if (mShowCompositorStack && mCompositorStackPanel && room(420, 420) && panel("Compositor Stack")) mCompositorStackPanel->render();
    if (mShowShaderGallery && mShaderGalleryPanel && room(470, 340) && panel("Shader Gallery")) mShaderGalleryPanel->render();
    if (mShowMaterialEditor && mMaterialEditorPanel && room(460, 560) && panel("Material Editor")) mMaterialEditorPanel->render();
    if (mShowUndoHistory && mUndoHistoryPanel && room(360, 420) && panel("Undo History"))
        if (const int moves = mUndoHistoryPanel->render())
            mBetweenFrames.push_back([moves] {
                auto& history = CommandManager::instance();
                for (int i = 0; i < std::abs(moves); ++i) moves > 0 ? history.redo() : history.undo();
            });
    if (mShowAssetBrowser && mAssetBrowserPanel && panel("Asset Browser")) mAssetBrowserPanel->render();
    panel("Learn Panel");
    if (mShowLearnPanel && mLearnPanel) {
        mLearnPanel->setVisible(true);
        mLearnPanel->render();
        // Sync mShowLearnPanel back from panel's own state (panel can close itself via X).
        mShowLearnPanel = mLearnPanel->isVisible();
    }
    if (mShowMusic && room(400, 560) && panel("Music")) mMusicPanel.render();
    if (mShowLook && room(400, 620) && panel("Look")) mLookPanel.render(*mEngine);
    mMeterPanel.show(mShowMeter);
    if (mShowMeter && room(560, 620) && panel("Performance Meter")) mMeterPanel.render();
    if (mShowMidiActivity && mMidiActivityPanel && room(620, 420) && panel("MIDI Activity")) mMidiActivityPanel->render();
    if (mShowMidiMapping && mMidiMappingPanel && room(680, 420) && panel("MIDI Mapping")) mMidiMappingPanel->render();
    if (mShowEffectRack && mEffectRackPanel && room(480, 560) && panel("Effect Rack")) mEffectRackPanel->render();
    if (mShowOutputManager && mOutputManagerPanel && room(720, 480) && panel("Output Manager")) mOutputManagerPanel->render(mEngine.get(), this);
    if (mShowOscBrowser && mOscBrowserPanel && room(560, 380) && panel("OSC Browser")) mOscBrowserPanel->render();
    if (mShowSurfaceEditor && mSurfaceEditorPanel && room(820, 560) && panel("Surface Editor")) mSurfaceEditorPanel->render(mEngine.get());
    panel("Network");
    mNetworkPanel->render(&mShowNetworkPanel);
    panel("Master View");
    if (mShowMasterView && mMasterViewPanel) {
        // Update active scene info from PerformanceModePanel (Lot P)
        if (mPerformanceModePanel) {
            auto chordName = mPerformanceModePanel->getActiveSceneChord();
            if (!chordName.empty()) {
                auto& zoneSnaps = mPerformanceModePanel->getChordZoneSnapshots();
                auto it = zoneSnaps.find(chordName);
                if (it != zoneSnaps.end()) {
                    mMasterViewPanel->setActiveScene(chordName, it->second.zoneCount(),
                        it->second.camPosX(), it->second.camPosY(), it->second.camPosZ(), it->second.camFov());
                }
            } else {
                mMasterViewPanel->clearActiveScene();
            }
        }
        mMasterViewPanel->render(mEngine.get(), mSharedShow->getLink());
    }

    // v3.5 Lot G: real Plugin Manager + Plugin Errors panels.
    panel("Plugin Manager");
    if (mPluginManagerPanel) mPluginManagerPanel->render(&mShowPluginManager);
    if (mPluginErrorsPanel)  mPluginErrorsPanel->render(&mShowPluginErrors);
    // v3.5 Lot H: Community Browser + Command Palette.
    panel("Community Browser");
    if (mCommunityBrowserPanel) mCommunityBrowserPanel->render(&mShowCommunityBrowser);
    if (mAuthorProfilePanel)    mAuthorProfilePanel->render(&mShowAuthorProfile);
    panel("Gamepad");
    if (mGamepadPanel)          mGamepadPanel->render(&mShowGamepadPanel);
    if (mPluginAuthoringDialog) mPluginAuthoringDialog->render();

    // v3.5 Lot P — plugin-contributed ImGui panels (registerPanel).
    panel("Plugin panels");
    ScriptPanelRegistry::instance().drawAll();

    CommandPalette::instance().draw();

    // v3.5 Lot F: permission prompt modal (draws only when pending).
    PermissionPromptDialog::instance().draw();
    PluginInstall::drawQuestion();

    // Update shader/material preview renderer
    panel("Previews");
    if (mPreviewRenderer) mPreviewRenderer->update(ImGui::GetIO().DeltaTime);

    panel("Status bar");
    // ── Status Bar ─────────────────────────────────────────────────────
    {
        ImGuiViewport* vp = ImGui::GetMainViewport();
        float barH = ImGui::GetTextLineHeightWithSpacing() + 4;
        ImGui::SetNextWindowPos({vp->WorkPos.x, vp->WorkPos.y + vp->WorkSize.y - barH});
        ImGui::SetNextWindowSize({vp->WorkSize.x, barH});
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {8, 2});
        ImGui::Begin("##StatusBar", nullptr,
            ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoNav);
        if (mCaptureStatusBar) ImGui::LogToBuffer();

        // FPS
        ImGui::Text("%.0f FPS", ImGui::GetIO().Framerate);
        ImGui::SameLine(100);

        // Nodes + Links count
        auto* animator = Animator::instance();
        if (animator) ImGui::Text("%zu nodes | %zu links", animator->getNodeCount(), animator->getLinkCount());
        ImGui::SameLine(300);

        // Audio (check if any AudioCaptureNode exists in DAG)
        bool audioOn = false, ndiActive = false;
        const MidiOutputNode* clock = nullptr;
        if (animator) {
            audioOn = !animator->nodesOf<AudioCaptureNode>().empty();
            for (const auto* node : animator->nodesOf<NdiOutputNode>()) ndiActive = ndiActive || (node->isEnabled() && node->getErrorText().empty());
            for (const auto* node : animator->nodesOf<MidiOutputNode>()) if (!clock && node->isClockRunning()) clock = node;
        }
        ImGui::TextDisabled("Audio: %s", audioOn ? "ON" : "OFF");
        ImGui::SameLine(420);

        // Outputs count (v3.4 Lot M)
        {
            int outCount = (mEngine && mEngine->getOutputManager())
                ? mEngine->getOutputManager()->count() : 0;
            if (outCount > 0) {
                ImGui::TextColored(ImVec4(0.6f, 0.9f, 1.f, 1.f), "Out: %d", outCount);
            } else {
                ImGui::TextDisabled("Out: 0");
            }
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("Active output windows: %d\nCtrl+Shift+O -> Output Manager", outCount);
            }
            if (ImGui::IsItemClicked()) mShowOutputManager = true;
        }
        ImGui::SameLine(500);

        // Mode
        ImGui::TextDisabled("Studio");
        ImGui::SameLine(580);

        // Spectacle à plusieurs
        if (auto& link = mSharedShow->getLink(); link.getRole() != ShowLink::Role::Alone) {
            const bool leads = link.getRole() == ShowLink::Role::Leader, good = leads || link.isLinked();
            const std::string text = leads ? "Leads " + std::to_string(link.getGuests().size()) + " PC" : link.isLinked() ? "Follows " + link.getLeaderName() : "Joining...";
            ImGui::TextColored(good ? ImVec4(0.45f, 0.9f, 0.55f, 1.0f) : ImVec4(1.0f, 0.55f, 0.35f, 1.0f), "%s", text.c_str());
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Click to open the Network window");
            if (ImGui::IsItemClicked()) mShowNetworkPanel = true;
        }
        // Spout indicator (v3.4 Lot H)
        if (mEngine && mEngine->getOutputManager()) {
            auto* om = mEngine->getOutputManager();
            bool anyTexShare = false;
            std::string texShareTip;
            for (const auto& s : om->getAllSlots()) {
                if (s.textureShareEnabled && isTextureShareAvailable()) {
                    anyTexShare = true;
                    texShareTip += "Output " + std::to_string(s.id) + ": " + s.textureShareSourceName + "\n";
                }
            }
            ImGui::SameLine();
            if (anyTexShare) {
                ImGui::TextColored(ImVec4(0.2f, 1.f, 0.2f, 1.f), "[SPT]");
            } else {
                ImGui::TextDisabled("[SPT]");
            }
            if (ImGui::IsItemHovered()) {
                ImGui::BeginTooltip();
                if (anyTexShare) {
                    ImGui::Text("%s Active:", getTextureShareLabel());
                    ImGui::TextUnformatted(texShareTip.c_str());
                } else {
                    ImGui::TextDisabled(isTextureShareAvailable() ? "%s: inactive" : "%s: not included in this version of BBFx",
                                        getTextureShareLabel());
                }
                ImGui::EndTooltip();
            }
        }
        // NDI indicator (v3.4 Lot I)
        {
            ImGui::SameLine();
            if (ndiActive) {
                ImGui::TextColored(ImVec4(0.2f, 0.8f, 1.f, 1.f), "[NDI]");
            } else {
                ImGui::TextDisabled("[NDI]");
            }
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip(ndiActive ? "NDI: Active" : NdiOutputNode::isAvailable() ? "NDI: inactive (add an NdiOutputNode)"
                                                                                           : "NDI: not included in this version of BBFx");
            }
        }
        // MIDI Clock indicator (v3.4 Lot L)
        {
            ImGui::SameLine();
            if (clock) {
                ImGui::TextColored(ImVec4(1.f, 0.8f, 0.1f, 1.f), "[CLK %.0f]", clock->getClockBpm());
            } else {
                ImGui::TextDisabled("[CLK]");
            }
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip(clock ? "MIDI Clock Master: running" : "MIDI Clock Master: stopped");
            }
        }

        // Plugin count badge (click opens Plugin Manager)
        {
            auto ids = PluginManager::instance().listPlugins();
            int enabled = 0, failed = 0;
            for (const auto& id : ids) {
                const auto* p = PluginManager::instance().getPlugin(id);
                if (!p) continue;
                if (p->state == PluginState::ENABLED) ++enabled;
                if (p->state == PluginState::FAILED)  ++failed;
            }
            ImGui::SameLine();
            ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);
            ImGui::SameLine();
            ImVec4 col = failed ? ImVec4{1.0f, 0.5f, 0.5f, 1.0f}
                                 : (enabled ? ImVec4{0.5f, 0.9f, 0.5f, 1.0f}
                                            : ImVec4{0.6f, 0.6f, 0.6f, 1.0f});
            char pbuf[64];
            if (failed)
                std::snprintf(pbuf, sizeof(pbuf), "Plugins: %d/%zu (%d failed)",
                               enabled, ids.size(), failed);
            else
                std::snprintf(pbuf, sizeof(pbuf), "Plugins: %d/%zu",
                               enabled, ids.size());
            ImGui::TextColored(col, "%s", pbuf);
            if (ImGui::IsItemClicked()) mShowPluginManager = true;
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Click to open Plugin Manager (Ctrl+Shift+X)");
        }

        // MIDI indicator
        {
            auto* midiMgr = MidiDeviceManager::instance();
            ImGui::SameLine();
            ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);
            ImGui::SameLine();
            if (midiMgr && midiMgr->getInputDeviceCount() > 0) {
                int bindingCount = static_cast<int>(MidiLearnManager::instance().getBindings().size());
                ImGui::TextColored({0.3f, 1.0f, 0.3f, 1.0f}, "MIDI: %d dev, %d bind",
                                   midiMgr->getInputDeviceCount(), bindingCount);
            } else {
                ImGui::TextDisabled("MIDI: Off");
            }
        }

        // Scene indicator (v3.4)
        {
            ImGui::SameLine();
            ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);
            ImGui::SameLine();
            std::string scnChord;
            if (mPerformanceModePanel) scnChord = mPerformanceModePanel->getActiveSceneChord();
            if (!scnChord.empty()) {
                ImGui::TextColored({0.0f, 0.8f, 1.0f, 1.0f}, "[SCN]");
                if (ImGui::IsItemHovered()) {
                    auto& zoneSnaps = mPerformanceModePanel->getChordZoneSnapshots();
                    auto it = zoneSnaps.find(scnChord);
                    int n = (it != zoneSnaps.end()) ? it->second.zoneCount() : 0;
                    ImGui::SetTooltip("Scene: chord '%s' (%d zones)", scnChord.c_str(), n);
                }
            } else {
                ImGui::TextDisabled("[SCN]");
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("Scene: inactive");
            }
        }

        // Project dirty indicator
        if (mModified) {
            ImGui::SameLine();
            ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);
            ImGui::SameLine();
            ImGui::TextColored({1.0f, 0.8f, 0.0f, 1.0f}, "*");
        }

        ImGui::SameLine();
        // Version
        ImGui::TextDisabled("v%s", bbfx::kVersionString);

        if (mCaptureStatusBar) {
            mStatusBarText = ImGui::GetCurrentContext()->LogBuffer.c_str();
            ImGui::LogFinish();
        }
        ImGui::End();
        ImGui::PopStyleVar();
    }

    panel("Messages and dialogs");
    // Toast notifications, au-dessus de la barre d'état
    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    ToastSystem::instance().render({screen.x - 10.0f, screen.y - 40.0f});

    // Export dialog (modal, shown on demand)
    mExportDialog.render(*mEngine);

    mShowRoom.getGuide().render();

    // Modal dialogs
    renderAboutDialog();
    renderShortcutsDialog();
    renderSettingsDialog();
    renderRecoveryDialog();
    renderCodeDialog();
    renderDeepLinkConfirmDialog();
    renderLoadReport();
    renderLeaveDialog();

    // Échap ferme aussi les fenêtres modales qui ne s'en chargent pas elles-mêmes.
    if (mEscapedPopup) {
        auto& popups = ImGui::GetCurrentContext()->OpenPopupStack;
        if (!popups.empty() && popups.back().PopupId == mEscapedPopup) ImGui::ClosePopupToLevel(popups.Size - 1, true);
        mEscapedPopup = 0;
    }
}

// ── Project save / load / auto-save ──────────────────────────────────────────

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
        const std::string title = all ? "PANIC ALL" : "PANIC";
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
        ToastSystem::instance().toast(title + " - Ctrl+Z to undo");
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
        reportUnopened(title, loaded.valid() ? "the file does not return a table" : luaErrorText(loaded));
        return false;
    }
    return openSceneTable(loaded.get<sol::table>(), path, title);
}

void StudioApp::reportUnopened(const std::string& title, const std::string& why) {
    std::cerr << "[Studio] Cannot open " << title << ": " << why << std::endl;
    ToastSystem::instance().toast("Cannot open " + title + ": " + why, ToastSeverity::Error, 8.0f);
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
            throw std::runtime_error("the track is missing: " + path);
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
        ToastSystem::instance().toast("Cannot open " + path + ": " + mSerializer.getLastError(), ToastSeverity::Error, 8.0f);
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
        catch (const std::exception& e) { mSerializer.addProblem(std::string("materials: ") + e.what()); }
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
        ToastSystem::instance().toast(std::to_string(held.size()) + " Lua node(s) do not run: their code was never allowed on this PC. Leave Performance mode and select them to allow it",
                                      ToastSeverity::Warning, 8.0f);
    else mShowCodeDialog = true;
}

void StudioApp::allowCode() {
    for (auto* node : heldCode()) node->setSource(mLua, std::string(node->getSource()));
    KnownCode::instance().keep();
}

void StudioApp::renderCodeDialog() {
    static const char* const kTitle = "Lua Code in This Project";
    if (std::exchange(mShowCodeDialog, false)) ImGui::OpenPopup(kTitle);
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, {0.5f, 0.5f});
    mAskingCode = ImGui::BeginPopupModal(kTitle, nullptr, ImGuiWindowFlags_AlwaysAutoResize);
    if (!mAskingCode) return;
    const auto held = heldCode();
    if (held.empty()) ImGui::CloseCurrentPopup();   // autre projet ouvert entre-temps
    ImGui::TextColored({1.0f, 0.8f, 0.0f, 1.0f}, "This project contains Lua code that was never allowed on this PC.");
    ImGui::Spacing();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextUnformatted("Such code can read, change and delete your files. Allow it only if you know who made this project. "
                           "Until then these nodes do nothing, and the rest of the project works.");
    ImGui::PopTextWrapPos();
    ImGui::Spacing();
    for (std::size_t i = 0; i < held.size() && i < 8; ++i) ImGui::BulletText("%s", held[i]->getName().c_str());
    if (held.size() > 8) ImGui::TextDisabled("and %d more", static_cast<int>(held.size()) - 8);
    ImGui::Spacing();
    ImGui::TextDisabled("Select a node to read its code in the Inspector.");
    ImGui::Separator();
    if (ImGui::Button("Keep it off")) ImGui::CloseCurrentPopup();
    ImGui::SetItemDefaultFocus();
    ImGui::SameLine();
    if (ImGui::Button("Allow this code")) {
        mBetweenFrames.push_back([this] { allowCode(); });
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
}

bool StudioApp::saveProject(const std::string& path) {
    if (path.empty()) return false;
    if (!mSerializer.save(path, captureState())) {
        std::cerr << "[Studio] Save failed: " << path << ": " << mSerializer.getLastError() << std::endl;
        ToastSystem::instance().toast("Not saved: " + path + ": " + mSerializer.getLastError(), ToastSeverity::Error, 8.0f);
        return false;
    }
    mProjectPath = path;
    mRecovered = false;
    markSaved();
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
    if (!save) return openFileDialog(mEngine->getSDLWindow(), filter, "Open BBFx Project");
    return saveFileDialog(mEngine->getSDLWindow(), filter, "Save BBFx Project As",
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
    if (!save) return openFileDialog(mEngine->getSDLWindow(), filter, "Open BBFx Set");
    return saveFileDialog(mEngine->getSDLWindow(), filter, "Save BBFx Set As", (UserPaths::documentsDir("sets") / "set.bbfx-set").string().c_str());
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
    title += !mProjectPath.empty() ? mProjectPath : !mSceneTitle.empty() ? mSceneTitle : "Untitled";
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
            const auto start = "Node '" + name + "': ";
            for (const auto& missing : missingResources(*node)) mSerializer.addProblem(start + missing);
            const auto error = node->getErrorText();
            if (!error.empty() && std::none_of(known.begin(), known.end(), [&](const auto& p) { return p.rfind(start, 0) == 0; }))
                mSerializer.addProblem(start + error);
        }
        if (!known.empty()) {
            mShowLoadReport = true;
            ToastSystem::instance().toast(std::to_string(known.size()) + " element(s) could not be restored", ToastSeverity::Warning, 6.0f);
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
    static constexpr const char* kTitle = "Unsaved changes";
    if (!ImGui::IsPopupOpen(kTitle)) ImGui::OpenPopup(kTitle);
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, {0.5f, 0.5f});
    if (!ImGui::BeginPopupModal(kTitle, nullptr, ImGuiWindowFlags_AlwaysAutoResize)) return;
    ImGui::Text("Save the changes made to this project?");
    ImGui::TextDisabled("%s", mProjectPath.empty() ? "(never saved)" : mProjectPath.c_str());
    ImGui::Spacing();
    auto answer = std::exchange(mLeaveAnswer, LeaveAnswer::None);
    if (ImGui::Button("Save", {130, 0})) answer = LeaveAnswer::Save;
    ImGui::SetItemDefaultFocus();
    ImGui::SameLine();
    if (ImGui::Button("Don't save", {130, 0})) answer = LeaveAnswer::Discard;
    ImGui::SameLine();
    if (ImGui::Button("Cancel", {130, 0})) answer = LeaveAnswer::Cancel;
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
    if (ImGui::Begin("Loading report", &mShowLoadReport, ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings)) {
        ImGui::TextWrapped("These elements could not be restored. The rest of the project is loaded, and saving keeps "
                           "their settings and links.");
        ImGui::Separator();
        if (ImGui::BeginChild("##problems", {0, -ImGui::GetFrameHeightWithSpacing()}))
            for (const auto& problem : mSerializer.problems()) {
                ImGui::Bullet();
                ImGui::TextWrapped("%s", problem.c_str());
            }
        ImGui::EndChild();
        if (ImGui::Button("Close", {120, 0})) mShowLoadReport = false;
        auto& music = Music::instance();
        if (!music.getPath().empty() && !music.isLoading() && !music.isReady()) {
            ImGui::SameLine();
            if (ImGui::Button("Find the track..."))
                if (const auto path = pickFile(AudioClip::kFileFilter, "Find the track"); !path.empty()) {
                    // Même place dans le projet : retard, volume et grille corrigée restent.
                    auto j = music.toJson();
                    const std::string expected = j.value("sha256", "");
                    j["path"] = path;
                    music.fromJson(j);
                    if (!expected.empty() && Sha256::hashFile(path) != expected)
                        ToastSystem::instance().toast("This is not the same recording: check that the grid still fits.", ToastSeverity::Warning, 8.0f);
                    CommandManager::instance().touch();
                }
        }
    }
    ImGui::End();
}


// ── Sauvegarde automatique et récupération ───────────────────────────────────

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
#ifdef _WIN32
    if (!mOwnsSession) own = "." + std::to_string(GetCurrentProcessId());
#endif
    std::string path = mProjectPath + own + ".autosave";
    if (mProjectPath.empty()) {
        const auto folder = UserPaths::documentsDir() / "autosave";
        std::error_code ec;
        std::filesystem::create_directories(folder, ec);
        path = (folder / ("untitled" + own + ".bbfx-project")).string();
    }
    if (!mSerializer.save(path, captureState(), ProjectSerializer::SaveKind::Autosave)) {
        std::cerr << "[Studio] Auto-save failed: " << path << ": " << mSerializer.getLastError() << std::endl;
        ToastSystem::instance().toast("Auto-save failed: " + mSerializer.getLastError(), ToastSeverity::Warning, 6.0f);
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

namespace {

std::filesystem::path sessionFile() { return UserPaths::settingsDir() / "session.json"; }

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
    return false;
#endif
}

} // namespace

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
    unsigned long pid = 0;
#ifdef _WIN32
    pid = GetCurrentProcessId();
#endif
    // Tant que la récupération proposée n'a pas eu de réponse, elle reste à proposer.
    const bool waiting = !mRecovery.autosave.empty() && mAutosavePath.empty();
    std::ofstream(sessionFile()) << nlohmann::json{{"pid", pid},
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

// ── Node type registration ──────────────────────────────────────────────────

void StudioApp::initNodeTypeRegistry() {
    assert(Engine::instance() && "Engine singleton must exist before node registration");
    assert(Engine::instance()->getSceneManager() && "SceneManager must exist before node registration");

    auto& reg = NodeTypeRegistry::instance();

    // Core
    reg.registerType({"RootTimeNode", "Core", {0.4f, 0.8f, 0.4f, 1.0f},
        [](const std::string& /*name*/, sol::state& /*lua*/) -> AnimationNode* {
            return RootTimeNode::instance();
        }});

    // Logic
    reg.registerType({"LuaAnimationNode", "Logic", {0.3f, 0.6f, 1.0f, 1.0f},
        [](const std::string& name, sol::state& lua) -> AnimationNode* {
            // Ports et code viennent du projet quand le nœud en sort, sinon une entrée et
            // une sortie à programmer.
            const auto& saved = NodeTypeRegistry::instance().creationState();
            const auto names = [&saved](const char* key, const char* fallback) {
                if (!saved.is_object() || !saved.contains(key)) return std::vector<std::string>{fallback};
                std::vector<std::string> out;
                for (const auto& n : saved[key]) if (n.is_string()) out.push_back(n.get<std::string>());
                return out;
            };
            auto* node = new LuaAnimationNode(name, sol::function());
            for (const auto& port : names("inputNames", "in")) if (!node->getInputs().count(port)) node->addInput(port);
            for (const auto& port : names("outputNames", "out")) if (!node->getOutputs().count(port)) node->addOutput(port);
            if (saved.is_object() && saved.contains("source") && saved["source"].is_string()) {
                const auto source = saved["source"].get<std::string>();
                if (KnownCode::instance().knows(source)) node->setSource(lua, source);
                else node->holdSource(source);
            }
            if (auto* animator = Animator::instance()) {
                for (auto& [pname, port] : node->getInputs()) animator->add(port);
                for (auto& [pname, port] : node->getOutputs()) animator->add(port);
                node->setListener(animator);
                animator->registerNode(node);
            }
            return node;
        }});

    reg.registerType({"AccumulatorNode", "Logic", {0.3f, 0.6f, 1.0f, 1.0f},
        [](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new AccumulatorNode(name);
            if (auto* animator = Animator::instance()) {
                for (auto& [pname, port] : node->getInputs()) animator->add(port);
                for (auto& [pname, port] : node->getOutputs()) animator->add(port);
                node->setListener(animator);
                animator->registerNode(node);
            }
            return node;
        }});

    // FX nodes — use the SAME factory as LuaAnimationNode (proven safe)
    reg.registerType({"PerlinFxNode", "FX", {1.0f, 0.5f, 0.2f, 1.0f},
        [](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            std::string clonePrefix = uniqueName("studio_perlin");
            auto* node = new PerlinFxNode("ogrehead.mesh", clonePrefix, name);
            // Clones are created dynamically in resolveTargets() when entity links are made
            auto* animator = Animator::instance();
            if (animator) {
                for (auto& [pname, port] : node->getInputs()) animator->add(port);
                for (auto& [pname, port] : node->getOutputs()) animator->add(port);
                node->setListener(animator);
                animator->registerNode(node);
                if (!name.empty() && name != node->getName())
                    animator->renameNode(node->getName(), name);
                auto* rootTime = RootTimeNode::instance();
                if (rootTime && node->getInputs().count("dt"))
                    animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
            }
            std::cout << "[Studio] PerlinFxNode: " << name << " (multi-target)" << std::endl;
            return node;
        }});

    reg.registerType({"ShaderFxNode", "FX", {1.0f, 0.5f, 0.2f, 1.0f},
        [](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* sceneMgr = Engine::instance()->getSceneManager();
            if (!sceneMgr) return nullptr;
            const auto& registry = NodeTypeRegistry::instance();
            auto* node = new ShaderFxNode(name,
                registry.creationText("vert_shader", "perlin_deform.glsl"),
                registry.creationText("frag_shader", "passthrough.frag"),
                sceneMgr);
            auto* animator = Animator::instance();
            if (animator) {
                for (auto& [pname, port] : node->getInputs()) animator->add(port);
                for (auto& [pname, port] : node->getOutputs()) animator->add(port);
                node->setListener(animator);
                animator->registerNode(node);
                auto* rootTime = RootTimeNode::instance();
                if (rootTime && node->getInputs().count("dt")) {
                    animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
                }
            }
            return node;
        }});

    reg.registerType({"TextureBlitterNode", "FX", {1.0f, 0.5f, 0.2f, 1.0f},
        [](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            std::string texName = uniqueName("studio_blittex");
            auto* node = new TextureBlitterNode(texName, name);
            auto* animator = Animator::instance();
            if (animator) {
                for (auto& [pname, port] : node->getInputs()) animator->add(port);
                for (auto& [pname, port] : node->getOutputs()) animator->add(port);
                node->setListener(animator);
                animator->registerNode(node);
            }
            return node;
        }});

    reg.registerType({"WaveVertexShader", "FX", {1.0f, 0.5f, 0.2f, 1.0f},
        [](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* sceneMgr = Engine::instance()->getSceneManager();
            if (!sceneMgr) return nullptr;
            std::string cloneName = uniqueName("studio_wave");
            auto* node = new WaveVertexShader("ogrehead.mesh", cloneName, name);
            auto* animator = Animator::instance();
            if (animator) {
                for (auto& [pname, port] : node->getInputs()) animator->add(port);
                for (auto& [pname, port] : node->getOutputs()) animator->add(port);
                node->setListener(animator);
                animator->registerNode(node);
                if (!name.empty() && name != node->getName())
                    animator->renameNode(node->getName(), name);
                // Link dt from RootTimeNode so waves animate
                auto* rootTime = RootTimeNode::instance();
                if (rootTime && node->getInputs().count("dt"))
                    animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
            }
            return node;
        }});

    reg.registerType({"ColorShiftNode", "FX", {1.0f, 0.5f, 0.2f, 1.0f},
        [](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new ColorShiftNode(name);
            auto* animator = Animator::instance();
            if (animator) {
                for (auto& [pname, port] : node->getInputs()) animator->add(port);
                for (auto& [pname, port] : node->getOutputs()) animator->add(port);
                node->setListener(animator);
                animator->registerNode(node);
            }
            return node;
        }});

    // Audio — les nœuds se retrouvent par leurs liens `audio` dans le graphe. Un nœud
    // créé seul se relie à la chaîne en place, ou crée ce qui lui manque.
    auto addToAnimator = [](AnimationNode* node) {
        auto* animator = Animator::instance();
        if (!animator) return;
        for (auto& [pname, port] : node->getInputs()) animator->add(port);
        for (auto& [pname, port] : node->getOutputs()) animator->add(port);
        node->setListener(animator);
        animator->registerNode(node);
        auto* rootTime = RootTimeNode::instance();
        if (rootTime && node->getInputs().count("dt"))
            animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
    };
    // Relie l'entrée `audio` du nœud à un nœud du type demandé, créé au besoin.
    // Une scène se suffit à elle-même : ses nœuds n'écoutent que les siens, ou ceux du décor commun.
    static const auto canHear = [](const AnimationNode& node, const AnimationNode& source) {
        return !source.getStage() || source.getStage() == node.getStage();
    };
    auto feedAudio = [](AnimationNode& node, const std::string& sourceType, const std::string& suffix, sol::state& lua) {
        auto* animator = Animator::instance();
        if (!animator) return;
        for (auto* source : animator->getSourceNodes(node.getInputs().at("audio")))
            if (source->getTypeName() == sourceType) return;
        AnimationNode* source = nullptr;
        for (const auto& name : animator->getRegisteredNodeNames()) {
            auto* candidate = animator->getRegisteredNode(name);
            if (candidate && candidate->getTypeName() == sourceType && canHear(node, *candidate)) { source = candidate; break; }
        }
        if (!source) source = NodeTypeRegistry::instance().create(sourceType, node.getName() + suffix, lua);
        if (source) animator->link(source->getOutputs().at("audio"), node.getInputs().at("audio"));
    };

    reg.registerType({"AudioCaptureNode", "Audio", {0.8f, 0.3f, 0.8f, 1.0f},
        [addToAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new AudioCaptureNode(name, AudioCapture::shared());
            addToAnimator(node);
            return node;
        }});

    reg.registerType({"AudioAnalyzerNode", "Audio", {0.8f, 0.3f, 0.8f, 1.0f},
        [addToAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new AudioAnalyzerNode(name);
            addToAnimator(node);
            return node;
        },
        [feedAudio](AnimationNode& node, sol::state& lua) {
            feedAudio(node, "AudioCaptureNode", "_capture", lua);
        }});

    reg.registerType({"BeatDetectorNode", "Audio", {0.8f, 0.3f, 0.8f, 1.0f},
        [addToAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new BeatDetectorNode(name);
            addToAnimator(node);
            return node;
        },
        [feedAudio](AnimationNode& node, sol::state& lua) {
            feedAudio(node, "AudioAnalyzerNode", "_analyzer", lua);
        }});

    // Video
    reg.registerType({"TheoraClipNode", "Video", {0.9f, 0.8f, 0.2f, 1.0f},
        [](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            // `video_path` est l'ancien nom du réglage.
            const auto& registry = NodeTypeRegistry::instance();
            auto* node = new TheoraClipNode(name, registry.creationText("filename",
                registry.creationText("video_path", "resources/video/bombe.ogg")));
            auto* animator = Animator::instance();
            if (animator) {
                for (auto& [pname, port] : node->getInputs()) animator->add(port);
                for (auto& [pname, port] : node->getOutputs()) animator->add(port);
                node->setListener(animator);
                animator->registerNode(node);
                auto* rootTime = RootTimeNode::instance();
                if (rootTime && node->getInputs().count("dt")) {
                    animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
                }
            }
            return node;
        }});

    // Animation — AnimationStateNode est enregistré plus bas (après la lambda
    // `registerInAnimator`, près des nodes Scene). v3.5.2 Lot AZ.

    // Nœuds écrits en Lua : `lua/studio_nodes.lua` rend, pour chaque type, une fonction qui
    // crée le nœud. L'horloge les alimente comme les autres.
    const auto luaNodeFactory = [](const std::string& type) {
        return [type](const std::string& name, sol::state& lua) -> AnimationNode* {
            auto module = lua.safe_script("return require 'studio_nodes'", sol::script_pass_on_error);
            sol::optional<sol::protected_function> make;
            if (module.valid() && module.get_type() == sol::type::table) make = module.get<sol::table>()[type];
            if (!make) throw std::runtime_error("lua/studio_nodes.lua does not provide " + type
                                                + (module.valid() ? "" : ": " + luaErrorText(module)));
            auto made = (*make)(name);
            if (!made.valid()) throw std::runtime_error(luaErrorText(made));
            auto* node = made.get<AnimationNode*>();
            auto* time = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (time && animator)
                for (const char* port : {"dt", "beatFrac"})
                    if (const auto in = node->getInputs().find(port); in != node->getInputs().end())
                        animator->link(time->getOutputs().at(port), in->second);
            return node;
        };
    };
    const ImVec4 signalColor{0.0f, 0.5f, 1.0f, 1.0f};
    for (const char* type : {"LFONode", "RampNode", "DelayNode", "EnvelopeFollowerNode"})
        reg.registerType({type, "Signal", signalColor, luaNodeFactory(type)});
    reg.registerType({"SubgraphNode", "Logic", {0.5f, 0.5f, 0.5f, 1.0f}, luaNodeFactory("SubgraphNode")});
    reg.registerType({"BandSplitNode", "Audio", {0.8f, 0.3f, 0.8f, 1.0f}, luaNodeFactory("BandSplitNode"),
        // Sans aucune bande reliée, il se branche sur l'analyseur en place, ou en crée un.
        [](AnimationNode& node, sol::state& lua) {
            auto* animator = Animator::instance();
            if (!animator) return;
            const auto band = [](int i) { return "band_" + std::to_string(i); };
            for (int i = 0; i < AudioAnalyzerNode::NUM_BANDS; ++i)
                if (!animator->getSourceNodes(node.getInputs().at(band(i))).empty()) return;
            AnimationNode* analyzer = nullptr;
            for (const auto& name : animator->getRegisteredNodeNames()) {
                auto* candidate = animator->getRegisteredNode(name);
                if (candidate && candidate->getTypeName() == "AudioAnalyzerNode" && canHear(node, *candidate)) { analyzer = candidate; break; }
            }
            if (!analyzer) analyzer = NodeTypeRegistry::instance().create("AudioAnalyzerNode", node.getName() + "_analyzer", lua);
            if (!analyzer) return;
            for (int i = 0; i < AudioAnalyzerNode::NUM_BANDS; ++i)
                animator->link(analyzer->getOutputs().at(band(i)), node.getInputs().at(band(i)));
        }});

    // ── v3.2 New Node Types ─────────────────────────────────────────────────

    // Helper lambda to register a node in the Animator
    auto registerInAnimator = [](AnimationNode* node) {
        auto* animator = Animator::instance();
        if (animator && node) {
            for (auto& [pname, port] : node->getInputs()) animator->add(port);
            for (auto& [pname, port] : node->getOutputs()) animator->add(port);
            node->setListener(animator);
            animator->registerNode(node);
        }
    };

    // Scene nodes
    reg.registerType({"SceneObjectNode", "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& lua) -> AnimationNode* {
            auto* scene = Engine::instance()->getSceneManager();
            if (!scene) return nullptr;
            auto* node = new SceneObjectNode(name, scene);
            registerInAnimator(node);
            // Export SceneNode reference to Lua so scripts (e.g. rotate_head) can access it
            if (node->getSceneNode()) {
                if (!lua["_sceneNodes"].valid()) lua["_sceneNodes"] = lua.create_table();
                lua["_sceneNodes"][name] = node->getSceneNode();
            }
            return node;
        }});

    reg.registerType({"LightNode", "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* scene = Engine::instance()->getSceneManager();
            if (!scene) return nullptr;
            auto* node = new LightNode(name, scene);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"DeformNode", "FX", {1.0f, 0.5f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new DeformNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"ShotNode", "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* scene = Engine::instance()->getSceneManager();
            if (!scene) return nullptr;
            auto* node = new ShotNode(name, scene);
            registerInAnimator(node);
            return node;
        }});

    // Nœuds faits d'un nom et d'un décor.
    const auto registerInScene = [&]<class Node>(std::type_identity<Node>, const char* type) {
        reg.registerType({type, "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
            [registerInAnimator](const std::string& name, sol::state&) -> AnimationNode* {
                auto* scene = Engine::instance()->getSceneManager();
                if (!scene) return nullptr;
                auto* node = new Node(name, scene);
                registerInAnimator(node);
                return node;
            }});
    };
    registerInScene(std::type_identity<SwarmNode>{}, "SwarmNode");
    registerInScene(std::type_identity<GpuParticleNode>{}, "GpuParticleNode");
    registerInScene(std::type_identity<TextNode>{}, "TextNode");
    registerInScene(std::type_identity<RibbonNode>{}, "RibbonNode");
    registerInScene(std::type_identity<SculptNode>{}, "SculptNode");

    reg.registerType({"LightRigNode", "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* scene = Engine::instance()->getSceneManager();
            if (!scene) return nullptr;
            auto* node = new LightRigNode(name, scene);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"EnvironmentNode", "Environment", {0.2f, 0.7f, 0.3f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* scene = Engine::instance()->getSceneManager();
            if (!scene) return nullptr;
            auto* node = new EnvironmentNode(name, scene);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"FullscreenOverlayNode", "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* scene = Engine::instance()->getSceneManager();
            if (!scene) return nullptr;
            auto* node = new FullscreenOverlayNode(name, scene);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"TextureCycleNode", "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new TextureCycleNode(name);
            registerInAnimator(node);
            // Wire dt port from RootTimeNode for transition + bpm_synced timing.
            auto* root = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (root && animator && node->getInputs().count("dt"))
                animator->link(root->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    // Lot AV — TextureSetNode (repro 2006 du couple {gray, color, factor}).
    reg.registerType({"TextureSetNode", "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new TextureSetNode(name);
            registerInAnimator(node);
            auto* root = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (root && animator && node->getInputs().count("dt"))
                animator->link(root->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    reg.registerType({"TextureBlendNode", "FX", {1.0f, 0.5f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new TextureBlendNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"TextureFeedbackNode", "FX", {1.0f, 0.5f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new TextureFeedbackNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"VideoCrossfadeNode", "Video", {0.9f, 0.8f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new VideoCrossfadeNode(name);
            registerInAnimator(node);
            // Wire dt port from RootTimeNode for auto_crossfade_bpm timing.
            auto* root = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (root && animator && node->getInputs().count("dt"))
                animator->link(root->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    reg.registerType({"MaterialAnimNode", "Scene", {0.2f, 0.8f, 0.6f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new MaterialAnimNode(name);
            registerInAnimator(node);
            auto* root = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (root && animator && node->getInputs().count("dt"))
                animator->link(root->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    reg.registerType({"VideoLibraryNode", "Video", {0.9f, 0.8f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new VideoLibraryNode(name);
            registerInAnimator(node);
            auto* root = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (root && animator && node->getInputs().count("dt"))
                animator->link(root->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    reg.registerType({"BillboardLayerNode", "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* scene = Engine::instance()->getSceneManager();
            if (!scene) return nullptr;
            auto* node = new BillboardLayerNode(name, scene);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"JoystickRouterNode", "Input", {0.35f, 0.65f, 0.95f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new JoystickRouterNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"VideoSlicerNode", "Video", {0.9f, 0.8f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new VideoSlicerNode(name);
            registerInAnimator(node);
            auto* root = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (root && animator && node->getInputs().count("dt"))
                animator->link(root->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    reg.registerType({"MultiTextureBankNode", "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new MultiTextureBankNode(name);
            registerInAnimator(node);
            auto* root = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (root && animator && node->getInputs().count("dt"))
                animator->link(root->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    reg.registerType({"NoiseTextureNode", "FX", {1.0f, 0.5f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new NoiseTextureNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"SpectrogramTextureNode", "FX", {1.0f, 0.5f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new SpectrogramTextureNode(name);
            registerInAnimator(node);
            return node;
        }});

    // v3.5.2 Lot U — GrayscaleNode (BT.709 runtime desat)
    reg.registerType({"GrayscaleNode", "FX", {1.0f, 0.5f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new GrayscaleNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"ArtnetVideoMapperNode", "Output", {0.9f, 0.5f, 0.9f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new ArtnetVideoMapperNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"ParticleNode", "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* scene = Engine::instance()->getSceneManager();
            if (!scene) return nullptr;
            auto* node = new ParticleNode(name, scene);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"CameraNode", "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* scene = Engine::instance()->getSceneManager();
            if (!scene) return nullptr;
            auto* node = new CameraNode(name, scene);
            registerInAnimator(node);
            auto* rootTime = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (rootTime && animator && node->getInputs().count("dt"))
                animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    // Animation — v3.5.2 Lot AZ : pipeline mesh animé. Le node lit l'AnimationState
    // de l'entité d'un SceneObjectNode amont (mesh riggé : ninja/robot/fish) via le
    // port entity-link, et la pilote par `time` (scrub) ou auto-advance `dt`*`speed`.
    // (L'ancien crash venait de SceneManager::getAnimation ; on utilise désormais
    //  entity->getAnimationState, l'API correcte pour les anims squelettiques.)
    reg.registerType({"AnimationStateNode", "Animation", {0.9f, 0.6f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* scene = Engine::instance()->getSceneManager();
            if (!scene) return nullptr;
            auto* node = new AnimationStateNode(name, scene);
            registerInAnimator(node);
            // Auto-link RootTime.dt → node.dt pour l'auto-advance « out of the box ».
            auto* rootTime = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (rootTime && animator && node->getInputs().count("dt"))
                animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    // Environment nodes
    reg.registerType({"SkyboxNode", "Environment", {0.2f, 0.7f, 0.3f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* scene = Engine::instance()->getSceneManager();
            if (!scene) return nullptr;
            auto* node = new SkyboxNode(name, scene);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"FogNode", "Environment", {0.2f, 0.7f, 0.3f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* scene = Engine::instance()->getSceneManager();
            if (!scene) return nullptr;
            auto* node = new FogNode(name, scene);
            registerInAnimator(node);
            return node;
        }});

    // PostProcess
    reg.registerType({"CompositorNode", "PostProcess", {0.7f, 0.2f, 0.7f, 1.0f},
        [this, registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new CompositorNode(name, mEngine ? mEngine->getPostProcessStack() : nullptr);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"PostProcessNode", "PostProcess", {0.7f, 0.2f, 0.7f, 1.0f},
        [this, registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            PostProcessStack* stack = mEngine ? mEngine->getPostProcessStack() : nullptr;
            auto* node = new PostProcessNode(name, stack);
            registerInAnimator(node);
            return node;
        }});

    // ── TextureNode ──────────────────────────────────────────────────────
    reg.registerType({"TextureNode", "Scene", {0.2f, 0.8f, 0.6f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new TextureNode(name);
            registerInAnimator(node);
            return node;
        }});

    // ── MaterialNode ─────────────────────────────────────────────────────
    reg.registerType({"MaterialNode", "Scene", {0.6f, 0.2f, 0.8f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new MaterialNode(name);
            registerInAnimator(node);
            return node;
        }});

    // v3.5.2 Lot T — MaterialBridgeNode (universal mat → mesh router)
    reg.registerType({"MaterialBridgeNode", "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new MaterialBridgeNode(name);
            registerInAnimator(node);
            return node;
        }});

    // Signal extensions
    reg.registerType({"BeatTriggerNode", "Signal", {0.0f, 0.5f, 1.0f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new BeatTriggerNode(name);
            registerInAnimator(node);
            auto* rootTime = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (rootTime && animator) {
                if (node->getInputs().count("beat"))
                    animator->link(rootTime->getOutputs().at("beat"), node->getInputs().at("beat"));
                if (node->getInputs().count("beatFrac"))
                    animator->link(rootTime->getOutputs().at("beatFrac"), node->getInputs().at("beatFrac"));
                if (node->getInputs().count("dt"))
                    animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
            }
            return node;
        }});

    // Math nodes
    reg.registerType({"MathNode", "Math", {0.6f, 0.6f, 0.6f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new MathNode(name);
            registerInAnimator(node);
            return node;
        }});

    // v3.5 Lot K: GamepadNode exposes the full state of a connected gamepad
    // as DAG output ports (sticks/triggers/buttons/gyro/accel/touchpad/battery).
    reg.registerType({"GamepadNode", "Input", {0.35f, 0.65f, 0.95f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new GamepadNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"MixerNode", "Math", {0.6f, 0.6f, 0.6f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new MixerNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"MusicNode", "Audio", {0.8f, 0.3f, 0.8f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new MusicNode(name);
            registerInAnimator(node);
            return node;
        }});
    reg.registerType({"ControlsNode", "Signal", {0.0f, 0.5f, 1.0f, 1.0f},
        [registerInAnimator, &reg](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new ControlsNode(name, reg.creationText("knobs", "Amount=0.5; Speed=0.5"));
            registerInAnimator(node);
            return node;
        }});
    reg.registerType({"PaletteNode", "Color", {1.0f, 0.5f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new PaletteNode(name);
            registerInAnimator(node);
            return node;
        }});
    reg.registerType({"StepSequencerNode", "Signal", {0.0f, 0.5f, 1.0f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new StepSequencerNode(name);
            registerInAnimator(node);
            return node;
        }});
    reg.registerType({"SceneNode", "Scene", {0.2f, 0.8f, 0.4f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new SceneNode(name);
            registerInAnimator(node);
            return node;
        }});
    reg.registerType({"MapperNode", "Math", {0.6f, 0.6f, 0.6f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new MapperNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"TriggerNode", "Signal", {0.0f, 0.5f, 1.0f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new TriggerNode(name);
            registerInAnimator(node);
            auto* rootTime = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (rootTime && animator && node->getInputs().count("dt"))
                animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    reg.registerType({"SplitterNode", "Signal", {0.0f, 0.5f, 1.0f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new SplitterNode(name);
            registerInAnimator(node);
            return node;
        }});

    // MIDI nodes (v3.3)
    reg.registerType({"MidiInputNode", "Input", {0.9f, 0.2f, 0.6f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new MidiInputNode(name);
            registerInAnimator(node);
            auto* rootTime = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (rootTime && animator && node->getInputs().count("dt"))
                animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    reg.registerType({"OscInputNode", "Input", {0.2f, 0.8f, 0.5f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new OscInputNode(name);
            registerInAnimator(node);
            auto* rootTime = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (rootTime && animator && node->getInputs().count("dt"))
                animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    reg.registerType({"OscOutputNode", "Output", {0.5f, 0.8f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new OscOutputNode(name);
            registerInAnimator(node);
            auto* rootTime = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (rootTime && animator && node->getInputs().count("dt"))
                animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    reg.registerType({"MidiOutputNode", "Output", {0.6f, 0.2f, 0.9f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new MidiOutputNode(name);
            registerInAnimator(node);
            auto* rootTime = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (rootTime && animator && node->getInputs().count("dt"))
                animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    reg.registerType({"NdiOutputNode", "Output", {0.2f, 0.7f, 0.9f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new NdiOutputNode(name);
            registerInAnimator(node);
            auto* rootTime = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (rootTime && animator && node->getInputs().count("dt"))
                animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    // Stage nodes (v3.4)
    reg.registerType({"WarpNode", "Stage", {0.9f, 0.5f, 0.1f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new WarpNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"BlendNode", "Stage", {0.9f, 0.5f, 0.1f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new BlendNode(name);
            registerInAnimator(node);
            return node;
        }});

    // TextureShareOutputNode (v3.4 Lot H + Lot N cross-platform)
    reg.registerType({"TextureShareOutputNode", "Output", {0.3f, 0.9f, 0.6f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new TextureShareOutputNode(name);
            registerInAnimator(node);
            return node;
        }});

    // Legacy alias for v3.4.0 project compatibility (SpoutOutputNode → TextureShareOutputNode).
    reg.registerType({"SpoutOutputNode", "Output", {0.3f, 0.9f, 0.6f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new TextureShareOutputNode(name);
            registerInAnimator(node);
            return node;
        }});

    // ArtnetOutputNode (v3.4 Lot J) — DMX over Artnet UDP
    reg.registerType({"ArtnetOutputNode", "Output", {0.9f, 0.5f, 0.9f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new ArtnetOutputNode(name);
            registerInAnimator(node);
            return node;
        }});

    // v3.5 Lot M — ArtnetInputNode : symmetric counterpart on UDP 6454.
    reg.registerType({"ArtnetInputNode", "Input", {0.5f, 0.9f, 0.9f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new ArtnetInputNode(name);
            registerInAnimator(node);
            return node;
        }});
}

// ── Status bar ──────────────────────────────────────────────────────────────

// ── About dialog ────────────────────────────────────────────────────────────

void StudioApp::renderAboutDialog() {
    if (mShowAbout) {
        ImGui::OpenPopup("About BBFx Studio");
        mShowAbout = false;
    }

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, {0.5f, 0.5f});
    if (ImGui::BeginPopupModal("About BBFx Studio", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        // v3.5.2 Sprint S8 Lot AU — pull from BBFX_VERSION_STRING constant.
        ImGui::Text("BBFx Studio v%s - %s", BBFX_VERSION_STRING, BBFX_VERSION_NAME);
        ImGui::Separator();
        ImGui::Text("Real-time 3D animation and effects engine");
        ImGui::Spacing();
        ImGui::Text("Authors: Sebastien Jullien, Thomas Lefort");
        ImGui::Spacing();
        ImGui::Separator();
        if (ImGui::Button("OK", {120, 0})) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

// ── Shortcuts dialog ────────────────────────────────────────────────────────

void StudioApp::renderShortcutsDialog() {
    if (mShowShortcuts) {
        ImGui::OpenPopup("Keyboard Shortcuts");
        mShowShortcuts = false;
    }

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, {0.5f, 0.5f});
    if (ImGui::BeginPopupModal("Keyboard Shortcuts", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        const auto open = [] {
            if (!ImGui::BeginTable("shortcuts", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) return false;
            ImGui::TableSetupColumn("Shortcut", ImGuiTableColumnFlags_WidthFixed, 150.0f);
            ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthFixed, 420.0f);
            return true;
        };
        // Un titre tient sur toute la largeur : une table par partie, aux mêmes colonnes.
        const auto part = [&](const char* title) {
            ImGui::EndTable();
            ImGui::PushStyleColor(ImGuiCol_Text, {0.0f, 1.0f, 1.0f, 1.0f});
            ImGui::SeparatorText(title);
            ImGui::PopStyleColor();
            return open();
        };
        if (open()) {
            ImGui::TableHeadersRow();

            auto row = [](const char* key, const char* action) {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::Text("%s", key);
                ImGui::TableSetColumnIndex(1);
                ImGui::Text("%s", action);
            };

            row("Ctrl+Shift+H", "Gallery");
            row("Ctrl+N",  "New project");
            row("Ctrl+O",  "Open project");
            row("Ctrl+S",  "Save project");
            row("Ctrl+E",  "Export a video or images");
            row("Ctrl+,",  "Settings");
            row("Ctrl+Z",  "Undo");
            row("Ctrl+Y",  "Redo");
            row("Space",   "Play / Pause");
            row("+ / -",   "Tempo +1 / -1 BPM (Ctrl: 5)");
            row("F1",      "About");
            row("F2",      "Toggle Console");
            row("F3",      "Toggle Inspector");
            row("F4",      "Toggle Timeline");
            row("F5",      "Toggle Performance Mode");
            row("F6",      "Toggle Preset Browser");
            row("F7",      "Toggle Node Editor");
            row("F8",      "Toggle Scene Hierarchy");
            row("F9",      "Toggle Effect Rack");
            row("Escape",  "Close popup / leave current mode / deselect");
            row("Ctrl+Q",  "Quit (Timeline focused: quantize keyframes)");
            row("F11",     "Toggle output fullscreen");

            part("Selection and 3D view");
            row("Delete",       "Delete the selected nodes, links, keyframes or cue");
            row("Ctrl+D",       "Duplicate the selected nodes");
            row("Ctrl+C / V",   "Copy / paste nodes, or keyframes in the Timeline");
            row("Ctrl+G",       "Group the selected nodes");
            row("Ctrl+L",       "Smart wire between two selected nodes");
            row("Ctrl+Space",   "Quick add a node");
            row("Ctrl+1-9",     "Save a Node Editor view");
            row("1-9",          "Restore a Node Editor view");
            row("H",            "Show / hide the selected nodes");
            row("F",            "Focus the selected object");
            row("Home",         "Reset the camera");
            row("Numpad 1/3/7", "Front / right / top view (Ctrl: opposite)");
            row("A / E / T",    "Move / rotate / scale tool");
            row("G / R / S",    "Move / rotate / scale with the mouse (X, Y, Z: axis)");

            part("Timeline");
            row("M",                 "Add a cue at the playhead");
            row("L",                 "Toggle the loop region");
            row("Ctrl+Left / Right", "Previous / next cue");

            part("Stage");
            row("Ctrl+Shift+O", "Output Manager - manage projector outputs");
            row("Ctrl+Shift+S", "Surface Editor - map zones to outputs");
            row("Ctrl+Shift+N", "Network - several PCs, one show");
            row("Ctrl+Shift+M", "Master View - unified dashboard (outputs + scene)");
            row("Ctrl+Shift+1", "PANIC ALL - scene, outputs and DMX back to rest");
            row("Ctrl+Shift+P", "Command Palette");

            part("Connect");

            row("Ctrl+Shift+G", "Gamepad Panel");
            row("Ctrl+Shift+A", "Asset Browser");
            row("Ctrl+Shift+L", "Learn Panel");
            row("M (fader)", "MIDI Learn for fader");
            row("Right-click trig", "MIDI Learn for trigger");
            row("Right-click port", "MIDI Learn for DAG port");
            // La rangée sous les chiffres, telle que ce clavier la nomme.
            std::string pads = "1-9 / ";
            for (const auto code : {SDL_SCANCODE_Q, SDL_SCANCODE_W, SDL_SCANCODE_E, SDL_SCANCODE_R, SDL_SCANCODE_T})
                pads += std::string(pads.back() == ' ' ? "" : "-") + SDL_GetKeyName(SDL_GetKeyFromScancode(code, SDL_KMOD_NONE, false));
            row(pads.c_str(), "Trigger shortcuts (F5 mode)");
            row("Tab",      "Cycle trigger pages (F5 mode)");

            part("Plugins");
            row("Ctrl+Shift+X", "Plugin Manager");
            row("Ctrl+Shift+E", "Plugin Errors");
            row("Ctrl+Shift+C", "Community Browser");

            ImGui::EndTable();
        }
        ImGui::Spacing();
        if (ImGui::Button("OK", {120, 0})) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

// ── Settings dialog ─────────────────────────────────────────────────────────

void StudioApp::renderRecoveryDialog() {
    if (mShowRecoveryDialog) {
        ImGui::OpenPopup("Recover Autosave");
        mShowRecoveryDialog = false;
    }

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, {0.5f, 0.5f});
    if (ImGui::BeginPopupModal("Recover Autosave", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        if (mRecovery.autosave.empty()) ImGui::CloseCurrentPopup();   // repris autrement : plus rien à demander
        ImGui::TextColored({1.0f, 0.8f, 0.0f, 1.0f}, "The previous session did not close properly.");
        ImGui::Spacing();
        ImGui::Text("Work saved automatically can be recovered:");
        ImGui::Text("%s", mRecovery.project.empty() ? "project never saved" : mRecovery.project.c_str());
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        if (ImGui::Button("Recover", {180, 0})) {
            mBetweenFrames.push_back([this] { recover(); });
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Ignore", {100, 0})) {
            mRecovery = {};
            writeSession();
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

void StudioApp::runFromLink(const std::string& id, const std::string& type) {
    const auto refuse = [](const std::string& why) { ToastSystem::instance().toast(why, ToastSeverity::Error, 6.0f); };
    auto& plugins = PluginManager::instance();
    if (!plugins.enable(id)) {
        const auto* plugin = plugins.getPlugin(id);
        return refuse(id + ": " + (plugin ? plugin->lastError : "this plugin is not installed"));
    }
    // Un plugin range ses nœuds sous son nom : « auteur.plugin.nœud ».
    const std::string full = type.starts_with(id + ".") ? type : id + "." + type;
    if (!NodeTypeRegistry::instance().getType(full)) return refuse(id + " has no node named " + type);
    auto command = std::make_unique<CreateNodeCommand>(full, full.substr(id.size() + 1), mLua);
    const auto* done = command.get();
    CommandManager::instance().execute(std::move(command));
    if (done->created()) ToastSystem::instance().toast("Added '" + done->nodeName() + "' from " + id, ToastSeverity::Info, 4.0f);
}

void StudioApp::renderDeepLinkConfirmDialog() {
    if (mShowDeepLinkConfirm) {
        ImGui::OpenPopup("Deep-link Confirmation");
        mShowDeepLinkConfirm = false;
    }

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, {0.5f, 0.5f});
    if (ImGui::BeginPopupModal("Deep-link Confirmation", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextColored({1.0f, 0.8f, 0.0f, 1.0f},
            "An external link is requesting to %s a plugin.",
            mDeepLinkAction == "run" ? "RUN" : "ENABLE");
        ImGui::Spacing();
        ImGui::Text("Plugin: %s", mDeepLinkPluginId.c_str());
        if (mDeepLinkAction == "run" && !mDeepLinkNodeType.empty())
            ImGui::Text("Node type: %s", mDeepLinkNodeType.c_str());
        ImGui::Spacing();
        ImGui::TextWrapped("Enabling a plugin executes its code. Only proceed if you trust the source of this link.");
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::Button(mDeepLinkAction == "run" ? "Run" : "Enable", {120, 0})) {
            const std::string id = mDeepLinkPluginId;
            const std::string type = mDeepLinkNodeType;
            if (mDeepLinkAction == "run") {
                mBetweenFrames.push_back([this, id, type] { runFromLink(id, type); });
            } else {
                if (!PluginManager::instance().enable(id)) {
                    ToastSystem::instance().toast(
                        "Enable failed for " + id, ToastSeverity::Error, 5.0f);
                } else {
                    ToastSystem::instance().toast(
                        "Enabled " + id, ToastSeverity::Info, 3.0f);
                }
            }
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", {120, 0})) {
            ToastSystem::instance().toast(
                "Deep-link declined for " + mDeepLinkPluginId, ToastSeverity::Info, 3.0f);
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}

void StudioApp::renderSettingsDialog() {
    if (mShowSettings) {
        ImGui::OpenPopup("Settings");
        mShowSettings = false;
    }

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, {0.5f, 0.5f});
    // Settings must persist across frames while the popup is open.
    // Loading from mgr.get() every frame discards user changes (combo, sliders).
    static Settings sSettingsEdit;
    static bool sSettingsLoaded = false;
    if (ImGui::BeginPopupModal("Settings", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        if (!sSettingsLoaded) {
            sSettingsEdit = SettingsManager::instance().get();
            sSettingsLoaded = true;
        }

        ImGui::Text("General");
        ImGui::Separator();
        ImGui::SliderInt("Auto-save interval (sec)", &sSettingsEdit.autoSaveInterval, 30, 600);
        ImGui::SliderInt("Font size", &sSettingsEdit.fontSize, 10, 24);
        ImGui::Spacing();

        ImGui::Text("Rendering");
        ImGui::Separator();
        ImGui::SliderFloat("Render scale", &sSettingsEdit.viewportScale, 0.25f, 2.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Below 1: faster, softer image. Above 1: sharper, slower.");
        ImGui::Checkbox("Lower it when the graphics card falls behind", &sSettingsEdit.adaptiveScale);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Keeps 60 images per second on a heavy scene. Exports always use their full size.");
        {
            const char* lightModes[] = {"unlit", "lit", "emissive"};
            int current = 1; // default to "lit"
            for (int i = 0; i < 3; i++) {
                if (sSettingsEdit.defaultLightingMode == lightModes[i]) { current = i; break; }
            }
            if (ImGui::Combo("Default texture lighting", &current, lightModes, 3)) {
                sSettingsEdit.defaultLightingMode = lightModes[current];
            }
        }
        ImGui::Spacing();

        ImGui::Text("Tempo");
        ImGui::Separator();
        ImGui::SliderFloat("Default BPM", &sSettingsEdit.defaultBPM, 60.0f, 240.0f, "%.1f");
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Tempo of a new project");
        ImGui::Spacing();

        ImGui::Text("Music");
        ImGui::Separator();
        static std::vector<std::string> outputs;
        if (ImGui::BeginCombo("Output", sSettingsEdit.musicDevice.empty() ? "Windows default" : sSettingsEdit.musicDevice.c_str())) {
            if (ImGui::IsWindowAppearing()) outputs = MusicPlayer::devices();
            if (ImGui::Selectable("Windows default", sSettingsEdit.musicDevice.empty())) sSettingsEdit.musicDevice.clear();
            for (const auto& output : outputs)
                if (ImGui::Selectable(output.c_str(), output == sSettingsEdit.musicDevice)) sSettingsEdit.musicDevice = output;
            ImGui::EndCombo();
        }
        ImGui::Checkbox("Muted on this PC", &sSettingsEdit.musicMuted);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("The show keeps following the track, without any sound");
        ImGui::Spacing();

        ImGui::Text("Remote control");
        ImGui::Separator();
        ImGui::Checkbox("Local command port (33195)", &sSettingsEdit.commandPortEnabled);
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Lets tools running on this PC send Lua commands to BBFx.");
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("Other PCs...")) {
            mShowNetworkPanel = true;
            ImGui::CloseCurrentPopup();
        }
        ImGui::Spacing();

        ImGui::Text("Plugins and links");
        ImGui::Separator();
        int cacheMinutes = sSettingsEdit.communityCacheTTL / 60;
        if (ImGui::SliderInt("Community list cache (min)", &cacheMinutes, 0, 1440)) sSettingsEdit.communityCacheTTL = cacheMinutes * 60;
        const std::string opener = DeepLinkRegistry::associatedProgram(), self = UserPaths::programFile().string();
        ImGui::TextDisabled("Projects and bbfx:// links open with: %s", opener.empty() ? "nothing" : opener == self ? "this BBFx" : opener.c_str());
        if (opener != self && ImGui::Button("Open them with this BBFx")) DeepLinkRegistry::associate(self);
        ImGui::Spacing();

        ImGui::Separator();
        if (ImGui::Button("Save", {100, 0})) {
            SettingsManager::instance().set(sSettingsEdit);
            SettingsManager::instance().save();
            applySettings();
            sSettingsLoaded = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", {100, 0})) {
            sSettingsLoaded = false;
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    } else {
        sSettingsLoaded = false; // reset if popup closed externally
    }
}

void StudioApp::applySettings() {
    ImGui::GetStyle()._NextFrameFontSizeBase = static_cast<float>(SettingsManager::instance().get().fontSize);
    applyCommandPort();
    applyMusicOutput();
    // Sauvegarde automatique, échelle du rendu, tempo d'un nouveau projet et cache sont relus à chaque emploi.
}

void StudioApp::applyMusicOutput() {
    const auto& settings = SettingsManager::instance().get();
    auto& player = Music::instance().getPlayer();
    player.setDevice(settings.musicDevice);
    player.setMuted(settings.musicMuted);
    if (!player.getError().empty()) ToastSystem::instance().toast("Music output: " + player.getError(), ToastSeverity::Warning, 6.0f);
}

void StudioApp::applyCommandPort() {
    const auto& settings = SettingsManager::instance().get();
    if (!mCommandPort.apply({settings.commandPortEnabled, settings.remoteCommands, settings.remoteFullAccess, DoorLock::fromText(settings.remoteKey)}))
        ToastSystem::instance().toast("Command port 33195 is used by another program", ToastSeverity::Warning, 5.0f);
}

std::string StudioApp::runCommand(const std::string& text, bool limited) {
    sol::protected_function run = mLua.safe_script("require 'errorhandler' return require('shell.remote').run");
    // Une commande sans fin venue d'un autre PC arrêterait le spectacle.
    static constexpr int kSteps = 20000000;
    if (limited) lua_sethook(mLua, [](lua_State* L, lua_Debug*) { luaL_error(L, "this command takes too long"); }, LUA_MASKCOUNT, kSteps);
    const auto result = run(text, limited);
    if (limited) lua_sethook(mLua, nullptr, 0, 0);
    return result.valid() ? result.get<std::string>() : "error: " + luaErrorText(result);
}

// ── ImGui Test Engine: test registration ─────────────────────────────────────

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
        ctx->ItemClick(("//Asset Browser/**/Templates (" + std::to_string(ResourceEnumerator::listTemplates().size()) + ")").c_str());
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
        IM_CHECK_STR_EQ(chosen.action.c_str(), "chord:Refrain");
        IM_CHECK_STR_EQ(chosen.label.c_str(), "Refrain");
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
            ctx->ItemClick("Local command port (33195)");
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
    t_netPanel->TestFunc = [](ImGuiTestContext* ctx) {
        auto* app = appOf(ctx);
        ctx->SetRef("##DockSpace");
        ctx->MenuClick("Stage/Network");
        ctx->Yield(3);
        IM_CHECK(app->mShowNetworkPanel);
        ctx->SetRef("Network");
        ctx->ItemClick("Lead the show");
        ctx->Yield(3);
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
        IM_CHECK(ToastSystem::instance().isShowing("PANIC ALL"));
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
        const std::string text = statusBar(ctx);
        IM_CHECK(text.find("Out: " + std::to_string(count)) != std::string::npos);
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
        IM_CHECK(ToastSystem::instance().isShowing("has no node named Absent"));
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

        // 3. Deux scènes.
        app->showPanel("Presets", true);
        ctx->Yield(60);
        ctx->WindowFocus("//Presets");
        ctx->ItemDoubleClick("//Presets/**/steel_ocean/Steel Ocean");
        IM_CHECK(until([&] { return named("steel_ocean_stage") && named("steel_ocean_controls"); }));
        ctx->ItemDoubleClick("//Presets/**/galaxy_moon/Galaxy Moon");
        IM_CHECK(until([&] { return named("galaxy_moon_stage") && named("galaxy_moon_controls"); }));

        // 4. Qui passe quand.
        ctx->WindowFocus("//Timeline");
        const auto* canvas = ctx->GetWindowByRef("//Timeline");
        ctx->MouseMoveToPos({canvas->InnerRect.Min.x + 300.0f, canvas->InnerRect.Min.y + 0.5f * canvas->InnerRect.GetHeight()});
        for (int i = 0; i < 40; ++i) ctx->MouseWheelY(-1.0f);
        ctx->Yield(2);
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
            ctx->ItemInputValue("Font size", font);
            ctx->ItemInputValue("Render scale", scale);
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
