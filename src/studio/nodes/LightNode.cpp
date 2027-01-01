#include "LightNode.h"
#include "Placed.h"

#include <algorithm>

namespace bbfx {

static int sLightCounter = 0;

LightNode::LightNode(const std::string& name, Ogre::SceneManager* scene)
    : AnimationNode(name), mScene(scene)
{
    NodeSettings(*this, mSpec)
        .choice("light_type", "Type", "point", {"point", "directional", "spot"})
        .color("diffuse", "Diffuse", Ogre::ColourValue::White)
        .number("power", "Power", 1.0f, 0.0f, 10.0f)
        .number("angle", "Angle", 45.0f, 1.0f, 160.0f, "Spot: width of the beam, in degrees")
        .number("softness", "Softness", 0.333f, 0.0f, 1.0f, "Spot: from a sharp edge to a light that fades from its center")
        .number("reach", "Reach", 0.0f, 0.0f, 1000.0f, "Distance where the light ends. 0: never")
        .toggle("shadow", "Shadow", false, "HDR only. One directional light and four spots at most")
        .number("beam", "Beam", 0.0f, 0.0f, 4.0f, "HDR only: how much of the beam shows in the air")
        .choice("pattern", "Pattern", "none", lampPatterns(), "HDR only: shape cut into a spot")
        .place("position", {0.0f, 10.0f, 0.0f})
        .place("direction", {0.0f, -1.0f, 0.0f}, "Where a spot or a directional light points")
        .link("target", "Link an object here: a spot or a directional light stays turned to it. The lamp does not move");
    addOutput(new AnimationPort("entity", 0.0f));
    setParamSpec(&mSpec);
    mDiffuse = std::make_unique<ColorSetting>(*this, mSpec, "diffuse");

    if (mScene) {
        std::string id = std::to_string(++sLightCounter);
        mLight = mScene->createLight("light_" + id);
        mLight->setType(Ogre::Light::LT_POINT);
        mLight->setDiffuseColour(1, 1, 1);
        dress(*mLight, mLamp);
        mSceneNode = mScene->getRootSceneNode()->createChildSceneNode("lightsn_" + id);
        mSceneNode->attachObject(mLight);
        mSceneNode->setPosition(0, 10, 0);
    }
}

LightNode::~LightNode() { cleanup(); }

void LightNode::setEnabled(bool en) {
    AnimationNode::setEnabled(en);
    if (mLight) mLight->setVisible(en && mUserVisible);
}

void LightNode::setUserVisible(bool v) {
    AnimationNode::setUserVisible(v);
    if (mLight) mLight->setVisible(v && mEnabled);
}

void LightNode::update() {
    if (!mLight || !mSceneNode) return;
    const auto place = placeAt(*this, "position");
    mSceneNode->setPosition(place);
    mLight->setDiffuseColour(mDiffuse->read());
    mLight->setPowerScale(std::max(valueOf(*this, "power"), 0.0f));         // une lampe n'enlève pas de lumière

    const auto& type = mSpec.getParam("light_type")->stringVal;
    const auto kind = type == "directional" ? Ogre::Light::LT_DIRECTIONAL : type == "spot" ? Ogre::Light::LT_SPOTLIGHT : Ogre::Light::LT_POINT;
    if (mLight->getType() != kind) mLight->setType(kind);
    if (kind != Ogre::Light::LT_POINT) {
        // La direction d'une lumière d'OGRE est celle de son nœud de scène.
        auto way = placeAt(*this, "direction");
        if (const auto target = linkedPlace(*this, "target")) way = *target - place;
        if (way.squaredLength() < 1e-8f) way = Ogre::Vector3::NEGATIVE_UNIT_Y;
        mSceneNode->setDirection(way.normalisedCopy(), Ogre::Node::TS_WORLD);
    }
    mLamp.reach = std::max(valueOf(*this, "reach"), 0.0f);
    if (kind == Ogre::Light::LT_SPOTLIGHT) {
        const float angle = std::clamp(valueOf(*this, "angle"), 1.0f, 160.0f);
        const float full = angle * (1.0f - std::clamp(valueOf(*this, "softness"), 0.0f, 1.0f));
        mLight->setSpotlightRange(Ogre::Degree(full), Ogre::Degree(angle), 1.0f);
    }
    // Pour les matières d'OGRE : la même baisse avec la distance que dans scene.glsl.
    if (mLamp.reach > 0.0f) mLight->setAttenuation(mLamp.reach, 1.0f, 0.0f, 12.0f / (mLamp.reach * mLamp.reach));
    else mLight->setAttenuation(100000.0f, 1.0f, 0.0f, 0.0f);
    mLamp.shadow = mSpec.getParam("shadow")->boolVal;
    mLamp.beam = std::max(valueOf(*this, "beam"), 0.0f);
    const auto& names = lampPatterns();
    const auto pattern = std::find(names.begin(), names.end(), mSpec.getParam("pattern")->stringVal);
    mLamp.pattern = pattern == names.end() ? 0 : static_cast<int>(pattern - names.begin());
}

void LightNode::cleanup() {
    if (mScene && mSceneNode) {
        if (mLight) mSceneNode->detachObject(mLight);
        mScene->destroySceneNode(mSceneNode);
        if (mLight) mScene->destroyLight(mLight);
        mSceneNode = nullptr; mLight = nullptr;
    }
}

} // namespace bbfx
