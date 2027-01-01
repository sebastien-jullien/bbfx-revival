#include "SwarmNode.h"
#include "../../core/Language.h"
#include "../../core/LeftRunning.h"
#include "../../core/Meter.h"
#include "../../core/Preload.h"
#include "../render/Fonts.h"
#include "../../fx/Picture.h"
#include "../../core/PrimitiveNodes.h"
#include "../../fx/MeshTexCoords.h"

#include <OgreHardwareBufferManager.h>
#include <OgreMeshManager.h>
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>
#include <OgreSubMesh.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <random>
#include <utility>

namespace bbfx {

/// Au-delà, le nombre de copies baisse : aucune carte ne tient la cadence.
static constexpr std::size_t kMostTriangles = 12'000'000;

const std::vector<std::string>& SwarmNode::layouts() {
    static const std::vector<std::string> all = {"grid", "wall", "sphere", "helix", "tunnel", "ring", "cloud", "model", "text", "picture"};
    return all;
}

SwarmNode::SwarmNode(const std::string& name, Ogre::SceneManager* scene) : AnimationNode(name), mScene(scene) {
    NodeSettings(*this, mSpec)
        .text("mesh", "Model", "cube.mesh", "What is copied", ParamType::MESH)
        .count("count", "Copies", 1024, 1, kMostCopies)
        .count("columns", "Per row", 0, 0, 1000, "Copies in one row, or around one turn. 0: chosen for you")
        .choice("layout", "Layout", "grid", layouts())
        .choice("second_layout", "Second layout", "sphere", layouts(), "Where the copies go when Passage rises")
        .number("passage", "Passage", 0.0f, 0.0f, 1.0f, "0: first layout. 1: second layout")
        .number("size", "Size", 80.0f, 1.0f, 500.0f, "Width of the whole swarm")
        .number("length", "Length", 80.0f, 0.0f, 1000.0f, "Height of the helix and the ring, depth of the tunnel")
        .number("turns", "Turns", 4.0f, 0.5f, 40.0f, "Turns of the helix")
        .text("surface", "Shape model", "knot.mesh", "For the model layout: the copies stand on its surface", ParamType::MESH)
        .text("words", "Text", "BBFX", "For the text layout")
        .text("font", "Font", "Anton-Regular.ttf", "A font of the pack, or the path of a .ttf or .otf file")
        .text("shape_picture", "Shape picture", "", "For the picture layout: the copies stand on its light parts", ParamType::TEXTURE)
        .place("position", Ogre::Vector3::ZERO)
        .place("rotation", Ogre::Vector3::ZERO)
        .number("scale", "Scale", 1.0f, 0.0f, 10.0f)
        .number("copy_size", "Copy size", 2.0f, 0.01f, 60.0f)
        .number("copy_height", "Copy height", 0.0f, 0.0f, 400.0f, "Its height at rest. 0: the proportions of the model")
        .number("variety", "Variety", 0.0f, 0.0f, 1.0f, "How different the copies are in size")
        .place("copy_turn", Ogre::Vector3::ZERO, "Turn of every copy, in degrees")
        .number("spin", "Spin", 0.0f, -4.0f, 4.0f, "Turns per beat, every copy on itself")
        .number("angle", "Angle", 0.0f, -100.0f, 100.0f, "Turns of every copy, added to Spin. A whole number: every copy is straight")
        .choice("spin_around", "Spin around", "height", {"height", "front"}, "The axis of its own height, or the one that comes out of its front")
        .number("spin_offset", "Spin offset", 0.0f, 0.0f, 4.0f, "Turns between the first copy and the last")
        .number("spin_sound", "Spin with the sound", 0.0f, 0.0f, 2.0f)
        .choice("order", "Order", "columns", {"columns", "rows", "centre", "one by one", "random"}, "Which copy hears the low notes, which the high ones; and who moves first")
        .choice("moves", "Moves", "height", {"height", "lift", "size"}, "What the sound, the wave and the noise change")
        .number("sound", "Sound", 0.0f, 0.0f, 40.0f, "Every copy follows its own note. No link needed: BBFx listens to the track, or to the microphone")
        .number("wave", "Wave", 0.0f, 0.0f, 40.0f)
        .number("wave_repeats", "Waves", 2.0f, 0.0f, 20.0f, "How many cross the swarm")
        .number("wave_speed", "Wave speed", 0.5f, -4.0f, 4.0f, "Waves per beat")
        .number("noise", "Noise", 0.0f, 0.0f, 40.0f)
        .number("noise_size", "Noise size", 20.0f, 1.0f, 200.0f)
        .number("noise_speed", "Noise speed", 0.5f, 0.0f, 4.0f)
        .number("appeared", "Appeared", 1.0f, 0.0f, 1.0f, "From 0 to 1, the copies come in one after the other")
        .number("burst", "Burst", 0.0f, 0.0f, 300.0f, "Throws the copies away from the centre")
        .text("material", "Material", "Matter/Brushed Steel", "A physical material, or any other for its picture", ParamType::MATERIAL)
        .link("material_source", "Link a video, a texture or a mix: it covers the copies")
        .choice("picture_place", "Picture on", "every copy", {"every copy", "the swarm"}, "The swarm: one piece of the picture on each copy")
        .number("screen", "Screen light", 1.5f, 0.0f, 10.0f, "0: the picture is painted on. Above: the copies shine like screens")
        .color("color", "Color", Ogre::ColourValue::White)
        .color("second", "Second color", Ogre::ColourValue::White)
        .choice("gradient", "Gradient by", "order", {"order", "movement"})
        .number("glow", "Glow", 1.0f, 0.0f, 10.0f, "Light of the copies. 1: what the material says. Above 1, every material shines")
        .number("glow_moves", "Light with movement", 0.0f, 0.0f, 10.0f, "The copies shine where they move")
        .choice("glow_place", "That light on", "whole copies", {"whole copies", "their tips"}, "Their tips: a column shines from its foot to its top")
        .toggle("shadow", "Shadow", true);
    ParamDef drawn;
    drawn.name = "drawn"; drawn.label = "Copies drawn"; drawn.type = ParamType::INT; drawn.readOnly = true;
    drawn.tooltip = "Fewer than asked when the model is heavy";
    mSpec.addParam(drawn);
    setParamSpec(&mSpec);
    addOutput(new AnimationPort("entity"));
    mColor = std::make_unique<ColorSetting>(*this, mSpec, "color");
    mSecond = std::make_unique<ColorSetting>(*this, mSpec, "second");
    if (!mScene) return;
    static int sCount = 0;
    mNode = mScene->getRootSceneNode()->createChildSceneNode();
    Meter::own(*mNode, *this);
    mMatter = std::make_unique<OwnMatter>("BBFx/SwarmMatter");
    mBody = std::make_unique<Drawable>("Swarm_" + std::to_string(++sCount));
    mBody->setMaterial(mMatter->get());
    mNode->attachObject(mBody.get());
    mDepth = std::make_unique<OwnMatter>("BBFx/SwarmDepth");
    mFront = std::make_unique<Drawable>("SwarmFront_" + std::to_string(sCount));
    mFront->setMaterial(mDepth->get());
    mFront->setCastShadows(false);
    mFront->setRenderQueueGroupAndPriority(mBody->getRenderQueueGroup(), OGRE_RENDERABLE_DEFAULT_PRIORITY - 1);
    mNode->attachObject(mFront.get());
}

SwarmNode::~SwarmNode() {
    leaveRunning(mComing);
    cleanup();
}

// ── Répartitions ──

std::string SwarmNode::wanted(const std::string& layout, int count) const {
    const auto text = [this](const char* name) { return mSpec.getParam(name)->stringVal; };
    std::string key = layout + '|' + std::to_string(count) + '|' + std::to_string(mSpec.getParam("columns")->intVal);
    if (layout == "helix" || layout == "tunnel" || layout == "ring") key += '|' + std::to_string(valueOf(*this, "length") / std::max(valueOf(*this, "size"), 1e-3f));
    if (layout == "helix") key += '|' + std::to_string(valueOf(*this, "turns"));
    if (layout == "model") key += '|' + text("surface");
    if (layout == "text") key += '|' + text("words") + '|' + text("font");
    if (layout == "picture") key += '|' + text("shape_picture");
    return key;
}

static ShapePoints arranged(const std::string& layout, int count, int columns, float length, float turns);

/// Points d'une taille de 1. `up` : le haut de la copie.
ShapeRecipe SwarmNode::arrange(const std::string& layout, int count, int columns) const {
    if (layout == "model") return shapeOfMesh(mSpec.getParam("surface")->stringVal, count);
    if (layout == "text") return shapeOfText(mSpec.getParam("font")->stringVal, mSpec.getParam("words")->stringVal, count);
    if (layout == "picture") return shapeOfPicture(mSpec.getParam("shape_picture")->stringVal, count);
    return [layout, count, columns, length = valueOf(*this, "length") / std::max(valueOf(*this, "size"), 1e-3f), turns = valueOf(*this, "turns")] {
        return arranged(layout, count, columns, length, turns);
    };
}

static ShapePoints arranged(const std::string& layout, int count, int columns, float length, float turns) {
    ShapePoints points(static_cast<std::size_t>(count));
    const int rows = (count + columns - 1) / columns;
    std::mt19937 chance(7);
    std::uniform_real_distribution<float> any(0.0f, 1.0f);
    const auto part = [](int i, int n) { return n > 1 ? static_cast<float>(i) / (n - 1) : 0.5f; };
    for (int i = 0; i < count; ++i) {
        auto& p = points[i];
        const int c = i % columns, r = i / columns;
        const float x = part(c, columns), y = part(r, rows);
        p.cell = {x, y};
        const float wide = static_cast<float>(std::max(rows - 1, 1)) / std::max(columns - 1, 1);      // cases carrées
        if (layout == "grid") {
            p.at = {x - 0.5f, 0.0f, (y - 0.5f) * wide};
        } else if (layout == "wall") {
            p.at = {x - 0.5f, (0.5f - y) * wide, 0.0f};
            p.up = Ogre::Vector3::UNIT_Z;
        } else if (layout == "sphere") {
            const float height = 1.0f - 2.0f * (i + 0.5f) / count, a = i * 2.39996323f, flat = std::sqrt(1.0f - height * height);
            p.up = {std::cos(a) * flat, height, std::sin(a) * flat};
            p.at = p.up * 0.5f;
            p.cell = {std::fmod(a / Ogre::Math::TWO_PI, 1.0f), std::acos(height) / Ogre::Math::PI};
        } else if (layout == "helix") {
            const float t = part(i, count), a = t * turns * Ogre::Math::TWO_PI;
            p.up = {std::cos(a), 0.0f, std::sin(a)};
            p.at = p.up * 0.5f + Ogre::Vector3(0.0f, (t - 0.5f) * length, 0.0f);
            p.cell = {std::fmod(t * turns, 1.0f), 1.0f - t};
        } else if (layout == "tunnel" || layout == "ring") {
            // Une rangée sur deux est décalée d'une demi-copie.
            const float a = (c + 0.5f * (r % 2)) / columns * Ogre::Math::TWO_PI;
            const Ogre::Vector3 out(std::cos(a), layout == "tunnel" ? std::sin(a) : 0.0f, layout == "tunnel" ? 0.0f : std::sin(a));
            const float along = rows > 1 ? (y - 0.5f) * length : 0.0f;
            p.at = out * 0.5f + (layout == "tunnel" ? Ogre::Vector3(0.0f, 0.0f, -along) : Ogre::Vector3(0.0f, along, 0.0f));
            p.up = layout == "tunnel" ? -out : out;     // dans le tunnel, les copies pointent vers l'axe
            p.cell = {static_cast<float>(c) / columns, y};
        } else {
            do { p.at = {any(chance) - 0.5f, any(chance) - 0.5f, any(chance) - 0.5f}; } while (p.at.squaredLength() > 0.25f);
            p.up = Ogre::Vector3(any(chance) - 0.5f, any(chance) - 0.5f, any(chance) - 0.5f).normalisedCopy();
            p.cell = {p.at.x + 0.5f, 0.5f - p.at.y};
        }
    }
    return points;
}

/// Une forme introuvable se dit au même endroit qu'une forme vide : en la calculant.
static ShapeRecipe failing(const std::string& problem) {
    return [problem]() -> ShapePoints { throw std::runtime_error(problem); };
}

/// Demande la répartition voulue à un autre fil et la montre quand elle est faite ; celle d'avant reste d'ici là.
void SwarmNode::place(int count) {
    const auto &first = mSpec.getParam("layout")->stringVal, &second = mSpec.getParam("second_layout")->stringVal;
    const std::string key = wanted(first, count) + '#' + wanted(second, count);
    auto& preload = Preload::instance();
    const bool atOnce = preload.isAtOnce();
    for (;;) {
        if (mPlacing.empty()) {
            if (key == mPlaced) break;
            mPlacing = key;
            const int asked = mSpec.getParam("columns")->intVal;
            int columns = asked > 0 ? std::min(asked, count) : std::max(1, static_cast<int>(std::ceil(std::sqrt(static_cast<float>(count)))));
            if (asked <= 0 && (first == "tunnel" || first == "ring")) columns = std::max(1, std::min(count, static_cast<int>(std::sqrt(count * 3.0f))));
            const auto recipe = [&](const std::string& layout) {
                try { return arrange(layout, count, columns); } catch (const std::exception& e) { return failing(e.what()); }
            };
            const auto from = recipe(first), to = second == first ? ShapeRecipe{} : recipe(second), grid = arrange("grid", count, columns);
            mComing = std::async(atOnce ? std::launch::deferred : std::launch::async, [from, to, grid, count, columns] { return placed(from, to, grid, count, columns); });
        }
        if (!atOnce && mComing.wait_for(std::chrono::seconds(0)) == std::future_status::timeout) {
            preload.noteWaiting();
            break;
        }
        const auto made = mComing.get();
        mPlaced = std::exchange(mPlacing, {});
        mPlaceError = made.error;
        mColumns = made.columns;
        mRows = made.rows;
        mFarthest = made.farthest;
        mPlacedCount = static_cast<int>(made.copies.size());
        mCopies = Ogre::HardwareBufferManager::getSingleton().createVertexBuffer(sizeof(Copy), made.copies.size(), Ogre::HBU_GPU_ONLY);
        mCopies->writeData(0, mCopies->getSizeInBytes(), made.copies.data(), true);
        mCopies->setIsInstanceData(true);
        mCopies->setInstanceDataStepRate(1);
        mDrawn = 0;
    }
    const int drawn = std::min(count, mPlacedCount);
    if (drawn != mDrawn) dress(drawn);
}

SwarmNode::Placed SwarmNode::placed(const ShapeRecipe& first, const ShapeRecipe& second, const ShapeRecipe& grid, int count, int columns) {
    Placed out;
    out.columns = columns;
    out.rows = (count + columns - 1) / columns;
    ShapePoints from, to;
    try {
        from = first();
        to = second ? second() : from;
    } catch (const std::exception& e) {
        // Une forme introuvable : les copies restent en grille, et le nœud dit pourquoi.
        out.error = e.what();
        if (from.empty()) from = grid();
        to = from;
    }
    out.copies.resize(static_cast<std::size_t>(count));
    std::mt19937 chance(11);
    std::uniform_real_distribution<float> any(0.0f, 1.0f);
    float farthest = 1e-6f;
    for (const auto& p : from) farthest = std::max(farthest, p.at.length());
    const auto put = [](float (&part)[4], const Ogre::Vector3& at, float w) { part[0] = at.x; part[1] = at.y; part[2] = at.z; part[3] = w; };
    const auto turn = [](float (&part)[4], const Ogre::Vector3& up) {
        const auto q = Ogre::Vector3::UNIT_Y.getRotationTo(up, Ogre::Vector3::UNIT_X);
        part[0] = q.x; part[1] = q.y; part[2] = q.z; part[3] = q.w;
    };
    for (int i = 0; i < count; ++i) {
        auto& copy = out.copies[i];
        const float rank = count > 1 ? static_cast<float>(i) / (count - 1) : 0.0f;
        put(copy.placeA, from[i].at, rank);
        turn(copy.turnA, from[i].up);
        put(copy.placeB, to[i].at, rank);
        turn(copy.turnB, to[i].up);
        put(copy.cell, {from[i].cell.x, from[i].cell.y, from[i].at.length() / farthest}, any(chance));
    }
    for (const auto* shape : {&from, &to})
        for (const auto& p : *shape) out.farthest = std::max(out.farthest, p.at.length());
    return out;
}

/// Donne au maillage sa répartition.
void SwarmNode::dress(int count) {
    mDrawn = count;
    mBody->clearParts();
    mFront->clearParts();
    for (std::size_t s = 0; s < mMesh->getNumSubMeshes(); ++s) {
        const auto* source = mMesh->getSubMesh(s);
        const auto* vertices = source->useSharedVertices ? mMesh->sharedVertexData : source->vertexData;
        auto& part = mBody->addPart();
        part.vertices.reset(vertices->clone(false));
        auto* declaration = part.vertices->vertexDeclaration;
        const auto slot = part.vertices->vertexBufferBinding->getNextIndex();
        part.vertices->vertexBufferBinding->setBinding(slot, mCopies);
        // Les places 1 à 5 sont aux copies : un maillage à plusieurs jeux de coordonnées ne garde que le premier.
        for (unsigned short i = 1; i < 8; ++i) declaration->removeElement(Ogre::VES_TEXTURE_COORDINATES, i);
        for (unsigned short i = 0; i < 5; ++i) declaration->addElement(slot, i * 16u, Ogre::VET_FLOAT4, Ogre::VES_TEXTURE_COORDINATES, i + 1);
        part.operation.vertexData = part.vertices.get();
        part.operation.operationType = source->operationType;
        part.operation.useIndexes = source->indexData && source->indexData->indexCount > 0;
        part.operation.indexData = part.operation.useIndexes ? source->indexData : nullptr;
        part.operation.numberOfInstances = static_cast<std::uint32_t>(count);
        mFront->addPart().operation = part.operation;
    }
    mSpec.getParam("drawn")->intVal = count;
}

void SwarmNode::takeMesh(const std::string& name) {
    if (name == mMeshName) return;
    mMeshName = name;
    mDrawn = 0;         // les copies changent de corps
    mSurfaces.clear();
    auto& meshes = Ogre::MeshManager::getSingleton();
    try {
        mMesh = meshes.load(name, Ogre::RGN_AUTODETECT);
        mMeshError.clear();
    } catch (const std::exception&) {
        mMeshError = trWith("cannot open the model \"{}\"", name);
        if (!mMesh) mMesh = meshes.load("cube.mesh", Ogre::RGN_AUTODETECT);
    }
    ensureTexCoords(*mMesh);
    const auto& box = mMesh->getBounds();
    const auto size = box.getSize();
    mCentre = box.getCenter();
    mUnit = 1.0f / std::max({size.x, size.y, size.z, 1e-6f});
    mHalfHeight = size.y * 0.5f * mUnit;
    mTriangles = 0;
    for (std::size_t s = 0; s < mMesh->getNumSubMeshes(); ++s) {
        const auto* part = mMesh->getSubMesh(s);
        const auto* vertices = part->useSharedVertices ? mMesh->sharedVertexData : part->vertexData;
        mTriangles += (part->indexData && part->indexData->indexCount ? part->indexData->indexCount : vertices->vertexCount) / 3;
    }
}

// ── À chaque image ──

static Ogre::Quaternion turned(const Ogre::Vector3& degrees) {
    return Ogre::Quaternion(Ogre::Degree(degrees.y), Ogre::Vector3::UNIT_Y) * Ogre::Quaternion(Ogre::Degree(degrees.x), Ogre::Vector3::UNIT_X)
        * Ogre::Quaternion(Ogre::Degree(degrees.z), Ogre::Vector3::UNIT_Z);
}

void SwarmNode::update() {
    if (!mScene) return;
    takeMesh(mSpec.getParam("mesh")->stringVal);
    const int asked = std::clamp(mSpec.getParam("count")->intVal, 1, kMostCopies);
    place(static_cast<int>(std::min<std::size_t>(asked, std::max<std::size_t>(kMostTriangles / std::max<std::size_t>(mTriangles, 1), 1))));
    setErrorText(mMeshError.empty() || mPlaceError.empty() ? mMeshError + mPlaceError : mMeshError + ' ' + mPlaceError);

    const auto v = [this](const char* name) { return valueOf(*this, name); };
    const auto pick = [this](const char* name) {
        const auto* param = mSpec.getParam(name);
        return static_cast<float>(std::max<std::ptrdiff_t>(std::find(param->choices.begin(), param->choices.end(), param->stringVal) - param->choices.begin(), 0));
    };
    const float size = std::max(v("size"), 1e-3f), scale = std::max(v("scale"), 0.0f);
    mNode->setPosition(placeAt(*this, "position"));
    mNode->setOrientation(turned(placeAt(*this, "rotation")));
    mNode->setScale(Ogre::Vector3(std::max(scale * size, 1e-4f)));        // la répartition mesure 1 : le nœud la met à sa taille

    const auto* time = RootTimeNode::instance();
    const double beat = time ? time->getExactBeat() : 0.0;
    const float seconds = time ? time->getTotalTime() : 0.0f;
    // Une vitesse qui change ne fait pas sauter les copies ; ramenée à 0, chacune finit son tour et se pose droite.
    if (beat < mSpunAt || beat > mSpunAt + 4.0) mRest = 0.0;
    const double spin = v("spin"), spun = mSpin.at(beat, spin, true), past = std::clamp(beat - std::exchange(mSpunAt, beat), 0.0, 1.0);
    const double most = 0.5 * past * (spin == 0.0 ? 1.0 : std::abs(spin));
    double left = (spin == 0.0 ? -spun : 0.0) - mRest;
    left -= std::round(left);
    mRest += std::clamp(left, -most, most);
    const double turns = spun + mRest + v("angle");
    const auto q = turned(placeAt(*this, "copy_turn"));
    const float width = v("copy_size") / size;
    // La hauteur demandée est celle de la copie, pas celle de son plus grand côté.
    const float height = v("copy_height") > 0.0f ? v("copy_height") / size / std::max(mHalfHeight * 2.0f, 1e-3f) : width;
    const auto shape = [this](const char* name, const Ogre::Vector4& value) { mMatter->shape(name, value); mDepth->shape(name, value); };
    shape("body", Ogre::Vector4(mCentre.x, mCentre.y, mCentre.z, mUnit));
    shape("copySize", Ogre::Vector4(width, height, mSpec.getParam("moves")->stringVal == "height" ? mHalfHeight : 0.0f, v("variety")));
    shape("copyTurn", Ogre::Vector4(q.x, q.y, q.z, q.w));
    shape("stage", Ogre::Vector4(std::clamp(v("passage"), 0.0f, 1.0f), v("appeared"), v("burst") / size, pick("order")));
    shape("sway", Ogre::Vector4(v("sound"), v("wave"), v("noise"), pick("moves")));
    // Un aller et retour : le bruit n'a pas de tour où retomber juste.
    const double gone = mNoise.at(seconds, v("noise_speed")), folded = gone - 2000.0 * std::floor(gone / 2000.0);
    shape("wave", Ogre::Vector4(v("wave_repeats"), static_cast<float>(std::fmod(mWaves.at(beat, v("wave_speed"), true), 1.0)), v("noise_size") / size, static_cast<float>(1000.0 - std::abs(folded - 1000.0))));
    shape("spinning", Ogre::Vector4(static_cast<float>(turns - std::floor(turns)), v("spin_offset"), v("spin_sound"), mSpec.getParam("spin_around")->stringVal == "front" ? 1.0f : 0.0f));
    const auto first = mColor->read(), second = mSecond->read();
    shape("tintA", Ogre::Vector4(first.r, first.g, first.b, pick("gradient")));
    shape("tintB", Ogre::Vector4(second.r, second.g, second.b, v("glow_moves")));
    shape("extent", Ogre::Vector4(1.0f, std::max(v("glow"), 0.0f), pick("glow_place"), mHalfHeight));

    mMatter->wear(mSpec.getParam("material")->stringVal, linkedPicture(*this, "material_source"), std::max(v("screen"), 0.0f), linkedSeeThrough(*this, "material_source"));
    // Un morceau de l'image par copie : à l'endroit, dans quelque sens que le modèle porte les siennes.
    if (pick("picture_place") > 0.5f) {
        if (const auto of = std::format("{} {:.1f} {:.1f} {:.1f} {:.1f}", mMeshName, q.w * 100.0f, q.x * 100.0f, q.y * 100.0f, q.z * 100.0f); of != mTurnOf) {
            mTurnOf = of;
            if (mSurfaces.empty()) mSurfaces = surfacesOf(*mMesh);
            mPictureTurn = pictureTurn(mSurfaces, q);
        }
    }
    matter::set(*mMatter->get(), "mosaic", Ogre::Vector4(static_cast<float>(mColumns), static_cast<float>(mRows), pick("picture_place"), static_cast<float>(mPictureTurn)));

    // Ce que les copies peuvent atteindre, pour ne pas les croire hors du champ.
    // Une copie va jusqu'à 1,6 fois sa taille (`variety`) et peut pousser depuis son pied.
    const float moves = v("sound") + v("wave") + v("noise");
    const float reach = mFarthest + 1.4f * v("burst") / size + 2.0f * std::max(width, height) * (1.0f + moves) + 0.1f * moves;
    for (auto* one : {mBody.get(), mFront.get()}) one->setBounds(Ogre::AxisAlignedBox(-reach, -reach, -reach, reach, reach, reach));
    mBody->setCastShadows(mSpec.getParam("shadow")->boolVal);
    if (mMatter->get()->getNumTechniques() > 1)
        mMatter->pass(1)->setDepthFunction(mSpec.getParam("shadow")->boolVal ? Ogre::CMPF_LESS_EQUAL : Ogre::CMPF_ALWAYS_FAIL);
    mSolid = mMatter->pass()->getDepthWriteEnabled() && !mMatter->pass()->isTransparent() && matter::get(*mMatter->get(), "cutout").x <= 0.0f;
    show(isUserVisible() && isEnabled());
}

void SwarmNode::show(bool shown) {
    if (!mBody) return;
    mBody->setVisible(shown);
    mFront->setVisible(shown && mSolid);
}
void SwarmNode::setEnabled(bool en) { AnimationNode::setEnabled(en); show(en && mUserVisible); }
void SwarmNode::setUserVisible(bool v) { AnimationNode::setUserVisible(v); show(v && mEnabled); }

void SwarmNode::cleanup() {
    if (!mScene) return;
    for (auto* one : {mBody.get(), mFront.get()}) if (one) one->detachFromParent();
    mFront.reset();
    mBody.reset();
    mDepth.reset();
    mMatter.reset();
    mCopies.reset();
    mMesh.reset();
    if (mNode) mScene->destroySceneNode(mNode);
    mNode = nullptr;
    mScene = nullptr;
}

} // namespace bbfx
