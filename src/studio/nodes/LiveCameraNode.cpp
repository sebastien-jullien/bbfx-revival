#include "LiveCameraNode.h"
#include "../ToastSystem.h"
#include "../../core/Animator.h"
#include "../../core/KeptGlState.h"
#include "../../core/Language.h"
#include "../../core/PrimitiveNodes.h"

#include <OgreTextureManager.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <format>
#include <utility>

namespace bbfx {

static constexpr const char* kVideos = "Ogg Theora video (*.ogv;*.ogg)\0*.ogv;*.ogg\0All Files\0*.*\0";
static constexpr const char* kFilm = "resources/pack/video/dancer.ogg";
static constexpr const char *kAny = "any", *kAutomatic = "automatic";

static std::string sizeText(const CameraMode& mode) { return std::format("{} x {}", mode.width, mode.height); }
static std::string rateText(float rate) { return std::format("{:g}", rate); }

LiveCameraNode::LiveCameraNode(const std::string& name) : AnimationNode(name) {
    static int sCount = 0;
    mName = "Camera/" + std::to_string(++sCount) + "/" + getName();
    NodeSettings settings(*this, mSpec);
    settings.choice("camera", "Camera", kAny, {kAny}, "Camera of this PC to show. Any: the first one found")
        .choice("size", "Size", kAutomatic, {kAutomatic}, "Among the sizes this camera offers. Automatic: 1280 x 720, or the nearest")
        .choice("rate", "Pictures per second", kAutomatic, {kAutomatic}, "Among the rates this camera offers. Automatic: 30, or the nearest")
        .toggle("mirror", "Mirror", true, "Left and right swapped, like in front of a mirror")
        .number("zoom", "Zoom", 1.0f, 1.0f, 8.0f, "Closer to a part of the picture")
        .number("x", "X", 0.0f, -1.0f, 1.0f, "Moves the frame across, in the part the zoom leaves out")
        .number("y", "Y", 0.0f, -1.0f, 1.0f, "Moves the frame up, in the part the zoom leaves out")
        .number("rotation", "Rotation", 0.0f, -180.0f, 180.0f, "Turns the picture, in degrees. It always fills its frame")
        .number("light", "Light", 1.0f, 0.0f, 4.0f, "Brightness of the picture")
        .number("contrast", "Contrast", 1.0f, 0.0f, 3.0f)
        .number("colors", "Colors", 1.0f, 0.0f, 2.0f, "0: black and white")
        .number("freeze", "Freeze", 0.0f, 0.0f, 1.0f, "0.5 or more: the picture stays still")
        .number("delay", "Delay", 0.0f, 0.0f, 2.0f, "Shows the past, in seconds");
    for (const char* open : {"camera", "size", "rate"}) mSpec.getParam(open)->open = true;
    ParamDef film;
    film.name = "film"; film.label = "Film instead"; film.type = ParamType::STRING;
    film.stringVal = kFilm; film.fileFilter = kVideos;
    film.tooltip = "Ogg Theora video that plays while no camera films, and during an export. Empty: black";
    mSpec.addParam(film);
    settings.number("film_beats", "Film length in beats", 16.0f, 0.0f, 64.0f, "The film lasts this many beats, at any tempo. 0: its own length");
    const auto readOnly = [this](const char* param, const char* label, const std::string& value, const char* tip) {
        ParamDef def;
        def.name = param; def.label = label; def.type = ParamType::STRING;
        def.stringVal = value; def.readOnly = true; def.tooltip = tip;
        mSpec.addParam(def);
    };
    readOnly("state", "State", "", "What this node shows now.");
    readOnly("texture_out", "Texture (out)", mName, "The picture, for the nodes linked to this one.");
    setParamSpec(&mSpec);
    mTexture.ensure(mName, 1280, 720);          // le nom annoncé existe tout de suite
    for (const auto& [port, tip] : {std::pair{"texture_ready", "1 while there is a picture."}, std::pair{"playing", "1 while the camera films."}, std::pair{"film_playing", "1 while a film plays in place of the camera."},
                                    std::pair{"brightness", "Average brightness of the picture, from 0 to 1."}}) {
        addOutput(new AnimationPort(port, 0.0f));
        setPortTooltip(port, tip);
    }
}

LiveCameraNode::~LiveCameraNode() { cleanup(); }

bool LiveCameraNode::isAnyLive() {
    return std::ranges::any_of(Animator::instance()->nodesOf<LiveCameraNode>(), [](const auto* node) { return node->mShowing == Showing::Camera; });
}

void LiveCameraNode::cleanup() {
    mFirst.release();
    mColours.release();
    mProgram.release();
    if (mBuffer) gl::DeleteBuffers(1, &mBuffer);
    mBuffer = 0;
    mOpening.cancel();
    mClip.reset();
    mFilm.clear();
    mPast.clear();
    mSent.reset();
    mTexture.release();
    mWidth = mHeight = 0;
    mDrawn = {};
}

void LiveCameraNode::offer() {
    auto& cameras = Cameras::instance();
    const auto& chosen = mSpec.getParam("camera")->stringVal;
    const auto key = chosen + "|" + mSpec.getParam("size")->stringVal;
    if (cameras.getListing() == mListing && key == mOffered) return;
    mListing = cameras.getListing();
    mOffered = key;
    const auto found = cameras.list();
    const auto give = [this](const char* name, std::vector<std::string> choices) {
        auto* param = mSpec.getParam(name);
        // Un projet venu d'un autre PC garde la caméra qu'il nomme.
        if (std::ranges::find(choices, param->stringVal) == choices.end()) choices.push_back(param->stringVal);
        param->choices = std::move(choices);
    };
    std::vector<std::string> names{kAny}, sizes{kAutomatic}, rates{kAutomatic};
    for (const auto& one : found) names.push_back(one.name);
    const auto info = chosen == kAny ? found.begin() : std::ranges::find(found, chosen, &CameraInfo::name);
    if (info != found.end()) {
        auto modes = info->modes;
        std::ranges::sort(modes, [](const auto& a, const auto& b) { return a.width != b.width ? a.width > b.width : a.height != b.height ? a.height > b.height : a.rate > b.rate; });
        const auto add = [](std::vector<std::string>& into, std::string text) { if (std::ranges::find(into, text) == into.end()) into.push_back(std::move(text)); };
        const auto& size = mSpec.getParam("size")->stringVal;
        for (const auto& mode : modes) add(sizes, sizeText(mode));
        const bool known = std::ranges::find(sizes, size) != sizes.end() && size != kAutomatic;
        std::ranges::sort(modes, std::greater{}, &CameraMode::rate);
        for (const auto& mode : modes) if (!known || sizeText(mode) == size) add(rates, rateText(mode.rate));
    }
    give("camera", std::move(names));
    give("size", std::move(sizes));
    give("rate", std::move(rates));
}

CameraMode LiveCameraNode::asked() const {
    CameraMode mode;
    if (const auto& size = mSpec.getParam("size")->stringVal; std::sscanf(size.c_str(), "%d x %d", &mode.width, &mode.height) != 2) mode.width = mode.height = 0;
    if (const auto& rate = mSpec.getParam("rate")->stringVal; std::sscanf(rate.c_str(), "%f", &mode.rate) != 1) mode.rate = 0.0f;
    return mode;
}

void LiveCameraNode::restartAt(double seconds) {
    mFilmTime = seconds;
    // Arrêté à la main, le film garde son image ; arrêté par un lien, il la reprend au départ de la partie.
    auto* animator = Animator::instance();
    mFilmSet = animator && animator->getSourcePorts(getInputs().at("freeze")).empty();
}

LiveCameraNode::Picture LiveCameraNode::choose(const std::shared_ptr<CameraFeed>& feed) {
    auto newest = feed ? feed->latest() : nullptr;
    if (!newest) {      // pendant une relecture ou un export, l'image arrêtée du direct attend son retour
        if (const auto* time = RootTimeNode::instance(); !time || time->getFixedStep() <= 0.0f) mPast.clear();
        return nullptr;
    }
    const bool still = in("freeze") >= 0.5f && !mPast.empty();
    if (!still) {
        if (mPast.empty() || mPast.back() != newest) mPast.push_back(std::move(newest));
        const float delay = in("delay");
        mUntil = Cameras::now() - (std::isfinite(delay) ? std::clamp(delay, 0.0f, 2.0f) : 0.0f);
    }
    // La plus récente de celles qui sont assez vieilles ; faute de passé, la plus ancienne.
    while (mPast.size() > 1 && mPast[1]->at <= mUntil) mPast.pop_front();
    return mPast.front();
}

bool LiveCameraNode::playFilm(float dt) {
    if (const auto& wanted = mSpec.getParam("film")->stringVal; wanted != mFilm) {
        mFilm = wanted;
        mOpening.cancel();
        if (wanted.empty()) {
            mClip.reset();
            setErrorText("");
        } else mOpening.start(wanted);
    }
    if (mOpening.isActive()) {
        try {
            if (auto clip = mOpening.take(getName())) {
                mClip = std::move(clip);
                mClip->setLoop(true);
                mClip->play();
            }
            setErrorText("");
        } catch (const std::exception& e) {
            mClip.reset();
            setErrorText(e.what());
        }
    }
    if (!mClip) return false;
    const auto* time = RootTimeNode::instance();
    const double length = std::max(static_cast<double>(mClip->getDuration()), 1e-3), beats = std::clamp(in("film_beats"), 0.0f, 1024.0f);
    if (const bool set = std::exchange(mFilmSet, true); in("freeze") < 0.5f || !set) {
        mFilmTime += dt;
        mFilmAt = beats > 0.0 && time ? time->getExactBeat() / beats * length : mFilmTime;
    }
    const double at = std::fmod(mFilmAt - std::clamp(in("delay"), 0.0f, 2.0f), length);
    mClip->place(at < 0.0 ? at + length : at, false);
    mClip->frameUpdate(dt);
    return true;
}

void LiveCameraNode::send(const CameraPicture& picture) {
    const double start = Cameras::now();
    // Les octets partent dans un tampon neuf : la carte les prend quand elle veut, on ne l'attend pas.
    if (!mBuffer) gl::GenBuffers(1, &mBuffer);
    mFirst.ensure(picture.width, picture.height, GL_R8);
    mColours.ensure(picture.width / 2, picture.height / 2, GL_RG8);
    gl::BindBuffer(GL_PIXEL_UNPACK_BUFFER, mBuffer);
    gl::BufferData(GL_PIXEL_UNPACK_BUFFER, static_cast<GLsizeiptr>(picture.bytes.size()), picture.bytes.data(), GL_STREAM_DRAW);
    GLint alignment = 4;
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &alignment);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glBindTexture(GL_TEXTURE_2D, mFirst.id());
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, picture.width, picture.height, GL_RED, GL_UNSIGNED_BYTE, nullptr);
    glBindTexture(GL_TEXTURE_2D, mColours.id());
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, picture.width / 2, picture.height / 2, GL_RG, GL_UNSIGNED_BYTE,
                    reinterpret_cast<const void*>(static_cast<std::size_t>(picture.width) * picture.height));
    glPixelStorei(GL_UNPACK_ALIGNMENT, alignment);
    gl::BindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
    mLag = Cameras::now() - picture.at;
    mSendMs = (Cameras::now() - start) * 1000.0;
}

