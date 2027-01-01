#include "TrackMap.h"
#include "kiss_fft.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>

namespace bbfx {

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr int kWindow = 1024;
constexpr int kHop = 192;
constexpr int kBands = 20;      // bandes de l'empreinte d'un coup
constexpr int kPatch = 9;       // images suivies après l'attaque (36 ms)
using Bands = std::array<float, kBands>;

/// Ce qui augmente d'une image à l'autre dans une bande de fréquences.
struct Flux {
    std::vector<float> low, mid, high, all;   // grosse caisse, caisse claire, charleston, tout
    std::vector<float> lowLevel, level;       // niveaux, pour l'énergie
    std::vector<Bands> bands;                 // amplitude par bande, pour reconnaître un coup
    double rate = 0.0;                        // valeurs par seconde
    double offset = 0.0;                      // instant de la première valeur
    double time(double index) const { return offset + index / rate; }
};

/// FFT réelle dont les facteurs sont calculés une fois.
class Spectrum {
public:
    Spectrum() : mTwiddle(kWindow / 2), mOrder(kWindow), mHann(kWindow), mWork(kWindow) {
        for (int i = 0; i < kWindow / 2; ++i) mTwiddle[i] = std::polar(1.0f, static_cast<float>(-2.0 * kPi * i / kWindow));
        for (int i = 0; i < kWindow; ++i) mHann[i] = 0.5f - 0.5f * std::cos(static_cast<float>(2.0 * kPi * i / kWindow));
        for (int i = 1, j = 0; i < kWindow; ++i) {
            int bit = kWindow >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            mOrder[i] = j;
        }
    }
    void run(const float* samples, std::vector<float>& magnitude) {
        for (int i = 0; i < kWindow; ++i) mWork[mOrder[i]] = {samples[i] * mHann[i], 0.0f};
        for (int len = 2; len <= kWindow; len <<= 1) {
            const int half = len / 2, step = kWindow / len;
            for (int i = 0; i < kWindow; i += len)
                for (int k = 0; k < half; ++k) {
                    const auto u = mWork[i + k], v = mWork[i + k + half] * mTwiddle[k * step];
                    mWork[i + k] = u + v;
                    mWork[i + k + half] = u - v;
                }
        }
        magnitude.resize(kWindow / 2);
        for (int i = 0; i < kWindow / 2; ++i) magnitude[i] = std::abs(mWork[i]) * (4.0f / kWindow);
    }
private:
    std::vector<kiss_fft::Complex> mTwiddle;
    std::vector<int> mOrder;
    std::vector<float> mHann;
    std::vector<kiss_fft::Complex> mWork;
};

/// Retire la moyenne locale : ne reste que ce qui dépasse.
std::vector<float> aboveAverage(const std::vector<float>& x, int radius, float factor) {
    std::vector<double> sum(x.size() + 1, 0.0);
    for (std::size_t i = 0; i < x.size(); ++i) sum[i + 1] = sum[i] + x[i];
    std::vector<float> out(x.size());
    for (std::size_t i = 0; i < x.size(); ++i) {
        const std::size_t a = i > static_cast<std::size_t>(radius) ? i - radius : 0, b = std::min(x.size(), i + radius + 1);
        out[i] = std::max(0.0f, x[i] - factor * static_cast<float>((sum[b] - sum[a]) / static_cast<double>(b - a)));
    }
    return out;
}

float percentile(std::vector<float> values, double part) {
    if (values.empty()) return 0.0f;
    const auto k = static_cast<std::size_t>(part * static_cast<double>(values.size() - 1));
    std::nth_element(values.begin(), values.begin() + static_cast<std::ptrdiff_t>(k), values.end());
    return values[k];
}

constexpr int kUsualRate = 44100;       // fenêtres, pas et empreintes sont réglés pour ce taux

/// Le morceau ramené au taux habituel : chaque valeur gardée est la moyenne de ce qu'elle couvre.
std::vector<float> atUsualRate(const std::vector<float>& x, int sampleRate) {
    const double step = static_cast<double>(sampleRate) / kUsualRate;
    std::vector<float> out(static_cast<std::size_t>(static_cast<double>(x.size()) / step));
    for (std::size_t i = 0; i < out.size(); ++i) {
        const double from = static_cast<double>(i) * step, to = from + step;
        double sum = 0.0;
        for (auto k = static_cast<std::size_t>(from); k < x.size() && static_cast<double>(k) < to; ++k)
            sum += x[k] * (std::min(static_cast<double>(k) + 1.0, to) - std::max(static_cast<double>(k), from));
        out[i] = static_cast<float>(sum / step);
    }
    return out;
}

Flux measure(const std::vector<float>& samples, int sampleRate, std::atomic<float>* progress, const std::atomic<bool>* cancel) {
    Flux f;
    f.rate = static_cast<double>(sampleRate) / kHop;
    // Du silence avant le début : un coup placé au tout premier échantillon se voit aussi.
    std::vector<float> padded(kWindow, 0.0f);
    padded.insert(padded.end(), samples.begin(), samples.end());
    padded.resize(padded.size() + kWindow, 0.0f);
    f.offset = -0.39 * kWindow / sampleRate;   // une attaque se voit quand elle approche du centre de la fenêtre
    const std::size_t frames = (padded.size() - kWindow) / kHop;
    const auto bin = [&](double hz) { return std::clamp(static_cast<int>(std::lround(hz * kWindow / sampleRate)), 1, kWindow / 2 - 1); };
    const int lowEnd = bin(130), midStart = bin(1300), midEnd = bin(6000), highStart = bin(8000), highEnd = bin(15000);
    std::vector<int> bandOf(kWindow / 2, -1);
    for (int k = 1; k < kWindow / 2; ++k) {
        const double hz = static_cast<double>(k) * sampleRate / kWindow, place = std::log2(hz / 40.0) / std::log2(16000.0 / 40.0) * kBands;
        if (place < kBands) bandOf[k] = std::max(0, static_cast<int>(place));
    }
    Spectrum spectrum;
    std::vector<float> now, before(kWindow / 2, 0.0f);
    for (auto* list : {&f.low, &f.mid, &f.high, &f.all, &f.lowLevel, &f.level}) list->reserve(frames);
    const auto compress = [](float x) { return std::log1p(300.0f * x); };
    for (std::size_t i = 0; i < frames; ++i) {
        if ((i & 1023) == 0) {
            if (cancel && cancel->load()) return {};
            if (progress) progress->store(0.7f * static_cast<float>(i) / static_cast<float>(frames));
        }
        spectrum.run(padded.data() + i * kHop, now);
        float low = 0, mid = 0, high = 0, all = 0, lowLevel = 0, level = 0;
        Bands bands{};
        for (int k = 1; k < kWindow / 2; ++k) {
            level += now[k] * now[k];
            if (k <= lowEnd) lowLevel += now[k] * now[k];
            if (bandOf[k] >= 0) bands[bandOf[k]] += now[k] * now[k];
            now[k] = compress(now[k]);
            const float rise = std::max(0.0f, now[k] - before[k]);
            if (k <= lowEnd) low += rise;
            else if (k >= midStart && k <= midEnd) mid += rise;
            else if (k >= highStart && k <= highEnd) high += rise;
            all += rise;
        }
        std::swap(now, before);
        f.low.push_back(low / static_cast<float>(lowEnd));
        f.mid.push_back(mid / static_cast<float>(midEnd - midStart + 1));
        f.high.push_back(high / static_cast<float>(highEnd - highStart + 1));
        f.all.push_back(all / (kWindow * 0.5f));
        f.lowLevel.push_back(lowLevel);
        f.level.push_back(level);
        for (float& x : bands) x = std::sqrt(x);
        f.bands.push_back(bands);
    }
    return f;
}

/// Force et phase d'une pulsation régulière sur tout le morceau.
std::complex<double> pulsation(const std::vector<float>& x, double rate, double hz) {
    const std::complex<double> turn = std::polar(1.0, -2.0 * kPi * hz / rate);
    std::complex<double> w(1.0, 0.0), sum(0.0, 0.0);
    for (std::size_t i = 0; i < x.size(); ++i) {
        sum += static_cast<double>(x[i]) * w;
        w *= turn;
        if ((i & 4095) == 4095) w /= std::abs(w);
    }
    return sum;
}

/// Sommets nets d'une courbe, espacés d'au moins `gap` secondes. L'instant est affiné entre deux valeurs.
struct Peak { double time; float height; };
std::vector<Peak> peaks(const std::vector<float>& x, const Flux& f, double gap, float threshold) {
    std::vector<Peak> out;
    const int reach = std::max(1, static_cast<int>(0.02 * f.rate));
    for (int i = 1; i + 1 < static_cast<int>(x.size()); ++i) {
        if (x[i] < threshold || x[i] < x[i - 1] || x[i] <= x[i + 1]) continue;
        bool top = true;
        for (int k = std::max(0, i - reach); k <= std::min(static_cast<int>(x.size()) - 1, i + reach) && top; ++k) top = x[k] <= x[i];
        if (!top) continue;
        const double t = f.time(i);
        if (!out.empty() && t - out.back().time < gap) {
            if (x[i] > out.back().height) out.back() = {t, x[i]};
            continue;
        }
        out.push_back({t, x[i]});
    }
    return out;
}

} // namespace

