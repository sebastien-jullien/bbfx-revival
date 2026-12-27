#include "Engine.h"
#include "Meter.h"
#include "ShaderCache.h"
#include "StatsOverlay.h"
#include "AssetManifest.h"
#include "PrimitiveNodes.h"
#include "Stage.h"
#include "UserPaths.h"
#include "../video/TheoraClip.h"
#include "../record/VideoExporter.h"
#include "Transport.h"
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
#include <OgreTechnique.h>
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

/// Quand la brume ou les lampes changent, OGRE refait tous les programmes et vide au passage la liste des
/// techniques de chaque matière. Une matière préparée mais pas encore chargée n'est jamais recompilée :
/// son objet passerait en blanc, ou le dessin s'arrêterait net.
class MatterRepair : public Ogre::RenderQueue::RenderableListener {
public:
    bool renderableQueued(Ogre::Renderable* rend, Ogre::uint8, Ogre::ushort, Ogre::Technique** technique, Ogre::RenderQueue*) override {
        const auto& matter = rend->getMaterial();
        if (matter && matter->getSupportedTechniques().empty()) {
            matter->compile();
            if (auto* repaired = rend->getTechnique()) *technique = repaired;
        }
        if (!*technique) {
            auto fallback = Ogre::MaterialManager::getSingleton().getDefaultMaterial(false);
            fallback->compile();
            *technique = fallback->getBestTechnique();
        }
        return *technique != nullptr;
    }
};

std::filesystem::path findProjectRoot(const std::filesystem::path& start) {
    auto current = std::filesystem::absolute(start);
    while (!current.empty()) {
        if (std::filesystem::exists(current / "resources.cfg") &&
            std::filesystem::exists(current / "lua") &&
            std::filesystem::exists(current / "src")) {
            return current;
        }
        auto parent = current.parent_path();
        if (parent == current) break;
        current = parent;
    }
    return {};
}

} // anon namespace

namespace bbfx {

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

    // SDL3 init
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_GAMEPAD)) {
        throw Exception(string("SDL_Init failed: ") + SDL_GetError());
    }

    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | extraWindowFlags;
    mWindow = SDL_CreateWindow("BBFx", 800, 600, flags);
    if (!mWindow) {
        SDL_Quit();
        throw Exception(string("SDL_CreateWindow failed: ") + SDL_GetError());
    }

    if (!deferOgreInit) {
        initOGRE(false);
    }
}

// ── Phase 2: OGRE init ────────────────────────────────────────────────────────
void Engine::initOGRE(bool externalGLContext) {
    mRoot = new Ogre::Root("", "", (UserPaths::settingsDir() / "bbfx.log").string());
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
    //  3. For headless, use platform default (GL3Plus on Windows, Vulkan on Linux).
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
    SDL_Quit();
    sInstance = nullptr;
    cout << "Clean exit." << endl;
}

Engine* Engine::instance() {
    return sInstance;
}

void Engine::loadOgrePlugins() {
    for (const auto& plugin : std::vector<std::string>(BBFX_OGRE_PLUGINS)) {
        mRoot->loadPlugin(plugin);
    }
}

void Engine::loadResources() {
    auto exeDir = std::filesystem::current_path();
    auto projectRoot = findProjectRoot(exeDir);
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
                resourcePath.string(), setting.first, sec.first);
        }
    }

    // v3.5.2 Sprint S7 Lot Y — register the AssetManifest cache as a recursive
    // FileSystem ResourceLocation. The pipeline (`tools/asset_pipeline.py`)
    // downloads each Heritage/VJ-loops asset to `~/.bbfx/cache/<hash[0..1]>/<hash>`
    // (sharded git-objects layout). Recursive walk picks up the entire tree so
    // OGRE TextureManager can resolve every cached file by its raw filename.
    {
        std::string cacheRoot = bbfx::AssetManifest::getCacheRoot();
        if (!cacheRoot.empty() && std::filesystem::exists(cacheRoot)) {
            try {
                Ogre::ResourceGroupManager::getSingleton().addResourceLocation(
                    cacheRoot, "FileSystem", "AssetCache", /*recursive=*/true);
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

        if (time) {
            Transport::instance().advance(*time);
        }
        if (animator) {
            animator->renderOneFrame();
        }

        // Update stats overlay (use frame time from time node output port)
        if (auto* stats = StatsOverlay::instance()) {
            float dt = 0.016f;
            if (time) {
                auto& outputs = time->getOutputs();
                auto it = outputs.find("dt");
                if (it != outputs.end()) dt = it->second->getValue();
            }
            stats->update(dt);
        }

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
