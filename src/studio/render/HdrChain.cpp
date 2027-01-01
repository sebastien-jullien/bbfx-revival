#include "HdrChain.h"
#include "../../core/Language.h"
#include "../../core/Meter.h"
#include "../../core/KeptGlState.h"

#include <OgreCamera.h>
#include <OgreImage.h>
#include <OgreRenderSystem.h>
#include <OgreRenderQueue.h>
#include <OgreRenderQueueListener.h>
#include <OgreRenderTexture.h>
#include <OgreResourceGroupManager.h>
#include <OgreRoot.h>
#include <OgreSceneManager.h>
#include <OgreString.h>
#include <OgreViewport.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace bbfx {


// ── Table de couleurs ───────────────────────────────────────────────────────

struct ColorTable {
    int size = 0;
    std::vector<float> colors;          // le rouge varie le plus vite
    Ogre::Vector3 low = Ogre::Vector3::ZERO, high = Ogre::Vector3::UNIT_SCALE;      // DOMAIN_MIN, DOMAIN_MAX
};

static ColorTable readTable(const std::string& file) {
    auto& groups = Ogre::ResourceGroupManager::getSingleton();
    const auto& any = Ogre::ResourceGroupManager::AUTODETECT_RESOURCE_GROUP_NAME;
    ColorTable table;
    auto kind = file.substr(std::min(file.size(), file.rfind('.')));
    Ogre::StringUtil::toLowerCase(kind);
    if (kind == ".cube") {
        std::istringstream lines(groups.openResource(file, any)->getAsString());
        for (std::string line; std::getline(lines, line);) {
            std::istringstream words(line);
            std::string word;
            float r, g, b;
            if (line.rfind("LUT_1D_SIZE", 0) == 0) throw std::runtime_error(tr("it has a single dimension, only 3D tables are read"));
            if (line.rfind("LUT_3D_SIZE", 0) == 0) words >> word >> table.size;
            else if (line.rfind("DOMAIN_MIN", 0) == 0) words >> word >> table.low.x >> table.low.y >> table.low.z;
            else if (line.rfind("DOMAIN_MAX", 0) == 0) words >> word >> table.high.x >> table.high.y >> table.high.z;
            else if (words >> r >> g >> b) table.colors.insert(table.colors.end(), {r, g, b});
        }
        if (!(table.high.x > table.low.x && table.high.y > table.low.y && table.high.z > table.low.z)) throw std::runtime_error(tr("it is not a color table"));
    } else {
        // Une bande de carrés côte à côte, le bleu croissant de gauche à droite.
        Ogre::Image strip;
        strip.load(file, any);
        table.size = static_cast<int>(strip.getHeight());
        if (strip.getWidth() == strip.getHeight() * strip.getHeight())
            for (int b = 0; b < table.size; ++b)
                for (int g = 0; g < table.size; ++g)
                    for (int r = 0; r < table.size; ++r) {
                        const auto c = strip.getColourAt(static_cast<size_t>(b) * table.size + r, g, 0);
                        table.colors.insert(table.colors.end(), {c.r, c.g, c.b});
                    }
    }
    if (table.size < 2 || table.size > 128 || table.colors.size() != static_cast<size_t>(table.size) * table.size * table.size * 3)
        throw std::runtime_error(tr("it is not a color table"));
    return table;
}

std::string HdrChain::tableProblem(const std::string& file) {
    if (file.empty()) return {};
    try { readTable(file); return {}; }
    catch (const std::exception& problem) { return problem.what(); }
}

