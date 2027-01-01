#include "Engine.h"
#include "AnyCaseFolder.h"
#include "CrashDump.h"
#include "Gl.h"
#include "Meter.h"
#include "ShaderCache.h"
#include "StatsOverlay.h"
#include "AssetManifest.h"
#include "PrimitiveNodes.h"
#include "Stage.h"
#include "UserPaths.h"
#include "../audio/AudioCapture.h"
#include "../audio/Music.h"
#include "../light/DmxReceiver.h"
#include "../light/DmxSender.h"
#include "../light/DmxUniverses.h"
#include "../network/ArtnetInput.h"
#include "../network/HttpClient.h"
#include "../osc/OscBus.h"
#include "../plugin/PluginManager.h"
#include "../timing/TempoManager.h"
#include "../video/TheoraClip.h"
#include "../record/VideoExporter.h"
#include "Transport.h"
#include <algorithm>
#include <OgreCompositorChain.h>
#include <OgreCompositorManager.h>
#include <OgreOverlaySystem.h>
#include <OgreViewport.h>
#include <OgreCamera.h>
#include <OgreConfigFile.h>
#include <OgreResourceGroupManager.h>
#include <OgreRTShaderSystem.h>
#include <OgreShaderExHardwareSkinning.h>
#include <OgreMaterialManager.h>
#include <OgreGpuProgram.h>
#include <OgreMath.h>
#include <OgrePass.h>
#include <OgreTechnique.h>
#include <csignal>
#include <vector>
#include <filesystem>
#include <iostream>

namespace {
// RTSS material listener: auto-generates shaders for fixed-function materials
class ShaderGeneratorResolver : public Ogre::MaterialManager::Listener {
public:
    explicit ShaderGeneratorResolver(Ogre::RTShader::ShaderGenerator* sg) : mShaderGen(sg) {}

    Ogre::Technique* handleSchemeNotFound(unsigned short, const Ogre::String& schemeName,
        Ogre::Material* mat, unsigned short, const Ogre::Renderable*) override
    {
        if (schemeName != Ogre::RTShader::ShaderGenerator::DEFAULT_SCHEME_NAME)
            return nullptr;
        // Generate RTSS shaders for this material
        bool success = mShaderGen->createShaderBasedTechnique(
            *mat, Ogre::MaterialManager::DEFAULT_SCHEME_NAME, schemeName);
        if (success) {
            mShaderGen->validateMaterial(schemeName, mat->getName(), mat->getGroup());
            // Return the RTSS-generated technique (last one added), not the original
            for (auto i = static_cast<unsigned short>(mat->getNumTechniques()); i-- > 0;) {
                Ogre::Technique* tech = mat->getTechnique(i);
                if (tech->getSchemeName() == schemeName) {
                    return tech;
                }
            }
        }
        return nullptr;
    }
private:
    Ogre::RTShader::ShaderGenerator* mShaderGen;
};

static std::unique_ptr<ShaderGeneratorResolver> sShaderResolver;

class ShaderRelease : public Ogre::RenderQueueListener {
public:
    void postRenderQueues() override {
        auto* render = Ogre::Root::getSingleton().getRenderSystem();
        for (int type = 0; type < Ogre::GPT_COUNT; ++type)
            render->unbindGpuProgram(static_cast<Ogre::GpuProgramType>(type));
    }
};

/// Vrai si chaque technique a un programme que la carte refuse : la recompiler à chaque image n'y changerait rien.
bool isRefused(const Ogre::Material& matter) {
    const auto& techniques = matter.getTechniques();
    return !techniques.empty() && std::ranges::all_of(techniques, [](const Ogre::Technique* technique) {
        return std::ranges::any_of(technique->getPasses(), [](const Ogre::Pass* pass) {
            for (int i = 0; i < Ogre::GPT_COUNT; ++i) {
                const auto type = static_cast<Ogre::GpuProgramType>(i);
                if (pass->hasGpuProgram(type) && pass->getGpuProgram(type)->hasCompileError()) return true;
            }
            return false;
        });
    });
}

/// Quand la brume ou les lampes changent, OGRE refait tous les programmes et vide au passage la liste des
/// techniques de chaque matière. Une matière préparée mais pas encore chargée n'est jamais recompilée :
/// son objet passerait en blanc, ou le dessin s'arrêterait net.
class MatterRepair : public Ogre::RenderQueue::RenderableListener {
public:
    bool renderableQueued(Ogre::Renderable* rend, Ogre::uint8, Ogre::ushort, Ogre::Technique** technique, Ogre::RenderQueue*) override {
        const auto& matter = rend->getMaterial();
        if (matter && matter->getSupportedTechniques().empty() && !isRefused(*matter)) {
            matter->compile();
            if (auto* repaired = rend->getTechnique()) *technique = repaired;
        }
        if (!*technique) {
            auto fallback = Ogre::MaterialManager::getSingleton().getDefaultMaterial(false);
            if (fallback->getSupportedTechniques().empty()) fallback->compile();
            *technique = fallback->getBestTechnique();
        }
        return *technique != nullptr;
    }
};

/// Hasard d'OGRE, dont les particules tirent leur place et leur vitesse : la suite que donne rand() sous Windows, partout.
/// Une même scène exportée sous Linux y fait donc la même image, et les anciens projets gardent la leur. Comme là-bas,
/// chaque fil a la sienne : un autre fil qui tire un nombre ne décale pas celle des particules.
thread_local unsigned int tChance = 1;
struct SameChance : Ogre::Math::RandomValueProvider {
    float getRandomUnit() override {
        tChance = tChance * 214013u + 2531011u;
        return static_cast<float>((tChance >> 16) & 0x7fffu) / 32767.0f;
    }
} sChance;

} // anon namespace

