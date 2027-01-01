#include "FogNode.h"
#include "../../core/Engine.h"

#include <algorithm>

namespace bbfx {

FogNode::FogNode(const std::string& name, Ogre::SceneManager* scene) : AnimationNode(name), mScene(scene) {
    NodeSettings(*this, mSpec)
        .choice("fog_type", "Type", "none", {"none", "linear", "exp", "exp2"}, "Mist that thickens with distance")
        .color("color", "Color", Ogre::ColourValue(0.5f, 0.5f, 0.5f))
        .number("density", "Density", 0.001f, 0.0f, 0.1f, "For exp and exp2")
        .number("start", "Start", 50.0f, 0.0f, 1000.0f, "For linear")
        .number("end", "End", 500.0f, 0.0f, 5000.0f, "For linear")
        .number("ground", "Ground mist", 0.0f, 0.0f, 0.2f, "HDR only: mist that lies on the ground")
        .number("ground_height", "Mist height", 8.0f, 0.5f, 80.0f)
        .number("patches", "Patches", 0.7f, 0.0f, 1.0f, "From an even layer to separate wisps")
        .number("drift", "Drift", 1.0f, 0.0f, 10.0f, "Speed of the mist")
        .number("dust", "Dust", 1.0f, 0.0f, 4.0f, "HDR only: how much every light beam shows");
    setParamSpec(&mSpec);
    mColor = std::make_unique<ColorSetting>(*this, mSpec, "color");
}

void FogNode::update() {
    if (!mScene) return;
    const auto& type = mSpec.getParam("fog_type")->stringVal;
    const auto color = mColor->read();
    const float density = std::max(valueOf(*this, "density"), 0.0f), start = valueOf(*this, "start"), end = valueOf(*this, "end");
    auto* engine = Engine::instance();
    const bool own = engine->drawsAir();        // l'air est alors dessiné sur l'image, pas dans chaque matière
    mScene->setFog(own || type == "none" ? Ogre::FOG_NONE : type == "linear" ? Ogre::FOG_LINEAR : type == "exp" ? Ogre::FOG_EXP : Ogre::FOG_EXP2,
                   color, density, start, end);
    auto& air = engine->settingOf(mScene).air;
    air.airColor = color;
    // Une brume linéaire est presque opaque à sa fin : trois fois la longueur caractéristique.
    air.density = type == "none" ? 0.0f : type == "linear" ? 3.0f / std::max(end - start, 1.0f) : density;
    air.steep = type == "exp2";
    air.start = type == "linear" ? std::max(start, 0.0f) : 0.0f;
    air.ground = std::max(valueOf(*this, "ground"), 0.0f);
    air.groundHeight = std::max(valueOf(*this, "ground_height"), 0.5f);         // la brume se divise par elle
    air.patches = std::clamp(valueOf(*this, "patches"), 0.0f, 1.0f);
    air.drift = valueOf(*this, "drift");
    air.dust = std::max(valueOf(*this, "dust"), 0.0f);
}

void FogNode::clear() {
    if (!mScene) return;
    mScene->setFog(Ogre::FOG_NONE);
    auto& air = Engine::instance()->settingOf(mScene).air;
    air.density = air.ground = 0.0f;
    air.dust = 1.0f;
}

void FogNode::setEnabled(bool en) {
    AnimationNode::setEnabled(en);
    if (!en) clear();
}

void FogNode::cleanup() {
    clear();
    mScene = nullptr;
}

} // namespace bbfx
