#include "LightDrawings.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace bbfx {

static constexpr float kPi = 3.14159265f;

/// Bien plus rapide que std::hypot, dont les garde-fous ne servent pas ici.
static float far(float x, float y) { return std::sqrt(x * x + y * y); }
static float soft(float t) { t = std::clamp(t, 0.0f, 1.0f); return t * t * (3.0f - 2.0f * t); }
/// Distance à un trait de `ax, ay` à `bx, by`.
static float toLine(float x, float y, float ax, float ay, float bx, float by) {
    const float dx = bx - ax, dy = by - ay;
    const float t = std::clamp(((x - ax) * dx + (y - ay) * dy) / std::max(dx * dx + dy * dy, 1e-6f), 0.0f, 1.0f);
    return far(x - ax - t * dx, y - ay - t * dy);
}

const std::vector<std::string>& LightDrawing::names() {
    static const std::vector<std::string> all = {"eye", "cross", "arrow", "heart", "hourglass", "star", "countdown", "smile"};
    return all;
}

float LightDrawing::stroke(float half) const { return std::max(half, edge * 0.72f); }
float LightDrawing::cover(float distance) const { return std::clamp(0.5f - distance / edge, 0.0f, 1.0f); }

void LightDrawing::prepare() {
    mTurn = static_cast<long long>(std::floor(moment));
    mPart = static_cast<float>(moment - std::floor(moment));
    const float f = mPart;
    edge = std::max(edge, 1e-3f);
    if (edge > kCoarse) return choose();
    switch (kind) {
        case 0: {       // le regard va à gauche, à droite, puis l'œil cligne
            const float left = soft((f - 0.15f) * 10.0f) - soft((f - 0.4f) * 10.0f), right = soft((f - 0.4f) * 10.0f) - soft((f - 0.7f) * 10.0f);
            mA = 0.3f * (right - left);
            mB = 1.0f - soft((f - 0.82f) * 14.0f) + soft((f - 0.92f) * 14.0f);
            break;
        }
        case 1: mA = 1.0f - 0.28f * soft(f * 1.4f); break;                                      // elle bat
        case 2: mA = -1.9f + 3.8f * f; break;                                                   // elle traverse
        case 3: {       // deux battements serrés, puis un repos
            const auto thump = [f](float at) { const float t = (f - at) * 5.0f; return t < 0.0f || t > 1.0f ? 0.0f : (1.0f - t) * (1.0f - t); };
            mA = 1.0f / (0.78f + 0.22f * std::max(thump(0.0f), 0.7f * thump(0.22f)));
            break;
        }
        case 4: mA = soft((f - 0.88f) / 0.12f) * kPi; mB = std::clamp(f / 0.86f, 0.0f, 1.0f); break;     // le sable tombe, puis le sablier se retourne
        case 5: mA = 0.82f + 0.18f * std::cos(f * 2.0f * kPi); mB = f * 2.0f * kPi / 5.0f; break;        // une branche prend la place de la suivante
        case 6: mA = 1.0f + 0.3f * (1.0f - soft(f * 4.0f)); mB = 1.0f - 0.3f * soft((f - 0.5f) * 2.0f); break;
        case 7: mA = 1.0f - soft((f - 0.7f) * 12.0f) + soft((f - 0.86f) * 12.0f); break;                 // un clin d'œil
        default: break;
    }
    if (kind == 1 || kind == 4) { mC = std::cos(kind == 4 ? mA : 0.0f); mD = std::sin(kind == 4 ? mA : 0.0f); }
    if (kind == 5) { mC = std::cos(mB); mD = std::sin(mB); }
}

// ── Cinq points sur cinq ──

