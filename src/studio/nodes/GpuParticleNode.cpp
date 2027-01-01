#include "GpuParticleNode.h"
#include "FluidNode.h"
#include "../../core/LeftRunning.h"
#include "../../core/Meter.h"
#include "Placed.h"
#include "../../core/KeptGlState.h"
#include "../../core/Preload.h"
#include "../../fx/Picture.h"
#include "../render/PointCloud.h"
#include "../render/ShadowMaterials.h"
#include "../ToastSystem.h"
#include "../../core/PrimitiveNodes.h"

#include <OgreMaterialManager.h>
#include <OgrePass.h>
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>
#include <OgreTechnique.h>
#include <OgreTextureUnitState.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <utility>

namespace bbfx {

static constexpr int kWide = 1024;
static constexpr const char* kClouds = "Point cloud (*.ply)\0*.ply\0All Files\0*.*\0";

/// Tout ce dont un pas de calcul a besoin.
struct GpuParticleNode::Step {
    float dt, time;
    int birth;                      // place dans la liste de l'entrée `birth`
    float birthSize, life, speed;
    Ogre::Vector3 origin, pullTo;
    Ogre::Quaternion facing;
    float flow, flowSize, flowPlace, swirl, pull, gravity, blow, drag;     // flowPlace : jusqu'où le courant a tourné
    float hold, passage;
    float foot = -0.5f;             // bas de la forme, qu'atteint ce qui tombe
    Ogre::Matrix4 shapeFrom;        // d'une forme de taille 1 au monde
    Ogre::Vector3 place = Ogre::Vector3::ZERO;          // centre de la feuille d'un fluide relié
    Ogre::Vector4 carried = Ogre::Vector4::ZERO;        // fermeté, hauteur, largeur sur hauteur
    GLuint current = 0;
    Ogre::Vector4 live = Ogre::Vector4::ZERO;           // 1 : l'image reliée est la première forme, la seconde ; largeur et hauteur de cette image, la plus grande vaut 1
    Ogre::Vector4 undone = Ogre::Vector4::ZERO;         // part défaite, façon, relief, demi-largeur de la forme
    GLuint picture = 0;
};

GpuParticleNode::GpuParticleNode(const std::string& name, Ogre::SceneManager* scene) : AnimationNode(name), mScene(scene) {
    const std::vector<std::string> shapes = {"none", "model", "text", "picture", "linked picture", "cloud"};
    NodeSettings(*this, mSpec)
        .count("count", "Particles", 100000, 100, kMost)
        .choice("birth", "Born from", "sphere", {"point", "sphere", "ring", "disc", "box", "shape", "spiral"}, "Shape: from the first shape below. Spiral: the arms of a galaxy")
        .link("source", "Link an object: the particles are born there")
        .place("position", Ogre::Vector3::ZERO)
        .place("rotation", Ogre::Vector3::ZERO, "Turns the shapes, the place of birth and the axis of Swirl")
        .number("birth_size", "Birth size", 40.0f, 0.0f, 400.0f)
        .number("life", "Life", 4.0f, 0.0f, 30.0f, "Seconds. 0: they never die")
        .number("speed", "Speed", 4.0f, 0.0f, 100.0f, "At birth")
        .choice("shape", "Shape", "none", shapes, "The particles gather on it")
        .choice("second_shape", "Second shape", "none", shapes, "Where they go when Passage rises")
        .text("model", "Model", "knot.mesh", "", ParamType::MESH)
        .text("second_model", "Second model", "sphere.mesh", "", ParamType::MESH)
        .text("words", "Text", "BBFX")
        .text("font", "Font", "Anton-Regular.ttf", "A font of the pack, or the path of a .ttf or .otf file")
        .text("shape_picture", "Shape picture", "", "The particles gather on its light parts", ParamType::TEXTURE)
        .link("material_source", "Link a video, a camera or a fluid: with the shape Linked picture, each particle holds one point of it")
        .number("relief", "Relief", 0.0f, -2.0f, 2.0f, "Pictures: how far the light parts come forward, compared to their size")
        .number("leave_out", "Leave out the dark", 0.06f, 0.0f, 1.0f, "Linked picture: what is darker than this shows no particle")
        .number("shape_size", "Shape size", 60.0f, 1.0f, 500.0f)
        .number("passage", "Passage", 0.0f, 0.0f, 1.0f, "0: first shape. 1: second shape")
        .number("hold", "Hold", 0.8f, 0.0f, 1.0f, "How firmly they keep to the shape. 0: they are let go")
        .number("undo", "Undo", 0.0f, 0.0f, 1.0f, "Takes the shape apart, then puts it back together: link a knob or a kick")
        .choice("undo_as", "Undone by", "wind", {"wind", "burst", "fall"}, "Wind: blown away from one side to the other. Burst: thrown all around. Fall: it collapses")
        .number("flow", "Flow", 8.0f, 0.0f, 100.0f, "Carries them like smoke in the air")
        .number("flow_size", "Flow size", 30.0f, 1.0f, 200.0f, "Size of the eddies")
        .number("flow_speed", "Flow speed", 0.3f, 0.0f, 4.0f)
        .number("swirl", "Swirl", 0.0f, -100.0f, 100.0f, "Turns them around the centre")
        .number("pull", "Pull", 0.0f, -100.0f, 100.0f, "Towards the centre, or the linked object. Below 0: pushes away")
        .link("pull_to", "Link an object: Pull and Swirl act around it")
        .number("gravity", "Gravity", 0.0f, -100.0f, 100.0f)
        .number("blow", "Blow", 0.0f, 0.0f, 1.0f, "Every rise throws the particles away: link a kick")
        .number("blow_force", "Blow force", 60.0f, 0.0f, 400.0f)
        .number("drag", "Drag", 1.0f, 0.0f, 10.0f, "How fast they slow down")
        .link("current_source", "Link a fluid: its current carries the particles")
        .number("current", "Current", 1.0f, 0.0f, 4.0f, "How firmly the fluid holds them")
        .number("current_size", "Current size", 80.0f, 1.0f, 1000.0f, "Height of the fluid in the scene; its centre is Position")
        .number("grain", "Grain", 0.35f, 0.01f, 10.0f, "Size of a particle")
        .number("trail", "Trail", 0.0f, 0.0f, 0.5f, "Stretches them along their path, in seconds")
        .choice("look", "Look", "light", {"light", "dust", "beads", "points"}, "Light adds up. Dust covers. Beads are small lit balls. Points are sharp, and keep their size from near and far")
        .number("point_size", "Point size", 2.0f, 1.0f, 40.0f, "Look Points: in pixels, on a picture 1080 pixels high")
        .choice("color_by", "Color by", "age", {"age", "speed", "shape", "chance"}, "Shape: the colors of the model or of the picture")
        .color("color", "Color", Ogre::ColourValue(0.4f, 0.7f, 1.0f))
        .color("second", "Second color", Ogre::ColourValue(1.0f, 0.3f, 0.6f))
        .number("glow", "Glow", 1.0f, 0.0f, 10.0f)
        .number("opacity", "Opacity", 0.6f, 0.0f, 1.0f, "With the look Points: how many of them show, from none to all")
        .number("sound", "Sound", 0.0f, 0.0f, 5.0f, "The particles grow with their own note");
    for (const auto& [param, label, file] : {std::tuple{"cloud", "Point cloud", "resources/pack/clouds/nave.ply"}, std::tuple{"second_cloud", "Second point cloud", "resources/pack/clouds/street.ply"}}) {
        ParamDef def;
        def.name = param; def.label = label; def.type = ParamType::STRING;
        def.stringVal = file; def.fileFilter = kClouds;
        def.tooltip = "3D scan in a PLY file, with its colors";
        mSpec.addParam(def);
    }
    ParamDef drawn;
    drawn.name = "drawn"; drawn.label = "Particles drawn"; drawn.type = ParamType::INT; drawn.readOnly = true;
    mSpec.addParam(drawn);
    setParamSpec(&mSpec);
    addOutput(new AnimationPort("entity"));
    mColor = std::make_unique<ColorSetting>(*this, mSpec, "color");
    mSecond = std::make_unique<ColorSetting>(*this, mSpec, "second");
    if (!mScene) return;
    static int sCount = 0;
    mId = std::to_string(++sCount);
    mOnCard = !std::getenv("BBFX_NO_GPU_SIM");
    auto& materials = Ogre::MaterialManager::getSingleton();
    mMaterial = materials.getByName("BBFx/Particles", Ogre::RGN_AUTODETECT)->clone("Particles_" + mId, Ogre::RGN_DEFAULT);
    mMaterial->load();
    mNode = mScene->getRootSceneNode()->createChildSceneNode();
    Meter::own(*mNode, *this);
    mBody = std::make_unique<Drawable>("GpuParticles_" + mId);
    mBody->setMaterial(mMaterial);
    mNode->attachObject(mBody.get());
}

GpuParticleNode::~GpuParticleNode() {
    for (auto& shape : mShapes) leaveRunning(shape.coming);
    cleanup();
}

void GpuParticleNode::resize(int count) {
    if (count == mCount) return;
    mCount = count;
    mHigh = (count + kWide - 1) / kWide;
    for (int i = 0; i < 2; ++i) {
        mPlaces[i].rebuild("ParticlePlaces_" + mId + "_" + std::to_string(i), kWide, mHigh, Ogre::PF_FLOAT32_RGBA, Ogre::TU_RENDERTARGET);
        mSpeeds[i].rebuild("ParticleSpeeds_" + mId + "_" + std::to_string(i), kWide, mHigh, Ogre::PF_FLOAT32_RGBA, Ogre::TU_RENDERTARGET);
    }
    mFresh = true;
    mReading = false;
    mCpuPlaces.assign(mOnCard ? 0 : static_cast<std::size_t>(kWide) * mHigh, Ogre::Vector4(0.0f));
    mCpuSpeeds = mCpuPlaces;
    mBody->clearParts();
    mBody->addCounted(static_cast<std::size_t>(count) * 6);
    mSpec.getParam("drawn")->intVal = count;
}

/// Calcule les points et les range en lignes de `kWide`. `flat` : une forme sans épaisseur en reçoit un peu ; `relief` : la
/// clarté de chaque point accompagne sa place, pour l'avancer.
std::shared_ptr<const GpuParticleNode::Laid> GpuParticleNode::layOut(const ShapeRecipe& recipe, int count, bool flat, bool relief) {
    auto laid = std::make_shared<Laid>();
    try {
        const auto points = recipe();
        laid->high = (count + kWide - 1) / kWide;
        laid->places.assign(static_cast<std::size_t>(kWide) * laid->high * 4, 0.0f);
        laid->colors.assign(laid->places.size(), 255);
        for (std::size_t i = 0; i < points.size(); ++i) {
            const auto& p = points[i];
            // Un peu d'épaisseur : une surface parfaite scintille.
            const float inside = static_cast<float>(i % 97) / 97.0f * 0.006f;
            laid->places[i * 4] = p.at.x - p.up.x * inside;
            laid->places[i * 4 + 1] = p.at.y - p.up.y * inside;
            laid->places[i * 4 + 2] = p.at.z - p.up.z * inside + (flat ? (static_cast<float>(i * 7919 % 1009) / 1009.0f - 0.5f) * 0.03f : 0.0f);
            if (relief) laid->places[i * 4 + 3] = 0.299f * p.color.r + 0.587f * p.color.g + 0.114f * p.color.b - 0.5f;
            for (int k = 0; k < 3; ++k) laid->colors[i * 4 + k] = static_cast<std::uint8_t>(std::lround(std::clamp(p.color[k], 0.0f, 1.0f) * 255.0f));
        }
        laid->foot = laid->wide = 0.0f;
        for (const auto& p : points) { laid->foot = std::min(laid->foot, p.at.y); laid->wide = std::max(laid->wide, std::abs(p.at.x)); }
    } catch (const std::exception& e) {
        laid->error = e.what();
    }
    return laid;
}

/// Fait calculer cette forme dans un autre fil, puis la remet à la carte. Vrai quand elle est montrée, ou qu'il ne reste qu'à la montrer (`settle`).
bool GpuParticleNode::prepare(Shape& shape, const std::string& kind, bool second, int count) {
    const char *model = second ? "second_model" : "model", *cloud = second ? "second_cloud" : "cloud";
    const auto text = [this](const char* name) { return mSpec.getParam(name)->stringVal; };
    std::string wanted = std::to_string(count) + (mOnCard ? '|' : '!') + kind + '|';
    if (kind == "model") wanted += text(model);
    if (kind == "text") wanted += text("words") + '|' + text("font");
    if (kind == "picture") wanted += text("shape_picture");
    if (kind == "cloud") wanted += text(cloud);
    auto& preload = Preload::instance();
    const bool atOnce = preload.isAtOnce();
    for (;;) {
        if (shape.making.empty()) {
            if (wanted == shape.shown) return true;
            shape.making = wanted;
            shape.laid.reset();
            if (kind == "none" || kind == "linked picture") {
                shape.laid = std::make_shared<Laid>();
            } else {
                try {
                    const auto recipe = kind == "model" ? shapeOfMesh(text(model), count) : kind == "text" ? shapeOfText(text("font"), text("words"), count)
                        : kind == "cloud" ? shapeOfCloud(text(cloud), count) : shapeOfPicture(text("shape_picture"), count);
                    const bool picture = kind == "picture";
                    shape.coming = std::async(atOnce ? std::launch::deferred : std::launch::async, layOut, recipe, count, picture || kind == "text", picture);
                } catch (const std::exception& e) {
                    shape.laid = std::make_shared<Laid>(Laid{0, -0.5f, 0.5f, {}, {}, e.what()});
                }
            }
        }
        if (!shape.laid) {
            if (!atOnce && shape.coming.wait_for(std::chrono::seconds(0)) == std::future_status::timeout) {
                preload.noteWaiting();
                return false;
            }
            shape.laid = shape.coming.get();
        }
        if (shape.making == wanted) {
            const bool sent = send(shape, atOnce);
            if (!sent) preload.noteWaiting();
            return sent;
        }
        shape.forget();         // demandée autrement entre-temps
    }
}

/// Remet la forme calculée à la carte, une bande par image. Vrai quand tout y est.
bool GpuParticleNode::send(Shape& shape, bool atOnce) {
    const auto& laid = *shape.laid;
    if (laid.places.empty()) return true;
    if (!shape.sendingPlaces) {
        const auto name = "ParticleShape_" + mId + "_" + std::to_string(&shape - mShapes) + "_" + std::to_string(shape.turn ^= 1);
        shape.nextPlaces.rebuild(name, kWide, laid.high, Ogre::PF_FLOAT32_RGBA, Ogre::TU_STATIC);
        shape.nextColors.rebuild(name + "c", kWide, laid.high, Ogre::PF_BYTE_RGBA, Ogre::TU_STATIC);
        shape.sendingPlaces.emplace(laid.places.data(), kWide, laid.high, GL_RGBA, GL_FLOAT, 4 * sizeof(float));
        shape.sendingColors.emplace(laid.colors.data(), kWide, laid.high, GL_RGBA, GL_UNSIGNED_BYTE, 4);
    }
    const KeptGlState kept;
    for (auto [texture, sending] : {std::pair{&shape.nextPlaces, &shape.sendingPlaces}, std::pair{&shape.nextColors, &shape.sendingColors}}) {
        glBindTexture(GL_TEXTURE_2D, gl::idOf(texture->get()));
        while (!(*sending)->isDone()) {
            (*sending)->step();
            if (!atOnce) return shape.sendingColors->isDone();
        }
    }
    return true;
}

/// Montre la forme préparée à la place de celle d'avant.
void GpuParticleNode::settle(Shape& shape) {
    if (shape.making.empty()) return;
    shape.shown = std::exchange(shape.making, {});
    shape.error = shape.laid->error;
    shape.live = shape.shown.find("linked picture|") != std::string::npos;
    shape.foot = shape.laid->foot;
    shape.wide = std::max(shape.laid->wide, 1e-3f);
    shape.places.swap(shape.nextPlaces);
    shape.colors.swap(shape.nextColors);
    auto& cpu = mCpuShapes[&shape - mShapes];
    cpu.clear();
    if (!mOnCard)
        for (std::size_t i = 0; i < shape.laid->places.size(); i += 4) cpu.emplace_back(&shape.laid->places[i]);
    shape.forget();
    setErrorText(mShapes[0].error.empty() ? mShapes[1].error : mShapes[0].error);
}

// ── Un pas de calcul ──

bool GpuParticleNode::isShaped(const Step& step) const { return mShapes[0].places || mShapes[1].places || step.live.x + step.live.y > 0.5f; }

void GpuParticleNode::stepOnCard(const Step& step) {
    const KeptGlState kept;
    gl::load();
    const int next = 1 - mNow;
    if (!mFramebuffer) gl::GenFramebuffers(1, &mFramebuffer);
    gl::BindFramebuffer(GL_FRAMEBUFFER, mFramebuffer);
    gl::FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gl::idOf(mPlaces[next].get()), 0);
    gl::FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, gl::idOf(mSpeeds[next].get()), 0);
    static constexpr GLenum kBoth[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    gl::DrawBuffers(2, kBoth);
    if (gl::CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE || !mProgram.use()) {
        mOnCard = false;        // la suite, sur le processeur, dès l'image suivante
        mCount = 0;
        return;
    }
    glViewport(0, 0, kWide, mHigh);
    const auto shape = [this](int i) { return gl::idOf(mShapes[mShapes[i].places ? i : 0].places.get()); };
    const bool some = isShaped(step);
    mProgram.read("placeTex", gl::idOf(mPlaces[mNow].get())).read("speedTex", gl::idOf(mSpeeds[mNow].get()));
    if (mShapes[0].places || mShapes[1].places) {
        const GLuint first = mShapes[0].places ? shape(0) : gl::idOf(mShapes[1].places.get());
        mProgram.read("shapeATex", first).read("shapeBTex", mShapes[1].places ? shape(1) : first);
    }
    if (step.picture) mProgram.read("pictureTex", step.picture);
    mProgram.set("live", step.live).set("undone", step.undone);
    if (step.current) mProgram.read("currentTex", step.current);
    mProgram.set("carried", step.carried).set("carriedFrom", step.place);
    mProgram.set("clock", Ogre::Vector4(step.dt, step.time, mFresh ? 1.0f : 0.0f, some ? 1.0f : 0.0f))
        .set("born", Ogre::Vector4(static_cast<float>(step.birth), step.birthSize, step.life, step.speed))
        .set("facing", Ogre::Vector4(step.facing.x, step.facing.y, step.facing.z, step.facing.w))
        .set("origin", step.origin).set("pullTo", step.pullTo)
        .set("air", Ogre::Vector4(step.flow, step.flowSize, step.flowPlace, step.swirl))
        .set("forces", Ogre::Vector4(step.pull, step.gravity, step.blow, step.drag))
        .set("shaped", Ogre::Vector4(step.hold, step.passage, step.foot, 0.0f)).set("shapeFrom", step.shapeFrom);
    gl::drawScreen();
    // À l'export, le pas est remis à la carte avant qu'OGRE ne lise ces textures. Sans cela, avec le pilote AMD, une
    // image plus étroite qu'elles n'y trouve parfois à jour que sa propre largeur : les autres grains gardent deux pas
    // de retard, et deux exports de la même partie diffèrent (REL-215). En direct, cette remise couperait chaque
    // image en deux et occuperait la carte bien plus longtemps (CAD-021) : elle n'y est pas faite.
    if (RootTimeNode::instance()->getFixedStep() > 0.0f) glFlush();
    mNow = next;
    mFresh = false;
}

