#include "LightRigNode.h"
#include "../../core/Meter.h"
#include "Placed.h"
#include "../../core/PrimitiveNodes.h"

#include <OgreBillboard.h>
#include <OgreBillboardSet.h>
#include <OgreMaterialManager.h>
#include <OgrePass.h>
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>
#include <OgreTechnique.h>

#include <algorithm>
#include <cmath>

namespace bbfx {

static int sCounter = 0;

LightRigNode::LightRigNode(const std::string& name, Ogre::SceneManager* scene) : AnimationNode(name), mScene(scene) {
    NodeSettings(*this, mSpec)
        .choice("layout", "Layout", "line", {"line", "circle", "grid"})
        .count("count", "Lamps", 8, 1, kMostLamps)
        .place("position", {0.0f, 40.0f, 0.0f})
        .link("target", "Link an object here: every lamp points at it")
        .number("size", "Size", 80.0f, 1.0f, 400.0f, "Length of the line, width of the circle or of the grid")
        .number("power", "Power", 2.0f, 0.0f, 10.0f)
        .color("color", "Color", Ogre::ColourValue(0.2f, 0.6f, 1.0f))
        .color("second", "Second color", Ogre::ColourValue(1.0f, 0.2f, 0.6f), "Color of the last lamp")
        .number("gradient", "Gradient", 1.0f, 0.0f, 1.0f, "0: every lamp has the first color")
        .number("angle", "Beam angle", 14.0f, 1.0f, 120.0f)
        .number("softness", "Softness", 0.4f, 0.0f, 1.0f)
        .number("reach", "Reach", 160.0f, 1.0f, 1000.0f, "Distance where the light ends")
        .number("beam", "Beam", 1.0f, 0.0f, 4.0f, "HDR only: how much of the beams shows in the air")
        .choice("pattern", "Pattern", "none", lampPatterns(), "HDR only: shape cut into every beam")
        .toggle("shadow", "Shadows", false, "HDR only, for the first four lamps")
        .number("pan", "Pan", 0.0f, -180.0f, 180.0f)
        .number("tilt", "Tilt", 0.0f, -120.0f, 120.0f, "0: straight down. 90: towards the front")
        .number("fan", "Fan", 0.0f, -120.0f, 120.0f, "Opens the beams from the first lamp to the last")
        .number("sweep", "Sweep", 0.0f, 0.0f, 90.0f, "The beams swing by this many degrees")
        .number("chase", "Chase", 0.0f, 0.0f, 1.0f, "0: all lit. 1: the light runs from lamp to lamp")
        .number("chase_width", "Chase width", 0.35f, 0.05f, 1.0f)
        .number("spread", "Offset per lamp", 1.0f, 0.0f, 4.0f, "0: every lamp does the same thing at the same time")
        .number("speed", "Speed", 0.25f, 0.0f, 4.0f, "Turns per beat")
        .number("phase", "Phase", 0.0f, 0.0f, 1.0f, "Moves it ahead by this share of a turn: link an LFO or a sequencer")
        .number("lamp_size", "Lamp size", 3.0f, 0.0f, 20.0f, "Size of the visible light source. 0: hidden");
    setParamSpec(&mSpec);
    mColor = std::make_unique<ColorSetting>(*this, mSpec, "color");
    mSecond = std::make_unique<ColorSetting>(*this, mSpec, "second");
    if (!mScene) return;

    const auto id = std::to_string(++sCounter);
    mRoot = mScene->getRootSceneNode()->createChildSceneNode();
    Meter::own(*mRoot, *this);
    mGlowMaterial = Ogre::MaterialManager::getSingleton().getByName("BBFx/LampGlow", Ogre::RGN_AUTODETECT)->clone("RigGlow_" + id, Ogre::RGN_DEFAULT);
    mGlowMaterial->load();
    mGlows = mScene->createBillboardSet("RigGlows_" + id, kMostLamps);
    mGlows->setMaterial(mGlowMaterial);
    mGlows->setQueryFlags(0);
    mGlows->setCastShadows(false);
    mGlows->setBillboardsInWorldSpace(true);
    mRoot->attachObject(mGlows);
}

LightRigNode::~LightRigNode() { cleanup(); }

void LightRigNode::setCount(int count) {
    while (static_cast<int>(mSpots.size()) > count) {
        auto& spot = *mSpots.back();
        spot.node->detachObject(spot.light);
        mScene->destroyLight(spot.light);
        mScene->destroySceneNode(spot.node);
        mSpots.pop_back();
    }
    while (static_cast<int>(mSpots.size()) < count) {
        auto spot = std::make_unique<Spot>();
        spot->light = mScene->createLight();
        spot->light->setType(Ogre::Light::LT_SPOTLIGHT);
        dress(*spot->light, spot->lamp);
        spot->node = mRoot->createChildSceneNode();
        spot->node->attachObject(spot->light);
        mSpots.push_back(std::move(spot));
    }
}

void LightRigNode::show(bool shown) {
    for (const auto& spot : mSpots) spot->light->setVisible(shown);
    if (mGlows) mGlows->setVisible(shown);
}

void LightRigNode::setEnabled(bool en) {
    AnimationNode::setEnabled(en);
    show(en && mUserVisible);
}

void LightRigNode::setUserVisible(bool v) {
    AnimationNode::setUserVisible(v);
    show(v && mEnabled);
}

static float turnOf(float value) { return value - std::floor(value); }

void LightRigNode::update() {
    if (!mScene) return;
    const int count = std::clamp(mSpec.getParam("count")->intVal, 1, kMostLamps);
    if (count != static_cast<int>(mSpots.size())) setCount(count);

    const auto origin = placeAt(*this, "position");
    mRoot->setPosition(origin);
    const auto target = linkedPlace(*this, "target");
    const auto& layout = mSpec.getParam("layout")->stringVal;
    const float size = valueOf(*this, "size"), power = std::max(valueOf(*this, "power"), 0.0f), reach = std::max(valueOf(*this, "reach"), 1.0f);
    const float angle = std::clamp(valueOf(*this, "angle"), 1.0f, 160.0f), full = angle * (1.0f - std::clamp(valueOf(*this, "softness"), 0.0f, 1.0f));
    const auto first = mColor->read(), second = mSecond->read();
    const auto& patterns = lampPatterns();
    const auto pattern = std::find(patterns.begin(), patterns.end(), mSpec.getParam("pattern")->stringVal);
    const auto* time = RootTimeNode::instance();
    const double beat = time ? time->getExactBeat() : 0.0;
    const float phase = valueOf(*this, "phase") + static_cast<float>(std::fmod(mPace.at(beat, valueOf(*this, "speed"), true), 1.0));
    const float chase = std::clamp(valueOf(*this, "chase"), 0.0f, 1.0f), width = std::clamp(valueOf(*this, "chase_width"), 0.05f, 1.0f);
    const int columns = std::max(1, static_cast<int>(std::ceil(std::sqrt(static_cast<float>(count)))));
    const int rows = (count + columns - 1) / columns;

    const float lampSize = std::max(valueOf(*this, "lamp_size"), 0.0f);
    mGlows->clear();
    if (lampSize > 0.0f) mGlows->setDefaultDimensions(lampSize, lampSize);
    for (int i = 0; i < count; ++i) {
        auto& spot = *mSpots[i];
        const float across = count > 1 ? static_cast<float>(i) / (count - 1) : 0.5f;     // de la première à la dernière
        const float around = static_cast<float>(i) / count;
        Ogre::Vector3 place((across - 0.5f) * size, 0.0f, 0.0f);
        Ogre::Quaternion facing = Ogre::Quaternion::IDENTITY;
        if (layout == "circle") {
            facing = Ogre::Quaternion(Ogre::Radian(around * Ogre::Math::TWO_PI), Ogre::Vector3::UNIT_Y);
            place = facing * Ogre::Vector3(0.0f, 0.0f, size * 0.5f);
        } else if (layout == "grid") {
            const float cell = size / std::max(columns - 1, 1);
            const int row = i / columns;
            place = {(i % columns - (columns - 1) * 0.5f) * cell, 0.0f, (row - (rows - 1) * 0.5f) * cell};
        }
        spot.node->setPosition(place);

        const float turn = turnOf(phase - around * valueOf(*this, "spread"));
        const float swing = valueOf(*this, "sweep") * std::sin(turn * Ogre::Math::TWO_PI);
        Ogre::Vector3 way;
        if (target) {
            way = *target - origin - place;
            if (way.squaredLength() < 1e-8f) way = Ogre::Vector3::NEGATIVE_UNIT_Y;
        } else {
            way = Ogre::Quaternion(Ogre::Degree(valueOf(*this, "pan")), Ogre::Vector3::UNIT_Y) * facing
                * Ogre::Quaternion(Ogre::Degree(-valueOf(*this, "tilt")), Ogre::Vector3::UNIT_X)
                * Ogre::Quaternion(Ogre::Degree(valueOf(*this, "fan") * (across - 0.5f)), Ogre::Vector3::UNIT_Z) * Ogre::Vector3::NEGATIVE_UNIT_Y;
        }
        // Le balayage tourne autour d'un axe couché, en travers du faisceau.
        const auto axis = std::abs(way.normalisedCopy().dotProduct(Ogre::Vector3::UNIT_X)) > 0.95f ? Ogre::Vector3::UNIT_Z : Ogre::Vector3::UNIT_X;
        way = Ogre::Quaternion(Ogre::Degree(swing), axis) * way;
        spot.node->setDirection(way.normalisedCopy(), Ogre::Node::TS_WORLD);

        // La lumière de la poursuite arrive d'un coup et s'éteint doucement.
        const float level = 1.0f - chase * (1.0f - std::pow(std::max(1.0f - turn / width, 0.0f), 1.5f));
        const float mix = valueOf(*this, "gradient") * (layout == "circle" ? 1.0f - std::abs(2.0f * around - 1.0f) : count > 1 ? across : 0.0f);     // seule, une lampe a la première couleur
        const auto color = first * (1.0f - mix) + second * mix;
        spot.light->setDiffuseColour(color);
        spot.light->setPowerScale(power * level);
        spot.light->setSpotlightRange(Ogre::Degree(full), Ogre::Degree(angle), 1.0f);
        spot.light->setAttenuation(reach, 1.0f, 0.0f, 12.0f / (reach * reach));
        spot.lamp.reach = reach;
        spot.lamp.beam = std::max(valueOf(*this, "beam"), 0.0f);
        spot.lamp.pattern = pattern == patterns.end() ? 0 : static_cast<int>(pattern - patterns.begin());
        spot.lamp.shadow = mSpec.getParam("shadow")->boolVal;
        if (lampSize > 0.0f) {
            auto glow = color * std::min(level, 1.0f);
            glow.a = 1.0f;
            mGlows->createBillboard(origin + place, glow);
        }
    }
    mGlowMaterial->getTechnique(0)->getPass(0)->getFragmentProgramParameters()->setNamedConstant("strength", 3.0f * power);
    const float half = size * 0.75f + lampSize;
    mGlows->setBounds(Ogre::AxisAlignedBox(-half, -half, -half, half, half, half), half * 2.0f);
    show(isUserVisible());
}

void LightRigNode::cleanup() {
    if (!mScene) return;
    setCount(0);
    if (mGlows) {
        mGlows->detachFromParent();
        mScene->destroyBillboardSet(mGlows);
        mGlows = nullptr;
    }
    if (mRoot) mScene->destroySceneNode(mRoot);
    mRoot = nullptr;
    if (mGlowMaterial) Ogre::MaterialManager::getSingleton().remove(mGlowMaterial);
    mGlowMaterial.reset();
    mScene = nullptr;
}

} // namespace bbfx