namespace bbfx {

void Engine::restartChance() { tChance = 1; }

Engine* Engine::sInstance = nullptr;
std::string Engine::sRendererOverride;

// ── Standard headless constructor ─────────────────────────────────────────────
Engine::Engine(sol::state& lua)
    : Engine(lua, 0, false) {}

// ── Two-phase init constructor (used by StudioEngine) ────────────────────────
// Phase 1: SDL3 init + window creation only. OGRE deferred if deferOgreInit=true.
Engine::Engine(sol::state& lua, SDL_WindowFlags extraWindowFlags, bool deferOgreInit)
    : mLua(lua) {
    assert(!sInstance);
    sInstance = this;

#ifdef BBFX_LINUX
    // Écrire à un poste ou à un ffmpeg déjà parti rend une erreur ; sans cette ligne, Linux arrêterait BBFx.
    std::signal(SIGPIPE, SIG_IGN);
    // Sous Wayland, passer par XWayland : lui seul laisse placer les fenêtres de sortie sur leur écran.
    // SDL_VIDEO_DRIVER, si elle est définie, l'emporte.
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "x11");
#endif

    // SDL3 init
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_GAMEPAD)) {
#ifdef BBFX_LINUX
        throw Exception(string("BBFx needs an X11 screen (XWayland under Wayland): ") + SDL_GetError());
#else
        throw Exception(string("SDL_Init failed: ") + SDL_GetError());
#endif
    }

    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | extraWindowFlags;
#ifdef BBFX_LINUX
    if (flags & SDL_WINDOW_OPENGL) askForOpenGL();      // X11 donne à la fenêtre, dès sa création, le format du dessin
#endif
    mWindow = SDL_CreateWindow("BBFx", 800, 600, flags);
    if (!mWindow) {
        const string why = SDL_GetError();         // SDL_Quit l'efface
        SDL_Quit();
        throw Exception("SDL_CreateWindow failed: " + why);
    }
    watchSessionEnd(mWindow);

    if (!deferOgreInit) {
        initOGRE(false);
    }
}

void Engine::askForOpenGL() {
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
#ifdef BBFX_LINUX
    // SDL le demande d'office, et refuse sinon un écran qui ne l'offre pas (machine virtuelle, bureau à distance). BBFx ne s'en sert pas.
    SDL_GL_SetAttribute(SDL_GL_FRAMEBUFFER_SRGB_CAPABLE, 0);
#endif
    if (std::getenv("BBFX_GL_DEBUG")) SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_DEBUG_FLAG);
}