/// Une ligne se lit comme elle se voit : 0b01010 allume le deuxième et le quatrième point.
void LightDrawing::choose() {
    static constexpr Dots kEye[4] = {{0b00000, 0b01110, 0b10101, 0b01110, 0b00000}, {0b00000, 0b01110, 0b11001, 0b01110, 0b00000},
                                     {0b00000, 0b01110, 0b10011, 0b01110, 0b00000}, {0b00000, 0b00000, 0b11111, 0b00000, 0b00000}};
    static constexpr Dots kCross[2] = {{0b00100, 0b00100, 0b11111, 0b00100, 0b00100}, {0b00000, 0b00100, 0b01110, 0b00100, 0b00000}};
    static constexpr Dots kArrow = {0b00100, 0b00010, 0b11111, 0b00010, 0b00100};
    static constexpr Dots kHeart[2] = {{0b01010, 0b11111, 0b11111, 0b01110, 0b00100}, {0b00000, 0b01010, 0b01110, 0b00100, 0b00000}};
    static constexpr Dots kGlass[4] = {{0b11111, 0b01110, 0b00100, 0b01010, 0b11111}, {0b11111, 0b01010, 0b00100, 0b01010, 0b11111},
                                       {0b11111, 0b01010, 0b00100, 0b01110, 0b11111}, {0b10001, 0b11011, 0b11111, 0b11011, 0b10001}};
    static constexpr Dots kStar[2] = {{0b00100, 0b11111, 0b01110, 0b11011, 0b10001}, {0b00000, 0b00100, 0b01110, 0b00100, 0b00000}};
    static constexpr Dots kSmile[2] = {{0b01010, 0b01010, 0b00000, 0b10001, 0b01110}, {0b01000, 0b01011, 0b00000, 0b10001, 0b01110}};
    static constexpr Dots kDigits[10] = {{0b01110, 0b01010, 0b01010, 0b01010, 0b01110}, {0b00100, 0b01100, 0b00100, 0b00100, 0b01110}, {0b01110, 0b00010, 0b01110, 0b01000, 0b01110},
                                         {0b01110, 0b00010, 0b01110, 0b00010, 0b01110}, {0b01010, 0b01010, 0b01110, 0b00010, 0b00010}, {0b01110, 0b01000, 0b01110, 0b00010, 0b01110},
                                         {0b01110, 0b01000, 0b01110, 0b01010, 0b01110}, {0b01110, 0b00010, 0b00100, 0b00100, 0b00100}, {0b01110, 0b01010, 0b01110, 0b01010, 0b01110},
                                         {0b01110, 0b01010, 0b01110, 0b00010, 0b01110}};
    const float f = mPart;
    mShift = 0.0f;
    mB = 1.0f;
    switch (kind) {
        case 0: mDots = kEye[f < 0.15f ? 0 : f < 0.4f ? 1 : f < 0.7f ? 2 : f > 0.84f && f < 0.93f ? 3 : 0]; break;
        case 1: mDots = kCross[f < 0.5f ? 0 : 1]; break;
        case 2: mDots = kArrow; mShift = -5.0f + 10.0f * f; break;
        case 3: mDots = kHeart[f < 0.14f || (f > 0.24f && f < 0.38f) ? 0 : 1]; break;           // deux battements serrés, puis un repos
        case 4: mDots = kGlass[f < 0.3f ? 0 : f < 0.6f ? 1 : f < 0.88f ? 2 : 3]; break;
        case 5: mDots = kStar[f < 0.5f ? 0 : 1]; break;
        case 6: {
            const int count = std::clamp(from, 1, 99), left = count - static_cast<int>(((mTurn % count) + count) % count);
            mDots = kDigits[left >= 20 && f < 0.4f ? left / 10 : left % 10];      // au-dessus de 19 : la dizaine, puis l'unité
            if (left >= 10 && left < 20) for (auto& line : mDots) line = static_cast<std::uint8_t>((line >> 1) | 0b10000);      // la dizaine tient dans la colonne libre
            mB = 1.0f - 0.3f * soft((f - 0.5f) * 2.0f);
            break;
        }
        default: mDots = kSmile[f > 0.7f && f < 0.86f ? 1 : 0]; break;
    }
}

float LightDrawing::dot(float x, float y) const {
    const int line = static_cast<int>(std::floor(2.501f - y / edge));
    if (line < 0 || line > 4) return 0.0f;
    const auto lit = [&](int column) { return column >= 0 && column <= 4 && (mDots[static_cast<std::size_t>(line)] >> (4 - column)) & 1 ? 1.0f : 0.0f; };
    const float at = std::floor(x / edge + 2.501f) - mShift, low = std::floor(at), part = at - low;
    const int column = static_cast<int>(low);
    return mB * (lit(column) * (1.0f - part) + lit(column + 1) * part);
}

