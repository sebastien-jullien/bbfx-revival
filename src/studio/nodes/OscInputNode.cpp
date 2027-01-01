#include "OscInputNode.h"
#include "SceneNode.h"
#include "../LightRig.h"
#include "../../core/Language.h"
#include "../../core/Score.h"
#include "../../core/Transport.h"
#include "../../core/PortRef.h"
#include "../../osc/OscPattern.h"
#include "../../osc/OscReceiver.h"
#include "../../core/AnimationPort.h"
#include "../../core/Animator.h"
#include "../../core/PrimitiveNodes.h"
#include "../../core/AnimationNode.h"
#include <iostream>
#include <algorithm>
#include <cstring>
#include <format>
#include <utility>

namespace bbfx {

// N4 — file des presets demandés via OSC, drainée par la boucle principale.
std::vector<std::string> gPendingOscPresetLoads;

OscInputNode::OscInputNode(const std::string& name) : AnimationNode(name) {
    // 8 float value outputs
    for (int i = 1; i <= 8; ++i)
        addOutput(new AnimationPort("value" + std::to_string(i), 0.0f));
    addOutput(new AnimationPort("trigger", 0.0f));
    addInput(new AnimationPort("dt", 0.016f));

    // ParamSpec
    { ParamDef d; d.name = "port"; d.type = ParamType::INT; d.intVal = 9000; d.minVal = 1024; d.maxVal = 65535; d.label = "UDP Port"; mSpec.addParam(d); }
    { ParamDef d; d.name = "address"; d.type = ParamType::STRING; d.stringVal = "/bbfx/*"; d.label = "Address Filter"; mSpec.addParam(d); }

    setParamSpec(&mSpec);
}

void OscInputNode::update() {
    const int port = mSpec.getParam("port")->intVal;
    const auto now = std::chrono::steady_clock::now();
    if (port != mCurrentPort || (!mReceiver && now >= mNextTry)) {
        mCurrentPort = port;
        mNextTry = now + std::chrono::seconds(10);
        mReceiver.reset();
        mReceiver = OscReceiver::open(port);
    }

    setErrorText(mReceiver ? "" : trWith("Port {} is taken by another program", port));

    auto& outs = getOutputs();
    outs["trigger"]->setValue(0.0f);        // une impulsion dure une image
    if (!mReceiver) return;

    const std::string& filter = mSpec.getParam("address")->stringVal;
    for (auto& msg : mReceiver->messages()) {
        if (!filter.empty() && !globMatch(filter, msg.address)) continue;
        runCommand(msg);
        outs["trigger"]->setValue(1.0f);
        for (size_t i = 0; i < msg.args.size() && i < 8; ++i)
            outs["value" + std::to_string(i + 1)]->setValue(msg.getFloat(i));
    }
}

void OscInputNode::runCommand(OscMessage& msg) {
    const std::string& address = msg.address;
    // Ce qui suit un début d'adresse, ou rien.
    const auto after = [&](const char* start) {
        return address.rfind(start, 0) == 0 ? address.substr(std::strlen(start)) : std::string();
    };
    const std::string preset = after("/bbfx/preset/load/");
    if (std::exchange(msg.handled, true)) return;

    auto* animator = Animator::instance();
    const auto enable = [&](const std::string& name, bool on) {
        if (auto* node = animator ? animator->getRegisteredNode(name) : nullptr) node->setEnabled(on);
    };
    if (!preset.empty()) {
        // Le chargement change le graphe : il attend la boucle principale.
        std::cout << "[OSC] Preset recall: " << preset << std::endl;
        gPendingOscPresetLoads.push_back(preset);
    } else if (const auto target = after("/bbfx/set/"); !target.empty()) {
        const auto slash = target.find('/');
        if (slash != std::string::npos && !msg.args.empty())
            if (auto* input = findInput({target.substr(0, slash), target.substr(slash + 1)})) input->setValue(msg.getFloat(0));
    } else if (const auto on = after("/bbfx/node/enable/"); !on.empty()) {
        enable(on, true);
    } else if (const auto off = after("/bbfx/node/disable/"); !off.empty()) {
        enable(off, false);
    } else if (address == "/bbfx/bpm") {
        const float bpm = msg.getFloat(0);
        if (auto* time = RootTimeNode::instance(); time && bpm >= 20.0f && bpm <= 300.0f) time->setBPM(bpm);
    } else if (address == "/bbfx/play") {               // sans valeur, ou autre que 0 : lecture
        Transport::instance().setPaused(!msg.args.empty() && msg.getFloat(0) == 0.0f);
    } else if (address == "/bbfx/stop") {
        Transport::instance().setPaused(true);
        Transport::instance().rewind();
    } else if (address == "/bbfx/section") {            // nom, ou rang compté à partir de 1
        const auto& score = Score::instance();
        const std::string name = msg.getString(0);
        const int index = name.empty() ? msg.getInt(0) - 1 : score.find(name);
        if (index >= 0 && index < static_cast<int>(score.sections.size()))
            Transport::instance().jump(score.sections[index].start(), Score::kBeatsPerBar);
    } else if (const auto light = after("/bbfx/light/"); !light.empty()) {      // master 0.8, blackout, freeze, flash, look Nom
        const std::string word = msg.getString(0);
        const bool told = !msg.args.empty();
        auto& rig = LightRig::instance();
        if (light == "master" && told) rig.byHand(std::format("master:{:g}", msg.getFloat(0)));
        else if (light == "look" && !word.empty()) rig.byHand("look:" + word);
        else if (light.starts_with("look/")) { if (!told || msg.getFloat(0) != 0.0f) rig.byHand("look:" + light.substr(5)); }
        else if (light == "blackout" || light == "freeze" || light == "flash")  // sans valeur : l'inverse ; sinon 1 ou 0, comme un bouton
            rig.byHand(!told ? light : light + (msg.getFloat(0) != 0.0f ? ":on" : ":off"));
    } else if (address == "/bbfx/scene") {              // nom, puis 0 (tout de suite), 1 (temps) ou 4 (mesure)
        if (const auto* scene = SceneNode::find(msg.getString(0))) scene->show(std::max(0, msg.getInt(1)));
    }
}

} // namespace bbfx
