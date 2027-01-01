#include "StudioEngine.h"
#include "../core/Gl.h"
#include "../core/KeptGlState.h"
#include "../core/MeshNormals.h"
#include "../core/Meter.h"
#include "../core/Preload.h"
#include "ShowCamera.h"
#include "SurfaceMap.h"
#include "nodes/ParticleNode.h"
#include "../core/Animator.h"
#include "../core/PrimitiveNodes.h"
#include "../core/Score.h"
#include "../audio/Sound.h"
#include "../core/Version.h"   // v3.5.2 Sprint S8 Lot AU — BBFX_VERSION_STRING

#include <algorithm>
#include <cstdlib>
#include <OgreControllerManager.h>
#include <OgreMaterialManager.h>
#include <OgreTextureManager.h>
#include <OgreHardwarePixelBuffer.h>
#include <OgreCamera.h>
#include <OgreViewport.h>
#include <OgreColourValue.h>
#include <OgreRoot.h>
#include <OgreSceneNode.h>

#include <iostream>
#include <set>

namespace bbfx {

StudioEngine::StudioEngine(sol::state& lua)
    // Phase 1: SDL3 init + window with OpenGL flag, defer OGRE init.
    : Engine(lua, SDL_WINDOW_OPENGL, true)
{
    // Set OpenGL attributes BEFORE creating the GL context.
    askForOpenGL();

    // Create the OpenGL context via SDL3.
    mGLContext = SDL_GL_CreateContext(mWindow);
    if (!mGLContext) {
        throw std::runtime_error(std::string("SDL_GL_CreateContext failed: ") + SDL_GetError());
    }
    SDL_GL_MakeCurrent(mWindow, mGLContext);
    SDL_GL_SetSwapInterval(1); // vsync

    // Phase 2: OGRE init using the existing SDL3 GL context.
    initOGRE(true /* externalGLContext */);

    // The main render window is not used for rendering in Studio mode —
    // OGRE renders to a RenderTexture displayed via ImGui::Image().
    // Remove the Engine-created viewport from the RenderWindow so the camera
    // has only ONE viewport (the RenderTexture one), preventing aspect ratio conflicts.
    if (mRenderWindow) {
        mRenderWindow->setAutoUpdated(false);
        mRenderWindow->removeAllViewports();
    }

    mSceneManager->getCamera("MainCamera")->setAutoAspectRatio(false);
    mPostProcessStack = std::make_unique<PostProcessStack>();
    mOutputManager = std::make_unique<OutputManager>(mGLContext, mWindow);
    initRenderTexture(mRTWidth, mRTHeight);

    // Set window title and resize to a comfortable default for the Studio.
    // v3.5.2 Sprint S8 Lot AU — pull version from BBFX_VERSION_STRING (was "v3.4" hardcoded).
    std::string title = std::string("BBFx Studio v") + BBFX_VERSION_STRING;
    SDL_SetWindowTitle(mWindow, title.c_str());
    SDL_SetWindowSize(mWindow, 1400, 900);
    SDL_SetWindowPosition(mWindow, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);

    std::cout << "[StudioEngine] Ready (GL context shared, RenderTexture "
              << mRTWidth << "x" << mRTHeight << ")" << std::endl;
}

StudioEngine::~StudioEngine() {
    Stages::instance().reset();
    mOutputManager.reset();
    mPostProcessStack.reset();
    // Les textures partent tant que leur contexte graphique existe.
    mShownImage.reset();
    mZoneSights.clear();
    mSight.release();
    mWarmingChain.release();
    mStageLight.release();
    mWarmingImage.release();
    gl::releaseShared();

    if (mGLContext) {
        SDL_GL_DestroyContext(mGLContext);
        mGLContext = nullptr;
    }
}

void StudioEngine::Sight::release() {
    mixed.release();
    master.release();
    chain.release();
    for (auto& image : images) image.release();
}

void StudioEngine::initRenderTexture(uint32_t width, uint32_t height) {
    // Ensure main GL context is current before any OGRE texture operations.
    SDL_GL_MakeCurrent(mWindow, mGLContext);
    mRTWidth  = width;
    mRTHeight = height;
    updateRenderTarget(false);
    std::cout << "[StudioEngine] initRenderTexture " << width << "x" << height << std::endl;
}

void StudioEngine::lockRenderSize(uint32_t width, uint32_t height) {
    mLockedWidth = width;
    mLockedHeight = height;
}

void StudioEngine::playFixed(int fps) {
    setOfflineMode(fps);
    SDL_GL_MakeCurrent(mWindow, mGLContext);
    SDL_GL_SetSwapInterval(0);
}

void StudioEngine::playLive() {
    for (auto* node : Animator::instance()->nodesOf<AnimationNode>()) node->giveCountBack();
    setOnlineMode();
    SDL_GL_MakeCurrent(mWindow, mGLContext);
    SDL_GL_SetSwapInterval(1);
}

void StudioEngine::setHdr(bool on) {
    mHdr = on;
    ParticleNode::setBounded(on);
    MeshNormals::instance().straighten(on);
}

Ogre::TexturePtr StudioEngine::getShownImage() const {
    return mShownImage;
}

std::vector<unsigned char> StudioEngine::copyFrame() const {
    const auto image = getShownImage();
    if (!image) throw std::runtime_error("nothing to capture");
    auto* target = image->getBuffer()->getRenderTarget();
    std::vector<unsigned char> pixels(static_cast<size_t>(target->getWidth()) * target->getHeight() * 3);
    target->copyContentsToMemory(Ogre::Box(0, 0, target->getWidth(), target->getHeight()), Ogre::PixelBox(target->getWidth(), target->getHeight(), 1, Ogre::PF_BYTE_RGB, pixels.data()));
    return pixels;
}

Ogre::RenderTarget* StudioEngine::getPictureTarget() const {
    const auto image = getShownImage();
    return image ? image->getBuffer()->getRenderTarget() : nullptr;
}

bool StudioEngine::setImageEffect(const std::string& name, bool on) {
    const std::string material = effectMaterial(name), key = "script/" + name;
    if (!Ogre::MaterialManager::getSingleton().resourceExists(material, Ogre::RGN_AUTODETECT))
        return setCompositor(mSight.images[0].scene ? mSight.images[0].scene.target() : nullptr, name, on);     // un effet ajouté par un script
    if (!on) return mPostProcessStack->removeEffect(key), true;
    if (mPostProcessStack->findEffect(key)) return true;
    if (!mPostProcessStack->addEffect(key, material)) return false;
    mPostProcessStack->findEffect(key)->params = PostProcessStack::settings(material);      // les siens, pas ceux qu'un nœud a laissés dans la passe
    return true;
}

void StudioEngine::saveFrame(const std::string& path) {
    const auto image = getShownImage();
    if (!image) throw std::runtime_error("nothing to capture");
    image->getBuffer()->getRenderTarget()->writeContentsToFile(path);
}

void StudioEngine::resizeRenderTexture(uint32_t width, uint32_t height) {
    if (mLockedWidth && mLockedHeight) {
        width = mLockedWidth;
        height = mLockedHeight;
    }
    // Clamp to minimum 64×64 — smaller textures cause GL driver crashes
    // (e.g. ImGui panels can report 16×1 during layout).
    if (width  < 64) width  = 64;
    if (height < 64) height = 64;
    if (width != mRTWidth || height != mRTHeight) initRenderTexture(width, height);
}

void StudioEngine::forgetScene(Ogre::SceneManager* scene) {
    mStageLight.forget(scene);
    ShowCamera::instance().forgetScene(scene);
}

Ogre::Camera* StudioEngine::getShownCamera() const {
    const auto& shown = Stages::instance().getMix().to;
    return shown ? shown->getCamera() : mSceneManager->getCamera("MainCamera");
}

StudioEngine::StageImage& StudioEngine::imageOf(Sight& sight, const std::shared_ptr<Stage>& stage, const StageImage* other) {
    const auto shows = [&](const StageImage& image) { return stage ? !image.common && image.stage.lock() == stage : image.common; };
    const auto forget = [](StageImage& image) {
        image.buffers.remember({});         // les traînées d'un autre décor, ou d'un autre moment, ne le suivent pas
        image.history.fresh = true;
    };
    for (auto& image : sight.images)
        if (&image != other && shows(image)) {
            if (image.drawn + 1 < sight.composed) forget(image);        // il revient après une absence
            return image;
        }
    auto& image = &sight.images[0] == other ? sight.images[1] : sight.images[0];
    image.stage = stage;
    image.common = !stage;
    forget(image);
    return image;
}

void StudioEngine::measure(StageImage& image, const HdrChain& chain, const Ogre::Camera& camera) {
    // Une caméra sans limite au loin s'écrit 0 chez OGRE.
    const float limit = camera.getFarClipDistance();
    image.measured = {chain.getDepth(), camera.getNearClipDistance(), limit > 0.0f ? limit : 1.0e7f};
    if (mHdr) return;
    // Le rendu classique garde sa profondeur pour lui : elle est copiée.
    const auto width = image.scene->getWidth(), height = image.scene->getHeight();
    if (!image.depth || image.depth->getWidth() != width || image.depth->getHeight() != height)
        image.depth.rebuild(image.name + "_Depth", width, height, Ogre::PF_DEPTH32F, Ogre::TU_RENDERTARGET);
    GLint from = 0;
    image.scene.target()->getCustomAttribute("GL_FBOID", &from);
    const KeptGlState kept;
    gl::load();
    gl::BindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(from));
    gl::ActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, gl::idOf(image.depth.get()));
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height));
    image.measured.texture = image.depth.get();
}

