// Fabrique les treize boucles vidéo originales du pack : loops <dossier> [nom] [images] [largeur] [hauteur]. Chaque motif
// ne dépend du temps que par un angle qui fait un tour complet : la dernière image rejoint exactement la première.
// loops --write <fichier.ogg> <largeur> <hauteur> <images par seconde> : écrit les images reçues, en plans yuv420p.

#include "core/Language.h"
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

// Cet atelier ne parle qu'anglais : il n'emporte pas les traductions de BBFx.
namespace bbfx {
const char* tr(const char* english) { return english; }
std::string trFilled(const char* english, std::format_args parts) { return std::vformat(english, parts); }
} // namespace bbfx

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

// ── Le danseur ── Un corps en volume qui danse seul dans le noir : le film qui remplace une caméra. Seize battements par tour.

V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
float length(V3 a) { return std::sqrt(dot(a, a)); }
V3 normal(V3 a) { return a * (1.0f / std::max(length(a), 1e-6f)); }
V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
V3 facing(V3 p, float a) { const float c = std::cos(a), s = std::sin(a); return {p.x * c + p.z * s, p.y, p.z * c - p.x * s}; }

enum Cloth { kSkin, kHair, kTop, kLegs, kShoes, kCloths };
struct Limb { V3 a, b; float ra, rb; Cloth cloth; };

/// Le milieu d'un membre plié, à ces longueurs, qui part du côté de `way`.
V3 bent(V3 from, V3& to, float upper, float lower, V3 way) {
    V3 along = to - from;
    const float far = std::clamp(length(along), std::fabs(upper - lower) + 0.01f, (upper + lower) * 0.995f);
    along = normal(along);
    to = from + along * far;
    const float at = (upper * upper - lower * lower + far * far) / (2.0f * far), out = std::sqrt(std::max(upper * upper - at * at, 0.0f));
    return from + along * at + normal(way - along * dot(way, along)) * out;
}

std::vector<Limb> posed(float t) {
    const float beat = t * 16.0f, one = beat * kTurn, two = one / 2.0f, four = one / 4.0f, eight = one / 8.0f;
    const float dip = 0.045f * (0.5f + 0.5f * std::cos(one)), sway = 0.10f * std::sin(two);
    const float body = 0.55f * std::sin(eight) + 0.25f * std::sin(four), hipTurn = body + 0.30f * std::sin(two), chestTurn = body - 0.35f * std::sin(two);
    const V3 hips{sway, -0.06f - dip, 0.0f}, chest = hips + V3{-sway * 0.55f, 0.30f, 0.03f * std::sin(one)}, neck = chest + V3{-sway * 0.15f, 0.17f, 0.0f};
    const V3 head = neck + V3{0.035f * std::sin(two + 0.6f), 0.135f, 0.03f + 0.02f * std::sin(one)};
    std::vector<Limb> all{{hips, chest, 0.112f, 0.125f, kTop}, {chest, neck + V3{0.0f, -0.05f, 0.0f}, 0.125f, 0.075f, kTop}, {neck, head, 0.042f, 0.045f, kSkin},
                          {head + V3{0.0f, -0.035f, 0.02f}, head + V3{0.0f, 0.02f, 0.0f}, 0.062f, 0.082f, kSkin}, {head + V3{-0.02f, 0.055f, -0.015f}, head + V3{0.02f, 0.045f, -0.045f}, 0.088f, 0.090f, kHair}};
    // Une queue de cheval, en retard sur la tête.
    const V3 knot = head + V3{0.0f, 0.075f, -0.12f}, tail = knot + V3{0.13f * std::sin(two - 0.9f), -0.13f + 0.05f * std::cos(one - 1.2f), -0.05f};
    all.push_back({knot, tail, 0.045f, 0.028f, kHair});
    for (const float side : {-1.0f, 1.0f}) all.push_back({head + V3{side * 0.066f, 0.04f, -0.01f}, head + V3{side * 0.070f, -0.035f, -0.03f}, 0.036f, 0.026f, kHair});
    for (const float side : {-1.0f, 1.0f}) {
        // Les bras : l'un monte quand l'autre redescend, et les deux se lèvent ensemble un temps sur deux phrases.
        const V3 shoulder = chest + facing({side * 0.150f, 0.095f, 0.0f}, chestTurn);
        const float raise = -0.2f + 1.15f * std::sin(four + side * 0.9f) + 0.55f * std::sin(eight), open = 0.30f + 0.20f * std::sin(two + side), reach = 0.46f + 0.10f * std::sin(two * 1.0f + side * 1.3f);
        V3 hand = shoulder + facing({side * (0.12f + open * std::cos(raise)) * 1.25f * reach / 0.46f, reach * std::sin(raise), 0.20f + 0.10f * std::cos(two + side)}, chestTurn);
        const V3 elbow = bent(shoulder, hand, 0.27f, 0.25f, facing({side * 0.8f, -0.6f, -0.35f}, chestTurn));
        all.push_back({shoulder, elbow, 0.052f, 0.042f, kTop});
        all.push_back({elbow, hand, 0.038f, 0.030f, kSkin});
        all.push_back({hand, hand + normal(hand - elbow) * 0.055f, 0.036f, 0.026f, kSkin});
        // Les jambes : un pas de côté par battement, le pied libre décolle.
        const V3 hip = hips + facing({side * 0.075f, -0.05f, 0.0f}, hipTurn);
        const float lift = std::max(0.0f, std::sin(two + (side > 0.0f ? 0.0f : kTurn / 2.0f)));
        V3 ankle{side * 0.150f + sway * 0.25f - side * 0.04f * lift, -0.86f + 0.11f * lift, 0.03f + 0.09f * lift};
        const V3 knee = bent(hip, ankle, 0.41f, 0.41f, facing({side * 0.22f, 0.1f, 1.0f}, hipTurn));
        all.push_back({hip, knee, 0.092f, 0.066f, kLegs});
        all.push_back({knee, ankle + V3{0.0f, 0.02f, 0.0f}, 0.062f, 0.062f, kLegs});
        all.push_back({ankle + V3{0.0f, -0.035f, -0.01f}, ankle + facing({side * 0.035f, -0.045f, 0.115f}, hipTurn * 0.5f), 0.042f, 0.034f, kShoes});
    }
    return all;
}

