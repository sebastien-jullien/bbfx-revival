#include "TextureFeedbackNode.h"
#include "../core/Animator.h"
#include <OgreTextureManager.h>
#include <OgreMaterialManager.h>
#include <OgreTechnique.h>
#include <OgrePass.h>
#include <OgreTextureUnitState.h>
#include <OgreHardwarePixelBuffer.h>
#include <OgrePixelFormat.h>
#include <iostream>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace bbfx {

int TextureFeedbackNode::sCounter = 0;

TextureFeedbackNode::TextureFeedbackNode(const std::string& name)
    : AnimationNode(name)
{
    sCounter++;

    ParamDef decayDef;
    decayDef.name = "decay"; decayDef.label = "Decay";
    decayDef.type = ParamType::FLOAT;
    decayDef.floatVal = 0.95f; decayDef.minVal = 0.0f; decayDef.maxVal = 1.0f;
    mSpec.addParam(decayDef);

    ParamDef zoomDef;
    zoomDef.name = "zoom"; zoomDef.label = "Zoom";
    zoomDef.type = ParamType::FLOAT;
    zoomDef.floatVal = 1.0f; zoomDef.minVal = 0.5f; zoomDef.maxVal = 2.0f;
    mSpec.addParam(zoomDef);

    ParamDef bmDef;
    bmDef.name = "blend_mode"; bmDef.label = "Blend Mode"; bmDef.type = ParamType::ENUM;
    bmDef.stringVal = "screen";
    bmDef.choices = {"additive", "screen", "max"};
    mSpec.addParam(bmDef);

    ParamDef matMir;
    matMir.name = "material_out"; matMir.label = "Material (out)";
    matMir.type = ParamType::STRING; matMir.stringVal = "";
    matMir.readOnly = true;
    matMir.tooltip = "Read-only: feedback RTT material name. Route to MaterialBridgeNode for mesh display.";
    mSpec.addParam(matMir);

    setParamSpec(&mSpec);

    addInput(new AnimationPort("displacement.x", 0.0f));
    addInput(new AnimationPort("displacement.y", 0.0f));
    addInput(new AnimationPort("rotate",         0.0f));
    addInput(new AnimationPort("clear",          0.0f));
    // v3.5.2 Sprint S8 Lot AL : Pattern 3 consumer for source texture.
    // When linked to an upstream `texture_out` / `material_out` mirror
    // producer (NoiseTexture, Spectrogram, Theora, etc.), the feedback
    // node forwards that texture as TUS 0 (RT layer) of its generated
    // material. This unblocks the feedback_organic preset visually
    // (was an empty black quad pre-Lot-AL).
    addInput(new AnimationPort("source_texture", 0.0f, true));

    addOutput(new AnimationPort("material_ready", 0.0f));

    mGeneratedMaterialName = "TextureFeedback/" + std::to_string(sCounter) + "/" + getName();
    mFeedbackTexName = mGeneratedMaterialName + "_fb";

    // v3.5.2 Sprint S7 Lot Z — port tooltips
    setPortTooltip("displacement.x", "Per-frame X offset applied to the previous frame before re-blitting.");
    setPortTooltip("displacement.y", "Per-frame Y offset applied to the previous frame before re-blitting.");
    setPortTooltip("rotate",         "Per-frame rotation (radians) applied to the previous frame.");
    setPortTooltip("clear",          "Trigger (rising edge) erases the trail.");
    setPortTooltip("material_ready", "Pulses 1.0 when the feedback material is bound (route -> MaterialBridge).");
    setPortTooltip("source_texture",
                   "Entity-link to upstream texture producer (NoiseTexture, Spectrogram, Theora, "
                   "Grayscale...). The source feeds the CPU feedback loop (stepFeedback) : it is "
                   "blended with the decayed/transformed previous image → real trails. Without a "
                   "source, the trail fades out.");
}

TextureFeedbackNode::~TextureFeedbackNode() {
    cleanup();
}