Ogre::TexturePtr StudioEngine::drawStage(const std::shared_ptr<Stage>& stage, StageImage& image, HdrChain& chain,
                                         uint32_t width, uint32_t height, bool keep) {
    auto* scene = stage ? stage->getScene() : mSceneManager;
    auto* camera = stage ? stage->getCamera() : mSceneManager->getCamera("MainCamera");
    if (!image.scene || image.scene->getWidth() != width || image.scene->getHeight() != height) {
        image.scene.rebuild(image.name, width, height, Ogre::PF_R8G8B8A8, Ogre::TU_RENDERTARGET);
        image.scene.target()->setAutoUpdated(false);
        image.scene.target()->addViewport(camera);
    }
    auto* viewport = image.scene.target()->getViewport(0);
    if (viewport->getCamera() != camera) viewport->setCamera(camera);
    viewport->setBackgroundColour(stage ? stage->background : mHdr ? Ogre::ColourValue::Black : Ogre::ColourValue(0.12f, 0.12f, 0.12f));
    camera->setAspectRatio(static_cast<Ogre::Real>(width) / static_cast<Ogre::Real>(height));
    scene->setVisibilityMask(mAidsShown ? ~0u : ~kEditorAids);
    const auto& setting = mSettings[scene];
    const auto& effects = stage ? stage->getEffects() : *mPostProcessStack;
    const auto look = effects.lookOver(mLook);
    const HdrChain::View view{*scene, *camera, viewport->getBackgroundColour(), look, setting.air, setting.lens, mTime, mDt, keep};
    if (mHdr) {
        if (!chain.beforeScene) {
            chain.beforeScene = [this](const HdrChain::View& v, uint32_t w, uint32_t h) { mStageLight.prepare(v, w, h, false); };
            chain.haze = [this](const HdrChain::View& v, const HdrChain::Buffers& b) { return mStageLight.haze(v, b); };
            chain.beams = [this](const HdrChain::View& v, const HdrChain::Buffers& b) { return mStageLight.beams(v, b); };
            chain.shine = [this](const HdrChain::View& v, const HdrChain::Buffers& b, const gl::Texture& picture) { mStageLight.shine(v, b, picture); };
            chain.afterHaze = [this] { mStageLight.mistIsLaid(); };
        }
        chain.draw(view, image.history, image.scene);
    } else {
        auto& meter = Meter::instance();
        meter.mark(Meter::Steps, "Shadows and mirror");
        mStageLight.prepare(view, width, height, true);         // les matières physiques lisent aussi ces lumières
        meter.mark(Meter::Steps, "Scene");
        image.scene.target()->update();
        meter.stop(Meter::Objects);
        meter.stop(Meter::Steps);
    }
    image.measured = {};
    if (effects.needsDepth() || mPostProcessStack->needsDepth()) measure(image, chain, *camera);
    return stage ? stage->getEffects().apply(image.scene.get(), image.buffers, keep, image.measured) : image.scene.get();
}

