#pragma once
#include <string>
#include <vector>
#include <variant>
#include <cstdint>
#include <cstring>

namespace bbfx {

/// A single argument in an OSC message.
using OscArg = std::variant<float, int32_t, std::string>;

/// A parsed OSC message.
struct OscMessage {
    std::string address;       // e.g., "/bbfx/fader/1"
    std::vector<OscArg> args;  // typed arguments
    std::string senderIp;      // populated by UdpServer (empty if unknown)
    bool handled = false;      // commande /bbfx/… déjà exécutée par un des lecteurs du port

    /// Nombre à cette place, entier ou décimal ; 0 si ce n'en est pas un.
    float getFloat(size_t i) const {
        if (i >= args.size()) return 0.0f;
        if (const auto* value = std::get_if<float>(&args[i])) return *value;
        if (const auto* value = std::get_if<int32_t>(&args[i])) return static_cast<float>(*value);
        return 0.0f;
    }

    int32_t getInt(size_t i) const {
        const auto* value = i < args.size() ? std::get_if<int32_t>(&args[i]) : nullptr;
        return value ? *value : static_cast<int32_t>(getFloat(i));
    }

    std::string getString(size_t i) const {
        const auto* value = i < args.size() ? std::get_if<std::string>(&args[i]) : nullptr;
        return value ? *value : std::string();
    }

    /// Tous les messages d'un paquet : un seul, ou un groupe (« #bundle »), même dans un autre groupe.
    static std::vector<OscMessage> parseAll(const uint8_t* data, size_t len, int depth = 0);

    /// Parse a raw OSC packet into an OscMessage. Returns false on error.
    static bool parse(const uint8_t* data, size_t len, OscMessage& out);

    /// Serialize an OscMessage into a raw OSC packet.
    static std::vector<uint8_t> serialize(const OscMessage& msg);
};

} // namespace bbfx
