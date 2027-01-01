#include "StudioApp.h"
#include "panels/PanelText.h"
#include "../core/Language.h"
#include "commands/GraphCommands.h"
#include "commands/LinkCommands.h"
#include "commands/NodeCommands.h"
#include "commands/BindingCommands.h"
#include "commands/SceneCommands.h"
#include "commands/TransformCommands.h"
#include "DagSnapshot.h"
#include "dialogs/PermissionPromptDialog.h"
#include "dialogs/PluginInstall.h"
#include "FileDialogs.h"
#include "generators/MeshGenerator.h"
#include "LightConsent.h"
#include "LightLooks.h"
#include "LightRig.h"
#include "NetworkConsole.h"
#include "nodes/CameraNode.h"
#include "nodes/DmxTapeNode.h"
#include "nodes/EnvironmentNode.h"
#include "nodes/GpuParticleNode.h"
#include "nodes/LightRigNode.h"
#include "nodes/MaterialNode.h"
#include "nodes/MidiOutputNode.h"
#include "nodes/NdiOutputNode.h"
#include "nodes/OscInputNode.h"
#include "nodes/ParticleNode.h"
#include "nodes/PictureLightsNode.h"
#include "nodes/PostProcessNode.h"
#include "nodes/RibbonNode.h"
#include "nodes/SceneNode.h"
#include "nodes/SceneObjectNode.h"
#include "nodes/SculptNode.h"
#include "nodes/ShotNode.h"
#include "nodes/SwarmNode.h"
#include "nodes/TextNode.h"
#include "nodes/TextureNode.h"
#include "nodes/VideoCrossfadeNode.h"
#include "nodes/VideoSlicerNode.h"
#include "assistant/Channel.h"
#include "assistant/Documentation.h"
#include "assistant/Tools.h"
#include "panels/AuthorProfilePanel.h"
#include "panels/CommandPalette.h"
#include "panels/CommunityBrowserPanel.h"
#include "panels/EffectRackPanel.h"
#include "panels/GamepadPanel.h"
#include "panels/LearnPanel.h"
#include "panels/PluginAuthoringDialog.h"
#include "panels/PluginErrorsPanel.h"
#include "panels/PluginManagerPanel.h"
#include "PresetLoader.h"
#include "project/NodeState.h"
#include "render/FirstStart.h"
#include "ResourceEnumerator.h"
#include "ScriptPanelRegistry.h"
#include "ShowConsole.h"
#include "TestHooks.h"
#include "TextureShareSender.h"
#include "ToastSystem.h"
#include "UniqueName.h"
#include "ZoneSnapshot.h"
#include "../audio/AudioCapture.h"
#include "../audio/Music.h"
#include "../audio/Sound.h"
#include "../media/MeshImporter.h"
#include "../bindings/LuaJson.h"
#include "../bindings/ScoreScript.h"
#include "../core/Animator.h"
#include "../core/AssetManifest.h"
#include "../core/FolderOrder.h"
#include "../core/KeptGlState.h"
#include "../core/Meter.h"
#include "../core/Preload.h"
#include "../core/PrimitiveNodes.h"
#include "../core/Score.h"
#include "../core/Stage.h"
#include "../core/Transport.h"
#include "../core/UserPaths.h"
#include "../core/Version.h"
#include "../fx/ColorShiftNode.h"
#include "../fx/ShaderFxNode.h"
#include "../fx/SpectrogramTextureNode.h"
#include "../light/Desk.h"
#include "../light/DmxUniverses.h"
#include "../input/GamepadNode.h"
#include "../midi/MidiClock.h"
#include "../midi/MidiDeviceManager.h"
#include "../midi/MidiLearnManager.h"
#include "../network/ArtnetInput.h"
#include "../network/HttpClient.h"
#include "../osc/OscBus.h"
#include "../osc/OscReceiver.h"
#include "../plugin/DeepLinkHandler.h"
#include "../plugin/PluginErrorLog.h"
#include "../plugin/PluginHotReloader.h"
#include "../plugin/PluginManager.h"
#include "../record/VideoImport.h"
#include "../timing/TempoManager.h"
#include "../video/Cameras.h"
#include "../video/TheoraClipNode.h"
#include "../core/LuaAnimationNode.h"

#include <algorithm>
#include <cctype>
#include <backends/imgui_impl_opengl3.h>
#include <backends/imgui_impl_sdl3.h>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_te_engine.h>
#include <imgui_te_ui.h>
#include <iostream>
#include <nlohmann/json.hpp>
#include <OgreRoot.h>
#include <SDL3/SDL.h>
#include <utility>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#endif
#include <GL/gl.h>

// glBindFramebuffer is GL3+ — load the function pointer at runtime
typedef void (APIENTRY* PFN_glBindFramebuffer)(GLenum target, GLuint framebuffer);
static PFN_glBindFramebuffer s_glBindFramebuffer = nullptr;
static void ensureGLFunctions() {
    if (!s_glBindFramebuffer) {
        s_glBindFramebuffer = (PFN_glBindFramebuffer)SDL_GL_GetProcAddress("glBindFramebuffer");
    }
}

