#include "MaterialAnimNode.h"
#include "MaterialOpacity.h"
#include <algorithm>
#include <map>
#include <utility>
#include <OgreMaterialManager.h>
#include <OgreTechnique.h>
#include <OgrePass.h>
#include <OgreTextureUnitState.h>
#include <cmath>
#include <iostream>

namespace bbfx {

namespace {

struct LayerPlace { float u, v, wide, high; Ogre::Radian turn; };

/// Ce que disait une matière avant qu'on l'anime.
struct BeforeAnim {
    Ogre::ColourValue diffuse, ambient, glow;
    Ogre::SceneBlendFactor from = Ogre::SBF_ONE, to = Ogre::SBF_ZERO, alphaFrom = Ogre::SBF_ONE, alphaTo = Ogre::SBF_ZERO;
    bool lit = true, depthWrite = true;
    std::map<int, LayerPlace> layers;
    std::map<const MaterialAnimNode*, float> opacity;       // ce que demande chacun des nœuds qui l'animent
};

std::map<Ogre::Material*, BeforeAnim>& animated() {
    static std::map<Ogre::Material*, BeforeAnim> all;       // chaque nœud tient en vie la matière qu'il a prise
    return all;
}

} // namespace

MaterialAnimNode::MaterialAnimNode(const std::string& name)
    : AnimationNode(name)
{
    // ParamSpec
    ParamDef matDef;
    matDef.name = "target_material"; matDef.label = "Target Material";
    matDef.type = ParamType::MATERIAL;
    matDef.stringVal = "";
    mSpec.addParam(matDef);

    ParamDef layerDef;
    layerDef.name = "layer_index"; layerDef.label = "Layer (TUS) Index";
    layerDef.type = ParamType::INT;
    layerDef.intVal = 0; layerDef.minVal = 0; layerDef.maxVal = 7;
    mSpec.addParam(layerDef);

    setParamSpec(&mSpec);

    addInput(new AnimationPort("dt",              1.0f / 60.0f));
    addInput(new AnimationPort("scroll_u_speed",  0.0f));
    addInput(new AnimationPort("scroll_v_speed",  0.0f));
    addInput(new AnimationPort("rotate_speed",    0.0f));
    addInput(new AnimationPort("alpha",           1.0f));
    addInput(new AnimationPort("tex_scale_u",     1.0f));
    addInput(new AnimationPort("tex_scale_v",     1.0f));

    // v3.5.2 Sprint S7 Lot Z — port tooltips
    setPortTooltip("scroll_u_speed", "Horizontal scroll speed in uv units / sec applied to the target TUS.");
    setPortTooltip("scroll_v_speed", "Vertical scroll speed in uv units / sec applied to the target TUS.");
    setPortTooltip("rotate_speed",   "Texture rotation speed (radians / sec).");
    setPortTooltip("alpha",          "Material global alpha 0..1 (multiplies the TUS alpha modifier).");
    setPortTooltip("tex_scale_u",    "Horizontal texture scale (1 = no zoom).");
    setPortTooltip("tex_scale_v",    "Vertical texture scale (1 = no zoom).");
}

Ogre::MaterialPtr MaterialAnimNode::resolveMaterial() {
    if (mTargetMaterial.empty()) return Ogre::MaterialPtr();
    return Ogre::MaterialManager::getSingleton().getByName(mTargetMaterial);
}

Ogre::TextureUnitState* MaterialAnimNode::resolveTUS(Ogre::MaterialPtr& outMat) {
    outMat = resolveMaterial();
    if (!outMat) return nullptr;
    if (outMat->getNumTechniques() == 0) return nullptr;
    auto* tech = outMat->getTechnique(0);
    if (tech->getNumPasses() == 0) return nullptr;
    auto* pass = tech->getPass(0);
    if (mLayerIndex < 0 || mLayerIndex >= (int)pass->getNumTextureUnitStates()) return nullptr;
    return pass->getTextureUnitState(mLayerIndex);
}

void MaterialAnimNode::take(const Ogre::MaterialPtr& material, const Ogre::TextureUnitState& layer) {
    auto [entry, fresh] = animated().try_emplace(material.get());
    auto& was = entry->second;
    if (fresh) {
        const auto* pass = material->getTechnique(0)->getPass(0);
        was.diffuse = pass->getDiffuse();
        was.ambient = pass->getAmbient();
        was.glow = pass->getSelfIllumination();
        was.lit = pass->getLightingEnabled();
        was.depthWrite = pass->getDepthWriteEnabled();
        was.from = pass->getSourceBlendFactor();
        was.to = pass->getDestBlendFactor();
        was.alphaFrom = pass->getSourceBlendFactorAlpha();
        was.alphaTo = pass->getDestBlendFactorAlpha();
    }
    was.layers.try_emplace(mLayerIndex, LayerPlace{layer.getTextureUScroll(), layer.getTextureVScroll(),
                                                   layer.getTextureUScale(), layer.getTextureVScale(), layer.getTextureRotate()});
    mAnimated = material;
    mAnimatedLayer = mLayerIndex;
}

void MaterialAnimNode::letGo() {
    const auto material = std::exchange(mAnimated, {});
    const auto entry = material ? animated().find(material.get()) : animated().end();
    if (entry == animated().end()) return;
    auto& was = entry->second;
    if (const auto layer = was.layers.find(mAnimatedLayer); layer != was.layers.end()) {
        const LayerPlace place = layer->second;
        moveLayer(*material, static_cast<unsigned short>(mAnimatedLayer), [&place](Ogre::TextureUnitState& unit) {
            unit.setTextureScroll(place.u, place.v);
            unit.setTextureScale(place.wide, place.high);
            unit.setTextureRotate(place.turn);
        });
    }
    was.opacity.erase(this);
    if (!was.opacity.empty()) return;           // un autre nœud l'anime encore
    if (!was.lit) setUnlitOpacity(*material, 1.0f);
    bool relit = false;
    onEveryPass(*material, [&](Ogre::Pass& pass) {
        relit |= pass.getLightingEnabled() != was.lit;
        pass.setLightingEnabled(was.lit);
        pass.setDiffuse(was.diffuse);
        pass.setAmbient(was.ambient);
        pass.setSelfIllumination(was.glow);
        pass.setSeparateSceneBlending(was.from, was.to, was.alphaFrom, was.alphaTo);
        pass.setDepthWriteEnabled(was.depthWrite);
    });
    if (relit) rebuildShader(*material);
    animated().erase(entry);
}

void MaterialAnimNode::setEnabled(bool en) {
    AnimationNode::setEnabled(en);
    if (!en) letGo();
}

void MaterialAnimNode::update() {
    if (!mEnabled) return;

    mTargetMaterial = mSpec.getParam("target_material")->stringVal;
    mLayerIndex = mSpec.getParam("layer_index")->intVal;

    Ogre::MaterialPtr mat;
    const auto* tus = resolveTUS(mat);
    if (mat != mAnimated || mLayerIndex != mAnimatedLayer) letGo();
    if (!tus || !mat) return;
    if (!mAnimated) take(mat, *tus);
    auto& was = animated().at(mat.get());

    auto& in = getInputs();
    auto getf = [&in](const char* name, float def) {
        auto it = in.find(name);
        return (it != in.end()) ? it->second->getValue() : def;
    };

    const float dt = getf("dt", 0.0f) + std::exchange(mCarry, 0.0f);

    // Accumulators
    float sus = getf("scroll_u_speed", 0.0f);
    float svs = getf("scroll_v_speed", 0.0f);
    float rs  = getf("rotate_speed", 0.0f);

    mScrollUOffset = std::fmod(mScrollUOffset + sus * dt, 1.0f);
    mScrollVOffset = std::fmod(mScrollVOffset + svs * dt, 1.0f);
    mRotateOffset  = std::fmod(mRotateOffset  + rs  * dt, 6.2831853f);

    // Une taille nulle demanderait à OGRE un déplacement infini.
    const auto held = [](float scale) { return std::abs(scale) < 0.001f ? std::copysign(0.001f, scale) : scale; };
    const float scaleU = getf("tex_scale_u", 1.0f), scaleV = getf("tex_scale_v", 1.0f);
    const auto& start = was.layers.at(mLayerIndex);
    moveLayer(*mat, static_cast<unsigned short>(mLayerIndex), [&](Ogre::TextureUnitState& layer) {
        layer.setTextureScroll(start.u + mScrollUOffset, start.v + mScrollVOffset);
        layer.setTextureRotate(start.turn + Ogre::Radian(mRotateOffset));
        layer.setTextureScale(held(start.wide * scaleU), held(start.high * scaleV));
    });

    // La plus basse des opacités demandées l'emporte, quel que soit l'ordre des nœuds.
    was.opacity[this] = std::clamp(getf("alpha", 1.0f), 0.0f, 1.0f);
    float opacity = 1.0f;
    for (const auto& [node, wanted] : was.opacity) opacity = std::min(opacity, wanted);
    if (!was.lit) return setUnlitOpacity(*mat, opacity);        // elle pose tout, et rend tout
    const bool opaque = opacity >= 0.999f;
    // Une lumière s'ajoute : baisser son opacité, c'est ajouter moins. Les projets d'avant gardent leur mélange ordinaire.
    const bool glows = was.to == Ogre::SBF_ONE, adds = glows && Engine::instance()->drawsAir();
    const float light = adds && was.from != Ogre::SBF_SOURCE_ALPHA ? opacity : 1.0f;
    onEveryPass(*mat, [&](Ogre::Pass& pass) {
        pass.setDiffuse(was.diffuse.r * light, was.diffuse.g * light, was.diffuse.b * light, was.diffuse.a * opacity);
        if (glows) {
            pass.setAmbient(was.ambient * light);
            pass.setSelfIllumination(was.glow * light);
        }
        if (opaque || adds) pass.setSeparateSceneBlending(was.from, was.to, was.alphaFrom, was.alphaTo);
        else pass.setSceneBlending(Ogre::SBT_TRANSPARENT_ALPHA);
        if (opaque) pass.setDepthWriteEnabled(was.depthWrite);
    });
}

void MaterialAnimNode::cleanup() {
    letGo();
}

} // namespace bbfx