Ogre::TexturePtr StudioEngine::mixStages(OwnedTexture& mixed, const std::string& name, const Stages::Mix& mix, const Ogre::TexturePtr& leaving, const Ogre::TexturePtr& coming) {
    const auto width = coming->getWidth(), height = coming->getHeight();
    const auto& kinds = transitionNames();
    const auto kind = std::find(kinds.begin(), kinds.end(), mix.how.kind) - kinds.begin();
    auto& textures = Ogre::TextureManager::getSingleton();
    const auto& group = Ogre::ResourceGroupManager::AUTODETECT_RESOURCE_GROUP_NAME;
    // Un masque absent, ou encore en route, laisse la place à celui d'office : jamais une image sautée.
    const auto usable = [&](const std::string& name) {
        return !name.empty() && (textures.getByName(name, group) || Ogre::ResourceGroupManager::getSingleton().resourceExistsInAnyGroup(name))
            && Preload::instance().readyPicture(name);
    };
    const std::string mask = usable(mix.how.mask) ? mix.how.mask : "transition_mask.png";
    const auto shape = textures.resourceExists(mask, group) ? textures.getByName(mask, group) : textures.load(mask, group);
    Meter::instance().mark(Meter::Steps, "Transition");
    makeDrawable(mixed, name, width, height);
    drawFullscreen(mixed, "BBFx/StageTransition", {leaving, coming, shape},
                   {{"part", mix.part()}, {"kind", static_cast<float>(kind)}, {"beats", static_cast<float>(mix.elapsed)},
                    {"aspect", static_cast<float>(width) / static_cast<float>(height)}});
    Meter::instance().stop(Meter::Steps);
    return mixed.get();
}

