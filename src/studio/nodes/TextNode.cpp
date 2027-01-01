#include "TextNode.h"
#include "../../core/Animator.h"
#include "../../core/Chance.h"
#include "../../core/KeptGlState.h"
#include "../../core/Meter.h"
#include "../render/Fonts.h"
#include "../../fx/Picture.h"
#include "../../core/PrimitiveNodes.h"
#include "../../core/WrittenList.h"

#include <OgreManualObject.h>
#include <OgreMeshManager.h>
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>
#include <OgreSubMesh.h>

#include <algorithm>
#include <cmath>
#include <random>
#include <sstream>
#include <utility>

namespace bbfx {

static int sTexts = 0;
static constexpr int kMostCopies = 4000;
static constexpr int kPictureHeight = 384, kPictureWidest = 2048;
static constexpr float kPictureMargin = 0.18f;         // autour du mot, pour une majuscule de 1

TextNode::TextNode(const std::string& name, Ogre::SceneManager* scene) : AnimationNode(name), mScene(scene) {
    mName = "Text/" + std::to_string(++sTexts) + "/" + getName();
    NodeSettings(*this, mSpec)
        .text("text", "Text", "BBFX", "\\n starts a new line")
        .text("words", "Words", "", "A list, separated by semicolons: they take the place of the text one after the other")
        .number("beats", "Beats per word", 1.0f, 0.0f, 64.0f, "0: the word only changes with Next")
        .number("next", "Next", 0.0f, 0.0f, 1.0f, "Every rise goes on to the next word: link a hit of the music")
        .number("word", "Word", 0.0f, 0.0f, 63.0f, "Starts the list further on; 0: with the first word")
        .choice("order", "Order", "in order", {"in order", "at random"}, "Of the words")
        .number("come_in", "Come in", 0.0f, 0.0f, 16.0f, "Every new word makes its entrance in this many beats. 0: at once")
        .text("font", "Font", "Anton-Regular.ttf", "A font of the pack, or the path of a .ttf or .otf file")
        .number("size", "Size", 14.0f, 0.1f, 200.0f, "Height of a capital letter")
        .number("depth", "Depth", 0.35f, 0.0f, 3.0f, "Thickness, for a capital of 1. 0: flat")
        .number("bevel", "Bevel", 0.025f, 0.0f, 0.1f, "Cut edges, that catch the light")
        .number("spacing", "Spacing", 0.06f, -0.3f, 3.0f, "Room between the letters")
        .number("line_height", "Line height", 1.45f, 0.5f, 4.0f)
        .number("fit_width", "Fit width", 0.0f, 0.0f, 1000.0f, "Every word grows until it is this wide. 0: Size decides")
        .number("fit_height", "Fit height", 0.0f, 0.0f, 1000.0f, "The same for the height; with both, the word stays inside")
        .toggle("stretch", "Stretch", false, "The word fills the whole frame, even if that distorts it")
        .number("renew", "New layout every", 0.0f, 0.0f, 64.0f, "In beats: the text takes another place in its frame, whole, in lines, along a side, in a corner, aslant or in slices. 0: never")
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
        .number("glow", "Glow", 1.0f, 0.0f, 10.0f, "Multiplies the light of the material")
        .number("rows", "Rows", 1.0f, 1.0f, 40.0f, "Repeats the text in this many lines")
        .number("columns", "Columns", 1.0f, 1.0f, 30.0f, "How many times in each line")
        .number("row_gap", "Row gap", 0.35f, -2.0f, 10.0f, "Room between the lines, for a capital of 1")
        .number("column_gap", "Column gap", 0.5f, -2.0f, 10.0f, "Room between the copies of a line")
        .number("scroll", "Scroll", 0.0f, -8.0f, 8.0f, "Copies that go by on every beat")
        .toggle("opposite", "Opposite ways", true, "Every other line scrolls the other way")
        .number("slices", "Slices", 1.0f, 1.0f, 40.0f, "Cuts the text in this many bands. Best with a flat text")
        .number("slice_shift", "Slice shift", 0.0f, -10.0f, 10.0f, "How far the bands slide, for a capital of 1")
        .choice("slice_as", "Slices as", "alternate", {"alternate", "wave", "random"}, "One way then the other, in a wave that follows Wave speed, or drawn anew for every word")
        .toggle("flat", "Flat color", false, "No light at all: exactly the color below, or the linked picture")
        .color("color", "Color", Ogre::ColourValue::White, "Of a flat text, and of its picture")
        .choice("shown", "Shown", "scene", {"scene", "nowhere"}, "Nowhere: only its picture is made, for a tunnel, a fluid, the faces of an object... Link Texture ready")
        .toggle("see_through", "See through", false, "Its picture has no ground: only the letters")
        .color("ground", "Ground", Ogre::ColourValue::Black, "Behind the letters, in its picture");
    ParamDef out;
    out.name = "texture_out"; out.label = "Texture (out)"; out.type = ParamType::STRING;
    out.stringVal = mName; out.readOnly = true; out.tooltip = "The word as a picture, for the nodes linked to this one.";
    mSpec.addParam(out);
    setParamSpec(&mSpec);
    mColor = std::make_unique<ColorSetting>(*this, mSpec, "color");
    mGround = std::make_unique<ColorSetting>(*this, mSpec, "ground");
    addOutput(new AnimationPort("entity"));
    addOutput(new AnimationPort("texture_ready", 0.0f));
    setPortTooltip("texture_ready", "The word as a picture. Link it to a tunnel, a fluid, the faces of an object... 1 while there is one.");
    mTexture.ensure(mName, 1024, kPictureHeight);
    if (!mScene) return;
    mNode = mScene->getRootSceneNode()->createChildSceneNode();
    Meter::own(*mNode, *this);
    mMatter = std::make_unique<OwnMatter>("BBFx/TextMatter");
    mBody = std::make_unique<Drawable>("Text_" + std::to_string(sTexts));
    mBody->setMaterial(mMatter->get());
    mNode->attachObject(mBody.get());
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

float TextNode::in(const char* name) const {
    const float value = valueOf(*this, name);
    return std::isfinite(value) ? value : 0.0f;
}

int TextNode::pick(const char* name) const {
    const auto* param = mSpec.getParam(name);
    return static_cast<int>(std::max<std::ptrdiff_t>(std::ranges::find(param->choices, param->stringVal) - param->choices.begin(), 0));
}

void TextNode::restartAt(double) {
    mPace.restart();
    mSlide.restart();
    mByHand = mDrawnTo = 0;
    mDrawnWord = 0;
    mCount = -1;
    mSince = 0.0;
    mAsked = false;
}

TextNode::Layout TextNode::asSet() const {
    return {std::max(in("fit_width"), 0.0f), std::max(in("fit_height"), 0.0f), mSpec.getParam("stretch")->boolVal,
            static_cast<int>(in("rows")), static_cast<int>(in("columns")), static_cast<int>(in("slices")), in("row_gap"), in("column_gap"), in("slice_shift")};
}

/// Huit mises en page, qui reviennent toutes avant qu'une se répète ; le tirage change leurs mesures.
TextNode::Layout TextNode::drawn(long long number, const Word& word) const {
    const float frameX = in("fit_width"), frameY = in("fit_height"), size = in("size");
    const float wide = frameX > 0.0f ? frameX : frameY > 0.0f ? frameY * 1.6f : size * 12.0f, high = frameY > 0.0f ? frameY : wide / 1.6f;
    Chance r(number);
    const float side = r.side(), up = r.side();
    // Des lignes qui remplissent le cadre : la place d'un exemplaire, une fois les espaces retirés.
    const auto lines = [&](int rows, int copies, float rowGap, float columnGap, bool stretch) {
        const float across = std::max(word.high.x - word.low.x, 1e-3f), tall = std::max(word.high.y - word.low.y, 1e-3f);
        const auto part = [](float whole, float one, int count, float gap) { return whole * one / (static_cast<float>(count) * one + static_cast<float>(count - 1) * gap); };
        return Layout{part(wide, across, copies, columnGap), part(high, tall, rows, rowGap), stretch, rows, copies, 1, rowGap, columnGap};
    };
    switch (static_cast<int>(((number * 3) % 8 + 8) % 8)) {
        case 0: return {wide, high, true};
        case 1: return lines(r.whole(3, 6), 1, 0.14f, 0.0f, true);
        case 2: return {high, wide * 0.3f, false, 1, 1, 1, 0, 0, 0, {side * wide * 0.34f, 0.0f}, side * 90.0f};
        case 3: return {wide * 0.6f, high * 0.36f, false, 1, 1, 1, 0, 0, 0, {side * wide * 0.18f, up * high * 0.31f}};
        case 4: return {wide * 0.92f, high * 0.7f, false, 1, 1, 1, 0, 0, 0, {0.0f, 0.0f}, side * r.between(8.0f, 16.0f)};
        case 5: return {wide * 0.84f, high * 0.55f, false, 1, 1, r.whole(4, 9), 0, 0, r.between(0.25f, 0.6f)};
        case 6: return lines(r.whole(6, 9), 3, 0.2f, 0.4f, false);
        default: return {wide * 0.36f, high, true, 1, 1, 1, 0, 0, 0, {side * wide * 0.32f, 0.0f}};
    }
}

/// La liste des mots, ou le texte seul.
void TextNode::readWords() {
    const auto& words = mSpec.getParam("words")->stringVal;
    const auto& text = mSpec.getParam("text")->stringVal;
    const auto listed = words + '\n' + text;
    if (listed == mListed) return;
    mListed = listed;
    mList = writtenList(words);
    if (mList.empty()) mList.push_back(text);
    // Un mot retiré rend son maillage et son image.
    std::erase_if(mWords, [this](const auto& word) {
        if (std::ranges::find(mList, word.first) != mList.end()) return false;
        if (const auto& mesh = word.second.mesh) {
            if (mesh.get() == mWorn) {
                mBody->clearParts();        // le corps emprunte ses points
                mWorn = nullptr;
            }
            Ogre::MeshManager::getSingleton().remove(mesh);
        }
        mPictures.erase(word.first);
        return true;
    });
    mDrawnTo = 0;
    mDrawnWord = 0;
    mFresh = true;
}

/// Quel mot se montre à ce battement.
void TextNode::choose(double beat) {
    const bool asked = in("next") >= 0.5f, risen = asked && !mAsked, fresh = std::exchange(mFresh, false);
    mAsked = asked;
    if (risen) ++mByHand;
    const double beats = std::max(in("beats"), 0.0f);
    const auto many = static_cast<long long>(mList.size());
    // Un battement compté à un cheveu près ne doit pas garder l'ancien mot une image de trop.
    const long long passed = beats > 0.0 ? static_cast<long long>(std::floor(beat / beats + 1e-6)) : 0, count = passed + mByHand;
    // Un texte seul n'est pas un nouveau mot à chaque battement.
    const bool listed = beats > 0.0 && many > 1;
    if (fresh || (count != mCount && (risen || listed))) mSince = listed && !asked ? static_cast<double>(passed) * beats : beat;
    mCount = count;                         // compté quand même : les tranches tirées au sort en dépendent
    mSince = std::min(mSince, beat);        // un retour en arrière : le mot du moment refait son entrée
    const long long place = ((count + static_cast<long long>(in("word"))) % (many * 1024) + many * 1024) % (many * 1024);
    if (many < 3 || pick("order") == 0) { mNow = static_cast<std::size_t>(place % many); return; }
    // Au hasard, sans jamais deux fois de suite le même : chaque tirage avance d'au moins un mot. Le même battement rend le même mot.
    if (place < mDrawnTo) { mDrawnTo = 0; mDrawnWord = 0; }
    for (; mDrawnTo < place; ++mDrawnTo) {
        mDrawnWord = (mDrawnWord + 1 + static_cast<std::size_t>(Chance(mDrawnTo + 1).whole(0, static_cast<int>(many) - 2))) % mList.size();
    }
    mNow = mDrawnWord;
}

void TextNode::clearWords() {
    if (mBody) mBody->clearParts();
    mWorn = nullptr;
    for (auto& [text, word] : mWords) if (word.mesh) Ogre::MeshManager::getSingleton().remove(word.mesh);
    mWords.clear();
    mPictures.clear();
    mPainted.clear();
}

const TextNode::Word* TextNode::wordAt(std::size_t index) {
    const auto& text = mList[index];
    auto found = mWords.find(text);
    if (found == mWords.end()) found = mWords.emplace(text, build(text)).first;
    return found->second.mesh ? &found->second : nullptr;
}

TextNode::Word TextNode::build(const std::string& written) {
    const auto& font = mSpec.getParam("font")->stringVal;
    std::string text = written;
    for (std::size_t at; (at = text.find("\\n")) != std::string::npos;) text.replace(at, 2, "\n");
    const float depth = std::max(in("depth"), 0.0f), spacing = in("spacing"), lineHeight = in("line_height");
    const float bevel = depth > 0.0f ? std::clamp(in("bevel"), 0.0f, depth * 0.45f) : 0.0f;
    Word word;
    std::vector<Font::Letter> letters;
    try {
        letters = Font::get(font)->place(text, spacing, lineHeight);
        setErrorText("");
    } catch (const std::exception& e) {
        setErrorText(e.what());
        return word;
    }
    if (letters.empty()) return word;

    // Étendue du texte : l'image qui le remplit va d'un bord à l'autre.
    Ogre::Vector2 low(1e9f), high(-1e9f);
    for (const auto& letter : letters)
        for (const auto& contour : letter.glyph->contours)
            for (const auto& p : contour) { low.makeFloor(p + letter.at); high.makeCeil(p + letter.at); }
    const auto spread = high - low;
    word.low = low;
    word.high = high;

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
    static int sMeshes = 0;
    word.mesh = shape.convertToMesh("TextMesh_" + std::to_string(++sMeshes), Ogre::RGN_DEFAULT);
    return word;
}

void TextNode::update() {
    if (!mScene) return;
    const auto settings = mSpec.getParam("font")->stringVal + '|' + std::to_string(in("depth")) + '|' + std::to_string(in("bevel")) + '|' + std::to_string(in("spacing")) + '|' + std::to_string(in("line_height"));
    const bool settled = settings == mSettings;
    if (!settled) clearWords();
    mSettings = settings;
    readWords();
    const auto* time = RootTimeNode::instance();
    const double beat = time ? time->getExactBeat() : 0.0;
    choose(beat);
    const auto* word = wordAt(mNow);
    // Les autres mots se préparent d'avance, un par image : le changement tombe juste. Pas tant qu'un réglage de forme bouge.
    for (std::size_t i = 1; settled && i < mList.size(); ++i)
        if (const auto next = (mNow + i) % mList.size(); !mWords.contains(mList[next])) { wordAt(next); break; }
    paint(word);
    if (!word || !inScene()) { show(false); return; }

    const float wide = std::max(word->high.x - word->low.x, 1e-3f), high = std::max(word->high.y - word->low.y, 1e-3f);
    const float renew = std::max(in("renew"), 0.0f);
    const auto layout = renew > 0.0f ? drawn(static_cast<long long>(std::floor(beat / renew + 1e-6)), *word) : asSet();
    const int lines = std::clamp(layout.lines, 1, 200), slices = std::clamp(layout.slices, 1, 200);
    const int copies = std::clamp(layout.copies, 1, std::max(kMostCopies / (lines * slices), 1));
    if (word->mesh.get() != mWorn) {
        mWorn = word->mesh.get();
        mBody->clearParts();
        const auto* source = mWorn->getSubMesh(0);
        auto& part = mBody->addPart();
        part.operation.vertexData = source->useSharedVertices ? mWorn->sharedVertexData : source->vertexData;
        part.operation.operationType = source->operationType;
        part.operation.useIndexes = source->indexData && source->indexData->indexCount > 0;
        part.operation.indexData = part.operation.useIndexes ? source->indexData : nullptr;
    }
    for (auto& part : mBody->getParts()) part->operation.numberOfInstances = static_cast<std::uint32_t>(lines * copies * slices);
    // Les lettres quittent leur place : la boîte leur laisse de la marge.
    const float stepX = wide + layout.columnGap, stepY = high + layout.rowGap, shift = layout.shift;
    const float room = std::max({wide, high, std::abs(stepX) * static_cast<float>(copies), std::abs(stepY) * static_cast<float>(lines)}) * 2.0f + std::abs(shift) + std::abs(in("burst")) * 1.5f + 4.0f;
    mBody->setBounds(Ogre::AxisAlignedBox(-room, -room, -room, room, room, room));

    // Un cadre à remplir : le mot y est centré, sans être déformé sauf si on le demande.
    const float frameX = layout.wide, frameY = layout.high;
    Ogre::Vector3 scale(std::max(in("size"), 1e-3f)), centre = Ogre::Vector3::ZERO;
    if (frameX > 0.0f || frameY > 0.0f) {
        const float x = frameX > 0.0f ? frameX / wide : frameY / high, y = frameY > 0.0f ? frameY / high : x;
        const float least = std::min(x, y);
        scale = layout.stretch ? Ogre::Vector3(x, y, least) : Ogre::Vector3(least);
        centre = {(word->low.x + word->high.x) * 0.5f, (word->low.y + word->high.y) * 0.5f, 0.0f};
    }
    const auto degrees = placeAt(*this, "rotation");
    const auto stands = Ogre::Quaternion(Ogre::Degree(degrees.y), Ogre::Vector3::UNIT_Y) * Ogre::Quaternion(Ogre::Degree(degrees.x), Ogre::Vector3::UNIT_X)
                      * Ogre::Quaternion(Ogre::Degree(degrees.z), Ogre::Vector3::UNIT_Z);
    const auto turn = layout.turn != 0.0f ? stands * Ogre::Quaternion(Ogre::Degree(layout.turn), Ogre::Vector3::UNIT_Z) : stands;
    mNode->setPosition(placeAt(*this, "position") + stands * Ogre::Vector3(layout.at.x, layout.at.y, 0.0f) - turn * (centre * scale));
    mNode->setOrientation(turn);
    mNode->setScale(scale);

    const float entering = std::max(in("come_in"), 0.0f), come = entering > 0.0f ? std::clamp(static_cast<float>(beat - mSince) / entering, 0.0f, 1.0f) : 1.0f;
    const double slid = mSlide.at(beat, std::clamp(in("scroll"), -64.0f, 64.0f), true);
    mMatter->shape("coming", Ogre::Vector4(in("appeared") * come, static_cast<float>(pick("entrance")), in("burst"), wide));
    mMatter->shape("moving", Ogre::Vector4(in("wave"), static_cast<float>(std::fmod(mPace.at(beat, in("wave_speed"), true), 1.0)), Ogre::Math::DegreesToRadians(in("sway")), in("sound")));
    mMatter->shape("rows", Ogre::Vector4(static_cast<float>(lines), static_cast<float>(copies), static_cast<float>(slices), static_cast<float>(slid - std::floor(slid))));
    mMatter->shape("rowStep", Ogre::Vector4(stepX, stepY, mSpec.getParam("opposite")->boolVal ? 1.0f : 0.0f, word->low.y));
    mMatter->shape("slicing", Ogre::Vector4(shift, static_cast<float>(pick("slice_as")), static_cast<float>(((mCount % 997) + 997) % 997), high));
    // À plat, l'image reliée se montre telle quelle : elle ne passe pas par la lumière d'un écran.
    const bool flat = mSpec.getParam("flat")->boolVal;
    mMatter->wear(mSpec.getParam("material")->stringVal, linkedPicture(*this, "material_source"), flat ? 0.0f : std::max(in("screen"), 0.0f), linkedSeeThrough(*this, "material_source"));
    mMatter->shape("glowing", std::max(in("glow"), 0.0f));
    const auto color = mColor->read();
    mMatter->pass()->getFragmentProgramParameters()->setNamedConstant("flatColor", Ogre::Vector4(color.r, color.g, color.b, flat ? 1.0f : 0.0f));
    show(isUserVisible() && isEnabled());
}

bool TextNode::inScene() const { return mSpec.getParam("shown")->stringVal == "scene"; }

void TextNode::paint(const Word* word) {
    const auto* animator = Animator::instance();
    if (animator && mLinksSeen != animator->getChanges()) {
        mLinksSeen = animator->getChanges();
        const auto links = animator->getLinks();
        mTaken = std::ranges::any_of(links, [&](const auto& link) { return link.fromNode == getName() && link.fromPort == "texture_ready"; });
    }
    auto& ready = *mOutputs.at("texture_ready");
    ready.setValue(0.0f);
    if (!mTaken && inScene()) {
        mPictures.clear();
        mPainted.clear();
        return;
    }
    const auto& font = mSpec.getParam("font")->stringVal;
    const auto sizeOf = [&](const Word& one) {
        const float shape = (one.high.x - one.low.x + kPictureMargin * 2.0f) / std::max(one.high.y - one.low.y + kPictureMargin * 2.0f, 1e-3f);
        return std::clamp(static_cast<int>(kPictureHeight * shape + 0.5f), 16, kPictureWidest);
    };
    const auto painted = [&](const std::string& text, const Word& one) -> WordPicture& {
        auto& picture = mPictures[text];
        const float high = one.high.y - one.low.y;
        picture.draw(text, font, sizeOf(one), kPictureHeight, high / (high + kPictureMargin * 2.0f), in("spacing"), in("line_height"));
        return picture;
    };
    // Comme les lettres : l'image d'un mot de la liste se prépare avant son tour.
    for (std::size_t i = 1; i < mList.size(); ++i) {
        const auto& text = mList[(mNow + i) % mList.size()];
        const auto known = mWords.find(text);
        if (known == mWords.end() || !known->second.mesh || mPictures.contains(text)) continue;
        painted(text, known->second);
        break;
    }
    const auto color = mColor->read(), ground = mGround->read();
    const bool open = mSpec.getParam("see_through")->boolVal;
    std::ostringstream asked;
    asked << (word ? mList[mNow] : "") << '|' << mSettings << '|' << color << ground << open;
    if (asked.str() != mPainted) {
        const auto* picture = word ? &painted(mList[mNow], *word) : nullptr;
        const int width = word ? sizeOf(*word) : 16;
        mTexture.ensure(mName, static_cast<unsigned>(width), kPictureHeight);
        const KeptGlState kept;
        gl::load();
        gl::drawInto(gl::idOf(mTexture.get()), width, kPictureHeight);
        if (!mPaint.use()) return;
        const float there = picture ? 1.0f : 0.0f;
        mPaint.set("letters", Ogre::Vector4(color.r, color.g, color.b, 1.0f)).set("ground", Ogre::Vector4(ground.r, ground.g, ground.b, open ? 0.0f : there));
        mPaint.read("wordTex", picture ? picture->getTexture().id() : 0);
        gl::drawScreen();
        mPainted = asked.str();
    }
    ready.setValue(word ? 1.0f : 0.0f);
}

void TextNode::show(bool shown) { if (mBody) mBody->setVisible(shown && inScene()); }
void TextNode::setEnabled(bool en) { AnimationNode::setEnabled(en); show(en && mUserVisible); }
void TextNode::setUserVisible(bool v) { AnimationNode::setUserVisible(v); show(v && mEnabled); }

void TextNode::cleanup() {
    mPaint.release();
    mTexture.release();
    if (!mScene) return;
    clearWords();
    if (mBody) mBody->detachFromParent();
    mBody.reset();
    mMatter.reset();
    if (mNode) mScene->destroySceneNode(mNode);
    mNode = nullptr;
    mScene = nullptr;
}

} // namespace bbfx