namespace {

/// Tempo : la pulsation qui explique le mieux les attaques, à l'octave près, puis l'octave que
/// donnent les caisses claires, posées un temps sur deux.
double findTempo(const Flux& f, const std::vector<float>& onsets, const std::vector<float>& snare, const std::atomic<bool>* cancel) {
    // Les attaques de tout le morceau, à basse résolution, pour un premier balayage.
    const auto strength = [&](double bpm) {
        const double hz = bpm / 60.0;
        return std::abs(pulsation(onsets, f.rate, hz)) + 0.6 * std::abs(pulsation(onsets, f.rate, hz * 2)) + 0.4 * std::abs(pulsation(onsets, f.rate, hz * 4));
    };
    const double length = static_cast<double>(onsets.size()) / f.rate;
    const double step = std::min(0.5, 15.0 / std::max(length, 10.0));   // la moitié de la largeur d'un sommet
    double best = 120.0, top = -1.0;
    for (double bpm = 70.0; bpm < 180.0; bpm += step) {
        if (cancel && cancel->load()) return best;
        const double x = std::log2(bpm / 125.0), score = strength(bpm) * std::exp(-0.35 * x * x);
        if (score > top) { top = score; best = bpm; }
    }
    // Octave : la caisse claire tombe un temps sur deux. On garde le tempo le plus lent qu'elle appuie :
    // au double, la même frappe tomberait un temps sur quatre.
    for (double factor : {0.5, 1.0, 2.0}) {
        const double bpm = best * factor;
        if (bpm < 70.0 || bpm > 180.0) continue;
        const double half = std::abs(pulsation(snare, f.rate, bpm / 120.0)), full = std::abs(pulsation(snare, f.rate, bpm / 60.0));
        if (half > 0.45 * full) { best = bpm; break; }
    }
    // Affinage : le sommet exact, sur tout le morceau.
    double width = step;
    for (int pass = 0; pass < 26; ++pass) {
        if (cancel && cancel->load()) return best;
        const double a = strength(best - width), b = strength(best), c = strength(best + width);
        if (a > b && a >= c) best -= width;
        else if (c > b) best += width;
        else {
            const double bend = a - 2 * b + c;
            if (bend < 0 && width < 0.02) { best += width * 0.5 * (a - c) / bend; break; }
            width *= 0.5;
        }
    }
    return best;
}

} // namespace

