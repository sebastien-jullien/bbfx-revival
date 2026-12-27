#include "Dsp.h"

#include <deque>
#include <numeric>

namespace music {

namespace {
/// Un filtre agit sur les deux voies avec deux mémoires séparées.
constexpr std::size_t kStep = 32;   // pas de lecture des courbes, en échantillons

/// Lecture entre deux échantillons d'une ligne de retard circulaire.
class DelayLine {
public:
    explicit DelayLine(std::size_t length = 1) : mData(length + 4, 0.0f) {}
    void write(float x) { mData[mAt] = x; mAt = (mAt + 1) % mData.size(); }
    float read(double delay) const {
        delay = std::clamp(delay, 1.0, static_cast<double>(mData.size() - 3));
        const auto whole = static_cast<std::size_t>(delay);
        const float part = static_cast<float>(delay - static_cast<double>(whole));
        const std::size_t n = mData.size();
        const float a = mData[(mAt + n - whole) % n], b = mData[(mAt + n - whole - 1) % n];
        return a + (b - a) * part;
    }
private:
    std::vector<float> mData;
    std::size_t mAt = 0;
};
} // namespace

void Biquad::peak(double hz, double q, double db) {
    const double a = std::pow(10.0, db / 40.0), w = 2 * kPi * hz / kRate, alpha = std::sin(w) / (2 * q), c = std::cos(w), a0 = 1 + alpha / a;
    coefficients((1 + alpha * a) / a0, -2 * c / a0, (1 - alpha * a) / a0, -2 * c / a0, (1 - alpha / a) / a0);
}
void Biquad::lowShelf(double hz, double db) {
    const double a = std::pow(10.0, db / 40.0), w = 2 * kPi * hz / kRate, c = std::cos(w), s = std::sin(w) / 2 * std::sqrt(2.0), r = 2 * std::sqrt(a) * s;
    const double a0 = (a + 1) + (a - 1) * c + r;
    coefficients(a * ((a + 1) - (a - 1) * c + r) / a0, 2 * a * ((a - 1) - (a + 1) * c) / a0, a * ((a + 1) - (a - 1) * c - r) / a0,
                 -2 * ((a - 1) + (a + 1) * c) / a0, ((a + 1) + (a - 1) * c - r) / a0);
}
void Biquad::highShelf(double hz, double db) {
    const double a = std::pow(10.0, db / 40.0), w = 2 * kPi * hz / kRate, c = std::cos(w), s = std::sin(w) / 2 * std::sqrt(2.0), r = 2 * std::sqrt(a) * s;
    const double a0 = (a + 1) - (a - 1) * c + r;
    coefficients(a * ((a + 1) + (a - 1) * c + r) / a0, -2 * a * ((a - 1) + (a + 1) * c) / a0, a * ((a + 1) + (a - 1) * c - r) / a0,
                 2 * ((a - 1) - (a + 1) * c) / a0, ((a + 1) - (a - 1) * c - r) / a0);
}
void Biquad::highPass(double hz, double q) {
    const double w = 2 * kPi * hz / kRate, c = std::cos(w), alpha = std::sin(w) / (2 * q), a0 = 1 + alpha;
    coefficients((1 + c) / 2 / a0, -(1 + c) / a0, (1 + c) / 2 / a0, -2 * c / a0, (1 - alpha) / a0);
}
void Biquad::lowPass(double hz, double q) {
    const double w = 2 * kPi * hz / kRate, c = std::cos(w), alpha = std::sin(w) / (2 * q), a0 = 1 + alpha;
    coefficients((1 - c) / 2 / a0, (1 - c) / a0, (1 - c) / 2 / a0, -2 * c / a0, (1 - alpha) / a0);
}

void sweepFilter(Stereo& s, StateFilter::Kind kind, const Curve& hz, const Curve& resonance, int poles, double beatsPerSecond) {
    const int stages = std::max(1, poles / 2);
    std::vector<StateFilter> left(stages), right(stages);
    double from = hz(0.0);
    for (std::size_t i = 0; i < s.size(); i += kStep) {
        const double to = hz(static_cast<double>(i + kStep) / kRate * beatsPerSecond);
        const double res = resonance(static_cast<double>(i) / kRate * beatsPerSecond);
        for (std::size_t k = i; k < std::min(i + kStep, s.size()); ++k) {
            if ((k & 7) == 0) {
                const double f = from * std::pow(std::max(to, 1.0) / std::max(from, 1.0), static_cast<double>(k - i) / kStep);
                for (int n = 0; n < stages; ++n) { left[n].set(f, n ? res * 0.5 : res); right[n].set(f, n ? res * 0.5 : res); }
            }
            for (int n = 0; n < stages; ++n) { s.l[k] = left[n].run(s.l[k], kind); s.r[k] = right[n].run(s.r[k], kind); }
        }
        from = to;
    }
}

void equalize(Stereo& s, Biquad filter) {
    Biquad right = filter;
    for (std::size_t i = 0; i < s.size(); ++i) { s.l[i] = filter.run(s.l[i]); s.r[i] = right.run(s.r[i]); }
}

void drive(Stereo& s, double amount, double mix, double bias) {
    // Suréchantillonnage par deux : la saturation ne replie pas dans les aigus.
    const float g = static_cast<float>(amount), m = static_cast<float>(mix), b = static_cast<float>(bias);
    const float level = 1.0f / std::tanh(std::max(g, 0.05f)), offset = std::tanh(b * g);
    for (auto* channel : {&s.l, &s.r}) {
        float last = 0.0f;
        Biquad smooth, block;
        smooth.lowPass(kRate * 0.24, 0.6);
        block.highPass(12.0);
        for (float& x : *channel) {
            const float middle = 0.5f * (last + x);
            last = x;
            const float a = (std::tanh((middle + b) * g) - offset) * level, c = (std::tanh((x + b) * g) - offset) * level;
            smooth.run(a);
            x = x * (1.0f - m) + block.run(0.5f * (a + c)) * m;
        }
    }
}

void crush(Stereo& s, double bits, double hold, double mix) {
    const float steps = static_cast<float>(std::pow(2.0, bits - 1)), m = static_cast<float>(mix);
    for (auto* channel : {&s.l, &s.r}) {
        double phase = 1.0;
        float kept = 0.0f;
        for (float& x : *channel) {
            phase += 1.0 / std::max(hold, 1.0);
            if (phase >= 1.0) { phase -= 1.0; kept = std::round(x * steps) / steps; }
            x += (kept - x) * m;
        }
    }
}

void chorus(Stereo& s, double rateHz, double depthMs, double mix) {
    const double depth = depthMs * kRate / 1000.0, base = 9.0 * kRate / 1000.0 + depth;
    DelayLine left(static_cast<std::size_t>(base + depth * 2 + 16)), right(static_cast<std::size_t>(base + depth * 2 + 16));
    const float m = static_cast<float>(mix), dry = 1.0f - 0.4f * m;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const double w = 2 * kPi * rateHz * static_cast<double>(i) / kRate;
        left.write(s.l[i]); right.write(s.r[i]);
        const float a = left.read(base + depth * std::sin(w)) + left.read(base * 0.7 + depth * std::sin(w * 1.31 + 2.1));
        const float b = right.read(base + depth * std::sin(w + 1.6)) + right.read(base * 0.7 + depth * std::sin(w * 1.31 + 4.0));
        s.l[i] = s.l[i] * dry + a * 0.5f * m;
        s.r[i] = s.r[i] * dry + b * 0.5f * m;
    }
}