void LiveCameraNode::draw(const void* picture, int width, int height, bool fresh) {
    const auto safe = [this](const char* name, float low, float high, float usual) { const float v = in(name); return std::isfinite(v) ? std::clamp(v, low, high) : usual; };
    const Drawn wanted{picture, safe("x", -1.0f, 1.0f, 0.0f), safe("y", -1.0f, 1.0f, 0.0f), safe("zoom", 1.0f, 64.0f, 1.0f), safe("rotation", -3600.0f, 3600.0f, 0.0f) * 0.01745329f,
                       safe("light", 0.0f, 16.0f, 1.0f), safe("contrast", 0.0f, 16.0f, 1.0f), safe("colors", 0.0f, 8.0f, 1.0f), mSpec.getParam("mirror")->boolVal ? 1.0f : 0.0f};
    if (width != mWidth || height != mHeight) {
        mTexture.ensure(mName, static_cast<unsigned>(width), static_cast<unsigned>(height));
        mWidth = width;
        mHeight = height;
        fresh = true;
    }
    if (!fresh && wanted == mDrawn) return;
    mDrawn = wanted;
    const bool camera = mShowing == Showing::Camera;
    gl::drawInto(gl::idOf(mTexture.get()), width, height);
    if (!picture) {
        glDisable(GL_SCISSOR_TEST);
        static constexpr float kBlack[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        gl::ClearBufferfv(GL_COLOR, 0, kBlack);
        return;
    }
    if (!mProgram.use()) return;
    if (camera) mProgram.read("firstTex", mFirst.id()).read("coloursTex", mColours.id());
    else {
        const auto film = Ogre::TextureManager::getSingleton().getByName(mClip->getTextureName(), Ogre::RGN_DEFAULT);
        if (!film) return;
        mProgram.read("firstTex", gl::idOf(film)).read("coloursTex", gl::idOf(film));
    }
    mProgram.set("source", Ogre::Vector4(camera ? 1.0f : 0.0f, camera && mSent->wide ? 1.0f : 0.0f, camera && mSent->full ? 1.0f : 0.0f, 0.0f))
        .set("size", static_cast<float>(width), static_cast<float>(height))
        .set("frame", Ogre::Vector4(wanted.x, wanted.y, wanted.zoom, wanted.turn))
        .set("tone", Ogre::Vector4(wanted.light, wanted.contrast, wanted.colors, wanted.mirror));
    gl::drawScreen();
}

/// Dit dans l'Inspecteur ce qui est montré, et prévient quand une caméra se perd ou revient.
void LiveCameraNode::tell(const std::shared_ptr<CameraFeed>& feed, bool offline) {
    auto& cameras = Cameras::instance();
    const auto state = feed ? feed->getState() : CameraFeed::State::Off;
    auto& toasts = ToastSystem::instance();
    const bool gone = state == CameraFeed::State::Lost || state == CameraFeed::State::Failed;
    // Sans aucune caméra, personne ne demande d'accord : le film se dit quand même.
    const bool none = cameras.isListed() && cameras.list().empty();
    if (!offline && none && mShowing == Showing::Film && !std::exchange(mToldFilm, true)) toasts.toast(tr("No camera: a film plays in its place"), ToastSeverity::Info, 6.0f);
    if (!offline && cameras.isAllowed() && cameras.isListed()) {
        if (mSaid == CameraFeed::State::Live && gone) toasts.toast(trWith("Camera \"{}\" no longer answers: its last picture stays", feed->getName()), ToastSeverity::Warning, 6.0f);
        if (mSaid == CameraFeed::State::Lost && state == CameraFeed::State::Live && mShowing == Showing::Camera) toasts.toast(trWith("Camera \"{}\" is back", feed->getName()), ToastSeverity::Info, 4.0f);
        if (mShowing == Showing::Film && (!feed || gone) && !std::exchange(mToldFilm, true)) toasts.toast(tr("No camera: a film plays in its place"), ToastSeverity::Info, 6.0f);
        if (state == CameraFeed::State::Live) mSaid = state;
        else if (gone && mSaid == CameraFeed::State::Live) mSaid = CameraFeed::State::Lost;
    } else mSaid = CameraFeed::State::Off;

    if (mTelling++ % 15) return;                // quatre fois par seconde suffisent à un texte
    auto& text = mSpec.getParam("state")->stringVal;
    if (mShowing == Showing::Camera) {
        const auto mode = feed->getMode();
        const auto wanted = asked();
        text = trWith("{}, {} x {}, {} pictures per second", feed->getName(), mode.width, mode.height, rateText(mode.rate));
        if ((wanted.width && (wanted.width != mode.width || wanted.height != mode.height)) || (wanted.rate > 0.0f && mode.rate > 0.0f && std::abs(wanted.rate - mode.rate) > 0.5f))
            text = trWith("{}: the nearest to what is asked", text);
        if (gone) text = trWith("{}: no longer answers, its last picture stays", feed->getName());
        return;
    }
    if (offline) text = tr("A film plays in place of the camera during an export");
    else if (none) text = tr("No camera: a film plays in its place");
    else if (!cameras.isAllowed()) text = tr("The camera is off: a film plays in its place");
    else if (state == CameraFeed::State::Failed) text = trWith("{} does not open: {}", feed->getName(), feed->getWhy());
    else if (state == CameraFeed::State::Lost) text = trWith("{} is not plugged in: a film plays in its place", feed->getName());
    else if (state == CameraFeed::State::Opening || !cameras.isListed()) text = tr("The camera is turning on");
    else text = tr("No camera: a film plays in its place");
}

void LiveCameraNode::update() {
    const auto* time = RootTimeNode::instance();
    const float passed = time ? time->getOutputs().at("dt")->getValue() : 0.0f, dt = std::isfinite(passed) ? std::clamp(passed, 0.0f, 0.25f) : 0.0f;
    // Un export se calcule image par image : une caméra ne peut pas suivre, et personne n'y est filmé à son insu.
    const bool offline = time && time->getFixedStep() > 0.0f;
    std::shared_ptr<CameraFeed> feed;
    if (!offline) {
        const auto& name = mSpec.getParam("camera")->stringVal;
        feed = Cameras::instance().want(name == kAny ? std::string() : name, asked());
        offer();
    }
    const auto picture = choose(feed);
    const KeptGlState kept;
    gl::load();
    if (picture) {
        const bool fresh = picture != mSent || mShowing != Showing::Camera;
        if (picture != mSent) send(*picture);
        mSent = picture;
        mShowing = Showing::Camera;
        draw(picture.get(), picture->width, picture->height, fresh);
    } else {
        mSent.reset();
        const bool film = playFilm(dt), fresh = mShowing != (film ? Showing::Film : Showing::Nothing) || (film && mClip->isFrameReady());
        mShowing = film ? Showing::Film : Showing::Nothing;
        draw(film ? mClip.get() : nullptr, film ? mClip->getWidth() : std::max(mWidth, 2), film ? mClip->getHeight() : std::max(mHeight, 2), fresh);
    }
    const auto give = [this](const char* name, float value) { mOutputs.at(name)->setValue(value); };
    give("texture_ready", mShowing == Showing::Nothing ? 0.0f : 1.0f);
    give("playing", mShowing == Showing::Camera ? 1.0f : 0.0f);
    give("film_playing", mShowing == Showing::Film ? 1.0f : 0.0f);
    float brightness = 0.0f;
    if (picture) brightness = picture->mean;
    else if (mShowing == Showing::Film) {
        const auto& mean = mClip->getMeanColor();
        brightness = 0.2126f * mean[0] + 0.7152f * mean[1] + 0.0722f * mean[2];
    }
    give("brightness", brightness);
    tell(feed, offline);
    if (offline) glFlush();                     // comme les fluides et les grains (REL-215)
}

} // namespace bbfx
