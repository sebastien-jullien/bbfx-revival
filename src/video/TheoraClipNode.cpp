#include "TheoraClipNode.h"
#include <algorithm>
#include <cmath>

namespace bbfx {

TheoraClipNode::TheoraClipNode(const std::string& filename)
    : TheoraClipNode("TheoraClipNode", filename) {}

TheoraClipNode::TheoraClipNode(const std::string& name, const std::string& filename)
    : AnimationNode(name)
{
    open(filename);

    addInput(new AnimationPort("dt", 0.016f));
    addInput(new AnimationPort("time_control", 0.0f));
    addOutput(new AnimationPort("playing", 0.0f));
    addOutput(new AnimationPort("frame_ready", 0.0f));

    // Matériau de la vidéo, que MaterialBridgeNode pose sur un objet.
    ParamDef matOutDef;
    matOutDef.name = "material_out";
    matOutDef.label = "Material (out)";
    matOutDef.type  = ParamType::STRING;
    matOutDef.stringVal = mClip ? mClip->getMaterialName() : std::string();
    matOutDef.readOnly = true;
    matOutDef.tooltip = "Read-only: live material name from the Theora blitter. "
                        "Consumable by MaterialBridgeNode (Sprint S5 Lot T).";
    mSpec.addParam(matOutDef);
    ParamDef fileDef;
    fileDef.name = "filename";
    fileDef.label = "Video file";
    fileDef.type = ParamType::STRING;
    fileDef.stringVal = filename;
    static constexpr const char* kVideos = "Ogg Theora video (*.ogv;*.ogg)\0*.ogv;*.ogg\0All Files\0*.*\0";
    fileDef.fileFilter = kVideos;
    fileDef.tooltip = "Ogg Theora video to play (.ogv or .ogg)";
    mSpec.addParam(fileDef);
    setParamSpec(&mSpec);

    addOutput(new AnimationPort("material_ready", 0.0f));
    addInput(new AnimationPort("play",    1.0f));
    addInput(new AnimationPort("loop",    1.0f));
    addInput(new AnimationPort("speed",   1.0f));
    addInput(new AnimationPort("reverse", 0.0f));

    ParamDef revFileDef;
    revFileDef.name = "reverse_filename"; revFileDef.label = "Reverse file";
    revFileDef.type  = ParamType::STRING;
    revFileDef.fileFilter = kVideos;
    revFileDef.tooltip = "Same video with its frames in reverse order (tools/theora_reverse, or "
                         "ffmpeg -i clip.ogg -vf reverse clip_reverse.ogg). Needed to play backwards.";
    mSpec.addParam(revFileDef);

    setPortTooltip("dt", "Time delta from RootTimeNode — auto-driven, normally not user-set.");
    setPortTooltip("time_control", "Jumps to this position, in seconds, each time the value changes.");
    setPortTooltip("play", "Playback gate: >= 0.5 plays (default), < 0.5 pauses. Wire a trigger/joystick toggle to control it.");
    setPortTooltip("loop", "Loop gate: >= 0.5 loops the clip (default), < 0.5 plays once.");
    setPortTooltip("speed", "Playback rate (default 1.0). 0 = pause, 2 = fast-forward 2×, 0.5 = slow-motion.");
    setPortTooltip("reverse", ">= 0.5 plays backwards from the frame on screen. Needs `reverse_filename`.");
    setPortTooltip("playing",
        "1.0 while clip is playing, 0.0 when paused/stopped. Useful for triggering downstream nodes.");
    setPortTooltip("frame_ready", "Pulses 1.0 each new decoded frame is ready to be displayed.");
    setPortTooltip("material_ready",
        "1.0 while the clip is playing. "
        "Link to MaterialBridgeNode.material_source to route video onto a mesh.");
}

TheoraClipNode::~TheoraClipNode() = default;

void TheoraClipNode::open(const std::string& filename) {
    mLoadedFile = filename;
    mClip.reset();
    mLastPlay = mLastReverse = false;
    mLoadedReverseFile.clear();
    mLastTimeControl = -1.0f;
    // Vidéo absente, vide ou abîmée : le nœud existe, ses sorties restent à zéro et il
    // affiche la cause (OBJ-353-132).
    try {
        mClip = std::make_unique<TheoraClip>(filename, getName());   // nom du nœud : ressources OGRE uniques
        setErrorText("");
    } catch (const std::exception& e) {
        setErrorText(e.what());
    }
}

void TheoraClipNode::update() {
    if (const auto& wanted = mSpec.getParam("filename")->stringVal; wanted != mLoadedFile) open(wanted);
    if (!mClip) {   // en erreur : sorties à zéro, aucun matériau
        for (const auto& [name, port] : getOutputs()) port->setValue(0.0f);
        mSpec.getParam("material_out")->stringVal.clear();
        return;
    }
    const auto in = [this](const char* port) { return getInputs().at(port)->getValue(); };
    const auto out = [this](const char* port, bool on) { getOutputs().at(port)->setValue(on ? 1.0f : 0.0f); };

    mClip->setLoop(in("loop") >= 0.5f);

    // Au changement seulement : une vidéo finie, sans boucle, ne repart pas d'elle-même.
    const bool play = in("play") >= 0.5f;
    if (play != mLastPlay) play ? mClip->play() : mClip->pause();
    mLastPlay = play;

    const auto& twin = mSpec.getParam("reverse_filename")->stringVal;
    if (twin != mLoadedReverseFile) {
        mClip->loadReverseStream(twin);
        mLoadedReverseFile = twin;
    }
    const bool reverse = in("reverse") >= 0.5f;
    if (reverse != mLastReverse) mClip->setReverse(reverse);
    mLastReverse = reverse;

    const float position = in("time_control");
    if (position > 0.0f && std::abs(position - mLastTimeControl) > 0.001f) {
        mClip->setTime(position);
        mLastTimeControl = position;
    }

    mClip->setTargetSpeed(std::max(0.0f, in("speed")));     // à l'envers : entrée `reverse`
    mClip->frameUpdate(in("dt"));

    mSpec.getParam("material_out")->stringVal = mClip->getMaterialName();
    out("playing", mClip->isPlaying());
    out("frame_ready", mClip->isFrameReady());
    out("material_ready", mClip->isPlaying());
}

} // namespace bbfx
