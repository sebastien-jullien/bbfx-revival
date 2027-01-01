#include "SacnWire.h"

#include <algorithm>
#include <cstring>

namespace bbfx::light::sacn {

namespace {

constexpr std::uint32_t kRootData = 4, kRootExtended = 8, kFrameData = 2, kFrameSync = 1, kFrameDiscovery = 2, kListOfUniverses = 1;
constexpr std::uint8_t kAcn[16] = {0, 0x10, 0, 0, 'A', 'S', 'C', '-', 'E', '1', '.', '1', '7', 0, 0, 0};
constexpr std::size_t kPage = 512;

struct Writer {
    Bytes bytes;
    Writer& one(std::uint32_t value) { bytes.push_back(static_cast<std::uint8_t>(value)); return *this; }
    Writer& two(std::uint32_t value) { return one(value >> 8).one(value); }
    Writer& four(std::uint32_t value) { return two(value >> 16).two(value); }
    /// Un bloc : quatre bits à 7, puis sa longueur, elle-même comprise.
    Writer& block(std::size_t total) { return two(0x7000u | static_cast<std::uint32_t>(total - bytes.size())); }
    Writer& text(const std::string& value, std::size_t room) {
        const auto length = std::min(value.size(), room - 1);
        bytes.insert(bytes.end(), value.begin(), value.begin() + static_cast<std::ptrdiff_t>(length));
        bytes.resize(bytes.size() + room - length, 0);
        return *this;
    }
};

Writer root(const Source& source, std::uint32_t kind, std::size_t total) {
    Writer writer;
    writer.bytes.reserve(total);
    writer.bytes.assign(std::begin(kAcn), std::end(kAcn));
    writer.block(total).four(kind);
    writer.bytes.insert(writer.bytes.end(), source.id.begin(), source.id.end());
    return writer;
}

std::uint32_t two(const std::uint8_t* at) { return static_cast<std::uint32_t>(at[0] << 8 | at[1]); }
std::uint32_t four(const std::uint8_t* at) { return two(at) << 16 | two(at + 2); }
std::string textAt(const std::uint8_t* at) { return {at, std::find(at, at + 64, std::uint8_t{0})}; }

} // namespace

Bytes data(const Source& source, int universe, const std::uint8_t* values, std::size_t count, std::uint8_t sequence, int syncUniverse, bool ended) {
    count = std::min<std::size_t>(count, 512);
    const std::size_t total = kValuesAt + count;
    auto writer = root(source, kRootData, total);
    writer.block(total).four(kFrameData).text(source.name, 64).one(static_cast<std::uint32_t>(std::clamp(source.priority, 0, kHighestPriority)))
        .two(static_cast<std::uint32_t>(syncUniverse)).one(sequence).one(ended ? kEnded : 0).two(static_cast<std::uint32_t>(universe));
    writer.block(total).one(2).one(0xA1).two(0).two(1).two(static_cast<std::uint32_t>(count + 1)).one(0);
    writer.bytes.insert(writer.bytes.end(), values, values + count);
    return std::move(writer.bytes);
}

Bytes sync(const Source& source, int syncUniverse, std::uint8_t sequence) {
    constexpr std::size_t total = 49;
    auto writer = root(source, kRootExtended, total);
    writer.block(total).four(kFrameSync).one(sequence).two(static_cast<std::uint32_t>(syncUniverse)).two(0);
    return std::move(writer.bytes);
}

std::vector<Bytes> discovery(const Source& source, std::vector<int> universes) {
    std::sort(universes.begin(), universes.end());
    universes.erase(std::unique(universes.begin(), universes.end()), universes.end());
    const std::size_t pages = std::max<std::size_t>(1, (universes.size() + kPage - 1) / kPage);
    std::vector<Bytes> all;
    for (std::size_t page = 0; page < pages && page < 256; ++page) {
        const std::size_t first = page * kPage, last = std::min(universes.size(), first + kPage);
        const std::size_t total = 120 + (last - first) * 2;
        auto writer = root(source, kRootExtended, total);
        writer.block(total).four(kFrameDiscovery).text(source.name, 64).four(0);
        writer.block(total).four(kListOfUniverses).one(static_cast<std::uint32_t>(page)).one(static_cast<std::uint32_t>(pages - 1));
        for (std::size_t i = first; i < last; ++i) writer.two(static_cast<std::uint32_t>(universes[i]));
        all.push_back(std::move(writer.bytes));
    }
    return all;
}

std::optional<Packet> read(const std::uint8_t* data, std::size_t size) {
    if (size < 49 || std::memcmp(data, kAcn, sizeof(kAcn)) != 0) return std::nullopt;
    Packet packet;
    std::copy_n(data + 22, 16, packet.source.id.begin());
    const auto kind = four(data + 18), frame = four(data + 40);
    if (kind == kRootData && frame == kFrameData) {
        if (size < kValuesAt || data[117] != 2 || data[118] != 0xA1 || two(data + 119) != 0 || two(data + 121) != 1) return std::nullopt;
        const auto count = two(data + 123);
        if (count < 1 || count > 513 || kValuesAt + count - 1 > size) return std::nullopt;
        packet.source.name = textAt(data + 44);
        packet.source.priority = std::min<int>(data[108], kHighestPriority);        // au-delà, la norme n'en connaît pas
        packet.syncUniverse = static_cast<int>(two(data + 109));
        packet.sequence = data[kSequenceAt];
        packet.options = data[kOptionsAt];
        packet.universe = static_cast<int>(two(data + 113));
        packet.startCode = data[125];
        packet.values = data + kValuesAt;
        packet.count = count - 1;
        return packet;
    }
    if (kind != kRootExtended) return std::nullopt;
    if (frame == kFrameSync) {
        packet.kind = Packet::Kind::Sync;
        packet.sequence = data[44];
        packet.syncUniverse = static_cast<int>(two(data + 45));
        return packet;
    }
    if (frame != kFrameDiscovery || size < 120) return std::nullopt;
    packet.kind = Packet::Kind::Discovery;
    packet.source.name = textAt(data + 44);
    const std::size_t length = two(data + 112) & 0x0FFF;
    for (std::size_t at = 120; at + 2 <= std::min(size, 112 + length); at += 2) packet.universes.push_back(static_cast<int>(two(data + at)));
    return packet;
}

} // namespace bbfx::light::sacn
