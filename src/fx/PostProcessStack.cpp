#include "PostProcessStack.h"
#include "../core/Meter.h"
#include "../core/Engine.h"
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
#include <OgreSceneManager.h>
#include <algorithm>
#include <iostream>

namespace bbfx {

// ── Images de travail ───────────────────────────────────────────────────────

void makeDrawable(OwnedTexture& texture, const std::string& name, uint32_t width, uint32_t height) {
    if (texture && texture->getWidth() == width && texture->getHeight() == height) return;
    texture.rebuild(name, width, height, Ogre::PF_R8G8B8A8, Ogre::TU_RENDERTARGET);
    auto* target = texture.target();
    target->setAutoUpdated(false);
    auto* viewport = target->addViewport(nullptr);
    viewport->setOverlaysEnabled(false);
    viewport->setClearEveryFrame(false);
}

void drawFullscreen(OwnedTexture& target, const std::string& materialName,
                    const std::vector<Ogre::TexturePtr>& images,
                    const std::map<std::string, float>& settings, float time) {
    auto* engine = Engine::instance();
    const auto material = Ogre::MaterialManager::getSingleton().getByName(
        materialName, Ogre::ResourceGroupManager::AUTODETECT_RESOURCE_GROUP_NAME);
    if (!engine || !material || !target) return;
    material->load();
    auto* technique = material->getBestTechnique();
    if (!technique || technique->getNumPasses() == 0) return;
    auto* pass = technique->getPass(0);
    for (unsigned short i = 0; i < images.size() && i < pass->getNumTextureUnitStates(); ++i)
        if (images[i]) pass->getTextureUnitState(i)->setTexture(images[i]);
    if (pass->hasFragmentProgram()) {
        const auto values = pass->getFragmentProgramParameters();
        values->setIgnoreMissingParams(true);
        values->setNamedConstant("time", time);
        for (const auto& [name, value] : settings) values->setNamedConstant(name, value);
    }

    // Le rectangle est déjà à l'échelle de l'écran : vue et projection neutres. manualRender envoie
    // aussi matrices et réglages au programme ; sans eux, rien ne se dessine.
    auto& quad = engine->getScreenQuad();
    quad.setMaterial(material);
    auto* viewport = target.target()->getViewport(0);
    auto* system = Ogre::Root::getSingleton().getRenderSystem();
    system->_setViewport(viewport);
    system->clearFrameBuffer(Ogre::FBT_COLOUR, Ogre::ColourValue::Black);
    engine->getCommonScene()->manualRender(&quad, pass, viewport, Ogre::Affine3::IDENTITY, Ogre::Matrix4::IDENTITY);
}

void ImageBuffers::fit(uint32_t width, uint32_t height) {
    if (width == mWidth && height == mHeight) return;
    mWidth = width;
    mHeight = height;
    // Une texture pas encore demandée attend son premier usage.
    if (mPing) makeDrawable(mPing, mName + "_Ping", width, height);
    if (mPong) makeDrawable(mPong, mName + "_Pong", width, height);
    if (mPrevious) { makeDrawable(mPrevious, mName + "_Previous", width, height); remember({}); }
    forgetOwn();
}

OwnedTexture& ImageBuffers::next() {
    auto& texture = mToPing ? mPing : mPong;
    if (!texture) makeDrawable(texture, mName + (mToPing ? "_Ping" : "_Pong"), mWidth, mHeight);
    mToPing = !mToPing;
    return texture;
}

void ImageBuffers::remember(const Ogre::TexturePtr& image) {
    mHeld = image != nullptr;
    if (!image) return forgetOwn();
    if (!mPrevious) makeDrawable(mPrevious, mName + "_Previous", mWidth, mHeight);
    mPrevious->getBuffer()->blit(image->getBuffer());
}

void ImageBuffers::keepOnly(const std::vector<PostProcessEffect>& effects) {
    std::erase_if(mOwn, [&](const auto& kept) {
        return std::none_of(effects.begin(), effects.end(), [&](const auto& effect) { return effect.name == kept.first; });
    });
}

OwnedTexture& ImageBuffers::own(const std::string& effect, const Ogre::TexturePtr& received) {
    auto& texture = mOwn[effect];
    if (!texture) {
        makeDrawable(texture, mName + "_Own_" + effect, mWidth, mHeight);
        texture->getBuffer()->blit(received->getBuffer());
    }
    return texture;
}

void ImageBuffers::forgetOwn() { mOwn.clear(); }

void ImageBuffers::release() {
    forgetOwn();
    for (auto* texture : {&mPing, &mPong, &mPrevious}) texture->release();
    mHeld = false;
    mWidth = mHeight = 0;
}

// ── Effect management ────────────────────────────────────────────────────────

bool PostProcessStack::addEffect(const std::string& name, const std::string& materialName) {
    if (materialName != kLookMaterial && !Ogre::MaterialManager::getSingleton().resourceExists(materialName,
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

    // Le nom que son programme donne à la seconde image dit laquelle lui donner.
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
                    using Second = PostProcessEffect::Second;
                    for (const auto& [image, second] : {std::pair{"prevFrame", Second::PrevFrame}, {"ownFrame", Second::OwnFrame}, {"depthTex", Second::Depth}})
                        if (fpParams && fpParams->_findNamedConstantDefinition(image)) effect.second = second;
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

bool PostProcessStack::needsDepth() const {
    return std::any_of(mEffects.begin(), mEffects.end(), [](const auto& e) { return e.enabled && e.second == PostProcessEffect::Second::Depth; });
}

/// Valeurs que le programme donne lui-même : ce ne sont pas des réglages.
static bool isGiven(const std::string& name) {
    return name == "time" || name == "frames" || name == "time_speed" || name == "as_before" || name == "near_plane" || name == "far_plane";
}

std::map<std::string, float> PostProcessStack::settings(const std::string& materialName) {
    std::map<std::string, float> result;
    if (materialName == kLookMaterial) {
        for (const auto& setting : lookSettings()) result[setting.name] = setting.start;
        return result;
    }
    const auto material = Ogre::MaterialManager::getSingleton().getByName(
        materialName, Ogre::ResourceGroupManager::AUTODETECT_RESOURCE_GROUP_NAME);
    if (!material) return result;
    material->load();
    const auto* technique = material->getBestTechnique();
    if (!technique || technique->getNumPasses() == 0 || !technique->getPass(0)->hasFragmentProgram()) return result;
    // Les valeurs du programme, pas celles de la passe : un autre nœud a pu changer celles-ci.
    const auto values = technique->getPass(0)->getFragmentProgram()->getDefaultParameters();
    for (const auto& [name, constant] : values->getConstantDefinitions().map)
        if (constant.constType == Ogre::GCT_FLOAT1 && constant.arraySize == 1 && !isGiven(name) && name.find('[') == std::string::npos)
            result[name] = *values->getFloatPointer(constant.physicalIndex);
    return result;
}

// ── Rendering pipeline ───────────────────────────────────────────────────────

void PostProcessStack::advance(float dt) {
    mTime += dt;
    mFrames = dt * 60.0f;
    // Une seule fois par image : `apply` passe pour chaque sortie.
    for (auto& effect : mEffects) {
        double speed = 1.0;
        for (const char* name : {"speed", "distortionRoll"})
            if (const auto set = effect.params.find(name); set != effect.params.end()) speed = set->second;
        effect.run = effect.pace.at(mTime, speed);
    }
}

void PostProcessStack::startAt(float seconds) {
    mTime = seconds;
    for (auto& effect : mEffects) effect.pace.restart();
}

Ogre::TexturePtr PostProcessStack::apply(const Ogre::TexturePtr& source, ImageBuffers& buffers, bool keep, const ImageDepth& depth) {
    using Second = PostProcessEffect::Second;
    if (!source) return source;
    std::vector<PostProcessEffect> active;
    for (auto& e : getEffects())
        if (e.enabled && e.materialName != kLookMaterial) active.push_back(std::move(e));
    const bool veiled = mHeldPart > 0.0f || mBlackPart > 0.0f;
    if (keep && active.empty()) buffers.remember({});       // au rallumage, les traînées repartent de l'image du moment
    if (keep) buffers.keepOnly(active);
    if (active.empty() && !veiled) return source;

    buffers.fit(source->getWidth(), source->getHeight());
    if (std::any_of(active.begin(), active.end(), [](const auto& e) { return e.second == Second::PrevFrame; }) && !buffers.previous()) buffers.remember(source);
    Ogre::TexturePtr image = source;
    const auto pass = [&](const std::string& material, std::map<std::string, float> params, const Ogre::TexturePtr& second) {
        auto& target = buffers.next();
        drawFullscreen(target, material, {image, second}, params, mTime);
        image = target.get();
    };
    for (const auto& effect : active) {
        Meter::instance().mark(Meter::Effects, effect.name);
        auto params = effect.params;
        params["time_speed"] = static_cast<float>(effect.run);
        params["as_before"] = effect.asBefore ? 1.0f : 0.0f;
        if (effect.second == Second::OwnFrame) {
            // La même image redessinée n'avance pas la traînée.
            auto& own = buffers.own(effect.name, image);
            params["frames"] = keep ? mFrames : 0.0f;
            pass(effect.materialName, std::move(params), own.get());
            if (keep) own->getBuffer()->blit(image->getBuffer());
            continue;
        }
        if (effect.second == Second::Depth) {
            params["near_plane"] = depth.texture ? depth.nearPlane : 0.0f;
            params["far_plane"] = depth.texture ? depth.farPlane : 0.0f;
            pass(effect.materialName, std::move(params), depth.texture);
            continue;
        }
        if (effect.second == Second::PrevFrame) params["frames"] = keep ? mFrames : 0.0f;       // la même image redessinée n'avance pas
        pass(effect.materialName, std::move(params), effect.second == Second::PrevFrame ? buffers.previous() : Ogre::TexturePtr{});
    }
    Meter::instance().stop(Meter::Effects);

    // Les effets de traînée relisent l'image précédente, sans le voile.
    if (keep && !active.empty()) buffers.remember(image);
    if (veiled) pass("BBFx/Veil", {{"held", mHeldPart}, {"black", mBlackPart}}, mHeldTex ? mHeldTex.get() : source);
    return image;
}

Look PostProcessStack::lookOver(const Look& project) const {
    for (const auto& effect : mEffects) {
        if (!effect.enabled || effect.materialName != kLookMaterial) continue;
        Look own{effect.params, project.table};
        return own;
    }
    return project;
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

} // namespace bbfx