// ── Phase 2: OGRE init ────────────────────────────────────────────────────────
void Engine::initOGRE(bool externalGLContext) {
    mRoot = new Ogre::Root("", "", (UserPaths::settingsDir() / "bbfx.log").string());
    Ogre::Math::SetRandomValueProvider(&sChance);
    loadOgrePlugins();

    // If --d3d11 was requested at runtime but D3D11 plugin wasn't compiled in,
    // try to load it dynamically now (before renderer selection).
    if (!sRendererOverride.empty() && sRendererOverride.find("Direct3D11") != std::string::npos) {
        if (!mRoot->getRenderSystemByName("Direct3D11 Rendering Subsystem")) {
            try { mRoot->loadPlugin("RenderSystem_Direct3D11"); }
            catch (...) { std::cerr << "[Engine] Could not load RenderSystem_Direct3D11 plugin" << std::endl; }
        }
    }

    // Renderer selection:
    //  1. If --d3d11 was passed (sRendererOverride set), use that.
    //  2. For external GL context (Studio), use GL3Plus.
    //  3. For headless, use platform default.
    Ogre::RenderSystem* rs = nullptr;
    if (!sRendererOverride.empty()) {
        rs = mRoot->getRenderSystemByName(sRendererOverride);
    } else if (externalGLContext) {
        rs = mRoot->getRenderSystemByName("OpenGL 3+ Rendering Subsystem");
    } else {
        rs = mRoot->getRenderSystemByName(BBFX_OGRE_RENDERER);
    }
    if (!rs) rs = mRoot->getRenderSystemByName("OpenGL 3+ Rendering Subsystem");
    if (!rs) {
        throw Exception("No render system available");
    }
    mRoot->setRenderSystem(rs);
    // Les deux programmes d'un objet se raccordent par le nom de leurs variables. Séparés, ils se
    // raccorderaient par l'ordre de déclaration : un shader choisi seul rendait l'objet invisible.
    if (rs->getConfigOptions().count("Separate Shader Objects")) rs->setConfigOption("Separate Shader Objects", "No");
    // Diagnostic : les refus du pilote graphique vont dans le journal.
    if (std::getenv("BBFX_GL_DEBUG") && rs->getConfigOptions().count("Debug Layer"))
        rs->setConfigOption("Debug Layer", "On");
    mRoot->initialise(false);

    Ogre::NameValuePairList params;
    fillWindowParams(params, externalGLContext);
    mRenderWindow = mRoot->createRenderWindow("BBFx", 800, 600, false, &params);
    gl::compileInPlace();
    ShaderCache::open();

    mSceneManager = mRoot->createSceneManager("OctreeSceneManager");

    mOverlaySystem = new Ogre::OverlaySystem();
    mSceneManager->addRenderQueueListener(mOverlaySystem);

    // Initialize RTSS (auto-generates shaders for fixed-function materials)
    if (Ogre::RTShader::ShaderGenerator::initialize()) {
        auto* shaderGen = Ogre::RTShader::ShaderGenerator::getSingletonPtr();
        sShaderResolver = std::make_unique<ShaderGeneratorResolver>(shaderGen);
        Ogre::MaterialManager::getSingleton().addListener(sShaderResolver.get());
        // RTSS auto-enregistre déjà la HardwareSkinningFactory ; on règle juste le
        // plafond d'os pour le skinning matériel des meshes squelettiques (ninja/
        // robot/fish). AnimationStateNode appelle ensuite prepareEntityForSkinning.
        if (auto* hwSkin = Ogre::RTShader::HardwareSkinningFactory::getSingletonPtr())
            hwSkin->setMaxCalculableBoneCount(80);
    }

    prepareScene(mSceneManager);
    auto* cam = mSceneManager->getCamera("MainCamera");
    cam->setAutoAspectRatio(true);
    auto* vp = mRenderWindow->addViewport(cam);
    vp->setBackgroundColour(Ogre::ColourValue(0.2f, 0.2f, 0.4f));

    loadResources();
    mStatsOverlay = std::make_unique<StatsOverlay>();
    mInputManager = new InputManager();

    cout << "OGRE " << OGRE_VERSION_MAJOR << "." << OGRE_VERSION_MINOR << "." << OGRE_VERSION_PATCH
         << " initialized. Renderer: " << rs->getName() << endl;
}