void StudioEngine::drawHidden(const std::shared_ptr<Stage>& stage) { drawStage(stage, mWarmingImage, mWarmingChain, 320, 180, false); }

void StudioEngine::updateRenderTarget(bool keep) {
    if (!mPostProcessStack) return;
    // Ensure we're on the main window GL context before OGRE rendering.
    // OutputManager::updateAll() may have switched to an output window context.
    SDL_GL_MakeCurrent(mWindow, mGLContext);

    if (keep)
        if (const auto& warming = Stages::instance().getWarming()) drawHidden(warming);
    mShownImage = compose(mSight, mRTWidth, mRTHeight, keep);
}

Ogre::TexturePtr StudioEngine::compose(Sight& sight, uint32_t width, uint32_t height, bool keep) {
    Ogre::TexturePtr shown;
    const auto& mix = Stages::instance().getMix();
    const StageImage* last = nullptr;       // le dernier décor dessiné : les effets communs prennent ses distances
    if (keep) ++sight.composed;
    const auto draw = [&](const std::shared_ptr<Stage>& stage, StageImage& image) {
        if (keep) image.drawn = sight.composed;
        return drawStage(stage, image, sight.chain, width, height, keep);
    };
    if (mix.part() >= 1.0f) {
        auto& image = imageOf(sight, mix.to, nullptr);
        shown = draw(mix.to, image);
        last = &image;
    } else {
        // Certains passages ne montrent qu'une des deux scènes à la fois : l'autre n'est pas dessinée (voir stage_transition.frag).
        const auto& kind = mix.how.kind;
        const float part = mix.part();
        const bool leaves = kind != "flash" && !(kind == "fade_black" && part >= 0.5f) && !(kind == "zoom" && part >= 0.75f);
        const bool comes = !(kind == "fade_black" && part < 0.5f) && !(kind == "zoom" && part <= 0.35f);
        auto* leaving = leaves ? &imageOf(sight, mix.from, nullptr) : nullptr;     // celle qui part garde sa place
        auto& coming = imageOf(sight, mix.to, leaving);
        const auto before = leaving ? draw(mix.from, *leaving) : nullptr;
        last = comes ? &coming : leaving;
        const auto after = comes ? draw(mix.to, coming) : before;
        shown = mixStages(sight.mixed, sight.name + "MixedTexture", mix, before ? before : after, after);
    }
    return mPostProcessStack->apply(shown, sight.master, keep, last->measured);
}

