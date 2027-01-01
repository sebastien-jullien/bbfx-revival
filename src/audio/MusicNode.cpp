#include "MusicNode.h"
#include "Music.h"
#include "Sound.h"
#include "../core/PrimitiveNodes.h"
#include "../core/Score.h"
#include "../core/Transport.h"

#include <utility>

namespace bbfx {

MusicNode::MusicNode(const std::string& name) : AnimationNode(name) {
    ParamDef track;
    track.name = "track"; track.label = "Track"; track.type = ParamType::STRING; track.readOnly = true;
    track.tooltip = "The project's track. Load one from the Timeline, or drop a file on the Studio.";
    mSpec.addParam(track);
    const auto slider = [this](const char* id, const char* label, float value, const char* tip) {
        ParamDef d;
        d.name = id; d.label = label; d.type = ParamType::FLOAT;
        d.floatVal = value; d.minVal = 0.02f; d.maxVal = 2.0f; d.tooltip = tip;
        mSpec.addParam(d);
    };
    slider("kick_fall", "Kick fall", 0.18f, "Seconds the kick output takes to fall back.");
    slider("snare_fall", "Snare fall", 0.16f, "Seconds the snare output takes to fall back.");
    slider("hat_fall", "Hat fall", 0.06f, "Seconds the hat output takes to fall back.");
    setParamSpec(&mSpec);

    const auto input = [this](const char* id, float value, const char* tip) {
        addInput(new AnimationPort(id, value));
        setPortTooltip(id, tip);
        mSeen[id] = value;
    };
    input("play", 1.0f, "Going to 1 plays, going to 0 pauses.");
    input("seek", 0.0f, "Goes to this beat when the value changes.");
    input("loop", 0.0f, "Going to 1 turns the Timeline loop on, going to 0 turns it off.");
    input("volume", 1.0f, "Volume of the track, applied when the value changes.");

    const auto output = [this](const char* id, const char* tip) {
        addOutput(new AnimationPort(id));
        setPortTooltip(id, tip);
    };
    output("playing", "1 while the track is heard. Without a track, the levels and hits below come from the microphone if it is open.");
    output("position", "Position in the track, in seconds.");
    output("low", "Low end level, 0 to 1.");
    output("mid", "Middle level, 0 to 1.");
    output("high", "High end level, 0 to 1.");
    output("kick", "Jumps on each kick drum, then falls back.");
    output("snare", "Jumps on each snare drum, then falls back.");
    output("hat", "Jumps on each hi-hat, then falls back.");
    output("energy", "How full the track is at this moment, 0 to 1.");
    output("section", "Number of the current section of the score, starting at 1. 0 outside any section.");
    output("section_progress", "Progress through the current section, 0 to 1.");
}

bool MusicNode::changed(const char* input, float& value) {
    value = mInputs.at(input)->getValue();
    return std::exchange(mSeen.at(input), value) != value;
}

void MusicNode::update() {
    auto& music = Music::instance();
    auto& transport = Transport::instance();
    // Les valeurs rendues par un projet ou une annulation ne sont pas des commandes.
    const bool first = std::exchange(mFirst, false);
    float value;
    if (changed("play", value) && !first) transport.setPaused(value < 0.5f);
    if (changed("seek", value) && !first)
        if (auto* time = RootTimeNode::instance()) time->seekToBeat(value);
    if (changed("loop", value) && !first) transport.askLoop(value >= 0.5f);
    if (changed("volume", value)) music.getPlayer().setVolume(value);

    mSpec.getParam("track")->stringVal = music.getPath();
    const auto& map = music.getMap();
    const double at = music.getSeconds();
    const bool sounding = music.isSounding();
    const auto set = [this](const char* output, float v) { mOutputs.at(output)->setValue(v); };
    const auto fall = [this](const char* param) { return mSpec.getParam(param)->floatVal; };
    set("playing", sounding ? 1.0f : 0.0f);
    set("position", music.isReady() ? static_cast<float>(at) : 0.0f);
    // Pas de morceau à l'écoute : le micro, s'il est ouvert.
    const auto& sound = Sound::instance();
    const bool live = !sounding && (sound.isLive() || sound.isRecalled());      // le micro, ou celui d'une prise
    set("low", sounding ? map.levelAt(0, at) : live ? sound.low() : 0.0f);
    set("mid", sounding ? map.levelAt(1, at) : live ? sound.mid() : 0.0f);
    set("high", sounding ? map.levelAt(2, at) : live ? sound.high() : 0.0f);
    set("kick", sounding ? TrackMap::pulse(map.kicks, at, fall("kick_fall")) : live ? Sound::pulse(sound.kick(), fall("kick_fall")) : 0.0f);
    set("snare", sounding ? TrackMap::pulse(map.snares, at, fall("snare_fall")) : live ? Sound::pulse(sound.snare(), fall("snare_fall")) : 0.0f);
    set("hat", sounding ? TrackMap::pulse(map.hats, at, fall("hat_fall")) : live ? Sound::pulse(sound.hat(), fall("hat_fall")) : 0.0f);
    set("energy", sounding ? map.energyAt(at) : live ? sound.energy() : music.isReady() ? map.energyAt(at) : 0.0f);

    const auto& score = Score::instance();
    const double beat = RootTimeNode::instance() ? RootTimeNode::instance()->getExactBeat() : 0.0;
    const int section = score.sectionAt(beat);
    set("section", static_cast<float>(section + 1));
    set("section_progress", section < 0 ? 0.0f : static_cast<float>((beat - score.sections[section].start()) / score.sections[section].length()));
}

} // namespace bbfx