Engine::~Engine() {
    mStatsOverlay.reset();
    delete mInputManager;
    mInputManager = nullptr;
    // OverlaySystem : retirer le listener puis le détruire AVANT mRoot (qui détruit
    // le SceneManager). Sinon fuite (jamais delete) + listener pendouillant.
    if (mOverlaySystem) {
        if (mSceneManager) mSceneManager->removeRenderQueueListener(mOverlaySystem);
        delete mOverlaySystem;
        mOverlaySystem = nullptr;
    }
    mScreenQuad.reset();
    ShaderCache::save();
    delete mRoot;
    mRoot = nullptr;
    if (mWindow) {
        SDL_DestroyWindow(mWindow);
        mWindow = nullptr;
    }
    // Le noir d'abord. SDL_Quit remet à zéro l'horloge de ces deux fils, qui dormiraient alors aussi longtemps qu'a duré la séance.
    light::DmxSender::instance().stop();
    light::DmxReceiver::instance().stop();
    SDL_Quit();
    sInstance = nullptr;
    cout << "Clean exit." << endl;
}

Engine* Engine::instance() {
    return sInstance;
}

void Engine::loadOgrePlugins() {
    for (const auto& plugin : std::vector<std::string>(BBFX_OGRE_PLUGINS)) {
#ifdef BBFX_LINUX
        // Le système ne cherche une bibliothèque à côté du programme que si on lui donne son chemin.
        mRoot->loadPlugin((UserPaths::programDir() / "lib" / plugin).string());
#else
        mRoot->loadPlugin(plugin);
#endif
    }
}

namespace {
/// Un nom de contenu ne sort pas des dossiers de contenus ; OGRE, lui, suit « .. ». Un plugin sans droit lirait sinon
/// une image quelconque du PC par une matière. Une image donnée par son chemin passe par `ImageLoader`.
class InsideOnly : public Ogre::ResourceLoadingListener {
    Ogre::DataStreamPtr resourceLoading(const Ogre::String& name, const Ogre::String& /*group*/, Ogre::Resource* /*resource*/) override {
        for (const auto& part : std::filesystem::path(name))
            if (part == "..") OGRE_EXCEPT(Ogre::Exception::ERR_FILE_NOT_FOUND, "'" + name + "' leaves the folders of contents", "InsideOnly");
        return {};
    }
};
}

void Engine::loadResources() {
    static InsideOnly insideOnly;
    Ogre::ResourceGroupManager::getSingleton().setLoadingListener(&insideOnly);
    useAnyCaseFolders();
    auto exeDir = std::filesystem::current_path();
    auto projectRoot = UserPaths::sourceDir();
    auto configPath = !projectRoot.empty()
        ? (projectRoot / "resources.cfg")
        : (exeDir / "resources.cfg");

    Ogre::ConfigFile cf;
    cf.load(configPath.string());

    for (const auto& sec : cf.getSettingsBySection()) {
        for (const auto& setting : sec.second) {
            auto resourcePath = std::filesystem::path(setting.second);
            if (!resourcePath.is_absolute()) {
                if (!projectRoot.empty()) {
                    resourcePath = projectRoot / resourcePath;
                } else {
                    resourcePath = exeDir / resourcePath;
                }
            }
            Ogre::ResourceGroupManager::getSingleton().addResourceLocation(
                resourcePath.string(), setting.first == "FileSystem" ? kResourceFolder : setting.first, sec.first);
        }
    }

    // v3.5.2 Sprint S7 Lot Y — register the AssetManifest cache as a recursive
    // FileSystem ResourceLocation, layout `<hash[0..1]>/<hash>`. Un fichier y porte
    // son empreinte pour nom : par son vrai nom, il se charge avec `resolveAndLoad`.
    {
        std::string cacheRoot = bbfx::AssetManifest::getCacheRoot();
        if (!cacheRoot.empty() && std::filesystem::exists(cacheRoot)) {
            try {
                Ogre::ResourceGroupManager::getSingleton().addResourceLocation(
                    cacheRoot, kResourceFolder, "AssetCache", /*recursive=*/true);
            } catch (const Ogre::Exception& e) {
                // Non-fatal — cache may be empty/uninitialized on first run.
                std::cerr << "[Engine] AssetCache addResourceLocation skipped: "
                          << e.what() << std::endl;
            }
        }
    }

    Ogre::ResourceGroupManager::getSingleton().initialiseAllResourceGroups();
}

