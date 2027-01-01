#include "TheoraClipNode.h"
#include "../core/LeftRunning.h"
#include "../core/Preload.h"
#include "../core/PrimitiveNodes.h"

#include <OgreTextureManager.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace bbfx {

static constexpr const char* kVideos = "Ogg Theora video (*.ogv;*.ogg)\0*.ogv;*.ogg\0All Files\0*.*\0";
static const std::vector<std::string> kGrid = {"none", "1/4", "1/2", "1", "2", "4", "8"};
static constexpr double kGridBeats[] = {0.0, 0.25, 0.5, 1.0, 2.0, 4.0, 8.0};
static constexpr double kJustPassed = 0.15;      // temps : un peu plus qu'une image
static const std::vector<std::string> kKeys = {"none", "color", "dark", "light"};
static const std::vector<std::string> kScreens = {"none", "tube", "diodes"};

static int placeIn(const std::vector<std::string>& choices, const std::string& value) {
    return static_cast<int>(std::max<std::ptrdiff_t>(std::find(choices.begin(), choices.end(), value) - choices.begin(), 0) % static_cast<std::ptrdiff_t>(choices.size()));
}

TheoraClipNode::TheoraClipNode(const std::string& filename) : TheoraClipNode("TheoraClipNode", filename) {}

TheoraClipNode::TheoraClipNode(const std::string& name, const std::string& filename) : AnimationNode(name) {
    open(filename);

    for (const auto& [port, value] : {std::pair{"dt", 0.016f}, std::pair{"time_control", 0.0f}, std::pair{"play", 1.0f},
                                      std::pair{"loop", 1.0f}, std::pair{"speed", 1.0f}, std::pair{"reverse", 0.0f}})
        addInput(new AnimationPort(port, value));
    for (const char* port : {"playing", "frame_ready", "material_ready", "color.r", "color.g", "color.b", "brightness"})
        addOutput(new AnimationPort(port, 0.0f));

    const auto readOnly = [this](const char* port, const char* label, const std::string& value, const char* tip) {
        ParamDef def;
        def.name = port; def.label = label; def.type = ParamType::STRING;
        def.stringVal = value; def.readOnly = true; def.tooltip = tip;
        mSpec.addParam(def);
    };
    const auto file = [this](const char* param, const char* label, const std::string& value, const char* tip) {
        ParamDef def;
        def.name = param; def.label = label; def.type = ParamType::STRING;
        def.stringVal = value; def.fileFilter = kVideos; def.tooltip = tip;
        mSpec.addParam(def);
    };
    readOnly("material_out", "Material (out)", mClip ? mClip->getMaterialName() : std::string(), "Material that shows the video, for the nodes linked to it.");
    readOnly("texture_out", "Texture (out)", mClip ? mClip->getTextureName() : std::string(), "Picture of the video, for the nodes linked to it.");
    file("filename", "Video file", filename, "Ogg Theora video to play (.ogv or .ogg). Drop any other video on the window to convert it.");
    NodeSettings(*this, mSpec)
        .number("beats", "Length in beats", 0.0f, 0.0f, 64.0f, "The video lasts this many beats, at any tempo. 0: its own length")
        .choice("quantize", "Gestures wait for", "1", kGrid, "Jump, Repeat and Reverse start on the next beat, half beat... none: at once")
        .input("jump", 0.0f, "Every rise jumps to the place given by jump_to")
        .number("jump_to", "Jump to", 0.0f, 0.0f, 1.0f, "Place in the video, from its start to its end")
        .input("repeat", 0.0f, "While it is 0.5 or more, the same piece plays again and again")
        .number("repeat_beats", "Repeat length", 0.5f, 0.0625f, 8.0f, "Length of the piece, in beats")
        .choice("key", "Make transparent", "none", kKeys, "A color, the dark parts, or the light parts")
        .color("key_color", "Color to remove", Ogre::ColourValue(0.0f, 1.0f, 0.0f))
        .number("key_reach", "Reach", 0.25f, 0.0f, 1.0f, "How much is removed")
        .number("key_soft", "Softness", 0.1f, 0.0f, 0.5f, "Of the edges")
        .choice("screen", "Screen", "none", kScreens, "Tube: an old television. Diodes: a wall of lights")
        .number("screen_lines", "Screen lines", 120.0f, 16.0f, 1080.0f, "Rows of the screen")
        .number("screen_strength", "Screen strength", 1.0f, 0.0f, 1.0f);
    file("reverse_filename", "Reverse file", "", "Optional: the same video with its frames in reverse order. Without it, playing backwards costs a little more.");
    setParamSpec(&mSpec);
    mKeyColor = std::make_unique<ColorSetting>(*this, mSpec, "key_color");

    setPortTooltip("dt", "Time of the frame, given by the clock.");
    setPortTooltip("time_control", "Jumps to this position, in seconds, each time the value changes.");
    setPortTooltip("play", "0.5 or more plays (default), less pauses.");
    setPortTooltip("loop", "0.5 or more loops the video (default), less plays it once.");
    setPortTooltip("speed", "Playback rate (default 1). 0 pauses, 2 plays twice as fast.");
    setPortTooltip("reverse", "0.5 or more plays backwards from the picture on screen.");
    setPortTooltip("playing", "1 while the video plays.");
    setPortTooltip("frame_ready", "1 each time a new picture is shown.");
    setPortTooltip("material_ready", "1 while the video plays.");
    for (const char* port : {"color.r", "color.g", "color.b"}) setPortTooltip(port, "Average color of the picture: link it to a light.");
    setPortTooltip("brightness", "Average brightness of the picture, from 0 to 1.");
}