// ── À toute taille ──

float LightDrawing::at(float x, float y) const {
    if (edge > kCoarse) return dot(x, y);
    switch (kind) {
        case 0: return eye(x, y);
        case 1: return cross(x, y);
        case 2: return arrow(x, y);
        case 3: return heart(x, y);
        case 4: return hourglass(x, y);
        case 5: return star(x, y);
        case 6: return digits(x, y);
        default: return smile(x, y);
    }
}

float LightDrawing::eye(float x, float y) const {
    // L'amande : deux arcs qui se referment sur la largeur.
    const float lid = 0.62f * mB * std::max(1.0f - x * x / 0.9f, 0.0f);
    const float out = std::abs(x) > 0.95f ? far(std::abs(x) - 0.95f, y) : (std::abs(y) - lid) * 0.85f;
    const float line = cover(std::abs(out) - stroke(0.05f));
    const float iris = far(x - mA, y);
    const float inside = cover(out) * cover(iris - 0.4f) * (1.0f - cover(iris - 0.15f));
    return std::max(line, inside);
}

float LightDrawing::cross(float x, float y) const {
    const float a = std::abs(x) / mA, b = std::abs(y) / mA;
    const float half = stroke(0.2f);
    const float one = std::max(a - half, b - 0.92f), other = std::max(b - half, a - 0.92f);
    return cover(std::min(one, other) * mA);
}

float LightDrawing::arrow(float x, float y) const {
    x -= mA;
    const float shaft = std::max(std::abs(y) - stroke(0.15f), std::abs(x + 0.25f) - 0.6f);
    const float head = std::max((std::abs(y) - (0.9f - x) * 0.85f) * 0.76f, 0.15f - x);     // un triangle, pointe en avant
    return cover(std::min(shaft, head));
}

float LightDrawing::heart(float x, float y) const {
    x *= mA * 1.2f;
    y = y * mA * 1.2f + 0.12f;
    const float a = x * x + y * y - 1.0f, f = a * a * a - x * x * y * y * y;
    // La distance, d'après la pente.
    const float gx = 6.0f * x * a * a - 2.0f * x * y * y * y, gy = 6.0f * y * a * a - 3.0f * x * x * y * y;
    return cover(f / std::max(far(gx, gy), 0.25f) / (mA * 1.2f));
}

float LightDrawing::hourglass(float x, float y) const {
    const float px = x * mC + y * mD, py = y * mC - x * mD;
    const float half = 0.08f + 0.62f * std::abs(py) / 0.8f;                                 // demi-largeur du verre à cette hauteur
    const float glass = std::max(std::abs(px) - half, std::abs(py) - 0.8f);
    const float caps = std::max(std::abs(px) - 0.8f, std::abs(std::abs(py) - 0.88f) - 0.09f);
    const float left = 0.8f * std::sqrt(1.0f - mB), fallen = -0.8f + 0.8f * (1.0f - std::sqrt(1.0f - mB));      // le niveau suit le volume
    const float sand = py > 0.0f ? std::max(glass, py - left) : std::max(glass, py - fallen);
    const float stream = mB > 0.0f && mB < 1.0f && py < 0.0f ? std::max(std::abs(px) - stroke(0.05f), -0.8f - py) : 1.0f;
    const float wall = std::abs(glass) - 0.035f;
    return std::max({cover(caps), cover(sand + 0.05f), 0.8f * cover(stream), 0.35f * cover(wall)});
}