void phaser(Stereo& s, double rateHz, double depth, double feedback, double mix) {
    int side = 0;
    for (auto* channel : {&s.l, &s.r}) {
        std::array<double, 6> z{};
        double back = 0.0;
        for (std::size_t i = 0; i < channel->size(); ++i) {
            const double lfo = 0.5 + 0.5 * std::sin(2 * kPi * rateHz * static_cast<double>(i) / kRate + side * 1.2);
            const double hz = 220.0 * std::pow(2.0, lfo * depth), a = (std::tan(kPi * hz / kRate) - 1) / (std::tan(kPi * hz / kRate) + 1);
            double x = (*channel)[i] + back * feedback;
            for (double& state : z) { const double y = a * x + state; state = x - a * y; x = y; }
            back = x;
            (*channel)[i] = static_cast<float>((*channel)[i] * (1 - mix * 0.5) + x * mix * 0.5);
        }
        ++side;
    }
}

void echo(Stereo& s, double seconds, double feedback, double mix, double toneHz, bool pingPong) {
    const double samples = seconds * kRate;
    DelayLine left(static_cast<std::size_t>(samples) + 8), right(static_cast<std::size_t>(samples) + 8);
    Biquad toneL, toneR, cutL, cutR;
    toneL.lowPass(toneHz); toneR.lowPass(toneHz); cutL.highPass(180); cutR.highPass(180);
    const float f = static_cast<float>(feedback), m = static_cast<float>(mix);
    for (std::size_t i = 0; i < s.size(); ++i) {
        const float a = cutL.run(toneL.run(left.read(samples))), b = cutR.run(toneR.run(right.read(samples)));
        if (pingPong) { left.write(0.5f * (s.l[i] + s.r[i]) + b * f); right.write(a); }
        else { left.write(s.l[i] + a * f); right.write(s.r[i] + b * f); }
        s.l[i] += a * m;
        s.r[i] += b * m;
    }
}

