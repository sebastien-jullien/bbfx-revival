#include "StudioEngine.h"
#include "../core/MeshNormals.h"
#include "../core/Meter.h"
#include "ShowCamera.h"
#include "nodes/ParticleNode.h"
#include "../core/Animator.h"
#include "../core/PrimitiveNodes.h"
#include "../core/Score.h"
#include "../core/Version.h"   // v3.5.2 Sprint S8 Lot AU — BBFX_VERSION_STRING

#include <algorithm>
#include <OgreMaterialManager.h>
#include <OgreTextureManager.h>
#include <OgreHardwarePixelBuffer.h>
#include <OgreCamera.h>
#include <OgreViewport.h>
#include <OgreColourValue.h>
#include <OgreRoot.h>

#include <iostream>

namespace bbfx {

StudioEngine::StudioEngine(sol::state& lua)
    // Phase 1: SDL3 init + window with OpenGL flag, defer OGRE init.
    : Engine(lua, SDL_WINDOW_OPENGL, true)
{
    // Set OpenGL attributes BEFORE creating the GL context.
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    if (std::getenv("BBFX_GL_DEBUG")) SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_DEBUG_FLAG);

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
    mMixed.release();
    mMasterBuffers.release();
    mChain.release();
    mWarmingChain.release();
    mStageLight.release();
    for (auto* image : {&mImages[0], &mImages[1], &mWarmingImage}) {
        image->scene.release();
        image->buffers.release();
        image->history.release();
    }
    gl::releaseShared();

    if (mGLContext) {
        SDL_GL_DestroyContext(mGLContext);
        mGLContext = nullptr;
    }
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
        return setCompositor(mImages[0].scene ? mImages[0].scene.target() : nullptr, name, on);     // un effet ajouté par un script
    if (!on) return mPostProcessStack->removeEffect(key), true;
    return mPostProcessStack->findEffect(key) || mPostProcessStack->addEffect(key, material);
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

StudioEngine::StageImage& StudioEngine::imageOf(const std::shared_ptr<Stage>& stage, const StageImage* other) {
    const auto shows = [&](const StageImage& image) { return stage ? !image.common && image.stage.lock() == stage : image.common; };
    for (auto& image : mImages)
        if (&image != other && shows(image)) return image;
    auto& image = &mImages[0] == other ? mImages[1] : mImages[0];
    image.stage = stage;
    image.common = !stage;
    image.buffers.remember({});         // les traînées d'un autre décor ne le suivent pas
    image.history.fresh = true;
    return image;
}

Ogre::TexturePtr StudioEngine::drawStage(const std::shared_ptr<Stage>& stage, StageImage& image,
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
        auto& chain = &image == &mWarmingImage ? mWarmingChain : mChain;
        if (!chain.beforeScene) {
            chain.beforeScene = [this](const HdrChain::View& v, uint32_t w, uint32_t h) { mStageLight.prepare(v, w, h); };
            chain.haze = [this](const HdrChain::View& v, const HdrChain::Buffers& b) { return mStageLight.haze(v, b); };
            chain.afterHaze = [this] { mStageLight.mistIsLaid(); };
        }
        chain.draw(view, image.history, image.scene);
    } else {
        auto& meter = Meter::instance();
        meter.mark(Meter::Steps, "Shadows and mirror");
        mStageLight.prepare(view, width, height);       // les matières physiques lisent aussi ces lumières
        meter.mark(Meter::Steps, "Scene");
        image.scene.target()->update();
        meter.stop(Meter::Objects);
        meter.stop(Meter::Steps);
    }
    return stage ? stage->getEffects().apply(image.scene.get(), image.buffers, keep) : image.scene.get();
}

Ogre::TexturePtr StudioEngine::mixStages(const Stages::Mix& mix, const Ogre::TexturePtr& leaving, const Ogre::TexturePtr& coming) {
    const auto& kinds = transitionNames();
    const auto kind = std::find(kinds.begin(), kinds.end(), mix.how.kind) - kinds.begin();
    auto& textures = Ogre::TextureManager::getSingleton();
    const std::string mask = mix.how.mask.empty() ? "transition_mask.png" : mix.how.mask;
    const auto& group = Ogre::ResourceGroupManager::AUTODETECT_RESOURCE_GROUP_NAME;
    const auto shape = textures.resourceExists(mask, group) ? textures.getByName(mask, group) : textures.load(mask, group);
    Meter::instance().mark(Meter::Steps, "Transition");
    makeDrawable(mMixed, "StudioMixedTexture", mRTWidth, mRTHeight);
    drawFullscreen(mMixed, "BBFx/StageTransition", {leaving, coming, shape},
                   {{"part", mix.part()}, {"kind", static_cast<float>(kind)}, {"beats", static_cast<float>(mix.elapsed)},
                    {"aspect", static_cast<float>(mRTWidth) / static_cast<float>(mRTHeight)}});
    Meter::instance().stop(Meter::Steps);
    return mMixed.get();
}

void StudioEngine::updateRenderTarget(bool keep) {
    if (!mPostProcessStack) return;
    // Ensure we're on the main window GL context before OGRE rendering.
    // OutputManager::updateAll() may have switched to an output window context.
    SDL_GL_MakeCurrent(mWindow, mGLContext);

    auto& stages = Stages::instance();
    if (keep)
        if (const auto& warming = stages.getWarming()) drawStage(warming, mWarmingImage, 320, 180, false);
    const auto& mix = stages.getMix();
    if (mix.part() >= 1.0f) {
        mShownImage = drawStage(mix.to, imageOf(mix.to, nullptr), mRTWidth, mRTHeight, keep);
    } else {
        // Certains passages ne montrent qu'une des deux scènes à la fois : l'autre n'est pas dessinée (voir stage_transition.frag).
        const auto& kind = mix.how.kind;
        const float part = mix.part();
        const bool leaves = kind != "flash" && !(kind == "fade_black" && part >= 0.5f) && !(kind == "zoom" && part >= 0.75f);
        const bool comes = !(kind == "fade_black" && part < 0.5f) && !(kind == "zoom" && part <= 0.35f);
        auto& coming = imageOf(mix.to, nullptr);
        const auto before = leaves ? drawStage(mix.from, imageOf(mix.from, &coming), mRTWidth, mRTHeight, keep) : nullptr;
        const auto after = comes ? drawStage(mix.to, coming, mRTWidth, mRTHeight, keep) : before;
        mShownImage = mixStages(mix, before ? before : after, after);
    }
    mShownImage = mPostProcessStack->apply(mShownImage, mMasterBuffers, keep);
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
    mPostProcessStack->startAt(seconds);
    for (const auto& stage : Stages::instance().all()) stage->getEffects().startAt(seconds);
    for (auto& image : mImages) {
        image.buffers.remember({});
        image.history.fresh = true;
    }
    mMasterBuffers.remember({});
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
    mOutputManager->updateAll();
}

} // namespace bbfx