/// Distance à ce corps ; `cloth` reçoit la part de chaque tissu à cet endroit.
float body(const std::vector<Limb>& limbs, V3 p, float* cloth) {
    float near[kCloths];
    std::fill(near, near + kCloths, 9.0f);
    const auto join = [](float a, float b, float k) { const float h = std::max(k - std::fabs(a - b), 0.0f) / k; return std::min(a, b) - h * h * k * 0.25f; };
    for (const auto& limb : limbs) {
        const V3 along = limb.b - limb.a, to = p - limb.a;
        const float at = std::clamp(dot(to, along) / std::max(dot(along, along), 1e-6f), 0.0f, 1.0f);
        near[limb.cloth] = join(near[limb.cloth], length(to - along * at) - mix(limb.ra, limb.rb, at), 0.05f);
    }
    float all = near[0];
    for (int i = 1; i < kCloths; ++i) all = join(all, near[i], 0.022f);
    if (cloth)
        for (int i = 0; i < kCloths; ++i) cloth[i] = std::exp(-90.0f * (near[i] - all));
    return all;
}

V3 dancer(V2 p, float t) {
    if (std::fabs(p.x) > 0.95f) return {0.0f, 0.0f, 0.0f};
    thread_local std::vector<Limb> limbs;
    thread_local float posedAt = -1.0f;
    if (posedAt != t) limbs = posed(posedAt = t);
    const V3 eye{0.0f, 0.02f, 4.2f}, ray = normal(V3{p.x, p.y - 0.02f, -4.2f});
    float far = 3.2f;
    for (int i = 0; i < 70 && far < 5.4f; ++i) {
        const float d = body(limbs, eye + ray * far, nullptr);
        if (d < 0.0008f) break;
        far += d * 0.95f;
    }
    if (far >= 5.4f) return {0.0f, 0.0f, 0.0f};
    const V3 at = eye + ray * far;
    constexpr float e = 0.002f;
    float cloth[kCloths], sum = 0.0f;
    const float here = body(limbs, at, cloth);
    const V3 n = normal(V3{body(limbs, at + V3{e, 0, 0}, nullptr) - here, body(limbs, at + V3{0, e, 0}, nullptr) - here, body(limbs, at + V3{0, 0, e}, nullptr) - here});
    static constexpr V3 kColours[kCloths] = {{0.86f, 0.56f, 0.42f}, {0.52f, 0.26f, 0.16f}, {0.95f, 0.72f, 0.18f}, {0.36f, 0.44f, 0.66f}, {0.92f, 0.92f, 0.95f}};
    V3 colour{0.0f, 0.0f, 0.0f};
    for (int i = 0; i < kCloths; ++i) { colour = colour + kColours[i] * cloth[i]; sum += cloth[i]; }
    colour = colour * (1.0f / std::max(sum, 1e-6f));
    // Une lumière chaude de face, une froide par-derrière, et ce que le corps se cache à lui-même.
    const V3 key = normal({-0.55f, 0.75f, 0.85f}), back = normal({0.75f, 0.35f, -0.65f});
    float shade = 1.0f;
    for (float step_ = 0.05f; step_ < 0.7f;) {
        const float d = body(limbs, at + n * 0.012f + key * step_, nullptr);
        shade = std::min(shade, std::clamp(d * 14.0f / step_, 0.0f, 1.0f));
        if (shade <= 0.0f) break;
        step_ += std::clamp(d, 0.02f, 0.12f);
    }
    const float open = std::clamp(body(limbs, at + n * 0.10f, nullptr) / 0.10f, 0.35f, 1.0f), rim = std::pow(1.0f - std::max(-dot(n, ray), 0.0f), 2.5f);
    const V3 light = V3{1.0f, 0.93f, 0.84f} * (std::max(dot(n, key), 0.0f) * mix(0.35f, 1.0f, shade) * 0.80f) + V3{0.40f, 0.42f, 0.50f} * (open * (0.75f + 0.25f * n.y));
    return colour * light + V3{0.55f, 0.75f, 1.0f} * (rim * (0.35f + 0.9f * std::max(dot(n, back), 0.0f)) * 0.75f);
}

const struct { const char* name; Loop make; } kLoops[] = {
    {"liquid", liquid}, {"lava", lava}, {"ink", ink}, {"rings", rings}, {"stripes", stripes}, {"sunset_grid", sunsetGrid},
    {"tunnel", tunnel}, {"kaleido", kaleido}, {"sparks", sparks}, {"city", city}, {"glitch", glitch}, {"clouds", clouds},
    {"dancer", dancer},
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