void Engine::watchDrawing(Ogre::SceneManager& scene) {
    static ShaderRelease release;
    static MatterRepair repair;
    scene.addRenderQueueListener(&release);
    scene.getRenderQueue()->setRenderableListener(&repair);
}

void Engine::fillWindowParams(Ogre::NameValuePairList& params, bool externalGLContext) {
#ifdef BBFX_LINUX
    // Avec un numéro de fenêtre, OGRE en poserait une autre par-dessus celle du Studio.
    if (!externalGLContext)
#endif
    params["externalWindowHandle"] = getNativeWindowHandle(mWindow);
    if (externalGLContext) {
        // Tell OGRE to use the currently bound GL context (created by SDL3)
        // and not to swap buffers (we do it manually via SDL_GL_SwapWindow).
        params["currentGLContext"] = "true";
        params["externalGLControl"] = "true";
    }
}

void Engine::prepareScene(Ogre::SceneManager* scene) {
    if (auto* shaders = Ogre::RTShader::ShaderGenerator::getSingletonPtr()) shaders->addSceneManager(scene);
    watchDrawing(*scene);
    Meter::watch(*scene);
    scene->createCamera("MainCamera")->setNearClipDistance(0.1f);
}

Ogre::SceneManager* Engine::getSceneManager() const {
    const auto& stage = Stage::current();
    return stage ? stage->getScene() : mSceneManager;
}

Ogre::SceneManager* Engine::createStageScene() {
    auto* scene = mRoot->createSceneManager("OctreeSceneManager");
    prepareScene(scene);
    scene->getRootSceneNode()->createChildSceneNode(kEditorPlace)->attachObject(scene->getCamera("MainCamera"));
    scene->setAmbientLight(mSceneManager->getAmbientLight());
    return scene;
}

Ogre::Rectangle2D& Engine::getScreenQuad() {
    if (!mScreenQuad) {
        mScreenQuad = std::make_unique<Ogre::Rectangle2D>(true);
        mScreenQuad->setCorners(-1.0f, 1.0f, 1.0f, -1.0f);
        mScreenQuad->setBoundingBox(Ogre::AxisAlignedBox::BOX_INFINITE);
    }
    return *mScreenQuad;
}

void Engine::destroyStageScene(Ogre::SceneManager* scene) {
    forgetScene(scene);
    mSettings.erase(scene);
    if (auto* shaders = Ogre::RTShader::ShaderGenerator::getSingletonPtr()) {
        shaders->removeSceneManager(scene);
        // Une matière préparée avant la prochaine image a besoin d'un décor de référence.
        if (!shaders->getActiveSceneManager()) shaders->_setActiveSceneManager(mSceneManager);
    }
    mRoot->destroySceneManager(scene);
}

Ogre::RenderWindow* Engine::getRenderWindow() const {
    return mRenderWindow;
}