GLuint HdrChain::colorTable(const std::string& file) {
    if (file == mTableName) return mTable;
    if (mTable) glDeleteTextures(1, &mTable);
    mTable = 0;
    mTableName = file;
    if (file.empty()) return 0;
    try {
        const auto table = readTable(file);
        mTableLow = table.low;
        mTableHigh = table.high;
        glGenTextures(1, &mTable);
        glBindTexture(GL_TEXTURE_3D, mTable);
        gl::TexImage3D(GL_TEXTURE_3D, 0, GL_RGB16F, table.size, table.size, table.size, 0, GL_RGB, GL_FLOAT, table.colors.data());
        for (const GLenum edge : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_TEXTURE_WRAP_R}) glTexParameteri(GL_TEXTURE_3D, edge, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    } catch (const std::exception& problem) {
        std::cerr << "[Image] Color table '" << file << "': " << problem.what() << std::endl;
    }
    return mTable;
}

// ── Cible de rendu ──────────────────────────────────────────────────────────

void HdrChain::dropTarget() {
    if (mTarget) Ogre::Root::getSingleton().getRenderSystem()->destroyRenderTarget(mTarget->getName());
    mTarget = nullptr;
}

void HdrChain::release() {
    dropTarget();
    mColor.release();
    mDepth.release();
    for (auto* texture : {&mSettled, &mLinear[0], &mLinear[1], &mShade[0], &mShade[1], &mGraded, &mReady, &mBlurred}) texture->release();
    for (auto* levels : {mGlow, mRise}) for (int i = 0; i < kGlowLevels + kFineLevels; ++i) levels[i].release();
    for (auto* program : {&mShadeProgram, &mSoftenProgram, &mResolve, &mCopy, &mBack, &mStreak, &mFocusReady, &mFocus, &mFocusMix, &mDown, &mUp, &mMeter, &mGrade, &mFinish}) program->release();
    if (mTable) glDeleteTextures(1, &mTable);
    mTable = 0;
    mTableName.clear();
}

void HdrChain::fit(uint32_t width, uint32_t height, Ogre::Camera& camera) {
    if (!mTarget || mTarget->getWidth() != width || mTarget->getHeight() != height) {
        dropTarget();
        mColor.rebuild(mName + "_Light", width, height, Ogre::PF_FLOAT16_RGBA, Ogre::TU_RENDERTARGET);
        mDepth.rebuild(mName + "_Depth", width, height, Ogre::PF_DEPTH32F, Ogre::TU_RENDERTARGET);
        for (auto* texture : {&mColor, &mDepth}) texture->target()->setAutoUpdated(false);
        mTarget = Ogre::Root::getSingleton().getRenderSystem()->createMultiRenderTarget(mName + "_Scene");
        mTarget->setAutoUpdated(false);
        mTarget->bindSurface(0, dynamic_cast<Ogre::RenderTexture*>(mColor.target()));
        mTarget->bindSurface(1, dynamic_cast<Ogre::RenderTexture*>(mDepth.target()));
        mTarget->addViewport(&camera);
    }
    auto* viewport = mTarget->getViewport(0);
    if (viewport->getCamera() != &camera) viewport->setCamera(&camera);
}

// ── Une image ───────────────────────────────────────────────────────────────

/// Passage du monde à l'écran, tel que les textures le rangent : la première ligne est le haut.
static Ogre::Matrix4 storedProjection(const Ogre::Camera& camera) {
    Ogre::Matrix4 projection = camera.getProjectionMatrixWithRSDepth();
    for (int i = 0; i < 4; ++i) projection[1][i] = -projection[1][i];
    return projection;
}

namespace {

/// Fait un travail entre les objets pleins et les transparents d'une vue.
class BeforeTransparents : public Ogre::RenderQueueListener {
public:
    BeforeTransparents(Ogre::SceneManager& scene, std::function<void()> work) : mScene(scene), mWork(std::move(work)) { mScene.addRenderQueueListener(this); }
    ~BeforeTransparents() override { mScene.removeRenderQueueListener(this); }
    void renderQueueStarted(Ogre::uint8 group, const Ogre::String&, bool&) override {
        if (mDone || group < Ogre::RENDER_QUEUE_TRANSPARENTS) return;
        mDone = true;
        mWork();
    }
    bool isDone() const { return mDone; }

private:
    Ogre::SceneManager& mScene;
    std::function<void()> mWork;
    bool mDone = false;
};

} // namespace

