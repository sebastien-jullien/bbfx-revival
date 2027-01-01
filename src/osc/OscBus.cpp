#include "OscBus.h"

#include <algorithm>
#include <iostream>

#include "OscPattern.h"
#include "OscReceiver.h"
#include "../bindings/LuaCall.h"

namespace bbfx {

OscBus& OscBus::instance() {
    static OscBus sInstance;
    return sInstance;
}

OscBus::OscBus() = default;

OscBus::~OscBus() {
    shutdown();
}

void OscBus::shutdown() {
    std::lock_guard<std::mutex> lock(mMutex);
    mReceiver.reset();
    mSubs.clear();
    mLastValues.clear();
}

bool OscBus::listen(int port) {
    if (port <= 0 || port > 65535) return false;
    std::lock_guard<std::mutex> lock(mMutex);
    if (mReceiver && mCurrentPort == port) return true;
    auto fresh = OscReceiver::open(port);       // un port refusé ne coupe pas l'écoute en cours
    if (!fresh) {
        std::cerr << "[OscBus] listen(" << port << ") failed" << std::endl;
        return false;
    }
    mReceiver = std::move(fresh);
    mCurrentPort = port;
    std::cout << "[OscBus] listening on port " << port << std::endl;
    return true;
}

void OscBus::tick() {
    std::vector<OscMessage> msgs;
    std::vector<Subscription> subsCopy;
    {
        std::lock_guard<std::mutex> lock(mMutex);
        if (!mReceiver) return;
        msgs = mReceiver->messages();
        for (auto& m : msgs) {
            if (!m.args.empty()) {
                if (mLastValues.size() < UdpServer::kMostAddresses || mLastValues.contains(m.address)) mLastValues[m.address] = m.args.front();
            }
        }
        subsCopy = mSubs;  // copy under lock, dispatch without
    }
    for (auto& m : msgs) {
        for (auto& s : subsCopy) {
            if (!match(s.pattern, m.address)) continue;
            const std::string from = "bbfx.osc.on " + s.pattern;
            std::vector<sol::object> values;
            for (const auto& arg : m.args)
                values.push_back(std::visit([&s](const auto& value) { return sol::make_object(s.cb.lua_state(), value); }, arg));
            callLua(s.cb, from.c_str(), m.address, sol::as_args(values));
        }
    }
}

int OscBus::on(const std::string& pattern, sol::main_function cb) {
    std::lock_guard<std::mutex> lock(mMutex);
    int h = mNextHandle++;
    mSubs.push_back(Subscription{ h, pattern, std::move(cb) });
    return h;
}

void OscBus::off(int handle) {
    std::lock_guard<std::mutex> lock(mMutex);
    mSubs.erase(std::remove_if(mSubs.begin(), mSubs.end(),
        [handle](const Subscription& s) { return s.handle == handle; }),
        mSubs.end());
}

std::optional<OscArg> OscBus::last(const std::string& address) const {
    std::lock_guard<std::mutex> lock(mMutex);
    auto it = mLastValues.find(address);
    if (it == mLastValues.end()) return std::nullopt;
    return it->second;
}

std::vector<std::string> OscBus::discoveredAddresses() const {
    std::lock_guard<std::mutex> lock(mMutex);
    if (!mReceiver) return {};
    return mReceiver->addresses();
}

bool OscBus::match(const std::string& pattern, const std::string& address) {
    // Morceau par morceau, entre deux « / » : `*` ne passe pas d'un étage à l'autre.
    auto split = [](const std::string& s) {
        std::vector<std::string> out;
        size_t pos = 0;
        while (pos <= s.size()) {
            auto next = s.find('/', pos);
            if (next == std::string::npos) {
                out.push_back(s.substr(pos));
                break;
            }
            out.push_back(s.substr(pos, next - pos));
            pos = next + 1;
        }
        return out;
    };
    auto p = split(pattern);
    auto a = split(address);
    if (p.size() != a.size()) return false;
    for (size_t i = 0; i < p.size(); ++i)
        if (!globMatch(p[i], a[i])) return false;
    return true;
}

} // namespace bbfx
