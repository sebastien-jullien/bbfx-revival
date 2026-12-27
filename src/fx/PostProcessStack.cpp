#include "PostProcessStack.h"
#include <OgreMaterialManager.h>
#include <OgreMaterial.h>
#include <OgreGpuProgram.h>
#include <OgreGpuProgramParams.h>
#include <OgreTechnique.h>
#include <OgrePass.h>
#include <OgreTextureUnitState.h>
#include <OgreTextureManager.h>
#include <OgreRenderTexture.h>
#include <OgreHardwarePixelBuffer.h>
#include <OgreCamera.h>
#include <OgreViewport.h>
#include <OgreRoot.h>
#include <OgreRenderSystem.h>
#include <OgreRenderOperation.h>
#include <algorithm>
#include <iostream>

namespace bbfx {

PostProcessStack::PostProcessStack(Ogre::SceneManager* sm)
    : mSceneMgr(sm)
{
    // Create a fullscreen quad for rendering effects.
    // Rectangle2D with texture coordinates, covering [-1,1] clip space.
    mQuad = std::make_unique<Ogre::Rectangle2D>(true);
    mQuad->setCorners(-1.0f, 1.0f, 1.0f, -1.0f);
    mQuad->setBoundingBox(Ogre::AxisAlignedBox::BOX_INFINITE);
}

PostProcessStack::~PostProcessStack() {
    // Detach quad from scene if attached
    if (mQuadNode && mSceneMgr) {
        mQuadNode->detachAllObjects();
        mSceneMgr->destroySceneNode(mQuadNode);
        mQuadNode = nullptr;
    }
    mQuad.reset();
    destroyRTTs();
}

void PostProcessStack::init(uint32_t width, uint32_t height) {
    mOutputTex.reset();
    mWidth = width;
    mHeight = height;

    const auto make = [&](OwnedTexture& texture, const char* name) {
        texture.rebuild(name, width, height, Ogre::PF_R8G8B8A8, Ogre::TU_RENDERTARGET);
        texture.target()->setAutoUpdated(false);
        return texture.target();
    };
    mPingRT = make(mPingTex, "_PostProcess_Ping");
    mPongRT = make(mPongTex, "_PostProcess_Pong");
    mPrevFrameRT = make(mPrevFrameTex, "_PostProcess_PrevFrame");   // image précédente, pour les traînées

    // Add viewports (required for _setViewport during manual rendering).
    // We use the MainCamera but never call update() on these RTs — rendering is manual.
    if (mSceneMgr && mSceneMgr->hasCamera("MainCamera")) {
        auto* cam = mSceneMgr->getCamera("MainCamera");
        auto* vpPing = mPingRT->addViewport(cam);
        vpPing->setOverlaysEnabled(false);
        vpPing->setClearEveryFrame(false);

        auto* vpPong = mPongRT->addViewport(cam);
        vpPong->setOverlaysEnabled(false);
        vpPong->setClearEveryFrame(false);

        auto* vpPrev = mPrevFrameRT->addViewport(cam);
        vpPrev->setOverlaysEnabled(false);
        vpPrev->setClearEveryFrame(false);
    }

    std::cout << "[PostProcessStack] init " << width << "x" << height << std::endl;
}

void PostProcessStack::resize(uint32_t width, uint32_t height) {
    if (width < 64) width = 64;
    if (height < 64) height = 64;
    if (width == mWidth && height == mHeight) return;
    init(width, height);
}

void PostProcessStack::destroyRTTs() {
    mPingRT = mPongRT = mPrevFrameRT = nullptr;
    mOutputTex.reset();
    for (auto* texture : {&mPingTex, &mPongTex, &mPrevFrameTex, &mHeldTex}) texture->release();
    mWidth = mHeight = 0;
}

// ── Effect management ────────────────────────────────────────────────────────

bool PostProcessStack::addEffect(const std::string& name, const std::string& materialName) {
    if (!Ogre::MaterialManager::getSingleton().resourceExists(materialName,
            Ogre::ResourceGroupManager::AUTODETECT_RESOURCE_GROUP_NAME)) {
        std::cerr << "[PostProcessStack] addEffect: material '" << materialName
                  << "' not found" << std::endl;
        return false;
    }
    for (auto& e : mEffects) {
        if (e.name == name) {
            std::cerr << "[PostProcessStack] addEffect: '" << name
                      << "' already exists" << std::endl;
            return false;
        }
    }

    PostProcessEffect effect;
    effect.name = name;
    effect.materialName = materialName;
    effect.order = mEffects.empty() ? 0 : mEffects.back().order + 1;

    // Auto-detect if this effect uses prevFrame feedback
    auto mat = Ogre::MaterialManager::getSingleton().getByName(materialName,
        Ogre::ResourceGroupManager::AUTODETECT_RESOURCE_GROUP_NAME);
    if (mat) {
        mat->load();
        auto* tech = mat->getBestTechnique();
        if (tech && tech->getNumPasses() > 0) {
            auto* pass = tech->getPass(0);
            if (pass->hasFragmentProgram()) {
                try {
                    auto fpParams = pass->getFragmentProgramParameters();
                    if (fpParams && fpParams->_findNamedConstantDefinition("prevFrame")) {
                        effect.needsPrevFrame = true;
                    }
                } catch (...) {}
            }
        }
    }

    mEffects.push_back(std::move(effect));
    return true;
}

bool PostProcessStack::removeEffect(const std::string& name) {
    auto it = std::find_if(mEffects.begin(), mEffects.end(),
        [&](const PostProcessEffect& e) { return e.name == name; });
    if (it == mEffects.end()) return false;
    mEffects.erase(it);
    return true;
}

bool PostProcessStack::reorder(const std::string& name, int newPosition) {
    auto it = std::find_if(mEffects.begin(), mEffects.end(),
        [&](const PostProcessEffect& e) { return e.name == name; });
    if (it == mEffects.end()) return false;
    it->order = newPosition;
    std::stable_sort(mEffects.begin(), mEffects.end(),
        [](const PostProcessEffect& a, const PostProcessEffect& b) {
            return a.order < b.order;
        });
    return true;
}

bool PostProcessStack::setEnabled(const std::string& name, bool enabled) {
    auto* e = findEffect(name);
    if (!e) return false;
    e->enabled = enabled;
    return true;
}

bool PostProcessStack::setParam(const std::string& effectName,
                                 const std::string& param, float value) {
    auto* e = findEffect(effectName);
    if (!e) return false;
    e->params[param] = value;
    return true;
}

std::vector<PostProcessEffect> PostProcessStack::getEffects() const {
    auto sorted = mEffects;
    std::stable_sort(sorted.begin(), sorted.end(),
        [](const PostProcessEffect& a, const PostProcessEffect& b) {
            return a.order < b.order;
        });
    return sorted;
}

PostProcessEffect* PostProcessStack::findEffect(const std::string& name) {
    for (auto& e : mEffects) {
        if (e.name == name) return &e;
    }
    return nullptr;
}

void PostProcessStack::clear() {
    mEffects.clear();
}

bool PostProcessStack::hasActiveEffects() const {
    for (auto& e : mEffects) {
        if (e.enabled) return true;
    }
    return false;
}

std::map<std::string, float> PostProcessStack::settings(const std::string& materialName) {
    std::map<std::string, float> result;
    const auto material = Ogre::MaterialManager::getSingleton().getByName(
        materialName, Ogre::ResourceGroupManager::AUTODETECT_RESOURCE_GROUP_NAME);
    if (!material) return result;
    material->load();
    const auto* technique = material->getBestTechnique();
    if (!technique || technique->getNumPasses() == 0 || !technique->getPass(0)->hasFragmentProgram()) return result;
    // Les valeurs du programme, pas celles de la passe : un autre nœud a pu changer celles-ci.
    const auto values = technique->getPass(0)->getFragmentProgram()->getDefaultParameters();
    for (const auto& [name, constant] : values->getConstantDefinitions().map)
        if (constant.constType == Ogre::GCT_FLOAT1 && constant.arraySize == 1 && name != "time" && name.find('[') == std::string::npos)
            result[name] = *values->getFloatPointer(constant.physicalIndex);
    return result;
}

// ── Rendering pipeline ───────────────────────────────────────────────────────

void PostProcessStack::apply(const Ogre::TexturePtr& source, bool keep) {
    if (!source) return;

    std::vector<PostProcessEffect> active;
    for (auto& e : getEffects())
        if (e.enabled) active.push_back(std::move(e));
    const bool veiled = mHeldPart > 0.0f || mBlackPart > 0.0f;
    if (active.empty() && !veiled) {
        mOutputTex.reset();
        return;
    }
    if (!mPingRT || !mPongRT) init(source->getWidth(), source->getHeight());

    Ogre::TexturePtr image = source;
    bool toPing = true;
    const auto pass = [&](const std::string& material, const std::map<std::string, float>& params, const Ogre::TexturePtr& second) {
        renderQuad(toPing ? mPingRT : mPongRT, image, material, params, second);
        image = (toPing ? mPingTex : mPongTex).get();
        toPing = !toPing;
    };
    for (const auto& effect : active)
        pass(effect.materialName, effect.params, effect.needsPrevFrame ? mPrevFrameTex.get() : Ogre::TexturePtr{});

    // Les effets de traînée relisent l'image précédente, sans le voile.
    if (keep && !active.empty()) mPrevFrameTex->getBuffer()->blit(image->getBuffer());
    if (veiled) pass("BBFx/Veil", {{"held", mHeldPart}, {"black", mBlackPart}}, mHeldTex ? mHeldTex.get() : source);
    mOutputTex = image;
}

void PostProcessStack::hold(const Ogre::TexturePtr& image) {
    if (!image) return;
    mHeldTex.rebuild("_PostProcess_Held", image->getWidth(), image->getHeight(), Ogre::PF_R8G8B8A8, Ogre::TU_RENDERTARGET);
    mHeldTex->getBuffer()->blit(image->getBuffer());
}

void PostProcessStack::setVeil(float held, float black) {
    mHeldPart = std::clamp(held, 0.0f, 1.0f);
    mBlackPart = std::clamp(black, 0.0f, 1.0f);
    if (mHeldPart == 0.0f) mHeldTex.release();
}

void PostProcessStack::renderQuad(Ogre::RenderTexture* target,
                                   Ogre::TexturePtr source,
                                   const std::string& materialName,
                                   const std::map<std::string, float>& params,
                                   const Ogre::TexturePtr& second) {
    if (!target || !source || !mQuad || !mSceneMgr) return;

    auto* rs = Ogre::Root::getSingleton().getRenderSystem();
    if (!rs) return;

    // Get the material
    auto mat = Ogre::MaterialManager::getSingleton().getByName(
        materialName, Ogre::ResourceGroupManager::AUTODETECT_RESOURCE_GROUP_NAME);
    if (!mat) return;
    mat->load();

    auto* tech = mat->getBestTechnique();
    if (!tech || tech->getNumPasses() == 0) return;
    auto* pass = tech->getPass(0);

    // Bind the source texture to texture unit 0 (RT slot)
    if (pass->getNumTextureUnitStates() > 0) {
        auto* tus = pass->getTextureUnitState(0);
        tus->setTexture(source);
    }

    if (second && pass->getNumTextureUnitStates() > 1) pass->getTextureUnitState(1)->setTexture(second);

    // Set fragment program parameters (time + user params)
    if (pass->hasFragmentProgram()) {
        auto fpParams = pass->getFragmentProgramParameters();
        if (fpParams) {
            fpParams->setIgnoreMissingParams(true);
            fpParams->setNamedConstant("time", mTime);
            for (auto& [name, value] : params) fpParams->setNamedConstant(name, value);
        }
    }

    // Le rectangle est déjà à l'échelle de l'écran : vue et projection neutres. manualRender envoie
    // aussi matrices et réglages au programme ; sans eux, rien ne se dessine.
    mQuad->setMaterial(mat);
    auto* viewport = target->getViewport(0);
    rs->_setViewport(viewport);
    rs->clearFrameBuffer(Ogre::FBT_COLOUR, Ogre::ColourValue::Black);
    mSceneMgr->manualRender(mQuad.get(), pass, viewport, Ogre::Affine3::IDENTITY, Ogre::Matrix4::IDENTITY);
}

} // namespace bbfx
