#include "TextureFeedbackNode.h"
#include "Picture.h"
#include "../core/KeptGlState.h"
#include "../core/NodeSettings.h"
#include "../core/PrimitiveNodes.h"

#include <utility>
#include <OgreHardwarePixelBuffer.h>
#include <OgreMaterialManager.h>
#include <OgrePass.h>
#include <OgreTechnique.h>
#include <OgreTextureUnitState.h>

#include <algorithm>
#include <cmath>

namespace bbfx {

static constexpr unsigned kLeast = 256, kMost = 1920;

TextureFeedbackNode::TextureFeedbackNode(const std::string& name) : AnimationNode(name) {
    static int sCounter = 0;
    mMaterialName = "TextureFeedback/" + std::to_string(++sCounter) + "/" + getName();
    mTextureName = mMaterialName + "_fb";
    NodeSettings(*this, mSpec)
        .number("decay", "Decay", 0.95f, 0.0f, 1.0f, "What is left of the trail after each picture, at 60 pictures a second")
        .number("zoom", "Zoom", 1.0f, 0.5f, 2.0f, "Above 1 the trail comes closer, below it goes away")
        .choice("blend_mode", "Blend Mode", "screen", {"additive", "screen", "max"});
    const auto mirror = [this](const char* id, const char* label, const std::string& value) {
        ParamDef def;
        def.name = id; def.label = label; def.type = ParamType::STRING;
        def.stringVal = value; def.readOnly = true; def.tooltip = "The trail, for the nodes linked to this one.";
        mSpec.addParam(def);
    };
    mirror("material_out", "Material (out)", mMaterialName);
    mirror("texture_out", "Texture (out)", mTextureName);
    setParamSpec(&mSpec);
    NodeSettings(*this, mSpec)
        .input("displacement.x", 0.0f, "Slides the trail across at each picture.")
        .input("displacement.y", 0.0f, "Slides the trail down at each picture.")
        .input("rotate", 0.0f, "Turns the trail at each picture, in radians.")
        .input("clear", 0.0f, "Going above 0.5 erases the trail.")
        .link("source_texture", "Link a video, a noise, a spectrum...: its picture leaves the trail. Without it, the trail fades out.");
    addOutput(new AnimationPort("material_ready", 0.0f));
    setPortTooltip("material_ready", "1 while there is a picture.");

    mShown.ensure(mTextureName, kLeast, kLeast);
    // Créée dans le groupe « General » pour que ses textures se trouvent (voir TextureBlendNode).
    mMaterial = Ogre::MaterialManager::getSingleton().create(mMaterialName, Ogre::RGN_DEFAULT);
    auto* pass = mMaterial->getTechnique(0)->getPass(0);
    pass->setLightingEnabled(false);
    pass->createTextureUnitState(mTextureName)->setTextureAddressingMode(Ogre::TextureUnitState::TAM_CLAMP);
}

TextureFeedbackNode::~TextureFeedbackNode() { cleanup(); }

void TextureFeedbackNode::update() {
    const auto in = [this](const char* port) { return valueOf(*this, port); };
    const auto& blend = mSpec.getParam("blend_mode")->stringVal;
    mBlendMode = blend == "additive" ? BlendMode::Additive : blend == "max" ? BlendMode::Max : BlendMode::Screen;
    const bool clear = in("clear") > 0.5f;
    const bool restart = std::exchange(mRestart, false);
    mCleared = restart || (clear && !mWantedClear);
    mWantedClear = clear;

    const auto source = pictureTexture(linkedPicture(*this, "source_texture"));
    if (source && source != mShown.get()) {
        const auto [width, height] = fitted(source->getWidth(), source->getHeight(), kLeast, kMost);
        mShown.ensure(mTextureName, width, height);
    }
    const int width = static_cast<int>(mShown->getWidth()), height = static_cast<int>(mShown->getHeight());

    // Réglages donnés pour 60 images par seconde.
    const auto* time = RootTimeNode::instance();
    const float frames = std::clamp(time ? time->getOutputs().at("dt")->getValue() * 60.0f : 1.0f, 0.0f, 6.0f);
    const float turn = in("rotate") * frames, zoom = std::pow(std::max(in("zoom"), 0.01f), frames);
    const float decay = std::clamp(in("decay"), 0.0f, 1.0f);

    const KeptGlState kept;
    for (auto& echo : mEcho) echo.ensure(width, height, GL_RGBA16F);
    if (mCleared) {
        const float black[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        for (auto& echo : mEcho) { gl::drawInto(echo); gl::ClearBufferfv(GL_COLOR, 0, black); }
    }
    bool shown = false;
    const auto& before = mEcho[mNow];
    const auto& next = mEcho[1 - mNow];
    gl::drawInto(next);
    if (mStep.use()) {
        mStep.read("beforeTex", before.id()).read("sourceTex", source ? gl::idOf(source) : before.id())
            .set("way", Ogre::Vector4(decay, 1.0f / zoom, std::cos(turn), std::sin(turn)))
            .set("shift", Ogre::Vector4(in("displacement.x") * frames, in("displacement.y") * frames, static_cast<float>(mBlendMode), source ? 1.0f : 0.0f))
            .set("shape", static_cast<float>(width) / static_cast<float>(height)).set("frames", frames);
        gl::drawScreen();
        mNow = 1 - mNow;
        gl::drawInto(gl::idOf(mShown.get()), width, height);
        if (mCopy.use()) {
            mCopy.read("imageTex", mEcho[mNow].id());
            gl::drawScreen();
            shown = true;
        }
    }
    mOutputs.at("material_ready")->setValue(shown ? 1.0f : 0.0f);
}

std::vector<std::uint8_t> TextureFeedbackNode::getTrail() const {
    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(mShown->getWidth()) * mShown->getHeight() * 4);
    mShown->getBuffer()->blitToMemory(Ogre::PixelBox(mShown->getWidth(), mShown->getHeight(), 1, Ogre::PF_BYTE_RGBA, pixels.data()));
    return pixels;
}

void TextureFeedbackNode::cleanup() {
    if (mMaterial) Ogre::MaterialManager::getSingleton().remove(mMaterial);
    mMaterial.reset();
    mShown.release();
    for (auto& echo : mEcho) echo.release();
    mStep.release();
    mCopy.release();
}

} // namespace bbfx