namespace {

/// Empreinte d'une attaque : ce qui s'ajoute dans chaque bande juste après elle.
using Patch = std::array<Bands, kPatch>;

/// Reconnaît les coups d'une famille en apprenant leur son dans le morceau lui-même.
class HitFinder {
public:
    struct Family {
        int from, to;             // bandes comparées
        int bodyFrom, bodyTo;     // bandes qui rendent un coup franc
        bool falls;               // le corps retombe vite (grosse caisse)
        int beat;                 // reste du rang dans la mesure, modulo `every` ; -1 : hors des temps
        int every;
        float typical;            // part des coups sûrs dont on tire l'empreinte, case par case
        float sure, doubtful;     // ressemblance d'un coup certain, et d'un coup exclu, par rapport à l'habitude
        float keep;               // certitude demandée à la fin
        double gap;               // secondes entre deux coups
        bool brief;               // son bref et sans corps : seules les attaques sont candidates
    };

    HitFinder(const TrackMap& map, const Flux& flux, const std::vector<float>& curve, const std::atomic<bool>* cancel)
        : mMap(map), mFlux(flux), mCount(static_cast<int>(flux.bands.size())),
          mAttacks(peaks(curve, flux, 0.028, 0.10f * percentile(curve, 0.995))), mCancel(cancel) {}

    /// `under` : coups qui se superposent à cette famille et peuvent la contrefaire.
    std::vector<TrackHit> find(const Family& family, const std::vector<TrackHit>* under = nullptr) const {
        std::vector<int> good = seeds(family);
        if (good.size() < 4) return {};
        Patch model{};
        std::vector<float> score(static_cast<std::size_t>(mCount));
        for (int pass = 0; pass < 4; ++pass) {
            if (abandoned()) return {};
            model = learn(good, family.typical);
            compare(model, good, family, score);
            good.clear();
            for (const auto& p : tops(score, family, 0.72f)) good.push_back(index(p.time));
            if (good.size() < 4) break;
        }
        repeat(score);
        const auto candidates = tops(score, family, 0.25f);
        if (candidates.size() < 4) return {};
        const auto certainty = decide(candidates, family, under);
        std::vector<TrackHit> hits;
        float body = 0.0f;
        for (int k = 0; k < kPatch; ++k) for (int b = family.from; b < family.to; ++b) body += model[k][b];
        for (std::size_t i = 0; i < candidates.size(); ++i) {
            if (certainty[i] < family.keep) continue;
            const Patch heard = patch(index(candidates[i].time));
            float level = 0.0f;
            for (int k = 0; k < kPatch; ++k) for (int b = family.from; b < family.to; ++b) level += std::min(heard[k][b], 1.2f * model[k][b]);
            hits.push_back({static_cast<float>(attackNear(candidates[i].time)), std::clamp(level / std::max(body, 1e-9f), 0.15f, 1.0f)});
        }
        return hits;
    }

private:
    const TrackMap& mMap;
    const Flux& mFlux;
    int mCount;
    std::vector<Peak> mAttacks;
    const std::atomic<bool>* mCancel;

    bool abandoned() const { return mCancel && mCancel->load(); }

    int index(double time) const { return std::clamp(static_cast<int>(std::lround((time - mFlux.offset) * mFlux.rate)), 0, mCount - 1); }

    /// Sommets de la ressemblance. Celle d'un son bref reste haute un moment : on la lit sur les attaques.
    std::vector<Peak> tops(const std::vector<float>& score, const Family& family, float threshold) const {
        if (!family.brief) return peaks(score, mFlux, family.gap, threshold);
        std::vector<Peak> out;
        for (const auto& a : mAttacks) {
            float best = 0.0f;
            for (int i = std::max(0, index(a.time) - 2), end = std::min(mCount - 1, index(a.time) + 3); i <= end; ++i) best = std::max(best, score[static_cast<std::size_t>(i)]);
            if (best < threshold) continue;
            if (out.empty() || a.time - out.back().time >= family.gap) out.push_back({a.time, best});
            else if (best > out.back().height) out.back() = {a.time, best};
        }
        return out;
    }

    /// L'instant exact est celui de l'attaque voisine.
    double attackNear(double time) const {
        auto it = std::lower_bound(mAttacks.begin(), mAttacks.end(), time - 0.012, [](const Peak& a, double t) { return a.time < t; });
        double best = time, gap = 0.012, height = 0.0;
        for (; it != mAttacks.end() && it->time <= time + 0.006; ++it)
            if (std::abs(it->time - time) < gap && it->height > 0.5 * height) { best = it->time; gap = std::abs(it->time - time); height = it->height; }
        return best;
    }