/// Hasard stable d'un grain, de 0 à 1.
static float chanceOf(int i, int salt) {
    std::uint32_t h = static_cast<std::uint32_t>(i) * 747796405u + static_cast<std::uint32_t>(salt) * 2891336453u;
    h = ((h >> ((h >> 28) + 4u)) ^ h) * 277803737u;
    return static_cast<float>((h >> 22) ^ h) / 4294967295.0f;
}

void GpuParticleNode::stepOnProcessor(const Step& s) {
    const auto birthPlace = [&](int i, int turn) {
        const float a = chanceOf(i, turn * 3 + 1), b = chanceOf(i, turn * 3 + 2), c = chanceOf(i, turn * 3 + 3), angle = a * Ogre::Math::TWO_PI;
        const float half = s.birthSize * 0.5f;
        switch (s.birth) {
        case 0: return s.origin;
        case 1: { const float z = b * 2.0f - 1.0f, r = std::sqrt(1.0f - z * z), f = half * std::cbrt(c); return s.origin + Ogre::Vector3(std::cos(angle) * r, z, std::sin(angle) * r) * f; }
        case 2: return s.origin + s.facing * Ogre::Vector3(std::cos(angle), 0.0f, std::sin(angle)) * half;
        case 3: return s.origin + s.facing * Ogre::Vector3(std::cos(angle), 0.0f, std::sin(angle)) * half * std::sqrt(b);
        case 6: {       // deux bras autour d'un cœur
            const float out = std::pow(b, 0.75f), loose = chanceOf(i, turn * 3 + 9) - 0.5f;
            const float arm = std::floor(a * 2.0f) * Ogre::Math::PI + 5.0f * std::pow(out, 0.65f) + loose * std::abs(loose) * 5.0f - s.time * 0.12f;
            return s.origin + s.facing * Ogre::Vector3(std::cos(arm) * out, (c - 0.5f) * 0.3f * std::exp(-3.5f * out), std::sin(arm) * out) * half;
        }
        default: return s.origin + s.facing * Ogre::Vector3(a - 0.5f, b - 0.5f, c - 0.5f) * s.birthSize;
        }
    };
    const auto &first = mCpuShapes[0].empty() ? mCpuShapes[1] : mCpuShapes[0], &second = mCpuShapes[1].empty() ? first : mCpuShapes[1];
    const bool shaped = isShaped(s);
    // La même place que sur la carte, sauf le relief d'une image reliée : le processeur ne la lit pas.
    const auto goalOf = [&](int i, float chance) {
        const std::uint32_t u = static_cast<std::uint32_t>(i) * 3242174889u, w = static_cast<std::uint32_t>(i) * 2447445414u;
        const Ogre::Vector4 flat((static_cast<float>(u >> 8) / 16777216.0f - 0.5f) * s.live.z, (0.5f - static_cast<float>(w >> 8) / 16777216.0f) * s.live.w, 0.0f, 0.0f);
        const auto from = s.live.x > 0.5f || first.empty() ? flat : first[i], to = s.live.y > 0.5f || second.empty() ? flat : second[i];
        const auto held = from + (to - from) * s.passage;
        auto own = held.xyz() + Ogre::Vector3(0.0f, 0.0f, held.w * s.undone.z);
        float lost = 0.0f;
        if (s.undone.x > 0.0f) {
            const Ogre::Vector3 r(chanceOf(i, 80), chanceOf(i, 81), chanceOf(i, 82));
            const int way = static_cast<int>(s.undone.y);
            float gone = std::clamp(s.undone.x * 1.5f - 0.5f * chance, 0.0f, 1.0f);
            if (way == 0) {
                const float turn = std::clamp(own.x / (2.0f * s.undone.w) + 0.5f, 0.0f, 1.0f) * 0.8f + 0.2f * r.x;
                lost = gone = std::clamp((s.undone.x * 1.3f - turn) / 0.3f, 0.0f, 1.0f);
                own += Ogre::Vector3(0.35f + 0.65f * r.y, 0.3f * (r.z - 0.3f), 0.45f * (r.x - 0.5f)) * gone * gone;
            } else if (way == 1) {
                own += (own * 0.7f + (r - 0.5f).normalisedCopy() * (0.25f + chanceOf(i, 84))) * gone * gone * (3.0f - 2.0f * gone);
            } else {
                own += Ogre::Vector3((r.x - 0.5f) * 0.3f * gone, (s.foot + 0.05f * r.y * r.y - own.y) * gone * gone, (r.z - 0.5f) * 0.3f * gone);
            }
        }
        return std::pair{s.shapeFrom * own, lost};
    };
    const float keep = std::exp(-s.drag * s.dt);
    for (int i = 0; i < mCount; ++i) {
        auto &place = mCpuPlaces[i], &speed = mCpuSpeeds[i];
        Ogre::Vector3 p = place.xyz(), v = speed.xyz();
        const float chance = chanceOf(i, 0);
        float age = place.w + s.dt;
        const float life = s.life > 0.0f ? s.life * (0.5f + chance) : 0.0f;
        const auto [goal, lost] = shaped ? goalOf(i, chance) : std::pair{Ogre::Vector3(Ogre::Vector3::ZERO), 0.0f};
        if (mFresh || (life > 0.0f && age > life)) {
            const int turn = static_cast<int>(s.time * 7.0f) + 1;
            p = s.birth == 5 && shaped ? goal : birthPlace(i, turn);
            v = Ogre::Vector3(chanceOf(i, turn + 50) - 0.5f, chanceOf(i, turn + 51) - 0.5f, chanceOf(i, turn + 52) - 0.5f).normalisedCopy() * s.speed;
            age = mFresh ? life * chanceOf(i, 60) : 0.0f;
        }
        // Un courant fait de trois ondes croisées, sans source ni puits.
        const auto q = p / std::max(s.flowSize, 0.1f) * 3.0f;
        const float t = s.flowPlace * 2.0f;
        const Ogre::Vector3 current(std::sin(q.y + t) + std::cos(q.z * 1.7f - t), std::sin(q.z + t * 1.1f) + std::cos(q.x * 1.7f + t), std::sin(q.x - t) + std::cos(q.y * 1.7f + t * 0.9f));
        Ogre::Vector3 force = current * s.flow;
        auto to = s.pullTo - p;
        const float away = std::max(to.length(), 1.0f);
        to /= away;
        force += to * s.pull + Ogre::Vector3(0.0f, -s.gravity, 0.0f) + (s.facing * Ogre::Vector3::UNIT_Y).crossProduct(-to) * s.swirl;
        v += force * s.dt;
        if (s.blow > 0.0f) v += (-to + (Ogre::Vector3(chanceOf(i, 7), chanceOf(i, 8), chanceOf(i, 9)) - 0.5f)) * s.blow * (0.4f + chance);
        v *= keep;
        if (shaped && s.hold > 0.0f) {
            const float stiff = s.hold * s.hold * 90.0f * (0.5f + chance);
            v += ((goal - p) * stiff - v * 2.0f * std::sqrt(stiff)) * std::min(s.dt, 0.02f);
        }
        p += v * s.dt;
        place = Ogre::Vector4(p, age);
        speed = Ogre::Vector4(v, life > 0.0f ? life : -lost);
    }
    mFresh = false;
    const KeptGlState kept;
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glBindTexture(GL_TEXTURE_2D, gl::idOf(mPlaces[mNow].get()));
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, kWide, mHigh, GL_RGBA, GL_FLOAT, mCpuPlaces.data());
    glBindTexture(GL_TEXTURE_2D, gl::idOf(mSpeeds[mNow].get()));
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, kWide, mHigh, GL_RGBA, GL_FLOAT, mCpuSpeeds.data());
}