void HdrChain::draw(const View& view, HdrHistory& history, OwnedTexture& target) {
    const uint32_t width = target->getWidth(), height = target->getHeight();
    auto& meter = Meter::instance();
    meter.mark(Meter::Steps, "Shadows and mirror");
    if (beforeScene) beforeScene(view, width, height);
    meter.mark(Meter::Steps, "Scene");
    fit(width, height, view.camera);
    mTarget->getViewport(0)->setBackgroundColour(view.background);

    gl::load();
    const auto& look = view.look;
    const int w = static_cast<int>(width), h = static_cast<int>(height), halfW = std::max(1, w / 2), halfH = std::max(1, h / 2);
    const GLuint color = gl::idOf(mColor.get()), depth = gl::idOf(mDepth.get());
    const auto projection = storedProjection(view.camera);
    const Ogre::Matrix4 viewProj = projection * Ogre::Matrix4(view.camera.getViewMatrix());

    int turn = 0;
    const auto linear = [&](int which) -> gl::Texture& { mLinear[which].ensure(w, h, GL_RGBA16F); return mLinear[which]; };

    // Ombre de contact, brume et faisceaux, d'après la profondeur des objets pleins. Rend l'image obtenue.
    const auto settle = [&] {
        meter.mark(Meter::Steps, "Contact shade");
        const float shade = look.get("occlusion");
        if (shade > 0.0f) {
            mShade[0].ensure(halfW, halfH, GL_RG16F);
            mShade[1].ensure(halfW, halfH, GL_RG16F);
            gl::drawInto(mShade[0]);
            if (mShadeProgram.use()) {
                mShadeProgram.read("depthTex", depth).set("invProj", projection.inverse()).set("texel", 1.0f / w, 1.0f / h)
                    .set("reach", look.get("occlusion_size")).set("scale", static_cast<float>(std::abs(projection[1][1])) * h * 0.5f);
                gl::drawScreen();
            }
            gl::drawInto(mShade[1]);
            if (mSoftenProgram.use()) { mSoftenProgram.read("shadeTex", mShade[0].id()); gl::drawScreen(); }
        }

        meter.mark(Meter::Steps, "Beams and mist");
        const Buffers drawn{color, depth, w, h, viewProj.inverse()};
        const GLuint mist = haze ? haze(view, drawn) : 0;
        const bool shines = beams && beams(view, drawn);       // tout ce qui est à demi-taille d'abord
        if (shines) meter.mark(Meter::Steps, "Beams and mist");
        mSettled.ensure(w, h, GL_RGBA16F);
        gl::drawInto(mSettled);
        if (mResolve.use()) {
            mResolve.read("sceneTex", color).read("shadeTex", mShade[1].id()).read("hazeTex", mist).read("depthTex", depth).set("shade", shade).set("hazy", mist ? 1.0f : 0.0f);
            gl::drawScreen();
        }
        if (!shines) return mSettled.id();
        // Les faisceaux s'ajoutent à une copie : posés sur `mSettled`, ils compteraient deux fois là où une passe a manqué.
        gl::drawInto(linear(0));
        if (mCopy.use()) { mCopy.read("imageTex", mSettled.id()); gl::drawScreen(); }
        shine(view, drawn, mLinear[0]);
        return mLinear[0].id();
    };

    // Une lumière flottante n'a pas de profondeur : posée après elle, la brume l'effacerait dès qu'il n'y a rien derrière.
    bool settled = false;
    GLuint light = 0;           // l'image linéaire, d'étape en étape
    {
        const BeforeTransparents split(view.scene, [&] {
            const KeptGlState kept;
            const GLuint solid = settle();
            gl::drawInto(color, w, h);
            if (mBack.use()) { mBack.read("colorTex", solid); gl::drawScreen(); }
            if (afterHaze) afterHaze();
            meter.mark(Meter::Steps, "Scene");
        });
        mTarget->update();
        settled = split.isDone();
    }
    meter.stop(Meter::Objects);
    const KeptGlState kept;
    if (!settled) light = settle();
    else {
        gl::drawInto(linear(0));
        light = mLinear[0].id();
        if (mResolve.use()) { mResolve.read("sceneTex", color).read("shadeTex", 0).read("hazeTex", 0).set("shade", 0.0f).set("hazy", 0.0f); gl::drawScreen(); }
    }
    meter.mark(Meter::Steps, "Lens");

    // Filé de la caméra, seulement si l'image précédente est connue.
    if (view.lens.motionBlur > 0.0f && !history.fresh && mStreak.use()) {
        gl::drawInto(linear(1 - turn));
        mStreak.use();
        mStreak.read("colorTex", light).read("depthTex", depth).set("toBefore", history.viewProj * viewProj.inverse()).set("shutter", view.lens.motionBlur);
        gl::drawScreen();
        turn = 1 - turn;
        light = mLinear[turn].id();
    }
    if (view.lens.aperture > 0.0f && mFocusReady.use()) {
        mReady.ensure(halfW, halfH, GL_RGBA16F);
        mBlurred.ensure(halfW, halfH, GL_RGBA16F);
        gl::drawInto(mReady);
        mFocusReady.use();
        mFocusReady.read("colorTex", light).read("depthTex", depth).set("planes", view.camera.getNearClipDistance(), view.camera.getFarClipDistance())
            .set("focus", view.lens.focus).set("strength", view.lens.aperture * std::min(h, 1080) / 45.0f);
        gl::drawScreen();
        gl::drawInto(mBlurred);
        if (mFocus.use()) { mFocus.read("readyTex", mReady.id()).set("spread", std::max(1.0f, h / 1080.0f)); gl::drawScreen(); }
        gl::drawInto(linear(1 - turn));
        if (mFocusMix.use()) { mFocusMix.read("colorTex", light).read("blurTex", mBlurred.id()); gl::drawScreen(); }
        turn = 1 - turn;
        light = mLinear[turn].id();
    }

    meter.mark(Meter::Steps, "Glow");
    // Halo : l'image réduite de moitié en moitié, puis remontée en se mélangeant.
    for (auto& texture : history.exposure)
        if (texture.ensure(1, 1, GL_R16F, 1, GL_NEAREST)) {
            const float neutral[4] = {1.0f, 0.0f, 0.0f, 1.0f};
            gl::drawInto(texture);
            gl::ClearBufferfv(GL_COLOR, 0, neutral);
        }
    // Couleurs exactes : ni exposition, ni courbe de film ; seul ce qui dépasse le blanc garde un halo.
    const float exact = look.get("exact"), exposure = look.get("exposure") * (1.0f - exact) + exact, threshold = look.get("bloom_threshold");
    // Au-dessus du 1080p, une ou deux réductions de plus : la suite est celle du 1080p, donc le même halo à l'écran.
    const int fine = std::clamp(static_cast<int>(std::lround(std::log2(std::min(w, h) / 1080.0))), 0, kFineLevels);
    int levels = 1;
    while (levels < kGlowLevels + fine && std::min(halfW, halfH) >> levels >= 4) ++levels;
    // Une texture par taille. Une seule texture dont on lisait un niveau en écrivant le voisin était parfois relue de travers
    // par le pilote AMD quand d'autres programmes 3D occupaient la carte : l'image se couvrait de petits carrés.
    for (int level = 0; level < levels; ++level) mGlow[level].ensure(std::max(1, halfW >> level), std::max(1, halfH >> level), GL_RGBA16F);
    const auto reduce = [&] {
        for (int level = 0; level < levels && mDown.use(); ++level) {
            gl::drawInto(mGlow[level]);
            mDown.read("colorTex", level == 0 ? light : mGlow[level - 1].id()).read("exposureTex", history.exposure[history.turn].id())
                .set("first", level == 0 ? 1.0f : 0.0f).set("exposure", exposure).set("threshold", threshold + (std::max(threshold, 1.02f) - threshold) * exact).set("hard", exact);
            gl::drawScreen();
        }
    };
    reduce();
    const float automatic = look.get("auto_exposure");
    if (view.keep || history.fresh) {
        const int next = 1 - history.turn;
        gl::drawInto(history.exposure[next]);
        if (mMeter.use()) {
            mMeter.read("measureTex", mGlow[levels - 1].id()).read("beforeTex", history.exposure[history.turn].id()).set("automatic", automatic)
                .set("speed", history.fresh ? 1.0f : 1.0f - std::exp(-view.dt * 2.5f));
            gl::drawScreen();
            history.turn = next;
            if (history.fresh && automatic > 0.0f) reduce();        // la première image prend sa propre exposition
        }
    }
    GLuint glow = mGlow[levels - 1].id();
    for (int level = levels - 1; level > 0 && mUp.use(); --level) {
        const auto& sharp = mGlow[level - 1];
        mRise[level - 1].ensure(sharp.width(), sharp.height(), GL_RGBA16F);
        gl::drawInto(mRise[level - 1]);
        mUp.read("colorTex", glow).read("sharpTex", sharp.id()).set("part", level <= fine ? 1.0f : 0.35f + 0.6f * look.get("bloom_radius"));
        gl::drawScreen();
        glow = mRise[level - 1].id();
    }

    meter.mark(Meter::Steps, "Film and colors");
    // Courbe de film et couleurs, puis lissage des contours.
    const GLuint table = colorTable(look.table);
    auto mood = moodAt(look.get("mood"));
    const float amount = look.get("mood_amount");
    const auto part = [amount](const auto& neutral, const auto& value) { return neutral + (value - neutral) * amount; };
    mGraded.ensure(w, h, GL_RGB10_A2);
    gl::drawInto(mGraded);
    if (mGrade.use()) {
        mGrade.read("colorTex", light).read("bloomTex", glow).read("exposureTex", history.exposure[history.turn].id()).read("tableTex", table, GL_TEXTURE_3D)
            .set("exposure", exposure).set("bloom", look.get("bloom")).set("aberration", look.get("aberration")).set("vignette", look.get("vignette"))
            .set("aspect", static_cast<float>(w) / h).set("temperature", look.get("temperature")).set("tint", look.get("tint"))
            .set("contrast", look.get("contrast")).set("saturation", look.get("saturation"))
            .set("shadows", part(Ogre::Vector3::ZERO, mood.shadows)).set("mids", part(Ogre::Vector3::UNIT_SCALE, mood.mids)).set("lights", part(Ogre::Vector3::UNIT_SCALE, mood.lights))
            .set("moodContrast", part(1.0f, mood.contrast)).set("moodSaturation", part(1.0f, mood.saturation)).set("fade", part(0.0f, mood.fade))
            .set("tableAmount", table ? look.get("table_amount") : 0.0f).set("tableLow", mTableLow).set("tableHigh", mTableHigh).set("exact", exact);
        gl::drawScreen();
    }
    gl::drawInto(gl::idOf(target.get()), w, h);
    if (mFinish.use()) {
        mFinish.read("imageTex", mGraded.id()).set("smoothing", look.get("antialias")).set("grain", look.get("grain")).set("master", look.get("light")).set("dither", 1.0f - exact)
            .set("seed", std::fmod(std::floor(view.time * 60.0f + 0.5f), 1021.0f));
        gl::drawScreen();
    }
    gl::BindSampler(0, 0);
    glBlendFunc(GL_ONE, GL_ZERO);
    if (view.keep || history.fresh) history.viewProj = viewProj;
    history.fresh = false;
    meter.stop(Meter::Steps);
}

} // namespace bbfx