    Patch patch(int at) const {
        const auto frame = [&](int i) -> const Bands& { return mFlux.bands[static_cast<std::size_t>(std::clamp(i, 0, mCount - 1))]; };
        Patch p{};
        for (int b = 0; b < kBands; ++b) {
            const float before = std::min(frame(at - 4)[b], frame(at - 5)[b]);
            for (int k = 0; k < kPatch; ++k) p[k][b] = std::max(0.0f, frame(at - 1 + k)[b] - before);
        }
        return p;
    }

    /// Vrai si l'instant est à la place habituelle de la famille.
    bool inPlace(double time, const Family& family) const {
        const double beat = mMap.beatAt(time), whole = std::round(beat);
        const bool onBeat = std::abs(beat - whole) * 60.0 / mMap.bpm < 0.018;
        if (family.beat < 0) return !onBeat;
        return onBeat && ((static_cast<int>(whole) - family.beat) % family.every + family.every) % family.every == 0;
    }

    static float body(const Patch& p, const Family& family) {
        float sum = 0.0f;
        for (int b = family.bodyFrom; b < family.bodyTo; ++b) {
            sum += p[1][b] + p[2][b] + p[3][b];
            if (family.falls) sum -= p[6][b] + p[7][b] + p[8][b];
        }
        return sum;
    }

