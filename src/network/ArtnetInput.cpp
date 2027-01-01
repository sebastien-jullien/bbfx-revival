#include "ArtnetInput.h"
#include "../light/ArtnetWire.h"
#include "../light/Desk.h"
#include "../light/DmxReceiver.h"
#include "../light/DmxSocket.h"

#include <iostream>
#include <set>

namespace bbfx {

using light::DmxReceiver;

ArtnetInput& ArtnetInput::instance() {
    static ArtnetInput sInst;
    return sInst;
}

bool ArtnetInput::start() {
    if (light::Desk::reach() == light::Desk::Reach::none) return false;
    mRunning = true;
    DmxReceiver::instance().listen("artnet", DmxReceiver::kEvery);
    return true;
}

void ArtnetInput::stop() { mRunning = false; }

void ArtnetInput::tick() {
    auto& receiver = DmxReceiver::instance();
    if (mRunning) receiver.listen("artnet", DmxReceiver::kEvery);
    std::set<int> universes;
    for (const auto& one : mCallbacks) universes.insert(one.universe);
    const auto callbacks = universes.empty() ? std::vector<Callback>() : mCallbacks;     // une fonction peut en retirer une autre
    for (const int universe : universes) {
        receiver.listen("artnet", universe);
        const auto count = receiver.arrivals("artnet", universe);
        auto& seen = mSeen[universe];
        if (count == seen) continue;
        const bool isNew = count > seen;        // moins : l'univers a été oublié puis redemandé
        seen = count;
        if (!isNew) continue;
        const auto values = channels(universe);
        for (const auto& one : callbacks) {
            if (one.universe != universe) continue;
            try {
                auto table = sol::state_view(one.cb.lua_state()).create_table(static_cast<int>(values.size()));
                for (std::size_t i = 0; i < values.size(); ++i) table[i + 1] = static_cast<float>(values[i]) / 255.0f;
                if (const sol::protected_function_result result = one.cb(universe, table); !result.valid())
                    std::cerr << "[ArtnetInput] cb error: " << result.get<sol::error>().what() << std::endl;
            } catch (const std::exception& e) {
                std::cerr << "[ArtnetInput] cb error: " << e.what() << std::endl;
            }
        }
    }
}

std::array<uint8_t, 512> ArtnetInput::channels(int universe) const {
    auto& receiver = DmxReceiver::instance();
    if (mRunning) receiver.listen("artnet", universe);
    return receiver.get("artnet", universe).value_or(light::Universe{});
}

int ArtnetInput::on(int universe, sol::main_function cb) {
    mCallbacks.push_back({mNextHandle, universe, std::move(cb)});
    return mNextHandle++;
}

void ArtnetInput::off(int handle) {
    std::erase_if(mCallbacks, [handle](const Callback& one) { return one.handle == handle; });
}

std::vector<uint8_t> ArtnetInput::buildDmxPacket(int universe, const std::vector<uint8_t>& data, uint8_t sequence) {
    return light::artnet::dmx(universe, data.data(), data.size(), sequence);
}

bool ArtnetInput::sendRaw(const std::string& ip, int port, const std::vector<uint8_t>& data) {
    const auto to = port > 0 && port < 65536 ? light::readEndpoint(ip, static_cast<std::uint16_t>(port)) : std::nullopt;
    if (!to) return false;
    static light::DmxSocket socket;
    return socket.open() && socket.send(*to, data.data(), data.size());
}

} // namespace bbfx
