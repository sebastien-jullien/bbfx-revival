#include "TextureShareOutputNode.h"
#include "../../core/Language.h"
#include "../../core/AnimationPort.h"
#include "../StudioEngine.h"
#include <format>

namespace bbfx {

TextureShareOutputNode::TextureShareOutputNode(const std::string& name)
    : AnimationNode(name) {
    // ParamSpec
    { ParamDef d; d.name = "source_name"; d.label = "Source Name"; d.type = ParamType::STRING;
      d.stringVal = "BBFx Output"; mSpec.addParam(d); }
    { ParamDef d; d.name = "width"; d.label = "Width"; d.type = ParamType::INT;
      d.intVal = 1920; d.minVal = 64.f; d.maxVal = 7680.f; mSpec.addParam(d); }
    { ParamDef d; d.name = "height"; d.label = "Height"; d.type = ParamType::INT;
      d.intVal = 1080; d.minVal = 64.f; d.maxVal = 4320.f; mSpec.addParam(d); }
    setParamSpec(&mSpec);

    // v3.5.2 Sprint S8 Lot AT — `enabled` port provided by AnimationNode base
    // (default 1.0). This output node is off-by-default: override to 0.0 so it
    // doesn't broadcast until the user enables it.
    if (auto it = getInputs().find("enabled"); it != getInputs().end()) {
        it->second->setValue(0.0f);
    }
    setEnabled(false);   // node frozen until enabled

    // Create platform-appropriate sender via factory.
    mSender = createTextureSender();
}

TextureShareOutputNode::~TextureShareOutputNode() {
    if (mSender) mSender->release();
}

void TextureShareOutputNode::setEnabled(bool en) {
    AnimationNode::setEnabled(en);
    if (en || !mSender) return;             // le constructeur éteint le nœud avant d'avoir son émetteur
    mSender->release();
    mAsked.clear();
}

void TextureShareOutputNode::update() {
    if (!mSender) return;
    const auto& name = mSpec.getParam("source_name")->stringVal;
    const int w = mSpec.getParam("width")->intVal, h = mSpec.getParam("height")->intVal;
    // Une demande par nom et par taille : un refus n'est pas redit à chaque image.
    if (const auto asked = std::format("{}|{}x{}", name, w, h); asked != mAsked) {
        mAsked = asked;
        mSender->release();
        mSender->setName(name);
        setErrorText(mSender->init(w, h) ? "" : tr("Texture sharing is not included in this version of BBFx: nothing is sent"));
    }
    const auto* engine = dynamic_cast<StudioEngine*>(Engine::instance());
    if (!engine || !mSender->isInitialised()) return;
    if (const auto image = static_cast<unsigned int>(engine->getRenderTextureID())) mSender->sendTexture(image, w, h);
}

void TextureShareOutputNode::cleanup() {
    if (mSender) mSender->release();
    mAsked.clear();
}

} // namespace bbfx