    /// Les attaques les plus franches, à la place habituelle de la famille.
    std::vector<int> seeds(const Family& family) const {
        std::vector<std::pair<float, int>> list;
        for (const auto& a : mAttacks)
            if (inPlace(a.time, family)) { const int i = index(a.time); list.push_back({body(patch(i), family), i}); }
        std::sort(list.begin(), list.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
        list.resize(std::min(list.size(), std::max<std::size_t>(4, list.size() * 6 / 10)));
        std::vector<int> out;
        out.reserve(list.size());
        for (const auto& [value, i] : list) out.push_back(i);
        return out;
    }

    Patch learn(const std::vector<int>& from, float part) const {
        std::vector<Patch> list;
        list.reserve(from.size());
        for (int i : from) list.push_back(patch(i));
        Patch out{};
        std::vector<float> values(list.size());
        for (int k = 0; k < kPatch; ++k)
            for (int b = 0; b < kBands; ++b) {
                for (std::size_t i = 0; i < list.size(); ++i) values[i] = list[i][k][b];
                out[k][b] = percentile(values, part);
            }
        return out;
    }

    /// Part de l'empreinte présente à chaque image. D'autres sons peuvent s'y ajouter ; les cases
    /// que les autres attaques remplissent aussi comptent moins.
    void compare(const Patch& model, const std::vector<int>& good, const Family& family, std::vector<float>& score) const {
        std::vector<int> others;
        for (const auto& a : mAttacks) {
            const int i = index(a.time);
            if (std::none_of(good.begin(), good.end(), [&](int g) { return std::abs(g - i) < 8; })) others.push_back(i);
        }
        const Patch elsewhere = others.empty() ? Patch{} : learn(others, 0.75f);
        Patch weight{};
        float total = 1e-9f;
        for (int k = 0; k < kPatch; ++k)
            for (int b = family.from; b < family.to; ++b) {
                const float m = model[k][b];
                weight[k][b] = m > 0.0f ? m / (m + elsewhere[k][b]) * std::sqrt(m) : 0.0f;
                total += weight[k][b];
            }
        const float fall = std::max(1e-6f, body(model, family));
        for (int i = 0; i < mCount; ++i) {
            const Patch heard = patch(i);
            float sum = 0.0f;
            for (int k = 0; k < kPatch; ++k)
                for (int b = family.from; b < family.to; ++b)
                    if (model[k][b] > 0.0f) sum += weight[k][b] * std::min(1.0f, heard[k][b] / model[k][b]);
            sum /= total;
            if (family.falls) sum *= std::clamp(0.4f + 0.9f * body(heard, family) / fall, 0.0f, 1.0f);
            score[static_cast<std::size_t>(i)] = sum;
        }
    }

    /// Un coup se répète d'une mesure à l'autre : ce qu'on entend au même endroit des mesures
    /// voisines appuie la ressemblance.
    void repeat(std::vector<float>& score) const {
        std::vector<float> wide(score.size(), 0.0f), out(score.size());
        for (int i = 0; i < mCount; ++i)
            for (int k = std::max(0, i - 2); k <= std::min(mCount - 1, i + 2); ++k) wide[i] = std::max(wide[i], score[k]);
        const double bar = 240.0 / mMap.bpm * mFlux.rate;
        for (int i = 0; i < mCount; ++i) {
            std::array<float, 8> near{};
            int n = 0;
            for (int d : {-8, -4, -2, -1, 1, 2, 4, 8}) {
                const auto at = std::lround(i + d * bar);
                if (at >= 0 && at < mCount) near[n++] = wide[static_cast<std::size_t>(at)];
            }
            std::sort(near.begin(), near.begin() + n, std::greater<float>());
            const float best = n > 2 ? (near[0] + near[1] + near[2]) / 3.0f : near[0];
            out[i] = std::sqrt(std::max(0.0f, score[i]) * (0.55f * score[i] + 0.225f * (best + near[n / 2])));
        }
        score = std::move(out);
    }

    /// Sépare les vrais coups des ressemblances : un classement linéaire apprend, dans le morceau,
    /// ce qui distingue les plus sûrs des plus douteux, et tient compte du rythme.
    std::vector<float> decide(const std::vector<Peak>& candidates, const Family& family, const std::vector<TrackHit>* under) const {
        constexpr std::array<int, 6> frames = {1, 2, 3, 4, 6, 8};
        constexpr int firstBand = 2, features = static_cast<int>(frames.size()) * (kBands - firstBand) + 1;
        const std::size_t count = candidates.size();
        std::vector<std::array<float, features>> x(count);
        std::vector<float> certainty(count), sure;
        for (const auto& c : candidates) if (c.height > 0.55f && inPlace(c.time, family)) sure.push_back(c.height);
        const float usual = sure.empty() ? 0.8f : percentile(sure, 0.5), high = family.sure * usual, low = family.doubtful * usual;
        for (std::size_t i = 0; i < count; ++i) {
            const Patch p = patch(index(candidates[i].time));
            int d = 0;
            float mean = 0.0f;
            for (int k : frames) for (int b = firstBand; b < kBands; ++b) { x[i][d] = std::log1p(50.0f * p[k][b]); mean += x[i][d++]; }
            mean /= static_cast<float>(d);
            for (int q = 0; q < d; ++q) x[i][q] -= mean;       // la forme compte, pas la force
            x[i][d] = 1.0f;
            certainty[i] = std::clamp((candidates[i].height - low) / (high - low), 0.0f, 1.0f);
        }
        for (int d = 0; d + 1 < features; ++d) {
            double mean = 0.0, spread = 0.0;
            for (const auto& row : x) mean += row[d];
            mean /= static_cast<double>(count);
            for (const auto& row : x) spread += (row[d] - mean) * (row[d] - mean);
            spread = std::sqrt(spread / static_cast<double>(count)) + 1e-3;
            for (auto& row : x) row[d] = static_cast<float>((row[d] - mean) / spread);
        }
        const double bar = 240.0 / mMap.bpm;
        for (int round = 0; round < 6; ++round) {
            if (abandoned()) return certainty;
            const auto weights = train<features>(x, certainty);
            std::vector<float> alone(count);
            for (std::size_t i = 0; i < count; ++i) {
                double z = 0.0;
                for (int d = 0; d < features; ++d) z += weights[d] * x[i][d];
                alone[i] = static_cast<float>(1.0 / (1.0 + std::exp(-z)));
            }
            for (std::size_t i = 0; i < count; ++i) {
                std::vector<float> near;
                for (int d : {-8, -4, -2, -1, 1, 2, 4, 8}) {
                    const double at = candidates[i].time + d * bar;
                    if (at < 0.0 || at > mMap.duration) continue;
                    float best = 0.0f;
                    auto it = std::lower_bound(candidates.begin(), candidates.end(), at - 0.02, [](const Peak& a, double t) { return a.time < t; });
                    for (; it != candidates.end() && it->time < at + 0.02; ++it) best = std::max(best, alone[static_cast<std::size_t>(it - candidates.begin())]);
                    near.push_back(best);
                }
                std::sort(near.begin(), near.end());
                const float middle = near.empty() ? 0.0f : near[near.size() / 2], upper = near.empty() ? 0.0f : near[near.size() * 3 / 4];
                certainty[i] = 0.7f * alone[i] + 0.15f * (middle + upper);
            }
        }
        if (under) {
            // Posé sur un autre coup, il doit s'entendre aussi bien qu'ailleurs.
            const auto covered = [&](double t) { return std::any_of(under->begin(), under->end(), [&](const TrackHit& h) { return std::abs(h.time - t) < 0.025; }); };
            std::vector<float> alone, together;
            for (std::size_t i = 0; i < count; ++i) if (certainty[i] > 0.5f) (covered(candidates[i].time) ? together : alone).push_back(candidates[i].height);
            if (!alone.empty() && !together.empty() && percentile(together, 0.5) < 0.83f * percentile(alone, 0.5)) {
                const float need = 0.85f * percentile(alone, 0.5);
                for (std::size_t i = 0; i < count; ++i) if (candidates[i].height < need && covered(candidates[i].time)) certainty[i] = 0.0f;
            }
        }
        return certainty;
    }

    template <int N>
    static std::array<float, N> train(const std::vector<std::array<float, N>>& x, const std::vector<float>& certainty) {
        double yes = 1e-9, no = 1e-9;
        for (float c : certainty) (c > 0.5f ? yes : no) += std::abs(2.0f * c - 1.0f);
        std::array<float, N> weights{}, speed{};
        for (int step = 0; step < 250; ++step) {
            std::array<double, N> slope{};
            for (std::size_t i = 0; i < x.size(); ++i) {
                double z = 0.0;
                for (int d = 0; d < N; ++d) z += weights[d] * x[i][d];
                const bool hit = certainty[i] > 0.5f;
                const double error = (1.0 / (1.0 + std::exp(-z)) - (hit ? 1.0 : 0.0)) * std::abs(2.0f * certainty[i] - 1.0f) / (hit ? yes : no);
                for (int d = 0; d < N; ++d) slope[d] += error * x[i][d];
            }
            for (int d = 0; d < N; ++d) {
                speed[d] = 0.9f * speed[d] - 0.05f * static_cast<float>(slope[d] + (d + 1 < N ? 0.05 * weights[d] : 0.0));
                weights[d] += speed[d];
            }
        }
        return weights;
    }
};

/// Trouve grosses caisses, caisses claires et charlestons.
void findHits(TrackMap& map, const Flux& f, const std::vector<float>& high, const std::vector<float>& onsets, const std::atomic<bool>* cancel) {
    std::vector<float> curve(onsets.size());
    const float top = std::max(1e-6f, percentile(high, 0.99));
    for (std::size_t i = 0; i < curve.size(); ++i) curve[i] = onsets[i] + 0.6f * std::min(1.5f, high[i] / top);
    const HitFinder finder(map, f, curve, cancel);
    map.snares = finder.find({5, 19, 12, 19, false, 1, 2, 0.5f, 1.0f, 0.60f, 0.50f, 0.07, false});
    map.kicks = finder.find({2, 11, 5, 10, true, 0, 4, 0.3f, 0.88f, 0.53f, 0.35f, 0.07, false}, &map.snares);
    map.hats = finder.find({15, kBands, 17, kBands, false, -1, 1, 0.4f, 0.90f, 0.50f, 0.50f, 0.05, true});
}

/// Somme d'une courbe dans une fenêtre autour d'un instant.
float around(const std::vector<float>& x, const Flux& f, double time, double reach) {
    const auto a = static_cast<std::ptrdiff_t>((time - reach - f.offset) * f.rate), b = static_cast<std::ptrdiff_t>((time + reach - f.offset) * f.rate);
    float top = 0.0f;
    for (auto i = std::max<std::ptrdiff_t>(0, a); i <= b && i < static_cast<std::ptrdiff_t>(x.size()); ++i) top = std::max(top, x[static_cast<std::size_t>(i)]);
    return top;
}

/// Ramène des valeurs entre 0 et 1, du creux au sommet habituels.
void normalize(std::vector<float>& x, float floor) {
    const float top = percentile(x, 0.95), low = std::max(floor, percentile(x, 0.05));
    for (float& v : x) v = std::clamp((v - low) / std::max(1e-6f, top - low), 0.0f, 1.0f);
}

/// Énergie et contenu de chaque battement.
struct Beats { std::vector<float> low, level, density, energy; };

Beats perBeat(const TrackMap& map, const Flux& f, const std::vector<float>& onsets) {
    Beats b;
    const int count = std::max(1, static_cast<int>(std::ceil(map.beatAt(map.duration))));
    for (int i = 0; i < count; ++i) {
        const auto from = static_cast<std::ptrdiff_t>((map.secondsAt(i) - f.offset) * f.rate), to = static_cast<std::ptrdiff_t>((map.secondsAt(i + 1) - f.offset) * f.rate);
        double low = 0, level = 0, density = 0;
        int n = 0;
        for (auto k = std::max<std::ptrdiff_t>(0, from); k < to && k < static_cast<std::ptrdiff_t>(f.level.size()); ++k, ++n) {
            low += f.lowLevel[static_cast<std::size_t>(k)];
            level += f.level[static_cast<std::size_t>(k)];
            density += onsets[static_cast<std::size_t>(k)];
        }
        n = std::max(n, 1);
        b.low.push_back(static_cast<float>(10 * std::log10(low / n + 1e-9)));
        b.level.push_back(static_cast<float>(10 * std::log10(level / n + 1e-9)));
        b.density.push_back(static_cast<float>(density / n));
    }
    const float loud = percentile(b.level, 0.95), deep = percentile(b.low, 0.95);
    normalize(b.low, deep - 24.0f);
    normalize(b.level, loud - 24.0f);
    normalize(b.density, 0.0f);
    for (int i = 0; i < count; ++i) b.energy.push_back(0.4f * b.low[i] + 0.35f * b.level[i] + 0.25f * b.density[i]);
    return b;
}

/// Pose la grille : la phase des battements, puis la mesure.
void placeGrid(TrackMap& map, const Flux& f, const std::vector<float>& low, const std::vector<float>& mid, const std::vector<float>& onsets) {
    const double beat = 60.0 / map.bpm;
    // Les coups forts tombent sur les battements : on glisse la grille jusqu'au meilleur appui.
    std::vector<float> strong(low.size());
    const float lowTop = std::max(1e-6f, percentile(low, 0.995)), midTop = std::max(1e-6f, percentile(mid, 0.995));
    for (std::size_t i = 0; i < strong.size(); ++i) strong[i] = std::min(1.2f, low[i] / lowTop) + 0.6f * std::min(1.2f, mid[i] / midTop);
    const int steps = std::max(8, static_cast<int>(beat * f.rate));
    std::vector<double> fold(static_cast<std::size_t>(steps), 0.0);
    for (std::size_t i = 0; i < strong.size(); ++i) {
        const double phase = f.time(static_cast<double>(i)) / beat;
        fold[static_cast<std::size_t>((phase - std::floor(phase)) * steps) % fold.size()] += strong[i];
    }
    double best = -1.0;
    int at = 0;
    for (int i = 0; i < steps; ++i) {
        const double sum = fold[(i + steps - 1) % steps] * 0.6 + fold[i] + fold[(i + 1) % steps] * 0.6;
        if (sum > best) { best = sum; at = i; }
    }
    // Centre du sommet, plus fin qu'un pas.
    double weight = 0.0, center = 0.0;
    for (int k = -2; k <= 2; ++k) { const double v = fold[(at + k + steps) % steps]; weight += v; center += v * (at + k + 0.5); }
    map.firstBeat = (weight > 0 ? center / weight : at) / steps * beat;
    if (map.firstBeat > beat * 0.75) map.firstBeat -= beat;

    // Mesure : la caisse claire sur 2 et 4, les changements et les cymbales sur 1.
    const int count = std::max(4, static_cast<int>(map.beatAt(map.duration)));
    double snare[4] = {}, change[4] = {}, kick[4] = {};
    const Beats b = perBeat(map, f, onsets);
    for (int i = 0; i < count; ++i) {
        const double t = map.secondsAt(i);
        const float l = std::min(1.0f, around(low, f, t, 0.02) / lowTop), m = std::min(1.0f, around(mid, f, t, 0.02) / midTop);
        kick[i % 4] += l;
        snare[i % 4] += std::max(0.0f, m - 0.5f * l);
    }
    for (int i = 4; i + 4 <= count && i + 4 <= static_cast<int>(b.energy.size()); ++i) {
        float jump = 0.0f;
        for (const auto* x : {&b.low, &b.level, &b.density}) {
            float before = 0, after = 0;
            for (int k = 0; k < 4; ++k) { before += (*x)[i - 1 - k]; after += (*x)[i + k]; }
            jump += std::abs(after - before) / 4.0f;
        }
        change[i % 4] += jump * jump * jump;
    }
    const auto share = [](const double (&x)[4], int p) { return x[p] / std::max(1e-9, x[0] + x[1] + x[2] + x[3]); };
    double top = -1.0;
    int phase = 0;
    for (int p = 0; p < 4; ++p) {
        const double score = share(snare, (p + 1) % 4) + share(snare, (p + 3) % 4) + 1.6 * share(change, p) + 0.6 * share(kick, p) + (p == 0 ? 0.05 : 0.0);
        if (score > top) { top = score; phase = p; }
    }
    map.firstBeat += phase * beat;
    if (map.firstBeat > beat * 3.5) map.firstBeat -= 4 * beat;
}

/// Coupe le morceau aux changements nets, sur des groupes de quatre mesures, et nomme chaque partie.
void findSections(TrackMap& map, const Beats& b) {
    const int bars = std::max(1, static_cast<int>(std::ceil(static_cast<double>(b.energy.size()) / 4.0 - 0.4)));
    std::vector<std::array<float, 6>> bar(static_cast<std::size_t>(bars));
    const auto count = [&](const std::vector<TrackHit>& hits, int i) {
        const float from = static_cast<float>(map.secondsAt(i * 4) - 0.02), to = static_cast<float>(map.secondsAt(i * 4 + 4) - 0.02);
        float n = 0;
        for (const auto& h : hits) if (h.time >= from && h.time < to) n += h.strength;
        return n;
    };
    for (int i = 0; i < bars; ++i) {
        auto& v = bar[i];
        for (int k = i * 4; k < i * 4 + 4; ++k) {
            const auto q = static_cast<std::size_t>(std::min(k, static_cast<int>(b.energy.size()) - 1));
            v[0] += b.low[q] / 4; v[1] += b.level[q] / 4; v[2] += b.density[q] / 4;
        }
        v[3] = std::min(1.0f, count(map.kicks, i) / 4); v[4] = std::min(1.0f, count(map.snares, i) / 3); v[5] = std::min(1.0f, count(map.hats, i) / 8);
    }
    const auto mean = [&](int from, int to, int k) { float s = 0; for (int i = from; i < to; ++i) s += bar[i][k]; return s / static_cast<float>(std::max(1, to - from)); };
    std::vector<float> novelty(static_cast<std::size_t>(bars), 0.0f);
    for (int i = 2; i + 2 <= bars; ++i) {
        const int back = std::max(0, i - 4), front = std::min(bars, i + 4);
        for (int k = 0; k < 6; ++k) novelty[i] += std::abs(mean(i, front, k) - mean(back, i, k));
    }
    // Une mesure où le grave se retire annonce presque toujours la partie suivante.
    std::vector<float> hole(static_cast<std::size_t>(bars), 0.0f);
    for (int i = 2; i < bars; ++i) {
        const auto weight = [&](int k) { return 0.5f * (bar[k][0] + bar[k][3]); };
        hole[i] = std::max(0.0f, std::min(weight(i), weight(i - 2)) - weight(i - 1));
        novelty[i] += 3.0f * hole[i];
    }
    float phrase[4] = {};
    for (int i = 0; i < bars; ++i) phrase[i % 4] += novelty[i] * novelty[i];
    const int offset = static_cast<int>(std::max_element(phrase, phrase + 4) - phrase);
    std::vector<int> cuts = {0};
    for (int i = offset ? offset : 4; i + 2 <= bars; i += 4) {
        const float left = i >= 4 ? novelty[i - 4] : 0.0f, right = i + 4 < bars ? novelty[i + 4] : 0.0f;
        // Un changement discret compte s'il se détache nettement de ses voisins.
        const float beside = std::max(left, right);
        if (novelty[i] < (novelty[i] > 1.6f * beside ? 0.30f : 0.45f) || novelty[i] < 0.75f * beside) continue;
        if (i - cuts.back() < 4 && cuts.back() != 0) continue;
        cuts.push_back(i);
    }
    cuts.push_back(bars);
    std::vector<float> level;
    for (std::size_t s = 0; s + 1 < cuts.size(); ++s) level.push_back(0.5f * (0.4f * mean(cuts[s], cuts[s + 1], 0) + 0.35f * mean(cuts[s], cuts[s + 1], 1) + 0.25f * mean(cuts[s], cuts[s + 1], 2)) + 0.5f * (mean(cuts[s], cuts[s + 1], 3) + mean(cuts[s], cuts[s + 1], 4) + mean(cuts[s], cuts[s + 1], 5)) / 3.0f);
    const float top = *std::max_element(level.begin(), level.end());
    for (std::size_t s = 0; s < level.size(); ++s) {
        const bool first = s == 0, last = s + 1 == level.size(), loud = level[s] > 0.80f * top, quiet = level[s] < 0.55f * top;
        const float before = first ? 0.0f : level[s - 1], after = last ? 0.0f : level[s + 1];
        const char* kind = "verse";
        const bool announced = hole[cuts[s]] > 0.3f, leads = !last && hole[cuts[s + 1]] > 0.3f && after > 0.80f * top;
        if (leads && !announced && cuts[s + 1] - cuts[s] <= 16) kind = first ? "intro" : "build";
        else if (loud && (announced || level[s] > before)) kind = "drop";
        else if (first) kind = "intro";
        else if (last && !loud) kind = "outro";
        else if (!loud && !last && after > level[s] * 1.15f && after > 0.80f * top) kind = quiet && level[s] < before ? "break" : "build";
        else if (quiet) kind = "break";
        map.sections.push_back({cuts[s], cuts[s + 1] - cuts[s], kind, level[s] / std::max(1e-6f, top)});
    }
}

/// Niveaux grave (jusqu'à 200 Hz), médium (jusqu'à 2 kHz) et aigu, ramenés entre 0 et 1.
void findLevels(TrackMap& map, const Flux& f) {
    constexpr std::array<int, 4> edges = {0, 6, 13, kBands};
    const auto count = static_cast<std::size_t>(std::ceil(map.duration * TrackMap::kLevelRate));
    for (std::size_t band = 0; band < map.levels.size(); ++band) {
        std::vector<float> level(f.bands.size());
        float held = 0.0f;
        const float fall = std::exp(static_cast<float>(-1.0 / (0.12 * f.rate)));   // retombe en 120 ms
        for (std::size_t i = 0; i < level.size(); ++i) {
            float sum = 0.0f;
            for (int k = edges[band]; k < edges[band + 1]; ++k) sum += f.bands[i][k] * f.bands[i][k];
            level[i] = held = std::max(std::sqrt(sum), held * fall);
        }
        const float top = std::max(1e-6f, percentile(level, 0.98));
        auto& out = map.levels[band];
        out.resize(count);
        for (std::size_t i = 0; i < count; ++i) {
            const double index = (static_cast<double>(i) / TrackMap::kLevelRate - f.offset) * f.rate;
            const float value = level[std::min(level.size() - 1, static_cast<std::size_t>(std::max(0.0, index)))] / top;
            out[i] = static_cast<std::uint8_t>(std::lround(std::min(1.0f, value) * 255.0f));
        }
    }
}

} // namespace

TrackMap analyzeTrack(const std::vector<float>& samples, int sampleRate, std::atomic<float>* progress, const std::atomic<bool>* cancel) {
    TrackMap map;
    if (sampleRate <= 0 || samples.empty()) return map;
    map.duration = static_cast<double>(samples.size()) / sampleRate;
    map.analysis = 2;
    Flux f = sampleRate > kUsualRate ? measure(atUsualRate(samples, sampleRate), kUsualRate, progress, cancel) : measure(samples, sampleRate, progress, cancel);
    if (f.low.empty()) return map;
    const auto report = [&](float part) { if (progress) progress->store(part); return cancel && cancel->load(); };

    const int second = static_cast<int>(f.rate * 0.5);
    const auto low = aboveAverage(f.low, second, 1.3f), mid = aboveAverage(f.mid, second, 1.3f), high = aboveAverage(f.high, second, 1.2f), all = aboveAverage(f.all, second, 1.2f);
    std::vector<float> onsets(all.size());
    const float lowTop = std::max(1e-6f, percentile(low, 0.995)), midTop = std::max(1e-6f, percentile(mid, 0.995)), allTop = std::max(1e-6f, percentile(all, 0.995));
    for (std::size_t i = 0; i < onsets.size(); ++i)
        onsets[i] = std::min(1.5f, low[i] / lowTop) + 0.7f * std::min(1.5f, mid[i] / midTop) + 0.5f * std::min(1.5f, all[i] / allTop);
    map.bpm = findTempo(f, onsets, mid, cancel);
    if (report(0.8f)) return {};
    placeGrid(map, f, low, mid, onsets);
    if (report(0.85f)) return {};
    findHits(map, f, high, onsets, cancel);
    if (report(0.9f)) return {};
    const Beats beats = perBeat(map, f, onsets);
    map.energy = beats.energy;
    if (report(0.95f)) return {};
    findSections(map, beats);
    findLevels(map, f);
    report(1.0f);
    return map;
}

} // namespace bbfx
