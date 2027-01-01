#include "GraphicNode.h"
#include "../../audio/Sound.h"
#include "../../core/Animator.h"
#include "../../core/Chance.h"
#include "../../core/KeptGlState.h"
#include "../../core/Meter.h"
#include "../../core/Preload.h"
#include "../../core/PrimitiveNodes.h"
#include "../../fx/Picture.h"

#include <OgrePass.h>
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>
#include <OgreTextureUnitState.h>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <vector>

namespace bbfx {

static const std::vector<std::string> kShapes = {"disc", "ring", "stripes", "checks", "dots", "triangles", "rays", "grid"};
static constexpr float kFormats[] = {16.0f / 9.0f, 1.0f, 9.0f / 16.0f};
enum { kBackground, kFront, kPanel, kNowhere };

GraphicNode::GraphicNode(const std::string& name, Ogre::SceneManager* scene) : AnimationNode(name), mScene(scene) {
    static int sCount = 0;
    mName = "Graphic/" + std::to_string(++sCount) + "/" + getName();
    auto seconds = kShapes;
    seconds.insert(seconds.begin(), "none");
    NodeSettings(*this, mSpec)
        .choice("shown", "Shown", "background", {"background", "front", "panel", "nowhere"},
                "Behind everything, in front of everything, or on a panel of the scene. Nowhere: only for the nodes linked to this one")
        .choice("shape", "Shape", "disc", kShapes)
        .number("size", "Size", 0.7f, 0.0f, 4.0f, "1: the height of the picture")
        .number("repeat", "Repeat", 1.0f, 1.0f, 60.0f, "How many in that size: circles, stripes, rows of dots, rays")
        .number("fill", "Fill", 0.5f, 0.0f, 1.0f, "Filled part of each stripe, dot or line. Not for a single disc, nor for the checks")
        .number("x", "X", 0.0f, -2.0f, 2.0f, "From the middle; 1 is the height of the picture")
        .number("y", "Y", 0.0f, -2.0f, 2.0f, "From the middle, upward")
        .number("turn", "Turn", 0.0f, -360.0f, 360.0f, "In degrees")
        .number("phase", "Phase", 0.0f, 0.0f, 1.0f, "Slides the repeats: at 1, each one has taken the place of the next")
        .number("speed", "Speed", 0.0f, -8.0f, 8.0f, "Repeats that go by on every beat")
        .number("spin", "Spin", 0.0f, -360.0f, 360.0f, "Degrees per beat")
        .choice("second_shape", "Second shape", "none", seconds, "Laid over the first one")
        .number("size_2", "Size 2", 0.7f, 0.0f, 4.0f, "Of the second shape")
        .number("repeat_2", "Repeat 2", 1.0f, 1.0f, 60.0f, "Of the second shape")
        .number("fill_2", "Fill 2", 0.5f, 0.0f, 1.0f, "Of the second shape")
        .number("x_2", "X 2", 0.0f, -2.0f, 2.0f, "Of the second shape")
        .number("y_2", "Y 2", 0.0f, -2.0f, 2.0f, "Of the second shape")
        .number("turn_2", "Turn 2", 0.0f, -360.0f, 360.0f, "Of the second shape, in degrees")
        .number("phase_2", "Phase 2", 0.0f, 0.0f, 1.0f, "Of the second shape")
        .number("speed_2", "Speed 2", 0.0f, -8.0f, 8.0f, "Of the second shape, per beat")
        .number("spin_2", "Spin 2", 0.0f, -360.0f, 360.0f, "Of the second shape, degrees per beat")
        .choice("crossing", "Crossing", "invert", {"invert", "cover", "inside", "cut"},
                "Where the two shapes cross. Invert: the ground shows. Cover: the second one wins. Inside: the second one only shows in the first. Cut: it makes holes in it")
        .number("tiles", "Tiles", 1.0f, 1.0f, 24.0f, "Repeats the whole drawing in this many rows")
        .toggle("alternate", "Alternate", false, "Every other tile has its colors the other way round")
        .number("swap", "Swap", 0.0f, 0.0f, 1.0f, "From 0.5, the first color and the ground change places")
        .number("bulge", "Bulge", 0.0f, -0.9f, 0.9f, "Swells the middle of the picture; under 0, hollows it")
        .number("wave", "Wave", 0.0f, 0.0f, 2.0f, "Makes the lines wave")
        .number("wave_count", "Wave count", 3.0f, 0.0f, 20.0f, "Waves in the height")
        .number("wave_speed", "Wave speed", 0.25f, -4.0f, 4.0f, "Waves per beat")
        .number("sound", "Sound", 0.0f, 0.0f, 2.0f, "Every stripe, dot or ring grows with its own note")
        .link("material_source", "Link a video, a camera, a texture or a fluid")
        .choice("picture_as", "Picture as", "size", {"size", "fill", "ground", "negative"}, "Size: the light of the picture gives the size of every dot or stripe, like in print. Negative: the same, light and dark swapped. Fill: it fills the first shape. Ground: it takes the place of the ground")
        .color("color", "Color", Ogre::ColourValue::White, "Of the first shape")
        .color("second", "Second color", Ogre::ColourValue::White, "Of the second shape")
        .color("ground", "Ground", Ogre::ColourValue::Black, "Behind the shapes, and where they cross")
        .number("renew", "New drawing every", 0.0f, 0.0f, 64.0f, "In beats: another arrangement of shapes takes the place of the one set above. 0: never")
        .number("redraw", "Redraw", 0.0f, 0.0f, 1.0f, "Every rise makes another drawing: link a hit of the music")
        .choice("renew_colors", "New colors", "keep", {"keep", "take turns", "leave one out"},
                "With each new drawing. Take turns: the three colors change places. Leave one out: the shapes take one, the ground another, and the third goes to the Spare outputs")
        .number("zoom", "Zoom", 1.0f, 0.05f, 10.0f, "Of the whole drawing")
        .toggle("see_through", "See through", false, "No ground: only the shapes are drawn")
        .place("position", Ogre::Vector3::ZERO, "Of the panel")
        .place("rotation", Ogre::Vector3::ZERO, "Of the panel, in degrees")
        .number("panel_size", "Panel size", 100.0f, 0.1f, 2000.0f, "Height of the panel")
        .choice("format", "Format", "16:9", {"16:9", "square", "9:16"}, "Of the panel and of the picture given to the other nodes")
        .count("fineness", "Fineness", 1920, 256, 4096, "Points in the length of the picture given to the other nodes");
    ParamDef out;
    out.name = "texture_out"; out.label = "Texture (out)"; out.type = ParamType::STRING;
    out.stringVal = mName; out.readOnly = true; out.tooltip = "The drawing, for the nodes linked to this one.";
    mSpec.addParam(out);
    setParamSpec(&mSpec);
    addOutput(new AnimationPort("entity"));
    addOutput(new AnimationPort("texture_ready", 0.0f));
    setPortTooltip("texture_ready", "1 while there is a picture.");
    for (const char* part : {"spare.r", "spare.g", "spare.b"}) {
        addOutput(new AnimationPort(part, 1.0f));
        setPortTooltip(part, "The color the drawing leaves out, for a text that must stand out. Otherwise the second color.");
    }
    mColor = std::make_unique<ColorSetting>(*this, mSpec, "color");
    mSecond = std::make_unique<ColorSetting>(*this, mSpec, "second");
    mGround = std::make_unique<ColorSetting>(*this, mSpec, "ground");
    mTexture.ensure(mName, 1920, 1080);
    if (!mScene) return;
    mNode = mScene->getRootSceneNode()->createChildSceneNode();
    Meter::own(*mNode, *this);
    mMatter = std::make_unique<OwnMatter>("BBFx/GraphicMatter");
    mBody = std::make_unique<Drawable>("Graphic_" + std::to_string(sCount));
    mBody->setMaterial(mMatter->get());
    mBody->addCounted(6);
    mNode->attachObject(mBody.get());
}

GraphicNode::~GraphicNode() { cleanup(); }

float GraphicNode::in(const std::string& name) const {
    const float value = valueOf(*this, name.c_str());
    return std::isfinite(value) ? value : 0.0f;
}

int GraphicNode::pick(const char* name) const {
    const auto* param = mSpec.getParam(name);
    return static_cast<int>(std::max<std::ptrdiff_t>(std::ranges::find(param->choices, param->stringVal) - param->choices.begin(), 0));
}

void GraphicNode::restartAt(double) {
    for (auto& pace : mSteps) pace.restart();
    for (auto& pace : mTurns) pace.restart();
    mWaves.restart();
    mPlayed = 0;
    mAsked = !redrawIsLinked() && in("redraw") >= 0.5f;         // laissée appuyée, elle ne demande pas un autre dessin
}

bool GraphicNode::redrawIsLinked() const {
    auto* animator = Animator::instance();
    return animator && !animator->getSourcePorts(getInputs().at("redraw")).empty();
}

GraphicNode::Drawing GraphicNode::asSet() const {
    const auto layer = [this](const std::string& end, int kind) {
        return Layer{static_cast<float>(kind), std::clamp(in("size" + end), 0.0f, 100.0f), std::clamp(in("repeat" + end), 1.0f, 400.0f), std::clamp(in("fill" + end), 0.0f, 1.0f),
                     in("x" + end), in("y" + end), in("turn" + end)};
    };
    return {layer("", pick("shape")), layer("_2", pick("second_shape") - 1), static_cast<float>(pick("crossing")), std::clamp(in("tiles"), 1.0f, 100.0f), mSpec.getParam("alternate")->boolVal};
}

/// Douze compositions d'affiche, qui reviennent toutes avant qu'une se répète ; le tirage change leurs mesures.
GraphicNode::Drawing GraphicNode::drawn(long long number) {
    // Rangs des formes et des croisements, comme dans les réglages.
    constexpr float Disc = 0, Ring = 1, Stripes = 2, Checks = 3, Dots = 4, Triangles = 5, Rays = 6, Grid = 7, Invert = 0;
    Chance r(number);
    const float side = r.side(), high = r.side(), slant = 45.0f * static_cast<float>(r.whole(0, 3));
    // Une moitié de l'image : une bande si large qu'on n'en voit qu'un bord, qui passe par le milieu.
    const auto half = [](float turn, float shift) {
        const float a = Ogre::Math::DegreesToRadians(turn), away = shift - 1.0f;
        return Layer{Stripes, 4.0f, 1.0f, 0.5f, std::cos(a) * away, std::sin(a) * away, turn};
    };
    switch (static_cast<int>(((number * 5) % 12 + 12) % 12)) {
        case 0: return {{Disc, r.between(0.9f, 1.4f), 1, 0.5f, side * r.between(0.2f, 0.45f), high * r.between(0.0f, 0.2f)}, {Stripes, 1.0f, static_cast<float>(r.whole(4, 9)), 0.5f, 0, 0, slant}};
        case 1: { const float size = r.between(0.6f, 0.8f); return {{Disc, size, 1, 0.5f, -0.23f, high * 0.06f}, {Disc, size, 1, 0.5f, 0.23f, high * -0.06f}}; }
        case 2: return {{Stripes, r.between(1.2f, 1.7f), 1, 0.5f, 0, 0, side * r.between(20.0f, 70.0f)}, {Disc, r.between(0.5f, 0.8f), 1, 0.5f, side * r.between(0.0f, 0.3f), 0}};
        case 3: return {{Dots, 1.0f, static_cast<float>(r.whole(3, 6)), r.between(0.3f, 0.5f), 0, 0, slant}, {Disc, r.between(0.7f, 1.1f), 1, 0.5f, side * r.between(0.1f, 0.4f), 0}};
        case 4: return {{Rays, 4.4f, static_cast<float>(r.whole(8, 14) * 2), 0.5f, side * 0.89f, high * 0.5f}, {Disc, r.between(0.5f, 0.75f), 1, 0.5f, side * -0.25f, high * -0.05f}};
        case 5: return {{Disc, 2.4f, static_cast<float>(r.whole(5, 9)), 0.5f, side * r.between(0.0f, 0.5f), 0}, half(slant, r.between(-0.2f, 0.2f))};
        case 6: return {{r.next() < 0.5f ? Disc : Ring, 0.8f, 1, 0.5f}, {}, Invert, static_cast<float>(r.whole(2, 4)), true};
        case 7: return {{Checks, 1.0f, static_cast<float>(r.whole(3, 5)), 0.5f, 0, 0, slant}, {Disc, r.between(0.6f, 0.85f), 1, 0.5f, side * r.between(0.0f, 0.35f), 0}};
        case 8: return {{Triangles, 1.0f, static_cast<float>(r.whole(1, 3)), 1.0f, 0, high * -0.5f, high > 0.0f ? 0.0f : 180.0f}, {Ring, r.between(0.6f, 0.9f), 1, r.between(0.25f, 0.5f), side * r.between(0.0f, 0.3f), 0}};
        case 9: return {{Grid, 1.0f, static_cast<float>(r.whole(4, 7)), r.between(0.08f, 0.2f), 0, 0, slant}, {Disc, r.between(0.6f, 0.95f), 1, 0.5f, side * r.between(0.1f, 0.4f), high * 0.1f}};
        case 10: return {{Disc, 2.0f, static_cast<float>(r.whole(1, 2)), 0.5f, side * -0.5f, high * -0.5f}, {}, Invert, static_cast<float>(r.whole(2, 5)), true};
        default: return {half(slant, r.between(-0.15f, 0.15f)), {Disc, r.between(0.55f, 0.85f), 1, 0.5f, 0, 0}};
    }
}

void GraphicNode::gather() {
    const auto* time = RootTimeNode::instance();
    const double beat = time ? time->getExactBeat() : 0.0;
    const bool asked = in("redraw") >= 0.5f;
    // Une relecture ou un export compte à part. Le dessin choisi à la main s'y retrouve ; conduit par un lien, « Redraw »
    // y refait la même suite à chaque fois. Le direct retrouve ensuite son compte.
    const bool replayed = time && time->getFixedStep() > 0.0f;
    if (asked && !mAsked) ++(replayed ? mPlayed : mByHand);
    mAsked = asked;
    const long long redrawn = !replayed ? mByHand : redrawIsLinked() ? mPlayed : mByHand + mPlayed;
    const double renew = std::max(in("renew"), 0.0f);
    const bool chosen = renew > 0.0 || redrawn > 0;             // un dessin tiré au sort
    const long long number = redrawn + (renew > 0.0 ? static_cast<long long>(std::floor(beat / renew + 1e-6)) : 0);
    const auto drawing = chosen ? drawn(number) : asSet();
    for (std::size_t i = 0; i < 2; ++i) {
        const std::string end = i ? "_2" : "";
        const auto& layer = i ? drawing.two : drawing.one;
        const double steps = mSteps[i].at(beat, std::clamp(in("speed" + end), -64.0f, 64.0f), true) + in("phase" + end);
        const double turn = mTurns[i].at(beat, in("spin" + end) / 360.0, true) + layer.turn / 360.0;
        mValues[i * 2] = {layer.kind, layer.size, layer.repeat, layer.fill};
        mValues[i * 2 + 1] = {layer.x, layer.y, static_cast<float>((turn - std::floor(turn)) * Ogre::Math::TWO_PI), static_cast<float>(steps - std::floor(steps))};
    }
    const float flags = (drawing.alternate ? 1.0f : 0.0f) + (in("swap") >= 0.5f ? 2.0f : 0.0f) + (mSpec.getParam("see_through")->boolVal ? 4.0f : 0.0f);
    const double waves = mWaves.at(beat, std::clamp(in("wave_speed"), -64.0f, 64.0f), true);
    mValues[4] = {kFormats[pick("format")], drawing.crossing, drawing.tiles, flags};
    mValues[5] = {std::clamp(in("bulge"), -0.95f, 0.95f), in("wave"), in("wave_count"), static_cast<float>(waves - std::floor(waves))};

    const auto linked = linkedPicture(*this, "material_source");
    if (linked.empty()) mShown.clear();
    else Preload::instance().follow(mShown, linked);            // l'image d'avant reste tant que la nouvelle se lit
    const auto texture = mShown.empty() ? Ogre::TexturePtr() : pictureTexture(mShown);
    const bool some = texture && texture != mTexture.get() && texture->getHeight();
    mValues[6] = {std::clamp(in("sound"), 0.0f, 4.0f), some ? 1.0f + static_cast<float>(pick("picture_as")) : 0.0f,
                  some ? static_cast<float>(texture->getWidth()) / static_cast<float>(texture->getHeight()) : 1.0f, 1.0f / std::clamp(in("zoom"), 0.01f, 100.0f)};
    if (!some) mShown.clear();
    const auto put = [](const Ogre::ColourValue& c) { return Ogre::Vector4(c.r, c.g, c.b, 1.0f); };
    std::array<Ogre::ColourValue, 3> colors{mColor->read(), mSecond->read(), mGround->read()};
    auto spare = colors[1];
    if (const int how = pick("renew_colors"); how && chosen) {
        // Le fond change à chaque dessin ; les deux autres couleurs se partagent le reste.
        const auto turn = static_cast<std::size_t>(((number + 2) % 3 + 3) % 3);
        const bool swapped = Chance(number + 7).next() < 0.5f;
        const auto ground = colors[turn], first = colors[(turn + (swapped ? 1 : 2)) % 3], other = colors[(turn + (swapped ? 2 : 1)) % 3];
        colors = {first, how == 2 ? first : other, ground};
        spare = other;
    }
    for (std::size_t i = 0; i < 3; ++i) mValues[7 + i] = put(colors[i]);
    mOutputs.at("spare.r")->setValue(spare.r);
    mOutputs.at("spare.g")->setValue(spare.g);
    mOutputs.at("spare.b")->setValue(spare.b);
    const auto& bands = Sound::instance().getBands();
    static_assert(Sound::kBands == (kValues - kNotes) * 4);
    for (std::size_t i = 0; i < Sound::kBands; ++i) mValues[kNotes + i / 4][i % 4] = bands[i];
}

/// Au fond, devant tout ou sur son panneau.
void GraphicNode::place() {
    const int place = pick("shown");
    const float high = std::max(in("panel_size"), 1e-3f), wide = high * mValues[4].x;
    auto* pass = mMatter->pass();
    if (place != mPlace) {
        mPlace = place;
        const bool panel = place == kPanel;
        // Dans le même groupe que les ciels, mais après eux : le fond les couvre.
        mBody->setRenderQueueGroupAndPriority(static_cast<Ogre::uint8>(place == kFront ? Ogre::RENDER_QUEUE_OVERLAY : panel ? Ogre::RENDER_QUEUE_MAIN : Ogre::RENDER_QUEUE_SKIES_EARLY),
                                              OGRE_RENDERABLE_DEFAULT_PRIORITY + (panel ? 0 : 1));
        pass->setDepthCheckEnabled(panel);
        pass->setDepthWriteEnabled(panel);
    }
    const bool clear = mSpec.getParam("see_through")->boolVal || linkedSeeThrough(*this, "material_source");
    if (pass->isTransparent() != clear) pass->setSceneBlending(clear ? Ogre::SBT_TRANSPARENT_ALPHA : Ogre::SBT_REPLACE);
    if (mShown != mWorn) pass->getTextureUnitState(0)->setTextureName(mShown.empty() ? "bbfx_none.png" : mShown);
    mWorn = mShown;
    pass->getVertexProgramParameters()->setNamedConstant("shown", Ogre::Vector4(place == kPanel ? 1.0f : 0.0f, high, mValues[4].x, 0.0f));
    pass->getFragmentProgramParameters()->setNamedConstant("g", mValues[0].ptr(), kValues);
    if (place == kPanel) mBody->setBounds({-wide * 0.5f, -high * 0.5f, -0.01f, wide * 0.5f, high * 0.5f, 0.01f});
    else mBody->setBounds(Ogre::AxisAlignedBox::BOX_INFINITE);
    const auto degrees = placeAt(*this, "rotation");
    mNode->setPosition(placeAt(*this, "position"));
    mNode->setOrientation(Ogre::Quaternion(Ogre::Degree(degrees.y), Ogre::Vector3::UNIT_Y) * Ogre::Quaternion(Ogre::Degree(degrees.x), Ogre::Vector3::UNIT_X)
                          * Ogre::Quaternion(Ogre::Degree(degrees.z), Ogre::Vector3::UNIT_Z));
}

void GraphicNode::update() {
    gather();
    if (mScene) {
        place();
        show(isUserVisible() && isEnabled());
    }

    const int longest = std::clamp(mSpec.getParam("fineness")->intVal, 64, 8192);
    const float shape = mValues[4].x;
    const int width = shape >= 1.0f ? longest : static_cast<int>(static_cast<float>(longest) * shape), height = shape >= 1.0f ? static_cast<int>(static_cast<float>(longest) / shape) : longest;
    mTexture.ensure(mName, static_cast<unsigned>(width), static_cast<unsigned>(height));
    const KeptGlState kept;
    gl::load();
    gl::drawInto(gl::idOf(mTexture.get()), width, height);
    const bool drawn = mProgram.use();
    if (drawn) {
        static const auto kNames = [] { std::array<std::string, kValues> names; for (std::size_t i = 0; i < kValues; ++i) names[i] = "g[" + std::to_string(i) + "]"; return names; }();
        for (std::size_t i = 0; i < kValues; ++i) mProgram.set(kNames[i].c_str(), mValues[i]);
        if (!mShown.empty()) mProgram.read("pictureTex", gl::idOf(pictureTexture(mShown)));
        gl::drawScreen();
    }
    mOutputs.at("texture_ready")->setValue(drawn ? 1.0f : 0.0f);
    const auto* time = RootTimeNode::instance();
    if (time && time->getFixedStep() > 0.0f) glFlush();         // à l'export, comme les grains (REL-215)
}

void GraphicNode::show(bool shown) { if (mBody) mBody->setVisible(shown && mPlace != kNowhere); }
void GraphicNode::setEnabled(bool en) { AnimationNode::setEnabled(en); show(en && mUserVisible); }
void GraphicNode::setUserVisible(bool v) { AnimationNode::setUserVisible(v); show(v && mEnabled); }

void GraphicNode::cleanup() {
    mProgram.release();
    mTexture.release();
    if (!mScene) return;
    if (mBody) mBody->detachFromParent();
    mBody.reset();
    mMatter.reset();
    if (mNode) mScene->destroySceneNode(mNode);
    mNode = nullptr;
    mScene = nullptr;
}

} // namespace bbfx
