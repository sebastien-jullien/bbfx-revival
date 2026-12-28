// Fabrique les douze boucles vidéo originales du pack : loops <dossier> [nom] [images] [largeur] [hauteur]. Chaque motif
// ne dépend du temps que par un angle qui fait un tour complet : la dernière image rejoint exactement la première.
// loops --write <fichier.ogg> <largeur> <hauteur> <images par seconde> : écrit les images reçues, en plans yuv420p.

#include "video/TheoraWriter.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <exception>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace {

constexpr float kTurn = 6.28318530718f;

struct V2 { float x, y; };
struct V3 { float x, y, z; };
V2 operator+(V2 a, V2 b) { return {a.x + b.x, a.y + b.y}; }
V2 operator*(V2 a, float k) { return {a.x * k, a.y * k}; }
V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V3 operator*(V3 a, float k) { return {a.x * k, a.y * k, a.z * k}; }
V3 operator*(V3 a, V3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
float length(V2 a) { return std::sqrt(a.x * a.x + a.y * a.y); }
float fract(float v) { return v - std::floor(v); }
float mix(float a, float b, float t) { return a + (b - a) * t; }
V3 mix(V3 a, V3 b, float t) { return a * (1.0f - t) + b * t; }
float step(float edge, float low, float high) {       // de 0 à 1 entre `low` et `high`, adouci
    const float t = std::clamp((edge - low) / (high - low), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}
V2 turned(V2 p, float a) { const float c = std::cos(a), s = std::sin(a); return {p.x * c - p.y * s, p.x * s + p.y * c}; }

float chance(int x, int y, int z = 0, int w = 0) {
    std::uint32_t h = static_cast<std::uint32_t>(x) * 73856093u ^ static_cast<std::uint32_t>(y) * 19349663u
        ^ static_cast<std::uint32_t>(z) * 83492791u ^ static_cast<std::uint32_t>(w) * 2971215073u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h = (h ^ (h >> 15)) * 2246822519u;
    return static_cast<float>((h ^ (h >> 16)) & 0xffffff) / 16777216.0f;
}

/// Bruit doux de l'image et d'un point qui tourne sur un cercle : il revient à son départ.
float noise(V2 p, V2 way) {
    const float in[4] = {p.x, p.y, way.x + 40.0f, way.y + 40.0f};
    int cell[4];
    float part[4];
    for (int i = 0; i < 4; ++i) {
        const float whole = std::floor(in[i]);
        cell[i] = static_cast<int>(whole);
        const float t = in[i] - whole;
        part[i] = t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);
    }
    float sum = 0.0f;
    for (int corner = 0; corner < 16; ++corner) {
        float weight = 1.0f;
        for (int i = 0; i < 4; ++i) weight *= corner >> i & 1 ? part[i] : 1.0f - part[i];
        if (weight > 0.0f) sum += weight * chance(cell[0] + (corner & 1), cell[1] + (corner >> 1 & 1), cell[2] + (corner >> 2 & 1), cell[3] + (corner >> 3 & 1));
    }
    return sum;
}
float cloud(V2 p, V2 way, int layers) {
    float sum = 0.0f, size = 0.5f, whole = 0.0f;
    for (int i = 0; i < layers; ++i, size *= 0.5f) {
        sum += noise(p, way) * size;
        whole += size;
        p = turned(p, 0.6f) * 2.03f + V2{17.3f, 9.1f};
        way = way * 1.15f;
    }
    return sum / whole;
}

/// Des couleurs qui se suivent sans rupture autour du cercle (cosinus).
V3 wheel(float t, V3 phase) {
    return {0.5f + 0.5f * std::cos(kTurn * (t + phase.x)), 0.5f + 0.5f * std::cos(kTurn * (t + phase.y)), 0.5f + 0.5f * std::cos(kTurn * (t + phase.z))};
}

// Chaque boucle : `p` va de -1 à 1 en hauteur, `t` de 0 à 1 sur toute la boucle.
using Loop = V3 (*)(V2 p, float t);
V2 round(float t, float radius) { return {std::cos(t * kTurn) * radius, std::sin(t * kTurn) * radius}; }

V3 liquid(V2 p, float t) {
    const V2 way = round(t, 0.9f);
    const float a = cloud(p * 1.4f, way, 4), b = cloud(p * 1.4f + V2{5.2f, 1.3f}, way, 4);
    const float c = cloud(p * 1.6f + V2{a * 3.2f, b * 3.2f}, way, 5);
    const float fold = std::fabs(fract(c * 5.0f) - 0.5f) * 2.0f, line = std::pow(1.0f - fold, 6.0f);
    return wheel(c * 1.6f + a * 0.4f, {0.02f, 0.18f, 0.42f}) * (0.25f + 0.9f * b) + V3{1.0f, 0.95f, 0.9f} * line * 0.45f;
}
V3 lava(V2 p, float t) {
    const V2 way = round(t, 0.7f);
    const float warp = cloud(p * 1.2f, way, 4), c = cloud(p * 2.0f + V2{warp * 2.6f, warp * 1.4f}, way, 6);
    const float crack = std::pow(1.0f - std::fabs(c * 2.0f - 1.0f), 9.0f), heat = step(warp, 0.35f, 0.75f);
    return V3{0.05f, 0.012f, 0.01f} * (0.5f + c) + mix({1.0f, 0.16f, 0.02f}, {1.0f, 0.78f, 0.25f}, crack) * crack * (0.4f + 1.5f * heat);
}
V3 ink(V2 p, float t) {
    const V2 way = round(t, 0.8f);
    const V2 q{cloud(p * 1.1f, way, 4), cloud(p * 1.1f + V2{3.1f, 7.7f}, way, 4)};
    const float c = cloud(p * 1.3f + q * 4.0f, way, 6), drop = step(c, 0.38f, 0.62f), edge = std::exp(-std::pow((c - 0.5f) * 26.0f, 2.0f));
    const V3 color = mix(V3{0.05f, 0.18f, 0.62f}, V3{0.85f, 0.08f, 0.42f}, step(q.x, 0.35f, 0.65f));
    return mix(V3{0.96f, 0.95f, 0.92f}, color, drop) * (1.0f - 0.35f * edge) ;
}
V3 rings(V2 p, float t) {
    V3 sum{0.0f, 0.0f, 0.0f};
    for (int i = 0; i < 5; ++i) {
        const float a = kTurn * (i / 5.0f), r = 0.42f + 0.14f * std::sin(kTurn * (t + i * 0.2f));
        const V2 center{std::cos(a + t * kTurn) * 0.34f, std::sin(a + t * kTurn) * 0.34f};
        const float d = length(p + center * -1.0f), ring = std::fabs(d - r), beat = 0.6f + 0.4f * std::cos(kTurn * (2.0f * t + i * 0.2f));
        const float light = 0.0065f / (ring + 0.004f) * beat + 0.0025f / (std::fabs(d - r * 0.6f) + 0.006f);
        sum = sum + wheel(i / 5.0f, {0.0f, 0.33f, 0.62f}) * std::min(light, 2.2f);
    }
    const float edge = 1.0f - step(length(p), 1.0f, 1.5f);
    return sum * edge * 0.8f;
}
V3 stripes(V2 p, float t) {
    const V2 q = turned(p, 0.6f);
    const float wide = q.x * 4.0f + 0.35f * std::sin(q.y * 3.0f + t * kTurn), id = std::floor(wide - t * 6.0f), at = fract(wide - t * 6.0f);
    const int which = ((static_cast<int>(id) % 6) + 6) % 6;
    const float fill = step(at, 0.02f, 0.06f) * (1.0f - step(at, 0.62f, 0.66f));
    // Trois couleurs seulement, la crème entre les deux autres : lisible de loin, jamais arc-en-ciel.
    const V3 color = which % 2 ? V3{1.0f, 0.90f, 0.74f} : which % 4 == 0 ? V3{1.0f, 0.10f, 0.36f} : V3{0.05f, 0.42f, 0.95f};
    return color * fill * (0.55f + 0.45f * at) + V3{0.02f, 0.02f, 0.03f};
}
V3 sunsetGrid(V2 p, float t) {
    const float ground = -0.12f;
    if (p.y > ground) {
        const V2 sun{p.x, p.y - 0.28f};
        const float d = length(sun), disc = 1.0f - step(d, 0.42f, 0.428f), cut = sun.y < 0.08f && fract(sun.y * 11.0f + t * 2.0f) < 0.42f - sun.y * 0.6f ? 0.0f : 1.0f;
        const V3 sky = mix(V3{0.36f, 0.05f, 0.30f}, V3{0.02f, 0.01f, 0.09f}, step(p.y, ground, 0.9f));
        const float star = chance(static_cast<int>((p.x + 4.0f) * 160.0f), static_cast<int>(p.y * 160.0f + 400.0f));
        const float twinkle = star > 0.9975f ? (0.5f + 0.5f * std::sin(kTurn * (t * 3.0f + star * 400.0f))) * step(p.y, 0.1f, 0.5f) : 0.0f;
        return sky + V3{1.0f, 0.22f, 0.45f} * std::exp(-d * 3.0f) * 0.55f + mix(V3{1.0f, 0.12f, 0.5f}, V3{1.0f, 0.85f, 0.25f}, step(sun.y, -0.4f, 0.42f)) * disc * cut + V3{1, 1, 1} * twinkle * (1.0f - disc);
    }
    const float depth = 0.55f / (ground - p.y + 0.012f), across = p.x * depth;
    const float along = std::fabs(fract(depth * 1.2f + t * 8.0f) - 0.5f), side = std::fabs(fract(across * 1.4f) - 0.5f);
    const float thin = 0.012f * depth + 0.012f, line = std::max(1.0f - step(along, 0.0f, thin * 1.6f), 1.0f - step(side, 0.0f, thin * 1.6f));
    const float far = std::exp(-depth * 0.06f);
    return V3{0.03f, 0.005f, 0.06f} + V3{0.15f, 0.9f, 1.0f} * line * far + V3{1.0f, 0.15f, 0.55f} * std::exp((p.y - ground) * 9.0f) * 0.5f;
}
V3 tunnel(V2 p, float t) {
    const V2 q = p + round(t, 0.12f);
    const float r = length(q) + 0.001f, a = std::atan2(q.y, q.x) / kTurn, depth = 0.42f / r + t * 6.0f;
    const float ring = std::floor(depth), cell = std::floor((a + 0.5f) * 16.0f + ring * 0.5f), in = fract(depth), on = fract((a + 0.5f) * 16.0f + ring * 0.5f);
    const int turnRing = ((static_cast<int>(ring) % 6) + 6) % 6;
    const float lit = chance(static_cast<int>(cell) % 16, turnRing) > 0.55f ? 1.0f : 0.12f;
    const float frame = step(in, 0.04f, 0.10f) * (1.0f - step(in, 0.86f, 0.94f)) * step(on, 0.04f, 0.10f) * (1.0f - step(on, 0.90f, 0.96f));
    return wheel(turnRing / 6.0f, {0.55f, 0.72f, 0.92f}) * frame * lit * std::min(r * 1.9f, 1.3f);
}
V3 kaleido(V2 p, float t) {
    const float r = length(p);
    float a = std::atan2(p.y, p.x) + t * kTurn / 8.0f;
    const float slice = kTurn / 8.0f;
    a = std::fabs(std::fmod(a + kTurn * 4.0f, slice) - slice * 0.5f);
    V2 q{std::cos(a) * r, std::sin(a) * r};
    const V2 way = round(t, 0.7f);
    const float c = cloud(q * 2.6f + way * 0.3f, way, 4), d = cloud(q * 5.0f + V2{c * 2.0f, 0.0f}, way, 3);
    const float petal = std::pow(1.0f - std::fabs(fract(r * 3.0f - t * 2.0f + c * 1.5f) - 0.5f) * 2.0f, 3.0f);
    // Les couleurs d'un vitrail : la nuit, le bleu, le rubis, l'or.
    const float hue = fract(c * 1.3f + r * 0.45f - t) * 4.0f;
    const V3 glass[5] = {{0.03f, 0.03f, 0.16f}, {0.05f, 0.16f, 0.72f}, {0.78f, 0.05f, 0.30f}, {1.0f, 0.58f, 0.14f}, {0.03f, 0.03f, 0.16f}};
    const int part = std::min(static_cast<int>(hue), 3);
    return mix(glass[part], glass[part + 1], step(hue - part, 0.0f, 1.0f)) * (0.35f + 0.9f * d) + V3{1.0f, 0.85f, 0.6f} * petal * 0.5f * (1.0f - step(r, 0.9f, 1.7f));
}
V3 sparks(V2 p, float t) {
    V3 sum{0.01f, 0.006f, 0.02f};
    for (int layer = 0; layer < 4; ++layer) {
        const float size = 3.0f + layer * 2.2f, speed = static_cast<float>(2 + layer);
        const V2 q{p.x * size + layer * 7.3f, p.y * size - t * speed * 4.0f};
        const int cx = static_cast<int>(std::floor(q.x)), cy = static_cast<int>(std::floor(q.y)), loop = static_cast<int>(speed) * 4;
        for (int y = cy - 1; y <= cy + 1; ++y)
            for (int x = cx - 1; x <= cx + 1; ++x) {
                const int row = ((y % loop) + loop) % loop;
                const V2 at{x + 0.2f + 0.6f * chance(x, row, layer), y + 0.2f + 0.6f * chance(row, x, layer + 9)};
                const V2 d{(q.x - at.x) * 1.6f, (q.y - at.y) * 0.55f};
                const float glow = 0.5f + 0.5f * std::sin(kTurn * (t * 4.0f + chance(x, row, layer + 3)));
                sum = sum + mix(V3{1.0f, 0.35f, 0.08f}, V3{1.0f, 0.85f, 0.4f}, chance(x, row, 5)) * (0.0035f / (d.x * d.x + d.y * d.y + 0.0016f)) * glow * (0.16f + 0.05f * layer);
            }
    }
    return sum;
}
V3 city(V2 p, float t) {
    V3 color = mix(V3{0.10f, 0.02f, 0.16f}, V3{0.005f, 0.005f, 0.03f}, step(p.y, -0.6f, 1.0f));
    for (int layer = 0; layer < 4; ++layer) {
        const float depth = 4.0f - layer, size = 3.2f + depth * 1.6f, x = p.x * size + t * (4.0f - depth + 1.0f) * 4.0f;
        const int loop = static_cast<int>(4.0f - depth + 1.0f) * 4, raw = static_cast<int>(std::floor(x)), id = ((raw % (loop * 4)) + loop * 4) % loop;
        const float tall = -0.75f + (0.35f + chance(id, layer, 2) * 0.95f) * (0.62f + depth * 0.13f), in = fract(x);
        if (p.y > tall || in < 0.05f || in > 0.95f) continue;
        color = V3{0.012f, 0.012f, 0.03f} * (depth * 0.7f);
        const float columns = 5.0f, rows = 9.0f + depth * 7.0f;
        const int wx = static_cast<int>((in - 0.05f) / 0.9f * columns), wy = static_cast<int>(std::floor((p.y + 2.0f) * rows));
        const float u = fract((in - 0.05f) / 0.9f * columns), v = fract((p.y + 2.0f) * rows), seed = chance(id * 11 + wx, wy, layer);
        const float on = seed > 0.55f ? 0.4f + 0.6f * step(std::sin(kTurn * (t + seed * 7.0f)), -0.4f, 0.2f) : 0.0f;
        if (u > 0.2f && u < 0.8f && v > 0.25f && v < 0.8f) color = color + wheel(0.08f * chance(id, 4) + (chance(id, 7, layer) > 0.6f ? 0.5f : 0.0f), {0.0f, 0.12f, 0.4f}) * on * (1.15f - depth * 0.2f);
    }
    return color;
}
V3 glitch(V2 p, float t) {
    const float beat = std::floor(t * 32.0f);
    const int row = static_cast<int>(std::floor((p.y + 1.0f) * 9.0f)), n = static_cast<int>(beat);
    float x = p.x;
    if (chance(row, n) > 0.62f) x += (chance(row, n, 4) - 0.5f) * 0.9f;
    const int bx = static_cast<int>(std::floor((x + 2.0f) * (3.0f + 9.0f * chance(row, n / 4, 2)))), by = static_cast<int>(std::floor((p.y + 1.0f) * 18.0f));
    const float seed = chance(bx, by, n / 2), fill = seed > 0.72f ? 1.0f : 0.0f, line = fract((p.y + 1.0f) * 90.0f) < 0.5f ? 1.0f : 0.6f;
    const V3 pick[4] = {{0.0f, 0.95f, 1.0f}, {1.0f, 0.05f, 0.45f}, {1.0f, 1.0f, 1.0f}, {0.95f, 0.9f, 0.1f}};
    const float bar = chance(static_cast<int>((x + 2.0f) * 90.0f), row, n) > 0.5f && chance(row, n, 8) > 0.8f ? 1.0f : 0.0f;
    return V3{0.015f, 0.015f, 0.03f} + pick[static_cast<int>(chance(bx, by, n / 2 + 77) * 3.999f)] * fill * line + V3{1, 1, 1} * bar * 0.8f;
}
V3 clouds(V2 p, float t) {
    const V2 way = round(t, 0.8f), q{p.x * 1.1f, p.y * 1.9f};
    const float a = cloud(q, way, 6), b = cloud(q + V2{0.10f, 0.16f}, way, 6), thick = step(a, 0.42f, 0.72f), light = std::clamp((a - b) * 5.0f + 0.55f, 0.0f, 1.0f);
    const V3 sky = mix(V3{0.98f, 0.45f, 0.25f}, V3{0.07f, 0.10f, 0.32f}, step(p.y, -0.9f, 0.9f));
    return mix(sky, mix(V3{0.22f, 0.12f, 0.28f}, V3{1.0f, 0.80f, 0.66f}, light), thick);
}

const struct { const char* name; Loop make; } kLoops[] = {
    {"liquid", liquid}, {"lava", lava}, {"ink", ink}, {"rings", rings}, {"stripes", stripes}, {"sunset_grid", sunsetGrid},
    {"tunnel", tunnel}, {"kaleido", kaleido}, {"sparks", sparks}, {"city", city}, {"glitch", glitch}, {"clouds", clouds},
};

} // namespace