TheoraClipNode::~TheoraClipNode() { leaveRunning(mTwin); }

void TheoraClipNode::open(const std::string& filename) {
    mLoadedFile = filename;
    if (mClip && mClip->getFilename() == filename) {     // revenu à la vidéo montrée avant que l'autre arrive
        mOpening.cancel();
        setErrorText("");
        return;
    }
    mOpening.start(filename);
    receive();
}

void TheoraClipNode::receive() {
    if (!mOpening.isActive()) return;
    std::unique_ptr<TheoraClip> clip;
    // Vidéo absente, vide ou abîmée : le nœud existe, ses sorties restent à zéro et il
    // affiche la cause (OBJ-353-132).
    try {
        clip = mOpening.take(getName());        // nom du nœud : ressources OGRE uniques
        if (!clip) return;
        setErrorText("");
    } catch (const std::exception& e) {
        setErrorText(e.what());
    }
    mLook.reset();
    mClip = std::move(clip);
    mLastPlay = mWasLocked = mRepeating = mBackwards = mOver = false;
    mJump = mRepeat = mTurn = {};
    mLoadedReverseFile.clear();
    leaveRunning(mTwin);
    mLastTimeControl = -1.0f;
}

bool TheoraClipNode::Gesture::due(bool on, double beat, double before, double grid, double& at) {
    if (on && !wanted) waiting = true;
    wanted = on;
    if (!waiting) return false;
    if (grid <= 0.0) at = beat;
    else {
        at = std::floor(beat / grid) * grid;
        // Après un retour en arrière, ce temps n'a peut-être pas été joué : le geste part alors d'ici.
        if (before < 0.0) at = beat - at > kJustPassed ? beat : at;
        // Juste sur un temps, ou un temps franchi depuis l'image d'avant.
        else if (std::floor(before / grid) * grid >= at && beat - at > 1e-6) return false;
    }
    waiting = false;
    return true;
}