void reverb(Stereo& s, double seconds, double size, double dampHz, double preDelay, double mix, double lowCut) {
    constexpr int kLines = 16;
    static constexpr double kLengths[kLines] = {1123, 1291, 1433, 1601, 1777, 1949, 2131, 2309, 2503, 2687, 2879, 3089, 3299, 3517, 3733, 3947};
    std::array<DelayLine, kLines> lines;
    std::array<double, kLines> length{}, damp{};
    std::array<float, kLines> decay{};
    for (int i = 0; i < kLines; ++i) {
        length[i] = kLengths[i] * size;
        lines[i] = DelayLine(static_cast<std::size_t>(length[i] + 64));
        decay[i] = static_cast<float>(std::pow(10.0, -3.0 * length[i] / kRate / std::max(seconds, 0.05)));
    }
    const double damping = std::exp(-2 * kPi * dampHz / kRate);
    // Diffusion d'entrée : quatre passe-tout par voie.
    static constexpr int kDiffusers = 4;
    static constexpr double kDiffuse[2][kDiffusers] = {{142, 379, 107, 277}, {151, 397, 113, 263}};
    std::array<std::array<DelayLine, kDiffusers>, 2> diffusers;
    for (int c = 0; c < 2; ++c) for (int k = 0; k < kDiffusers; ++k) diffusers[c][k] = DelayLine(static_cast<std::size_t>(kDiffuse[c][k] * 1.5) + 8);
    DelayLine preL(static_cast<std::size_t>(preDelay * kRate) + 8), preR(static_cast<std::size_t>(preDelay * kRate) + 8);
    Biquad cutL, cutR;
    cutL.highPass(lowCut); cutR.highPass(lowCut);
    const float wet = static_cast<float>(mix), dry = static_cast<float>(mix >= 1.0 ? 0.0 : 1.0);
    for (std::size_t i = 0; i < s.size(); ++i) {
        preL.write(s.l[i]); preR.write(s.r[i]);
        float in[2] = {cutL.run(preL.read(preDelay * kRate)), cutR.run(preR.read(preDelay * kRate))};
        for (int c = 0; c < 2; ++c)
            for (int k = 0; k < kDiffusers; ++k) {
                const float late = diffusers[c][k].read(kDiffuse[c][k] * 1.5), x = in[c] - 0.62f * late;
                diffusers[c][k].write(x);
                in[c] = late + 0.62f * x;
            }
        std::array<float, kLines> out;
        const double t = static_cast<double>(i) / kRate;
        for (int k = 0; k < kLines; ++k) {
            const double wobble = (k & 3) == 0 ? 7.0 * std::sin(2 * kPi * (0.31 + 0.07 * k) * t + k) : 0.0;
            damp[k] = lines[k].read(length[k] + wobble) * (1 - damping) + damp[k] * damping;
            out[k] = static_cast<float>(damp[k]) * decay[k];
        }
        // Mélange de Hadamard : chaque ligne nourrit toutes les autres.
        std::array<float, kLines> v = out;
        for (int step = 1; step < kLines; step *= 2)
            for (int a = 0; a < kLines; a += step * 2)
                for (int b = a; b < a + step; ++b) { const float x = v[b], y = v[b + step]; v[b] = x + y; v[b + step] = x - y; }
        float l = 0.0f, r = 0.0f;
        for (int k = 0; k < kLines; ++k) {
            lines[k].write(v[k] * 0.25f + in[k & 1] * 0.35f);
            (k & 1 ? r : l) += (k & 2 ? -out[k] : out[k]);
        }
        s.l[i] = s.l[i] * dry + l * wet * 0.55f;
        s.r[i] = s.r[i] * dry + r * wet * 0.55f;
    }
}

