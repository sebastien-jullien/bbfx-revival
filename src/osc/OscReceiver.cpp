#include "OscReceiver.h"

#include "../core/Animator.h"

#include <algorithm>
#include <map>

namespace bbfx {

namespace {

std::map<int, std::weak_ptr<OscReceiver>>& receivers() {
    static std::map<int, std::weak_ptr<OscReceiver>> sReceivers;
    return sReceivers;
}

unsigned long currentFrame() {
    const auto* animator = Animator::instance();
    return animator ? animator->getFrame() : 0;
}

} // namespace

std::shared_ptr<OscReceiver> OscReceiver::open(int port) {
    auto& known = receivers()[port];
    if (auto receiver = known.lock()) return receiver;
    auto receiver = std::make_shared<OscReceiver>();
    if (!receiver->mServer.start(port)) return nullptr;
    receiver->mFrame = currentFrame();
    known = receiver;
    return receiver;
}

std::vector<OscMessage>& OscReceiver::messages() {
    const unsigned long frame = currentFrame();
    if (frame != mFrame) {
        const bool listening = frame - mFrame <= 2;
        mFrame = frame;
        mMessages = mServer.poll();
        if (!listening || sDeaf) mMessages.clear();
    }
    return mMessages;
}

std::size_t OscReceiver::waiting(int port) {
    const auto known = receivers().find(port);
    if (known == receivers().end()) return 0;
    const auto receiver = known->second.lock();
    return receiver ? receiver->mServer.waiting() : 0;
}

std::vector<std::string> OscReceiver::allAddresses() {
    std::vector<std::string> all;
    for (const auto& [port, known] : receivers())
        if (const auto receiver = known.lock())
            for (auto& address : receiver->addresses()) all.push_back(std::move(address));
    std::sort(all.begin(), all.end());
    all.erase(std::unique(all.begin(), all.end()), all.end());
    return all;
}

} // namespace bbfx
