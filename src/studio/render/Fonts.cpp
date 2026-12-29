#include "Fonts.h"
#include "../../core/Language.h"

#include <OgreResourceGroupManager.h>
#include <OgreDataStream.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <numeric>
#include <stdexcept>

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#pragma warning(push, 0)
#include <stb_truetype.h>
#pragma warning(pop)

namespace bbfx {

// ── Lecture ──

Font::Font(const std::string& file, std::vector<unsigned char> data) : mData(std::move(data)), mInfo(std::make_unique<stbtt_fontinfo>()) {
    const int offset = mData.size() > 12 ? stbtt_GetFontOffsetForIndex(mData.data(), 0) : -1;
    if (offset < 0 || !stbtt_InitFont(mInfo.get(), mData.data(), offset)) throw std::runtime_error(trWith("\"{}\" is not a font BBFx can read", file));
    // Hauteur d'une majuscule ; à défaut, sept dixièmes du corps.
    int x0, y0, x1, y1;
    const bool capital = stbtt_GetCodepointBox(mInfo.get(), 'H', &x0, &y0, &x1, &y1) && y1 > 0;
    mScale = capital ? 1.0f / y1 : stbtt_ScaleForPixelHeight(mInfo.get(), 1.4f);
}

Font::~Font() = default;

std::shared_ptr<const Font> Font::get(const std::string& file) {
    static std::map<std::string, std::shared_ptr<const Font>> sKnown;
    if (const auto known = sKnown.find(file); known != sKnown.end()) return known->second;
    std::vector<unsigned char> data;
    const std::filesystem::path path(std::u8string(file.begin(), file.end()));
    if (path.has_parent_path()) {
        std::ifstream in(path, std::ios::binary);
        if (!in) throw std::runtime_error(trWith("cannot open the font \"{}\"", file));
        data.assign(std::istreambuf_iterator<char>(in), {});
    } else {
        auto& groups = Ogre::ResourceGroupManager::getSingleton();
        std::string name = file;
        if (!groups.resourceExistsInAnyGroup(name))         // « Anton » suffit pour Anton-Regular.ttf
            for (const auto& known : library())
                if (!file.empty() && known.compare(0, file.size(), file) == 0 && (known[file.size()] == '.' || known[file.size()] == '-')) { name = known; break; }
        if (!groups.resourceExistsInAnyGroup(name)) throw std::runtime_error(trWith("no font is called \"{}\"", file));
        const auto stream = groups.openResource(name, groups.findGroupContainingResource(name));
        data.resize(stream->size());
        stream->read(data.data(), data.size());
    }
    return sKnown[file] = std::shared_ptr<const Font>(new Font(file, std::move(data)));
}

std::vector<std::string> Font::library() {
    std::vector<std::string> names;
    auto& groups = Ogre::ResourceGroupManager::getSingleton();
    for (const auto& group : groups.getResourceGroups())
        for (const char* kind : {"*.ttf", "*.otf"}) {
            const auto found = groups.findResourceNames(group, kind);
            names.insert(names.end(), found->begin(), found->end());
        }
    std::sort(names.begin(), names.end());
    names.erase(std::unique(names.begin(), names.end()), names.end());
    return names;
}

const Font::Glyph& Font::glyph(int index) const {
    if (const auto known = mGlyphs.find(index); known != mGlyphs.end()) return known->second;
    Glyph out;
    int advance = 0, bearing = 0;
    stbtt_GetGlyphHMetrics(mInfo.get(), index, &advance, &bearing);
    out.advance = advance * mScale;
    stbtt_vertex* points = nullptr;
    const int count = stbtt_GetGlyphShape(mInfo.get(), index, &points);
    const auto at = [this](int x, int y) { return Ogre::Vector2(x * mScale, y * mScale); };
    for (int i = 0; i < count; ++i) {
        const auto& p = points[i];
        const auto end = at(p.x, p.y);
        if (p.type == STBTT_vmove) { out.contours.emplace_back(1, end); continue; }
        auto& contour = out.contours.back();
        const auto start = contour.back();
        const auto one = at(p.cx, p.cy), two = at(p.cx1, p.cy1);
        const float bend = (one - start).length() + (end - one).length();
        const int steps = p.type == STBTT_vline ? 1 : std::clamp(static_cast<int>(std::ceil(bend * 14.0f)), 3, 12);
        for (int s = 1; s <= steps; ++s) {
            const float t = static_cast<float>(s) / steps, u = 1.0f - t;
            if (p.type == STBTT_vline) contour.push_back(end);
            else if (p.type == STBTT_vcurve) contour.push_back(start * (u * u) + one * (2.0f * u * t) + end * (t * t));
            else contour.push_back(start * (u * u * u) + one * (3.0f * u * u * t) + two * (3.0f * u * t * t) + end * (t * t * t));
        }
    }
    stbtt_FreeShape(mInfo.get(), points);
    for (auto& contour : out.contours) {
        contour.erase(std::unique(contour.begin(), contour.end(), [](const auto& a, const auto& b) { return (a - b).squaredLength() < 1e-8f; }), contour.end());
        if (contour.size() > 1 && (contour.front() - contour.back()).squaredLength() < 1e-8f) contour.pop_back();
    }
    std::erase_if(out.contours, [](const Contour& c) { return c.size() < 3 || std::abs(signedArea(c)) < 1e-6f; });
    orient(out.contours);
    return mGlyphs[index] = std::move(out);
}

static std::vector<int> codepoints(const std::string& text) {
    std::vector<int> out;
    for (std::size_t i = 0; i < text.size();) {
        const auto lead = static_cast<unsigned char>(text[i++]);
        const int more = lead < 0x80 ? 0 : lead < 0xE0 ? 1 : lead < 0xF0 ? 2 : 3;
        int code = more == 0 ? lead : lead & (0x3F >> more);
        for (int k = 0; k < more && i < text.size(); ++k) code = (code << 6) | (static_cast<unsigned char>(text[i++]) & 0x3F);
        out.push_back(code);
    }
    return out;
}

std::vector<Font::Letter> Font::place(const std::string& text, float spacing, float lineHeight) const {
    std::vector<Letter> letters;
    std::vector<std::size_t> starts{0};
    std::vector<float> widths;
    float x = 0.0f;
    int before = 0, line = 0;
    const auto endLine = [&] { widths.push_back(x > 0.0f ? x - spacing : 0.0f); x = 0.0f; before = 0; };
    for (const int code : codepoints(text)) {
        if (code == '\r') continue;
        if (code == '\n') { endLine(); ++line; starts.push_back(letters.size()); continue; }
        const int index = stbtt_FindGlyphIndex(mInfo.get(), code);
        if (before) x += stbtt_GetGlyphKernAdvance(mInfo.get(), before, index) * mScale;
        const auto& shape = glyph(index);
        if (!shape.contours.empty()) letters.push_back({&shape, {x, 0.0f}, line});
        x += shape.advance + spacing;
        before = index;
    }
    endLine();
    starts.push_back(letters.size());
    for (std::size_t l = 0; l < widths.size(); ++l)
        for (std::size_t i = starts[l]; i < starts[l + 1]; ++i) {
            letters[i].at.x -= widths[l] * 0.5f;
            letters[i].at.y = (line * 0.5f - static_cast<float>(l)) * lineHeight - 0.5f;
        }
    return letters;
}

// ── Remplissage ──

float signedArea(const Font::Contour& contour) {
    float sum = 0.0f;
    for (std::size_t i = 0, j = contour.size() - 1; i < contour.size(); j = i++) sum += contour[j].x * contour[i].y - contour[i].x * contour[j].y;
    return sum * 0.5f;
}

static bool inside(const Font::Contour& contour, const Ogre::Vector2& p) {
    bool in = false;
    for (std::size_t i = 0, j = contour.size() - 1; i < contour.size(); j = i++) {
        const auto &a = contour[i], &b = contour[j];
        if ((a.y > p.y) != (b.y > p.y) && p.x < (b.x - a.x) * (p.y - a.y) / (b.y - a.y) + a.x) in = !in;
    }
    return in;
}

/// Combien d'autres contours entourent celui-ci : un nombre pair fait un plein, impair un trou.
static int depthOf(const std::vector<Font::Contour>& contours, std::size_t which) {
    int depth = 0;
    for (std::size_t i = 0; i < contours.size(); ++i)
        if (i != which && std::abs(signedArea(contours[i])) > std::abs(signedArea(contours[which])) && inside(contours[i], contours[which][0])) ++depth;
    return depth;
}

void orient(std::vector<Font::Contour>& contours) {
    std::vector<bool> hole(contours.size());
    for (std::size_t i = 0; i < contours.size(); ++i) hole[i] = depthOf(contours, i) % 2;
    for (std::size_t i = 0; i < contours.size(); ++i)
        if ((signedArea(contours[i]) > 0.0f) == hole[i]) std::reverse(contours[i].begin(), contours[i].end());
}

static float turn(const Ogre::Vector2& a, const Ogre::Vector2& b, const Ogre::Vector2& c) { return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); }
static bool covers(const Ogre::Vector2& a, const Ogre::Vector2& b, const Ogre::Vector2& c, const Ogre::Vector2& p) {
    return turn(a, b, p) >= 0.0f && turn(b, c, p) >= 0.0f && turn(c, a, p) >= 0.0f;
}
static bool crosses(const Ogre::Vector2& a, const Ogre::Vector2& b, const Ogre::Vector2& c, const Ogre::Vector2& d) {
    return turn(a, b, c) * turn(a, b, d) < 0.0f && turn(c, d, a) * turn(c, d, b) < 0.0f;
}