namespace {

/// Met la caméra d'un décor à la place d'une zone, le temps d'une image. Ce qui la suit vient avec elle.
class LentCamera {
public:
    LentCamera(Ogre::Camera* camera, const ZoneCamera& place) : mCamera(camera), mHolder(camera ? camera->getParentSceneNode() : nullptr) {
        if (!mHolder) return;
        mPosition = mHolder->getPosition();
        mTurn = mHolder->getOrientation();
        mLens = mCamera->getFOVy();
        mHolder->_setDerivedPosition(Ogre::Vector3(place.position[0], place.position[1], place.position[2]));
        mHolder->_setDerivedOrientation(place.orientation());
        mCamera->setFOVy(Ogre::Degree(place.fov));
    }
    ~LentCamera() {
        if (!mHolder) return;
        mHolder->setPosition(mPosition);
        mHolder->setOrientation(mTurn);
        mCamera->setFOVy(mLens);
    }
    LentCamera(const LentCamera&) = delete;

private:
    Ogre::Camera* mCamera;
    Ogre::SceneNode* mHolder;
    Ogre::Vector3 mPosition;
    Ogre::Quaternion mTurn;
    Ogre::Radian mLens;
};

} // namespace

void StudioEngine::drawZones() {
    const bool aids = std::exchange(mAidsShown, false);
    const auto& mix = Stages::instance().getMix();
    const auto cameraOf = [this](const std::shared_ptr<Stage>& stage) { return stage ? stage->getCamera() : mSceneManager->getCamera("MainCamera"); };
    std::set<int> drawn;
    std::vector<int> outputs;
    for (const auto& slot : mOutputManager->getAllSlots()) outputs.push_back(slot.id);
    for (const int id : outputs) {
        auto& slot = *mOutputManager->getSlot(id);
        const auto* zone = mOutputManager->zoneOf(slot);
        slot.texture.reset();
        if (!slot.visible || !zone || !zone->customCamera || !zone->camera) continue;
        auto& sight = mZoneSights[id];
        if (!sight) sight = std::make_unique<Sight>("StudioOutput" + std::to_string(id));
        const auto window = OutputManager::windowRect(slot);        // vide avant sa première image
        const LentCamera coming(cameraOf(mix.to), *zone->camera);
        const LentCamera leaving(mix.part() < 1.0f && mix.from != mix.to ? cameraOf(mix.from) : nullptr, *zone->camera);
        slot.texture = compose(*sight, std::max(64u, window.w > 0 ? static_cast<uint32_t>(window.w) : slot.width),
                               std::max(64u, window.h > 0 ? static_cast<uint32_t>(window.h) : slot.height), true);
        drawn.insert(id);
    }
    std::erase_if(mZoneSights, [&](const auto& one) { return !drawn.contains(one.first); });
    mAidsShown = aids;
}

