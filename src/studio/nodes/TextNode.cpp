#include "TextNode.h"
#include "../../core/Meter.h"
#include "../render/Fonts.h"
#include "../../fx/Picture.h"
#include "../../core/PrimitiveNodes.h"

#include <OgreEntity.h>
#include <OgreManualObject.h>
#include <OgreMeshManager.h>
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>
#include <OgreSubEntity.h>

#include <algorithm>
#include <cmath>
#include <random>

namespace bbfx {

static int sTexts = 0;

TextNode::TextNode(const std::string& name, Ogre::SceneManager* scene) : AnimationNode(name), mScene(scene) {
    NodeSettings(*this, mSpec)
        .text("text", "Text", "BBFX", "\\n starts a new line")
        .text("font", "Font", "Anton-Regular.ttf", "A font of the pack, or the path of a .ttf or .otf file")
        .number("size", "Size", 14.0f, 0.1f, 200.0f, "Height of a capital letter")
        .number("depth", "Depth", 0.35f, 0.0f, 3.0f, "Thickness, for a capital of 1. 0: flat")
        .number("bevel", "Bevel", 0.025f, 0.0f, 0.1f, "Cut edges, that catch the light")
        .number("spacing", "Spacing", 0.06f, -0.3f, 3.0f, "Room between the letters")
        .number("line_height", "Line height", 1.45f, 0.5f, 4.0f)
        .place("position", Ogre::Vector3::ZERO)
        .place("rotation", Ogre::Vector3::ZERO)
        .choice("entrance", "Entrance", "rise", {"rise", "fall", "grow", "spin", "gather", "type"}, "How the letters come in when Appeared goes from 0 to 1")
        .number("appeared", "Appeared", 1.0f, 0.0f, 1.0f, "The letters come in one after the other")
        .number("wave", "Wave", 0.0f, 0.0f, 3.0f, "The letters rise and fall in turn")
        .number("wave_speed", "Wave speed", 0.5f, -4.0f, 4.0f, "Waves per beat")
        .number("sway", "Sway", 0.0f, 0.0f, 90.0f, "The letters turn on themselves, in degrees")
        .number("sound", "Sound", 0.0f, 0.0f, 3.0f, "Every letter grows with its own note")
        .number("burst", "Burst", 0.0f, 0.0f, 20.0f, "Throws the letters apart")
        .text("material", "Material", "Matter/Chrome", "A physical material, or any other for its picture", ParamType::MATERIAL)
        .link("material_source", "Link a video, a texture or a mix: it fills the text")
        .number("screen", "Screen light", 1.5f, 0.0f, 10.0f, "0: the picture is painted on. Above: the text shines like a screen")
        .number("glow", "Glow", 1.0f, 0.0f, 10.0f, "Multiplies the light of the material");
    setParamSpec(&mSpec);
    addOutput(new AnimationPort("entity"));
    if (!mScene) return;
    mNode = mScene->getRootSceneNode()->createChildSceneNode();
    Meter::own(*mNode, *this);
    mMatter = std::make_unique<OwnMatter>("BBFx/TextMatter");
}

TextNode::~TextNode() { cleanup(); }

/// Contour rentré de `inset`, chaque angle gardant ses côtés parallèles ; les pointes ne s'enfoncent pas trop.
static Font::Contour inward(const Font::Contour& contour, float inset) {
    Font::Contour out(contour.size());
    for (std::size_t i = 0; i < contour.size(); ++i) {
        const auto &before = contour[(i + contour.size() - 1) % contour.size()], &here = contour[i], &after = contour[(i + 1) % contour.size()];
        const auto a = (here - before).normalisedCopy(), b = (after - here).normalisedCopy();
        const Ogre::Vector2 na(-a.y, a.x), nb(-b.y, b.x);           // vers l'intérieur : le plein est à gauche
        auto way = na + nb;
        const float half = way.length() * 0.5f;
        way.normalise();
        out[i] = here + way * inset / std::max(half, 0.5f);
    }
    return out;
}

void TextNode::build() {
    const auto& font = mSpec.getParam("font")->stringVal;
    std::string text = mSpec.getParam("text")->stringVal;
    for (std::size_t at; (at = text.find("\\n")) != std::string::npos;) text.replace(at, 2, "\n");
    const float depth = std::max(valueOf(*this, "depth"), 0.0f), spacing = valueOf(*this, "spacing"), lineHeight = valueOf(*this, "line_height");
    const float bevel = depth > 0.0f ? std::clamp(valueOf(*this, "bevel"), 0.0f, depth * 0.45f) : 0.0f;
    const auto key = text + '|' + font + '|' + std::to_string(depth) + '|' + std::to_string(bevel) + '|' + std::to_string(spacing) + '|' + std::to_string(lineHeight);
    if (key == mBuilt) return;
    mBuilt = key;

    if (mEntity) {
        mEntity->detachFromParent();
        mScene->destroyEntity(mEntity);
        mEntity = nullptr;
    }
    if (mMesh) Ogre::MeshManager::getSingleton().remove(mMesh);
    mMesh.reset();
    std::vector<Font::Letter> letters;
    try {
        letters = Font::get(font)->place(text, spacing, lineHeight);
        setErrorText("");
    } catch (const std::exception& e) {
        setErrorText(e.what());
        return;
    }
    if (letters.empty()) return;

    // Étendue du texte : l'image qui le remplit va d'un bord à l'autre.
    Ogre::Vector2 low(1e9f), high(-1e9f);
    for (const auto& letter : letters)
        for (const auto& contour : letter.glyph->contours)
            for (const auto& p : contour) { low.makeFloor(p + letter.at); high.makeCeil(p + letter.at); }
    const auto spread = high - low;
    mWide = spread.x;
    mHigh = spread.y;

    Ogre::ManualObject shape("TextShape");
    shape.begin("BBFx/PlainMatter", Ogre::RenderOperation::OT_TRIANGLE_LIST);
    std::uint32_t next = 0;
    std::mt19937 chance(3);
    std::uniform_real_distribution<float> any(0.0f, 1.0f);
    for (std::size_t i = 0; i < letters.size(); ++i) {
        const auto& letter = letters[i];
        Ogre::Vector2 from(1e9f), to(-1e9f);
        for (const auto& contour : letter.glyph->contours) for (const auto& p : contour) { from.makeFloor(p); to.makeCeil(p); }
        const auto middle = letter.at + (from + to) * 0.5f;
        const float rank = letters.size() > 1 ? static_cast<float>(i) / (letters.size() - 1) : 0.0f, luck = any(chance);
        const auto point = [&](const Ogre::Vector2& p, float z, const Ogre::Vector3& normal) {
            const auto at = p + letter.at;
            shape.position(at.x, at.y, z);
            shape.normal(normal);
            shape.textureCoord((at.x - low.x) / spread.x, (high.y - at.y) / std::max(spread.y, 1e-6f));
            shape.textureCoord(middle.x, middle.y, rank, luck);
            return next++;
        };
        std::vector<Font::Contour> face;
        for (const auto& contour : letter.glyph->contours) face.push_back(bevel > 0.0f ? inward(contour, bevel) : contour);
        const auto triangles = fillShape(face);
        const float front = depth * 0.5f;
        for (const float side : {1.0f, -1.0f}) {
            if (side < 0.0f && depth <= 0.0f) break;
            const auto start = next;
            for (const auto& contour : face) for (const auto& p : contour) point(p, front * side, {0.0f, 0.0f, side});
            for (std::size_t t = 0; t + 2 < triangles.size(); t += 3) {
                if (side > 0.0f) shape.triangle(start + triangles[t], start + triangles[t + 1], start + triangles[t + 2]);
                else shape.triangle(start + triangles[t], start + triangles[t + 2], start + triangles[t + 1]);
            }
        }
        if (depth <= 0.0f) continue;
        for (std::size_t c = 0; c < face.size(); ++c) {
            const auto &edge = letter.glyph->contours[c], &top = face[c];
            const std::size_t n = edge.size();
            const auto outOf = [&](std::size_t k) {        // vers l'extérieur du côté k → k+1
                const auto d = (edge[(k + 1) % n] - edge[k]).normalisedCopy();
                return Ogre::Vector2(d.y, -d.x);
            };
            for (std::size_t k = 0; k < n; ++k) {
                const std::size_t after = (k + 1) % n;
                const auto own = outOf(k), previous = outOf((k + n - 1) % n), following = outOf(after);
                // Une courbe est lisse, un angle reste vif.
                const auto first = own.dotProduct(previous) > 0.8f ? (own + previous).normalisedCopy() : own;
                const auto second = own.dotProduct(following) > 0.8f ? (own + following).normalisedCopy() : own;
                const auto wall = [&](const Ogre::Vector2& a, const Ogre::Vector2& b, const Ogre::Vector2& c2, const Ogre::Vector2& d, float za, float zb, float tilt) {
                    const auto na = Ogre::Vector3(first.x, first.y, tilt).normalisedCopy(), nb = Ogre::Vector3(second.x, second.y, tilt).normalisedCopy();
                    const auto p0 = point(a, za, na), p1 = point(b, za, nb), p2 = point(c2, zb, nb), p3 = point(d, zb, na);
                    shape.quad(p3, p2, p1, p0);
                };
                const float flank = front - bevel;
                wall(edge[k], edge[after], edge[after], edge[k], flank, -flank, 0.0f);
                if (bevel > 0.0f) {
                    wall(top[k], top[after], edge[after], edge[k], front, flank, 1.0f);
                    wall(edge[k], edge[after], top[after], top[k], -flank, -front, -1.0f);
                }
            }
        }
    }
    shape.end();
    const auto id = std::to_string(++sTexts);
    mMesh = shape.convertToMesh("TextMesh_" + id, Ogre::RGN_DEFAULT);
    mEntity = mScene->createEntity("Text_" + id, mMesh);
    mEntity->setMaterial(mMatter->get());
    mEntity->setQueryFlags(0);
    // Les lettres quittent leur place : la boîte leur laisse de la marge.
    const float room = std::max(mWide, mHigh) * 2.0f + 4.0f;
    mMesh->_setBounds(Ogre::AxisAlignedBox(-room, -room, -room, room, room, room));
    mNode->attachObject(mEntity);
}

void TextNode::update() {
    if (!mScene) return;
    build();
    if (!mEntity) return;
    const auto v = [this](const char* name) { return valueOf(*this, name); };
    const auto degrees = placeAt(*this, "rotation");
    mNode->setPosition(placeAt(*this, "position"));
    mNode->setOrientation(Ogre::Quaternion(Ogre::Degree(degrees.y), Ogre::Vector3::UNIT_Y) * Ogre::Quaternion(Ogre::Degree(degrees.x), Ogre::Vector3::UNIT_X)
                          * Ogre::Quaternion(Ogre::Degree(degrees.z), Ogre::Vector3::UNIT_Z));
    mNode->setScale(Ogre::Vector3(std::max(v("size"), 1e-3f)));

    const auto* time = RootTimeNode::instance();
    const double beat = time ? time->getExactBeat() : 0.0;
    const auto* entrance = mSpec.getParam("entrance");
    const auto kind = std::find(entrance->choices.begin(), entrance->choices.end(), entrance->stringVal) - entrance->choices.begin();
    mMatter->shape("coming", Ogre::Vector4(v("appeared"), static_cast<float>(kind), v("burst"), mWide));
    mMatter->shape("moving", Ogre::Vector4(v("wave"), static_cast<float>(std::fmod(mPace.at(beat, v("wave_speed"), true), 1.0)), Ogre::Math::DegreesToRadians(v("sway")), v("sound")));
    mMatter->wear(mSpec.getParam("material")->stringVal, linkedPicture(*this, "material_source"), std::max(v("screen"), 0.0f), linkedSeeThrough(*this, "material_source"));
    mMatter->shape("glowing", std::max(v("glow"), 0.0f));
    show(isUserVisible() && isEnabled());
}

void TextNode::show(bool shown) { if (mEntity) mEntity->setVisible(shown); }
void TextNode::setEnabled(bool en) { AnimationNode::setEnabled(en); show(en && mUserVisible); }
void TextNode::setUserVisible(bool v) { AnimationNode::setUserVisible(v); show(v && mEnabled); }

void TextNode::cleanup() {
    if (!mScene) return;
    if (mEntity) {
        mEntity->detachFromParent();
        mScene->destroyEntity(mEntity);
        mEntity = nullptr;
    }
    if (mMesh) Ogre::MeshManager::getSingleton().remove(mMesh);
    mMesh.reset();
    mMatter.reset();
    if (mNode) mScene->destroySceneNode(mNode);
    mNode = nullptr;
    mScene = nullptr;
}

} // namespace bbfx
