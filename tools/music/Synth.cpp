#include "Synth.h"

namespace music {

namespace {

Random& dice() { static Random random(20840211); return random; }

struct Pan {
    float l, r;
    explicit Pan(double position) {
        const double angle = (std::clamp(position, -1.0, 1.0) + 1.0) * kPi / 4.0;
        l = static_cast<float>(std::cos(angle) * std::sqrt(2.0));
        r = static_cast<float>(std::sin(angle) * std::sqrt(2.0));
    }
};

/// Parcourt `seconds` de son à partir de `at` : make(t) rend un échantillon, ou une paire.
template <class Make>
void each(Stereo& out, double at, double seconds, Make&& make) {
    const auto start = static_cast<std::ptrdiff_t>(std::llround(at * kRate)), count = static_cast<std::ptrdiff_t>(seconds * kRate);
    for (std::ptrdiff_t k = 0; k < count; ++k) {
        const auto i = start + k;
        const auto [l, r] = make(static_cast<double>(k) / kRate);
        if (i < 0 || i >= static_cast<std::ptrdiff_t>(out.size())) continue;
        out.l[static_cast<std::size_t>(i)] += l;
        out.r[static_cast<std::size_t>(i)] += r;
    }
}

/// Correction qui arrondit les sauts d'une onde : pas de repliement audible.
double blep(double phase, double step) {
    if (phase < step) { const double t = phase / step; return t + t - t * t - 1.0; }
    if (phase > 1.0 - step) { const double t = (phase - 1.0) / step; return t * t + t + t + 1.0; }
    return 0.0;
}
double wrap(double x) { return x - std::floor(x); }

} // namespace

void Kick::hit(Stereo& out, double at, double velocity) const {
    double phase = 0.0;
    Biquad tick;
    tick.peak(3400, 0.8, 6);
    const auto g = static_cast<float>(velocity);
    each(out, at, decay * 2.2 + 0.05, [&](double t) {
        const double hz = low + (high - low) * std::exp(-t / sweep) + high * 2.2 * std::exp(-t / 0.0035);
        phase += hz / kRate;
        const double body = std::sin(2 * kPi * phase) * std::exp(-std::pow(t / decay, 1.6) * 2.4);
        const float noise = tick.run(dice().bipolar()) * static_cast<float>(click * std::exp(-t / 0.0022));
        const float fade = static_cast<float>(std::min(1.0, t / 0.0004));
        const float x = std::tanh(static_cast<float>(body * drive)) / std::tanh(static_cast<float>(std::max(drive, 0.1)));
        return std::pair((x + noise) * fade * g, (x + noise) * fade * g);
    });
}

void Snare::hit(Stereo& out, double at, double velocity, double pan) const {
    double a = 0.0, b = 0.0;
    StateFilter high, band;
    high.set(bright, 0.2);
    band.set(bright * 2.1, 0.35);
    const Pan p(pan);
    each(out, at, std::max(noiseDecay, toneDecay) * 4 + 0.05, [&](double t) {
        const double drop = 1.0 + 0.9 * std::exp(-t / 0.009);
        a += tone * drop / kRate;
        b += tone * 1.78 * drop / kRate;
        const double tones = (std::sin(2 * kPi * a) + 0.55 * std::sin(2 * kPi * b)) * std::exp(-t / toneDecay * 2.3) * body;
        const float hiss = dice().bipolar();
        const double noise = high.run(hiss, StateFilter::Kind::High) * 0.55 + band.run(hiss, StateFilter::Kind::Band) * 0.5;
        const double shape = 0.75 * std::exp(-t / noiseDecay * 3.0) + 0.9 * std::exp(-t / 0.012);
        const auto x = std::tanh(static_cast<float>((tones + noise * shape * snap) * 1.4 * std::min(1.0, t / 0.0003))) * static_cast<float>(velocity);
        return std::pair(x * p.l, x * p.r);
    });
}

void Clap::hit(Stereo& out, double at, double velocity) const {
    StateFilter left, right, cut;
    left.set(hz, 0.55); right.set(hz * 1.07, 0.55);
    const auto g = static_cast<float>(velocity * 1.6);
    each(out, at, decay * 4 + 0.05, [&](double t) {
        double shape = 0.0;
        for (int k = 0; k < 3; ++k) if (t >= k * spread) shape = std::max(shape, std::exp(-(t - k * spread) / 0.0042));
        if (t >= 3 * spread) shape = std::max(shape, std::exp(-(t - 3 * spread) / decay * 2.6));
        const float l = left.run(dice().bipolar(), StateFilter::Kind::Band), r = right.run(dice().bipolar(), StateFilter::Kind::Band);
        const auto s = static_cast<float>(shape) * g;
        return std::pair((l * 0.8f + r * 0.2f) * s, (r * 0.8f + l * 0.2f) * s);
    });
}

void Metal::hit(Stereo& out, double at, double velocity, double pan) const {
    static constexpr double kRatios[6] = {1.0, 1.342, 1.2312, 1.6532, 1.9523, 2.1523};
    double phases[6];
    for (double& x : phases) x = dice().unit();
    StateFilter highL, highR, tilt;
    highL.set(hz, 0.25); highR.set(hz * 1.03, 0.25);
    const Pan p(pan);
    each(out, at, attack + decay * 5 + 0.02, [&](double t) {
        double metal = 0.0;
        for (int k = 0; k < 6; ++k) {
            const double step = 326.0 * 1.62 * pitch * kRatios[k] / kRate;
            phases[k] = wrap(phases[k] + step);
            metal += (phases[k] < 0.5 ? 1.0 : -1.0) + blep(phases[k], step) - blep(wrap(phases[k] + 0.5), step);
        }
        const auto dry = static_cast<float>(metal / 6.0 * (1.0 - noise));
        const float l = highL.run(dry + dice().bipolar() * static_cast<float>(noise), StateFilter::Kind::High);
        const float r = highR.run(dry + dice().bipolar() * static_cast<float>(noise), StateFilter::Kind::High);
        const double shape = t < attack ? t / attack : 0.7 * std::exp(-(t - attack) / decay * 2.3) + 0.3 * std::exp(-(t - attack) / (decay * 0.25));
        const auto g = static_cast<float>(shape * velocity);
        return std::pair(l * g * p.l, r * g * p.r);
    });
}

void Drum::hit(Stereo& out, double at, double velocity, double pan) const {
    double a = 0.0, b = 0.0;
    StateFilter skin;
    skin.set(hz * 9, 0.3);
    const Pan p(pan);
    each(out, at, decay * 4 + 0.02, [&](double t) {
        const double f = hz * (1.0 + (bend - 1.0) * std::exp(-t / bendTime));
        a += f / kRate; b += f * 1.593 / kRate;
        const double x = std::sin(2 * kPi * a) * std::exp(-t / decay * 2.3) + overtone * std::sin(2 * kPi * b) * std::exp(-t / decay * 5.0)
                       + noise * skin.run(dice().bipolar(), StateFilter::Kind::Band) * std::exp(-t / 0.012);
        const auto y = static_cast<float>(x * velocity * std::min(1.0, t / 0.0005));
        return std::pair(y * p.l, y * p.r);
    });
}

void Impact::hit(Stereo& out, double at, double velocity) const {
    double phase = 0.0;
    StateFilter left, right;
    each(out, at, decay * 2.2, [&](double t) {
        phase += (hz * 0.55 + hz * std::exp(-t / 0.35)) / kRate;
        const double low = std::sin(2 * kPi * phase) * std::exp(-t / decay * 2.8);
        const double tone = 260 + 7000 * std::exp(-t / 0.22);
        left.set(tone, 0.1); right.set(tone * 1.05, 0.1);
        const double air = noise * std::exp(-t / decay * 3.4);
        const float l = left.run(dice().bipolar(), StateFilter::Kind::Low), r = right.run(dice().bipolar(), StateFilter::Kind::Low);
        const auto fade = static_cast<float>(std::min(1.0, t / 0.001) * velocity);
        return std::pair((std::tanh(static_cast<float>(low * 1.6)) + l * static_cast<float>(air)) * fade,
                         (std::tanh(static_cast<float>(low * 1.6)) + r * static_cast<float>(air)) * fade);
    });
}

void Sweep::play(Stereo& out, double at, double seconds, double velocity) const {
    StateFilter left, right;
    double phase = 0.0;
    each(out, at, seconds + 0.02, [&](double t) {
        const double part = std::clamp(t / seconds, 0.0, 1.0), hz = from * std::pow(to / from, part);
        left.set(hz, resonance); right.set(hz * 1.04, resonance);
        phase = wrap(phase + hz * 0.25 / kRate);
        const auto voice = static_cast<float>(tone * (2 * phase - 1));
        const double shape = (from < to ? std::pow(part, curve) : std::pow(1.0 - part, curve)) * std::min(1.0, (seconds + 0.02 - t) / 0.02);
        const auto g = static_cast<float>(shape * velocity);
        return std::pair(left.run(dice().bipolar() + voice, StateFilter::Kind::Band) * g, right.run(dice().bipolar() + voice, StateFilter::Kind::Band) * g);
    });
}

void Saws::play(Stereo& out, double at, double held, double midi, double velocity, double pan, double fromMidi) const {
    const int count = std::max(1, voices);
    std::vector<double> phases(count), tune(count);
    std::vector<Pan> places;
    for (int v = 0; v < count; ++v) {
        const double x = count > 1 ? 2.0 * v / (count - 1) - 1.0 : 0.0;   // -1 à 1
        phases[v] = count > 1 ? dice().unit() : 0.0;
        tune[v] = std::pow(2.0, detune * x * (0.55 + 0.45 * std::abs(x)) / 12.0);
        places.emplace_back(pan + spread * (v % 2 ? x : -x));
    }
    double deep = 0.0;
    StateFilter left, right;
    const double level = 0.62 / std::sqrt(static_cast<double>(count)), track = std::pow(2.0, (midi - 60) / 12.0 * tracking);
    const Pan center(pan * 0.5);
    std::size_t tick = 0;
    double base = noteFrequency(midi);
    each(out, at, held + amp.tail(), [&](double t) {
        if ((tick++ & 7) == 0) {
            const double hz = cutoff * track * std::pow(2.0, opening * filter.value(t, held) * (0.55 + 0.45 * velocity));
            left.set(hz, resonance); right.set(hz, resonance);
            double note = midi;
            if (glide > 0 && fromMidi > 0) note += (fromMidi - midi) * std::exp(-t / glide * 3.0);
            if (vibrato > 0) note += vibrato * std::sin(2 * kPi * 5.4 * t) * std::clamp((t - 0.18) / 0.35, 0.0, 1.0);
            base = noteFrequency(note);
        }
        float l = 0.0f, r = 0.0f;
        for (int v = 0; v < count; ++v) {
            const double step = base * tune[v] / kRate;
            phases[v] = wrap(phases[v] + step);
            const double saw = 2 * phases[v] - 1 - blep(phases[v], step);
            double x = saw;
            if (pulse > 0) {
                const double other = wrap(phases[v] + 0.5);
                x = saw * (1 - pulse) + (saw - (2 * other - 1 - blep(other, step))) * pulse;
            }
            l += static_cast<float>(x) * places[v].l;
            r += static_cast<float>(x) * places[v].r;
        }
        const float hiss = noise > 0 ? dice().bipolar() * static_cast<float>(noise) : 0.0f;
        l = left.run(l * static_cast<float>(level) + hiss, StateFilter::Kind::Low);
        r = right.run(r * static_cast<float>(level) + hiss, StateFilter::Kind::Low);
        if (drive > 0) { const auto d = static_cast<float>(1.0 + drive); l = std::tanh(l * d); r = std::tanh(r * d); }
        if (sub > 0) {
            deep = wrap(deep + base * 0.5 / kRate);
            const auto x = static_cast<float>(std::sin(2 * kPi * deep) * sub);
            l += x * center.l; r += x * center.r;
        }
        const auto g = static_cast<float>(amp.value(t, held) * velocity);
        return std::pair(l * g, r * g);
    });
}

void Fm::play(Stereo& out, double at, double held, double midi, double velocity, double pan) const {
    const double hz = noteFrequency(midi);
    double carrier[2] = {}, modulator = 0.0, chime = 0.0;
    float last = 0.0f;
    const Pan p(pan);
    each(out, at, held + amp.tail(), [&](double t) {
        modulator = wrap(modulator + hz * ratio / kRate);
        chime = wrap(chime + hz * ratio2 / kRate);
        const double push = index * velocity * (0.25 + 0.75 * std::exp(-t / indexDecay * 2.3)) * std::sin(2 * kPi * modulator + feedback * last)
                          + index2 * velocity * std::exp(-t / index2Decay * 2.3) * std::sin(2 * kPi * chime);
        float x[2];
        for (int c = 0; c < 2; ++c) {
            carrier[c] = wrap(carrier[c] + hz * std::pow(2.0, (c ? spread : -spread) / 12.0) / kRate);
            x[c] = static_cast<float>(std::sin(2 * kPi * carrier[c] + push));
        }
        last = x[0];
        const double shake = tremolo * std::sin(2 * kPi * 4.6 * (at + t));
        const auto g = static_cast<float>(amp.value(t, held) * velocity * 0.6);
        return std::pair(x[0] * g * p.l * static_cast<float>(1 + shake), x[1] * g * p.r * static_cast<float>(1 - shake));
    });
}

void Partials::play(Stereo& out, double at, double held, double midi, double velocity, double pan) const {
    const double hz = noteFrequency(midi);
    struct Voice { double phase, step, level, decay, shift; Pan place; };
    std::vector<Voice> list;
    double total = 0.0;
    int n = 0;
    for (const auto& part : partials) {
        if (hz * part.ratio > kRate * 0.42) continue;
        const double side = (n++ % 2 ? 1 : -1) * spread * std::min(1.0, n / 4.0);
        list.push_back({dice().unit(), hz * part.ratio / kRate, part.level, part.decay, dice().unit() * 6.28, Pan(pan + side)});
        total += part.level * part.level;
    }
    const double level = 0.5 / std::sqrt(std::max(total, 1e-6));
    StateFilter breath;
    breath.set(std::min(hz * 3, 9000.0), 0.6);
    each(out, at, held + amp.tail(), [&](double t) {
        double l = 0.0, r = 0.0;
        for (auto& v : list) {
            v.phase = wrap(v.phase + v.step * (1.0 + wander * std::sin(2 * kPi * 0.6 * t + v.shift)));
            const double x = std::sin(2 * kPi * v.phase) * v.level * (v.decay > 0 ? std::exp(-t / v.decay * 2.3) : 1.0);
            l += x * v.place.l; r += x * v.place.r;
        }
        if (chiff > 0) { const double x = breath.run(dice().bipolar(), StateFilter::Kind::Band) * chiff * std::exp(-t / 0.04); l += x; r += x; }
        const double g = amp.value(t, held) * velocity * level;
        return std::pair(static_cast<float>(l * g), static_cast<float>(r * g));
    });
}

Partials Partials::organ(double brightness) {
    Partials organ;
    organ.partials = {{0.5, 0.55, 0}, {1, 1.0, 0}, {1.003, 0.35, 0}, {2, 0.75, 0}, {2.996, 0.3 + 0.2 * brightness, 0}, {4, 0.32 + 0.35 * brightness, 0},
                      {5.04, 0.16 * brightness, 0}, {6, 0.24 * brightness, 0}, {8, 0.3 * brightness, 0}, {12, 0.1 * brightness, 0}, {16, 0.07 * brightness, 0}};
    organ.amp = {0.05, 0.1, 1.0, 0.28};
    organ.chiff = 0.12;
    organ.wander = 0.0006;
    organ.spread = 0.55;
    return organ;
}

Partials Partials::bell(double decay) {
    Partials bell;
    bell.partials = {{0.5, 0.35, decay * 1.3}, {1, 0.8, decay}, {1.183, 0.28, decay * 0.7}, {1.506, 0.4, decay * 0.6}, {2, 0.75, decay * 0.55},
                     {2.514, 0.35, decay * 0.32}, {3.011, 0.3, decay * 0.25}, {4.166, 0.24, decay * 0.16}, {5.433, 0.18, decay * 0.1}, {6.79, 0.12, decay * 0.07}};
    bell.amp = {0.001, 1.0, 1.0, 0.6};
    bell.spread = 0.5;
    return bell;
}

} // namespace music
