#include "SilhouetteNode.h"
#include "../../core/Animator.h"
#include "../../core/KeptGlState.h"
#include "../../core/Language.h"
#include "../../core/Meter.h"
#include "../../core/Preload.h"
#include "../../core/PrimitiveNodes.h"
#include "../../fx/Picture.h"

#include <algorithm>
#include <cmath>
#include <tuple>
#include <utility>

namespace bbfx {

static constexpr float kLearning = 1.5f;        // secondes d'images pour apprendre un fond
static constexpr double kLooksPerSecond = 15.0;
static constexpr int kWidest = 960;             // la forme se calcule au plus dans cette largeur

SilhouetteNode::SilhouetteNode(const std::string& name) : AnimationNode(name) {
    static int sCount = 0;
    mName = "Silhouette/" + std::to_string(++sCount) + "/" + getName();
    NodeSettings settings(*this, mSpec);
    settings.link("material_source", "Link a camera or a film with a person in it")
        .choice("method", "Method", "learned stage", {"learned stage", "color", "light parts", "dark parts"},
                "Learned stage: what differs from the empty stage. Color: what differs from a plain backdrop. Light or dark parts: by brightness")
        .number("learn", "Learn the stage", 0.0f, 0.0f, 1.0f, "Every rise learns the stage: leave it empty until it is done")
        .number("wait", "Time to leave", 3.0f, 0.0f, 20.0f, "Seconds to step out of the picture before it is learned")
        .number("forget", "Forget the stage", 0.0f, 0.0f, 1.0f, "Every rise forgets it: the stage is black again")
        .color("ground", "Backdrop", Ogre::ColourValue(0.0f, 0.7f, 0.2f), "Color of the backdrop, for the method Color")
        .number("threshold", "Threshold", 0.12f, 0.0f, 1.0f, "Higher: less of the picture is taken for a person")
        .number("softness", "Softness", 0.25f, 0.0f, 1.0f, "Of the edges")
        .choice("show", "Show", "person", {"person", "silhouette", "outline"}, "The person alone, a plain shape, or the line around it")
        .color("color", "Color", Ogre::ColourValue::White, "Of the silhouette and of the outline")
        .number("line", "Line width", 0.012f, 0.001f, 0.1f, "Of the outline, as a part of the picture")
        .toggle("see_through", "See through", true, "Nothing around the person. Off: black");
    const auto readOnly = [this](const char* param, const char* label, const std::string& value, const char* tip) {
        ParamDef def;
        def.name = param; def.label = label; def.type = ParamType::STRING;
        def.stringVal = value; def.readOnly = true; def.tooltip = tip;
        mSpec.addParam(def);
    };
    readOnly("state", "State", "", "What this node knows of the stage.");
    readOnly("texture_out", "Texture (out)", mName, "The person, for the nodes linked to this one.");
    setParamSpec(&mSpec);
    mGround = std::make_unique<ColorSetting>(*this, mSpec, "ground");
    mColor = std::make_unique<ColorSetting>(*this, mSpec, "color");
    mTexture.ensure(mName, 1280, 720);
    for (const auto& [port, value, tip] : {std::tuple{"texture_ready", 0.0f, "1 while there is a picture."}, std::tuple{"learning", 0.0f, "1 while the stage must stay empty."},
                                           std::tuple{"motion", 0.0f, "How much moves in the picture: 0 nothing, 1 everything."},
                                           std::tuple{"motion.x", 0.5f, "Where it moves: 0 left, 1 right."}, std::tuple{"motion.y", 0.5f, "Where it moves: 0 bottom, 1 top."},
                                           std::tuple{"presence", 0.0f, "Part of the picture the person covers, from 0 to 1."}}) {
        addOutput(new AnimationPort(port, value));
        setPortTooltip(port, tip);
    }
}

SilhouetteNode::~SilhouetteNode() { cleanup(); }

void SilhouetteNode::cleanup() {
    for (auto& learned : mLearned) {
        for (auto& stage : learned.stage) stage.release();
        learned.known = false;
        learned.taken = 0;
    }
    for (auto& shape : mShape) shape.release();
    mSmall.release();
    for (auto* program : {&mLearn, &mApart, &mClean, &mLook, &mCopy}) program->release();
    if (mReader) gl::DeleteBuffers(1, &mReader);
    mReader = 0;
    mAge = -1;
    mTexture.release();
    mWidth = mHeight = 0;
}

bool SilhouetteNode::filmShown() const {
    for (const auto* source : Animator::instance()->getSourceNodes(mInputs.at("material_source"))) {
        const auto& given = source->getOutputs();
        if (const auto film = given.find("film_playing"); film != given.end() && film->second->getValue() >= 0.5f) return true;
    }
    return false;
}

int SilhouetteNode::pick(const char* name) const {
    const auto* param = mSpec.getParam(name);
    return static_cast<int>(std::max<std::ptrdiff_t>(std::ranges::find(param->choices, param->stringVal) - param->choices.begin(), 0));
}

bool SilhouetteNode::rises(const char* name, bool& before) const {
    const bool on = in(name) >= 0.5f;
    return on != std::exchange(before, on) && on;
}

void SilhouetteNode::restartAt(double) {
    mClock = 0.0;
    mLooks = 0;
    mAge = -1;
    mBefore.clear();
    mMotion = mPresence = 0.0f;
    mX = mY = 0.5f;
    mAsked = mForgot = false;
    mWait = mLearning = 0.0f;
}

void SilhouetteNode::learn(GLuint image, float dt) {
    auto& learned = mLearned[mFilm];
    if (rises("forget", mForgot)) {
        learned.known = false;
        mWait = mLearning = 0.0f;
    }
    if (rises("learn", mAsked)) {
        mWait = std::clamp(in("wait"), 0.0f, 60.0f);
        mLearning = kLearning;
        learned.taken = 0;
    }
    if (!learned.known) {                      // rien d'appris : une scène noire
        static constexpr float kNothing[4] = {};
        glDisable(GL_SCISSOR_TEST);
        for (auto& stage : learned.stage) {
            gl::drawInto(stage);
            gl::ClearBufferfv(GL_COLOR, 0, kNothing);
        }
        learned.known = true;
        learned.taken = 0;
    }
    if (mLearning <= 0.0f) return;
    if (mWait > 0.0f) { mWait -= dt; return; }
    const auto& from = learned.stage[static_cast<std::size_t>(learned.now)];
    learned.now = 1 - learned.now;
    gl::drawInto(learned.stage[static_cast<std::size_t>(learned.now)]);
    if (mLearn.use()) {
        mLearn.read("imageTex", image).read("stageTex", from.id()).set("share", 1.0f / static_cast<float>(++learned.taken));
        gl::drawScreen();
    }
    mLearning -= dt;
}

void SilhouetteNode::separate(GLuint image) {
    const auto pass = [this] { mShapeNow = 1 - mShapeNow; gl::drawInto(mShape[static_cast<std::size_t>(mShapeNow)]); };
    const auto& shape = mShape[0];
    const auto& learned = mLearned[mFilm];
    const auto ground = mGround->read();
    pass();
    if (!mApart.use()) return;
    mApart.read("imageTex", image).read("stageTex", learned.stage[static_cast<std::size_t>(learned.now)].id())
        .set("size", static_cast<float>(shape.width()), static_cast<float>(shape.height()))
        .set("ground", Ogre::Vector4(ground.r, ground.g, ground.b, static_cast<float>(pick("method")))).set("limit", pick("method") < 2 ? std::clamp(in("threshold"), 0.0f, 1.0f) : 0.25f + 0.75f * std::clamp(in("threshold"), 0.0f, 1.0f));
    gl::drawScreen();
    // Deux tours : le premier efface les points seuls et referme les petits trous, le second lisse le bord.
    const float softness = std::clamp(in("softness"), 0.0f, 1.0f);
    for (int turn = 0; turn < 4; ++turn) {
        const GLuint from = mShape[static_cast<std::size_t>(mShapeNow)].id();
        const float step = turn < 2 ? 1.0f : 1.0f + 4.0f * softness * softness;
        pass();
        if (!mClean.use()) return;
        mClean.read("shapeTex", from).set("way", turn % 2 ? 0.0f : step / static_cast<float>(shape.width()), turn % 2 ? step / static_cast<float>(shape.height()) : 0.0f)
            .set("firm", turn == 1 ? 1.0f : 0.0f);
        gl::drawScreen();
    }
}

void SilhouetteNode::look(GLuint image) {
    const auto color = mColor->read();
    gl::drawInto(gl::idOf(mTexture.get()), mWidth, mHeight);
    if (!mLook.use()) return;
    mLook.read("imageTex", image).read("shapeTex", mShape[static_cast<std::size_t>(mShapeNow)].id())
        .set("size", static_cast<float>(mWidth), static_cast<float>(mHeight))
        .set("look", Ogre::Vector4(static_cast<float>(pick("show")), std::clamp(in("softness"), 0.0f, 1.0f), std::clamp(in("line"), 0.0f, 0.5f), mSpec.getParam("see_through")->boolVal ? 1.0f : 0.0f))
        .set("colour", Ogre::Vector4(color.r, color.g, color.b, 1.0f));
    gl::drawScreen();
}

/// Compare la petite image à la précédente, quinze fois par seconde quelle que soit la cadence.
void SilhouetteNode::watch(GLuint image, float dt) {
    if (mAge >= 0 && ++mAge >= 2) {             // deux images plus tard, la carte l'a rendue
        mAge = -1;
        mNow.resize(static_cast<std::size_t>(kWide) * kHigh * 2);
        gl::BindBuffer(GL_PIXEL_PACK_BUFFER, mReader);
        gl::GetBufferSubData(GL_PIXEL_PACK_BUFFER, 0, static_cast<GLsizeiptr>(mNow.size()), mNow.data());
        gl::BindBuffer(GL_PIXEL_PACK_BUFFER, 0);
        compare();
    }
    mClock += dt;
    const auto due = static_cast<long long>(std::floor(mClock * kLooksPerSecond + 1e-3));
    if (due > mLooks && mAge < 0) {
        mLooks = due;
        gl::drawInto(mSmall);
        if (mCopy.use()) {
            mCopy.read("imageTex", image).read("shapeTex", mShape[static_cast<std::size_t>(mShapeNow)].id()).set("size", static_cast<float>(kWide), static_cast<float>(kHigh));
            gl::drawScreen();
        }
        if (!mReader) {
            gl::GenBuffers(1, &mReader);
            gl::BindBuffer(GL_PIXEL_PACK_BUFFER, mReader);
            gl::BufferData(GL_PIXEL_PACK_BUFFER, kWide * kHigh * 2, nullptr, GL_STREAM_READ);
        }
        gl::BindBuffer(GL_PIXEL_PACK_BUFFER, mReader);
        glReadBuffer(GL_COLOR_ATTACHMENT0);
        GLint alignment = 4;
        glGetIntegerv(GL_PACK_ALIGNMENT, &alignment);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        Meter::instance().readBack(kWide, kHigh, GL_RG, GL_UNSIGNED_BYTE);
        glPixelStorei(GL_PACK_ALIGNMENT, alignment);
        gl::BindBuffer(GL_PIXEL_PACK_BUFFER, 0);
        mAge = 0;
    }
    mMotion *= std::exp(-dt * 2.0f);            // le mouvement retombe doucement entre deux mesures
}

void SilhouetteNode::compare() {
    float covered = 0.0f, weight = 0.0f, x = 0.0f, y = 0.0f;
    int moved = 0;
    const bool first = mBefore.size() != mNow.size();
    for (int row = 0; row < kHigh; ++row)
        for (int column = 0; column < kWide; ++column) {
            const std::size_t at = (static_cast<std::size_t>(row) * kWide + column) * 2;
            covered += mNow[at + 1];
            if (first) continue;
            const float gap = static_cast<float>(std::abs(mNow[at] - mBefore[at])) - 10.0f;     // le grain d'un capteur reste en dessous
            if (gap <= 0.0f) continue;
            ++moved;
            weight += gap;
            x += gap * (static_cast<float>(column) + 0.5f) / kWide;
            y += gap * (1.0f - (static_cast<float>(row) + 0.5f) / kHigh);
        }
    mPresence = covered / (255.0f * kWide * kHigh);
    mMotion = std::max(mMotion, 1.0f - std::exp(-12.0f * static_cast<float>(moved) / (kWide * kHigh)));
    if (moved > 3) {                            // assez pour une place ; sinon la dernière reste
        mX += (x / weight - mX) * 0.6f;
        mY += (y / weight - mY) * 0.6f;
    }
    mBefore.swap(mNow);
}

void SilhouetteNode::update() {
    const auto* time = RootTimeNode::instance();
    const float passed = time ? time->getOutputs().at("dt")->getValue() : 0.0f, dt = std::isfinite(passed) ? std::clamp(passed, 0.0f, 0.25f) : 0.0f;
    if (const auto name = linkedPicture(*this, "material_source"); name.empty()) mShown.clear();
    else Preload::instance().follow(mShown, name);
    const auto picture = mShown.empty() ? Ogre::TexturePtr() : pictureTexture(mShown);
    const KeptGlState kept;
    gl::load();
    if (!picture || picture == mTexture.get() || !picture->getHeight()) {
        glDisable(GL_SCISSOR_TEST);
        static constexpr float kNothing[4] = {};
        gl::drawInto(gl::idOf(mTexture.get()), static_cast<int>(mTexture->getWidth()), static_cast<int>(mTexture->getHeight()));
        gl::ClearBufferfv(GL_COLOR, 0, kNothing);
        for (const char* port : {"texture_ready", "learning", "motion", "presence"}) give(port, 0.0f);
        mSpec.getParam("state")->stringVal = tr("Link a camera or a film to it");
        return;
    }
    const int width = static_cast<int>(picture->getWidth()), height = static_cast<int>(picture->getHeight());
    const int wide = std::min(width, kWidest), high = std::max(1, wide * height / width);
    const std::size_t film = filmShown() ? 1u : 0u;
    if (std::exchange(mFilm, film) != film && mLearning > 0.0f) mLearned[film].taken = 0;       // l'apprentissage en cours recommence sur cette image
    if (width != mWidth || height != mHeight) {
        mTexture.ensure(mName, static_cast<unsigned>(width), static_cast<unsigned>(height));
        mWidth = width;
        mHeight = height;
        for (auto& shape : mShape) shape.ensure(wide, high, GL_R16F);
        mSmall.ensure(kWide, kHigh, GL_RG8);
        mBefore.clear();
    }
    // Un autre format d'image : le fond est à réapprendre. La seconde scène n'est faite que si le film joue.
    for (auto& stage : mLearned[film].stage) if (stage.ensure(wide, high, GL_RGBA32F)) mLearned[film].known = false;
    const GLuint image = gl::idOf(picture);
    learn(image, dt);
    separate(image);
    look(image);
    watch(image, dt);
    give("texture_ready", 1.0f);
    const bool learning = mLearning > 0.0f;
    give("learning", learning ? 1.0f : 0.0f);
    give("motion", mMotion);
    give("motion.x", mX);
    give("motion.y", mY);
    give("presence", mPresence);
    mSpec.getParam("state")->stringVal = pick("method") != 0 ? tr("This method needs no learning")
        : learning ? (mWait > 0.0f ? trWith("Leave the picture: {} s", static_cast<int>(std::ceil(mWait))) : std::string(tr("The stage is being learned: stay out of the picture")))
        : mLearned[film].taken > 0 ? tr("The stage is learned") : tr("Nothing is learned: the stage counts as black");
    if (time && time->getFixedStep() > 0.0f) glFlush();         // comme les fluides (REL-215)
}

} // namespace bbfx
