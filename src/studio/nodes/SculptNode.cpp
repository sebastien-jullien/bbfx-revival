#include "SculptNode.h"
#include "../../core/Meter.h"
#include "../../fx/Picture.h"
#include "../../audio/Sound.h"
#include "../../core/PrimitiveNodes.h"

#include <OgreSceneManager.h>
#include <OgreSceneNode.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace bbfx {

namespace {
using Drops = std::array<Ogre::Vector4, 12>;

/// Où sont les gouttes dans une boîte de côté 1, et leur grosseur. Rend leur nombre.
int placeDrops(Drops& drops, float form, float detail, float beats, float swell) {
    const auto& bands = Sound::instance().getBands();
    const float t = beats * 0.35f;
    const int count = 5 + static_cast<int>(detail * 7.0f);
    for (int i = 0; i < count; ++i) {
        const auto f = static_cast<float>(i);
        const float x = f / 12.0f * static_cast<float>(Sound::kBands - 1), low = std::floor(x), luck = f * 0.618f;
        const auto band = static_cast<std::size_t>(low);
        const float level = bands[band] + (bands[band + 1] - bands[band]) * (x - low);
        const Ogre::Vector3 at = 0.27f * (1.0f - 0.75f * form) * Ogre::Vector3(std::sin(t * (0.7f + 0.13f * f) + f * 2.4f),
            std::sin(t * (0.9f + 0.07f * f) + f * 1.7f), std::cos(t * (0.6f + 0.11f * f) + f * 3.1f));
        drops[static_cast<std::size_t>(i)] = Ogre::Vector4(at.x, at.y, at.z, 0.075f + 0.05f * (luck - std::floor(luck)) + 0.05f * level * swell);
    }
    return count;
}
} // namespace

SculptNode::SculptNode(const std::string& name, Ogre::SceneManager* scene) : AnimationNode(name), mScene(scene) {
    NodeSettings(*this, mSpec)
        .choice("shape", "Shape", "drops", {"drops", "spikes", "maze", "knot", "tower", "rings", "lattice", "coral", "bulb", "sponge", "tunnel", "gem"})
        .place("position", Ogre::Vector3::ZERO)
        .place("rotation", Ogre::Vector3::ZERO)
        .number("size", "Size", 60.0f, 0.1f, 1000.0f)
        .number("form", "Form", 0.3f, 0.0f, 1.0f, "Changes the shape: thickness, twist, opening")
        .number("detail", "Detail", 0.5f, 0.0f, 1.0f, "How finely it is cut")
        .number("melting", "Melting", 0.5f, 0.0f, 1.0f, "How far the drops run into each other")
        .number("speed", "Speed", 1.0f, -8.0f, 8.0f, "Of its own movement, on the beat")
        .number("sound", "Sound", 0.0f, 0.0f, 3.0f, "The shape swells with the music, note by note")
        .number("hits", "Hits", 0.0f, 0.0f, 1.0f, "The shape jumps on every kick")
        .text("material", "Material", "Matter/Chrome", "A physical material, or any other for its picture", ParamType::MATERIAL)
        .link("material_source", "Link a video, a texture or a mix: it wraps the shape")
        .number("screen", "Screen light", 0.0f, 0.0f, 10.0f, "0: the picture is painted on. Above: it shines like a screen")
        .color("second", "Second color", Ogre::ColourValue(1.0f, 0.35f, 0.1f))
        .number("gradient", "Gradient", 0.0f, 0.0f, 1.0f, "Colors the depths of the shape")
        .number("glow", "Glow", 1.0f, 0.0f, 10.0f, "Multiplies the light of the material")
        .number("quality", "Quality", 0.6f, 0.1f, 1.0f, "Lower: faster, less exact");
    setParamSpec(&mSpec);
    addOutput(new AnimationPort("entity"));
    mSecond = std::make_unique<ColorSetting>(*this, mSpec, "second");
    if (!mScene) return;
    static int sCount = 0;
    mNode = mScene->getRootSceneNode()->createChildSceneNode();
    Meter::own(*mNode, *this);
    mMatter = std::make_unique<OwnMatter>("BBFx/SculptMatter");
    mBody = std::make_unique<Drawable>("Sculpt_" + std::to_string(++sCount));
    mBody->setMaterial(mMatter->get());
    mBody->addCounted(36);
    mBody->setBounds(Ogre::AxisAlignedBox(-0.5f, -0.5f, -0.5f, 0.5f, 0.5f, 0.5f));
    mNode->attachObject(mBody.get());
}