/// Position de la vidéo d'après le temps en cours, gestes compris.
void TheoraClipNode::follow(double beat, double secondsPerBeat, bool locked) {
    const auto in = [this](const char* port) { return getInputs().at(port)->getValue(); };
    const double duration = mClip->getDuration();
    const auto within = [duration](double t) { t = std::fmod(t, duration); return t < 0.0 ? t + duration : t; };

    const bool playing = in("play") >= 0.5f, back = beat < mBeatBefore - 1e-6;
    mOver = false;
    // Retour en arrière sur la ligne de temps : la vidéo se recale sur le début du morceau.
    if (locked && (!mWasLocked || back)) {
        mFromBeat = mFromTime = 0.0;
        mBackwards = mRepeating = false;
        mRepeat = {};                       // un « Répéter » encore tenu reprend
        mBeatBefore = beat - 1e-9;
    }
    // Un retour de boucle vaut le passage d'un temps : ce qui l'attendait part là, jamais un tour plus tard.
    if (back) {
        mBeatBefore = -1.0;
        if (mRepeating) mRepeatBeat = beat;
    }
    if (locked && mWasLocked && secondsPerBeat != mPace) {      // durée ou vitesse changée : on repart de l'image montrée
        mFromTime = placeAtBeat(beat, mPace);
        mFromBeat = beat;
    }
    mWasLocked = locked;
    mPace = secondsPerBeat;
    if (!locked) { mFromBeat = beat; mFromTime = mClip->getTime(); }

    const double grid = kGridBeats[placeIn(kGrid, mSpec.getParam("quantize")->stringVal)];
    double at = beat;
    if (mJump.due(in("jump") >= 0.5f, beat, mBeatBefore, grid, at)) {
        mFromBeat = at;
        mFromTime = std::clamp(in("jump_to"), 0.0f, 1.0f) * duration;
        // « Répéter » tenu : c'est l'endroit où l'on arrive qui se répète.
        mRepeatBeat = at;
        mRepeatTime = mFromTime;
        if (!locked) {
            mClip->setTime(static_cast<float>(mFromTime + (beat - at) * secondsPerBeat));
            if (playing) mClip->resume();       // une vidéo arrivée au bout repart de là
        }
    }
    const bool backwards = in("reverse") >= 0.5f;
    if (backwards == mBackwards) mTurn = {};
    else if (mTurn.due(true, beat, mBeatBefore, grid, at)) {
        mFromTime = placeAtBeat(at, secondsPerBeat);
        mFromBeat = at;
        mBackwards = backwards;
        if (!locked) {
            mClip->setReverse(backwards);
            if (playing) mClip->resume();
        }
    }

    const bool repeat = in("repeat") >= 0.5f;
    if (mRepeat.due(repeat, beat, mBeatBefore, grid, at)) {
        mRepeating = true;
        mRepeatBeat = at;
        mRepeatTime = placeAtBeat(at, secondsPerBeat);
    }
    if (!repeat && mRepeating) {
        mRepeating = false;
        // La vidéo reprend là où elle en serait sans la répétition.
        if (!locked && playing) mClip->setTime(static_cast<float>(within(mRepeatTime + (mBackwards ? -1.0 : 1.0) * (beat - mRepeatBeat) * secondsPerBeat)));
    }

    if (mRepeating) {
        if (playing) {
            const double piece = std::max(static_cast<double>(in("repeat_beats")), 0.0625);
            const double t = mRepeatTime + (mBackwards ? -1.0 : 1.0) * std::fmod(beat - mRepeatBeat, piece) * secondsPerBeat;
            mClip->place(within(t), mBackwards);
        }
    } else if (locked) {
        const double t = placeAtBeat(beat, secondsPerBeat);
        const bool loop = in("loop") >= 0.5f;
        mOver = !loop && (t < 0.0 || t >= duration);
        mClip->place(loop ? within(t) : std::clamp(t, 0.0, duration), mBackwards);
    }
    mBeatBefore = beat;
}

void TheoraClipNode::showPicture() {
    const auto in = [this](const char* port) { return getInputs().at(port)->getValue(); };
    PictureLook::Setting wanted;
    wanted.key = placeIn(kKeys, mSpec.getParam("key")->stringVal);
    const auto color = mKeyColor->read();
    wanted.color = Ogre::Vector3(color.r, color.g, color.b);
    wanted.reach = in("key_reach");
    wanted.soft = in("key_soft");
    wanted.screen = placeIn(kScreens, mSpec.getParam("screen")->stringVal);
    wanted.lines = in("screen_lines");
    wanted.strength = in("screen_strength");

    auto &material = mSpec.getParam("material_out")->stringVal, &texture = mSpec.getParam("texture_out")->stringVal;
    if (wanted.isPlain()) {
        mLook.reset();
        material = mClip->getMaterialName();
        texture = mClip->getTextureName();
        return;
    }
    const bool fresh = !mLook;
    if (fresh) mLook = std::make_unique<PictureLook>(mClip->getTextureName());
    // Un écran cathodique vit même quand l'image ne change pas.
    if (fresh || mClip->isFrameReady() || !(wanted == mLooked) || wanted.screen == PictureLook::kTube) {
        const auto* time = RootTimeNode::instance();
        const auto source = Ogre::TextureManager::getSingleton().getByName(mClip->getTextureName(), Ogre::RGN_DEFAULT);
        if (source) mLook->draw(source, wanted, time ? std::fmod(time->getTotalTime(), 1000.0f) : 0.0f);
        mLooked = wanted;
    }
    material = mLook->getMaterialName();
    texture = mLook->getTextureName();
}