/// Les trois plans d'une image Theora (BT.601, 16 à 235), de haut en bas.
void picture(Loop make, float t, int n, int width, int height, std::vector<std::uint8_t>& planes) {
    std::vector<V3> colors(static_cast<std::size_t>(width) * height);
    const auto share = [](int lines, const auto& line) {
        std::vector<std::jthread> workers;
        const int crew = static_cast<int>(std::max(1u, std::thread::hardware_concurrency() / 2));
        for (int w = 0; w < crew; ++w)
            workers.emplace_back([&, w] { for (int y = w; y < lines; y += crew) line(y); });
    };
    share(height, [&](int y) {
        for (int x = 0; x < width; ++x) {
            V3 sum{0.0f, 0.0f, 0.0f};
            for (int s = 0; s < 2; ++s) {       // deux points par pixel, en quinconce : des bords lisses
                const V2 p{((x + 0.25f + 0.5f * s) * 2.0f - width) / height, -((y + 0.25f + 0.5f * (1 - s)) * 2.0f - height) / height};
                const V3 c = make(p, t);
                sum = sum + V3{std::clamp(c.x, 0.0f, 1.0f), std::clamp(c.y, 0.0f, 1.0f), std::clamp(c.z, 0.0f, 1.0f)};
            }
            colors[static_cast<std::size_t>(y) * width + x] = sum * 0.5f;
        }
    });
    const auto byte = [](float v) { return static_cast<std::uint8_t>(std::clamp(v, 0.0f, 255.0f)); };
    const std::size_t whole = static_cast<std::size_t>(width) * height;
    planes.resize(whole * 3 / 2);
    share(height, [&](int y) {
        for (int x = 0; x < width; ++x) {
            const V3 c = colors[static_cast<std::size_t>(y) * width + x];       // le grain évite les paliers des fonds sombres
            planes[static_cast<std::size_t>(y) * width + x] = byte(16.0f + 65.481f * c.x + 128.553f * c.y + 24.966f * c.z + chance(x, y, n));
        }
    });
    share(height / 2, [&](int y) {
        for (int x = 0; x < width / 2; ++x) {
            V3 c{0.0f, 0.0f, 0.0f};
            for (int i = 0; i < 4; ++i) c = c + colors[static_cast<std::size_t>(y * 2 + i / 2) * width + x * 2 + i % 2] * 0.25f;
            const std::size_t at = static_cast<std::size_t>(y) * (width / 2) + x;
            planes[whole + at] = byte(128.5f - 37.797f * c.x - 74.203f * c.y + 112.0f * c.z);
            planes[whole * 5 / 4 + at] = byte(128.5f + 112.0f * c.x - 93.786f * c.y - 18.214f * c.z);
        }
    });
}