std::vector<int> fillShape(const std::vector<Font::Contour>& contours) {
    std::vector<Ogre::Vector2> points;
    std::vector<int> first;
    for (const auto& contour : contours) {
        first.push_back(static_cast<int>(points.size()));
        points.insert(points.end(), contour.begin(), contour.end());
    }
    std::vector<int> triangles;
    for (std::size_t o = 0; o < contours.size(); ++o) {
        if (signedArea(contours[o]) <= 0.0f) continue;
        std::vector<int> ring(contours[o].size());
        std::iota(ring.begin(), ring.end(), first[o]);

        // Chaque trou est rattaché au plein qui l'entoure par une coupure, du plus à droite au plus à gauche.
        std::vector<std::size_t> holes;
        for (std::size_t h = 0; h < contours.size(); ++h)
            if (signedArea(contours[h]) < 0.0f && inside(contours[o], contours[h][0]) && depthOf(contours, h) == depthOf(contours, o) + 1) holes.push_back(h);
        const auto rightmost = [&](std::size_t h) {
            return static_cast<int>(std::max_element(contours[h].begin(), contours[h].end(), [](const auto& a, const auto& b) { return a.x < b.x; }) - contours[h].begin());
        };
        std::sort(holes.begin(), holes.end(), [&](std::size_t a, std::size_t b) { return contours[a][rightmost(a)].x > contours[b][rightmost(b)].x; });
        for (const auto h : holes) {
            const int start = rightmost(h), size = static_cast<int>(contours[h].size());
            const auto from = contours[h][start];
            // Le point visible le plus proche du contour déjà rattaché.
            int best = -1;
            float nearest = 1e30f;
            for (std::size_t i = 0; i < ring.size(); ++i) {
                const auto& to = points[ring[i]];
                const float apart = (to - from).squaredLength();
                if (apart >= nearest) continue;
                const auto &before = points[ring[(i + ring.size() - 1) % ring.size()]], &after = points[ring[(i + 1) % ring.size()]];
                const bool convex = turn(before, to, after) >= 0.0f;
                const bool sees = convex ? turn(before, to, from) > 0.0f && turn(to, after, from) > 0.0f
                                         : turn(before, to, from) > 0.0f || turn(to, after, from) > 0.0f;
                if (!sees) continue;
                bool open = true;
                for (std::size_t k = 0; k < ring.size() && open; ++k) open = !crosses(from, to, points[ring[k]], points[ring[(k + 1) % ring.size()]]);
                for (std::size_t other : holes)
                    for (std::size_t k = 0; k < contours[other].size() && open; ++k)
                        open = !crosses(from, to, contours[other][k], contours[other][(k + 1) % contours[other].size()]);
                if (open) { best = static_cast<int>(i); nearest = apart; }
            }
            if (best < 0) continue;
            std::vector<int> joined(ring.begin(), ring.begin() + best + 1);
            for (int k = 0; k <= size; ++k) joined.push_back(first[h] + (start + k) % size);
            joined.insert(joined.end(), ring.begin() + best, ring.end());
            ring = std::move(joined);
        }

        // Oreille après oreille ; si aucune n'est nette, la moins mauvaise passe, pour finir toujours.
        std::size_t at = 0, stuck = 0;
        while (ring.size() > 2) {
            const std::size_t n = ring.size(), i = at % n, p = (i + n - 1) % n, q = (i + 1) % n;
            const auto &a = points[ring[p]], &b = points[ring[i]], &c = points[ring[q]];
            const float area = turn(a, b, c);
            bool ear = area > 0.0f;
            for (std::size_t k = 0; k < n && ear; ++k) {
                if (k == p || k == i || k == q) continue;
                const auto& other = points[ring[k]];
                if ((other - a).squaredLength() < 1e-12f || (other - b).squaredLength() < 1e-12f || (other - c).squaredLength() < 1e-12f) continue;
                ear = !covers(a, b, c, other);
            }
            if (ear || std::abs(area) < 1e-10f || stuck > n) {
                if (area > 1e-10f) triangles.insert(triangles.end(), {ring[p], ring[i], ring[q]});
                ring.erase(ring.begin() + static_cast<std::ptrdiff_t>(i));
                stuck = 0;
            } else {
                ++at;
                ++stuck;
            }
        }
    }
    return triangles;
}

} // namespace bbfx