const std::vector<Ogre::Vector3>& GpuParticleNode::follow(int wanted) {
    mFollowed = std::clamp(wanted, 0, std::min(256, mCount));
    return mLeaders;
}

void GpuParticleNode::readLeaders() {
    if (!mFollowed) return;
    if (!mOnCard) {
        mLeaders.clear();
        for (int i = 0; i < mFollowed; ++i) mLeaders.push_back(mCpuPlaces[i].xyz());
        return;
    }
    const KeptGlState kept;
    static constexpr GLsizeiptr kRoom = 256 * 4 * sizeof(float);
    if (!mReader) {
        gl::GenBuffers(1, &mReader);
        gl::BindBuffer(GL_PIXEL_PACK_BUFFER, mReader);
        gl::BufferData(GL_PIXEL_PACK_BUFFER, kRoom, nullptr, GL_STREAM_READ);
    }
    gl::BindBuffer(GL_PIXEL_PACK_BUFFER, mReader);
    if (mReading) {             // la demande de l'image d'avant est prête
        float data[256 * 4];
        gl::GetBufferSubData(GL_PIXEL_PACK_BUFFER, 0, mFollowed * 4 * sizeof(float), data);
        mLeaders.resize(mFollowed);
        for (int i = 0; i < mFollowed; ++i) mLeaders[i] = Ogre::Vector3(&data[i * 4]);
    }
    gl::BindFramebuffer(GL_FRAMEBUFFER, mFramebuffer);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    Meter::instance().readBack(256, 1, GL_RGBA, GL_FLOAT);
    gl::BindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    mReading = true;
    mFollowed = 0;              // redemandé à chaque image par le ruban
}

