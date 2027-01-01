#include "ArtnetOutputNode.h"
#include "../../core/Animator.h"
#include "../../core/Language.h"
#include "../../light/Desk.h"
#include "../../light/DmxUniverses.h"

#include <algorithm>
#include <iostream>

namespace bbfx {

ArtnetOutputNode::ArtnetOutputNode(const std::string& name) : AnimationNode(name) {
    NodeSettings(*this, mSpec)
        .text("dest_ip", "Destination IP", "", "Address of the box. Empty: a universe of the project, sent where the Lights panel says")
        .count("universe", "Universe", 1, 0, 32767, "With an address, the universe of the box, from 0; without one, the universe of the project, from 1")
        .count("channel_count", "Channel Count", 3, 1, 512);
    setParamSpec(&mSpec);
    makePorts(3);
}

int ArtnetOutputNode::channelCount() const { return std::clamp(mSpec.getParam("channel_count")->intVal, 1, 512); }

/// Les entrées ne se retirent pas : un lien posé reste bon si l'on demande de nouveau autant de canaux.
void ArtnetOutputNode::makePorts(int count) {
    for (int i = static_cast<int>(mChannels.size()); i < count; ++i) {
        const auto name = "ch" + std::to_string(i + 1);
        const auto found = mInputs.find(name);
        mChannels.push_back(found != mInputs.end() ? found->second : addInput(new AnimationPort(name)));
    }
}

int universeAt(const std::string& address, int universe, std::string& problem) {
    if (address.empty()) {
        if (universe > 0) return universe;
        problem = tr("Universes of the project start at 1");
        return 0;
    }
    return light::DmxUniverses::instance().pageFor(address, universe, &problem);
}

void ArtnetOutputNode::update() {
    const int count = channelCount();
    makePorts(count);
    std::string problem;
    if (const int universe = universeAt(mSpec.getParam("dest_ip")->stringVal, mSpec.getParam("universe")->intVal, problem)) {
        auto& universes = light::DmxUniverses::instance();
        const float share = light::DmxUniverses::sceneShare();
        for (int i = 0; i < count; ++i) universes.write(mName, universe, i + 1, mChannels[static_cast<std::size_t>(i)]->getValue(), 1, true, share);
        problem = light::Desk::instance().whyClosed();
    }
    setErrorText(problem);
}

void ArtnetOutputNode::quickAssignAudio() {
    auto* animator = Animator::instance();
    if (!animator) return;
    const auto names = animator->getRegisteredNodeNames();
    const auto found = std::ranges::find_if(names, [&](const std::string& name) {
        const auto* node = animator->getRegisteredNode(name);
        return node && node->getTypeName() == "AudioAnalyzerNode";
    });
    if (found == names.end()) {
        std::cout << "[Artnet] quickAssignAudio: no AudioAnalyzerNode in DAG" << std::endl;
        return;
    }
    auto* channels = mSpec.getParam("channel_count");
    channels->intVal = std::max(channels->intVal, 3);
    makePorts(3);
    const auto& bands = animator->getRegisteredNode(*found)->getOutputs();
    std::size_t channel = 0;
    for (const char* band : {"band_1", "band_3", "band_6"}) {     // graves, médiums, aigus
        if (const auto from = bands.find(band); from != bands.end()) animator->link(from->second, mChannels[channel]);
        ++channel;
    }
}

} // namespace bbfx
