#include "DmxTape.h"
#include "SacnWire.h"
#include "../core/Language.h"

#include <mz.h>
#include <mz_crypt.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <stdexcept>

namespace bbfx::light {

namespace {

constexpr std::size_t kBetweenMarks = 512 << 10;                    // octets
constexpr std::uint64_t kLongest = 7ull * 24 * 3600 * 1'000'000;    // une semaine

std::runtime_error damaged() { return std::runtime_error(tr("This recording is damaged.")); }

/// Des octets lus sans confiance : faux au bout du fichier, une exception pour ce qui n'a pas de sens.
struct Wire {
    const std::uint8_t *at, *end;

    bool number(std::uint64_t& value) {
        value = 0;
        for (int shift = 0; shift < 49; shift += 7) {
            if (at == end) return false;
            const auto byte = *at++;
            value |= static_cast<std::uint64_t>(byte & 127) << shift;
            if (byte < 128) return true;
        }
        throw damaged();
    }

    bool values(DmxTape::Page& page) {
        std::uint64_t left = 0, skipped = 0, length = 0;
        if (!number(left)) return false;
        page.heard = left > 0;
        ++page.arrivals;
        for (std::size_t channel = 0; left > 1; --left, channel += length) {
            if (!number(skipped) || !number(length)) return false;
            if (!length || skipped > page.values.size() || length > page.values.size() || channel + skipped + length > page.values.size()) throw damaged();
            if (static_cast<std::uint64_t>(end - at) < length) return false;
            channel += skipped;
            std::copy_n(at, length, page.values.begin() + static_cast<std::ptrdiff_t>(channel));
            at += length;
        }
        return true;
    }
};

} // namespace

DmxTape::DmxTape(const std::filesystem::path& file) {
    std::error_code ec;
    const auto size = std::filesystem::file_size(file, ec);
    std::ifstream in(file, std::ios::binary);
    if (ec || !in) throw std::runtime_error(tr("The file cannot be opened."));
    if (size > kLargest) throw std::runtime_error(tr("The file is too large."));
    mBytes.resize(static_cast<std::size_t>(size));
    if (!in.read(reinterpret_cast<char*>(mBytes.data()), static_cast<std::streamsize>(size))) throw std::runtime_error(tr("The file cannot be opened."));

    const auto* const first = mBytes.data() + kMagic.size() + 1;     // après l'octet « fini »
    if (mBytes.size() <= kMagic.size() || std::memcmp(mBytes.data(), kMagic.data(), kMagic.size() - 1) != 0) throw std::runtime_error(tr("This is not a DMX recording."));
    if (mBytes[kMagic.size() - 1] != static_cast<std::uint8_t>(kMagic.back())) throw std::runtime_error(tr("This recording was made by a newer version of BBFx."));
    if (first[-1] > 1) throw damaged();

    Wire wire{first, mBytes.data() + mBytes.size()};
    if (!wire.number(mStarted)) throw damaged();                     // l'heure du show, sans borne : une installation tourne des mois
    mMarks.push_back({0, wire.at, {}});
    mEnd = wire.at;
    std::vector<Page> pages;
    bool ended = false;
    for (std::uint64_t elapsed = 0, number = 0; !ended && wire.number(elapsed) && wire.number(number);) {
        if (mLength + elapsed > kLongest) throw damaged();
        if (number == 0) {                                          // la fin : rien après, et rien d'abîmé avant
            if (wire.end - wire.at != 4) throw damaged();
            const auto check = checked(0, first, wire.at);
            for (int i = 0; i < 4; ++i) if (wire.at[i] != static_cast<std::uint8_t>(check >> 8 * i)) throw damaged();
            mLength += elapsed;
            ended = true;
            continue;
        }
        const auto [place, isNew] = mPlaces.try_emplace(number, pages.size());
        if (isNew) {
            if (number > numberOf({true, sacn::kLastUniverse}) || pages.size() == kMostPages) throw damaged();
            pages.emplace_back();
            mKeys.emplace_back(number % 2 == 0, static_cast<int>((number - 1) / 2));
        }
        if (!wire.values(pages[place->second])) {                   // coupée au milieu
            if (isNew) {
                mPlaces.erase(place);
                mKeys.pop_back();
            }
            break;
        }
        mLength += elapsed;
        mEnd = wire.at;
        if (static_cast<std::size_t>(mEnd - mMarks.back().at) >= std::max(kBetweenMarks, 4 * sizeof(Page) * pages.size())) mMarks.push_back({mLength, mEnd, pages});
    }
    if (first[-1] == 1 && !ended) throw damaged();
    if (mKeys.empty()) throw std::runtime_error(tr("This recording is empty."));
}

std::uint32_t DmxTape::checked(std::uint32_t before, const std::uint8_t* from, const std::uint8_t* to) {
    while (from != to) {
        const auto part = std::min<std::ptrdiff_t>(to - from, 1 << 30);
        before = mz_crypt_crc32_update(before, from, static_cast<std::int32_t>(part));
        from += part;
    }
    return before;
}

// ── Lire ──

DmxTape::Head::Head(std::shared_ptr<const DmxTape> tape) : mTape(std::move(tape)), mAt(mTape->mMarks.front().at), mPages(mTape->mKeys.size()) {}

void DmxTape::Head::go(double seconds) {
    const auto wanted = static_cast<std::uint64_t>(std::llround(std::clamp(seconds, 0.0, mTape->seconds()) * 1e6));
    const auto& marks = mTape->mMarks;
    const auto& mark = *std::prev(std::upper_bound(marks.begin(), marks.end(), wanted, [](std::uint64_t time, const Mark& one) { return time < one.time; }));
    if (wanted < mTime || mark.at > mAt) {
        mAt = mark.at;
        mTime = mark.time;
        for (std::size_t i = 0; i < mPages.size(); ++i) {
            const auto count = mPages[i].arrivals + 1;              // pour qui les compte, c'est du nouveau
            mPages[i] = i < mark.pages.size() ? mark.pages[i] : Page{};
            mPages[i].arrivals = count;
        }
    }
    Wire wire{mAt, mTape->mEnd};
    for (std::uint64_t elapsed = 0, number = 0; mAt != wire.end; mAt = wire.at) {
        if (!wire.number(elapsed) || !wire.number(number) || mTime + elapsed > wanted) break;
        mTime += elapsed;
        wire.values(mPages[mTape->mPlaces.at(number)]);
    }
}

const DmxTape::Page* DmxTape::Head::page(bool sacn, int universe) const {
    const auto at = mTape->mPlaces.find(numberOf({sacn, universe}));
    return at == mTape->mPlaces.end() ? nullptr : &mPages[at->second];
}

} // namespace bbfx::light
