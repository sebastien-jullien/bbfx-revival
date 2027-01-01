#include "DmxTapeNode.h"
#include "../../audio/Music.h"
#include "../../core/Animator.h"
#include "../../core/Language.h"
#include "../../core/LeftRunning.h"
#include "../../core/Preload.h"
#include "../../core/PrimitiveNodes.h"
#include "../../core/Stage.h"
#include "../../light/DmxReceiver.h"

#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <cmath>
#include <format>
#include <utility>
#include <vector>

namespace bbfx {

static constexpr const char* kTapes = "DMX recording (*.bbfx-dmx)\0*.bbfx-dmx\0All Files\0*.*\0";
static constexpr double kRounding = 0.001;              // secondes : la position d'une image est arrondie
static constexpr double kShortestLoop = 0.05;
static double sCost = 0.0;

DmxTapeNode::DmxTapeNode(const std::string& name) : AnimationNode(name) {
    ParamDef file;
    file.name = "file"; file.label = "Recording"; file.type = ParamType::STRING;
    file.fileFilter = kTapes;
    file.tooltip = "A show received from a lighting desk, kept with Record in Lights";
    mSpec.addParam(file);
    NodeSettings(*this, mSpec)
        .number("start", "Starts at", -1.0f, -1.0f, 7200.0f, "Second of the track, or of the project without a track, where it begins. -1: where it was recorded")
        .number("offset", "Offset", 0.0f, -10.0f, 7200.0f, "Seconds it plays ahead: 60 leaves out its first minute")
        .toggle("loop", "Loop", false, "Starts again when it ends, from its offset");
    ParamDef about;
    about.name = "about"; about.label = "Holds"; about.type = ParamType::STRING; about.readOnly = true;
    about.tooltip = "Length of the recording, and universes of the desk";
    mSpec.addParam(about);
    setParamSpec(&mSpec);
    for (const auto& [port, tip] : {std::pair{"playing", "1 while it plays in place of the network."}, std::pair{"position", "Place in the recording, in seconds."}, std::pair{"length", "Length of the recording, in seconds."}}) {
        addOutput(new AnimationPort(port));
        setPortTooltip(port, tip);
    }
}

DmxTapeNode::~DmxTapeNode() { leaveRunning(mReading); }

void DmxTapeNode::setEnabled(bool on) {
    AnimationNode::setEnabled(on);
    if (!on) mOutputs.at("playing")->setValue(0.0f);
}

double DmxTapeNode::clock() {
    const auto* time = RootTimeNode::instance();
    const auto& music = Music::instance();
    return music.isReady() ? music.getMap().secondsAt(time->getExactBeat()) : static_cast<double>(time->getTotalTime());
}

double DmxTapeNode::getCost() { return sCost; }

void DmxTapeNode::follow() {
    if (const auto& wanted = mSpec.getParam("file")->stringVal; wanted != mFile) {
        mFile = wanted;
        leaveRunning(mReading);
        mHead.reset();
        setErrorText("");
        mSpec.getParam("about")->stringVal.clear();
        if (!wanted.empty())
            mReading = std::async(std::launch::async, [wanted] { return std::make_shared<const light::DmxTape>(std::filesystem::path(reinterpret_cast<const char8_t*>(wanted.c_str()))); });
    }
    if (!mReading.valid()) return;
    if (auto& preload = Preload::instance(); !preload.isAtOnce() && !isOver(mReading)) return preload.noteWaiting();
    try {
        const auto tape = mReading.get();
        mHead = std::make_shared<light::DmxTape::Head>(tape);
        const int seconds = static_cast<int>(tape->seconds());
        mSpec.getParam("about")->stringVal = std::format("{}:{:02}, ", seconds / 60, seconds % 60) + trCounted(static_cast<long long>(tape->universes().size()), "%d universe", "%d universes");
    } catch (const std::exception& e) {
        setErrorText(e.what());
    }
}

std::optional<double> DmxTapeNode::place() const {
    const auto& tape = mHead->getTape();
    const double start = valueOf(*this, "start"), offset = valueOf(*this, "offset"), length = tape.seconds(), first = std::max(offset, 0.0);
    const double since = clock() - (start < 0.0 ? tape.startedAt() : start);
    if (since < -kRounding) return std::nullopt;
    double at = std::max(since, 0.0) + offset;
    if (at > length && mSpec.getParam("loop")->boolVal && length - first > kShortestLoop) at = first + std::fmod(at - first, length - first);
    return at < 0.0 || at > length ? std::nullopt : std::optional(at);
}

void DmxTapeNode::begin() {
    const auto from = SDL_GetTicksNS();
    std::vector<light::DmxReceiver::Tape> playing;
    for (auto* node : Animator::instance()->nodesOf<DmxTapeNode>()) {
        const auto& stage = node->getStage();
        if (!node->isEnabled() || (stage && !stage->isAwake())) continue;
        node->follow();
        node->mPlace = node->mHead ? node->place() : std::nullopt;
        if (!node->mPlace) continue;
        node->mHead->go(*node->mPlace);
        const StageScope scope(stage);
        playing.push_back({node->mHead, stage.get(), light::DmxUniverses::sceneShare() > 0.0f, node->getName(), node->mFile});
    }
    light::DmxReceiver::instance().play(std::move(playing));
    sCost = static_cast<double>(SDL_GetTicksNS() - from) * 1e-6;
}

void DmxTapeNode::update() {
    mOutputs.at("playing")->setValue(mPlace ? 1.0f : 0.0f);
    if (mPlace) mOutputs.at("position")->setValue(static_cast<float>(*mPlace));
    mOutputs.at("length")->setValue(mHead ? static_cast<float>(mHead->getTape().seconds()) : 0.0f);
}

} // namespace bbfx
