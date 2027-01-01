#include "OscOutputNode.h"
#include "../../network/UdpServer.h"
#include "../../osc/OscMessage.h"
#include "../../core/AnimationPort.h"
#include "../../core/Language.h"
#include "../../core/PrimitiveNodes.h"
#include <algorithm>

namespace bbfx {

OscOutputNode::OscOutputNode(const std::string& name) : AnimationNode(name) {
    for (int i = 1; i <= 8; ++i)
        addInput(new AnimationPort("value" + std::to_string(i), 0.0f));
    addInput(new AnimationPort("send", 0.0f)); // trigger send
    addInput(new AnimationPort("dt", 0.016f));

    { ParamDef d; d.name = "target_ip"; d.type = ParamType::STRING; d.stringVal = "127.0.0.1"; d.label = "Target IP"; mSpec.addParam(d); }
    { ParamDef d; d.name = "target_port"; d.type = ParamType::INT; d.intVal = 9001; d.minVal = 1024; d.maxVal = 65535; d.label = "Target Port"; mSpec.addParam(d); }
    { ParamDef d; d.name = "address"; d.type = ParamType::STRING; d.stringVal = "/bbfx/out"; d.label = "OSC Address"; mSpec.addParam(d); }
    { ParamDef d; d.name = "max_rate"; d.type = ParamType::INT; d.intVal = 60; d.minVal = 1; d.maxVal = 120; d.label = "Max Send Rate"; mSpec.addParam(d); }

    setParamSpec(&mSpec);
}

void OscOutputNode::update() {
    // Un export ou une partie rejouée à pas fixe ne conduit pas les logiciels de la salle.
    if (const auto* time = RootTimeNode::instance(); time && time->getFixedStep() > 0.0f) return;
    auto& ins = getInputs();
    std::array<float, 8> values;
    for (size_t i = 0; i < values.size(); ++i) values[i] = ins["value" + std::to_string(i + 1)]->getValue();

    const std::string& ip = mSpec.getParam("target_ip")->stringVal;
    const int port = mSpec.getParam("target_port")->intVal;
    const std::string& address = mSpec.getParam("address")->stringVal;
    const std::string to = ip + ":" + std::to_string(port) + address;

    const bool down = ins["send"]->getValue() >= 0.5f;
    if (down && !mSendDown) mSentTo.clear();        // redemandé
    mSendDown = down;
    if (values == mSent && to == mSentTo) return;

    const auto now = std::chrono::steady_clock::now();
    if (now < mNextSend) return;        // la valeur du moment partira à la prochaine occasion
    mNextSend = now + std::chrono::microseconds(1000000 / std::max(1, mSpec.getParam("max_rate")->intVal));

    OscMessage msg;
    msg.address = address;
    msg.args.assign(values.begin(), values.end());
    const bool gone = UdpServer::send(ip, port, msg);
    setErrorText(gone ? "" : trWith("Nothing leaves for {}: write an address such as 192.168.1.20", ip));
    if (!gone) return;          // réessayé à la cadence choisie
    mSent = values;
    mSentTo = to;
}

} // namespace bbfx
