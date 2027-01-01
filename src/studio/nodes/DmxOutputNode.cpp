#include "DmxOutputNode.h"
#include "../../core/Language.h"
#include "../../light/Desk.h"
#include "../../light/DmxUniverses.h"

#include <algorithm>

namespace bbfx {

DmxOutputNode::DmxOutputNode(const std::string& name) : AnimationNode(name) {
    NodeSettings(*this, mSpec)
        .count("universe", "Universe", 1, 1, 9999, "A universe of the project; the Lights panel says where it goes")
        .count("channel", "First channel", 1, 1, 512, "The channel that ch1 drives")
        .count("count", "Channels", 4, 1, 64)
        .choice("in_dark", "In a blackout", "off", {"off", "keep"},
            "Off: these channels are light, the highest value wins and a blackout puts them out. Keep: a motor, a hazer or a program, the last value stays");
    setParamSpec(&mSpec);
    makePorts();
}

int DmxOutputNode::whole(const char* name, int low, int high) const { return std::clamp(mSpec.getParam(name)->intVal, low, high); }

/// Les entrées ne se retirent pas : un lien posé reste bon si l'on demande de nouveau autant de canaux.
void DmxOutputNode::makePorts() {
    for (int i = static_cast<int>(mChannels.size()); i < whole("count", 1, 64); ++i) {
        const auto name = "ch" + std::to_string(i + 1);
        const auto found = mInputs.find(name);
        mChannels.push_back(found != mInputs.end() ? found->second : addInput(new AnimationPort(name)));
    }
}

void DmxOutputNode::update() {
    makePorts();
    auto& universes = light::DmxUniverses::instance();
    const int universe = whole("universe", 1, 9999), first = whole("channel", 1, 512), count = whole("count", 1, 64);
    const bool light = mSpec.getParam("in_dark")->stringVal != "keep";
    const float share = light::DmxUniverses::sceneShare();
    for (int i = 0; i < std::min(count, 513 - first); ++i)
        universes.write(mName, universe, first + i, mChannels[static_cast<std::size_t>(i)]->getValue(), 1, light, share);
    setErrorText(first + count > 513 ? tr("A universe ends at channel 512") : light::Desk::instance().whyClosed());
}

} // namespace bbfx
