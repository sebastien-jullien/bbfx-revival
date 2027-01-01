#include "ArtnetInputNode.h"

#include <algorithm>

namespace bbfx {

ArtnetInputNode::ArtnetInputNode(const std::string& name) : DmxListener(name) {
    NodeSettings(*this, mSpec)
        .count("universe", "Universe", 0, 0, 32767, "As the sender numbers it: Art-Net starts at 0")
        .count("channel_count", "Channel Count", 8, 1, 512);
    declareLoss();
    setParamSpec(&mSpec);
    makePorts();
}

DmxListener::Wanted ArtnetInputNode::wanted() const {
    return {"artnet", std::clamp(mSpec.getParam("universe")->intVal, 0, 32767), 1, std::clamp(mSpec.getParam("channel_count")->intVal, 1, 512)};
}

} // namespace bbfx
