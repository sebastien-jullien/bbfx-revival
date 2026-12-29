#include "Matter.h"
#include "../../core/Language.h"

#include <OgreMaterialManager.h>
#include <OgrePass.h>
#include <OgreTechnique.h>
#include <OgreTextureUnitState.h>

#include <algorithm>
#include <stdexcept>

namespace bbfx::matter {

const std::vector<Setting>& settings() {
    static const std::vector<Setting> all = {
        {"metal", trLater("Metal"), 0.0f, 0.0f, 1.0f, trLater("0: stone, plastic, glass. 1: bare metal")},
        {"roughness", trLater("Roughness"), 0.5f, 0.0f, 1.0f, trLater("0: mirror. 1: chalk")},
        {"relief", trLater("Relief"), 1.0f, 0.0f, 3.0f, trLater("How deep the bumps look")},
        {"glow", trLater("Glow"), 0.0f, 0.0f, 30.0f, trLater("Light given off"), 3},
        {"varnish", trLater("Varnish"), 0.0f, 0.0f, 1.0f, trLater("A clear coat on top")},
        {"film", trLater("Film"), 0.0f, 0.0f, 1.0f, trLater("Colors that slide with the angle, like oil or soap")},
        {"glass", trLater("Glass"), 0.0f, 0.0f, 1.0f, trLater("Shows the surroundings through the object")},
        {"opacity", trLater("Opacity"), 1.0f, 0.0f, 1.0f, trLater("Shows the scene through the object"), 3, "color"},
        {"grain", trLater("Pattern size"), 10.0f, 0.5f, 60.0f, trLater("Size of the veins, plates or cracks"), -1, "matterSize"},
        {"tile_x", trLater("Tiles across"), 1.0f, 0.1f, 20.0f, trLater("Repeats of the pictures"), 0, "tiles"},
        {"tile_y", trLater("Tiles up"), 1.0f, 0.1f, 20.0f, trLater("Repeats of the pictures"), 1, "tiles"},
    };
    return all;
}

const std::vector<Picture>& pictures() {
    static const std::vector<Picture> all = {
        {"color_picture", trLater("Color picture"), 0}, {"relief_picture", trLater("Relief picture"), 1},
        {"parts_picture", trLater("Parts picture"), 2}, {"glow_picture", trLater("Glow picture"), 3}};
    return all;
}

const std::vector<const char*>& patterns() {
    static const std::vector<const char*> all = {trLater("Plain"), trLater("Worn"), trLater("Brushed"), trLater("Marble"), trLater("Rock"), trLater("Carbon"), trLater("Wet floor"), trLater("Plates"),
                                                 trLater("Embers"), trLater("Circuits"), trLater("Hammered"), trLater("Lit bands"), trLater("Frost"), trLater("City windows")};
    return all;
}

int& revision() {
    static int count = 0;
    return count;
}

static Ogre::Pass* mainPass(const Ogre::Material& material) {
    return material.getNumTechniques() && material.getTechnique(0)->getNumPasses() ? material.getTechnique(0)->getPass(0) : nullptr;
}

bool is(const Ogre::Material& material) {
    const auto* pass = mainPass(material);
    return pass && pass->hasFragmentProgram() && pass->getFragmentProgramName() == "BBFx/MatterFragment";
}

bool is(const std::string& name) {
    const auto material = name.empty() ? nullptr : Ogre::MaterialManager::getSingleton().getByName(name, Ogre::RGN_AUTODETECT);
    return material && is(*material);
}

std::vector<std::string> library() {
    std::vector<std::string> names;
    for (const auto& [handle, resource] : Ogre::MaterialManager::getSingleton().getResourceIterator())
        if (resource->getName().rfind("Matter/", 0) == 0) names.push_back(resource->getName());
    std::sort(names.begin(), names.end());
    return names;
}

Ogre::Vector4 get(const Ogre::Material& material, const std::string& constant) {
    const auto params = mainPass(material)->getFragmentProgramParameters();
    const auto& def = params->getConstantDefinition(constant);
    const auto* value = params->getFloatPointer(def.physicalIndex);
    Ogre::Vector4 out(0.0f);
    for (size_t i = 0; i < std::min<size_t>(def.elementSize, 4); ++i) out[i] = value[i];
    return out;
}

void set(Ogre::Material& material, const std::string& constant, const Ogre::Vector4& value) {
    const auto params = mainPass(material)->getFragmentProgramParameters();
    if (params->getConstantDefinition(constant).elementSize == 1) params->setNamedConstant(constant, value.x);
    else params->setNamedConstant(constant, value);
}

float read(const Ogre::Material& material, const Setting& setting) {
    return get(material, setting.source())[std::max(setting.part, 0)];
}

void write(Ogre::Material& material, const Setting& setting, float value) {
    auto all = get(material, setting.source());
    all[std::max(setting.part, 0)] = value;
    set(material, setting.source(), all);
    if (std::string(setting.name) == "opacity") setOpacity(material, value);
}

std::string picture(const Ogre::Material& material, int unit) {
    const auto* pass = mainPass(material);
    if (unit >= static_cast<int>(pass->getNumTextureUnitStates())) return {};
    const auto& name = pass->getTextureUnitState(static_cast<unsigned short>(unit))->getTextureName();
    return name == kNoPicture ? std::string() : name;
}

void setPicture(Ogre::Material& material, int unit, const std::string& texture) {
    mainPass(material)->getTextureUnitState(static_cast<unsigned short>(unit))->setTextureName(texture.empty() ? kNoPicture : texture);
    auto there = get(material, "pictures");
    there[unit] = texture.empty() ? 0.0f : 1.0f;
    set(material, "pictures", there);
}

void setOpacity(Ogre::Material& material, float opacity, bool holes) {
    auto* pass = mainPass(material);
    const bool clear = opacity < 1.0f || holes;
    pass->setSceneBlending(clear ? Ogre::SBT_TRANSPARENT_ALPHA : Ogre::SBT_REPLACE);
    pass->setDepthWriteEnabled(!clear);
}

} // namespace bbfx::matter
