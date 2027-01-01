#include "DmxInputNode.h"
#include "../../core/Language.h"
#include "../../light/DmxReceiver.h"

#include <algorithm>

namespace bbfx {

void DmxListener::declareLoss() {
    NodeSettings(*this, mSpec).choice("when_lost", "When the source stops", "hold", {"hold", "zero"},
        "Hold: the last values stay, so that an unplugged cable does not jump the show");
    addOutput(new AnimationPort("connected"));
    addOutput(new AnimationPort("age", -1.0f));
    setPortTooltip("connected", "1 while somebody sends this universe.");
    setPortTooltip("age", "Seconds since the last frame received; -1 when nobody sends.");
}

/// Les sorties ne se retirent pas : un lien posé reste bon si l'on demande de nouveau autant de canaux.
void DmxListener::makePorts() {
    for (int i = static_cast<int>(mChannels.size()); i < wanted().count; ++i) {
        const auto name = "ch" + std::to_string(i + 1);
        const auto found = mOutputs.find(name);
        mChannels.push_back(found != mOutputs.end() ? found->second : addOutput(new AnimationPort(name)));
    }
}

void DmxListener::update() {
    const auto want = wanted();
    makePorts();
    auto& receiver = light::DmxReceiver::instance();
    receiver.listen(want.protocol, want.universe);
    const auto values = receiver.get(want.protocol, want.universe);
    const auto age = receiver.age(want.protocol, want.universe);
    const bool moved = std::pair(want.protocol, want.universe) != mHeard;
    const bool clear = !values && (moved || mSpec.getParam("when_lost")->stringVal == "zero");
    if (values || moved) mHeard = {want.protocol, want.universe};
    for (int i = 0; i < static_cast<int>(mChannels.size()); ++i) {
        const int channel = want.channel + i;
        if (i >= want.count || channel > 512 || clear) mChannels[static_cast<std::size_t>(i)]->setValue(0.0f);
        else if (values) mChannels[static_cast<std::size_t>(i)]->setValue(static_cast<float>((*values)[static_cast<std::size_t>(channel - 1)]) / 255.0f);
    }
    mOutputs.at("connected")->setValue(values ? 1.0f : 0.0f);
    mOutputs.at("age")->setValue(age ? static_cast<float>(*age) : -1.0f);

    // Un port tenu par un autre logiciel ne gêne que ce qui vient de ce PC : on n'en parle que si rien n'arrive.
    setErrorText(values ? std::string() : receiver.problem(want.protocol));
}

DmxInputNode::DmxInputNode(const std::string& name) : DmxListener(name) {
    NodeSettings(*this, mSpec)
        .choice("protocol", "Protocol", "artnet", {"artnet", "sacn"}, "The language of the desk or of the software that sends")
        .count("universe", "Universe", 1, 0, 63999, "As the sender numbers it: Art-Net starts at 0, sACN at 1")
        .count("channel", "First channel", 1, 1, 512, "The channel that comes out of ch1")
        .count("count", "Channels", 8, 1, 512);
    declareLoss();
    setParamSpec(&mSpec);
    makePorts();
}

DmxListener::Wanted DmxInputNode::wanted() const {
    const bool sacn = mSpec.getParam("protocol")->stringVal == "sacn";
    const auto whole = [this](const char* name, int low, int high) { return std::clamp(mSpec.getParam(name)->intVal, low, high); };
    return {sacn ? "sacn" : "artnet", sacn ? whole("universe", 1, 63999) : whole("universe", 0, 32767), whole("channel", 1, 512), whole("count", 1, 512)};
}

} // namespace bbfx