void TextureFeedbackNode::ensureFeedbackTexture() {
    if (!mFeedbackTex.isNull()) return;
    mFeedbackTex = Ogre::TextureManager::getSingleton().createManual(
        mFeedbackTexName, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME,
        Ogre::TEX_TYPE_2D, kFbW, kFbH, 0, Ogre::PF_BYTE_RGBA,
        Ogre::TU_DYNAMIC_WRITE_ONLY_DISCARDABLE);
    mAccum.assign(static_cast<size_t>(kFbW) * kFbH * 4, 0);
    mSrcBuf.assign(static_cast<size_t>(kFbW) * kFbH * 4, 0);
}

void TextureFeedbackNode::stepFeedback(const std::string& srcTexName, float decay,
                                       float zoom, float dx, float dy, float rot) {
    ensureFeedbackTexture();
    if (mFeedbackTex.isNull()) return;

    // 1. Lecture (downsample) de la texture source dans mSrcBuf (kFbW×kFbH RGBA).
    bool haveSrc = false;
    if (auto srcTex = srcTexName.empty() ? Ogre::TexturePtr() : Ogre::TextureManager::getSingleton().getByName(srcTexName)) {
        try {
            Ogre::PixelBox dst(kFbW, kFbH, 1, Ogre::PF_BYTE_RGBA, mSrcBuf.data());
            srcTex->getBuffer()->blitToMemory(dst);
            haveSrc = true;
        } catch (const Ogre::Exception&) { haveSrc = false; }
    }

    // 2. Nouvel accumulateur = blend( source , prev*decay transformé ).
    //    Échantillonnage inverse : pour le pixel (x,y) de sortie, on lit l'ancien
    //    accumulateur à la coordonnée transformée (zoom autour du centre + rotation
    //    + déplacement) → produit zoom/rotation/drift des traînées.
    std::vector<uint8_t> next(mAccum.size(), 0);
    const float cx = kFbW * 0.5f, cy = kFbH * 0.5f;
    const float invZoom = (zoom > 0.01f) ? 1.0f / zoom : 1.0f;
    const float cs = std::cos(-rot), sn = std::sin(-rot);
    const float offX = dx * kFbW, offY = dy * kFbH;
    auto sampleAccum = [&](float fx, float fy, int c) -> float {
        int xi = static_cast<int>(fx + 0.5f), yi = static_cast<int>(fy + 0.5f);
        if (xi < 0 || xi >= kFbW || yi < 0 || yi >= kFbH) return 0.0f;
        return mAccum[(static_cast<size_t>(yi) * kFbW + xi) * 4 + c];
    };
    for (int y = 0; y < kFbH; ++y) {
        for (int x = 0; x < kFbW; ++x) {
            // inverse transform du point courant vers l'ancien accumulateur
            float rx = (x - cx) * invZoom, ry = (y - cy) * invZoom;
            float sx = cx + (rx * cs - ry * sn) - offX;
            float sy = cy + (rx * sn + ry * cs) - offY;
            size_t idx = (static_cast<size_t>(y) * kFbW + x) * 4;
            for (int c = 0; c < 3; ++c) {
                float prev = sampleAccum(sx, sy, c) * decay;
                float src  = haveSrc ? static_cast<float>(mSrcBuf[idx + c]) : 0.0f;
                float v;
                switch (mBlendMode) {
                    case BlendMode::Additive: v = src + prev; break;
                    case BlendMode::Max:      v = std::max(src, prev); break;
                    default: /* Screen */     v = 255.0f - (255.0f - src) * (255.0f - prev) / 255.0f; break;
                }
                next[idx + c] = static_cast<uint8_t>(std::clamp(v, 0.0f, 255.0f));
            }
            next[idx + 3] = 255;
        }
    }
    mAccum.swap(next);

    // 3. Upload de l'accumulateur dans la texture dynamique.
    auto buf = mFeedbackTex->getBuffer();
    buf->lock(Ogre::HardwareBuffer::HBL_DISCARD);
    const auto& pb = buf->getCurrentLock();
    auto* outp = static_cast<uint8_t*>(pb.data);
    size_t rowBytes = static_cast<size_t>(kFbW) * 4;
    size_t dstStride = pb.rowPitch * 4;
    for (int y = 0; y < kFbH; ++y)
        std::memcpy(outp + y * dstStride, mAccum.data() + y * rowBytes, rowBytes);
    buf->unlock();
}

