#include "MaterialNode.h"
#include "../../core/Language.h"
#include "../../core/Preload.h"
#include "../render/Matter.h"
#include <OgreMaterialManager.h>

namespace bbfx {

MaterialNode::MaterialNode(const std::string& name)
    : Covering(name)
{
    addInput(new AnimationPort("entity", 0.0f, true));

    ParamDef matDef;
    matDef.name = "material";
    matDef.label = "Material";
    matDef.type = ParamType::MATERIAL;
    matDef.stringVal = "";
    mSpec.addParam(matDef);

    ParamDef tgtDef;
    tgtDef.name = "target_entity";
    tgtDef.label = "Target Entity";
    tgtDef.type = ParamType::STRING;
    tgtDef.stringVal = "";
    tgtDef.readOnly = true; // N1 — mirror read-only de la cible résolue via le port `entity`
    tgtDef.tooltip = "Objects linked to the entity input. If several nodes dress the same object, the last one linked shows.";
    mSpec.addParam(tgtDef);

    NodeSettings add(*this, mSpec);
    add.color("color", "Color", Ogre::ColourValue(0.8f, 0.8f, 0.8f), "Physical materials (Matter/...) only, like the settings below");
    for (const auto& setting : matter::settings()) add.number(setting.name, setting.label, setting.value, setting.low, setting.high, setting.tip);
    add.color("glow_color", "Glow color", Ogre::ColourValue::White);
    for (const auto& picture : matter::pictures()) add.text(picture.name, picture.label, "", "", ParamType::TEXTURE);
    ParamDef filled;                    // matière dont les entrées portent les valeurs
    filled.name = "filled_from";
    filled.type = ParamType::STRING;
    filled.hidden = true;
    mSpec.addParam(filled);

    setParamSpec(&mSpec);
    mColor = std::make_unique<ColorSetting>(*this, mSpec, "color");
    mGlowColor = std::make_unique<ColorSetting>(*this, mSpec, "glow_color");
}

MaterialNode::~MaterialNode() {
    if (mCopy) Ogre::MaterialManager::getSingleton().remove(mCopy);
}

static Ogre::Vector4 withPart(const Ogre::ColourValue& c, float w) { return {c.r, c.g, c.b, w}; }

void MaterialNode::rebuildFromParams() {
    // Réglages rouverts ou écrits dans un preset : ceux qui sont donnés passent avant ceux de la matière.
    auto& filled = mSpec.getParam("filled_from")->stringVal;
    const auto& name = mSpec.getParam("material")->stringVal;
    if (filled == name || !matter::is(name)) return;
    const auto material = Ogre::MaterialManager::getSingleton().getByName(name, Ogre::RGN_AUTODETECT);
    for (const auto& setting : matter::settings()) {
        auto* param = mSpec.getParam(setting.name);
        if (!param->given) param->floatVal = matter::read(*material, setting);
        getInputs().at(setting.name)->setValue(param->floatVal);
    }
    for (const auto& [param, constant] : {std::pair{"color", "color"}, std::pair{"glow_color", "glow"}}) {
        auto* color = mSpec.getParam(param);
        const auto value = matter::get(*material, constant);
        if (!color->given) for (int i = 0; i < 3; ++i) color->colorVal[i] = value[i];
    }
    for (const auto& picture : matter::pictures())
        if (auto* param = mSpec.getParam(picture.name); !param->given) param->stringVal = matter::picture(*material, picture.unit);
    filled = name;
}

void MaterialNode::chooseMaterial(const std::string& name) {
    mChosen = name;
    auto& materials = Ogre::MaterialManager::getSingleton();
    if (!matter::is(name)) {
        cover(name);
        return;
    }
    // Un autre choix part de ses propres valeurs : celles de la matière d'avant ne le suivent pas.
    if (auto* filled = mSpec.getParam("filled_from"); filled->stringVal != name) {
        const bool first = filled->stringVal.empty();
        if (!first) for (auto& param : mSpec.getParams()) param.given = false;
        rebuildFromParams();
    }
    static int sCopies = 0;
    const auto before = mCopy;
    const auto source = materials.getByName(name, Ogre::RGN_AUTODETECT);
    source->load();
    mCopy = source->clone("MatNode_" + std::to_string(++sCopies), Ogre::RGN_DEFAULT);
    mSet.clear();
    updateCopy();
    cover(mCopy->getName());
    if (before) materials.remove(before);
}

void MaterialNode::updateCopy() {
    if (!mCopy) return;
    const auto changed = [this](const std::string& key, float value) {
        const auto known = mSet.find(key);
        if (known != mSet.end() && known->second == value) return false;
        mSet[key] = value;
        return true;
    };
    for (const auto& setting : matter::settings())
        if (const float value = valueOf(*this, setting.name); changed(setting.name, value)) matter::write(*mCopy, setting, value);
    const auto paint = [&](ColorSetting& field, const char* constant) {
        const auto color = field.read();
        bool moved = false;
        for (int i = 0; i < 3; ++i) moved |= changed(constant + std::to_string(i), color[i]);
        if (moved) matter::set(*mCopy, constant, withPart(color, matter::get(*mCopy, constant).w));
    };
    paint(*mColor, "color");
    paint(*mGlowColor, "glow");
    for (const auto& picture : matter::pictures())
        if (const auto& wanted = mSpec.getParam(picture.name)->stringVal; wanted != matter::picture(*mCopy, picture.unit) && Preload::instance().readyPicture(wanted))
            matter::setPicture(*mCopy, picture.unit, wanted);
}

void MaterialNode::takeSettings() {
    const auto& wanted = mSpec.getParam("material")->stringVal;
    // Une matière introuvable est signalée ; elle est posée dès qu'elle existe.
    const bool missing = !wanted.empty() && !Ogre::MaterialManager::getSingleton().getByName(wanted, Ogre::RGN_AUTODETECT);
    setErrorText(missing ? trWith("Material not found: {}", wanted) : "");
    if (wanted.empty()) {
        mChosen.clear();
        cover({});
    } else if (!missing && wanted != mChosen && Preload::instance().ready(wanted)) {
        chooseMaterial(wanted);
    }
    if (mCopy && getCover() == mCopy->getName()) updateCopy();
}

} // namespace bbfx
