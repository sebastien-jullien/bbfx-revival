#include "VideoLibraryNode.h"
#include "../../core/PrimitiveNodes.h"
#include "../../core/WrittenList.h"
#include <iostream>
#include <utility>
#include <algorithm>
#include <cmath>

namespace bbfx {

VideoLibraryNode::VideoLibraryNode(const std::string& name)
    : AnimationNode(name)
{
    ParamDef clipsDef;
    clipsDef.name = "clips"; clipsDef.label = "Clips (CSV)";
    clipsDef.type = ParamType::STRING; clipsDef.stringVal = "";
    mSpec.addParam(clipsDef);

    ParamDef pmDef;
    pmDef.name = "play_mode"; pmDef.label = "Play Mode";
    pmDef.type = ParamType::ENUM;
    pmDef.stringVal = "loop";
    pmDef.choices = {"loop", "once", "ping_pong"};
    mSpec.addParam(pmDef);

    ParamDef bpmDef;
    bpmDef.name = "bpm_sync"; bpmDef.label = "BPM Sync";
    bpmDef.type = ParamType::BOOL; bpmDef.boolVal = false;
    mSpec.addParam(bpmDef);

    // M4 — param `volume` retiré : TheoraClip décode de la VIDÉO seule (Theora),
    // il n'existe aucun pipeline audio (Ogg/Vorbis) ni mixer dans le moteur. Un
    // contrôle de volume ne pouvait donc rien piloter → on ne propose pas un
    // contrôle non fonctionnel. (Réintroduire avec un vrai décodage audio = feature
    // majeure à planifier en roadmap si souhaité.)

    ParamDef nameMir;
    nameMir.name = "current_name"; nameMir.label = "Current";
    nameMir.type = ParamType::STRING; nameMir.stringVal = "";
    nameMir.readOnly = true;
    mSpec.addParam(nameMir);

    ParamDef matMir;
    matMir.name = "material_out"; matMir.label = "Material (out)";
    matMir.type = ParamType::STRING; matMir.stringVal = "";
    matMir.readOnly = true;
    matMir.tooltip = "Read-only: live material name from the currently-selected library clip.";
    mSpec.addParam(matMir);
    matMir.name = "texture_out"; matMir.label = "Texture (out)";
    matMir.tooltip = "Picture of the video on screen, for the nodes linked to this one.";
    mSpec.addParam(matMir);

    setParamSpec(&mSpec);

    addInput(new AnimationPort("dt",         1.0f / 60.0f));
    addInput(new AnimationPort("index",      0.0f));
    addInput(new AnimationPort("next",       0.0f));
    addInput(new AnimationPort("prev",       0.0f));
    addInput(new AnimationPort("goto_index", -1.0f));
    addInput(new AnimationPort("play",       0.0f));
    addInput(new AnimationPort("pause",      0.0f));
    addInput(new AnimationPort("stop",       0.0f));
    addInput(new AnimationPort("seek",       -1.0f));

    addOutput(new AnimationPort("material_ready", 0.0f));
    addOutput(new AnimationPort("time",           0.0f));
    addOutput(new AnimationPort("progress",       0.0f));
    addOutput(new AnimationPort("current_index",  0.0f));
    addOutput(new AnimationPort("duration",       0.0f));
    addOutput(new AnimationPort("is_playing",     0.0f));

    // v3.5.2 Sprint S7 Lot Z — port tooltips
    setPortTooltip("index",          "Direct integer index into the clip array (overrides next/prev).");
    setPortTooltip("next",           "Trigger to advance to the next clip in the bank.");
    setPortTooltip("prev",           "Trigger to go to the previous clip.");
    setPortTooltip("goto_index",     "Nearest whole number: the clip to show. -1 = no request.");
    setPortTooltip("play",           "Trigger play/resume on the active clip.");
    setPortTooltip("pause",          "Trigger pause on the active clip.");
    setPortTooltip("stop",           "Trigger stop + rewind on the active clip.");
    setPortTooltip("seek",           "Seek time in seconds. -1 = no request.");
    setPortTooltip("material_ready", "1 while the material of the active clip is ready.");
    setPortTooltip("time",           "Active clip playhead position in seconds.");
    setPortTooltip("progress",       "Active clip progress 0..1 (time / duration).");
    setPortTooltip("current_index",  "Active clip index (output).");
    setPortTooltip("duration",       "Active clip duration in seconds.");
    setPortTooltip("is_playing",     "1.0 if active clip is currently playing, 0.0 otherwise.");
}

std::string VideoLibraryNode::basename(const std::string& path) {
    size_t lastSlash = path.find_last_of("/\\");
    std::string name = (lastSlash == std::string::npos) ? path : path.substr(lastSlash + 1);
    size_t dot = name.find_last_of('.');
    if (dot != std::string::npos) name = name.substr(0, dot);
    return name;
}

void VideoLibraryNode::parseClipsIfChanged() {
    auto* clipsParam = mSpec.getParam("clips");
    if (!clipsParam) return;
    if (clipsParam->stringVal == mPrevClipsCsv) return;

    // Une vidéo restée à la même place garde sa lecture.
    auto before = std::exchange(mClips, {});
    mPrevClipsCsv = clipsParam->stringVal;

    for (const auto& token : writtenList(mPrevClipsCsv)) {
        const std::size_t place = mClips.size();
        if (place < before.size() && before[place].fullPath == token) {
            mClips.push_back(std::move(before[place]));
            continue;
        }
        ClipEntry e;
        e.fullPath = token;
        e.filename = basename(token);
        // Revenue avant que l'autre soit ouverte : elle n'est jamais partie.
        if (mLeaving && place == mLeavingPlace && mLeaving->getFilename() == token) {
            e.clip = std::move(mLeaving);
            e.loaded = true;
        } else {
            e.opening.start(token);
        }
        mClips.push_back(std::move(e));
    }
    if (const auto shown = static_cast<std::size_t>(mCurrentIndex); shown < before.size() && before[shown].clip) {
        mLeaving = std::move(before[shown].clip);
        mLeavingPlace = shown;
    }
    if (mCurrentIndex >= (int)mClips.size()) mCurrentIndex = 0;
}

void VideoLibraryNode::receive() {
    for (std::size_t i = 0; i < mClips.size(); ++i) {
        auto& e = mClips[i];
        if (!e.opening.isActive()) continue;
        try {
            // Le nom du nœud et la place distinguent deux bibliothèques du même fichier.
            e.clip = e.opening.take(getName() + "_" + std::to_string(i));
            e.loaded = e.clip != nullptr;
            if (e.loaded && mStartOnArrival && static_cast<int>(i) == mCurrentIndex) e.clip->play();
        } catch (const std::exception& problem) {
            e.error = problem.what();
            std::cerr << "[VideoLibraryNode] Failed to load clip: " << e.fullPath << " (" << problem.what() << ") - entry kept as placeholder" << std::endl;
        }
    }
    if (mClips.empty() || !mClips[mCurrentIndex].opening.isActive()) mLeaving.reset();
}

const TheoraClip* VideoLibraryNode::shownClip() const {
    const bool valid = mCurrentIndex >= 0 && mCurrentIndex < static_cast<int>(mClips.size());
    if (valid && mClips[mCurrentIndex].loaded) return mClips[mCurrentIndex].clip.get();
    return mLeaving.get();
}

void VideoLibraryNode::switchTo(int newIdx) {
    if (newIdx == mCurrentIndex) return;
    if (newIdx < 0 || newIdx >= (int)mClips.size()) return;

    // Pause the previous clip (preserves seek position by default in TheoraClip).
    if (mCurrentIndex >= 0 && mCurrentIndex < (int)mClips.size()
     && mClips[mCurrentIndex].clip && mClips[mCurrentIndex].loaded) {
        mClips[mCurrentIndex].clip->pause();
    }

    mCurrentIndex = newIdx;
    mStartOnArrival = true;

    if (mClips[mCurrentIndex].clip && mClips[mCurrentIndex].loaded) {
        mClips[mCurrentIndex].clip->play();
    }
}

const std::string& VideoLibraryNode::getCurrentName() const {
    static const std::string empty;
    if (mClips.empty() || mCurrentIndex < 0 || mCurrentIndex >= (int)mClips.size())
        return empty;
    return mClips[mCurrentIndex].filename;
}

const std::string& VideoLibraryNode::getCurrentMaterialName() const {
    static const std::string empty;
    const auto* clip = shownClip();
    return clip ? clip->getMaterialName() : empty;
}

bool VideoLibraryNode::isCurrentPlaying() const {
    if (mClips.empty() || mCurrentIndex < 0 || mCurrentIndex >= (int)mClips.size()
     || !mClips[mCurrentIndex].clip)
        return false;
    return mClips[mCurrentIndex].clip->isPlaying();
}

/// Un export part de la vidéo que demandent les entrées, pas de celle que le direct a atteinte.
void VideoLibraryNode::holdCount() {
    if (!mHeld) mHeld = Held{mCurrentIndex, isCurrentPlaying()};
    if (!mClips.empty()) switchTo(std::clamp(mPrevGotoIndex >= 0 ? mPrevGotoIndex : mPrevIndexInput, 0, static_cast<int>(mClips.size()) - 1));
}

void VideoLibraryNode::giveCountBack() {
    const auto held = std::exchange(mHeld, std::nullopt);
    if (!held || held->index == mCurrentIndex) return;
    switchTo(held->index);
    if (!held->playing && isCurrentPlaying()) mClips[mCurrentIndex].clip->pause();
}

/// La vidéo montrée reprend sa place de ce moment, comme un TheoraClipNode.
void VideoLibraryNode::restartAt(double seconds) {
    mBeatGrid.restart();
    auto* clip = mClips.empty() ? nullptr : mClips[mCurrentIndex].clip.get();
    const double duration = clip ? clip->getDuration() : 0.0;
    if (duration <= 0.0) return;
    const bool once = mPlayMode == PlayMode::Once;
    if (!clip->isPlaying() && !(mStartOnArrival && once)) return;       // en pause ou arrêtée ; finie, elle repart
    const bool over = once && seconds >= duration;
    clip->setReverse(false);
    clip->setTime(static_cast<float>(over ? duration : std::fmod(seconds, duration)));
    if (over) clip->pause();
    else clip->resume();
}

void VideoLibraryNode::update() {
    if (!mEnabled) return;

    parseClipsIfChanged();
    receive();

    // Sync ParamSpec
    auto* pmParam = mSpec.getParam("play_mode");
    if (pmParam) {
        if      (pmParam->stringVal == "once")      mPlayMode = PlayMode::Once;
        else if (pmParam->stringVal == "ping_pong") mPlayMode = PlayMode::PingPong;
        else                                         mPlayMode = PlayMode::Loop;
    }
    auto* bpmParam = mSpec.getParam("bpm_sync");
    if (bpmParam) mBpmSync = bpmParam->boolVal;

    auto& in = getInputs();
    auto getf = [&in](const char* name, float def) {
        auto it = in.find(name);
        return (it != in.end()) ? it->second->getValue() : def;
    };

    // dt for BPM accumulator and frame update
    float dt = getf("dt", 0.0f);

    // External index port (delta-detected to avoid stuck-at-0 reset)
    int requestedIdx = static_cast<int>(std::lround(getf("index", 0.0f)));
    if (requestedIdx != mPrevIndexInput) {
        // Un numéro demandé avant que la liste soit assez longue n'est pas oublié.
        if (requestedIdx >= 0 && requestedIdx < (int)mClips.size()) {
            switchTo(requestedIdx);
            mPrevIndexInput = requestedIdx;
        } else if (requestedIdx <= 0) {
            mPrevIndexInput = requestedIdx;
        }
    }

    // Edge-detected triggers
    auto edge = [](float val, bool& prev) {
        bool s = (val > 0.5f);
        bool e = (s && !prev);
        prev = s;
        return e;
    };
    if (edge(getf("next", 0.0f), mPrevNextState)) {
        if (!mClips.empty()) switchTo((mCurrentIndex + 1) % (int)mClips.size());
    }
    if (edge(getf("prev", 0.0f), mPrevPrevState)) {
        int n = (int)mClips.size();
        if (n > 0) switchTo((mCurrentIndex - 1 + n) % n);
    }
    int gIdx = static_cast<int>(std::lround(getf("goto_index", -1.0f)));
    if (gIdx >= 0 && gIdx != mPrevGotoIndex) {
        switchTo(gIdx);
        mPrevGotoIndex = gIdx;
    }
    if (gIdx < 0) mPrevGotoIndex = -1;      // la demande est finie : la même peut revenir
    if (edge(getf("play", 0.0f), mPrevPlayState)) {
        mStartOnArrival = true;
        if (!mClips.empty() && mClips[mCurrentIndex].clip) mClips[mCurrentIndex].clip->play();
    }
    if (edge(getf("pause", 0.0f), mPrevPauseState)) {
        mStartOnArrival = false;
        if (!mClips.empty() && mClips[mCurrentIndex].clip) mClips[mCurrentIndex].clip->pause();
    }
    if (edge(getf("stop", 0.0f), mPrevStopState)) {
        mStartOnArrival = false;
        if (!mClips.empty() && mClips[mCurrentIndex].clip) mClips[mCurrentIndex].clip->stop();
    }
    float seek = getf("seek", -1.0f);
    if (seek >= 0.0f && std::abs(seek - mPrevSeek) > 1e-4f) {
        if (!mClips.empty() && mClips[mCurrentIndex].clip) {
            mClips[mCurrentIndex].clip->setTime(seek); // direct time set; absolute seconds.
            mPrevSeek = seek;
        }
    }
    if (seek < 0.0f) mPrevSeek = -1.0f;

    // Vidéo suivante au tempo : une toutes les deux temps.
    if (mBpmSync && !mClips.empty()) {
        const auto* time = RootTimeNode::instance();
        const int steps = mBeatGrid.steps(time ? time->getBeat() : 0.0f, 0.5f);
        if (steps > 0) switchTo((mCurrentIndex + steps) % static_cast<int>(mClips.size()));
    } else {
        mBeatGrid.restart();
    }

    // Frame-update the active clip (lets video play forward).
    if (!mClips.empty() && mClips[mCurrentIndex].clip && mClips[mCurrentIndex].loaded) {
        auto& clip = *mClips[mCurrentIndex].clip;
        clip.setLoop(mPlayMode == PlayMode::Loop);
        clip.setBounce(mPlayMode == PlayMode::PingPong);
        if (mPlayMode != PlayMode::PingPong) clip.setReverse(false);
        clip.frameUpdate(dt);
    }

    // Update outputs + ParamSpec mirrors
    auto& out = getOutputs();
    bool ready = !mClips.empty() && mClips[mCurrentIndex].loaded;
    if (out.count("material_ready")) out.at("material_ready")->setValue(ready ? 1.0f : 0.0f);
    if (out.count("current_index"))  out.at("current_index")->setValue((float)mCurrentIndex);

    if (ready && mClips[mCurrentIndex].clip) {
        auto* clip = mClips[mCurrentIndex].clip.get();
        float t = clip->getTime();
        if (out.count("time"))       out.at("time")->setValue(t);
        if (out.count("is_playing")) out.at("is_playing")->setValue(clip->isPlaying() ? 1.0f : 0.0f);
        // M4 — duration + progress via TheoraClip::getDuration() (forward du reader).
        float dur = clip->getDuration();
        if (out.count("duration")) out.at("duration")->setValue(dur);
        if (out.count("progress")) out.at("progress")->setValue(dur > 0.0f ? std::clamp(t / dur, 0.0f, 1.0f) : 0.0f);
    } else {
        for (const char* port : {"time", "is_playing", "duration", "progress"}) out.at(port)->setValue(0.0f);
    }
    setErrorText(mClips.empty() ? std::string() : mClips[mCurrentIndex].error);

    auto* nameMir = mSpec.getParam("current_name");
    if (nameMir) nameMir->stringVal = getCurrentName();
    auto* matMir = mSpec.getParam("material_out");
    if (matMir) matMir->stringVal = getCurrentMaterialName();
    mSpec.getParam("texture_out")->stringVal = shownClip() ? shownClip()->getTextureName() : std::string();
}

void VideoLibraryNode::cleanup() {
    mClips.clear();
    mLeaving.reset();
    mPrevClipsCsv.clear();
}

} // namespace bbfx