void TheoraClipNode::restartAt(double seconds) {
    if (!mClip) return;
    const auto in = [this](const char* port) { return getInputs().at(port)->getValue(); };
    mWasLocked = mRepeating = mBackwards = mOver = false;       // calée sur le tempo, elle se recale d'elle-même
    mJump = mRepeat = mTurn = {};
    const auto* time = RootTimeNode::instance();
    mBeatBefore = time ? time->getExactBeat() : 0.0;            // un geste attend le même temps à chaque export
    if (mSliced) return;            // sa place vient du découpeur
    mClip->setReverse(false);
    const double duration = mClip->getDuration(), place = seconds * std::max(0.0f, in("speed"));
    if (duration <= 0.0) return;
    // Sans boucle, une vidéo plus courte est déjà finie ; sinon elle repart, même arrêtée au bout en direct.
    const bool over = in("beats") <= 0.0f && in("loop") < 0.5f && place >= duration;
    mClip->setTime(static_cast<float>(over ? duration : std::fmod(place, duration)));
    mLastPlay = in("play") >= 0.5f;
    if (mLastPlay && !over) mClip->resume();
    else mClip->pause();
}

void TheoraClipNode::update() {
    if (const auto& wanted = mSpec.getParam("filename")->stringVal; wanted != mLoadedFile) open(wanted);
    receive();
    if (!mClip) {   // en erreur : sorties à zéro, aucune image
        for (const auto& [name, port] : getOutputs()) port->setValue(0.0f);
        mSpec.getParam("material_out")->stringVal.clear();
        mSpec.getParam("texture_out")->stringVal.clear();
        return;
    }
    const auto in = [this](const char* port) { return getInputs().at(port)->getValue(); };
    const auto out = [this](const char* port, float value) { getOutputs().at(port)->setValue(value); };

    const bool loop = in("loop") >= 0.5f, play = in("play") >= 0.5f;
    mClip->setLoop(loop);
    // Au changement seulement : une vidéo finie, sans boucle, ne repart pas d'elle-même.
    if (play != mLastPlay) play ? mClip->play() : mClip->pause();
    else if (play && loop && !mLastLoop) mClip->resume();
    mLastPlay = play;
    mLastLoop = loop;

    if (const auto& twin = mSpec.getParam("reverse_filename")->stringVal; twin != mLoadedReverseFile) {
        mLoadedReverseFile = twin;
        leaveRunning(mTwin);
        mClip->setTwin(nullptr);
        setErrorText("");
        if (!twin.empty()) mTwin = std::async(std::launch::async, [twin] { return TheoraClip::openFile(twin); });
    }
    if (mTwin.valid()) {
        if (auto& preload = Preload::instance(); preload.isAtOnce() || isOver(mTwin)) {
            try { mClip->setTwin(mTwin.get().reader); }
            catch (const std::exception& e) { setErrorText(e.what()); }
        } else preload.noteWaiting();
    }
    const float position = std::max(0.0f, in("time_control"));
    if (std::abs(position - mLastTimeControl) > 0.001f) {
        mClip->setTime(position);
        if (play) mClip->resume();
        mLastTimeControl = position;
    }

    const float speed = std::max(0.0f, in("speed")), beats = std::max(0.0f, in("beats"));
    mClip->setTargetSpeed(speed);
    const auto* time = RootTimeNode::instance();
    const bool sliced = std::exchange(mSliced, false), locked = beats > 0.0f && time && !sliced;
    if (play || !locked) {
        const double perBeat = locked ? static_cast<double>(mClip->getDuration()) / beats * speed : 60.0 / std::max(time ? time->getBPM() : 120.0f, 1.0f) * speed;
        follow(time ? time->getExactBeat() : 0.0, perBeat, locked);
    }
    mClip->frameUpdate(in("dt"));
    showPicture();

    out("playing", mClip->isPlaying() && !mOver);
    out("frame_ready", mClip->isFrameReady());
    out("material_ready", mClip->isPlaying() && !mOver);
    const auto& mean = mClip->getMeanColor();
    out("color.r", mean[0]);
    out("color.g", mean[1]);
    out("color.b", mean[2]);
    out("brightness", 0.2126f * mean[0] + 0.7152f * mean[1] + 0.0722f * mean[2]);
}

} // namespace bbfx
