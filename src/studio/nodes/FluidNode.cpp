#include "FluidNode.h"
#include "../../core/KeptGlState.h"
#include "../../core/Meter.h"
#include "../../core/Preload.h"
#include "../../core/PrimitiveNodes.h"
#include "../../fx/Picture.h"

#include <algorithm>
#include <cmath>
#include <iostream>

namespace bbfx {

static constexpr double kStepsPerSecond = 60.0;
static constexpr float kStep = 1.0f / 60.0f, kTwoPi = 6.2831853f, kWatchDelay = 0.09f;
static constexpr int kRounds = 24;              // recherches de la pression à chaque pas
static constexpr int kMostSteps = 4;            // après une image très longue, le fluide reprend sans rattraper davantage

static std::string named(const char* first, int i, const char* last = "") { return first + std::to_string(i + 1) + last; }

FluidNode::FluidNode(const std::string& name) : AnimationNode(name) {
    static int sCount = 0;
    mName = "Fluid/" + std::to_string(++sCount) + "/" + getName();
    NodeSettings settings(*this, mSpec);
    settings.choice("look", "Look", "ink", {"ink", "smoke", "paint", "oil"}, "Ink on paper, smoke in the dark, thick paint in the light, oil on water")
        .choice("format", "Format", "wide", {"wide", "square", "tall"}, "Shape of the picture. Square: for a model or the wall of a tunnel")
        .count("fineness", "Fineness", 1024, 256, 2048, "Points across the picture. Fewer: softer, and lighter for the graphics card")
        .number("thickness", "Thickness", 0.05f, 0.0f, 1.0f, "0: runs like water. 1: slow as honey")
        .number("swirl", "Swirl", 0.35f, 0.0f, 2.0f, "Strength given back to the small eddies")
        .number("stir", "Stir", 0.15f, 0.0f, 4.0f, "Slow currents, even when no jet is open")
        .number("rise", "Rise", 0.0f, -2.0f, 2.0f, "The ink goes up. Below 0: it sinks")
        .number("fade", "Fade", 0.12f, 0.0f, 4.0f, "How fast the ink wears out. 0: it stays")
        .number("wipe", "Wipe", 0.0f, 0.0f, 1.0f, "1: a clean sheet at once")
        .choice("borders", "Borders", "closed", {"closed", "open", "endless"}, "Closed: the ink bounces back. Open: it leaves. Endless: it comes back on the other side")
        .choice("arrangement", "Jets", "ring", {"ring", "point", "row", "chance"}, "Ring: from the edge towards the centre. Point: from one place, each its own way. Row: side by side, upwards. Chance: a new place each time")
        .number("x", "X", 0.0f, -1.0f, 1.0f, "Moves the jets across. A place that moves also pushes the fluid, like a finger")
        .number("y", "Y", 0.0f, -1.0f, 1.0f, "Moves the jets up")
        .number("spread", "Spread", 0.75f, 0.0f, 1.0f, "Room between the jets")
        .number("direction", "Direction", 0.0f, -180.0f, 180.0f, "Turns the jets, in degrees")
        .number("width", "Width", 0.05f, 0.01f, 0.4f, "Width of a jet, as a part of the picture")
        .number("force", "Force", 1.0f, 0.0f, 4.0f, "Speed of the jets")
        .number("amount", "Amount", 1.0f, 0.0f, 4.0f, "Ink of the jets. 0: they push without coloring");
    for (int i = 0; i < kJets; ++i) settings.number(named("jet_", i).c_str(), named("Jet ", i).c_str(), 0.0f, 0.0f, 1.0f, "Opens this jet: link a kick, a pad or a wave");
    settings.choice("jet_colors", "Jet colors", "two colors", {"two colors", "rainbow", "own"}, "Two colors: from Color to Second color. Own: the eight colors below")
        .color("color", "Color", Ogre::ColourValue(0.05f, 0.15f, 0.55f))
        .color("second", "Second color", Ogre::ColourValue(0.85f, 0.08f, 0.25f));
    for (int i = 0; i < kJets; ++i) {
        ParamDef def;
        def.name = named("jet_", i, "_color"); def.label = named("Color of jet ", i); def.type = ParamType::COLOR;
        Ogre::ColourValue own;
        own.setHSB(static_cast<float>(i) / kJets, 0.85f, 0.85f);
        for (int c = 0; c < 3; ++c) def.colorVal[c] = own[c];
        mSpec.addParam(def);
    }
    settings.color("paper", "Paper", Ogre::ColourValue(0.96f, 0.94f, 0.90f), "Behind ink and paint. Smoke and oil stand on black")
        .toggle("see_through", "See through", false, "No ground: what is behind the picture shows between the inks")
        .link("material_source", "Link a picture or a film: it melts into the fluid, and comes back")
        .choice("picture_as", "Picture", "as it is", {"as it is", "light parts", "dark parts"}, "Light or dark parts: they become ink of the first color")
        .text("words", "Text", "", "Words that melt and come back")
        .text("font", "Font", "Anton-Regular.ttf", "A font of the pack, or the path of a .ttf or .otf file")
        .number("words_size", "Text size", 0.7f, 0.05f, 1.0f, "Part of the picture the words fill")
        .choice("words_as", "Text is", "ink", {"ink", "obstacle"}, "Obstacle: the ink goes round the words")
        .number("melt", "Melt", 0.0f, 0.0f, 1.0f, "0: the picture or the words are whole. 1: they are left to the current")
        .link("push_source", "Link a film: what moves in it pushes the fluid")
        .number("push", "Push", 1.0f, 0.0f, 4.0f, "Strength of the film linked to it")
        .link("obstacle_source", "Link a picture: the fluid goes round its light parts");
    ParamDef out;
    out.name = "texture_out"; out.label = "Texture (out)"; out.type = ParamType::STRING;
    out.stringVal = mName; out.readOnly = true; out.tooltip = "The fluid, for the nodes linked to this one.";
    mSpec.addParam(out);
    setParamSpec(&mSpec);
    mColor = std::make_unique<ColorSetting>(*this, mSpec, "color");
    mSecond = std::make_unique<ColorSetting>(*this, mSpec, "second");
    mPaper = std::make_unique<ColorSetting>(*this, mSpec, "paper");
    mTexture.ensure(mName, 1024, 576);          // le nom annoncé existe tout de suite
    addOutput(new AnimationPort("texture_ready", 0.0f));
    setPortTooltip("texture_ready", "1 while there is a picture.");
    addOutput(new AnimationPort("movement", 0.0f));
    setPortTooltip("movement", "How much the fluid moves: 0 still, 1 stormy.");
    addOutput(new AnimationPort("ink", 0.0f));
    setPortTooltip("ink", "How much ink there is: 0 a clean sheet, 1 a full one.");
}

FluidNode::~FluidNode() { cleanup(); }

int FluidNode::pick(const char* name) const {
    const auto* param = mSpec.getParam(name);
    return static_cast<int>(std::max<std::ptrdiff_t>(std::find(param->choices.begin(), param->choices.end(), param->stringVal) - param->choices.begin(), 0));
}

void FluidNode::restartAt(double) {
    if (mWide) empty();
    mClock = 0.0;
    mDone = 0;
    mCentred = mReading = mWatching = false;
    mJets.fill(Jet{});
    for (const char* name : {"movement", "ink"}) mOutputs.at(name)->setValue(0.0f);         // la feuille est vide : ce qui les lit repart de là
}

void FluidNode::prepare() {
    static constexpr float kShapes[] = {16.0f / 9.0f, 1.0f, 9.0f / 16.0f};
    const int format = pick("format"), borders = pick("borders");
    // Des tailles qui se partagent en cases de huit points, pour compter toute l'encre.
    const int longest = std::clamp((mSpec.getParam("fineness")->intVal + 64) / 128, 2, 16) * 128, shortest = format == 1 ? longest : longest * 9 / 16;
    const int wide = format == 2 ? shortest : longest, high = format == 2 ? longest : shortest;
    mShape = kShapes[format];
    if (wide == mWide && high == mHigh && borders == mBorders) return;
    const bool same = wide == mWide && high == mHigh;
    mWide = wide; mHigh = high; mBorders = borders;
    const GLint wrap = borders == 2 ? GL_REPEAT : GL_CLAMP_TO_EDGE;
    for (auto* pair : {&mSpeed, &mPress, &mInk})
        for (auto& texture : *pair) {
            const bool ink = pair == &mInk;
            texture.ensure(ink ? wide : wide / 4, ink ? high : high / 4, ink ? GL_RGBA16F : pair == &mSpeed ? GL_RG16F : GL_R16F);
        }
    mCurl.ensure(wide / 4, high / 4, GL_R16F);
    mSpread.ensure(wide / 4, high / 4, GL_R16F);
    mSolid.ensure(wide / 2, high / 2, GL_R8);
    mPart.ensure(wide / 8, high / 8, GL_RGBA32F);
    mSmall.ensure((wide / 8 + 7) / 8, (high / 8 + 7) / 8, GL_RGBA32F);
    mBefore.ensure(1, 1, GL_RGBA32F);
    mAfter.ensure(1, 1, GL_RGBA32F);
    mCalm.ensure((wide / 4 + 7) / 8, (high / 4 + 7) / 8, GL_RG32F);
    mMean.ensure(1, 1, GL_RG32F);
    // Le côté opposé suit le bord quand l'image est sans fin.
    for (const auto* texture : {&mSpeed[0], &mSpeed[1], &mPress[0], &mPress[1], &mInk[0], &mInk[1], &mCurl, &mSpread, &mSolid}) {
        glBindTexture(GL_TEXTURE_2D, texture->id());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    if (!same) {
        mTexture.ensure(mName, static_cast<unsigned>(wide), static_cast<unsigned>(high));
        empty();
    }
}

void FluidNode::empty() {
    const KeptGlState kept;
    static constexpr float kNothing[4] = {};
    glDisable(GL_SCISSOR_TEST);
    for (auto* pair : {&mSpeed, &mPress, &mInk})
        for (auto& texture : *pair) { gl::drawInto(texture); gl::ClearBufferfv(GL_COLOR, 0, kNothing); }
    gl::drawInto(mBefore);
    gl::ClearBufferfv(GL_COLOR, 0, kNothing);
    mWatching = false;
}

FluidNode::Linked FluidNode::linked(const char* port, std::string& shown) {
    const auto name = linkedPicture(*this, port);
    if (name.empty()) { shown.clear(); return {}; }
    Preload::instance().follow(shown, name);        // l'image d'avant reste tant que la nouvelle se lit
    const auto texture = shown.empty() ? Ogre::TexturePtr() : pictureTexture(shown);
    if (!texture || texture == mTexture.get() || !texture->getHeight()) return {};
    const float shape = static_cast<float>(texture->getWidth()) / static_cast<float>(texture->getHeight());
    return {gl::idOf(texture), shape > mShape ? Ogre::Vector2(mShape / shape, 1.0f) : Ogre::Vector2(1.0f, shape / mShape)};
}

/// Où s'ouvre chaque jet, vers où il souffle, et sa couleur. Les premiers se placent loin les uns des autres.
void FluidNode::placeJets(const Ogre::Vector2& centre) {
    static constexpr float kAround[kJets] = {0.0f, 0.5f, 0.25f, 0.75f, 0.125f, 0.625f, 0.375f, 0.875f};
    static constexpr float kAcross[kJets] = {-0.143f, 0.714f, -0.714f, 0.143f, -1.0f, 1.0f, -0.429f, 0.429f};
    static constexpr float kShare[kJets] = {0.0f, 1.0f, 0.5f, 0.25f, 0.75f, 0.125f, 0.875f, 0.625f};
    const int arrangement = pick("arrangement"), colors = pick("jet_colors");
    const float spread = std::clamp(in("spread"), 0.0f, 1.0f) * 0.5f, turn = in("direction") * kTwoPi / 360.0f, speed = std::clamp(in("force"), 0.0f, 4.0f) * 0.9f;
    const auto first = mColor->read(), second = mSecond->read();
    for (int i = 0; i < kJets; ++i) {
        auto& jet = mJets[static_cast<std::size_t>(i)];
        const float asked = in(named("jet_", i).c_str()), level = std::isfinite(asked) ? std::clamp(asked, 0.0f, 1.0f) : 0.0f;
        if (level > 0.02f && jet.level <= 0.02f) ++jet.throws;
        jet.level = level > 0.02f ? level : 0.0f;
        if (jet.level <= 0.0f) continue;
        const float round = kAround[i] * kTwoPi;
        auto at = centre;
        float angle = turn;             // 0 : vers le haut
        if (arrangement == 0) {
            at += Ogre::Vector2(std::sin(round) * spread * mShape, -std::cos(round) * spread);
            angle += std::atan2(centre.x - at.x, at.y - centre.y);
            if (spread <= 0.0f) angle = turn + round;
        } else if (arrangement == 1) {
            angle += round;
        } else if (arrangement == 2) {
            at.x += kAcross[i] * spread * mShape;
        } else {
            const auto chance = [&jet, i](unsigned salt) {
                auto h = static_cast<unsigned>(jet.throws) * 747796405u + static_cast<unsigned>(i) * 2891336453u + salt * 277803737u;
                h = ((h >> ((h >> 28u) + 4u)) ^ h) * 277803737u;
                return static_cast<float>((h >> 22u ^ h) & 0xFFFFu) / 65535.0f;
            };
            at += Ogre::Vector2((chance(1) * 2.0f - 1.0f) * spread * mShape, (chance(2) * 2.0f - 1.0f) * spread);
            angle += chance(3) * kTwoPi;
        }
        jet.way = Ogre::Vector4(at.x, at.y, std::sin(angle) * speed, -std::cos(angle) * speed);
        if (colors == 0) jet.ink = first + (second - first) * kShare[i];
        else if (colors == 1) {
            float hue = 0.0f, full = 0.0f, bright = 0.0f;
            first.getHSB(hue, full, bright);
            hue += static_cast<float>(i) / kJets;
            jet.ink.setHSB(hue - std::floor(hue), std::max(full, 0.6f), std::max(bright, 0.5f));
        } else {
            const auto& own = mSpec.getParam(named("jet_", i, "_color"))->colorVal;
            jet.ink = Ogre::ColourValue(own[0], own[1], own[2]);
        }
    }
}

void FluidNode::sum(const gl::Texture& ink, gl::Texture& into) {
    gl::drawInto(mPart);
    mSum.use(); mSum.read("imageTex", ink.id()).set("kind", 0);
    gl::drawScreen();
    gl::drawInto(mSmall);
    mSum.use(); mSum.read("imageTex", mPart.id()).set("kind", 0);
    gl::drawScreen();
    gl::drawInto(into);
    mSum.use(); mSum.read("imageTex", mSmall.id()).set("kind", 1);
    gl::drawScreen();
}

void FluidNode::step(const Linked& picture, const Linked& film, const Ogre::Vector4& hand) {
    const Ogre::Vector4 grid(4.0f / static_cast<float>(mWide), 4.0f / static_cast<float>(mHigh), mShape, static_cast<float>(mBorders));
    const auto speed = [this] { return mSpeed[static_cast<std::size_t>(mSpeedNow)].id(); };
    const auto press = [this] { return mPress[static_cast<std::size_t>(mPressNow)].id(); };
    const auto ink = [this] { return mInk[static_cast<std::size_t>(mInkNow)].id(); };
    const auto common = [&](gl::Program& program) -> gl::Program& { return program.set("grid", grid).read("solidTex", mSolid.id()); };
    const auto finite = [this](const char* name, float low, float high) { const float value = in(name); return std::isfinite(value) ? std::clamp(value, low, high) : low; };

    if (film.id) {
        const int before = mWatchNow;
        flip(mWatch, mWatchNow);
        mWatcher.use();
        mWatcher.read("pictureTex", film.id).read("watchTex", mWatch[static_cast<std::size_t>(before)].id())
            .set("picture", Ogre::Vector4(film.fit.x, film.fit.y, 1.0f - std::exp(-kStep / kWatchDelay), mWatching ? 0.0f : 1.0f));
        gl::drawScreen();
        mWatching = true;
    }

    // La vitesse : emportée par elle-même, tournée, poussée, puis rendue égale par la pression.
    GLuint was = speed();
    flip(mSpeed, mSpeedNow);
    mMove.use(); common(mMove).read("speedTex", was).set("dt", kStep);
    gl::drawScreen();

    gl::drawInto(mCurl);
    mTurn.use(); common(mTurn).read("speedTex", speed());
    gl::drawScreen();

    const float width = finite("width", 0.005f, 1.0f), hold = 1.0f - finite("melt", 0.0f, 1.0f), held = hold * hold * hold;
    const bool wordsAreInk = mWords.getTexture().id() && pick("words_as") == 0 && !mSpec.getParam("words")->stringVal.empty() && mWords.getError().empty();
    was = speed();
    flip(mSpeed, mSpeedNow);
    mPush.use();
    common(mPush).read("speedTex", was).read("curlTex", mCurl.id()).read("inkTex", ink()).set("dt", kStep)
        .set("nature", Ogre::Vector4(finite("thickness", 0.0f, 1.0f), finite("swirl", 0.0f, 2.0f), finite("rise", -2.0f, 2.0f), finite("stir", 0.0f, 4.0f)))
        .set("hand", hand).set("calm", picture.id || wordsAreInk ? 10.0f * held : 0.0f).set("more", Ogre::Vector4(width, static_cast<float>(std::fmod(static_cast<double>(mDone) * kStep, 3600.0)), 0.0f, film.id ? 1.0f : 0.0f));
    if (film.id) {
        const auto& watch = mWatch[static_cast<std::size_t>(mWatchNow)];
        mPush.read("watchTex", watch.id()).set("film", Ogre::Vector4(finite("push", 0.0f, 4.0f), kWatchDelay, 1.0f / static_cast<float>(watch.width()), 1.0f / static_cast<float>(watch.height())));
    }
    static const auto kWays = [] { std::array<std::string, kJets> names; for (int i = 0; i < kJets; ++i) names[static_cast<std::size_t>(i)] = "jets[" + std::to_string(i) + "]"; return names; }();
    static const auto kLevels = [] { std::array<std::string, kJets> names; for (int i = 0; i < kJets; ++i) names[static_cast<std::size_t>(i)] = "jetLevels[" + std::to_string(i) + "]"; return names; }();
    static const auto kInks = [] { std::array<std::string, kJets> names; for (int i = 0; i < kJets; ++i) names[static_cast<std::size_t>(i)] = "jetInks[" + std::to_string(i) + "]"; return names; }();
    for (std::size_t i = 0; i < kJets; ++i) mPush.set(kWays[i].c_str(), mJets[i].way).set(kLevels[i].c_str(), mJets[i].level);
    gl::drawScreen();

    gl::drawInto(mSpread);
    mDiverge.use(); common(mDiverge).read("speedTex", speed());
    gl::drawScreen();
    for (int i = 0; i < kRounds; ++i) {
        was = press();
        flip(mPress, mPressNow);
        mSearch.use(); common(mSearch).read("pressTex", was).read("spreadTex", mSpread.id());
        gl::drawScreen();
    }
    was = speed();
    flip(mSpeed, mSpeedNow);
    mEven.use(); common(mEven).read("speedTex", was).read("pressTex", press());
    gl::drawScreen();

    // L'encre : emportée, puis complétée. Ce que la lecture entre les points a perdu ou gagné lui est rendu, sauf si elle peut sortir.
    was = ink();
    flip(mInk, mInkNow);
    mCarry.use(); common(mCarry).read("speedTex", speed()).read("inkTex", was).set("dt", kStep);
    gl::drawScreen();
    const bool kept = mBorders != 1;
    if (kept) sum(mInk[static_cast<std::size_t>(mInkNow)], mAfter);

    const auto first = mColor->read();
    was = ink();
    flip(mInk, mInkNow);
    mPour.use();
    common(mPour).read("inkTex", was).read("beforeTex", mBefore.id()).read("afterTex", mAfter.id())
        .set("life", Ogre::Vector4(std::exp(-kStep * (finite("fade", 0.0f, 4.0f) + 14.0f * finite("wipe", 0.0f, 1.0f))), 1.0f - std::exp(-kStep * 48.0f * held), kept ? 1.0f : 0.0f,
            kStep * 9.0f * finite("amount", 0.0f, 4.0f)))
        .set("more", Ogre::Vector4(width, static_cast<float>(mDone % 1021), 0.0f, 0.0f))
        .set("picture", Ogre::Vector4(picture.fit.x, picture.fit.y, picture.id ? 1.0f + static_cast<float>(pick("picture_as")) : 0.0f, wordsAreInk ? 1.0f : 0.0f))
        .set("pictureInk", Ogre::Vector4(first.r, first.g, first.b, 1.2f));
    if (picture.id) mPour.read("pictureTex", picture.id);
    if (wordsAreInk) mPour.read("wordsTex", mWords.getTexture().id());
    for (std::size_t i = 0; i < kJets; ++i) {
        const auto& jet = mJets[i];
        mPour.set(kWays[i].c_str(), jet.way).set(kInks[i].c_str(), Ogre::Vector4(jet.ink.r, jet.ink.g, jet.ink.b, jet.level));
    }
    gl::drawScreen();
    sum(mInk[static_cast<std::size_t>(mInkNow)], mBefore);
}

/// La vitesse moyenne et la quantité d'encre, relues une image plus tard : les demander sur-le-champ arrêterait la carte graphique.
void FluidNode::readMovement() {
    gl::drawInto(mCalm);
    mSum.use(); mSum.read("imageTex", mSpeed[static_cast<std::size_t>(mSpeedNow)].id()).set("kind", 2);
    gl::drawScreen();
    gl::drawInto(mMean);
    mSum.use(); mSum.read("imageTex", mCalm.id()).read("inkTex", mBefore.id()).set("kind", 3);
    gl::drawScreen();
    if (!mReader) {
        gl::GenBuffers(1, &mReader);
        gl::BindBuffer(GL_PIXEL_PACK_BUFFER, mReader);
        gl::BufferData(GL_PIXEL_PACK_BUFFER, 2 * sizeof(float), nullptr, GL_STREAM_READ);
    }
    gl::BindBuffer(GL_PIXEL_PACK_BUFFER, mReader);
    if (mReading) {
        float read[2] = {};
        gl::GetBufferSubData(GL_PIXEL_PACK_BUFFER, 0, sizeof read, read);
        const auto give = [this](const char* name, float value) { mOutputs.at(name)->setValue(std::isfinite(value) ? std::clamp(value, 0.0f, 1.0f) : 0.0f); };
        give("movement", read[0] * 2.5f);
        give("ink", read[1] / static_cast<float>(mWide * mHigh));
    }
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    Meter::instance().readBack(1, 1, GL_RG, GL_FLOAT);
    gl::BindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    mReading = true;
}

void FluidNode::update() {
    const auto* time = RootTimeNode::instance();
    const float dt = time ? time->getOutputs().at("dt")->getValue() : 0.0f;
    mClock += std::clamp(std::isfinite(dt) ? dt : 0.0f, 0.0f, 0.25f);
    const auto due = static_cast<long long>(std::floor(mClock * kStepsPerSecond + 1e-3));
    const int steps = static_cast<int>(std::clamp<long long>(due - mDone, 0, kMostSteps));

    const KeptGlState kept;
    gl::load();
    prepare();
    for (auto& watch : mWatch) watch.ensure(96, 54, GL_RG16F);
    const auto picture = linked("material_source", mShown[0]), film = linked("push_source", mShown[1]), obstacle = linked("obstacle_source", mShown[2]);
    if (!film.id) mWatching = false;
    const auto& words = mSpec.getParam("words")->stringVal;
    const bool written = !words.empty() && mWords.draw(words, mSpec.getParam("font")->stringVal, mWide, mHigh, in("words_size"));
    setErrorText(words.empty() ? std::string() : mWords.getError());
    glDisable(GL_SCISSOR_TEST);
    if (steps > 0) {
        gl::drawInto(mSolid);
        const bool wordsStop = written && pick("words_as") == 1;
        if (mWall.use()) {
            mWall.set("picture", Ogre::Vector4(obstacle.fit.x, obstacle.fit.y, obstacle.id ? 1.0f : 0.0f, wordsStop ? 1.0f : 0.0f));
            if (obstacle.id) mWall.read("pictureTex", obstacle.id);
            if (wordsStop) mWall.read("wordsTex", mWords.getTexture().id());
            gl::drawScreen();
        }
    }
    const auto place = [this](const char* name) { const float value = in(name); return std::isfinite(value) ? std::clamp(value, -2.0f, 2.0f) : 0.0f; };
    const Ogre::Vector2 centre((0.5f + 0.5f * place("x")) * mShape, 0.5f - 0.5f * place("y"));
    if (!mCentred) mCentre = centre;
    mCentred = true;
    const auto from = mCentre;
    for (int i = 0; i < steps; ++i) {
        // Le doigt va d'une place à l'autre sans sauter, quel que soit le nombre de pas de cette image.
        const auto next = from + (centre - from) * (static_cast<float>(i + 1) / static_cast<float>(steps));
        auto going = (next - mCentre) / kStep;
        if (going.length() > 3.0f) going *= 3.0f / going.length();
        mCentre = next;
        placeJets(next);
        step(picture, film, Ogre::Vector4(next.x, next.y, going.x, going.y));
        ++mDone;
    }
    mDone = due;
    if (steps > 0) readMovement();

    const auto paper = mPaper->read();
    gl::drawInto(gl::idOf(mTexture.get()), mWide, mHigh);
    const bool drawn = mLook.use();
    if (drawn) {
        mLook.read("inkTex", mInk[static_cast<std::size_t>(mInkNow)].id())
            .set("look", Ogre::Vector4(static_cast<float>(pick("look")), mShape, mSpec.getParam("see_through")->boolVal ? 1.0f : 0.0f, 1.0f))
            .set("paper", Ogre::Vector4(paper.r, paper.g, paper.b, 0.0f));
        gl::drawScreen();
    }
    mOutputs.at("texture_ready")->setValue(drawn ? 1.0f : 0.0f);
    if (time && time->getFixedStep() > 0.0f) glFlush();         // à l'export, comme les grains (REL-215)
}

void FluidNode::cleanup() {
    for (auto* pair : {&mSpeed, &mPress, &mInk, &mWatch}) for (auto& texture : *pair) texture.release();
    for (auto* texture : {&mCurl, &mSpread, &mSolid, &mPart, &mSmall, &mBefore, &mAfter, &mCalm, &mMean}) texture->release();
    for (auto* program : {&mMove, &mTurn, &mPush, &mDiverge, &mSearch, &mEven, &mCarry, &mSum, &mPour, &mWall, &mWatcher, &mLook}) program->release();
    if (mReader) gl::DeleteBuffers(1, &mReader);
    mReader = 0;
    mReading = false;
    mWords.release();
    mTexture.release();
    mWide = mHigh = 0;
    mBorders = -1;
}

} // namespace bbfx
