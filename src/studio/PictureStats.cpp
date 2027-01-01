#include "PictureStats.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>

namespace bbfx {

PictureStats PictureStats::of(const unsigned char* pixels, int width, int height) {
    PictureStats stats;
    const auto total = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    std::vector<std::uint32_t> counts(std::size_t{1} << 15);       // cinq bits par couleur
    std::uint32_t* const count = counts.data();
    std::uint64_t light = 0, rough = 0;
    int near = 0, last = 0, before = 0, first = 0;        // clartés des points d'avant, du plus proche au quatrième
    std::size_t seen = 0;
    const unsigned char* at = pixels;
    stats.thumb.reserve(static_cast<std::size_t>(kColumns) * kRows * 3);
    for (int row = 0; row < kRows; ++row) {
        std::uint64_t cells[kColumns][3] = {};
        const int from = row * height / kRows, to = (row + 1) * height / kRows;
        for (int y = from; y < to; ++y)
            for (int column = 0; column < kColumns; ++column) {
                std::uint32_t red = 0, green = 0, blue = 0;
                const int right = (column + 1) * width / kColumns;
                for (int x = column * width / kColumns; x < right; ++x, at += 3) {
                    const int r = at[0], g = at[1], b = at[2], now = r + g + b;
                    ++count[(r >> 3 << 10) | (g >> 3 << 5) | b >> 3];
                    red += static_cast<std::uint32_t>(r);
                    green += static_cast<std::uint32_t>(g);
                    blue += static_cast<std::uint32_t>(b);
                    if (++seen > 4) rough += static_cast<std::uint32_t>(std::abs(2 * last - first - now));
                    first = before;
                    before = last;
                    last = near;
                    near = now;
                }
                cells[column][0] += red;
                cells[column][1] += green;
                cells[column][2] += blue;
            }
        for (int column = 0; column < kColumns; ++column) {
            const auto points = static_cast<std::uint64_t>(to - from) * static_cast<std::uint64_t>((column + 1) * width / kColumns - column * width / kColumns);
            for (const std::uint64_t value : cells[column]) {
                light += value;
                stats.thumb.push_back(points ? static_cast<int>(value / points) : 0);
            }
        }
    }
    std::size_t most = 0;
    for (const std::size_t same : counts) {
        most = std::max(most, same);
        if (same * 500 > total) ++stats.colors;
    }
    stats.busy = static_cast<double>(total - most) / static_cast<double>(total);
    stats.mean = static_cast<double>(light) / 3.0 / static_cast<double>(total);
    stats.grain = static_cast<double>(rough) / 6.0 / static_cast<double>(total);
    return stats;
}

double PictureStats::change(const unsigned char* one, const unsigned char* other, std::size_t count) {
    std::uint64_t sum = 0;
    for (std::size_t i = 0; i < count; ++i) sum += static_cast<std::uint32_t>(std::abs(one[i] - other[i]));
    return static_cast<double>(sum) / static_cast<double>(count);
}

} // namespace bbfx