/// Les images qui arrivent par l'entrée du programme, jusqu'à la dernière.
static int writeReceived(const std::string& file, int width, int height, int rate) {
#ifdef _WIN32
    _setmode(_fileno(stdin), _O_BINARY);
#endif
    std::vector<std::uint8_t> planes(static_cast<std::size_t>(width) * height * 3 / 2);
    bbfx::TheoraWriter video(file, {width, height, rate, 1, 52, 12});
    int written = 0;
    for (; std::fread(planes.data(), 1, planes.size(), stdin) == planes.size(); ++written) video.write(planes.data());
    video.finish();
    std::printf("%s: %d pictures\n", file.c_str(), written);
    return written > 0 ? 0 : 1;
}

int main(int count, char** words) {
    if (count == 6 && std::string(words[1]) == "--write") {
        try {
            return writeReceived(words[2], std::atoi(words[3]), std::atoi(words[4]), std::atoi(words[5]));
        } catch (const std::exception& e) {
            std::fprintf(stderr, "%s\n", e.what());
            return 1;
        }
    }
    if (count < 2) {
        std::fprintf(stderr, "loops <folder> [name] [pictures] [width] [height]   names:");
        for (const auto& loop : kLoops) std::fprintf(stderr, " %s", loop.name);
        std::fprintf(stderr, "\nloops --write <file.ogg> <width> <height> <rate>   pictures come in as yuv420p planes\n");
        return 2;
    }
    const std::string only = count > 2 ? words[2] : "";
    const int pictures = count > 3 ? std::atoi(words[3]) : 240, width = count > 4 ? std::atoi(words[4]) : 1280, height = count > 5 ? std::atoi(words[5]) : 720;
    std::vector<std::uint8_t> planes;
    try {
        for (const auto& loop : kLoops) {
            if (!only.empty() && only != loop.name) continue;
            bbfx::TheoraWriter video(std::string(words[1]) + "/" + loop.name + ".ogg", {width, height, 30, 1, 44, 15});
            for (int n = 0; n < pictures; ++n) {
                picture(loop.make, static_cast<float>(n) / pictures, n, width, height, planes);
                video.write(planes.data());
            }
            video.finish();
            std::printf("%s\n", loop.name);
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
    return 0;
}
