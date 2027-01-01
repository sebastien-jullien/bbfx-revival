#include "TextureNode.h"
#include "../SettingsManager.h"
#include "../../core/Language.h"
#include "../../core/Preload.h"

namespace bbfx {

TextureNode::TextureNode(const std::string& name) : Covering(name) {
    addInput(new AnimationPort("entity", 0.0f, true));

    ParamDef texDef;
    texDef.name = "texture";
    texDef.label = "Texture";
    texDef.type = ParamType::TEXTURE;
    mSpec.addParam(texDef);

    ParamDef lightDef;
    lightDef.name = "lighting_mode";
    lightDef.label = "Lighting";
    lightDef.type = ParamType::ENUM;
    lightDef.stringVal = SettingsManager::instance().get().defaultLightingMode;     // réglage du programme, au moment de la création
    lightDef.choices = {"unlit", "lit", "emissive"};
    mSpec.addParam(lightDef);

    ParamDef tgtDef;
    tgtDef.name = "target_entity";
    tgtDef.label = "Target Entity";
    tgtDef.type = ParamType::STRING;
    tgtDef.readOnly = true;
    tgtDef.tooltip = "Objects linked to the entity input. If several nodes dress the same object, the last one linked shows.";
    mSpec.addParam(tgtDef);

    setParamSpec(&mSpec);
}

void TextureNode::takeSettings() {
    const auto& texture = mSpec.getParam("texture")->stringVal;
    const bool there = texture.empty() || Preload::instance().exists(texture);
    setErrorText(there ? "" : trWith("texture not found: {}", texture));
    if (texture.empty() || !there) cover({});
    else if (Preload::instance().readyPicture(texture)) cover(wrapped("TexNode_", texture, mSpec.getParam("lighting_mode")->stringVal));
}

} // namespace bbfx