float LightDrawing::star(float x, float y) const {
    const float px = (x * mC + y * mD) / mA, py = (y * mC - x * mD) / mA;
    // Repliée sur une demi-branche, celle du haut, par trois miroirs.
    constexpr float s = 0.58778525f, c = 0.80901699f, s2 = 0.95105652f, c2 = 0.30901699f;   // 36 et 72 degrés
    float qx = std::abs(px), qy = py;
    const auto fold = [&](float nx, float ny) { if (const float d = qx * nx + qy * ny; d > 0.0f) { qx -= 2.0f * d * nx; qy -= 2.0f * d * ny; } };
    fold(-c2, -s2);         // au-delà de 108 degrés
    fold(c, -s);            // au-delà de 36
    qx = std::abs(qx);
    // Le bord va de la pointe au creux.
    constexpr float tip = 0.98f, inner = 0.42f, vx = inner * s, vy = inner * c - tip;
    static const float length = far(vx, vy);
    return cover((qx * -vy + (qy - tip) * vx) / length * mA);
}

float LightDrawing::digits(float x, float y) const {
    // Chaque chiffre en traits, dans une case de 0 à 1 sur 0 à 1,6 ; -1 lève le crayon.
    struct Strokes { std::array<float, 16> points; };
    static constexpr float kUp = -1.0f;
    static constexpr std::array<Strokes, 10> kDigits = {{
        {{0, 0, 1, 0, 1, 1.6f, 0, 1.6f, 0, 0, kUp, kUp}},
        {{0.15f, 1.25f, 0.55f, 1.6f, 0.55f, 0, kUp, kUp}},
        {{0, 1.6f, 1, 1.6f, 1, 0.8f, 0, 0.8f, 0, 0, 1, 0, kUp, kUp}},
        {{0, 1.6f, 1, 1.6f, 1, 0, 0, 0, kUp, kUp, 0.2f, 0.8f, 1, 0.8f, kUp, kUp}},
        {{0, 1.6f, 0, 0.7f, 1, 0.7f, kUp, kUp, 0.8f, 1.2f, 0.8f, 0, kUp, kUp}},
        {{1, 1.6f, 0, 1.6f, 0, 0.8f, 1, 0.8f, 1, 0, 0, 0, kUp, kUp}},
        {{1, 1.6f, 0, 1.6f, 0, 0, 1, 0, 1, 0.8f, 0, 0.8f, kUp, kUp}},
        {{0, 1.6f, 1, 1.6f, 0.35f, 0, kUp, kUp}},
        {{0, 0.8f, 0, 0, 1, 0, 1, 1.6f, 0, 1.6f, 0, 0.8f, 1, 0.8f, kUp, kUp}},
        {{1, 0.8f, 0, 0.8f, 0, 1.6f, 1, 1.6f, 1, 0, 0, 0, kUp, kUp}},
    }};
    const int count = std::clamp(from, 1, 99);
    const int left = count - static_cast<int>(((mTurn % count) + count) % count);
    const auto one = [&](int digit, float shift, float size) {
        const float px = (x / mA - shift) / size + 0.5f, py = y / mA / size + 0.8f;
        const auto& points = kDigits[static_cast<std::size_t>(digit)].points;
        float nearest = 9.0f;
        for (std::size_t i = 0; i + 3 < points.size(); i += 2) {
            if (points[i] < 0.0f) { if (points[i + 2] <= 0.0f && points[i + 3] <= 0.0f) break; continue; }
            if (points[i + 2] < 0.0f) continue;
            nearest = std::min(nearest, toLine(px, py, points[i], points[i + 1], points[i + 2], points[i + 3]));
        }
        return cover(nearest * size * mA - stroke(0.14f * size * mA));
    };
    if (left < 10) return mB * one(left, 0.0f, 1.0f);
    return mB * std::max(one(left / 10, -0.48f, 0.68f), one(left % 10, 0.48f, 0.68f));
}

float LightDrawing::smile(float x, float y) const {
    const float r = far(x, y);
    const float face = cover(std::abs(r - 0.86f) - stroke(0.09f));
    const float left = cover(far(x + 0.33f, y - 0.28f) - 0.12f);
    const float right = cover(std::max(std::abs(x - 0.33f) - 0.13f, std::abs(y - 0.28f) - 0.05f - 0.08f * mA));
    const float mouth = y < -0.02f ? cover(std::abs(far(x, y + 0.02f) - 0.48f) - stroke(0.08f)) : 0.0f;
    return std::max({face, left, right, mouth});
}

} // namespace bbfx
