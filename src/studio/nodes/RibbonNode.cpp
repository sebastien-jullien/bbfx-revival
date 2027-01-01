#include "RibbonNode.h"
#include "../../core/Meter.h"
#include "GpuParticleNode.h"
#include "Placed.h"
#include "../../core/PrimitiveNodes.h"

#include <OgreHardwareBufferManager.h>
#include <OgreMaterialManager.h>
#include <OgrePass.h>
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>
#include <OgreTechnique.h>

#include <algorithm>
#include <cmath>

namespace bbfx {

static constexpr int kFloats = 8;       // place et bord ; direction et âge

RibbonNode::RibbonNode(const std::string& name, Ogre::SceneManager* scene) : AnimationNode(name), mScene(scene) {
    NodeSettings(*this, mSpec)
        .choice("path", "Path", "drift", {"drift", "knot", "spiral", "orbit", "wave"}, "Followed when nothing is linked to Follow")
        .link("follow", "Link an object, or particles: the ribbons follow them")
        .count("count", "Ribbons", 12, 1, kMostRibbons)
        .place("position", Ogre::Vector3::ZERO)
        .place("rotation", Ogre::Vector3::ZERO)
        .number("size", "Size", 60.0f, 0.1f, 500.0f, "Of the path")
        .number("spread", "Spread", 0.35f, 0.0f, 2.0f, "Room between the ribbons")
        .number("speed", "Speed", 0.25f, -4.0f, 4.0f, "Along the path: turns per beat")
        .number("length", "Length", 2.0f, 0.05f, 16.0f, "Beats from head to tail")
        .number("width", "Width", 0.8f, 0.01f, 200.0f)
        .number("taper", "Taper", 1.0f, 0.0f, 1.0f, "1: the tail ends in a point")
        .color("color", "Color", Ogre::ColourValue(0.2f, 0.8f, 1.0f), "At the head")
        .color("second", "Second color", Ogre::ColourValue(1.0f, 0.2f, 0.7f), "At the tail")
        .number("glow", "Glow", 1.5f, 0.0f, 10.0f)
        .number("opacity", "Opacity", 0.8f, 0.0f, 1.0f)
        .number("pulse", "Pulse", 0.0f, 0.0f, 1.0f, "Grains of light run along the ribbons")
        .number("sound", "Sound", 0.0f, 0.0f, 5.0f, "The ribbons widen with their own note");
    setParamSpec(&mSpec);
    addOutput(new AnimationPort("entity"));
    mColor = std::make_unique<ColorSetting>(*this, mSpec, "color");
    mSecond = std::make_unique<ColorSetting>(*this, mSpec, "second");
    if (!mScene) return;
    static int sCount = 0;
    const auto id = std::to_string(++sCount);
    mMaterial = Ogre::MaterialManager::getSingleton().getByName("BBFx/Ribbon", Ogre::RGN_AUTODETECT)->clone("Ribbon_" + id, Ogre::RGN_DEFAULT);
    mMaterial->load();
    mNode = mScene->getRootSceneNode()->createChildSceneNode();
    Meter::own(*mNode, *this);
    mBody = std::make_unique<Drawable>("Ribbons_" + id);
    mBody->setMaterial(mMaterial);
    mNode->attachObject(mBody.get());
}

RibbonNode::~RibbonNode() { cleanup(); }

void RibbonNode::resize(int ribbons) {
    if (ribbons == mRibbons) return;
    mRibbons = ribbons;
    mTrails.clear();
    const std::size_t vertices = static_cast<std::size_t>(ribbons) * kPoints * 2;
    mData.assign(vertices * kFloats, 0.0f);
    auto& buffers = Ogre::HardwareBufferManager::getSingleton();
    mBuffer = buffers.createVertexBuffer(kFloats * sizeof(float), vertices, Ogre::HBU_CPU_TO_GPU);
    mBody->clearParts();
    auto& part = mBody->addPart();
    part.vertices = std::make_unique<Ogre::VertexData>();
    part.vertices->vertexCount = static_cast<Ogre::uint32>(vertices);
    part.vertices->vertexDeclaration->addElement(0, 0, Ogre::VET_FLOAT4, Ogre::VES_POSITION);
    part.vertices->vertexDeclaration->addElement(0, 16, Ogre::VET_FLOAT4, Ogre::VES_TEXTURE_COORDINATES, 0);
    part.vertices->vertexBufferBinding->setBinding(0, mBuffer);
    part.indexes = std::make_unique<Ogre::IndexData>();
    part.indexes->indexCount = static_cast<std::size_t>(ribbons) * (kPoints - 1) * 6;
    std::vector<std::uint32_t> indexes;
    for (int r = 0; r < ribbons; ++r)
        for (int k = 0; k + 1 < kPoints; ++k) {
            const auto a = static_cast<std::uint32_t>((r * kPoints + k) * 2);
            indexes.insert(indexes.end(), {a, a + 1, a + 2, a + 2, a + 1, a + 3});
        }
    part.indexes->indexBuffer = buffers.createIndexBuffer(Ogre::HardwareIndexBuffer::IT_32BIT, indexes.size(), Ogre::HBU_GPU_ONLY);
    part.indexes->indexBuffer->writeData(0, part.indexes->indexBuffer->getSizeInBytes(), indexes.data(), true);
    part.operation.vertexData = part.vertices.get();
    part.operation.indexData = part.indexes.get();
    part.operation.operationType = Ogre::RenderOperation::OT_TRIANGLE_LIST;
}

/// Point d'une courbe d'une taille de 1. `t` : tours ; `r` : place du ruban, de 0 à 1.
static Ogre::Vector3 onPath(const std::string& path, float t, float r, float spread) {
    const float a = t * Ogre::Math::TWO_PI, own = r * Ogre::Math::TWO_PI;
    const auto wave = [](float x) { return std::sin(x); };
    if (path == "knot") {
        const float q = a * 3.0f + own * spread, wide = 0.32f + 0.12f * std::cos(q);
        return {wide * std::cos(a * 2.0f), 0.14f * std::sin(q), wide * std::sin(a * 2.0f)};
    }
    if (path == "spiral") {
        const float height = t * 0.5f - std::floor(t * 0.5f + r) + r - 0.5f, turn = a + own;
        const float wide = 0.12f + spread * 0.5f * (0.5f + 0.5f * wave(height * 6.0f));
        return {std::cos(turn) * wide, height, std::sin(turn) * wide};
    }
    if (path == "orbit") {
        const auto tilt = Ogre::Quaternion(Ogre::Radian(own), Ogre::Vector3::UNIT_Y) * Ogre::Quaternion(Ogre::Radian(spread * 2.0f + own * 0.37f), Ogre::Vector3::UNIT_X);
        return tilt * Ogre::Vector3(std::cos(a + own * 3.0f), 0.0f, std::sin(a + own * 3.0f)) * 0.5f;
    }
    if (path == "wave") {
        const float x = t * 0.5f + r * 0.13f, along = x - std::floor(x) - 0.5f;
        return {along, 0.12f * wave(along * 9.0f + a * 0.5f + own * spread), (r - 0.5f) * spread};
    }
    // Dérive : des ondes lentes qui ne se répètent pas.
    const float s = own * spread;
    return Ogre::Vector3(wave(a * 0.73f + s * 1.3f) + 0.5f * wave(a * 1.31f + s * 2.1f + 1.0f), wave(a * 0.61f + s * 1.7f + 2.0f) + 0.5f * wave(a * 1.17f + s + 4.0f),
                         wave(a * 0.83f + s * 1.1f + 5.0f) + 0.5f * wave(a * 1.09f + s * 1.9f + 3.0f)) * 0.33f;
}

void RibbonNode::update() {
    if (!mScene) return;
    resize(std::clamp(mSpec.getParam("count")->intVal, 1, kMostRibbons));
    const auto v = [this](const char* name) { return valueOf(*this, name); };
    const auto degrees = placeAt(*this, "rotation");
    const auto origin = placeAt(*this, "position");
    const auto turn = Ogre::Quaternion(Ogre::Degree(degrees.y), Ogre::Vector3::UNIT_Y) * Ogre::Quaternion(Ogre::Degree(degrees.x), Ogre::Vector3::UNIT_X)
        * Ogre::Quaternion(Ogre::Degree(degrees.z), Ogre::Vector3::UNIT_Z);
    const float size = v("size"), spread = v("spread"), length = std::max(v("length"), 0.05f);

    const auto* time = RootTimeNode::instance();
    const double beat = time ? time->getExactBeat() : 0.0;
    const float dt = time ? time->getOutputs().at("dt")->getValue() : 0.0f;
    const double beatsPerSecond = time ? time->getBPM() / 60.0 : 2.0;

    // Qui suivre ?
    std::vector<Ogre::Vector3> heads;
    bool awaited = false;           // des grains reliés, dont les places ne sont pas encore relevées
    if (auto* animator = Animator::instance())
        for (auto* source : animator->getSourceNodes(getInputs().at("follow"))) {
            if (auto* particles = dynamic_cast<GpuParticleNode*>(source)) {
                heads = particles->follow(mRibbons);
                awaited = heads.empty();
            } else if (source)
                if (const auto place = placeOf(*source)) {
                    const auto* object = dynamic_cast<const SceneObjectNode*>(source);
                    const auto facing = object && object->getSceneNode() ? object->getSceneNode()->_getDerivedOrientation() : Ogre::Quaternion::IDENTITY;
                    // Plusieurs rubans : en couronne autour de l'objet, et tournant avec lui.
                    for (int r = 0; r < mRibbons; ++r) {
                        const float a = Ogre::Math::TWO_PI * r / mRibbons, wide = mRibbons > 1 ? spread * size * 0.25f : 0.0f;
                        heads.push_back(*place + facing * Ogre::Vector3(std::cos(a) * wide, std::sin(a) * wide, 0.0f));
                    }
                }
            if (!heads.empty()) break;
        }
    const bool following = !heads.empty();
    if (!following && awaited) {    // sans cela, il montrerait une image de son propre tracé
        mTrails.clear();
        show(false);
        return;
    }
    if (following) {
        mTrails.resize(mRibbons);
        mClock += dt;
        const double keep = length / std::max(beatsPerSecond, 0.1);
        for (int r = 0; r < mRibbons; ++r) {
            auto& trail = mTrails[r];
            const auto& at = heads[r % heads.size()];
            // Un grain mort renaît ailleurs : son ruban recommence là-bas.
            if (!trail.empty() && (trail.front().at - at).length() > std::max(20.0f, size) * (dt * 30.0f + 0.5f)) trail.clear();
            if (dt > 0.0f || trail.empty()) trail.push_front({at, mClock});
            while (trail.size() > 2 && trail.back().when < mClock - keep) trail.pop_back();
        }
    } else {
        mTrails.clear();
    }

    const auto& path = mSpec.getParam("path")->stringVal;
    const float speed = v("speed");
    const double base = std::fmod(mPace.at(beat, speed), 4000.0);
    Ogre::Vector3 low(1e9f), high(-1e9f);
    std::vector<Ogre::Vector3> line(kPoints);
    for (int r = 0; r < mRibbons; ++r) {
        const float place = mRibbons > 1 ? static_cast<float>(r) / mRibbons : 0.0f;
        std::deque<Point>::const_iterator older;
        if (following) older = mTrails[r].cbegin();
        for (int k = 0; k < kPoints; ++k) {
            const float back = static_cast<float>(k) / (kPoints - 1);
            if (following) {
                const auto& trail = mTrails[r];
                const double when = mClock - back * length / std::max(beatsPerSecond, 0.1);
                while (older != trail.end() && older->when > when) ++older;     // les temps demandés ne font que reculer
                if (older == trail.end()) line[k] = trail.back().at;
                else if (older == trail.begin()) line[k] = trail.front().at;
                else {
                    const auto& newer = *std::prev(older);
                    const auto part = static_cast<float>((when - older->when) / std::max(newer.when - older->when, 1e-9));
                    line[k] = older->at + (newer.at - older->at) * part;
                }
            } else {
                line[k] = origin + turn * (onPath(path, static_cast<float>(base - back * length * speed), place, spread) * size);
            }
            low.makeFloor(line[k]);
            high.makeCeil(line[k]);
        }
        for (int k = 0; k < kPoints; ++k) {
            const auto along = line[std::max(k - 1, 0)] - line[std::min(k + 1, kPoints - 1)];
            for (int side = 0; side < 2; ++side) {
                float* out = &mData[((static_cast<std::size_t>(r) * kPoints + k) * 2 + side) * kFloats];
                // Un saut (fin d'une spirale, bord d'une vague) coupe le ruban au lieu de barrer l'image.
                const bool cut = !following && along.length() > size * 0.45f;
                out[0] = line[k].x; out[1] = line[k].y; out[2] = line[k].z;
                out[3] = cut ? 0.0f : side ? 1.0f : -1.0f;
                out[4] = along.x; out[5] = along.y; out[6] = along.z;
                out[7] = static_cast<float>(r) + static_cast<float>(k) / (kPoints - 1) * 0.999f;
            }
        }
    }
    mBuffer->writeData(0, mBuffer->getSizeInBytes(), mData.data(), true);
    const float room = v("width") * 6.0f;
    mBody->setBounds(Ogre::AxisAlignedBox(low - Ogre::Vector3(room), high + Ogre::Vector3(room)));

    const auto* pass = mMaterial->getTechnique(0)->getPass(0);
    const auto first = mColor->read(), second = mSecond->read();
    const float glow = std::max(v("glow"), 0.0f);
    const auto shape = pass->getVertexProgramParameters(), paint = pass->getFragmentProgramParameters();
    shape->setNamedConstant("ribbon", Ogre::Vector4(v("width"), std::clamp(v("taper"), 0.0f, 1.0f), v("sound"), static_cast<float>(mRibbons)));
    paint->setNamedConstant("head", Ogre::Vector4(first.r * glow, first.g * glow, first.b * glow, std::clamp(v("opacity"), 0.0f, 1.0f)));
    paint->setNamedConstant("tail", Ogre::Vector4(second.r * glow, second.g * glow, second.b * glow, std::clamp(v("pulse"), 0.0f, 1.0f)));
    show(isUserVisible() && isEnabled());
}

void RibbonNode::show(bool shown) { if (mBody) mBody->setVisible(shown); }
void RibbonNode::setEnabled(bool en) { AnimationNode::setEnabled(en); show(en && mUserVisible); }
void RibbonNode::setUserVisible(bool v) { AnimationNode::setUserVisible(v); show(v && mEnabled); }

void RibbonNode::cleanup() {
    if (!mScene) return;
    if (mBody) mBody->detachFromParent();
    mBody.reset();
    mBuffer.reset();
    if (mMaterial) Ogre::MaterialManager::getSingleton().remove(mMaterial);
    mMaterial.reset();
    if (mNode) mScene->destroySceneNode(mNode);
    mNode = nullptr;
    mScene = nullptr;
}

} // namespace bbfx