void StudioEngine::advanceEffects(float dt) {
    mTime += dt;
    mDt = dt;
    mPostProcessStack->advance(dt);
    const auto& mix = Stages::instance().getMix();
    for (const auto& stage : {mix.from, mix.to})
        if (stage) stage->getEffects().advance(dt);
}

void StudioEngine::startEffects(float seconds) {
    mTime = seconds;
    Ogre::ControllerManager::getSingleton().setElapsedTime(seconds);
    restartChance();    // les particules d'OGRE y tirent leur place
    for (auto* node : Animator::instance()->nodesOf<AnimationNode>()) {
        node->holdCount();
        node->restartAt(seconds);
    }
    Sound::instance().restart();
    ShowCamera::instance().restartAt(RootTimeNode::instance()->getExactBeat());
    mPostProcessStack->startAt(seconds);
    for (const auto& stage : Stages::instance().all()) stage->getEffects().startAt(seconds);
    const auto forget = [](Sight& sight) {
        for (auto& image : sight.images) {
            image.buffers.remember({});
            image.history.fresh = true;
        }
        sight.master.remember({});
    };
    forget(mSight);
    for (auto& [id, sight] : mZoneSights) forget(*sight);
}

bool StudioEngine::captureFrame(const std::string& path) {
    updateRenderTarget(false);
    saveFrame(path);
    return true;
}

std::vector<unsigned char> StudioEngine::readFrame(int& width, int& height) {
    updateRenderTarget(false);
    auto* shown = getShownImage()->getBuffer()->getRenderTarget();
    width = static_cast<int>(shown->getWidth());
    height = static_cast<int>(shown->getHeight());
    std::vector<unsigned char> pixels(static_cast<size_t>(width) * height * 3);
    shown->copyContentsToMemory(Ogre::Box(0, 0, width, height), Ogre::PixelBox(width, height, 1, Ogre::PF_BYTE_RGB, pixels.data()));
    return pixels;
}

ImTextureID StudioEngine::getRenderTextureID() const {
    const auto image = getShownImage();
    if (!image) return 0;
    unsigned int glId = 0;
    image->getCustomAttribute("GLID", &glId);
    return static_cast<ImTextureID>(glId);
}

// ── Output Manager delegates (v3.4 — replaces dual output v3.3) ─────────────

bool StudioEngine::openOutputWindow(int width, int height) {
    if (!mOutputManager) return false;
    if (mOutputManager->count() > 0) return true; // already open
    return mOutputManager->addOutput(width, height) >= 0;
}

void StudioEngine::closeOutputWindow() {
    if (!mOutputManager || mOutputManager->count() == 0) return;
    std::cout << "[StudioEngine::closeOutputWindow] calling removeOutput" << std::endl;
    mOutputManager->removeOutput(mOutputManager->getAllSlots().front().id);
}

bool StudioEngine::isOutputOpen() const {
    return mOutputManager && mOutputManager->count() > 0;
}

void StudioEngine::toggleOutputFullscreen() {
    if (!mOutputManager || mOutputManager->count() == 0) return;
    mOutputManager->toggleFullscreen(mOutputManager->getAllSlots().front().id);
}

void StudioEngine::setOutputResolution(int w, int h) {
    if (!mOutputManager || mOutputManager->count() == 0) return;
    mOutputManager->setResolution(mOutputManager->getAllSlots().front().id, w, h);
}

bool StudioEngine::hasAudience() const {
    if (!mOutputManager) return false;
    const auto& slots = mOutputManager->getAllSlots();
    return std::any_of(slots.begin(), slots.end(), [](const OutputSlot& slot) { return slot.visible; });
}

void StudioEngine::updateOutputTarget() {
    if (!mOutputManager) return;
    mOutputManager->setSourceTexture(getShownImage());
    drawZones();
    mOutputManager->updateAll();
}

} // namespace bbfx
