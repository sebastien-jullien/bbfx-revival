#include "ArtnetWire.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>

namespace bbfx::light::artnet {

namespace {

constexpr std::uint16_t kPoll = 0x2000, kReply = 0x2100, kDmx = 0x5000, kSync = 0x5200;
constexpr std::size_t kReplySize = 239, kLeastReply = 207;

std::uint8_t low(std::size_t value) { return static_cast<std::uint8_t>(value & 0xFF); }

Bytes head(std::uint16_t code) {
    return {'A', 'r', 't', '-', 'N', 'e', 't', 0, low(code), low(code >> 8)};     // octet faible d'abord
}

Bytes versioned(std::uint16_t code) {
    auto bytes = head(code);
    bytes.insert(bytes.end(), {0, 14});
    return bytes;
}

void put(Bytes& bytes, std::size_t at, const std::string& text, std::size_t room) {
    std::copy_n(text.begin(), std::min(text.size(), room - 1), bytes.begin() + static_cast<std::ptrdiff_t>(at));
}

std::string textAt(const std::uint8_t* data, std::size_t room) {
    const auto* end = std::find(data, data + room, std::uint8_t{0});
    return {data, end};
}

} // namespace

Bytes dmx(int universe, const std::uint8_t* values, std::size_t count, std::uint8_t sequence) {
    count = std::min<std::size_t>(count, 512);
    const std::size_t length = std::max<std::size_t>(2, count + count % 2);
    auto bytes = versioned(kDmx);
    bytes.insert(bytes.end(), {sequence, 0, low(static_cast<std::size_t>(universe)), static_cast<std::uint8_t>((universe >> 8) & 0x7F), low(length >> 8), low(length)});
    bytes.insert(bytes.end(), values, values + count);
    bytes.resize(18 + length);
    return bytes;
}

Bytes poll() {
    auto bytes = versioned(kPoll);
    bytes.insert(bytes.end(), {0, 0});          // une réponse par question ; pas de messages de dépannage
    return bytes;
}

Bytes sync() {
    auto bytes = versioned(kSync);
    bytes.insert(bytes.end(), {0, 0});
    return bytes;
}

std::vector<Bytes> replies(const Device& device, int counter) {
    // Un paquet ne porte que quatre univers, et ils partagent leurs onze bits du haut.
    std::map<int, std::vector<int>> blocks;
    for (const int universe : device.outputs) blocks[universe >> 4].push_back(universe & 15);
    std::vector<std::pair<int, std::vector<int>>> pages;
    for (const auto& [block, universes] : blocks)
        for (std::size_t i = 0; i < universes.size(); i += 4)
            pages.emplace_back(block, std::vector<int>(universes.begin() + static_cast<std::ptrdiff_t>(i), universes.begin() + static_cast<std::ptrdiff_t>(std::min(i + 4, universes.size()))));
    if (pages.empty()) pages.emplace_back(0, std::vector<int>());

    std::vector<Bytes> all;
    for (std::size_t page = 0; page < pages.size() && page < 255; ++page) {
        const auto& [block, universes] = pages[page];
        auto bytes = head(kReply);
        bytes.resize(kReplySize, 0);
        for (int i = 0; i < 4; ++i) bytes[10 + i] = bytes[207 + i] = low(device.ip >> (24 - 8 * i));
        bytes[14] = low(kPort);
        bytes[15] = low(kPort >> 8);
        bytes[18] = static_cast<std::uint8_t>((block >> 4) & 0x7F);
        bytes[19] = static_cast<std::uint8_t>(block & 15);
        bytes[21] = 0xFF;                       // OemUnknown, 0x00FF : aucun numéro n'est réservé pour BBFx
        bytes[23] = 0xE0;                       // voyants normaux, univers réglés par le réseau ou le programme
        put(bytes, 26, device.name, 18);
        put(bytes, 44, device.longName, 64);
        char report[64];
        std::snprintf(report, sizeof(report), "#0001 [%04d] %s", counter % 10000, device.report.c_str());
        put(bytes, 108, report, 64);
        bytes[173] = low(universes.size());
        for (std::size_t i = 0; i < universes.size(); ++i) {
            bytes[174 + i] = 0x80;              // sort du DMX venu d'Art-Net
            bytes[182 + i] = 0x80;
            bytes[190 + i] = low(static_cast<std::size_t>(universes[i]));
        }
        bytes[200] = device.style;
        std::copy(device.mac.begin(), device.mac.end(), bytes.begin() + 201);
        bytes[211] = low(page + 1);
        bytes[212] = 0x08;                      // univers sur quinze bits
        all.push_back(std::move(bytes));
    }
    return all;
}

std::optional<Packet> read(const std::uint8_t* data, std::size_t size) {
    if (size < 10 || std::memcmp(data, "Art-Net", 8) != 0) return std::nullopt;
    Packet packet;
    switch (data[8] | data[9] << 8) {
        case kDmx: {
            if (size < 18) return std::nullopt;
            packet.kind = Packet::Kind::Dmx;
            packet.sequence = data[12];
            packet.universe = data[14] | (data[15] & 0x7F) << 8;
            packet.count = static_cast<std::size_t>(data[16] << 8 | data[17]);
            packet.values = data + 18;
            if (packet.count < 1 || packet.count > 512 || 18 + packet.count > size) return std::nullopt;
            return packet;
        }
        case kPoll:
            packet.kind = Packet::Kind::Poll;
            return packet;
        case kSync:
            packet.kind = Packet::Kind::Sync;
            return packet;
        case kReply: {
            if (size < kLeastReply) return std::nullopt;
            packet.kind = Packet::Kind::Reply;
            auto& device = packet.device;
            for (int i = 0; i < 4; ++i) device.ip = device.ip << 8 | data[10 + i];
            device.name = textAt(data + 26, 18);
            device.longName = textAt(data + 44, 64);
            device.report = textAt(data + 108, 64);
            device.style = data[200];
            std::copy_n(data + 201, 6, device.mac.begin());
            device.bindIndex = size > 211 ? std::max<std::uint8_t>(data[211], 1) : 1;
            const int block = (data[18] & 0x7F) << 8 | (data[19] & 15) << 4;
            for (std::size_t i = 0; i < 4; ++i) {
                if (data[174 + i] & 0x80) device.outputs.push_back(block | (data[190 + i] & 15));
                if (data[174 + i] & 0x40) device.inputs.push_back(block | (data[186 + i] & 15));
            }
            return packet;
        }
        default: return packet;
    }
}

} // namespace bbfx::light::artnet