// ── À chaque image ──

void GpuParticleNode::update() {
    if (!mScene) return;
    const int asked = std::clamp(mSpec.getParam("count")->intVal, 100, kMost);
    const bool fewer = !mOnCard && asked > kMostWithoutGpu;
    const int count = fewer ? kMostWithoutGpu : asked;
    if (fewer) {
        static bool sTold = false;
        if (!std::exchange(sTold, true)) {
            const std::string message = "This graphics card cannot compute particles: BBFx draws " + std::to_string(kMostWithoutGpu) + " at most.";
            std::cerr << "[Particles] " << message << std::endl;
            ToastSystem::instance().toast(message, ToastSeverity::Warning, 8.0f);
        }
    }
    const bool firstReady = prepare(mShapes[0], mSpec.getParam("shape")->stringVal, false, count);
    const bool secondReady = prepare(mShapes[1], mSpec.getParam("second_shape")->stringVal, true, count);
    if (firstReady && secondReady) {        // d'ici là, les grains gardent leurs formes et leur nombre
        resize(count);
        for (auto& shape : mShapes) settle(shape);
    }
    if (!mCount) return;

    const auto v = [this](const char* name) { return valueOf(*this, name); };
    const auto pick = [this](const char* name) {
        const auto* param = mSpec.getParam(name);
        return static_cast<int>(std::max<std::ptrdiff_t>(std::find(param->choices.begin(), param->choices.end(), param->stringVal) - param->choices.begin(), 0));
    };
    const auto* time = RootTimeNode::instance();
    const float dt = time ? time->getOutputs().at("dt")->getValue() : 0.0f;
    const auto place = placeAt(*this, "position");
    const auto degrees = placeAt(*this, "rotation");
    Step step;
    Ogre::TexturePtr shown;         // l'image reliée
    step.dt = std::clamp(dt, 0.0f, 0.05f);
    step.time = time ? std::fmod(time->getTotalTime(), 10000.0f) : 0.0f;
    step.birth = pick("birth");
    step.birthSize = v("birth_size");
    step.life = std::max(v("life"), 0.0f);
    step.speed = v("speed");
    step.origin = linkedPlace(*this, "source").value_or(place);
    step.pullTo = linkedPlace(*this, "pull_to").value_or(place);
    step.flow = v("flow"); step.flowSize = std::max(v("flow_size"), 0.1f);
    step.flowPlace = static_cast<float>(std::fmod(mFlowing.at(time ? time->getTotalTime() : 0.0, v("flow_speed")), 10000.0));
    step.swirl = v("swirl"); step.pull = v("pull"); step.gravity = v("gravity"); step.drag = std::max(v("drag"), 0.0f);
    // Une montée donne en tout une seule poussée, à la hauteur atteinte, quel que soit le nombre d'images qu'elle prend.
    const float blow = v("blow");
    if (blow <= mLastBlow) mPushed = 0.0f;
    const bool rises = blow > mLastBlow + 0.05f * std::min(step.dt * 60.0f, 2.0f);
    step.blow = rises ? (blow - mPushed) * v("blow_force") : 0.0f;
    if (rises) mPushed = blow;
    mLastBlow = blow;
    step.hold = std::clamp(v("hold"), 0.0f, 1.0f);
    step.passage = std::clamp(v("passage"), 0.0f, 1.0f);
    const auto turn = Ogre::Quaternion(Ogre::Degree(degrees.y), Ogre::Vector3::UNIT_Y) * Ogre::Quaternion(Ogre::Degree(degrees.x), Ogre::Vector3::UNIT_X)
        * Ogre::Quaternion(Ogre::Degree(degrees.z), Ogre::Vector3::UNIT_Z);
    step.facing = turn;
    step.place = place;
    if (auto* animator = Animator::instance())
        for (auto* source : animator->getSourceNodes(getInputs().at("current_source")))
            if (const auto* fluid = dynamic_cast<const FluidNode*>(source); fluid && source->isEnabled() && fluid->getCurrent()) {
                step.current = fluid->getCurrent();
                step.carried = Ogre::Vector4(std::max(v("current"), 0.0f), std::max(v("current_size"), 1.0f), fluid->getShape(), 0.0f);
            }
    // L'image reliée : sa plus grande dimension vaut 1, comme celle de toute forme.
    if (const bool one = mShapes[0].live, two = mShapes[1].live; one || two) {
        if (const auto picture = pictureTexture(linkedPicture(*this, "material_source")); picture && picture->getWidth()) {
            const float wide = static_cast<float>(picture->getWidth()), high = static_cast<float>(picture->getHeight()), most = std::max(wide, high);
            step.live = Ogre::Vector4(one || !mShapes[0].places ? 1.0f : 0.0f, two || !mShapes[1].places ? 1.0f : 0.0f, wide / most, high / most);
            step.picture = gl::idOf(picture);
            shown = picture;
        }
    }
    const auto sized = [&](int i) {        // demi-largeur et pied de cette forme, ou de l'autre si elle n'existe pas
        if ((i ? step.live.y : step.live.x) > 0.5f) return Ogre::Vector2(step.live.z, -step.live.w) * 0.5f;
        const auto& shape = mShapes[mShapes[i].places ? i : 1 - i];
        return Ogre::Vector2(shape.wide, shape.foot);
    };
    const auto size = sized(0) + (sized(1) - sized(0)) * step.passage;
    step.foot = size.y;
    step.undone = Ogre::Vector4(std::clamp(v("undo"), 0.0f, 1.0f), static_cast<float>(pick("undo_as")), std::isfinite(v("relief")) ? std::clamp(v("relief"), -8.0f, 8.0f) : 0.0f, std::max(size.x, 1e-3f));
    step.shapeFrom.makeTransform(place, Ogre::Vector3(v("shape_size")), turn);
    if (step.dt > 0.0f || mFresh) mOnCard ? stepOnCard(step) : stepOnProcessor(step);
    if (!mCount) return;        // la carte vient de refuser : reprise à l'image suivante
    readLeaders();

    auto* pass = mMaterial->getTechnique(0)->getPass(0);
    const auto show2 = [&](unsigned short unit, const Ogre::TexturePtr& texture) { pass->getTextureUnitState(unit)->setTexture(texture); };
    show2(0, mPlaces[mNow].get());
    show2(1, mSpeeds[mNow].get());
    if (shown) show2(4, shown);
    const bool still = mShapes[0].colors || mShapes[1].colors, painted = still || shown;
    if (still) {
        show2(2, (mShapes[0].colors ? mShapes[0] : mShapes[1]).colors.get());
        show2(3, (mShapes[1].colors ? mShapes[1] : mShapes[0]).colors.get());
    }
    const int look = pick("look");
    if (pass->getUserObjectBindings().getUserAny("look").has_value() == false
        || Ogre::any_cast<int>(pass->getUserObjectBindings().getUserAny("look")) != look) {
        pass->getUserObjectBindings().setUserAny("look", Ogre::Any(look));
        if (look == 0) pass->setSceneBlending(Ogre::SBF_ONE, Ogre::SBF_ONE);
        else if (look == 1) pass->setSceneBlending(Ogre::SBF_ONE, Ogre::SBF_ONE_MINUS_SOURCE_ALPHA);
        else pass->setSceneBlending(Ogre::SBT_REPLACE);
        pass->setDepthWriteEnabled(look >= 2);
        // Un point net se mesure à l'écran : il n'a pas de taille dans le décor, donc pas d'ombre.
        if (look == 3) pass->getUserObjectBindings().setUserAny(kShadowless, Ogre::Any(true));
        else pass->getUserObjectBindings().eraseUserAny(kShadowless);
    }
    pass->getFragmentProgramParameters()->setNamedConstant("look", Ogre::Vector4(static_cast<float>(look), 0.0f, 0.0f, 0.0f));
    const auto params = pass->getVertexProgramParameters();
    const auto first = mColor->read(), second = mSecond->read();
    const float glow = std::max(v("glow"), 0.0f);
    params->setNamedConstant("points", Ogre::Vector4(step.live.x, step.live.y, std::clamp(v("leave_out"), 0.0f, 1.0f), std::max(v("point_size"), 0.0f)));
    params->setNamedConstant("grain", Ogre::Vector4(std::max(v("grain"), 1e-3f), v("trail"), static_cast<float>(look), v("sound")));
    params->setNamedConstant("tintA", Ogre::Vector4(first.r * glow, first.g * glow, first.b * glow, static_cast<float>(pick("color_by"))));
    params->setNamedConstant("tintB", Ogre::Vector4(second.r * glow, second.g * glow, second.b * glow, std::clamp(v("opacity"), 0.0f, 1.0f)));
    params->setNamedConstant("more", Ogre::Vector4(painted ? step.passage : -1.0f, glow, static_cast<float>(mCount), std::max(step.speed + step.flow + std::abs(step.swirl), 1.0f)));
    show(isUserVisible() && isEnabled());
}

void GpuParticleNode::show(bool shown) { if (mBody) mBody->setVisible(shown); }
void GpuParticleNode::setEnabled(bool en) { AnimationNode::setEnabled(en); show(en && mUserVisible); }
void GpuParticleNode::setUserVisible(bool v) { AnimationNode::setUserVisible(v); show(v && mEnabled); }

void GpuParticleNode::cleanup() {
    if (!mScene) return;
    if (mBody) mBody->detachFromParent();
    mBody.reset();
    if (mMaterial) Ogre::MaterialManager::getSingleton().remove(mMaterial);
    mMaterial.reset();
    for (auto* set : {mPlaces, mSpeeds}) for (int i = 0; i < 2; ++i) set[i].release();
    for (auto& shape : mShapes) { shape.forget(); shape.places.release(); shape.colors.release(); }
    if (mFramebuffer && gl::DeleteFramebuffers) gl::DeleteFramebuffers(1, &mFramebuffer);
    if (mReader && gl::DeleteBuffers) gl::DeleteBuffers(1, &mReader);
    mFramebuffer = mReader = 0;
    mProgram.release();
    if (mNode) mScene->destroySceneNode(mNode);
    mNode = nullptr;
    mScene = nullptr;
}

} // namespace bbfx