void Engine::startRendering() {
    Animator* animator = Animator::instance();
    RootTimeNode* time = RootTimeNode::instance();

    if (time) {
        time->reset();
    }

    SDL_Event evt;   // un script a pu demander l'arrêt avant la première image

    while (!mStopQueued) {
        // Input capture (once per frame, before events)
        if (mInputManager) {
            mInputManager->capture();
        }

        while (SDL_PollEvent(&evt)) {
            // Route to InputManager
            if (mInputManager) {
                mInputManager->handleSDLEvent(evt);
            }
            AudioCapture::noteEvent(evt);
            Music::instance().getPlayer().noteEvent(evt);

            if (evt.type == SDL_EVENT_QUIT) {
                mStopQueued = true;
            }
            if (evt.type == SDL_EVENT_KEY_DOWN && evt.key.key == SDLK_ESCAPE) {
                mStopQueued = true;
            }
            if (evt.type == SDL_EVENT_KEY_DOWN && evt.key.key == SDLK_F3) {
                if (auto* stats = StatsOverlay::instance()) stats->toggle();
            }
            if (evt.type == SDL_EVENT_KEY_DOWN && evt.key.key == SDLK_F11) {
                toggleFullscreen();
            }
            if (evt.type == SDL_EVENT_KEY_DOWN && evt.key.key == SDLK_F12) {
                screenshot();
            }
            if (evt.type == SDL_EVENT_WINDOW_RESIZED) {
                int w = evt.window.data1;
                int h = evt.window.data2;
                if (w > 0 && h > 0) {
                    mRenderWindow->resize(static_cast<unsigned>(w),
                                           static_cast<unsigned>(h));
                    mRenderWindow->windowMovedOrResized();
                }
            }
        }

        PluginManager::instance().processPending();
        if (time) {
            Transport::instance().advance(*time);
            TempoManager::instance().update();
        }
        OscBus::instance().tick();
        ArtnetInput::instance().tick();
        if (HttpClient::isStarted()) HttpClient::instance().pumpMainThread();
        light::DmxUniverses::instance().begin();
        if (animator) {
            animator->renderOneFrame();
        }
        light::DmxUniverses::instance().end();

        if (auto* stats = StatsOverlay::instance()) stats->update();

        mRoot->renderOneFrame();

        // Capture only after OGRE has rendered the backbuffer for this frame.
        if (mVideoExporter && mVideoExporter->isExporting()) {
            mVideoExporter->captureFrame(mRenderWindow);
        }
    }
}

void Engine::stopRendering() {
    mStopQueued = true;
}

void Engine::setOfflineMode(int fps) {
    const float step = 1.0f / static_cast<float>(std::max(1, fps));
    if (auto* time = RootTimeNode::instance()) time->setFixedStep(step);
    TheoraClip::setSynchronous(true);
    std::cout << "[Engine] Offline mode: " << fps << " fps (dt=" << step << ")" << std::endl;
}

float Engine::getOfflineDt() const {
    const auto* time = RootTimeNode::instance();
    return time ? time->getFixedStep() : 0.0f;
}

void Engine::setOnlineMode() {
    if (auto* time = RootTimeNode::instance()) time->setFixedStep(0.0f);
    TheoraClip::setSynchronous(false);
    std::cout << "[Engine] Online mode (real-time)" << std::endl;
}

void Engine::setVideoExporter(VideoExporter* exporter) {
    mVideoExporter = exporter;
}

void Engine::clearVideoExporter(VideoExporter* exporter) {
    if (!exporter || mVideoExporter == exporter) {
        mVideoExporter = nullptr;
    }
}

Ogre::RenderTarget* Engine::getPictureTarget() const { return mRenderWindow; }

bool Engine::setCompositor(Ogre::RenderTarget* target, const std::string& name, bool on) {
    auto& manager = Ogre::CompositorManager::getSingleton();
    if (!target || target->getNumViewports() == 0 || !manager.getByName(name)) return false;
    auto* view = target->getViewport(0);
    if (manager.getCompositorChain(view)->getCompositorPosition(name) == Ogre::CompositorChain::NPOS) {
        if (!on) return true;
        if (!manager.addCompositor(view, name)) return false;
    }
    manager.setCompositorEnabled(view, name, on);
    return true;
}

bool Engine::setImageEffect(const std::string& name, bool on) { return setCompositor(getPictureTarget(), name, on); }

void Engine::savePicture(const std::string& path) {
    if (!mRenderWindow) throw std::runtime_error("nothing to capture");
    mRenderWindow->writeContentsToFile(path);
}

void Engine::screenshot() {
    if (mRenderWindow) {
        const auto filename = UserPaths::datedFile(UserPaths::documentsDir("screenshots"), ".png").string();
        savePicture(filename);
        cout << "[screenshot] Saved: " << filename << endl;
    }
}

void Engine::toggleFullscreen() {
    mFullscreen = !mFullscreen;
    if (mWindow) {
        SDL_SetWindowFullscreen(mWindow, mFullscreen ? true : false);
        if (mRenderWindow) {
            mRenderWindow->windowMovedOrResized();
        }
    }
}

} // namespace bbfx