SculptNode::~SculptNode() { cleanup(); }

void SculptNode::update() {
    if (!mScene) return;
    const auto v = [this](const char* name) { return valueOf(*this, name); };
    const auto degrees = placeAt(*this, "rotation");
    const float hit = Sound::pulse(Sound::instance().kick(), 0.25f);
    mNode->setPosition(placeAt(*this, "position"));
    mNode->setOrientation(Ogre::Quaternion(Ogre::Degree(degrees.y), Ogre::Vector3::UNIT_Y) * Ogre::Quaternion(Ogre::Degree(degrees.x), Ogre::Vector3::UNIT_X)
                          * Ogre::Quaternion(Ogre::Degree(degrees.z), Ogre::Vector3::UNIT_Z));
    mNode->setScale(Ogre::Vector3(std::max(v("size"), 1e-3f) * (1.0f + 0.12f * v("hits") * hit)));

    const auto* shape = mSpec.getParam("shape");
    const auto which = std::find(shape->choices.begin(), shape->choices.end(), shape->stringVal) - shape->choices.begin();
    const auto* time = RootTimeNode::instance();
    // Une boucle où chaque vitesse des formes fait un nombre entier de tours : rien ne saute quand elle se referme.
    const double loop = 2.0 * std::numbers::pi * (shape->stringVal == "tunnel" ? 4520.0 : 2000.0);
    const auto beats = static_cast<float>(std::fmod(mPace.at(time ? time->getExactBeat() : 0.0, v("speed")), loop));
    const float quality = std::clamp(v("quality"), 0.1f, 1.0f);
    const Ogre::Vector4 first(static_cast<float>(which), std::clamp(v("form"), 0.0f, 1.0f), std::clamp(v("detail"), 0.0f, 1.0f), beats);
    const Ogre::Vector4 more(30.0f + 130.0f * quality, std::max(v("sound"), 0.0f), v("hits") * hit, std::clamp(v("melting"), 0.0f, 1.0f));
    Drops drops{};
    const int dropCount = placeDrops(drops, first.y, first.z, beats, more.y);
    for (int t = 0; t < 2; ++t) {
        const auto params = mMatter->pass(t)->getFragmentProgramParameters();
        params->setNamedConstant("dropAt", drops[0].ptr(), drops.size());
        params->setNamedConstant("dropCount", dropCount);
        params->setNamedConstant("sculpt", first);
        params->setNamedConstant("sculptMore", more);
    }
    mMatter->wear(mSpec.getParam("material")->stringVal, linkedPicture(*this, "material_source"), std::max(v("screen"), 0.0f), linkedSeeThrough(*this, "material_source"));
    const auto params = mMatter->pass()->getFragmentProgramParameters();
    const auto second = mSecond->read();
    params->setNamedConstant("gradient", Ogre::Vector4(second.r, second.g, second.b, std::clamp(v("gradient"), 0.0f, 1.0f)));
    // L'image enveloppe la forme sur trois côtés : elle n'a pas d'autre dépliage.
    params->setNamedConstant("laid", Ogre::Vector4(2.0f, mNode->getScale().x, 0.0f, 0.0f));
    params->setNamedConstant("glowing", std::max(v("glow"), 0.0f));
    show(isUserVisible() && isEnabled());
}

void SculptNode::show(bool shown) { if (mBody) mBody->setVisible(shown); }
void SculptNode::setEnabled(bool en) { AnimationNode::setEnabled(en); show(en && mUserVisible); }
void SculptNode::setUserVisible(bool v) { AnimationNode::setUserVisible(v); show(v && mEnabled); }

void SculptNode::cleanup() {
    if (!mScene) return;
    if (mBody) mBody->detachFromParent();
    mBody.reset();
    mMatter.reset();
    if (mNode) mScene->destroySceneNode(mNode);
    mNode = nullptr;
    mScene = nullptr;
}

} // namespace bbfx