void gain(Stereo& s, const Curve& level, double beatsPerSecond) {
    double from = level(0.0);
    for (std::size_t i = 0; i < s.size(); i += kStep) {
        const double to = level(static_cast<double>(i + kStep) / kRate * beatsPerSecond);
        for (std::size_t k = i; k < std::min(i + kStep, s.size()); ++k) {
            const auto g = static_cast<float>(from + (to - from) * static_cast<double>(k - i) / kStep);
            s.l[k] *= g; s.r[k] *= g;
        }
        from = to;
    }
}

void width(Stereo& s, double amount, double monoBelowHz) {
    Biquad low;
    if (monoBelowHz > 0) low.highPass(monoBelowHz);
    for (std::size_t i = 0; i < s.size(); ++i) {
        const float mid = 0.5f * (s.l[i] + s.r[i]);
        float side = 0.5f * (s.l[i] - s.r[i]) * static_cast<float>(amount);
        if (monoBelowHz > 0) side = low.run(side);
        s.l[i] = mid + side; s.r[i] = mid - side;
    }
}

void duck(Stereo& s, const std::vector<double>& at, double depth, double release) {
    std::vector<float> level(s.size(), 1.0f);
    const auto fall = static_cast<std::size_t>(0.004 * kRate), length = static_cast<std::size_t>(release * kRate);
    for (double t : at) {
        const auto start = static_cast<std::ptrdiff_t>(t * kRate) - static_cast<std::ptrdiff_t>(fall);
        for (std::size_t k = 0; k < fall + length; ++k) {
            const auto i = start + static_cast<std::ptrdiff_t>(k);
            if (i < 0 || i >= static_cast<std::ptrdiff_t>(s.size())) continue;
            double amount;
            if (k < fall) amount = static_cast<double>(k) / static_cast<double>(fall);
            else { const double x = static_cast<double>(k - fall) / static_cast<double>(length); amount = 1.0 - x * x * (3 - 2 * x); }
            level[static_cast<std::size_t>(i)] = std::min(level[static_cast<std::size_t>(i)], static_cast<float>(1.0 - depth * amount));
        }
    }
    for (std::size_t i = 0; i < s.size(); ++i) { s.l[i] *= level[i]; s.r[i] *= level[i]; }
}

void compress(Stereo& s, double thresholdDb, double ratio, double attack, double release, double makeUpDb) {
    const double up = std::exp(-1.0 / (attack * kRate)), down = std::exp(-1.0 / (release * kRate)), make = decibels(makeUpDb);
    double level = 0.0;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const double x = std::max(std::abs(s.l[i]), std::abs(s.r[i]));
        level = x > level ? x + (level - x) * up : x + (level - x) * down;
        const double over = 20 * std::log10(std::max(level, 1e-6)) - thresholdDb;
        // Genou de 6 dB.
        const double cut = over < -3 ? 0.0 : over > 3 ? over * (1 - 1 / ratio) : (over + 3) * (over + 3) / 12 * (1 - 1 / ratio);
        const auto g = static_cast<float>(decibels(-cut) * make);
        s.l[i] *= g; s.r[i] *= g;
    }
}