void TextureFeedbackNode::buildMaterialIfNeeded() {
    if (!mGeneratedMaterial.isNull()) return;
    ensureFeedbackTexture();
    // L'écho est déjà composé dans l'image : le matériau la montre telle quelle. Créé dans le
    // groupe « General » pour que ses textures se trouvent (voir TextureBlendNode).
    mGeneratedMaterial = Ogre::MaterialManager::getSingleton().create(
        mGeneratedMaterialName, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
    auto* pass = mGeneratedMaterial->getTechnique(0)->getPass(0);
    pass->setLightingEnabled(false);
    pass->createTextureUnitState(mFeedbackTexName)->setTextureAddressingMode(Ogre::TextureUnitState::TAM_CLAMP);
    if (auto* mirror = mSpec.getParam("material_out")) mirror->stringVal = mGeneratedMaterialName;
}

void TextureFeedbackNode::update() {
    if (!mEnabled) return;

    buildMaterialIfNeeded();

    auto* bmParam = mSpec.getParam("blend_mode");
    if (bmParam) {
        if      (bmParam->stringVal == "additive") mBlendMode = BlendMode::Additive;
        else if (bmParam->stringVal == "max")      mBlendMode = BlendMode::Max;
        else                                        mBlendMode = BlendMode::Screen;
    }

    // Edge-detect "clear" trigger
    auto& in = getInputs();
    auto itClear = in.find("clear");
    bool clearVal = (itClear != in.end() && itClear->second->getValue() > 0.5f);
    mWasClearedThisFrame = false;
    if (clearVal && !mPrevClearState) {
        std::fill(mAccum.begin(), mAccum.end(), 0);
        mWasClearedThisFrame = true;
    }
    mPrevClearState = clearVal;

    // Paramètres de feedback.
    {
        auto* decayP = mSpec.getParam("decay");
        auto* zoomP  = mSpec.getParam("zoom");
        mFbDecay = decayP ? std::clamp(decayP->floatVal, 0.0f, 1.0f) : 0.95f;
        mFbZoom  = zoomP  ? zoomP->floatVal  : 1.0f;
        mFbDx = mFbDy = mFbRot = 0.0f;
        if (auto it = in.find("displacement.x"); it != in.end()) mFbDx = it->second->getValue();
        if (auto it = in.find("displacement.y"); it != in.end()) mFbDy = it->second->getValue();
        if (auto it = in.find("rotate"); it != in.end()) mFbRot = it->second->getValue();
    }

    // v3.5.2 Sprint S8 Lot AL — résout la texture amont via `source_texture`.
    std::string srcTexName;
    auto* animator = Animator::instance();
    if (animator) {
        auto itSrc = in.find("source_texture");
        if (itSrc != in.end()) {
            auto sources = animator->getSourceNodes(itSrc->second);
            for (auto* src : sources) {
                if (!src) continue;
                auto* spec = src->getParamSpec();
                if (!spec) continue;
                static const char* kMirrors[] = {
                    "texture_out", "material_out", "texture", "current_texture",
                };
                for (const char* mname : kMirrors) {
                    auto* p = spec->getParam(mname);
                    if (!p || p->stringVal.empty()) continue;
                    auto t = Ogre::TextureManager::getSingleton().getByName(p->stringVal);
                    if (t.isNull()) continue;
                    srcTexName = p->stringVal;
                    goto src_bound;
                }
            }
            src_bound:;
        }
    }

    stepFeedback(srcTexName, mFbDecay, mFbZoom, mFbDx, mFbDy, mFbRot);

    auto& out = getOutputs();
    auto itReady = out.find("material_ready");
    if (itReady != out.end()) {
        itReady->second->setValue(mGeneratedMaterial.isNull() ? 0.0f : 1.0f);
    }
}

void TextureFeedbackNode::cleanup() {
    if (!mGeneratedMaterial.isNull()) {
        Ogre::MaterialManager::getSingleton().remove(mGeneratedMaterialName);
        mGeneratedMaterial.setNull();
    }
    if (!mFeedbackTex.isNull()) {
        Ogre::TextureManager::getSingleton().remove(mFeedbackTexName);
        mFeedbackTex.setNull();
    }
    mAccum.clear();
    mSrcBuf.clear();
}

} // namespace bbfx
