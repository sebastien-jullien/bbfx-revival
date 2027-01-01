#include "TextureBlendNode.h"
#include "../core/Language.h"
#include "../core/Animator.h"
#include "../core/DebugLog.h"
#include "../core/Preload.h"
#include <utility>
#include <OgreMaterialManager.h>
#include <OgreTechnique.h>
#include <OgrePass.h>
#include <OgreTextureManager.h>
#include <OgreTextureUnitState.h>
#include "../core/LiveMaterial.h"
#include <algorithm>
#include <iostream>

namespace bbfx {

int TextureBlendNode::sCounter = 0;

TextureBlendNode::TextureBlendNode(const std::string& name)
    : AnimationNode(name)
{
    sCounter++;

    // ParamSpec — texture inputs + blend mode + mask invert
    ParamDef texADef;
    texADef.name = "tex_a"; texADef.label = "Texture A";
    texADef.type = ParamType::TEXTURE; texADef.stringVal = "BumpyMetal.jpg";
    mSpec.addParam(texADef);

    ParamDef texBDef;
    texBDef.name = "tex_b"; texBDef.label = "Texture B";
    texBDef.type = ParamType::TEXTURE; texBDef.stringVal = "Water01.jpg";
    mSpec.addParam(texBDef);

    ParamDef maskDef;
    maskDef.name = "mask"; maskDef.label = "Mask";
    maskDef.type = ParamType::TEXTURE; maskDef.stringVal = "gradient.png";
    mSpec.addParam(maskDef);

    ParamDef bmDef;
    bmDef.name = "blend_mode"; bmDef.label = "Blend Mode";
    bmDef.type = ParamType::ENUM;
    bmDef.stringVal = "alpha";
    bmDef.choices = {"alpha", "add", "multiply", "screen"};
    mSpec.addParam(bmDef);

    ParamDef miDef;
    miDef.name = "mask_invert"; miDef.label = "Mask Invert";
    miDef.type = ParamType::BOOL; miDef.boolVal = false;
    miDef.tooltip = "Layer B shows where the mask is transparent, instead of where it is opaque.";
    mSpec.addParam(miDef);

    // Read-only mirror for the generated material name.
    ParamDef matOutDef;
    matOutDef.name = "material_out"; matOutDef.label = "Material (out)";
    matOutDef.type = ParamType::STRING; matOutDef.stringVal = "";
    matOutDef.readOnly = true;
    matOutDef.tooltip = "Read-only: live material name produced by this blend. Routable to MaterialBridgeNode.";
    mSpec.addParam(matOutDef);
    matOutDef.name = "texture_out"; matOutDef.label = "Texture (out)";
    matOutDef.tooltip = "The mix as one picture, for the nodes linked to this one.";
    mSpec.addParam(matOutDef);

    setParamSpec(&mSpec);

    // Animation ports — Layer A
    addInput(new AnimationPort("scroll_u_a", 0.0f));
    addInput(new AnimationPort("scroll_v_a", 0.0f));
    addInput(new AnimationPort("rotate_a",   0.0f));
    addInput(new AnimationPort("tex_scale_u_a", 1.0f));
    addInput(new AnimationPort("tex_scale_v_a", 1.0f));

    // Animation ports — Layer B
    addInput(new AnimationPort("scroll_u_b", 0.0f));
    addInput(new AnimationPort("scroll_v_b", 0.0f));
    addInput(new AnimationPort("rotate_b",   0.0f));
    addInput(new AnimationPort("tex_scale_u_b", 1.0f));
    addInput(new AnimationPort("tex_scale_v_b", 1.0f));

    // Mask animation — U and V offsets of the mask layer (the "sweep" of the reveal).
    addInput(new AnimationPort("mask_offset_u", 0.0f));
    addInput(new AnimationPort("mask_offset_v", 0.0f));

    // Dynamic texture sources (Pattern 3) — link a producer (TextureCycleNode, GrayscaleNode,
    // SpectrogramTextureNode…) to drive layer A / layer B textures from the DAG instead of the
    // static tex_a/tex_b params. Pulls the upstream's current_texture / texture_out / texture mirror.
    addInput(new AnimationPort("tex_a_source", 0.0f, true));   // entity-link
    addInput(new AnimationPort("tex_b_source", 0.0f, true));   // entity-link

    // Lot AU.23 — Time-integrated SPEED ports (= the 2006 `TimePulseController`).
    // Each frame: accumulator += dt * speed, then the TUS scroll/rotate/mask-offset is
    // (accumulator + corresponding static port). Lets layer A and layer B scroll continuously,
    // at OPPOSITE signs (the 2006 "two textures crossing through the mask" effect — `u_a=+s`,
    // `u_b=-s*factor`). `dt` defaults to 1/60 if not linked; `time.dt → blend.dt` is the canonical wiring.
    addInput(new AnimationPort("dt",                  1.0f / 60.0f));
    addInput(new AnimationPort("scroll_u_a_speed",    0.0f));
    addInput(new AnimationPort("scroll_v_a_speed",    0.0f));
    addInput(new AnimationPort("scroll_u_b_speed",    0.0f));
    addInput(new AnimationPort("scroll_v_b_speed",    0.0f));
    addInput(new AnimationPort("rotate_a_speed",      0.0f));
    addInput(new AnimationPort("rotate_b_speed",      0.0f));
    addInput(new AnimationPort("mask_offset_u_speed", 0.0f));
    addInput(new AnimationPort("mask_offset_v_speed", 0.0f));

    // Lot AV — Repro 2006 « Texture Set » : `factor` multiplie les vitesses de
    // layer B (cf. textureset.lua:249-255, factor négatif → sens opposé), et
    // `u_amp` / `v_amp` clampent les vitesses dans [-amp, +amp] (= les
    // setSpeedBounds du SlideControllerValue 2006). À piloter depuis un
    // TextureSetNode (port `factor`) et un JoystickRouterNode (mode scroll_gate)
    // bornés par u_amp/v_amp.
    // Défauts choisis pour rester compatible avec les tests BLD-009 préexistants
    // (speeds ±1.0/±0.5 → pas clampés) : u_amp/v_amp = 10.0 = pas de clamp en
    // pratique. Le builder demo_texture_set rebaisse à 0.2 / 0.1 pour 2006 strict.
    addInput(new AnimationPort("factor", 1.0f));
    addInput(new AnimationPort("u_amp",  10.0f));
    addInput(new AnimationPort("v_amp",  10.0f));

    // Generated material name as a number-coded "presence" (1.0 = ready, 0 = not ready).
    addOutput(new AnimationPort("material_ready", 0.0f));

    mGeneratedMaterialName = "TextureBlend/" + std::to_string(sCounter) + "/" + getName();

    // v3.5.2 Sprint S7 Lot Z — port tooltips
    setPortTooltip("scroll_u_a",     "Layer A horizontal offset, in widths of the picture.");
    setPortTooltip("scroll_v_a",     "Layer A vertical offset, in heights of the picture.");
    setPortTooltip("rotate_a",       "Layer A texture rotation (radians). Animatable.");
    setPortTooltip("tex_scale_u_a",  "Layer A horizontal tile scale (1.0 = no tiling).");
    setPortTooltip("tex_scale_v_a",  "Layer A vertical tile scale (1.0 = no tiling).");
    setPortTooltip("scroll_u_b",     "Layer B horizontal offset, in widths of the picture.");
    setPortTooltip("scroll_v_b",     "Layer B vertical offset, in heights of the picture.");
    setPortTooltip("rotate_b",       "Layer B texture rotation (radians). Animatable.");
    setPortTooltip("tex_scale_u_b",  "Layer B horizontal tile scale (1.0 = no tiling).");
    setPortTooltip("tex_scale_v_b",  "Layer B vertical tile scale (1.0 = no tiling).");
    setPortTooltip("mask_offset_u",  "Horizontal U-offset of the mask layer (slides the reveal left/right — drive it from a stick).");
    setPortTooltip("mask_offset_v",  "Vertical V-offset of the mask layer (drives the 2006 sweep transition).");
    setPortTooltip("tex_a_source",   "Entity-link: pull layer A's texture name from an upstream producer (TextureCycle current_texture, Grayscale texture_out...). Overrides the tex_a param when linked.");
    setPortTooltip("tex_b_source",   "Entity-link: pull layer B's texture name from an upstream producer. Overrides the tex_b param when linked.");
    setPortTooltip("dt",                  "Frame delta (s). Linked from time.dt — drives the *_speed integrators below. Default 1/60.");
    setPortTooltip("scroll_u_a_speed",    "Layer A U-scroll SPEED (uv units / sec). Integrated continuously by the node (= the 2006 TimePulseController).");
    setPortTooltip("scroll_v_a_speed",    "Layer A V-scroll SPEED (uv units / sec). Integrated continuously.");
    setPortTooltip("scroll_u_b_speed",    "Layer B U-scroll SPEED (uv units / sec). Set opposite sign vs. layer A for the 2006 'crossing' effect.");
    setPortTooltip("scroll_v_b_speed",    "Layer B V-scroll SPEED (uv units / sec). Integrated continuously.");
    setPortTooltip("rotate_a_speed",      "Layer A rotation SPEED (rad / sec). Integrated continuously.");
    setPortTooltip("rotate_b_speed",      "Layer B rotation SPEED (rad / sec).");
    setPortTooltip("mask_offset_u_speed", "Mask U-offset SPEED. Integrated continuously.");
    setPortTooltip("mask_offset_v_speed", "Mask V-offset SPEED (= the 2006 vsweep). Drives the continuous sweep of the reveal.");
    setPortTooltip("factor", "Multiplies the scroll speeds of layer B. Negative: the opposite direction.");
    setPortTooltip("u_amp",  "Highest horizontal scroll speed of both layers, either way.");
    setPortTooltip("v_amp",  "Highest vertical scroll speed of both layers, either way.");
    setPortTooltip("material_ready", "1 while every picture of the mix is found.");
}

void TextureBlendNode::buildMaterialIfNeeded() {
    if (mGeneratedMaterial) return;

    auto& mm = Ogre::MaterialManager::getSingleton();
    // Create the material FRESH in the DEFAULT ("General") resource group — NOT by cloning
    // BaseWhite. BaseWhite lives in OGRE's internal group, which has no resource locations
    // registered: a clone of it inherits that group, so its texture units can't resolve their
    // texture files (RustySteel.jpg, …) and the material renders blank — invisible on a
    // fullscreen overlay, BaseWhite on a mesh. A material created in "General" finds the
    // textures (the resource locations are there) and is fixed-function (proven render path,
    // same as MaterialBridge/FSO auto-wrap).
    mGeneratedMaterial = mm.getByName(mGeneratedMaterialName);
    if (!mGeneratedMaterial) {
        mGeneratedMaterial = mm.create(mGeneratedMaterialName,
                                       Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
    }

    // Ensure 3 TUS in pass 0.
    auto* pass = mGeneratedMaterial->getTechnique(0)->getPass(0);
    while (pass->getNumTextureUnitStates() < 3) {
        pass->createTextureUnitState();
    }
    // A texture compositor — display the textures directly, not lit-shaded.
    pass->setLightingEnabled(false);

    // La couche 1 est toujours le masque ; voir applyBlendMode pour A et B.

    auto* matOutMir = mSpec.getParam("material_out");
    if (matOutMir) matOutMir->stringVal = mGeneratedMaterialName;
}

void TextureBlendNode::applyBlendMode() {
    if (!mGeneratedMaterial) return;
    auto* pass = mGeneratedMaterial->getTechnique(0)->getPass(0);
    if (pass->getNumTextureUnitStates() < 3) return;
    using namespace Ogre;

    // Le résultat est « A, sauf où le masque est opaque : là, A mêlé à B ». Les trois couches se suivent, et le
    // masque ne peut régler que ce qui est posé avant lui :
    //   alpha                  : A, masque, B       B prend la place de A selon l'opacité du masque ;
    //   add, multiply, screen  : B, masque, A       le masque efface B (vers le noir, ou le blanc qui ne change
    //                                               rien à un produit), puis A s'y mêle.
    const bool fader = mBlendMode == BlendMode::Alpha;
    mLayerA = fader ? 0 : 2;
    mLayerB = fader ? 2 : 0;
    pass->getTextureUnitState(0)->setColourOperationEx(LBX_MODULATE, LBS_TEXTURE, LBS_CURRENT);
    auto* mask = pass->getTextureUnitState(1);
    auto* top = pass->getTextureUnitState(2);
    if (fader) {
        mask->setColourOperationEx(LBX_SOURCE1, LBS_CURRENT, LBS_CURRENT);
        if (mMaskInvert) mask->setAlphaOperation(LBX_SUBTRACT, LBS_MANUAL, LBS_TEXTURE, 1.0f);
        else mask->setAlphaOperation(LBX_SOURCE1, LBS_TEXTURE, LBS_CURRENT);
        top->setColourOperationEx(LBX_BLEND_CURRENT_ALPHA, LBS_TEXTURE, LBS_CURRENT);
        top->setAlphaOperation(LBX_SOURCE1, LBS_TEXTURE, LBS_CURRENT);
    } else {
        const auto none = mBlendMode == BlendMode::Multiply ? ColourValue::White : ColourValue::Black;
        if (mMaskInvert) mask->setColourOperationEx(LBX_BLEND_TEXTURE_ALPHA, LBS_MANUAL, LBS_CURRENT, none);
        else mask->setColourOperationEx(LBX_BLEND_TEXTURE_ALPHA, LBS_CURRENT, LBS_MANUAL, ColourValue::White, none);
        mask->setAlphaOperation(LBX_SOURCE1, LBS_CURRENT, LBS_CURRENT);
        const auto mix = mBlendMode == BlendMode::Add ? LBX_ADD : mBlendMode == BlendMode::Multiply ? LBX_MODULATE : LBX_ADD_SMOOTH;
        top->setColourOperationEx(mix, LBS_TEXTURE, LBS_CURRENT);
        top->setAlphaOperation(LBX_SOURCE1, LBS_CURRENT, LBS_CURRENT);
    }
    // L'opacité de l'ensemble reste celle de B, 1 d'ordinaire : le masque règle le mélange, pas la transparence.

    // A et B ont pu changer de couche : tout s'y repose.
    mPrevTexA.clear();
    mPrevTexB.clear();
    mSought[0].clear();
    mSought[2].clear();
    mPrevScrollUA = mPrevScrollUB = 999.0f;
}

void TextureBlendNode::applyTUSTransforms(int tusIndex,
                                          float scrollU, float scrollV,
                                          float rotate, float scaleU, float scaleV,
                                          float& prevU, float& prevV, float& prevR,
                                          float& prevSU, float& prevSV)
{
    if (!mGeneratedMaterial) return;
    if (scrollU == prevU && scrollV == prevV && rotate == prevR && scaleU == prevSU && scaleV == prevSV) return;
    moveLayer(*mGeneratedMaterial, static_cast<unsigned short>(tusIndex), [&](Ogre::TextureUnitState& layer) {
        layer.setTextureScroll(scrollU, scrollV);
        layer.setTextureRotate(Ogre::Radian(rotate));
        layer.setTextureScale(scaleU, scaleV);
    });
    prevU = scrollU; prevV = scrollV;
    prevR = rotate;
    prevSU = scaleU; prevSV = scaleV;
}

void TextureBlendNode::restartAt(double seconds) {
    mScrollAccumUA = mScrollAccumVA = mScrollAccumUB = mScrollAccumVB = mRotateAccumA = mRotateAccumB = mMaskAccumU = mMaskAccumV = 0.0f;
    mCarry = static_cast<float>(seconds);
}

void TextureBlendNode::update() {
    if (!mEnabled) return;

    buildMaterialIfNeeded();
    if (!mGeneratedMaterial) return;

    const auto& mode = mSpec.getParam("blend_mode")->stringVal;
    mBlendMode = mode == "add" ? BlendMode::Add : mode == "multiply" ? BlendMode::Multiply : mode == "screen" ? BlendMode::Screen : BlendMode::Alpha;
    mMaskInvert = mSpec.getParam("mask_invert")->boolVal;
    if (mBlendMode != mPrevBlendMode || mMaskInvert != mPrevMaskInvert) {
        applyBlendMode();
        rebuildShader(*mGeneratedMaterial);   // la formule du mélange est écrite dans le shader
        mPrevBlendMode = mBlendMode;
        mPrevMaskInvert = mMaskInvert;
    }

    // Pose une image sur une couche dès qu'elle existe et qu'elle est lue ; la couche garde la sienne d'ici là.
    const auto tell = [this](unsigned short layer, const std::string& missing) {
        mMissing[layer] = missing;
        setErrorText(mMissing[0] + (mMissing[0].empty() ? "" : " ") + mMissing[1] + (mMissing[1].empty() ? "" : " ") + mMissing[2]);
    };
    const auto follow = [&](unsigned short layer, const std::string& texture, std::string& shown) {
        if (texture == shown && !mMissing[layer].empty()) tell(layer, {});      // revenu à l'image montrée
        if (texture.empty() || texture == shown || !Preload::instance().readyPicture(texture)) return;
        const bool sought = std::exchange(mSought[layer], texture) == texture;  // les dossiers ne sont relus que pour un nom nouveau
        const bool found = Ogre::TextureManager::getSingleton().resourceExists(texture, Ogre::RGN_AUTODETECT) ||
                           (!sought && Ogre::ResourceGroupManager::getSingleton().resourceExistsInAnyGroup(texture));
        if (!found && sought) return;
        tell(layer, found ? std::string() : trWith("texture not found: {}", texture));
        if (!found) return;
        onEveryPass(*mGeneratedMaterial, [&](Ogre::Pass& pass) { pass.getTextureUnitState(layer)->setTextureName(texture); });
        shown = texture;
    };

    // Sync texture names. A linked `tex_a_source` / `tex_b_source` entity-link port (Pattern 3)
    // overrides the static tex_a / tex_b param — it pulls the upstream producer's mirror
    // (TextureCycle.current_texture, Grayscale.texture_out, Spectrogram.texture, …).
    auto* texAParam = mSpec.getParam("tex_a");
    auto* texBParam = mSpec.getParam("tex_b");
    auto* maskParam = mSpec.getParam("mask");
    // Lot AV.3 (I-2053 round 3) — la liste des mirrors candidats inclut un préfixe
    // spécifique par layer (`current_texture_a` pour tex_a_source, `current_texture_b`
    // pour tex_b_source) pour permettre à un nœud upstream qui expose les DEUX layers
    // côte à côte (TextureSetNode, Lot AV) de router la bonne texture vers chaque port.
    // Si ces mirrors spécifiques ne sont pas présents, on retombe sur les mirrors
    // génériques utilisés par TextureCycleNode / Grayscale / Spectrogram (compat S5).
    auto pullSourceTexture = [this](const char* portName) -> std::string {
        auto* animator = Animator::instance();
        if (!animator) return std::string();
        auto& in = getInputs();
        auto it = in.find(portName);
        if (it == in.end()) return std::string();
        // Le mirror "spécifique layer" prend la priorité quand il est non vide,
        // sinon on fallback aux mirrors génériques.
        const bool first = std::string(portName) == "tex_a_source";
        for (const auto* output : animator->getSourcePorts(it->second)) {
            if (!output->getNode()->isEnabled()) continue;      // une source éteinte rend la couche à son réglage
            const auto* sp = output->getNode()->getParamSpec();
            if (!sp) continue;
            for (const char* own : {first ? "texture_out_a" : "texture_out_b", first ? "current_texture_a" : "current_texture_b"})
                if (const auto* p = sp->getParam(own); p && !p->stringVal.empty()) return p->stringVal;
            if (auto made = offeredBy(*output, {"texture_out", "current_texture", "texture", "material_out"}); !made.empty()) return made;
        }
        return std::string();
    };
    std::string texAName = pullSourceTexture("tex_a_source");
    if (texAName.empty() && texAParam) texAName = texAParam->stringVal;
    std::string texBName = pullSourceTexture("tex_b_source");
    if (texBName.empty() && texBParam) texBName = texBParam->stringVal;

    follow(mLayerA, texAName, mPrevTexA);
    follow(mLayerB, texBName, mPrevTexB);
    if (maskParam) follow(1, maskParam->stringVal, mPrevMask);      // le masque est toujours la couche 1

    // Apply per-layer animation transforms (delta-detected internally).
    auto& in = getInputs();
    auto getf = [&in](const char* name, float def) {
        auto it = in.find(name);
        return (it != in.end()) ? it->second->getValue() : def;
    };

    // Lot AU.23 — integrate the *_speed ports over dt (= the 2006 TimePulseController).
    // The TUS scroll/rotate/mask-offset = accumulator + static port (additive).
    // OGRE wraps UVs naturally with TAM_WRAP, so the accumulators can grow unboundedly.
    {
        const float dt = getf("dt", 1.0f / 60.0f);

        const float past = dt + std::exchange(mCarry, 0.0f);
        // Lot AV — factor (multiplicateur layer B) + amps (clamp ±) à appliquer
        // AVANT intégration. Reproduction des `setSpeedBounds(-2u, 2u, -2v, 2v)`
        // + `setSpeed(u[i], v[i]) où u[2] = u[1] * factor` du 2006.
        const float factor = getf("factor", 1.0f);
        const float u_amp = std::max(0.0f, getf("u_amp", 10.0f));
        const float v_amp = std::max(0.0f, getf("v_amp", 10.0f));
        auto clamp_speed = [](float v, float amp) {
            if (v >  amp) return  amp;
            if (v < -amp) return -amp;
            return v;
        };
        const float spd_ua = clamp_speed(getf("scroll_u_a_speed", 0.0f),          u_amp);
        const float spd_va = clamp_speed(getf("scroll_v_a_speed", 0.0f),          v_amp);
        const float spd_ub = clamp_speed(getf("scroll_u_b_speed", 0.0f) * factor, u_amp);
        const float spd_vb = clamp_speed(getf("scroll_v_b_speed", 0.0f) * factor, v_amp);

        mScrollAccumUA += past * spd_ua;
        mScrollAccumVA += past * spd_va;
        mScrollAccumUB += past * spd_ub;
        mScrollAccumVB += past * spd_vb;
        mRotateAccumA  += past * getf("rotate_a_speed",   0.0f);
        mRotateAccumB  += past * getf("rotate_b_speed",   0.0f);
        mMaskAccumU    += past * getf("mask_offset_u_speed", 0.0f);
        mMaskAccumV    += past * getf("mask_offset_v_speed", 0.0f);
        static int s_dbg_n = 0;
        if (s_dbg_n++ % 60 == 0) {
            BBFX_DLOG("[BLD " << getName() << "] dt=" << dt
                      << " spdA=" << getf("scroll_u_a_speed", 0.0f)
                      << " spdB=" << getf("scroll_u_b_speed", 0.0f)
                      << " spdMV=" << getf("mask_offset_v_speed", 0.0f)
                      << " accUA=" << mScrollAccumUA
                      << " accUB=" << mScrollAccumUB
                      << " accMV=" << mMaskAccumV
                      << " mat=" << mGeneratedMaterialName
                      << " texA=" << mPrevTexA << " texB=" << mPrevTexB);
        }
    }

    applyTUSTransforms(mLayerA,
        mScrollAccumUA + getf("scroll_u_a", 0), mScrollAccumVA + getf("scroll_v_a", 0),
        mRotateAccumA  + getf("rotate_a",   0),
        getf("tex_scale_u_a", 1), getf("tex_scale_v_a", 1),
        mPrevScrollUA, mPrevScrollVA, mPrevRotateA, mPrevScaleUA, mPrevScaleVA);

    applyTUSTransforms(mLayerB,
        mScrollAccumUB + getf("scroll_u_b", 0), mScrollAccumVB + getf("scroll_v_b", 0),
        mRotateAccumB  + getf("rotate_b",   0),
        getf("tex_scale_u_b", 1), getf("tex_scale_v_b", 1),
        mPrevScrollUB, mPrevScrollVB, mPrevRotateB, mPrevScaleUB, mPrevScaleVB);

    // Mask offset (U = horizontal slide, V = the historic vertical sweep) — mask = TUS 1.
    float maskOffU = mMaskAccumU + getf("mask_offset_u", 0.0f);
    float maskOffV = mMaskAccumV + getf("mask_offset_v", 0.0f);
    if (maskOffU != mPrevMaskOffsetU || maskOffV != mPrevMaskOffsetV) {
        moveLayer(*mGeneratedMaterial, 1, [&](Ogre::TextureUnitState& layer) { layer.setTextureScroll(maskOffU, maskOffV); });
        mPrevMaskOffsetU = maskOffU;
        mPrevMaskOffsetV = maskOffV;
    }

    // Le mélange à plat, à la taille de sa plus grande couche.
    if (isPictureRead()) {
        if (!mPicture) mPicture = std::make_unique<MaterialPicture>(mGeneratedMaterialName + "/picture");
        unsigned width = 0, height = 0;
        for (const auto& name : {mPrevTexA, mPrevTexB})
            if (const auto texture = pictureTexture(name)) { width = std::max(width, texture->getWidth()); height = std::max(height, texture->getHeight()); }
        if (!width || !height) width = height = 256;
        mPicture->draw(mGeneratedMaterial, width, height);
        mSpec.getParam("texture_out")->stringVal = mPicture->getName();
    }

    // Material ready flag
    auto& out = getOutputs();
    auto itReady = out.find("material_ready");
    if (itReady != out.end()) itReady->second->setValue(mMissing[0].empty() && mMissing[1].empty() && mMissing[2].empty() ? 1.0f : 0.0f);
}

bool TextureBlendNode::isPictureRead() {
    const auto* animator = Animator::instance();
    if (!animator || std::exchange(mGraphSeen, animator->getChanges()) == animator->getChanges()) return mRead;
    bool linked = false, read = false;
    for (const auto& link : animator->getLinks()) {
        const auto* reader = link.fromNode == getName() ? animator->getRegisteredNode(link.toNode) : nullptr;
        if (!reader) continue;
        linked = true;
        const auto type = reader->getTypeName();
        read = read || (type != "MaterialBridgeNode" && type != "FullscreenOverlayNode" && type != "BillboardLayerNode");
    }
    return mRead = read || !linked;         // sans liaison, un script ou un réglage peut la nommer
}

void TextureBlendNode::cleanup() {
    if (mPicture) mPicture->release();
    if (mGeneratedMaterial) {
        Ogre::MaterialManager::getSingleton().remove(mGeneratedMaterialName);
        mGeneratedMaterial.reset();
    }
}

} // namespace bbfx