void vowel(Stereo& s, const Curve& position, double mix, double beatsPerSecond) {
    static constexpr double kFormants[5][3] = {{730, 1090, 2440}, {530, 1840, 2480}, {270, 2290, 3010}, {450, 830, 2560}, {325, 700, 2530}};
    static constexpr double kLevels[3] = {1.0, 0.6, 0.32};
    std::array<std::array<StateFilter, 3>, 2> bands;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (i % kStep == 0) {
            const double p = std::clamp(position(static_cast<double>(i) / kRate * beatsPerSecond), 0.0, 3.999);
            const int a = static_cast<int>(p);
            for (int f = 0; f < 3; ++f) {
                const double hz = kFormants[a][f] + (kFormants[a + 1][f] - kFormants[a][f]) * (p - a);
                for (auto& side : bands) side[f].set(hz, 0.90);
            }
        }
        float l = 0, r = 0;
        for (int f = 0; f < 3; ++f) {
            l += bands[0][f].run(s.l[i], StateFilter::Kind::Band) * static_cast<float>(kLevels[f]);
            r += bands[1][f].run(s.r[i], StateFilter::Kind::Band) * static_cast<float>(kLevels[f]);
        }
        s.l[i] += (l * 0.6f - s.l[i]) * static_cast<float>(mix);
        s.r[i] += (r * 0.6f - s.r[i]) * static_cast<float>(mix);
    }
}

double loudness(const Stereo& s) {
    // Pondération K à 48 kHz, blocs de 400 ms tous les 100 ms, double seuil.
    Biquad shelf[2], cut[2];
    for (int c = 0; c < 2; ++c) {
        shelf[c].coefficients(1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585);
        cut[c].coefficients(1.0, -2.0, 1.0, -1.99004745483398, 0.99007225036621);
    }
    const auto hop = static_cast<std::size_t>(0.1 * kRate);
    std::vector<double> parts;
    double sum = 0.0;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const float l = cut[0].run(shelf[0].run(s.l[i])), r = cut[1].run(shelf[1].run(s.r[i]));
        sum += static_cast<double>(l) * l + static_cast<double>(r) * r;
        if ((i + 1) % hop == 0) { parts.push_back(sum / static_cast<double>(hop)); sum = 0.0; }
    }
    std::vector<double> blocks;
    for (std::size_t i = 0; i + 4 <= parts.size(); ++i) blocks.push_back((parts[i] + parts[i + 1] + parts[i + 2] + parts[i + 3]) / 4);
    const auto mean = [&](double floor) {
        double total = 0; int n = 0;
        for (double b : blocks) if (b > floor) { total += b; ++n; }
        return n ? total / n : 1e-12;
    };
    const auto power = [](double lufs) { return std::pow(10.0, (lufs + 0.691) / 10.0); };
    const double first = mean(power(-70.0));
    return -0.691 + 10 * std::log10(mean(std::max(power(-70.0), first * 0.1)));
}

std::vector<float> limiterGain(const Stereo& s, double ceiling, double lookAhead, double release) {
    const auto window = std::max<std::size_t>(1, static_cast<std::size_t>(lookAhead * kRate));
    const std::size_t n = s.size();
    std::vector<float> need(n), low(n), out(n);
    for (std::size_t i = 0; i < n; ++i) {
        const float x = std::max(std::abs(s.l[i]), std::abs(s.r[i]));
        need[i] = x > ceiling ? static_cast<float>(ceiling / x) : 1.0f;
    }
    // Plus petit gain des `window` échantillons à venir.
    std::deque<std::size_t> queue;
    for (std::size_t k = 0; k < n + window; ++k) {
        if (k < n) {
            while (!queue.empty() && need[queue.back()] >= need[k]) queue.pop_back();
            queue.push_back(k);
        }
        if (k + 1 >= window) {
            const std::size_t i = k + 1 - window;
            if (i >= n) break;
            while (!queue.empty() && queue.front() < i) queue.pop_front();
            low[i] = queue.empty() ? 1.0f : need[queue.front()];
        }
    }
    // Remontée douce, puis moyenne sur la même fenêtre : le plafond tient toujours.
    const float rise = static_cast<float>(1.0 - std::exp(-1.0 / (release * kRate)));
    float level = 1.0f;
    for (float& g : low) { level = g < level ? g : level + (g - level) * rise; g = level; }
    double sum = static_cast<double>(window);
    for (std::size_t i = 0; i < n; ++i) {
        sum += low[i] - (i >= window ? low[i - window] : 1.0f);
        out[i] = static_cast<float>(sum / static_cast<double>(window));
    }
    return out;
}

} // namespace music
