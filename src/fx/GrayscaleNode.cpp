#include "GrayscaleNode.h"
#include "Picture.h"
#include "../core/KeptGlState.h"
#include "../core/Language.h"
#include "../core/NodeSettings.h"
#include "../core/Preload.h"

#include <OgreTextureManager.h>

#include <algorithm>

namespace bbfx {

GrayscaleNode::GrayscaleNode(const std::string& name) : AnimationNode(name) {
    static int sCounter = 0;
    mTexName = "Grayscale/" + std::to_string(++sCounter) + "/" + getName();
    NodeSettings(*this, mSpec)
        .text("source_texture", "Source texture", "", "Picture to turn grey. A node linked to the source input takes its place", ParamType::TEXTURE)
        .link("source", "Link a video, a noise, a spectrum...: its picture turns grey")
        .number("mix", "Mix (color to gray)", 1.0f, 0.0f, 1.0f, "0: the colors. 1: grey. Link a beat detector for pulses")
        .number("intensity", "Intensity", 1.0f, 0.0f, 4.0f, "Above 1 brightens, below darkens");
    ParamDef out;
    out.name = "texture_out"; out.label = "Texture (out)"; out.type = ParamType::STRING;
    out.stringVal = mTexName; out.readOnly = true; out.tooltip = "The grey picture, for the nodes linked to this one.";
    mSpec.addParam(out);
    setParamSpec(&mSpec);
    mTex.ensure(mTexName, 4, 4);        // le nom annoncé existe tout de suite ; la taille suivra la source
    addOutput(new AnimationPort("texture_ready", 0.0f));
    setPortTooltip("texture_ready", "1 while there is a picture.");
}

GrayscaleNode::~GrayscaleNode() { cleanup(); }

void GrayscaleNode::update() {
    const auto linked = linkedPicture(*this, "source");
    const auto name = linked.empty() ? mSpec.getParam("source_texture")->stringVal : linked;
    if (!Preload::instance().readyPicture(name)) return;            // l'image d'avant reste, le temps de la lecture
    // Un nom refusé n'est plus cherché sur le disque : seulement parmi les textures, où un nœud peut l'avoir créé depuis.
    const bool known = name != mRefused || Ogre::TextureManager::getSingleton().resourceExists(name, Ogre::RGN_AUTODETECT);
    const auto source = known ? pictureTexture(name) : Ogre::TexturePtr{};
    if (known) {
        mRefused = source ? std::string() : name;
        setErrorText(source || name.empty() || !linked.empty() ? std::string() : trWith("texture not found: {}", name));
    }
    mRendered = false;
    if (source && source != mTex.get()) {
        mLastMix = std::clamp(valueOf(*this, "mix"), 0.0f, 1.0f);
        mLastIntensity = std::clamp(valueOf(*this, "intensity"), 0.0f, 4.0f);
        mTex.ensure(mTexName, source->getWidth(), source->getHeight());
        const KeptGlState kept;
        gl::drawInto(gl::idOf(mTex.get()), static_cast<int>(source->getWidth()), static_cast<int>(source->getHeight()));
        if (mProgram.use()) {
            mProgram.read("imageTex", gl::idOf(source)).set("look", mLastMix, mLastIntensity);
            gl::drawScreen();
            mRendered = true;
        }
    }
    mOutputs.at("texture_ready")->setValue(mRendered ? 1.0f : 0.0f);
}

void GrayscaleNode::cleanup() {
    mTex.release();
    mProgram.release();
    mRendered = false;
}

} // namespace bbfx