namespace bbfx {

/// Une extension comme BBFx les nomme : un fichier peut arriver en majuscules.
static std::string kindOf(const std::string& path) {
    auto kind = std::filesystem::path(path).extension().string();
    std::ranges::transform(kind, kind.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return kind;
}

/// Remet la fenêtre à sa place si un écran d'aujourd'hui montre encore sa barre de titre ; sinon au milieu de l'écran principal, à sa mesure.
static void placeWindow(SDL_Window* window, const Settings& kept) {
    if (kept.windowWidth <= 0 || kept.windowHeight <= 0) return;
    int width = kept.windowWidth, height = kept.windowHeight, count = 0;
    bool seen = false;
    if (kept.windowX != -1 || kept.windowY != -1)           // -1, -1 : jamais réglée
        if (auto* screens = SDL_GetDisplays(&count)) {
            for (int i = 0; i < count && !seen; ++i) {
                SDL_Rect area{}, common{};
                const SDL_Rect title{kept.windowX, kept.windowY - 30, width, 40};
                seen = SDL_GetDisplayUsableBounds(screens[i], &area) && SDL_GetRectIntersection(&title, &area, &common) && common.w >= 120 && common.h >= 10;
            }
            SDL_free(screens);
        }
    if (SDL_Rect area{}; !seen && SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &area)) {
        width = std::min(width, area.w);
        height = std::min(height, area.h);
    }
    SDL_SetWindowSize(window, width, height);
    SDL_SetWindowPosition(window, seen ? kept.windowX : SDL_WINDOWPOS_CENTERED, seen ? kept.windowY : SDL_WINDOWPOS_CENTERED);
}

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
        if (running) LightRig::instance().setAside(true);       // rendu par playFrame, une fois la partition replacée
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
        if (object.empty()) ToastSystem::instance().toast(tr("Select a 3D object first, or drag the shader onto one."));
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
            if (const auto path = pickFile(AudioClip::kFileFilter, tr("Choose the track")); !path.empty()) loadTrack(path);
        });
    };
    mMeterPanel.onChoose = [this](const std::string& name) { showSelection(name, nullptr); };
    mTimelinePanel->onMusicWindow = [this] { mShowMusic = !mShowMusic; };
    mMidiMappingPanel = std::make_unique<MidiMappingPanel>();
    mEffectRackPanel  = std::make_unique<EffectRackPanel>();
    PluginInstall::later = [this](std::function<void()> what) { later(std::move(what)); };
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
        trLater("Toggle Plugin Manager"), "Ctrl+Shift+X",
        [this]() { mShowPluginManager = !mShowPluginManager; }, {}
    });
    CommandPalette::instance().registerCommand({
        trLater("Toggle Community Browser"), trLater("Community plugins from GitHub"),
        [this]() {
            mShowCommunityBrowser = !mShowCommunityBrowser;
            if (mShowCommunityBrowser && mCommunityBrowserPanel) {
                mCommunityBrowserPanel->requestRefresh();
            }
        }
    });
    CommandPalette::instance().registerCommand({
        trLater("Toggle Plugin Errors"), "Ctrl+Shift+E",
        [this]() { mShowPluginErrors = !mShowPluginErrors; }, {}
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
    // En pause, les pistes ne posent rien : le fondu garde alors toute la scène.
    mPerformanceModePanel->isDriven = [this](const std::string& node, const std::string& port) { return mPlaying && mTakes->isAutomated({node, port}); };
    mTakes->onPanic = [this](bool all) { panic(all); };
    mTakes->onKey = [this](int key) { mEffectRackPanel->pressKey(key); };
    mTakes->onEnd = [this] {
        std::string names;
        for (const auto& name : mTakes->getMissing()) names += (names.empty() ? "" : ", ") + name;
        if (!names.empty()) ToastSystem::instance().toast(trWith("The take moves \"{}\", which is not in this project", names), ToastSeverity::Warning, 6.0f);
    };
    mTakesMenu = std::make_unique<TakesMenu>(*mTakes);
    mTakesMenu->onPlay = [this](const std::string& file) { playTake(file); };
    mTakesMenu->onVideo = [this](const std::string& file) { if (const auto take = readTake(file)) mExportDialog.open(take); };
    mTakesMenu->onTracks = [this](const std::string& file) { takeToTracks(file); };
    mTimelinePanel->setTakes(mTakes.get(), mTakesMenu.get());
    mExporter.onTake = [this](const Take& take) { mTakes->play(take); };
    mSharedShow = std::make_unique<SharedShow>(*mPerformanceModePanel);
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
    mChannel = std::make_unique<assistant::Channel>(UserPaths::settingsDir() / "assistant");
    mNetworkPanel->watch(*mChannel);
    LightsPanel::Host lights;
    lights.lua = &mLua;
    lights.later = [this](std::function<void()> what) { later(std::move(what)); };
    lights.openFile = [this](const char* filter, const char* title) { return pickFile(filter, title); };
    lights.saveFile = [this](const char* filter, const char* title, const char* name) { return pickSaveFile(filter, title, name); };
    lights.select = [this](const std::string& node) { showSelection(node, nullptr); };
    lights.selected = [this] { return mNodeEditorPanel->getSelectedNodeName(); };
    mLightsPanel.setHost(std::move(lights));
    const auto toPads = [this](const std::vector<std::string>& actions) { return mPerformanceModePanel->putOnFreePads(actions); };
    mLightsPanel.getDesk().toPads = toPads;
    mPerformanceModePanel->getLightDesk().toPads = toPads;
    const auto isOnPad = [this](const std::string& action) { return mPerformanceModePanel->isOnPad(action); };
    mLightsPanel.getDesk().isOnPad = isOnPad;
    mPerformanceModePanel->getLightDesk().isOnPad = isOnPad;
    LightRig::instance().onRenamed = [this](const std::string& from, const std::string& to) {
        mPerformanceModePanel->renameLook(from, to);
        for (auto& event : mTimelinePanel->getAutomation().triggerEvents) LightRig::renameInAction(event.action, from, to);
        for (auto& cue : Score::instance().cues) LightRig::renameInAction(cue.action, from, to);
    };
    LightConsent::instance().onPanel = [this] { lightsShown() = true; };
    LightConsent::instance().onBoxes = [this] {
        lightsShown() = true;
        mLightsPanel.show(LightsPanel::Tab::boxes);
    };
    mTools = std::make_unique<assistant::Tools>(*this, mLua, *mChannel);
    mChannel->run = [this](assistant::Call call) { mTools->run(std::move(call)); };
    mAssistant = std::make_unique<assistant::Assistant>(*this, *mChannel, *mTools, UserPaths::settingsDir() / "assistant");
    AssistantPanel::Host host;
    host.showPanel = [this](const std::string& name) {
        const bool drawn = !mPerformanceMode || name == "Lights" || name == "Assistant" || name == "Gallery" || !panelSwitches().contains(name);
        if (!drawn) ToastSystem::instance().toast(tr("Leave Performance mode first (F5)"), ToastSeverity::Info, 4.0f);
        else if (!bringForward(name)) ToastSystem::instance().toast(trWith("There is no panel called {}", name), ToastSeverity::Warning, 4.0f);
    };
    host.showNode = [this](const std::string& name) {
        if (!Animator::instance()->getRegisteredNode(name)) {
            ToastSystem::instance().toast(trWith("There is no node called {}", name), ToastSeverity::Warning, 4.0f);
            return;
        }
        bringForward("Node Editor");
        mNodeEditorPanel->selectNodeFromExternal(name);
    };
    host.showPage = [this](const std::string& page, const std::string& section) {
        if (mDocumentationPanel.show(page, section)) bringForward("Documentation");
        else ToastSystem::instance().toast(trWith("The documentation has no page called {}", page), ToastSeverity::Warning, 4.0f);
    };
    host.settings = [this] {
        if (mPerformanceMode) ToastSystem::instance().toast(tr("Leave Performance mode first (F5)"), ToastSeverity::Info, 4.0f);
        else mShowSettings = mSettingsAtAssistant = true;
    };
    host.later = [this](std::function<void()> what) { later(std::move(what)); };
    mAssistantPanel = std::make_unique<AssistantPanel>(*mAssistant, *mTools, std::move(host));
    mAssistantSetUp = std::make_unique<AssistantSetUp>(*mAssistant, *mChannel);
    mAssistantSetUp->chooseProgram = [this] {
#ifdef _WIN32
        static const char* const kPrograms = "Programs (*.exe)\0*.exe\0";
#else
        static const char* const kPrograms = "All files (*)\0*\0";
#endif
        return openFileDialog(mEngine->getSDLWindow(), kPrograms, tr("Choose the program that answers"));
    };
    mDocumentationPanel.library = [this]() -> const assistant::Documentation& { return mTools->documentation(); };

    openSession();
    mAutomationEngine     = std::make_unique<AutomationEngine>(&mTimelinePanel->getAutomation());
    // Ce que la souris tient se pose d'abord, et un geste d'avant la prise en cours la termine : ils deviennent le geste à annuler.
    CommandManager::instance().beforeStep = [this](std::uint64_t command) {
        mTimelinePanel->endDrag();
        if (auto* gizmo = mViewportPanel->getGizmo()) gizmo->settle();
        if (mTimelinePanel->isRecording() && command <= mTimelinePanel->commandBefore()) mTimelinePanel->stopRecording();
    };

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
    Language::instance().find(UserPaths::programFile().parent_path() / "resources" / "lang");
    applyLanguage();

    placeWindow(mEngine->getSDLWindow(), SettingsManager::instance().get());

    // Load studio chord system (provides ChordSystem global for triggers/quick access)
    mLua.safe_script("require 'studio_chord'", sol::script_pass_on_error);

    // Install Studio Debugger (programmatic testing interface)
    Debugger::install(mLua, this);
    TestHooks::install(mLua, this);
    ShowConsole::install(mLua, *this);
    NetworkConsole::install(mLua, *this);

    // Wire inspector to node editor selection + viewport sync
    mNodeEditorPanel->setBetweenFrames([this](std::function<void()> action) { mBetweenFrames.push_back(std::move(action)); });
    mNodeEditorPanel->onPresetSaved = [this](const std::string& name) { mPresetBrowserPanel->forget(name); };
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
    mInspectorPanel->setChooseFileCallback([this](const char* filter) { return pickFile(filter, tr("Choose a file")); });
    mCompositorStackPanel->setDeleteCallback(deleteNode);
    mCompositorStackPanel->setCreateCallback([this](const std::string& effect) {
        later([this, effect] {
            const nlohmann::json saved = {{"params", {{"compositor", effect}}}};
            CommandManager::instance().execute(std::make_unique<CreateNodeCommand>(
                "PostProcessNode", Animator::instance()->uniqueNodeName(effect), mLua, saved));
        });
    });

    // Wire viewport callbacks for scene object creation and FX application
    if (mViewportPanel) {
        mViewportPanel->setCreateSceneObjectCallback([this](const std::string& meshFile, float x, float y, float z) {
            later([this, meshFile, x, y, z] {
                CommandManager::instance().execute(addNode("SceneObjectNode", generateSceneObjectName(meshFile, Animator::instance()), mLua,
                    {{"params", {{"mesh_file", meshFile}}}, {"ports", {{"position.x", x}, {"position.y", y}, {"position.z", z}}}}));
            });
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
    later([this, type, value, object, then = std::move(then)] {
        const auto name = addContentNow(type, value, object);
        if (then && !name.empty()) then(name);
    });
}

std::string StudioApp::addContentNow(const std::string& type, const std::string& value, const std::string& object) {
    static const std::map<std::string, std::string> settings = {
        {"SceneObjectNode", "mesh_file"}, {"TextureNode", "texture"}, {"MaterialNode", "material"},
        {"ParticleNode", "template"}, {"PostProcessNode", "compositor"}, {"TheoraClipNode", "filename"}};
    auto* animator = Animator::instance();
    if (!animator || !NodeTypeRegistry::instance().getType(type)) return {};
    nlohmann::json params = nlohmann::json::object();
    std::string base = value.empty() ? type : type == "TheoraClipNode" || MeshImporter::isModelFile(value) ? std::filesystem::path(value).stem().string() : value;
    if (type == "ShaderFxNode" && !value.empty()) {
        const std::filesystem::path file(value);
        const bool pixels = file.extension() == ".frag";
        params = {{"vert_shader", pixels ? "passthrough.vert" : value}, {"frag_shader", pixels ? value : "passthrough.frag"}};
        base = "Shader_" + file.stem().string();
    } else if (const auto it = settings.find(type); it != settings.end() && !value.empty()) {
        params[it->second] = value;
    }
    if (type != "SceneObjectNode") base += ".mesh";
    const std::string name = generateSceneObjectName(base, animator);
    auto steps = std::make_unique<CompoundCommand>(trWith("Add {}", name));
    nlohmann::json saved = {{"params", params}};
    // Ce qui agit sur un objet vit dans la scène de cet objet, à l'écran ou non.
    if (const auto* worn = object.empty() ? nullptr : animator->getRegisteredNode(object)) saved["scene"] = worn->getStage() ? worn->getStage()->getName() : std::string();
    steps->add(addNode(type, name, mLua, std::move(saved)));
    // Une vidéo habille l'objet ; le reste agit sur lui.
    if (!object.empty()) steps->add(type == "TheoraClipNode" ? std::make_unique<CreateLinkCommand>(name, "material_ready", object, "material_source")
                                                             : std::make_unique<CreateLinkCommand>(object, "entity", name, "entity"));
    CommandManager::instance().execute(std::move(steps));
    return animator->getRegisteredNode(name) ? name : std::string();
}

// Un nœud va être détruit : tout ce qui le désigne dans l'interface doit l'oublier.
void StudioApp::followRename(const std::string& from, const std::string& to) {
    const bool shown = mNodeEditorPanel->getSelectedNodeName() == from;
    for (auto* object : Animator::instance()->nodesOf<SceneObjectNode>())
        if (auto* carrier = object->getParamSpec()->getParam("parent_node"); carrier->stringVal == from) carrier->stringVal = to;
    mNodeEditorPanel->renameNode(from, to);
    mTimelinePanel->renameNode(from, to);
    mInspectorPanel->renameNode(from, to);
    mTakes->renameNode(from, to);
    mPerformanceModePanel->renameNode(from, to);
    mEffectRackPanel->renameNode(from, to);
    mCompositorStackPanel->renameNode(from, to);
    mLearnPanel->renameNode(from, to);
    mSerializer.renameNode(from, to);
    if (auto& desk = light::Desk::instance(); desk.located == from) desk.located = to;
    LightLooks::instance().renameNode(from, to);
    Stages::instance().rename(from, to);
    Score::instance().renameNode(from, to);
    mChordFade.renameNode(from, to);
    PresetLoader::renameNode(from, to);
    // Un code Lua ou un nœud de plugin garde le nom de ses objets : il les relit.
    for (auto* node : Animator::instance()->nodesOf<LuaAnimationNode>()) node->onLinkChanged();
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
    if (mInspectorPanel) mInspectorPanel->forgetNode(name);
    if (mLearnPanel) mLearnPanel->forgetNode(name);
    if (mEffectRackPanel) mEffectRackPanel->forgetNode(name);
    if (light::Desk::instance().located == name) LightRig::instance().stopLocating();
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
            auto command = std::make_unique<ApplyGraphCommand>(add ? tr("Add nodes") : tr("Apply scene"), content, add, mLua);
            auto* applied = command.get();
            CommandManager::instance().execute(std::move(command));
            if (const auto missing = applied->problems().size())
                ToastSystem::instance().toast(trCounted(static_cast<long long>(missing), "%d item could not be restored", "%d items could not be restored"), ToastSeverity::Warning, 6.0f);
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
        ScoreTrack::edit(tr("Write the score"), [&](Score& all) { all = written; });
    };

    // bbfx.output.applyTemplate(outputs) : remplace les sorties. Annulable.
    output["applyTemplate"] = [this](const sol::object& outputs) {
        auto content = luaToJson(outputs);
        if (content.is_object() && content.contains("slots")) content = nlohmann::json(content["slots"]);
        if (content.is_object() && content.empty()) content = nlohmann::json::array();
        if (!content.is_array()) throw std::runtime_error("a list of outputs is expected");
        for (std::size_t i = 0; i < content.size(); ++i) {
            const auto refuse = [&](const std::string& why) { throw std::runtime_error("output " + std::to_string(i + 1) + ": " + why); };
            if (!content[i].is_object()) refuse(tr("a table is expected"));
            try {
                OutputSlot trial;
                trial.fromJson(content[i]);
                if (trial.width < 1 || trial.height < 1 || trial.width > 16384 || trial.height > 16384) refuse(tr("impossible size"));
            } catch (const nlohmann::json::exception& e) {
                refuse(e.what());
            }
        }
        mBetweenFrames.push_back([this, content]() mutable {
            auto* manager = mEngine->getOutputManager();
            if (!manager) return;
            // Le numéro d'une zone ne vaut que dans son projet : un modèle garde celle que la sortie montre déjà, et n'en prend pas d'autre.
            for (auto& one : content) {
                const auto* slot = manager->getSlot(one.value("id", -1));
                if (one.contains("zoneId") && (!slot || one["zoneId"] != slot->zoneId)) one["zoneId"] = -1;
            }
            CommandManager::instance().execute(std::make_unique<ApplyOutputsCommand>(tr("Apply outputs"), manager->toJson(), content,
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
    CommandManager::instance().beforeStep = nullptr;
    if (mTestEngine) {
        ImGuiTestEngine_Stop(mTestEngine);
    }
    closeSession();
    CommandManager::instance().clear();        // des commandes gardent des fonctions Lua : elles partent avant lui
    mAssistant->close();
    mChannel->close();
    mTools->release();
    Cameras::instance().shutdown();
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
    io.ConfigWindowsMoveFromTitleBarOnly = true;        // tirer une image clé ou une poignée ne déplace pas un panneau détaché
    mLayoutFile = UserPaths::settingsFile("imgui.ini").string();
    io.IniFilename = mLayoutFile.c_str();   // disposition des panneaux
    ImFont* font = io.Fonts->AddFontDefaultVector();       // nette à toutes les tailles
    // Elle s'arrête aux lettres d'Europe de l'Ouest : « œ », « ’ », « … » et les tirets viennent d'une autre.
    ImFontConfig more;
    more.MergeMode = true;
    more.Flags |= ImFontFlags_NoLoadError;
    io.Fonts->AddFontFromFileTTF("resources/pack/fonts/SpaceGrotesk.ttf", 0.0f, &more);
    font->AddRemapChar(0x00A0, ' ');        // espace insécable : ne coupe jamais une ligne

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
    ImGui::TextUnformatted(tr("BBFx is getting your graphics card ready."));
    ImGui::TextDisabled(tr("Only once: from a few seconds to two minutes, depending on the PC. Leave this window open."));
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
    light::DmxUniverses::instance().setRoutes(SettingsManager::instance().get().lightRoutes);
    applyCommandPort();
    applyChannel();

    // Un script de scène ou un export ne demandent que leurs propres programmes.
    if (mInitialScript.empty() && !mRenderRequest && !FirstStart::isDone()) prepareGraphics();

    // À l'export, personne n'est aux commandes : un show joué en direct peut alors se donner une partition.
    mLua["bbfx"]["unattended"] = mRenderRequest.has_value();
    // Avant toute ouverture : le premier projet ouvert ou enregistré réécrit cette liste.
    mRecentProjects = SettingsManager::instance().get().recentProjects;
    // Scène d'accueil : elle n'a pas de nom et ne devient pas « le dernier projet ».
    const auto openHome = [this] {
        std::string scene = "lua/demos/projects/demo_studio_base.bbfx-project";
        if (!std::filesystem::exists(scene)) scene = "data/templates/default.bbfx-project";
        if (!std::filesystem::exists(scene)) return;
        std::cout << "[Studio] Loading startup scene: " << scene << std::endl;
        openDocument(scene);
    };
    // --demo, --show et --render donnent aussi le nom d'un contenu livré : il s'ouvre à la place du projet.
    if (!mInitialDemo.empty()) {
        const std::string script = deliveredScript(mInitialDemo);
        const bool opened = !script.empty() && openSceneScript(script, mInitialDemo);
        if (script.empty()) {
            std::cerr << "[Studio] No show and no demo is called " << mInitialDemo << std::endl;
            ToastSystem::instance().toast(trWith("No show and no demo is called {}", mInitialDemo), ToastSeverity::Error, 8.0f);
        }
        if (!opened && mRenderRequest) requestQuit(1);
        else if (!opened) openHome();
        if (opened && mPlayAtStart) {
            mPerformanceMode = true;
            Transport::instance().rewind();
            Transport::instance().setPaused(false);
        }
    } else
    // Load project: --default/--reset → template, else last saved project, else template
    {
        const auto& settings = SettingsManager::instance().get();
        const std::string lastPath = mInitialProject.empty() ? settings.lastProjectPath : mInitialProject;
        std::error_code ec;
        if (mRenderRequest && !std::filesystem::exists(lastPath, ec))
            std::cerr << "[Studio] --render: project not found: " << lastPath << std::endl;
        if (!lastPath.empty() && !std::filesystem::exists(lastPath, ec) && (!mInitialProject.empty() || !mForceDefault))
            ToastSystem::instance().toast(trWith("Project not found: {}", lastPath), ToastSeverity::Error, 8.0f);
        const bool reopen = !mForceDefault && !lastPath.empty() && std::filesystem::exists(lastPath, ec);
        if (reopen) std::cout << "[Studio] Loading project: " << lastPath << std::endl;
        if (!reopen || !loadProject(lastPath)) {
            if (mRenderRequest) {       // ni la vidéo d'une autre scène, ni un code de réussite
                mRenderRequest.reset();
                requestQuit(1);
            } else openHome();
        }
    }
    mSceneReady = true;
    updateTitle();
    openGalleryAtStart();
    if (const auto& kept = SettingsManager::instance().getDamaged(); !kept.empty())
        ToastSystem::instance().toast(trWith("Your settings could not be read: BBFx starts with the usual ones. The old file is kept: {}", kept), ToastSeverity::Error, 12.0f);
    for (const auto& name : SettingsManager::instance().getProblems())
        ToastSystem::instance().toast(trWith("The setting \"{}\" could not be read: it is back to its usual value", name), ToastSeverity::Warning, 10.0f);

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
        // Ce que demande un programme d'IA se fait ici : créer et supprimer des nœuds y est permis.
        mChannel->poll();
        mTools->update();
        mAssistant->update();
        TestHooks::runFrame(mLua);
        // Un export, une partie rejouée et l'ouverture d'un projet lisent tout sur place ; le reste arrive sans arrêter l'image.
        mOpening = mOpening && (mSettling > 0 || Stages::instance().isWarming());
        Preload::instance().setAtOnce(mOpening || mEngine->isOfflineMode() || mRenderRequest.has_value());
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
        tellTrack();
        // La setlist avance panneau fermé et en mode Performance aussi.
        if (time && !mTimelinePanel->isPaused()) {
            const double dt = mExporter.isExporting() ? mEngine->getOfflineDt() : std::min(0.1f, ImGui::GetIO().DeltaTime);
            mSetEditorPanel->update(dt * time->getBPM() / 60.0);
        }

        // ── Animation DAG ─────────────────────────────────────────────────────
        followDetectedTempo();
        if (time) {
            playFrame(*time);
            TempoManager::instance().update();
        }
        mPerformanceModePanel->update(time ? time->getBeat() : 0.0f, mPlayedBeats);
        Sound::instance().update(time ? time->getOutputs().at("dt")->getValue() : 0.0f);
        if (animator) DmxTapeNode::begin();
        light::DmxUniverses::instance().begin();
        if (animator) animator->renderOneFrame();
        light::DmxUniverses::instance().end();
        LightConsent::instance().follow();
        Cameras::instance().update();
        mCameraConsent.follow(mPerformanceMode, mExporter.isExporting() || mRenderRequest.has_value() || (time && time->getFixedStep() > 0.0f));
        if (time) ShowCamera::instance().update(mPlaying, mPerformanceMode || mExporter.isExporting(), time->getOutputs().at("dt")->getValue());

        // Les créations et suppressions demandées par les scripts d'essai passent au début de
        // la boucle : demandées à l'image N, elles sont visibles à l'image N+1.

        if (time) mEngine->advanceEffects(time->getOutputs().at("dt")->getValue());

        // ── OGRE: render to RenderTexture ─────────────────────────────────────
        // Le public (sortie, spectacle, export) reçoit l'image sans les repères de l'éditeur ; la photo de l'assistant aussi.
        const bool editing = !mPerformanceMode && !mExporter.isExporting();
        // Des lampes qui suivent l'image du spectacle comptent comme un public : la grille ne doit pas les allumer.
        const bool read = animator && std::ranges::any_of(animator->nodesOf<PictureLightsNode>(), [](const PictureLightsNode* node) { return node->readsShow(); });
        const bool audience = mEngine->hasAudience() || read || mTools->photographer().wantsShow();
        mEngine->showEditorAids(editing && !audience);
        mViewportPanel->updateOgreRender();
        mExporter.captureFrame(*mEngine);
        tickRender();

        // ── Output windows: render to each projector (v3.4 Lot A) ────────────
        mEngine->updateOutputTarget();
        mTools->photographer().showDrawn(*mEngine);
        if (read) for (auto* node : animator->nodesOf<PictureLightsNode>()) if (node->readsShow()) node->readShown(mEngine->getShownImage());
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

    if (mExporter.isExporting()) mExporter.stop(*mEngine);      // ni film à moitié écrit, ni son laissé à côté
    LightConsent::instance().reset();       // les vraies lampes s'éteignent avant que BBFx se taise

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

void StudioApp::followAtStart(const std::string& link) {
    mLinkAtStart = true;
    DeepLinkHandler::instance().handle(DeepLinkHandler::parse(link));
}

void StudioApp::openGalleryAtStart() {
    auto& gallery = mShowRoom.getGallery();
    gallery.openAtStart = SettingsManager::instance().get().galleryAtStart;
    if (mShowcaseAtStart) {
        while (gallery.getContents().isRead() == false) gallery.update(0.0f);
        mShowRoom.showcase();
        return;
    }
    const bool asked = !mInitialScript.empty() || !mInitialDemo.empty() || !mInitialProject.empty() || mRenderRequest || mForceDefault || mLinkAtStart;
    if (gallery.openAtStart && !asked && !mShowRecoveryDialog) gallery.show(true);
}

void StudioApp::setFullScreen(bool on) {
    if (on == mFullScreen) return;
    mFullScreen = on;
    if (!SDL_SetWindowFullscreen(mEngine->getSDLWindow(), on)) std::cerr << "[Studio] Full screen: " << SDL_GetError() << std::endl;
}

std::map<std::string, bool*> StudioApp::panelSwitches() {
    return {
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
        {"Documentation", &mShowDocumentation}, {"Assistant", mPerformanceMode ? &mShowAssistantLive : &mShowAssistant}, {"Gamepad", &mShowGamepadPanel}, {"Network", &mShowNetworkPanel}, {"Lights", &lightsShown()}, {"About", &mShowAbout}, {"Shortcuts", &mShowShortcuts}, {"Settings", &mShowSettings}};
}

bool StudioApp::showPanel(const std::string& name, bool on) {
    if (name == "Gallery") {
        mShowRoom.getGallery().show(on);
        return true;
    }
    const auto panels = panelSwitches();
    const auto it = panels.find(name);
    if (it == panels.end()) return false;
    *it->second = on;
    if (name == "Learn Panel" && mLearnPanel) mLearnPanel->setVisible(on);
    return true;
}

std::string StudioApp::windowOf(const std::string& panel) {
    static const std::map<std::string, std::string> kTitles = {{"Preset Browser", "Presets"}, {"Learn Panel", "Learn Bindings"}, {"Gamepad", "Gamepad##gp_panel"}, {"Plugin Errors", "Plugin Errors##pmgr_err"},
        {"Plugin Manager", "Plugin Manager##v35"}, {"Community Browser", "Community Browser##v35"}, {"Author Profile", "AuthorProfile"}, {"About", "About BBFx Studio"}, {"Shortcuts", "Keyboard Shortcuts"}};
    const auto it = kTitles.find(panel);
    return it == kTitles.end() ? panel : it->second;
}

bool StudioApp::bringForward(const std::string& name) {
    if (!showPanel(name, true)) return false;
    later([title = windowOf(name)] { ImGui::SetWindowFocus(title.c_str()); });
    return true;
}

void StudioApp::playFrame(RootTimeNode& time) {
    const LightRig::Acting acting(LightRig::By::score);      // ce qui se joue ici n'est pas le geste d'une personne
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
    mPlayedBeats = step && !held ? static_cast<float>(step->travelled) : 0.0f;
    const bool placed = transport.takePlaced();
    mTakes->listen(step, moved || placed, seconds);
    LightRig::instance().advance(passed);
    if (placed || moved || started) {
        mScoreRunner.place(held.value_or(now));
        std::vector<std::pair<double, std::string>> lights;
        for (const auto& top : mScoreRunner.getTops()) if (LightRig::isAction(top.action)) lights.emplace_back(top.beat, top.action);
        for (const auto& event : mTimelinePanel->getAutomation().triggerEvents) if (LightRig::isAction(event.action)) lights.emplace_back(event.beat, event.action);
        std::ranges::stable_sort(lights, {}, &std::pair<double, std::string>::first);
        if (!lights.empty()) LightRig::instance().place(lights, held.value_or(now));
        if (!mExporter.isExporting()) LightRig::instance().setAside(false);
        mTakes->restage();
    }
    if (!leadIn) mTakes->replay(step, seconds);
    if (!step) {
        // En pause : l'image montre les pistes à l'endroit où la tête est amenée, et ce qu'on y retouche.
        if (mAutomationEngine && !held) {
            const bool here = now == mShownBeat;
            mAutomationEngine->evaluate(static_cast<float>(mShownBeat = now), Animator::instance(), here);
        }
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
    if (++mRenderWait < 30 || music.isLoading()) return;
    if (!music.getPath().empty() && !music.isReady()) std::cerr << "[Render] The track is missing: " << music.getPath() << std::endl;
    const auto& wanted = *mRenderRequest;
    const auto& score = Score::instance();
    const auto kind = kindOf(wanted.target);
    if (kind == ".mov" || kind == ".mkv" || kind == ".avi" || kind == ".webm" || kind == ".ogv") {
        std::cerr << "[Render] BBFx writes .mp4 films, or a folder of images: " << wanted.target << std::endl;
        mRenderRequest.reset();
        return requestQuit(1);
    }
    ShowExporter::Job job{wanted.target, kind == ".mp4", wanted.width, wanted.height, wanted.fps};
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
        const double bpm = RootTimeNode::instance()->getBPM(), end = ExportDialog::showEnd();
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
    if (tracks.any) {
        mTimelinePanel->setTracks(tr("Turn a take into tracks"), std::move(tracks.lanes), std::move(tracks.events));
        ToastSystem::instance().toast(tr("The take is now in the timeline: Ctrl+Z puts back the tracks from before"), ToastSeverity::Info, 5.0f);
    } else tracks.notes.insert(tracks.notes.begin(), tr("Nothing in this take becomes a track."));
    std::string notes;      // un seul message : plusieurs se chasseraient
    for (const auto& note : tracks.notes) notes += (notes.empty() ? "" : "\n") + note;
    if (!notes.empty()) ToastSystem::instance().toast(notes, ToastSeverity::Warning, 7.0f);
}

void StudioApp::loadTrack(const std::string& path) {
    auto& music = Music::instance();
    const auto before = music.toJson();
    nlohmann::json after = before.is_object() ? before : nlohmann::json::object();
    after["path"] = path;
    after.erase("sha256");
    after.erase("grid");            // la grille corrigée était celle de l'ancien morceau
    CommandManager::instance().execute(std::make_unique<LambdaCommand>(trWith("Load {}", std::filesystem::path(path).filename().string()),
        [after] { Music::instance().fromJson(after); }, [before] { Music::instance().fromJson(before); }));
    mTrackAsked = music.getPath();
}

/// Le morceau choisi à la main est là, ou ne se lit pas : le dire une fois.
void StudioApp::tellTrack() {
    if (mTrackAsked.empty()) return;
    const auto& music = Music::instance();
    if (music.getPath() == mTrackAsked) {       // sinon, un autre a pris sa place
        if (!music.getError().empty()) ToastSystem::instance().toast(music.getError(), ToastSeverity::Warning, 8.0f);
        else if (music.isReady()) ToastSystem::instance().toast(trWith("{} is loaded. Space: play or pause. The Music panel is in the Connect menu.", std::filesystem::path(mTrackAsked).filename().string()), ToastSeverity::Info, 6.0f);
        else return;
    }
    mTrackAsked.clear();
}

void StudioApp::addVideo(const std::string& path) {
    // L'objet et le projet du dépôt : une conversion dure, on a pu changer des deux entre-temps.
    const auto play = [this, object = chosenObject(), opening = mOpenings](const std::string& video) {
        if (opening != mOpenings) return;       // autre projet : la vidéo attend dans la bibliothèque
        addContent("TheoraClipNode", video, Animator::instance()->getRegisteredNode(object) ? object : "");
    };
    if (VideoImport::isReady(path)) { play(path); return; }
    try {
        VideoImport::instance().add(path, [this, play](const std::string& video) {
            mAssetBrowserPanel->refresh();
            play(video);
        });
        ToastSystem::instance().toast(trWith("Converting {}... You can go on working.", std::filesystem::path(path).filename().string()), ToastSeverity::Info, 5.0f);
    } catch (const std::exception& e) {
        ToastSystem::instance().toast(e.what(), ToastSeverity::Error, 15.0f);
    }
}

void StudioApp::addScene(const std::string& path) {
    mBetweenFrames.push_back([this, path] {
        try {
            std::ifstream file(path);
            if (!file) throw std::runtime_error(tr("the file cannot be read"));
            std::vector<std::string> problems;
            const auto name = addSceneFile(nlohmann::json::parse(file), mLua, &problems);
            for (const auto& problem : problems) ToastSystem::instance().toast(problem, ToastSeverity::Warning, 8.0f);
            showSelection(name, nullptr);
        } catch (const std::exception& e) {
            ToastSystem::instance().toast(trWith("Cannot add the scene {}: {}", path, e.what()), ToastSeverity::Error, 8.0f);
        }
    });
}

std::string StudioApp::asFileName(std::string name) {
    for (char& c : name)
        if (static_cast<unsigned char>(c) < 32 || std::string_view("\\/:*?\"<>|").find(c) != std::string_view::npos) c = '-';
    while (!name.empty() && (name.back() == ' ' || name.back() == '.')) name.pop_back();
    return name.empty() ? "scene" : name;
}

/// Écrit le texte à côté, puis le met en place : un échec laisse le fichier d'avant intact. Le résultat se dit à l'écran.
static void writeWhole(const std::string& path, const std::string& text, const char* done) {
    if (UserPaths::writeWhole(path, text)) ToastSystem::instance().toast(trWith(done, path), ToastSeverity::Info, 4.0f);
    else ToastSystem::instance().toast(trWith("Cannot write {}", path), ToastSeverity::Error, 8.0f);
}

void StudioApp::saveScene(const std::string& scene) {
    static const char* filter = "BBFx Scene (*.bbfx-scene)\0*.bbfx-scene\0All Files\0*.*\0";
    auto path = pickSaveFile(filter, tr("Save the scene"), (UserPaths::documentsDir("scenes") / (asFileName(scene) + ".bbfx-scene")).string().c_str());
    if (path.empty()) return;
    if (std::filesystem::path(path).extension().empty()) path += ".bbfx-scene";
    writeWhole(path, captureSceneFile(scene).dump(2, ' ', false, nlohmann::json::error_handler_t::replace), trLater("Scene saved: {}"));      // composée avant de toucher au fichier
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
    auto* outputs = mEngine->getOutputManager();
    const auto before = outputs->getProjection();       // la mire ne change rien avant le quatrième clic
    mWarpWizard.handleMouseClick(x, y);
    if (mWarpWizard.getState() != WarpWizardState::DONE) return;
    CommandManager::instance().execute(std::make_unique<LambdaCommand>(tr("Warp Calibration"),
        [outputs, now = outputs->getProjection()] { outputs->setProjection(now); },
        [outputs, before] { outputs->setProjection(before); }));
    ToastSystem::instance().toast(tr("Warp calibration complete"));
    mWarpWizard = WarpWizard{};
}

void StudioApp::handleEvent(const SDL_Event& evt) {
    // ImGui gets first dibs on all events
    ImGui_ImplSDL3_ProcessEvent(&evt);
    AudioCapture::noteEvent(evt);
    Music::instance().getPlayer().noteEvent(evt);
    ImGuiIO& io = ImGui::GetIO();

#ifndef _WIN32
    // La fenêtre d'une sortie est alors à SDL : ses clics rejoignent les autres (voir OutputManager::noteInput).
    if (const bool escape = evt.type == SDL_EVENT_KEY_DOWN && evt.key.key == SDLK_ESCAPE;
        escape || (evt.type == SDL_EVENT_MOUSE_BUTTON_DOWN && evt.button.button == SDL_BUTTON_LEFT))
        mEngine->getOutputManager()->noteInput(SDL_GetWindowFromID(escape ? evt.key.windowID : evt.button.windowID), escape,
                                               escape ? 0 : static_cast<int>(evt.button.x), escape ? 0 : static_cast<int>(evt.button.y));
    // Fermée par le bureau : la sortie est masquée, comme sous Windows.
    if (evt.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) mEngine->getOutputManager()->noteClosed(SDL_GetWindowFromID(evt.window.windowID));
#endif

    // Fermeture : la croix de la fenêtre principale, Alt+F4 ou la fin de la session du bureau.
    if (evt.type == SDL_EVENT_QUIT ||
        (evt.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED &&
         evt.window.windowID == SDL_GetWindowID(mEngine->getSDLWindow()))) {
        if (!isAskingToLeave()) requestExit();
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

    if (evt.type == SDL_EVENT_DROP_FILE && evt.drop.data) openDropped(evt.drop.data);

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

void StudioApp::openDropped(const std::string& path) {
    const auto say = [](const std::string& text) { ToastSystem::instance().toast(text, ToastSeverity::Warning, 6.0f); };
    if (mExporter.isExporting()) return say(tr("A film is being exported: drop this file again once it is done"));
    if (isAskingToLeave() || ImGui::GetTopMostPopupModal()) return say(tr("Answer the question on the screen first, then drop the file again"));
    const std::string kind = kindOf(path), name = std::filesystem::path(path).filename().string();
    auto& gallery = mShowRoom.getGallery();
    const bool welcoming = gallery.isShown();
    if (welcoming && AudioClip::isKnown(path)) return mShowRoom.compose(path);      // sur la galerie, un morceau demande son spectacle
    if (kind == ".bbfx-project") requestOpen(path);
    else if (kind == ".lua") {
        const auto result = mLua.safe_script_file(path, sol::script_pass_on_error);
        if (!result.valid()) {
            const sol::error problem = result;
            reportUnopened(name, problem.what());
        }
    } else if (VideoImport::isReady(path) || VideoImport::isForeign(path)) addVideo(path);
    else if (AudioClip::isKnown(path)) loadTrack(path);
    else if (MeshImporter::isModelFile(path)) addContent("SceneObjectNode", path, "");
    else if (kind == ".bbfx-scene") addScene(path);
    else if (kind == ".bbfx-session") playTake(path);
    else if (kind == ".gdtf" || kind == ".mvr" || kind == ".qxf" || kind == ".json") {
        lightsShown() = true;
        mLightsPanel.importSoon(path);
    } else if (kind == ".zip") {
        if (mPerformanceMode) return say(tr("Leave Performance mode first (F5)"));      // sa question n'y est pas dessinée
        PluginInstall::fromZip(path);
    } else return say(trWith("BBFx cannot open {}. It takes music, videos, 3D models and projects.", name));
    if (welcoming) gallery.show(false);         // seulement pour un fichier reconnu
}

void StudioApp::showSelection(const std::string& nodeName, const void* from) {
    if (from != mNodeEditorPanel.get()) mNodeEditorPanel->selectNodeFromExternal(nodeName);
    if (from != mSceneHierarchyPanel.get()) mSceneHierarchyPanel->selectNodeFromExternal(nodeName);
    if (from != mViewportPanel.get()) mViewportPanel->showSelected(nodeName);
    mInspectorPanel->setSelectedNode(nodeName);
    mInspectorPanel->setSelectedNodes(mNodeEditorPanel->getSelectedNodeNames());
}

/// On a écrit dans le champ de saisie depuis qu'il a le clavier : Ctrl+Z et Ctrl+Y sont alors pour lui. Un champ
/// qui a pris le clavier sans qu'on y écrive (une recherche, la console après Entrée) les laisse au projet.
static bool isWriting() {
    const auto* field = ImGui::GetInputTextState(ImGui::GetActiveID());
    return field && field->EditedBefore;
}

/// Pads 1 à 9, puis 10 à 14 sur la rangée du dessous : Q W E R T, ou A Z E R T. -1 pour une autre touche.
static int padOfKey(SDL_Scancode key) {
    static constexpr SDL_Scancode kPads[] = {
        SDL_SCANCODE_1, SDL_SCANCODE_2, SDL_SCANCODE_3, SDL_SCANCODE_4, SDL_SCANCODE_5, SDL_SCANCODE_6, SDL_SCANCODE_7,
        SDL_SCANCODE_8, SDL_SCANCODE_9, SDL_SCANCODE_Q, SDL_SCANCODE_W, SDL_SCANCODE_E, SDL_SCANCODE_R, SDL_SCANCODE_T};
    const auto pad = std::find(std::begin(kPads), std::end(kPads), key);
    return pad == std::end(kPads) ? -1 : static_cast<int>(pad - std::begin(kPads));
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
    if (ctrl && shift && code == SDLK_B) {      // le noir, d'une touche, quoi qu'il y ait à l'écran
        if (!key.repeat) LightRig::instance().byHand("blackout");
        return true;
    }
    if (isAskingToLeave() || ImGui::GetTopMostPopupModal()) return false;   // une question attend sa réponse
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
    // Ces fenêtres et ces panneaux ne se dessinent pas en mode Performance : ils surgiraient en le quittant.
    if (mPerformanceMode) {
        const bool panel = !ctrl && code >= SDLK_F1 && code <= SDLK_F9 && code != SDLK_F5;
        const bool window = ctrl && !shift && (code == SDLK_E || code == SDLK_COMMA);
        const bool tool = ctrl && shift && code < 128 && std::string_view("osnmpxgacel").find(static_cast<char>(code)) != std::string_view::npos;
        if (panel || window || tool) {
            ToastSystem::instance().toast(tr("Leave Performance mode first (F5)"), ToastSeverity::Info, 4.0f);
            return true;
        }
    }
    if (!ctrl) {
        switch (code) {
        case SDLK_F1: mShowDocumentation = true; return true;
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
            else setFullScreen(!mFullScreen);
            return true;
        default: break;
        }
    }
    // Bouton droit tenu dans la vue : avec Ctrl aussi, les touches conduisent la caméra.
    if (ctrl && mViewportPanel->isFpsCaptured()) return false;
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
        case SDLK_I: showAssistant(!isAssistantShown()); return true;
        case SDLK_Q:
            // Dans la timeline, Ctrl+Q cale les images clés.
            if (mShowTimeline && !mPerformanceMode && mTimelinePanel->isFocused()) mTimelinePanel->openQuantize();
            else requestExit();
            return true;
        default: break;
        }
    }

    // 2. Annuler et rétablir : pour le champ de saisie où l'on a écrit, sinon pour le projet.
    if (ctrl && (code == SDLK_Z || code == SDLK_Y) && !(ImGui::GetIO().WantTextInput && isWriting())) {
        if (code == SDLK_Z) CommandManager::instance().undo(); else CommandManager::instance().redo();
        return true;
    }

    // 3. Tout le reste s'écrit dans le champ de saisie, quand il y en a un.
    if (ImGui::GetIO().WantTextInput) return false;
    // Un menu ouvert garde ses touches ; les pads d'un spectacle répondent toujours.
    if (!ImGui::GetCurrentContext()->OpenPopupStack.empty() && !(mPerformanceMode && !ctrl && padOfKey(key.scancode) >= 0)) return false;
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
    case SDLK_D: lightsShown() = !lightsShown(); return true;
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
        return true;
    case SDLK_L:
        mShowLearnPanel = !mShowLearnPanel;
        if (mLearnPanel) mLearnPanel->setVisible(mShowLearnPanel);
        return true;
    default: return false;
    }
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

    // Gestes communs : la timeline répond si elle a le clavier, ou si rien n'est choisi dans le graphe.
    const bool onLink = mShowNodeEditor && nodes.aimsAtLink();
    const bool onTimeline = mShowTimeline && (timeline.isFocused() || (selected.empty() && !onLink));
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
    finishPanels(covered);
    if (mPerformanceMode || covered) mCameraConsent.renderLight(false);
    mTools->draw();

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
    mTools->windowDrawn(w, h);
    Meter::instance().endFrame();
    SDL_GL_SwapWindow(mEngine->getSDLWindow());
}

const std::vector<StudioApp::PanelSwitch>& StudioApp::viewPanels() {
    static const std::vector<PanelSwitch> panels = {
        {"Viewport", nullptr, &StudioApp::mShowViewport}, {"Node Editor", "F7", &StudioApp::mShowNodeEditor},
        {"Inspector", "F3", &StudioApp::mShowInspector}, {"Timeline", "F4", &StudioApp::mShowTimeline},
        {"Music", nullptr, &StudioApp::mShowMusic}, {"Lights", "Ctrl+Shift+D", &StudioApp::mShowLights},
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
        {"Surface Editor", "Ctrl+Shift+S", &StudioApp::mShowSurfaceEditor}, {"Master View", "Ctrl+Shift+M", &StudioApp::mShowMasterView},
        {"Network", "Ctrl+Shift+N", &StudioApp::mShowNetworkPanel},
        {"Look", nullptr, &StudioApp::mShowLook}, {"Performance Meter", nullptr, &StudioApp::mShowMeter}};
    return panels;
}

void StudioApp::listCommands(std::vector<CommandPalette::Command>& list) {
    // La palette est une fenêtre : ce qu'elle lance attend la fin de l'image.
    const auto add = [&](std::string label, const char* detail, std::function<void()> action, std::string shown = "") {
        list.push_back({std::move(label), detail ? detail : "", [this, action = std::move(action)] { mBetweenFrames.push_back(action); }, std::move(shown)});
    };
    add("Gallery", "Ctrl+Shift+H", [this] { mShowRoom.getGallery().show(true); });
    add("Guided Tour", "Help", [this] { mShowRoom.tour(); });
    add("Showcase", "Every show, without end", [this] { mShowRoom.showcase(); });
    for (const auto* one : mShowRoom.getGallery().getContents().of(Content::Kind::Show))
        add("Play " + one->title, "Shows", [this, content = *one] { mShowRoom.play(content); }, trWith("Play {}", one->title));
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
    add("Blackout", "Ctrl+Shift+B", [] { LightRig::instance().byHand("blackout"); });
    add("Send to the lamps", "Lights", [] { LightConsent::instance().press(); });
    for (const auto& look : LightLooks::instance().names()) add("Look " + look, "Lights", [look] { LightRig::instance().byHand("look:" + look); }, trWith("Look {}", Language::instance().partName(look)));
    add("Focus Selected Object", "F", [this] { mViewportPanel->focusSelected(); });
    add("Reset Camera", "Home", [this] { if (auto* camera = mViewportPanel->getCameraController()) camera->resetCamera(); });
    add("Keyboard Shortcuts", "", [this] { mShowShortcuts = true; });
    add("Documentation", "F1", [this] { mShowDocumentation = true; });
    add("About BBFx Studio", "Help", [this] { mShowAbout = true; });
    add("Exit", "Ctrl+Q", [this] { requestExit(); });
    for (const auto* panels : {&viewPanels(), &toolPanels()})
        for (const auto& panel : *panels)
            add(std::string("Toggle ") + panel.name, panel.key, [this, shown = panel.shown] {
                this->*shown = !(this->*shown);
                if (shown == &StudioApp::mShowLearnPanel) mLearnPanel->setVisible(mShowLearnPanel);
            }, trWith("Toggle {}", tr(panel.name)));
    add("Toggle Assistant", "Ctrl+I", [this] { showAssistant(!isAssistantShown()); }, trWith("Toggle {}", tr("Assistant")));
    for (const auto& path : mRecentProjects) add("Open " + path, "Recent project", [this, path] { requestOpen(path); }, trWith("Open {}", path));
    for (const auto& name : ResourceEnumerator::listTemplates()) add("New from " + name, "Template", [this, name] { requestTemplate(name); }, trWith("New from {}", templateTitle(name)));
    for (const auto& name : ResourceEnumerator::listDemos()) add("Open " + name, "Demo", [this, name] { requestDemo(name); }, trWith("Open {}", name));
    for (const auto& name : ResourceEnumerator::listPresets()) add("Add " + name, "Preset", [name] { Debugger::queuePresetForSelection(name); }, trWith("Add {}", name));
    for (const auto& type : NodeTypeRegistry::instance().getTypeNames())
        if (type != "RootTimeNode") add("Add " + type, "Node", [this, type] { addContent(type, ""); }, trWith("Add {}", Language::instance().nodeName(type)));
}

/// Le titre d'un modèle ; le nom de son fichier tant que la galerie ne l'a pas lu.
std::string StudioApp::templateTitle(const std::string& name) const {
    const auto* one = mShowRoom.getGallery().getContents().find(Content::Kind::Template, name);
    return one ? one->title : name;
}

void StudioApp::renderMenuBar() {
    if (!ImGui::BeginMenuBar()) return;

    if (ImGui::BeginMenu(trLabel("File"))) {
        if (ImGui::MenuItem(trLabel("Gallery..."), trKeys("Ctrl+Shift+H"))) mShowRoom.getGallery().show(true);
        ImGui::Separator();
        if (ImGui::MenuItem(trLabel("New"), trKeys("Ctrl+N"))) requestNew();
        if (ImGui::MenuItem(trLabel("Open..."), trKeys("Ctrl+O")))
            if (const auto path = chooseFile(false); !path.empty()) requestOpen(path);
        if (ImGui::BeginMenu(trLabel("New from Template"))) {
            for (const auto& name : ResourceEnumerator::listTemplates())
                if (ImGui::MenuItem((templateTitle(name) + "###" + name).c_str())) requestTemplate(name);
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu(trLabel("Open Show"))) {
            for (const auto* one : mShowRoom.getGallery().getContents().of(Content::Kind::Show))
                if (ImGui::MenuItem(one->title.c_str())) mShowRoom.explain(*one);
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu(trLabel("Technical Examples"))) {
            const auto demos = ResourceEnumerator::listDemos();
            for (const auto& name : demos)
                if (ImGui::MenuItem(name.c_str())) requestDemo(name);
            if (demos.empty()) ImGui::TextDisabled(tr("(no demo builders in lua/demos/projects/)"));
            ImGui::EndMenu();
        }
        if (ImGui::MenuItem(trLabel("Save"), trKeys("Ctrl+S"))) saveCurrent();
        if (ImGui::MenuItem(trLabel("Save As..."))) saveAs();
        if (!mRecovery.autosave.empty() && ImGui::MenuItem(trLabel("Recover Autosave"))) mShowRecoveryDialog = true;
        ImGui::Separator();
        if (ImGui::BeginMenu(trLabel("Recent Projects"))) {
            if (mRecentProjects.empty()) {
                ImGui::TextDisabled(tr("(none)"));
            } else {
                for (auto& p : mRecentProjects) {
                    if (ImGui::MenuItem(p.c_str())) requestOpen(p);
                }
            }
            ImGui::EndMenu();
        }
        ImGui::Separator();
        if (ImGui::MenuItem(trLabel("Export..."))) {
            mExportDialog.open();
        }
        // v3.5 Lot S — plugin authoring exports.
        if (ImGui::BeginMenu(trLabel("Export Plugin"))) {
            if (ImGui::MenuItem(trLabel("Subgraph as Plugin..."))) {
                const auto& selected = mNodeEditorPanel->getSelectedNodeNames();
                mPluginAuthoringDialog->open(PluginAuthoringDialog::Mode::Subgraph,
                    captureScene(selected.empty() ? nullptr : &selected),
                    selected.empty() ? tr("Whole graph (nothing is selected)") : tr("Selection"));
            }
            if (ImGui::MenuItem(trLabel("Scene Preset Plugin...")))
                mPluginAuthoringDialog->open(PluginAuthoringDialog::Mode::Scene,
                    captureScene(), tr("Whole scene"));
            if (ImGui::MenuItem(trLabel("Output Template Plugin...")))
                mPluginAuthoringDialog->open(PluginAuthoringDialog::Mode::OutputTemplate,
                    mEngine->getOutputManager()->toJson(), tr("Outputs"));
            ImGui::EndMenu();
        }
        ImGui::Separator();
        if (ImGui::MenuItem(trLabel("Settings..."))) {
            mShowSettings = true;
        }
        ImGui::Separator();
        if (ImGui::MenuItem(trLabel("Exit"), trKeys("Ctrl+Q"))) requestExit();
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu(trLabel("Edit"))) {
        if (ImGui::MenuItem(trLabel("Undo"), trKeys("Ctrl+Z"), false, CommandManager::instance().canUndo())) {
            CommandManager::instance().undo();
        }
        if (ImGui::MenuItem(trLabel("Redo"), trKeys("Ctrl+Y"), false, CommandManager::instance().canRedo())) {
            CommandManager::instance().redo();
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu(trLabel("View"))) {
        for (const auto& panel : viewPanels()) ImGui::MenuItem(trLabel(panel.name), panel.key ? trKeys(panel.key) : nullptr, &(this->*panel.shown));
        if (mLearnPanel) mLearnPanel->setVisible(mShowLearnPanel);
        // Fenêtre des essais automatiques : pour le développement seulement.
        static const bool sDeveloper = std::getenv("BBFX_DEV") != nullptr;
        if (sDeveloper && mTestEngine && ImGui::MenuItem(trLabel("Test Engine UI"))) ImGuiTestEngine_ShowTestEngineWindows(mTestEngine, nullptr);
        ImGui::Separator();
        // Editor Camera toggle
        bool editorCam = CameraNode::sEditorCameraActive;
        if (ImGui::MenuItem(trLabel("Use Editor Camera"), nullptr, &editorCam)) {
            CameraNode::sEditorCameraActive = editorCam;
            mViewportPanel->setCameraMode(editorCam ? ViewportCameraController::Mode::Editor
                                                    : ViewportCameraController::Mode::DAGDriven);
        }
        ImGui::Separator();
        if (bool shown = isAssistantShown(); ImGui::MenuItem(trLabel("Assistant"), trKeys("Ctrl+I"), &shown)) showAssistant(shown);
        if (ImGui::MenuItem(trLabel("Performance Mode"), "F5", mPerformanceMode)) setPerformanceMode(!mPerformanceMode);
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu(trLabel("Connect"))) {
        ImGui::MenuItem(trLabel("Music"),          nullptr, &mShowMusic);
        ImGui::MenuItem(trLabel("Look"),           nullptr, &mShowLook);
        ImGui::MenuItem(trLabel("Performance Meter"), nullptr, &mShowMeter);
        ImGui::MenuItem(trLabel("MIDI Activity"),  nullptr, &mShowMidiActivity);
        ImGui::MenuItem(trLabel("MIDI Mapping"),   nullptr, &mShowMidiMapping);
        ImGui::MenuItem(trLabel("Effect Rack"),    "F9",    &mShowEffectRack);
        ImGui::Separator();
        ImGui::MenuItem(trLabel("Lights"), trKeys("Ctrl+Shift+D"), &mShowLights);
        ImGui::MenuItem(trLabel("OSC Browser"),    nullptr, &mShowOscBrowser);
        for (const auto& panel : ScriptPanelRegistry::instance().panels())
            if (bool shown = panel.visible; ImGui::MenuItem((panel.title + "###plugin/" + panel.pluginId + "/" + panel.title).c_str(), nullptr, &shown))
                ScriptPanelRegistry::instance().setVisible(panel.pluginId, panel.title, shown);
        ImGui::Separator();
        // Load MIDI mapping preset
        if (ImGui::BeginMenu(trLabel("Load Mapping Preset"))) {
            bool any = false;
            for (const auto& folder : {std::filesystem::path("data/mappings"), UserPaths::documentsDir("mappings")}) {
                auto files = entriesOf(folder);
                std::erase_if(files, [](const auto& entry) { return entry.path().extension() != ".bbfx-mapping"; });
                if (files.empty()) continue;
                any = true;
                ImGui::SeparatorText(folder.is_relative() ? tr("Delivered with BBFx") : tr("Mine"));
                ImGui::PushID(folder.is_relative() ? "delivered" : "mine");      // deux fichiers peuvent porter le même nom
                for (const auto& entry : files) {
                    if (!ImGui::MenuItem(entry.path().stem().string().c_str())) continue;
                    try {
                        std::ifstream file(entry.path());
                        changeBindings(trLater("Load Mapping Preset"), MidiLearnManager::read(nlohmann::json::parse(file)));
                        std::cout << "[Connect] Loaded mapping: " << entry.path().string() << std::endl;
                    } catch (const std::exception& e) {
                        std::cerr << "[Connect] Failed to load mapping: " << e.what() << std::endl;
                        ToastSystem::instance().toast(tr("This mapping cannot be read"), ToastSeverity::Error, 5.0f);
                    }
                }
                ImGui::PopID();
            }
            if (!any) ImGui::TextDisabled(tr("(no mappings found)"));
            ImGui::EndMenu();
        }
        // Save current MIDI mapping as preset
        const bool bound = !MidiLearnManager::instance().getBindings().empty();
        if (ImGui::MenuItem(trLabel("Save Mapping As..."), nullptr, false, bound)) {
            static const char* filter = "BBFx Mapping (*.bbfx-mapping)\0*.bbfx-mapping\0";
            const auto path = pickSaveFile(filter, tr("Save MIDI Mapping"), (UserPaths::documentsDir("mappings") / "mapping.bbfx-mapping").string().c_str());
            if (!path.empty()) writeWhole(path, MidiLearnManager::instance().toJson().dump(2), trLater("Mapping saved: {}"));
        }
        ImGui::Separator();
        if (ImGui::MenuItem(trLabel("Clear All Bindings"), nullptr, false, bound)) changeBindings(trLater("Clear All Bindings"), {});
        ImGui::Separator();
        // v3.5 Lot L — Gamepad visualisation / calibration / learn.
        ImGui::MenuItem(trLabel("Gamepad..."), trKeys("Ctrl+Shift+G"), &mShowGamepadPanel);
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu(trLabel("Stage"))) {
        ImGui::MenuItem(trLabel("Output Manager"),  trKeys("Ctrl+Shift+O"), &mShowOutputManager);
        ImGui::MenuItem(trLabel("Surface Editor"), trKeys("Ctrl+Shift+S"), &mShowSurfaceEditor);
        ImGui::MenuItem(trLabel("Network"), trKeys("Ctrl+Shift+N"), &mShowNetworkPanel);
        ImGui::MenuItem(trLabel("Master View"),    trKeys("Ctrl+Shift+M"), &mShowMasterView);
        ImGui::Separator();
        if (ImGui::MenuItem(trLabel("PANIC ALL"), trKeys("Ctrl+Shift+1"))) {
            panic(true);
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu(trLabel("Plugins"))) {
        ImGui::MenuItem(trLabel("Manage..."), trKeys("Ctrl+Shift+X"), &mShowPluginManager);
        if (ImGui::MenuItem(trLabel("Community Browser..."), trKeys("Ctrl+Shift+C"), &mShowCommunityBrowser)) {
            if (mShowCommunityBrowser && mCommunityBrowserPanel)
                mCommunityBrowserPanel->requestRefresh();
        }
        if (ImGui::MenuItem(trLabel("Command Palette..."), trKeys("Ctrl+Shift+P"))) {
            CommandPalette::instance().open();
        }
        {
            size_t total = PluginErrorLog::instance().totalCount();
            size_t unseen = PluginErrorLog::instance().unacknowledgedCount();
            const std::string label = unseen > 0  ? trWith("Errors ({} new)", unseen)
                                      : total > 0 ? trWith("Errors ({})", total) : std::string(tr("Errors"));
            ImGui::MenuItem((label + "###Errors").c_str(), trKeys("Ctrl+Shift+E"), &mShowPluginErrors);
        }
        ImGui::Separator();
        ImGui::TextDisabled(tr(" Drop .zip to install"));
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu(trLabel("Help"))) {
        if (ImGui::MenuItem(trLabel("About BBFx Studio"))) { mShowAbout = true; }
        if (ImGui::MenuItem(trLabel("Keyboard Shortcuts"))) { mShowShortcuts = true; }
        if (ImGui::MenuItem(trLabel("Guided Tour"))) mShowRoom.tour();
        if (ImGui::MenuItem(trLabel("Documentation"), "F1")) mShowDocumentation = true;
        ImGui::EndMenu();
    }
    if (bool shown = isAssistantShown(); ImGui::MenuItem((std::string(tr("Assistant")) + "###AssistantBar").c_str(), nullptr, &shown)) showAssistant(shown);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Ask the assistant, or let it build with you (%s)"), trKeys("Ctrl+I"));
    mCameraConsent.renderLight(true);
    LightConsent::instance().renderLight();

    // Le mode en cours, vers le milieu : après les menus quand ils vont plus loin.
    sameLineAt(ImGui::GetContentRegionAvail().x - 140.0f + ImGui::GetStyle().ItemSpacing.x);
    if (mPerformanceMode) {
        ImGui::TextColored({0.0f, 1.0f, 1.0f, 1.0f}, tr("PERFORMANCE MODE [F5]"));
    } else {
        ImGui::TextDisabled(tr("Design Mode [F5]"));
    }

    ImGui::EndMenuBar();
}

void StudioApp::showAssistant(bool on) {
    (mPerformanceMode ? mShowAssistantLive : mShowAssistant) = on;
    if (on) mAssistantPanel->focus();
}

void StudioApp::followActivePanel() {
    const auto* window = ImGui::GetCurrentContext()->NavWindow;
    if (!window) return;
    const std::string_view name = window->RootWindow->Name;         // « Inspecteur###Inspector »
    const auto id = name.substr(name.find("###") == std::string_view::npos ? 0 : name.find("###") + 3);
    if (id.starts_with("##") || id.starts_with("Assistant") || id == windowOf(mActivePanel)) return;
    for (const auto& [panel, shown] : panelSwitches())
        if (windowOf(panel) == id) mActivePanel = panel;
}

void StudioApp::updateControllers() {
    PluginInstall::follow();
    // Un film ne prend rien de ce qui se joue dans la salle pendant qu'il s'écrit.
    const bool filming = mExporter.isExporting();
    mMidiDeviceManager->setDeaf(filming);
    OscReceiver::setDeaf(filming);
    GamepadNode::setDeaf(filming);
    mMidiDeviceManager->beginFrame();
    const auto& messages = mMidiDeviceManager->messages();
    if (auto* time = RootTimeNode::instance()) MidiClock::instance().read(messages, time->getExactBeat());
    if (mLearnPanel) mLearnPanel->update(messages);
    if (mEffectRackPanel && !filming) mEffectRackPanel->updateGamepad();
    MidiLearnManager::instance().process(messages, [this](const MidiBinding& binding, float value, bool pressed) {
        const auto& target = binding.target;
        if (target.type == "port") {
            if (auto* port = findInput({target.nodeName, target.portName}))
                port->setValue(binding.min + value * (binding.max - binding.min));
        } else if (target.type == "rack_toggle") {
            // Un appui allume, le suivant éteint, comme au clavier et à la manette.
            if (auto* node = Animator::instance()->getRegisteredNode(target.nodeName); node && pressed && !binding.pressed)
                node->setEnabled(!node->isEnabled());
        } else if (target.type == "fader") {
            // Faders et pads n'existent qu'en mode Performance ; un pad tenu se relâche même après.
            if (mPerformanceMode) mPerformanceModePanel->moveFader(target.index, value);
        } else if (target.type == "trigger" && pressed != binding.pressed && (mPerformanceMode || !pressed)) {
            mPerformanceModePanel->holdTrigger(target.index, pressed);
        }
    });
}

/// Pendant un spectacle, la question d'une installation attend : un message le dit, une fois.
void StudioApp::tellInstallWaits() {
    const bool waits = PermissionPromptDialog::instance().isOpen();
    if (!std::exchange(mInstallWaits, waits) && waits)
        ToastSystem::instance().toast(tr("A plugin is waiting for your answer: the question shows when you leave this view"), ToastSeverity::Info, 6.0f);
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
    followActivePanel();
    if (!mShowViewport || mPerformanceMode || mShowRoom.getGallery().isShown() || mShowRoom.isBare()) mViewportPanel->releaseMouse();
    if (mShowRoom.render(mRecentProjects)) {
        mInspectorPanel->closeEdit();
        mAssistantPanel->renderCards();
        if (!mShowRoom.getGallery().isShown()) tellInstallWaits();
        else if (!isAskingToLeave()) PermissionPromptDialog::instance().draw();
        renderLeaveDialog();
        const ImVec2 screen = ImGui::GetIO().DisplaySize;
        ToastSystem::instance().render({screen.x - 10.0f, screen.y - 10.0f});
        return;
    }
    if (mPerformanceMode) {
        const float beside = mShowAssistantLive ? AssistantPanel::widthBeside() : 0.0f;
        mPerformanceModePanel->render(mEngine.get(), beside);
        mAssistantPanel->renderBeside(&mShowAssistantLive, beside);
        mAssistantPanel->renderCards();
        mLightsPanel.render(&mShowLightsLive);
        tellInstallWaits();
        renderLeaveDialog();
        LightConsent::instance().renderDialog();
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
    else                                          mInspectorPanel->closeEdit();
    if (mShowTimeline && panel("Timeline"))      mTimelinePanel->render();
    if (mShowPresetBrowser && panel("Preset Browser")) mPresetBrowserPanel->render();

    // La première fois, un panneau flottant s'ouvre au milieu de la fenêtre, assez grand pour être lu.
    // La taille d'un panneau à sa première ouverture, qui suit celle du texte.
    const auto room = [](float width, float height) {
        const auto* view = ImGui::GetMainViewport();
        const float grown = std::max(1.0f, ImGui::GetFontSize() / 14.0f);
        width *= grown, height *= grown;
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
            later([this, moves] {
                auto& history = CommandManager::instance();
                const auto last = history.latest();
                if (mTimelinePanel->isRecording()) mTimelinePanel->stopRecording();
                const int steps = std::abs(moves) + (moves < 0 && history.latest() != last);    // la prise vient de se ranger au-dessus
                for (int i = 0; i < steps; ++i) {
                    flushPendingDeletes();      // un nœud retiré par un geste est vraiment parti avant le suivant
                    moves > 0 ? history.redo() : history.undo();
                }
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
    if (mShowDocumentation && room(860, 640) && panel("Documentation")) mDocumentationPanel.render(&mShowDocumentation);
    if (mShowAssistant && room(460, 620) && panel("Assistant")) mAssistantPanel->render(&mShowAssistant);
    mAssistantPanel->renderCards();
    mMeterPanel.show(mShowMeter);
    if (mShowMeter && room(560, 620) && panel("Performance Meter")) mMeterPanel.render();
    if (mShowMidiActivity && mMidiActivityPanel && room(620, 420) && panel("MIDI Activity")) mMidiActivityPanel->render();
    if (mShowMidiMapping && mMidiMappingPanel && room(680, 420) && panel("MIDI Mapping")) mMidiMappingPanel->render();
    if (std::exchange(mRackWasShown, mShowEffectRack) && !mShowEffectRack && mEffectRackPanel) mEffectRackPanel->cancelLearn();     // refermé : plus rien à apprendre
    if (mShowEffectRack && mEffectRackPanel && room(480, 560) && panel("Effect Rack")) mEffectRackPanel->render();
    if (mShowOutputManager && mOutputManagerPanel && room(720, 480) && panel("Output Manager")) mOutputManagerPanel->render(mEngine.get(), this);
    if (mShowOscBrowser && mOscBrowserPanel && room(560, 380) && panel("OSC Browser")) mOscBrowserPanel->render();
    if (mShowSurfaceEditor && mSurfaceEditorPanel && room(820, 560) && panel("Surface Editor")) mSurfaceEditorPanel->render(mEngine.get());
    panel("Network");
    mNetworkPanel->render(&mShowNetworkPanel);
    if (mShowLights && panel("Lights")) mLightsPanel.render(&mShowLights);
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
    if (mGamepadPanel && room(720, 600)) mGamepadPanel->render(&mShowGamepadPanel);
    if (mPluginAuthoringDialog) mPluginAuthoringDialog->render();

    // v3.5 Lot P — plugin-contributed ImGui panels (registerPanel).
    panel("Plugin panels");
    ScriptPanelRegistry::instance().drawAll();

    // Ces fenêtres rouvrent la leur à chaque image : elles attendent la réponse à la question sur la fermeture.
    if (!isAskingToLeave()) {
        CommandPalette::instance().draw();
        PermissionPromptDialog::instance().draw();
        PluginInstall::drawQuestion();
    }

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
        ImGui::Text(tr("%.0f FPS"), ImGui::GetIO().Framerate);
        if (mModified) {        // au début de la barre : une fenêtre étroite n'en montre que le début
            ImGui::SameLine();
            ImGui::TextColored({1.0f, 0.8f, 0.0f, 1.0f}, "*");
        }
        sameLineAt(100.0f);

        // Nodes + Links count
        auto* animator = Animator::instance();
        if (animator) ImGui::Text("%s | %s", trCounted(static_cast<long long>(animator->getNodeCount()), "%d node", "%d nodes").c_str(), trCounted(static_cast<long long>(animator->getLinkCount()), "%d link", "%d links").c_str());
        sameLineAt(300.0f);

        // Audio (check if any AudioCaptureNode exists in DAG)
        bool audioOn = false, ndiActive = false;
        const MidiOutputNode* clock = nullptr;
        if (animator) {
            audioOn = Sound::instance().isLive() || !animator->nodesOf<AudioCaptureNode>().empty();
            for (const auto* node : animator->nodesOf<NdiOutputNode>()) ndiActive = ndiActive || (node->isEnabled() && node->getErrorText().empty());
            for (const auto* node : animator->nodesOf<MidiOutputNode>()) if (!clock && node->isClockRunning()) clock = node;
        }
        ImGui::TextDisabled(tr("Sound input: %s"), audioOn ? tr("ON") : tr("OFF"));
        sameLineAt(420.0f);

        // Outputs count (v3.4 Lot M)
        {
            const auto* outputs = mEngine ? mEngine->getOutputManager() : nullptr;      // une sortie fermée par sa croix est masquée
            const int outCount = outputs ? static_cast<int>(std::ranges::count_if(outputs->getAllSlots(), [](const auto& slot) { return slot.visible; })) : 0;
            if (outCount > 0) {
                ImGui::TextColored(ImVec4(0.6f, 0.9f, 1.f, 1.f), tr("Out: %d"), outCount);
            } else {
                ImGui::TextDisabled(tr("Out: 0"));
            }
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip(tr("Active output windows: %d\nCtrl+Shift+O -> Output Manager"), outCount);
            }
            if (ImGui::IsItemClicked()) mShowOutputManager = true;
        }
        sameLineAt(500.0f);

        // Mode
        ImGui::TextDisabled(tr("Studio"));
        sameLineAt(580.0f);

        // Spectacle à plusieurs
        if (auto& link = mSharedShow->getLink(); link.getRole() != ShowLink::Role::Alone) {
            const bool leads = link.getRole() == ShowLink::Role::Leader, good = leads || link.isLinked();
            const std::string text = leads ? trWith("Leads {} PC", link.getGuests().size()) : link.isLinked() ? trWith("Follows {}", link.getLeaderName()) : tr("Joining...");
            ImGui::TextColored(good ? ImVec4(0.45f, 0.9f, 0.55f, 1.0f) : ImVec4(1.0f, 0.55f, 0.35f, 1.0f), "%s", text.c_str());
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Click to open the Network window"));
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
                    texShareTip += trWith("Output {}: {}", s.id, s.textureShareSourceName) + "\n";
                }
            }
            ImGui::SameLine();
            if (anyTexShare) {
                ImGui::TextColored(ImVec4(0.2f, 1.f, 0.2f, 1.f), tr("[SPT]"));
            } else {
                ImGui::TextDisabled(tr("[SPT]"));
            }
            if (ImGui::IsItemHovered()) {
                ImGui::BeginTooltip();
                if (anyTexShare) {
                    ImGui::Text(tr("%s Active:"), getTextureShareLabel());
                    ImGui::TextUnformatted(texShareTip.c_str());
                } else {
                    ImGui::TextDisabled(isTextureShareAvailable() ? tr("%s: inactive") : tr("%s: not included in this version of BBFx"),
                                        getTextureShareLabel());
                }
                ImGui::EndTooltip();
            }
        }
        // NDI indicator (v3.4 Lot I)
        {
            ImGui::SameLine();
            if (ndiActive) {
                ImGui::TextColored(ImVec4(0.2f, 0.8f, 1.f, 1.f), tr("[NDI]"));
            } else {
                ImGui::TextDisabled(tr("[NDI]"));
            }
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip(ndiActive ? tr("NDI: Active") : NdiOutputNode::isAvailable() ? tr("NDI: inactive (add an NdiOutputNode)")
                                                                                           : tr("NDI: not included in this version of BBFx"));
            }
        }
        // MIDI Clock indicator (v3.4 Lot L)
        {
            ImGui::SameLine();
            if (clock) {
                ImGui::TextColored(ImVec4(1.f, 0.8f, 0.1f, 1.f), tr("[CLK %.0f]"), clock->getClockBpm());
            } else {
                ImGui::TextDisabled(tr("[CLK]"));
            }
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip(clock ? tr("MIDI Clock Master: running") : tr("MIDI Clock Master: stopped"));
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
                std::snprintf(pbuf, sizeof(pbuf), tr("Plugins: %d/%zu (%d failed)"),
                               enabled, ids.size(), failed);
            else
                std::snprintf(pbuf, sizeof(pbuf), tr("Plugins: %d/%zu"),
                               enabled, ids.size());
            ImGui::TextColored(col, "%s", pbuf);
            if (ImGui::IsItemClicked()) mShowPluginManager = true;
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Click to open Plugin Manager (Ctrl+Shift+X)"));
        }

        // MIDI indicator
        {
            auto* midiMgr = MidiDeviceManager::instance();
            ImGui::SameLine();
            ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);
            ImGui::SameLine();
            if (midiMgr && midiMgr->getInputDeviceCount() > 0) {
                int bindingCount = static_cast<int>(MidiLearnManager::instance().getBindings().size());
                ImGui::TextColored({0.3f, 1.0f, 0.3f, 1.0f}, "%s", trWith("MIDI: {}, {}", trCounted(midiMgr->getInputDeviceCount(), "%d device", "%d devices"),
                                                                       trCounted(bindingCount, "%d binding", "%d bindings")).c_str());
            } else {
                ImGui::TextDisabled(tr("MIDI: Off"));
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
                ImGui::TextColored({0.0f, 0.8f, 1.0f, 1.0f}, tr("[SCN]"));
                if (ImGui::IsItemHovered()) {
                    auto& zoneSnaps = mPerformanceModePanel->getChordZoneSnapshots();
                    auto it = zoneSnaps.find(scnChord);
                    int n = (it != zoneSnaps.end()) ? it->second.zoneCount() : 0;
                    ImGui::SetTooltip(tr("Scene: chord '%s' (%d zones)"), scnChord.c_str(), n);
                }
            } else {
                ImGui::TextDisabled(tr("[SCN]"));
                if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Scene: inactive"));
            }
        }

        // La version, si la barre a encore de la place.
        ImGui::SameLine();
        if (ImGui::GetContentRegionAvail().x >= ImGui::CalcTextSize("v" BBFX_VERSION_STRING).x) ImGui::TextDisabled("v%s", bbfx::kVersionString);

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
    if (!isAskingToLeave()) mExportDialog.render(*mEngine);

    mShowRoom.getGuide().render();

    // Modal dialogs
    renderAboutDialog();
    renderShortcutsDialog();
    renderSettingsDialog();
    renderRecoveryDialog();
    renderCodeDialog();
    mCameraConsent.renderDialog();
    LightConsent::instance().renderDialog();
    renderDeepLinkConfirmDialog();
    renderLoadReport();
    renderLeaveDialog();
}

void StudioApp::finishPanels(bool covered) {
    // Échap ferme aussi les fenêtres modales qui ne s'en chargent pas elles-mêmes.
    if (const auto escaped = std::exchange(mEscapedPopup, 0u)) {
        auto& popups = ImGui::GetCurrentContext()->OpenPopupStack;
        if (!popups.empty() && popups.back().PopupId == escaped) ImGui::ClosePopupToLevel(popups.Size - 1, true);
    }
    LightDeskBar::letGo();
    mPerformanceModePanel->letGo();
    mTimelinePanel->getScoreTrack().letGo();
    // Le bouton qui éteint un appareil repéré est dans le panneau Lights : fermé, plus rien ne dirait pourquoi il reste à plein.
    const bool lights = lightsShown() && !covered;
    if (std::exchange(mLightsWereShown, lights) && !lights) LightRig::instance().stopLocating();
}

} // namespace bbfx
