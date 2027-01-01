#include "WordPicture.h"
#include "Fonts.h"
#include "../../core/KeptGlState.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace bbfx {

static constexpr int kRows = 4;         // lignes de calcul par rangée de points

/// Remplit des contours fermés, donnés en points d'image : chaque point reçoit la part de sa surface qui est dedans.
static std::vector<std::uint8_t> filled(const std::vector<Font::Contour>& contours, int width, int height) {
    struct Cross { float x; int way; };
    std::vector<std::vector<Cross>> rows(static_cast<std::size_t>(height) * kRows);
    for (const auto& contour : contours)
        for (std::size_t i = 0; i < contour.size(); ++i) {
            auto a = contour[i], b = contour[(i + 1) % contour.size()];
            if (a.y == b.y) continue;
            const int way = a.y < b.y ? 1 : -1;
            if (way < 0) std::swap(a, b);
            const int first = std::max(static_cast<int>(std::ceil(a.y * kRows - 0.5f)), 0);
            const int last = std::min(static_cast<int>(std::ceil(b.y * kRows - 0.5f)), height * kRows);
            for (int r = first; r < last; ++r)
                rows[static_cast<std::size_t>(r)].push_back({a.x + (b.x - a.x) * ((static_cast<float>(r) + 0.5f) / kRows - a.y) / (b.y - a.y), way});
        }
    std::vector<std::uint8_t> out(static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
    std::vector<float> line(static_cast<std::size_t>(width));
    for (int y = 0; y < height; ++y) {
        std::fill(line.begin(), line.end(), 0.0f);
        for (int r = y * kRows; r < (y + 1) * kRows; ++r) {
            auto& row = rows[static_cast<std::size_t>(r)];
            std::sort(row.begin(), row.end(), [](const Cross& a, const Cross& b) { return a.x < b.x; });
            int inside = 0;
            for (std::size_t i = 0; i + 1 < row.size(); ++i) {
                inside += row[i].way;
                if (!inside) continue;
                const float from = std::clamp(row[i].x, 0.0f, static_cast<float>(width)), to = std::clamp(row[i + 1].x, 0.0f, static_cast<float>(width));
                for (int x = static_cast<int>(from); x < width && static_cast<float>(x) < to; ++x)
                    line[static_cast<std::size_t>(x)] += std::min(to, static_cast<float>(x + 1)) - std::max(from, static_cast<float>(x));
            }
        }
        for (int x = 0; x < width; ++x)
            out[static_cast<std::size_t>(y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x)] = static_cast<std::uint8_t>(std::min(line[static_cast<std::size_t>(x)] / kRows, 1.0f) * 255.0f + 0.5f);
    }
    return out;
}

bool WordPicture::draw(const std::string& words, const std::string& font, int width, int height, float size, float spacing, float lineHeight) {
    const auto asked = words + '\n' + font + '\n' + std::to_string(width) + 'x' + std::to_string(height) + ' ' + std::to_string(size) + ' ' + std::to_string(spacing) + ' ' + std::to_string(lineHeight);
    if (asked == mDrawn) return mSome;
    mDrawn = asked;
    mSome = false;
    mError.clear();
    auto text = words;
    for (std::size_t at; (at = text.find("\\n")) != std::string::npos;) text.replace(at, 2, "\n");
    std::vector<Font::Contour> contours;
    try {
        for (const auto& letter : Font::get(font)->place(text, spacing, lineHeight))
            for (auto contour : letter.glyph->contours) {
                for (auto& point : contour) point += letter.at;
                contours.push_back(std::move(contour));
            }
    } catch (const std::runtime_error& error) {
        mError = error.what();
        return false;
    }
    if (contours.empty()) return false;
    Ogre::Vector2 low(1e9f, 1e9f), high(-1e9f, -1e9f);
    for (const auto& contour : contours) for (const auto& point : contour) { low.makeFloor(point); high.makeCeil(point); }
    const auto room = high - low, middle = (high + low) * 0.5f;
    const float scale = std::clamp(size, 0.01f, 1.0f) * std::min(static_cast<float>(width) / std::max(room.x, 1e-3f), static_cast<float>(height) / std::max(room.y, 1e-3f));
    for (auto& contour : contours)
        for (auto& point : contour) point = Ogre::Vector2(static_cast<float>(width) * 0.5f + (point.x - middle.x) * scale, static_cast<float>(height) * 0.5f - (point.y - middle.y) * scale);
    const auto points = filled(contours, width, height);
    const KeptGlState kept;
    mTexture.ensure(width, height, GL_R8);
    glBindTexture(GL_TEXTURE_2D, mTexture.id());
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_RED, GL_UNSIGNED_BYTE, points.data());
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glBindTexture(GL_TEXTURE_2D, 0);
    return mSome = true;
}

void WordPicture::release() {
    mTexture.release();
    mDrawn.clear();
    mSome = false;
}

} // namespace bbfx
