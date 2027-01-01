#include "WorldNode.h"
#include "../../audio/Sound.h"
#include "../../core/Chance.h"
#include "../../core/KeptGlState.h"
#include "../../core/Meter.h"
#include "../../core/PrimitiveNodes.h"
#include "../../fx/Picture.h"

#include <OgreCamera.h>
#include <OgreRenderTarget.h>
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>
#include <OgreViewport.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

namespace bbfx {

namespace {
constexpr double kTwoPi = 6.283185307179586;
constexpr double kCellCount = 1024.0, kBackAndForth = 512.0;    // les mêmes que dans world.glsl
constexpr int kGroup = 4;                                       // points de l'image par point du premier calcul
constexpr GLuint kReachUnit = 9, kGrainUnit = 13;               // places que ni OGRE ni StageLight n'emploient
constexpr int kGrains = 64;                                     // tirages de côté, comme dans world.glsl
/// Longueur d'une cellule de chaque monde, en unités.
struct World { const char* name; double cell; };
constexpr World kWorlds[] = {{"arches", 3.0}, {"stairs", 4.0}, {"canyon", 4.0}, {"caves", 4.0}, {"towers", 2.0}, {"dunes", 4.0}};
/// Les quatre vagues du trajet, deux en largeur et deux en hauteur : tours par longueur de virage, part de la pente.
constexpr double kOften[] = {1.0, 2.23, 0.81, 1.71};
constexpr float kSlope[] = {0.32f, 0.2f, 0.13f, 0.09f};
} // namespace

WorldNode::WorldNode(const std::string& name, Ogre::SceneManager* scene) : AnimationNode(name), mScene(scene) {
    NodeSettings(*this, mSpec)
        .choice("world", "World", "arches", {"arches", "stairs", "canyon", "caves", "towers", "dunes"})
        .place("position", Ogre::Vector3(0.0f, 0.0f, 200.0f), "Put it where the camera is: the way runs from there")
        .place("rotation", Ogre::Vector3::ZERO)
        .number("size", "Size", 100.0f, 1.0f, 2000.0f, "Width of the free way: nothing ever stands in it")
        .number("speed", "Speed", 0.5f, -8.0f, 8.0f, "Cells per beat: columns, flights, towers")
        .number("form", "Form", 0.3f, 0.0f, 1.0f, "Pointed arches, thick beams, steep cliffs, wide caves, a city that rolls up, high dunes")
        .number("detail", "Detail", 0.5f, 0.0f, 1.0f, "How finely it is cut")
        .number("bend", "Bends", 0.4f, 0.0f, 1.0f, "How strongly the way turns")
        .number("bend_length", "Bend length", 12.0f, 2.0f, 100.0f, "Cells from one bend to the next")
        .count("seed", "Chance", 1, 1, 9999, "Another number, another world")
        .number("sight", "Sight", 12.0f, 2.0f, 40.0f, "Cells seen ahead: the last ones melt into what is behind")
        .number("sound", "Sound", 0.5f, 0.0f, 2.0f, "Each place moves and shines with its own note")
        .number("hits", "Hits", 0.0f, 0.0f, 1.0f, "Everything jumps on every kick")
        .text("material", "Material", "", "A physical material, or any other for its picture", ParamType::MATERIAL)
        .link("material_source", "Link a video, a texture or a mix: it covers the walls")
        .number("picture_size", "Picture size", 1.0f, 0.05f, 20.0f, "1: as wide as the free way")
        .number("screen", "Screen light", 0.0f, 0.0f, 10.0f, "0: the picture is painted on. Above: it shines like a screen")
        .color("color", "Color", Ogre::ColourValue(0.62f, 0.57f, 0.5f), "Multiplies the material")
        .color("second", "Second color", Ogre::ColourValue(0.35f, 0.4f, 0.55f), "Of every other stone, flight, layer or tower")
        .number("mix", "Second color strength", 0.8f, 0.0f, 1.0f)
        .color("lights", "Lines of light", Ogre::ColourValue(1.0f, 0.55f, 0.2f))
        .number("shine", "Strength of the lines", 1.0f, 0.0f, 10.0f, "Columns, steps, hollows, veins, windows, rings")
        .color("runner", "Running light", Ogre::ColourValue(1.0f, 0.4f, 0.8f))
        .number("runs", "Running light strength", 0.0f, 0.0f, 10.0f, "A light runs away on every kick")
        .number("glow", "Glow", 1.0f, 0.0f, 10.0f, "Multiplies the light of the material")
        .number("quality", "Quality", 0.6f, 0.1f, 1.0f, "Lower: faster, less exact");
    setParamSpec(&mSpec);
    addOutput(new AnimationPort("entity"));
    addOutput(new AnimationPort("depth_ahead"));
    setPortTooltip("depth_ahead", "How far the next wall is, straight along the way");
    addOutput(new AnimationPort("room"));
    setPortTooltip("room", "How far the nearest wall is, all around: never 0 on the way");
    mColor = std::make_unique<ColorSetting>(*this, mSpec, "color");
    mSecond = std::make_unique<ColorSetting>(*this, mSpec, "second");
    mLights = std::make_unique<ColorSetting>(*this, mSpec, "lights");
    mRun = std::make_unique<ColorSetting>(*this, mSpec, "runner");
    if (!mScene) return;
    static int sCount = 0;
    mNode = mScene->getRootSceneNode()->createChildSceneNode();
    Meter::own(*mNode, *this);
    mMatter = std::make_unique<OwnMatter>("BBFx/WorldMatter");
    mBody = std::make_unique<Drawable>("World_" + std::to_string(++sCount));
    mBody->setMaterial(mMatter->get());
    mBody->setCastShadows(false);
    mBody->addCounted(3);
    mBody->beforeDrawing = [this](Ogre::SceneManager& now) { reach(now); };
    mNode->attachObject(mBody.get());
}

WorldNode::~WorldNode() { cleanup(); }

void WorldNode::restartAt(double) {
    mPace.restart();
    mAge = -1;
    mSeen = false;
    mBend = -1.0f;
}

void WorldNode::travel() {
    const auto* world = mSpec.getParam("world");
    const auto which = static_cast<std::size_t>(std::max<std::ptrdiff_t>(std::find(world->choices.begin(), world->choices.end(), world->stringVal) - world->choices.begin(), 0)) % std::size(kWorlds);
    const double cell = kWorlds[which].cell;
    const auto* time = RootTimeNode::instance();
    const double cells = mPace.at(time ? time->getExactBeat() : 0.0, std::clamp(in("speed"), -64.0f, 64.0f));
    const double row = std::floor(cells), here = cells * cell;
    const double seed = mSpec.getParam("seed")->intVal;
    mUnit = std::max(in("size"), 0.01f) * 0.5f;

    // Un virage plus court ou plus long garde la place atteinte dans chaque vague : la vue ne saute pas.
    const float length = std::clamp(in("bend_length"), 1.0f, 1000.0f);
    // Un autre tirage change aussi les virages : dans un monde régulier, ce sont eux qu'on voit changer.
    if (mBend < 0.0f || seed != mSeed) for (int i = 0; i < 4; ++i) mWaves[i] = std::fmod(seed * (1.3 + 0.7 * i), kTwoPi) + kTwoPi * kOften[i] * cells / length;
    else for (int i = 0; i < 4; ++i) mWaves[i] += mTurns[i] * (here - mBefore);
    mBefore = here;
    mSeed = seed;
    mBend = std::clamp(in("bend"), 0.0f, 1.0f);
    mBendLength = length;
    float lean = 0.0f;
    for (int i = 0; i < 4; ++i) {
        mTurns[i] = kTwoPi * kOften[i] / (length * cell);
        mWaves[i] = std::remainder(mWaves[i], kTwoPi);
        mAsked.turn[i] = static_cast<float>(mTurns[i]);
        mAsked.wide[i] = mBend * kSlope[i] / static_cast<float>(mTurns[i]);
        mAsked.from[i] = static_cast<float>(mWaves[i]);
        lean += mBend * kSlope[i];
    }
    const float sound = std::clamp(in("sound"), 0.0f, 2.0f), hits = std::clamp(in("hits"), 0.0f, 1.0f) * Sound::pulse(Sound::instance().kick(), 0.25f);
    mAsked.kind = {static_cast<float>(which), std::clamp(in("form"), 0.0f, 1.0f), std::clamp(in("detail"), 0.0f, 1.0f), static_cast<float>(std::fmod(seed * 7.13, 97.0))};
    mAsked.place = {static_cast<float>(cell), static_cast<float>((cells - row) * cell), static_cast<float>(row - std::floor(row / kCellCount) * kCellCount),
                    static_cast<float>(here - std::floor(here / kBackAndForth) * kBackAndForth)};
    // Une pente étire les distances : la part sûre d'une distance diminue avec elle.
    mAsked.more = {std::clamp(in("sight"), 1.0f, 60.0f) * static_cast<float>(cell), sound, hits, 1.0f / std::sqrt(1.0f + 0.5f * lean * lean + lean * std::sqrt(4.0f + lean * lean) * 0.5f)};

    // Le repère de la place : au milieu du passage, tourné comme lui, un peu penché dans les virages.
    Ogre::Vector3 at = Ogre::Vector3::ZERO, ahead = Ogre::Vector3::UNIT_Z;
    float curve = 0.0f;
    for (int i = 0; i < 4; ++i) {
        const float a = mAsked.from[i], across = mAsked.wide[i] * std::sin(a), slope = mAsked.wide[i] * mAsked.turn[i] * std::cos(a);
        (i < 2 ? at.x : at.y) += across;
        (i < 2 ? ahead.x : ahead.y) += slope;
        if (i < 2) curve -= mAsked.wide[i] * mAsked.turn[i] * mAsked.turn[i] * std::sin(a);
    }
    ahead.normalise();
    const Ogre::Vector3 right = ahead.crossProduct(Ogre::Vector3(std::clamp(curve * 1.5f, -0.35f, 0.35f), 1.0f, 0.0f)).normalisedCopy(), up = right.crossProduct(ahead);
    Ogre::Matrix3 facing;
    facing.FromAxes(right, up, -ahead);                 // la vue regarde vers -Z
    Ogre::Matrix4 seen = Ogre::Matrix4::IDENTITY;
    seen.makeTransform(at, Ogre::Vector3::UNIT_SCALE, Ogre::Quaternion(facing));
    Ogre::Matrix4 from = Ogre::Matrix4::IDENTITY;
    from.makeInverseTransform(mNode->_getDerivedPosition(), Ogre::Vector3(mUnit), mNode->_getDerivedOrientation());
    mAsked.into = seen * from;
}

/// Chaque point tient son tirage et ceux de ses voisins : une lecture en donne quatre.
void WorldNode::draw() {
    if (mGrain) return;
    Chance chance(38);
    std::vector<std::uint8_t> drawn(kGrains * kGrains * kGrains), points(drawn.size() * 4);
    for (auto& one : drawn) one = static_cast<std::uint8_t>(chance.whole(0, 255));
    const auto at = [&drawn](int x, int y, int z) { return drawn[static_cast<std::size_t>((z * kGrains + y % kGrains) * kGrains + x % kGrains)]; };
    auto* point = points.data();
    for (int z = 0; z < kGrains; ++z) for (int y = 0; y < kGrains; ++y) for (int x = 0; x < kGrains; ++x)
        for (int i = 0; i < 4; ++i) *point++ = at(x + (i & 1), y + (i >> 1), z);
    glGenTextures(1, &mGrain);
    glBindTexture(GL_TEXTURE_3D, mGrain);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    gl::TexImage3D(GL_TEXTURE_3D, 0, GL_RGBA8, kGrains, kGrains, kGrains, 0, GL_RGBA, GL_UNSIGNED_BYTE, points.data());
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glBindTexture(GL_TEXTURE_3D, 0);
}

void WorldNode::give(gl::Program& program) {
    draw();
    program.read("grainTex", mGrain, GL_TEXTURE_3D).set("worldKind", mAsked.kind).set("worldPlace", mAsked.place).set("wayWide", mAsked.wide).set("wayTurn", mAsked.turn).set("wayFrom", mAsked.from)
        .set("worldMore", mAsked.more).set("intoWorld", mAsked.into);
}

void WorldNode::reach(Ogre::SceneManager& scene) {
    const auto* viewport = scene.getCurrentViewport();
    if (!viewport || !viewport->getCamera()) return;
    const auto& camera = *viewport->getCamera();
    const int width = std::max(viewport->getActualWidth(), 1), height = std::max(viewport->getActualHeight(), 1);
    Ogre::Matrix4 projection = camera.getProjectionMatrixWithRSDepth();
    if (viewport->getTarget()->requiresTextureFlipping()) for (int i = 0; i < 4; ++i) projection[1][i] = -projection[1][i];
    const Ogre::Matrix4 back = (projection * Ogre::Matrix4(camera.getViewMatrix(true))).inverse();
    const bool flat = camera.getProjectionType() == Ogre::PT_ORTHOGRAPHIC;

    const KeptGlState kept;
    const int wide = (width + kGroup - 1) / kGroup, high = (height + kGroup - 1) / kGroup;
    mReach.ensure(wide, high, GL_R32F, 1, GL_NEAREST);
    gl::drawInto(mReach);
    if (flat) {                                         // les regards sont parallèles : pas de cône
        const float none[4] = {};
        gl::ClearBufferfv(GL_COLOR, 0, none);
    } else if (mReachProgram.use()) {
        give(mReachProgram);
        const float spread = std::sqrt(2.0f) * 0.5f * kGroup * 2.0f * std::tan(camera.getFOVy().valueRadians() * 0.5f) / static_cast<float>(height);
        mReachProgram.set("inverseViewProj", back)
            .set("cone", Ogre::Vector4(2.0f * kGroup / static_cast<float>(width), 2.0f * kGroup / static_cast<float>(height), spread, 60.0f + 100.0f * std::clamp(in("quality"), 0.1f, 1.0f)));
        gl::drawScreen();
    }
    gl::ActiveTexture(GL_TEXTURE0 + kReachUnit);
    gl::BindSampler(kReachUnit, 0);
    glBindTexture(GL_TEXTURE_2D, mReach.id());
    draw();
    gl::ActiveTexture(GL_TEXTURE0 + kGrainUnit);
    gl::BindSampler(kGrainUnit, 0);
    glBindTexture(GL_TEXTURE_3D, mGrain);
}

void WorldNode::probe() {
    const KeptGlState kept;
    const auto* time = RootTimeNode::instance();
    const bool exact = time && time->getFixedStep() > 0.0;
    float read[4] = {};
    bool known = false;
    if (mAge >= 0 && ++mAge >= 2 && !exact) {           // deux images plus tard, la carte l'a rendue
        mAge = -1;
        gl::BindBuffer(GL_PIXEL_PACK_BUFFER, mReader);
        gl::GetBufferSubData(GL_PIXEL_PACK_BUFFER, 0, sizeof(read), read);
        gl::BindBuffer(GL_PIXEL_PACK_BUFFER, 0);
        known = true;
    }
    if (mAge < 0 || exact) {
        mProbe.ensure(2, 1, GL_RG32F, 1, GL_NEAREST);
        gl::drawInto(mProbe);
        if (!mProbeProgram.use()) return;
        give(mProbeProgram);
        // La caméra du public, pas celle qu'une zone de projection vient d'emprunter. Au départ d'une partie, celle du direct d'avant ne compte pas.
        const Ogre::Vector3 eye = mAsked.into * (std::exchange(mSeen, true) ? mScene->getCamera("MainCamera")->getDerivedPosition() : mNode->_getDerivedPosition());
        mProbeProgram.set("eyePlace", Ogre::Vector4(eye.x, eye.y, eye.z, 1.0f));
        gl::drawScreen();
        glReadBuffer(GL_COLOR_ATTACHMENT0);
        if (exact) {                                    // à l'export, la valeur de cette image, pas d'une autre
            glReadPixels(0, 0, 2, 1, GL_RG, GL_FLOAT, read);
            known = true;
            mAge = -1;
        } else {
            if (!mReader) {
                gl::GenBuffers(1, &mReader);
                gl::BindBuffer(GL_PIXEL_PACK_BUFFER, mReader);
                gl::BufferData(GL_PIXEL_PACK_BUFFER, sizeof(read), nullptr, GL_STREAM_READ);
            }
            gl::BindBuffer(GL_PIXEL_PACK_BUFFER, mReader);
            Meter::instance().readBack(2, 1, GL_RG, GL_FLOAT);
            gl::BindBuffer(GL_PIXEL_PACK_BUFFER, 0);
            mAge = 0;
        }
    }
    if (!known) return;
    getOutputs().at("depth_ahead")->setValue(read[0] * mUnit);
    getOutputs().at("room")->setValue(std::min(read[1], read[3]) * mUnit);
}

void WorldNode::update() {
    if (!mScene) return;
    const auto degrees = placeAt(*this, "rotation");
    mNode->setPosition(placeAt(*this, "position"));
    mNode->setOrientation(Ogre::Quaternion(Ogre::Degree(degrees.y), Ogre::Vector3::UNIT_Y) * Ogre::Quaternion(Ogre::Degree(degrees.x), Ogre::Vector3::UNIT_X)
                          * Ogre::Quaternion(Ogre::Degree(degrees.z), Ogre::Vector3::UNIT_Z));
    travel();
    mMatter->wear(mSpec.getParam("material")->stringVal, linkedPicture(*this, "material_source"), std::max(in("screen"), 0.0f), linkedSeeThrough(*this, "material_source"));
    // Le bout de la vue se fond dans ce qu'il y a derrière : toujours mélangé, et toujours présent dans la profondeur.
    auto* pass = mMatter->pass();
    if (!pass->isTransparent()) pass->setSceneBlending(Ogre::SBT_TRANSPARENT_ALPHA);
    if (!pass->getDepthWriteEnabled()) pass->setDepthWriteEnabled(true);

    const auto params = pass->getFragmentProgramParameters();
    const auto put = [&params](const char* name, const Ogre::ColourValue& c, float w) { params->setNamedConstant(name, Ogre::Vector4(c.r, c.g, c.b, w)); };
    params->setNamedConstant("worldKind", mAsked.kind);
    params->setNamedConstant("worldPlace", mAsked.place);
    params->setNamedConstant("wayWide", mAsked.wide);
    params->setNamedConstant("wayTurn", mAsked.turn);
    params->setNamedConstant("wayFrom", mAsked.from);
    params->setNamedConstant("worldMore", mAsked.more);
    params->setNamedConstant("intoWorld", mAsked.into);
    params->setNamedConstant("fromWorld", mAsked.into.inverse());
    put("worldTone", mColor->read(), 1.0f);
    put("worldSecond", mSecond->read(), std::clamp(in("mix"), 0.0f, 1.0f));
    put("worldLight", mLights->read(), std::max(in("shine"), 0.0f));
    const auto& kick = Sound::instance().kick();
    const float sight = mAsked.more.x, run = kick.age * static_cast<float>((RootTimeNode::instance() ? RootTimeNode::instance()->getBPM() : 120.0) / 60.0) * sight;
    put("worldRun", mRun->read(), run);                 // un coup traverse la vue en un battement
    params->setNamedConstant("worldLook", Ogre::Vector4(12.0f + 60.0f * std::clamp(in("quality"), 0.1f, 1.0f), run < sight ? std::max(in("runs"), 0.0f) * kick.strength * (1.0f - run / sight) : 0.0f,
                                                        mUnit, std::max(in("glow"), 0.0f)));
    params->setNamedConstant("laid", Ogre::Vector4(2.0f, std::max(in("picture_size"), 0.01f) * mUnit * 2.0f, 0.0f, 0.0f));
    const auto mist = mScene->getFogMode();
    params->setNamedConstant("mist", Ogre::Vector4(mist == Ogre::FOG_EXP ? 1.0f : mist == Ogre::FOG_EXP2 ? 2.0f : mist == Ogre::FOG_LINEAR ? 3.0f : 0.0f,
                                                   mScene->getFogDensity(), mScene->getFogStart(), mScene->getFogEnd()));
    params->setNamedConstant("mistColor", mScene->getFogColour());
    probe();
    show(isUserVisible() && isEnabled());
}

void WorldNode::show(bool shown) { if (mBody) mBody->setVisible(shown); }
void WorldNode::setEnabled(bool en) { AnimationNode::setEnabled(en); show(en && mUserVisible); }
void WorldNode::setUserVisible(bool v) { AnimationNode::setUserVisible(v); show(v && mEnabled); }

void WorldNode::cleanup() {
    if (!mScene) return;
    if (mBody) mBody->detachFromParent();
    mBody.reset();
    mMatter.reset();
    mReach.release();
    mProbe.release();
    mReachProgram.release();
    mProbeProgram.release();
    if (mReader) gl::DeleteBuffers(1, &mReader);
    if (mGrain) glDeleteTextures(1, &mGrain);
    mReader = mGrain = 0;
    if (mNode) mScene->destroySceneNode(mNode);
    mNode = nullptr;
    mScene = nullptr;
}

} // namespace bbfx
