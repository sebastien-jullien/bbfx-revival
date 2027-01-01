// Le morceau de la 3.9 : « Lumière ».
//
// Un trio de néo-soul qui finit en électro. Rien n'est échantillonné ; les cordes de la guitare sont calculées ici. Les noirs sont
// écrits comme des notes : à leur début, tout ce qui sonnait est étouffé.

#include "Songs.h"

#include <initializer_list>
#include <sstream>
#include <utility>

namespace music {

using Kind = StateFilter::Kind;

namespace {

Biquad highPass(double hz) { Biquad b; b.highPass(hz); return b; }
Biquad lowPass(double hz) { Biquad b; b.lowPass(hz); return b; }
Biquad bell(double hz, double q, double db) { Biquad b; b.peak(hz, q, db); return b; }

// ── Instruments ──────────────────────────────────────────────────────────────

/// Une corde pincée : l'impulsion du doigt fait le tour de la corde et s'use à chaque passage.
struct Pluck {
    double ring = 5.0;          // secondes pour s'éteindre au do du milieu ; un grave dure plus longtemps
    double dull = 0.20;         // aigus perdus à chaque tour : 0 = métal neuf, 0,5 = corde de nylon
    double place = 0.18;        // endroit pincé, en part de la corde
    double nail = 0.0005;       // durée du contact, en secondes : court = brillant
    double rub = 0.10;          // frottement du doigt
    double release = 0.10;      // étouffée par la main
    double wide = 0.12;         // la corde vibre dans deux sens, un peu à gauche et un peu à droite
    double body = 1.6;          // rondeur : au-delà de tant de fois la note, l'attaque perd ses aigus

    void play(Stereo& out, double at, double held, double midi, double velocity, double pan = 0.0) const {
        const double hz = noteFrequency(midi), life = ring * std::pow(2.0, (60.0 - midi) / 24.0);
        const auto start = static_cast<std::ptrdiff_t>(std::llround(at * kRate));
        const auto count = static_cast<std::ptrdiff_t>(std::min(held + release * 1.1, life * 1.2) * kRate);
        for (int way = 0; way < 2; ++way) {
            // Le second sens est à peine plus haut et s'éteint plus vite : la note bat doucement, comme une vraie corde.
            const double tuned = hz * (way ? 1.00035 : 1.0), period = kRate / tuned, w = 2 * kPi * tuned / kRate;
            const double lag = std::atan2(dull * std::sin(w), 1 - dull + dull * std::cos(w)) / w;
            const double kept = std::sqrt((1 - dull) * (1 - dull) + dull * dull + 2 * dull * (1 - dull) * std::cos(w));
            const auto whole = static_cast<std::size_t>(std::max(period - lag - 0.3, 2.0));
            const double part = period - lag - static_cast<double>(whole), a = (1 - part) / (1 + part);
            const double loss = std::min(std::pow(10.0, -3.0 * period / kRate / (way ? life * 0.45 : life)) / kept, 0.99992);
            std::vector<double> string(whole, 0.0);
            std::size_t here = 0;
            double before = 0.0, in = 0.0, last = 0.0;
            Random finger(static_cast<std::uint32_t>(start * 7 + way * 131 + static_cast<std::ptrdiff_t>(midi) * 977 + 1));
            const double contact = nail * (1.45 - 0.45 * std::min(velocity, 1.2)) * kRate, second = place * period, level = std::pow(period / 180.0, 0.35) * velocity * (way ? 0.42 : 0.72);
            const auto touch = [&](double t) { return t < 0 || t > contact ? 0.0 : 0.5 - 0.5 * std::cos(2 * kPi * t / contact); };
            const double soft = 1 - std::exp(-2 * kPi * std::min(body * hz, 9000.0) / kRate);
            double hiss = 0.0, round = 0.0;
            const double side = std::clamp(pan + (way ? wide : -wide), -1.0, 1.0), angle = (side + 1) * kPi / 4;
            const auto left = static_cast<float>(std::cos(angle) * std::sqrt(2.0)), right = static_cast<float>(std::sin(angle) * std::sqrt(2.0));
            for (std::ptrdiff_t k = 0; k < count; ++k) {
                const auto t = static_cast<double>(k);
                double push = touch(t) - touch(t - second);
                if (t < period) { hiss += (finger.bipolar() - hiss) * 0.35; push += hiss * rub * std::sin(kPi * t / period); }
                round += (push - round) * soft;
                push = round * 2.2 + push * 0.10;
                const double back = string[here], filtered = (1 - dull) * back + dull * before;
                before = back;
                last = a * filtered + in - a * last;            // retard d'une fraction d'échantillon : la corde est juste
                in = filtered;
                const double now = push + last * loss;
                string[here] = now;
                here = (here + 1) % whole;
                const double seconds = t / kRate, damp = seconds < held ? 1.0 : std::exp(-(seconds - held) * 6.9 / release);
                const auto i = start + k;
                if (i < 0 || i >= static_cast<std::ptrdiff_t>(out.size())) continue;
                const auto x = static_cast<float>(now * damp * level);
                out.l[static_cast<std::size_t>(i)] += x * left;
                out.r[static_cast<std::size_t>(i)] += x * right;
            }
        }
    }
};

/// La grosse basse électronique : un sinus qui tombe sur sa note, et du grain pour qu'on l'entende sur de petites enceintes.
struct Boom {
    double decay = 1.3, grit = 2.2, glide = 0.07;
    void play(Stereo& out, double at, double held, double midi, double velocity, double = 0.0, double from = -1.0) const {
        const auto start = static_cast<std::ptrdiff_t>(std::llround(at * kRate)), count = static_cast<std::ptrdiff_t>((held + 0.07) * kRate);
        double phase = 0.0;
        for (std::ptrdiff_t k = 0; k < count; ++k) {
            const double t = static_cast<double>(k) / kRate, slide = from > 0 ? (from - midi) * std::exp(-t / glide * 3.0) : 0.0;
            phase += noteFrequency(midi + slide + 12.0 * std::exp(-t / 0.014)) / kRate;
            const auto i = start + k;
            if (i < 0 || i >= static_cast<std::ptrdiff_t>(out.size())) continue;
            const double body = std::sin(2 * kPi * phase) * std::exp(-t / decay), shape = std::min(1.0, t / 0.003) * (t < held ? 1.0 : std::exp(-(t - held) * 100.0));
            const auto x = static_cast<float>(std::tanh(body * grit) / std::tanh(grit) * shape * velocity * 0.8);
            out.l[static_cast<std::size_t>(i)] += x;
            out.r[static_cast<std::size_t>(i)] += x;
        }
    }
};

/// Haut-parleur d'ampli de guitare : ni grave, ni extrême aigu, et du mordant.
void cabinet(Stereo& s, double bright = 4600, double low = 90, double bite = 2.5) {
    for (const Biquad& filter : {highPass(low), bell(2300, 0.9, bite), lowPass(bright), lowPass(bright * 1.3)}) equalize(s, filter);
}

/// Les craquements et le souffle d'un vieux disque, entre deux instants.
void dust(Stereo& s, double from, double to, double level, std::uint32_t seed) {
    Random random(seed);
    double ring = 0.0, breath = 0.0;
    for (auto i = static_cast<std::size_t>(from * kRate); i < std::min(s.size(), static_cast<std::size_t>(to * kRate)); ++i) {
        if (random.unit() < 9.0f / static_cast<float>(kRate)) ring += random.bipolar() * (0.2 + 0.8 * random.unit());
        ring *= 0.93;
        breath += (random.bipolar() - breath) * 0.4;
        const double edge = std::min({1.0, (static_cast<double>(i) / kRate - from) / 0.3, (to - static_cast<double>(i) / kRate) / 0.3});
        const auto x = static_cast<float>((ring + breath * 0.03) * level * std::max(edge, 0.0));
        s.l[i] += x; s.r[i] += x * 0.9f;
    }
}

// ── Une piste jouée ──────────────────────────────────────────────────────────

/// Un noir, en battements. À son début, tout s'éteint en `fade` secondes ; avec `room`, la salle résonne encore.
struct Dark { double from, to, fade; bool room; };

/// Une piste dont les sons se jouent dans l'ordre. Ce qui sonnait avant un noir ne revient jamais après.
class Part {
public:
    using Sound = std::function<void(Stereo& out, double at)>;
    using Effects = std::function<void(Stereo& audio)>;
    Part(Song& song, std::string stem, std::vector<Dark> darks) : mSong(song), mStem(std::move(stem)), mDarks(std::move(darks)) {
        std::sort(mDarks.begin(), mDarks.end(), [](const Dark& a, const Dark& b) { return a.from < b.from; });
    }
    void add(double at, Sound sound) { mSounds.emplace_back(at, std::move(sound)); }
    /// Une voix pour Song::melody. `loose` : secondes d'avance ou de retard au plus, toujours les mêmes d'une fabrication à l'autre.
    template <class Voice>
    Song::Play voice(const Voice& voice, double pan = 0.0, double loose = 0.0, double level = 1.0, double up = 0.0) {
        return [this, voice, pan, loose, level, up](double at, double held, double midi, double velocity, double previous) {
            const double when = std::max(0.0, at + loose * mHand.bipolar() * mHand.unit()), force = velocity * level * (1.0 + 0.12 * mHand.bipolar());
            add(when, [=](Stereo& out, double t) {
                if constexpr (requires { voice.glide; }) voice.play(out, t, held, midi + up, force, pan, previous > 0 ? previous + up : -1.0);
                else voice.play(out, t, held, midi + up, force, pan);
            });
        };
    }
    /// Joue tout. Les effets passent sur chaque morceau de piste entre deux noirs, jamais par-dessus un noir.
    Song::Track render(const Effects& effects) {
        std::stable_sort(mSounds.begin(), mSounds.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        auto track = mSong.track(mStem);
        const double whole = static_cast<double>(track.audio.size()) / kRate;
        double start = 0.0;
        std::size_t next = 0;
        for (std::size_t k = 0; k <= mDarks.size(); ++k) {
            const bool last = k == mDarks.size();
            const double stop = last ? whole : mSong.seconds(mDarks[k].from), fade = last ? 0.0 : mDarks[k].fade, lead = std::min(start, 0.03);
            const bool ringing = !last && mDarks[k].room;
            Stereo audio(static_cast<std::size_t>((stop - start + lead + fade + (ringing ? 5.0 : 0.0)) * kRate));
            bool any = false;
            for (; next < mSounds.size() && mSounds[next].first < stop - 0.004; ++next) {
                const double at = mSounds[next].first;
                if (at < start - 0.02) continue;                    // écrit pendant le noir
                mSounds[next].second(audio, at - start + lead);
                any = true;
            }
            if (any) {
                const auto cut = [&, from = (stop - start + lead) * kRate] {
                    if (last) return;
                    for (auto i = static_cast<std::size_t>(from); i < audio.size(); ++i) {
                        const double t = (static_cast<double>(i) - from) / (fade * kRate);
                        const auto left = static_cast<float>(t >= 1 ? 0.0 : 0.5 + 0.5 * std::cos(kPi * t));
                        audio.l[i] *= left; audio.r[i] *= left;
                    }
                };
                if (ringing) cut();
                effects(audio);
                if (!ringing) cut();
                const auto offset = static_cast<std::size_t>(std::llround((start - lead) * kRate));
                for (std::size_t i = 0; i < audio.size() && offset + i < track.audio.size(); ++i) { track.audio.l[offset + i] += audio.l[i]; track.audio.r[offset + i] += audio.r[i]; }
            }
            if (!last) start = mSong.seconds(mDarks[k].to);
        }
        return track;
    }
private:
    Song& mSong;
    std::string mStem;
    std::vector<Dark> mDarks;
    std::vector<std::pair<double, Sound>> mSounds;
    Random mHand{98};
};

/// Un batteur : quelques millièmes à côté du temps, jamais deux coups pareils, toujours les mêmes d'une fabrication à l'autre.
/// La partition garde l'instant joué, pas l'instant écrit. « X » : le coup franc, exactement sur le temps.
class Hand {
public:
    using Strike = std::function<void(Stereo& out, double at, double velocity)>;
    Hand(Song& song, std::uint32_t seed, double loose, double late, double uneven) : mSong(song), mRandom(seed), mLoose(loose), mLate(late), mUneven(uneven) {}
    void play(Part& part, int from, int to, const std::string& pattern, const std::string& name, const Strike& strike, const Curve& swell = {}) {
        std::string steps;
        for (char c : pattern) if (c != ' ') steps += c;
        for (int i = 0; i < (to - from) * 16; ++i) {
            const char c = steps[static_cast<std::size_t>(i) % steps.size()];
            double velocity = c == 'X' ? 1.0 : c == 'x' ? 0.86 : c == 'o' ? 0.58 : c == '-' ? 0.28 : 0.0;
            if (velocity <= 0) continue;
            double beat = from * 4 + i * 0.25;
            if (swell) velocity *= swell(beat);
            if (c != 'X') {
                velocity *= 1.0 + mUneven * mRandom.bipolar();
                if (i % 2) beat += mSong.swing * 0.25;
                beat += (mLate + mLoose * mRandom.bipolar() * mRandom.unit()) * mSong.beatsPerSecond();
            }
            beat = std::max(beat, 0.0);
            part.add(mSong.seconds(beat), [strike, velocity](Stereo& out, double at) { strike(out, at, velocity); });
            if (!name.empty()) mSong.note(name, beat, velocity);
        }
    }
private:
    Song& mSong;
    Random mRandom;
    double mLoose, mLate, mUneven;
};

} // namespace

// ── 11. Lumière — néo-soul et électro, do dièse mineur ───────────────────────
// Un trio qui groove : piano électrique, guitare claire, basse électronique, batterie qui traîne d'un cheveu. Le même motif
// passe de la guitare à une voix de synthèse, puis à tout le plateau. Entre les parties, le noir : la musique s'y arrête net.
Song lumiere() {
    Song s("lumiere", "Lumière", 98, "C# minor");
    const int filament = s.section("Filament", "intro", 8), seul = s.section("Seul", "verse", 8), trio = s.section("Trio", "verse", 16);
    const int colonnes = s.section("Colonnes", "drop", 16), losanges = s.section("Losanges", "break", 8), montee = s.section("Montée", "build", 8);
    const int plateau = s.section("Plein feu", "drop", 16), braise = s.section("Braise", "outro", 8);
    s.swing = 0.24;
    s.tail = 6.0;
    const auto at = [](int bar, double beat = 0.0) { return bar * 4 + beat; };

    // Les noirs de tout le plateau.
    const double cut = 0.030, hand = 0.22;
    std::vector<Dark> darks = {
        {at(filament + 4, 3), at(filament + 6), hand, true}, {at(filament + 7, 2), at(seul), hand, true},
        {at(trio + 7, 1), at(trio + 7, 3.5), cut, false},
        {at(trio + 15, 0.75), at(trio + 15, 1.5), cut, false}, {at(trio + 15, 2.25), at(trio + 15, 3), cut, false}, {at(trio + 15, 3.5), at(colonnes), cut, false},
        {at(colonnes + 7, 1), at(colonnes + 8), cut, false}, {at(colonnes + 15, 1), at(losanges), cut, false},
        {at(losanges + 1, 2), at(losanges + 2), cut, false}, {at(losanges + 3, 2), at(losanges + 4), cut, false},
        {at(montee + 7), at(montee + 7, 3), cut, false},
        {at(plateau + 7, 3.5), at(plateau + 8), cut, false},
        {at(plateau + 15, 0.75), at(plateau + 15, 1.5), cut, false}, {at(plateau + 15, 2.25), at(plateau + 15, 3), cut, false}, {at(plateau + 15, 3.5), at(braise), cut, false},
        {at(braise + 3), at(braise + 4), hand, true}, {at(braise + 5, 2), at(braise + 6), hand, true},
    };
    for (const Dark& dark : darks) s.hush(dark.from, dark.to, {});
    // Tout le monde se tait pendant que le batteur compte quatre coups de baguettes.
    std::vector<Dark> band = darks;
    band.push_back({at(seul + 7), at(trio), cut, false});

    const auto room = [](double seconds, double size, double damp, double mix, double cutLow = 200) {
        return [=](Stereo& a) { reverb(a, seconds, size, damp, 0.012, mix, cutLow); };
    };
    // La force du groupe, partie par partie.
    const Curve crowd = points({{0, 0.72}, {at(seul) - 0.1, 0.72}, {at(seul), 0.88}, {at(trio) - 0.1, 0.88}, {at(trio), 0.92}, {at(trio + 8) - 0.1, 0.92}, {at(trio + 8), 1.0}, {at(losanges) - 0.1, 1.04}, {at(losanges), 0.70},
                                {at(montee) - 0.1, 0.70}, {at(montee), 0.66}, {at(montee + 6), 1.0}, {at(plateau) - 0.1, 0.9}, {at(plateau), 1.06}, {at(plateau + 8), 1.12}, {at(braise) + 2, 1.05}, {at(braise + 2), 0.75}, {at(braise + 8), 0.5}});
    const auto together = [&](Song::Track& t) { gain(t.audio, crowd, s.beatsPerSecond()); };
    const auto stop = std::string("X.....X.....X...");       // trois coups : trois, trois, deux

    // ── L'harmonie ───────────────────────────────────────────────────────
    const auto book = [](std::initializer_list<const char*> list) { std::vector<std::vector<double>> out; for (const char* one : list) out.push_back(parseChord(one)); return out; };
    const auto verse = book({"C#3 B3 E4 G#4 D#5", "F#2 E3 A3 C#4 G#4", "A2 G#3 C#4 E4 B4", "G#2 F#3 C4 E4 B4"});
    const auto fall = book({"C#3 B3 E4 G#4 D#5", "B2 A3 C#4 E4 G#4", "A2 G#3 C#4 E4 B4", "G#2 F#3 B3 D#4 G#4", "F#2 E3 A3 C#4 G#4", "E2 D#3 G#3 B3 F#4", "D#2 C#3 F#3 A3 C#4", "G#2 F#3 C4 E4 B4"});
    const auto lozenge = book({"A2 E3 G#3 C#4 E4 B4", "G#2 D#3 F#3 B3 E4 G#4", "F#2 E3 A3 C#4 G#4 B4", "G#2 F#3 C4 E4 B4 D#5"});
    const auto lift = book({"B3 E4 G#4", "C4 F#4 A4", "C#4 G#4 B4", "D#4 A4 C5", "E4 B4 C#5", "F#4 C5 D#5", "G#4 C5 E5 F#5"});
    /// Une fondamentale, sa tierce et sa septième, en demi-tons.
    struct Root { double midi; int third, seventh; };
    const auto root = [](const char* note, int third, int seventh) { return Root{parseNote(note), third, seventh}; };
    const std::vector<Root> low = {root("C#2", 3, 10), root("F#1", 3, 10), root("A1", 4, 9), root("G#1", 4, 10)};
    const std::vector<Root> steps = {root("C#2", 3, 10), root("B1", 5, 10), root("A1", 4, 9), root("G#1", 3, 10), root("F#1", 3, 10), root("E1", 4, 9), root("D#2", 3, 10), root("G#1", 4, 10)};
    const std::string hook = "G#5' - - - F#5 - E5' - - - . . B4 - C#5 - - - - - . . . . . . . . E5' - G#5 - "
                             "B5' - - - G#5 - E5' - - - . . C#5 - E5 - D#5' - - - - - . . . . . . B4' - C5 -";
    const std::string below = "D#5' - - - C#5 - B4' - - - . . F#4 - G#4 - - - - - . . . . . . . . B4' - D#5 - "
                              "F#5' - - - D#5 - B4' - - - . . G#4 - B4 - B4' - - - - - . . . . . . F#4' - F#4 -";
    const std::string answer = ". . . . . . . . . . . . . . . . . . . . C#5 - B4 C#5' - - . . . . . . "
                               ". . . . . . . . . . . . . . . . . . . . . . F#4 - G#4' B4 - - . . . .";

    /// Une ligne de basse écrite en degrés : R fondamentale, T tierce, F quinte, S septième, O octave, D quinte du dessous.
    const auto walk = [&](Part& part, const auto& voice, int from, int to, const std::vector<Root>& roots, const std::string& words, double gate, double level, const std::string& name) {
        std::vector<std::string> list;
        std::istringstream in(words);
        for (std::string word; in >> word;) list.push_back(word);
        double previous = -1.0;
        for (int bar = from; bar < to; ++bar) {
            const Root& r = roots[static_cast<std::size_t>(bar - from) % roots.size()];
            const std::size_t base = static_cast<std::size_t>(bar - from) * 16 % list.size();
            for (std::size_t i = 0; i < 16; ++i) {
                const std::string& word = list[base + i];
                if (word == "." || word == "-") continue;
                std::size_t length = 1;
                while (i + length < 16 && list[base + i + length] == "-") ++length;
                const char c = word[0];
                const double midi = r.midi + (c == 'T' ? r.third : c == 'F' ? 7 : c == 'S' ? r.seventh : c == 'O' ? 12 : c == 'D' ? -5 : 0);
                const double v = level * (word.back() == '\'' ? 1.15 : word.back() == ',' ? 0.66 : 0.92), held = s.seconds((static_cast<double>(length) - 1 + gate) * 0.25);
                const double beat = at(bar, static_cast<double>(i) * 0.25) + (i % 2 ? s.swing * 0.25 : 0.0);
                part.add(s.seconds(beat) + (i ? 0.004 : 0.0), [=](Stereo& out, double t) { voice.play(out, t, held, midi, v, 0.0, previous); });
                if (!name.empty()) s.note(name, beat, std::min(v, 1.0));
                previous = midi;
            }
        }
    };
    /// Des accords posés sur un rythme. `skip` laisse les notes graves à la basse ; `held` en doubles croches.
    const auto comp = [&](Part& part, const auto& voice, int from, int to, const std::vector<std::vector<double>>& chords, const std::string& pattern, double held, double level, const std::string& name = "",
                          std::size_t skip = 0, double up = 0.0, double wide = 0.3) {
        std::string marks;
        for (char c : pattern) if (c != ' ') marks += c;
        Random finger(static_cast<std::uint32_t>(from * 37 + 5));
        for (int bar = from; bar < to; ++bar) for (std::size_t i = 0; i < 16; ++i) {
            const char c = marks[(static_cast<std::size_t>(bar - from) * 16 + i) % marks.size()];
            const double v = level * (c == 'X' ? 1.1 : c == 'x' ? 0.92 : c == 'o' ? 0.66 : c == '-' ? 0.42 : 0.0);
            if (v <= 0) continue;
            const auto& notes = chords[static_cast<std::size_t>(bar - from) % chords.size()];
            const double beat = at(bar, static_cast<double>(i) * 0.25) + (i % 2 ? s.swing * 0.25 : 0.0);
            for (std::size_t n = skip; n < notes.size(); ++n) {
                const double late = c == 'X' ? 0.0 : 0.004 + 0.007 * finger.unit() + 0.003 * static_cast<double>(n), side = wide * (n % 2 ? 1.0 : -1.0), force = v * (1 + 0.1 * finger.bipolar());
                part.add(s.seconds(beat) + late, [=, midi = notes[n] + up, seconds = s.seconds(held * 0.25)](Stereo& out, double t) { voice.play(out, t, seconds, midi, force, side); });
            }
            if (!name.empty()) s.note(name, beat, std::min(v, 1.0));
        }
    };

    // ── Batterie ─────────────────────────────────────────────────────────
    {   // Grosse caisse : sèche dans les couplets, profonde sous les colonnes
        Part part(s, "drums", band);
        Hand foot(s, 11, 0.004, 0.003, 0.08);
        const Kick punch{172, 50, 0.026, 0.25, 0.42, 2.3}, great{160, 43, 0.040, 0.42, 0.40, 2.3};
        const Hand::Strike hit = [punch](Stereo& out, double t, double v) { punch.hit(out, t, v); };
        const Hand::Strike deep = [great](Stereo& out, double t, double v) { great.hit(out, t, v); };
        const std::string first = "X.....x.X..-.... X..-..x.X.....o.", second = "X.....x.X..x..-. X..o..x.X.x...x.";
        foot.play(part, filament, seul, first, "kick", hit);
        foot.play(part, seul, seul + 7, first, "kick", hit);
        foot.play(part, trio, trio + 7, first, "kick", hit);
        foot.play(part, trio + 7, trio + 8, "X...............", "kick", hit);
        foot.play(part, trio + 8, trio + 15, second, "kick", hit);
        foot.play(part, trio + 15, colonnes, stop, "kick", hit);
        foot.play(part, colonnes, colonnes + 7, "X............... X.........x..o..", "kick", deep);
        foot.play(part, colonnes + 7, colonnes + 8, "X...............", "kick", deep);
        foot.play(part, colonnes + 8, colonnes + 15, "X.....X.....X... X..o..X.....X.x.", "kick", deep);
        foot.play(part, colonnes + 15, losanges, "X...............", "kick", deep);
        foot.play(part, losanges, montee, "X......x........ ................", "kick", [great](Stereo& out, double t, double v) { great.hit(out, t, v * 0.75); });
        const Curve swell = points({{at(montee), 0.60}, {at(montee + 6), 1.0}});
        foot.play(part, montee, montee + 4, "x...x...x...x...", "kick", hit, swell);
        foot.play(part, montee + 4, montee + 6, "x...x...x...x... x.x.x.x.x.x.x.x.", "kick", hit, swell);
        foot.play(part, montee + 6, montee + 7, stop, "kick", deep);
        foot.play(part, plateau, plateau + 15, "X.....X.x....... X..o..X.x.x...x.", "kick", hit);
        foot.play(part, plateau + 15, braise, stop, "kick", deep);
        foot.play(part, braise, braise + 1, "X...............", "kick", deep);
        foot.play(part, braise + 2, braise + 5, "X.....x.X.......", "kick", [punch](Stereo& out, double t, double v) { punch.hit(out, t, v * 0.7); });
        auto t = part.render([](Stereo&) {});
        sweepFilter(t.audio, Kind::Low, points({{0, 320}, {at(filament + 4), 900}, {at(seul) - 0.1, 2400}, {at(seul), 18000}, {at(braise + 2) - 0.1, 18000}, {at(braise + 2), 1400}, {at(braise + 5), 500}}, true), constant(0.05), 1, s.beatsPerSecond());
        together(t);
        t.mix(-16.0);
    }
    const auto kicks = s.times("kick");
    {   // Caisse claire et mains : un cheveu en retard, des notes fantômes
        Part part(s, "drums", band);
        Hand wrist(s, 23, 0.005, 0.010, 0.12);
        const Snare crack{212, 0.09, 0.15, 1750, 0.72, 0.95}, fat{176, 0.13, 0.24, 1400, 0.85, 1.0};
        const Clap clap{0.15, 1350, 0.011}, wide{0.26, 1150, 0.014};
        const Hand::Strike snare = [=](Stereo& out, double t, double v) { crack.hit(out, t, v, 0.05); if (v > 0.8) clap.hit(out, t + 0.003, v * 0.55); };
        const Hand::Strike big = [=](Stereo& out, double t, double v) { fat.hit(out, t, v, 0.0); if (v > 0.8) wide.hit(out, t + 0.004, v * 0.75); };
        const std::string ghosts = "....X..-.-..X..- ....X..-.-..X.-o";
        wrist.play(part, seul, seul + 7, ghosts, "snare", snare);
        wrist.play(part, trio, trio + 7, ghosts, "snare", snare);
        wrist.play(part, trio + 7, trio + 8, "..............xx", "snare", snare);
        wrist.play(part, trio + 8, trio + 15, "....X..-.o..X..- ....X..o.-..X.oo", "snare", snare);
        wrist.play(part, trio + 15, colonnes, stop, "snare", snare);
        wrist.play(part, colonnes, colonnes + 7, "........X....... ........X......-", "snare", big);
        wrist.play(part, colonnes + 8, colonnes + 15, "........X....... ........X.....oo", "snare", big);
        wrist.play(part, colonnes + 15, losanges, "X...............", "snare", big);
        const Curve swell = points({{at(montee), 0.35}, {at(montee + 6), 1.0}});
        wrist.play(part, montee, montee + 4, "....x.......x...", "snare", snare, swell);
        wrist.play(part, montee + 4, montee + 5, "x.o.x.o.x.o.x.o.", "snare", snare, swell);
        wrist.play(part, montee + 5, montee + 6, "xoooxoooxxxxxxxx", "snare", snare, swell);
        wrist.play(part, montee + 6, montee + 7, stop, "snare", big);
        wrist.play(part, plateau, plateau + 15, "....X..-.-..X..- ....X..-.o..X.oo", "snare", big);
        wrist.play(part, plateau + 15, braise, stop, "snare", big);
        auto t = part.render(room(0.75, 0.6, 5200, 0.16));
        crush(t.audio, 12, 1, 0.25);
        together(t);
        t.mix(-18.6);
    }
    {   // Claquements de doigts, là où la caisse claire se tait ; baguettes et reprise avant le trio
        Part part(s, "drums", darks);
        Hand fingers(s, 29, 0.004, 0.006, 0.10);
        const Clap one{0.05, 2300, 0.006}, two{0.07, 1700, 0.009};
        const Hand::Strike snap = [=](Stereo& out, double t, double v) { one.hit(out, t, v); two.hit(out, t + 0.004, v * 0.5); };
        const Hand::Strike sticks = [](Stereo& out, double t, double v) { Drum{2180, 1.06, 0.003, 0.030, 0.5, 0.6}.hit(out, t, v * 0.55, 0.1); Drum{1240, 1.05, 0.003, 0.022, 0.2, 0.4}.hit(out, t, v * 0.35, 0.1); };
        const Snare crack{212, 0.09, 0.15, 1750, 0.72, 0.95};
        fingers.play(part, filament, seul, "....x.......x...", "snap", snap);
        fingers.play(part, seul + 7, trio, "X...X...X...X...", "sticks", sticks);
        fingers.play(part, seul + 7, trio, "..........o.x.xx", "snare", [crack](Stereo& out, double t, double v) { crack.hit(out, t, v * 0.8, 0.05); });
        fingers.play(part, losanges, montee, "....x.......x...", "snap", snap);
        fingers.play(part, braise + 2, braise + 5, "....x.......x...", "snap", snap);
        auto t = part.render(room(1.1, 0.8, 6000, 0.30));
        t.mix(-25.0);
    }
    {   // Charleston qui balance, roulements serrés sous les colonnes, secoueur
        Part part(s, "drums", band);
        Hand right(s, 53, 0.004, 0.000, 0.16);
        const Metal closed{0.032, 8000, 0.60, 1.0}, open{0.19, 7000, 0.6, 1.0}, sand{0.045, 9200, 0.92, 1.3, 0.011};
        const Hand::Strike tick = [closed](Stereo& out, double t, double v) { closed.hit(out, t, v, -0.22); };
        const Hand::Strike splash = [open](Stereo& out, double t, double v) { open.hit(out, t, v * 0.7, -0.22); };
        const Hand::Strike shake = [sand](Stereo& out, double t, double v) { sand.hit(out, t, v * 0.6, 0.45); };
        const std::string easy = "x.o.x.oox.o.x.oo", busy = "x-oox-oox-ooxooo";
        right.play(part, filament, seul, "x.o.x.o.x.o.x.oo", "hat", tick);
        right.play(part, seul, seul + 7, easy, "hat", tick);
        right.play(part, trio, trio + 7, easy, "hat", tick);
        right.play(part, trio + 7, trio + 8, "..............xx", "hat", tick);
        right.play(part, trio + 8, trio + 15, busy, "hat", tick);
        right.play(part, seul, seul + 7, "................ ..............x.", "open_hat", splash);
        right.play(part, trio, trio + 7, "................ ..............x.", "open_hat", splash);
        right.play(part, trio + 8, trio + 15, "......x......... ......x.......x.", "open_hat", splash);
        right.play(part, trio + 8, trio + 15, "-ox--ox--ox--oxo", "shaker", shake);
        right.play(part, colonnes, colonnes + 7, "x.x.x.x.x.x.xxxx x.x.xxx.x.x.x.x.", "hat", tick);
        right.play(part, colonnes + 8, colonnes + 15, "x.xxx.x.x.xxxxxx x.x.xxx.x.xxx.xx", "hat", tick);
        // Des triolets serrés, un temps sur huit : la main tremble, le corps reste lent.
        for (int bar = colonnes + 1; bar < colonnes + 15; bar += 2) if (bar != colonnes + 7) for (int k = 0; k < 6; ++k) {
            const double beat = at(bar, 3 + k / 6.0), v = 0.35 + 0.10 * k;
            part.add(s.seconds(beat), [closed, v](Stereo& out, double t) { closed.hit(out, t, v, 0.30); });
        }
        right.play(part, losanges, montee, "-.o.-.oo-.o.-.oo", "shaker", shake);
        const Curve swell = points({{at(montee), 0.40}, {at(montee + 6), 1.0}});
        right.play(part, montee, montee + 6, "x.oox.oox.oox.oo", "hat", tick, swell);
        right.play(part, montee, montee + 6, "..x...x...x...x.", "open_hat", splash, swell);
        right.play(part, plateau, plateau + 15, busy, "hat", tick);
        right.play(part, plateau, plateau + 15, "..x...x...x...x.", "open_hat", splash);
        right.play(part, plateau, plateau + 15, "-ox--ox--ox--oxo", "shaker", shake);
        auto t = part.render(room(0.5, 0.5, 7000, 0.08));
        equalize(t.audio, highPass(4600));
        together(t);
        t.mix(-26.5);
    }
    {   // Cymbales, chocs et montées : ce qui annonce une partie
        Part part(s, "drums", darks);
        const Metal crash{1.7, 3600, 0.62, 0.88, 0.0012}, second{1.4, 4300, 0.6, 1.02, 0.0012};
        const auto strike = [&](double beat, double v, bool left) {
            part.add(s.seconds(beat), [=](Stereo& out, double t) { (left ? crash : second).hit(out, t, v, left ? -0.4 : 0.45); });
            s.note("crash", beat, v);
        };
        for (double beat : {0.0, 1.5, 3.0}) for (int bar : {trio + 15, montee + 6, plateau + 15}) strike(at(bar, beat), 0.7, beat != 1.5);
        for (int bar : {seul, trio, trio + 8, colonnes, colonnes + 8, plateau, plateau + 4, plateau + 8, plateau + 12, braise}) strike(at(bar), bar >= plateau ? 1.0 : 0.7, bar % 8 == 0);
        const Impact boom{52, 2.2, 0.35};
        for (int bar : {seul, colonnes, colonnes + 8, losanges, plateau, plateau + 8, braise}) part.add(s.seconds(at(bar)), [boom](Stereo& out, double t) { boom.hit(out, t, 0.8); });
        const auto rise = [&](double from, double to, double v) { part.add(s.seconds(from), [=, length = s.seconds(to - from)](Stereo& out, double t) { Sweep{260, 8500, 0.5, 2.2, 0.0}.play(out, t, length, v); }); };
        rise(at(filament + 2), at(filament + 4, 3), 0.25);
        rise(at(seul + 5), at(seul + 7), 0.4);
        rise(at(trio + 13), at(trio + 15), 0.5);
        rise(at(colonnes + 5), at(colonnes + 7), 0.5);
        rise(at(montee), at(montee + 6), 1.0);
        rise(at(plateau + 5), at(plateau + 7, 3.4), 0.5);
        auto t = part.render(room(1.6, 1.0, 6000, 0.22));
        together(t);
        t.mix(-26.0);
    }

    // ── Basse ────────────────────────────────────────────────────────────
    {
        Part part(s, "bass", band);
        Saws moog;
        moog.voices = 1; moog.pulse = 0.18; moog.sub = 0.85; moog.amp = {0.005, 0.5, 0.75, 0.05}; moog.cutoff = 230; moog.opening = 1.9; moog.filter = {0.003, 0.17, 0.22, 0.06};
        moog.resonance = 0.28; moog.glide = 0.045; moog.drive = 0.7;
        Saws dark = moog;
        dark.cutoff = 150; dark.opening = 0.8;
        const Boom boom;
        const std::string soul = "R' - - . . . R - . . F, - S - . O, R' - - . . . R - . R, . F, S - O S, ";
        walk(part, dark, filament + 2, seul, {low[2], low[3], low[0], low[1], low[2], low[3]}, "R - - - - . . . R, - . . F, - . .", 0.95, 0.7, "bass");
        walk(part, moog, seul, seul + 7, low, soul, 0.92, 0.95, "bass");
        walk(part, moog, trio, trio + 7, low, soul, 0.92, 1.0, "bass");
        walk(part, moog, trio + 7, trio + 8, {low[3]}, "R' - . . . . . . . . . . . . R T", 0.92, 1.0, "bass");
        walk(part, moog, trio + 8, trio + 15, low, "R' - . O, . . R - R . F, . S - . O, R' - . O, . F, R - . S, R . S - O S,", 0.92, 1.0, "bass");
        walk(part, moog, trio + 15, colonnes, {low[3]}, "R' - - . . . R' - - . . . R' - . .", 0.95, 1.0, "bass");
        walk(part, boom, colonnes, colonnes + 7, steps, "R' - - - - - - - - - . . . . . . R' - - - - - - - - . R - - O - .", 0.98, 1.0, "bass");
        walk(part, boom, colonnes + 7, colonnes + 8, {steps[7]}, "R' - - - . . . . . . . . . . . .", 0.98, 1.0, "bass");
        walk(part, boom, colonnes + 8, colonnes + 15, steps, "R' - - - - . R' - - - - . R' - O - R' - - . R . R' - - - - . R' - S O", 0.95, 1.0, "bass");
        walk(part, boom, colonnes + 15, losanges, {steps[7]}, "R' - - - . . . . . . . . . . . .", 0.98, 1.0, "bass");
        walk(part, dark, losanges, montee, {low[2], low[2], low[3], low[3], low[1], low[1], low[3], low[3]}, "R' - - - - - - R - - - - . . . . R, - - - - - . . . . . . F, - R, .", 0.95, 1.0, "bass");
        walk(part, moog, montee, montee + 4, {low[3]}, "R . R, . R . R, . R . R, . R . R, .", 0.7, 0.75, "bass");
        walk(part, moog, montee + 4, montee + 6, {low[3]}, "R R, R, R, R R, R, R, R R, R, R, R R, O, R,", 0.7, 0.95, "bass");
        walk(part, boom, montee + 6, montee + 7, {low[3]}, "R' - - - - . R' - - - - . R' - - -", 0.95, 1.0, "bass");
        const std::string funk = "R' - O, . R . R' - . T . F, S' - O . R' - . O, R, . R' - S . F . S' - O S,";
        walk(part, moog, plateau, plateau + 15, low, funk, 0.86, 1.05, "bass");
        walk(part, moog, plateau + 15, braise, {low[3]}, "R' - - . . . R' - - . . . R' - . .", 0.95, 1.05, "bass");
        walk(part, boom, braise, braise + 1, {low[0]}, "R' - - - - - - - - - - - . . . .", 0.98, 1.0, "bass");
        walk(part, dark, braise + 2, braise + 5, {low[2], low[3], low[1]}, "R' - - . . . R - . . . . F, - . .", 0.95, 0.8, "bass");
        walk(part, dark, braise + 6, braise + 7, {low[0]}, "R' - - - - - - - - - - - - - - -", 0.98, 0.8, "bass");
        auto t = part.render([](Stereo& a) { drive(a, 1.4, 0.45, 0.06); });
        compress(t.audio, -16, 3.0, 0.008, 0.14, 0.0);
        duck(t.audio, kicks, 0.45, 0.12);
        width(t.audio, 0.0, 0);
        together(t);
        t.mix(-16.8);
    }

    // ── Piano électrique ─────────────────────────────────────────────────
    {
        Part part(s, "melody", band);
        Fm rhodes;
        rhodes.ratio = 1.0; rhodes.index = 1.45; rhodes.indexDecay = 0.45; rhodes.ratio2 = 14.0; rhodes.index2 = 0.30; rhodes.index2Decay = 0.045; rhodes.tremolo = 0.22; rhodes.spread = 0.025; rhodes.amp = {0.002, 2.2, 0.0, 0.16};
        comp(part, rhodes, filament, seul, verse, "x......o........ x.........o..-..", 6.0, 0.95, "keys", 0);
        const std::string lazy = "x......o..-...o. x..o......x..-..";
        comp(part, rhodes, seul, seul + 7, verse, lazy, 4.5, 0.85, "keys", 1);
        comp(part, rhodes, trio, trio + 7, verse, lazy, 4.5, 0.85, "keys", 1);
        comp(part, rhodes, trio + 7, trio + 8, {verse[3]}, "X...............", 4.0, 1.0, "keys", 1);
        comp(part, rhodes, trio + 8, trio + 15, verse, "x..o...o..x...o. x..o..x...o..o-.", 3.2, 0.85, "keys", 1);
        comp(part, rhodes, trio + 15, colonnes, {verse[3]}, stop, 3.0, 1.0, "keys", 1);
        comp(part, rhodes, colonnes, colonnes + 15, fall, "X.......-..o....", 9.0, 0.95, "keys", 1);
        comp(part, rhodes, montee, montee + 4, lift, "o..o..o.o..o..o.", 2.0, 0.6, "", 0);
        comp(part, rhodes, plateau, plateau + 15, verse, "x..o..x...o.x..o", 2.6, 0.8, "keys", 1);
        comp(part, rhodes, braise, braise + 1, {verse[0]}, "X...............", 16.0, 1.0, "keys", 0);
        comp(part, rhodes, braise + 2, braise + 5, {verse[2], verse[3], verse[1]}, "x......o..-.....", 7.0, 0.8, "keys", 1);
        comp(part, rhodes, braise + 6, braise + 7, {verse[0]}, "x...............", 30.0, 0.9, "keys", 0);
        auto t = part.render([](Stereo& a) { drive(a, 0.8, 0.35, 0.05); chorus(a, 0.7, 2.2, 0.35); reverb(a, 1.6, 0.9, 4800, 0.012, 0.20, 220); });
        phaser(t.audio, 0.18, 0.5, 0.3, 0.25);
        sweepFilter(t.audio, Kind::Low, points({{0, 1100}, {at(filament + 4), 2600}, {at(seul), 9000}, {at(braise + 4), 9000}, {at(braise + 8), 1200}}, true), constant(0.0), 1, s.beatsPerSecond());
        equalize(t.audio, highPass(120));
        duck(t.audio, kicks, 0.22, 0.16);
        t.mix(-20.0);
    }
    {   // Les losanges : un accord ample, qui tremble en croches ; les deux derniers sont aspirés vers le suivant
        Part part(s, "melody", darks);
        Fm glass;
        glass.ratio = 1.0; glass.index = 1.9; glass.indexDecay = 1.1; glass.ratio2 = 7.0; glass.index2 = 0.4; glass.index2Decay = 0.25; glass.spread = 0.04; glass.amp = {0.003, 4.5, 0.0, 0.3};
        for (int i = 0; i < 4; ++i) {
            const auto& notes = lozenge[static_cast<std::size_t>(i)];
            for (std::size_t n = 0; n < notes.size(); ++n)
                part.add(s.seconds(at(losanges + i * 2)) + 0.014 * static_cast<double>(n), [=, midi = notes[n], held = s.seconds(7.4)](Stereo& out, double t) { glass.play(out, t, held, midi, 0.85, n % 2 ? 0.45 : -0.45); });
            s.note("lozenge", at(losanges + i * 2), 1.0);
        }
        auto t = part.render([](Stereo& a) { chorus(a, 0.5, 2.4, 0.4); reverb(a, 2.6, 1.2, 5200, 0.016, 0.40, 180); });
        // Une vague par croche : la lumière peut la suivre sans dépasser quatre éclats par seconde.
        gain(t.audio, [](double b) { return 1.0 - 0.55 * (0.5 - 0.5 * std::cos(2 * kPi * b * 2.0)); }, s.beatsPerSecond());
        t.mix(-19.5);
    }

    // ── Guitare ──────────────────────────────────────────────────────────
    {   // Le motif, à deux cordes : une quarte dessous, un petit glissé avant les notes fortes
        Part part(s, "melody", band);
        const Pluck string{4.5, 0.15, 0.14, 0.00045, 0.09, 0.09, 0.10};
        const auto one = [&](double beat, double heldBeats, const std::string& note, double v, double pan) {
            const double midi = parseNote(note), held = s.seconds(heldBeats);
            part.add(std::max(0.0, s.seconds(beat) - 0.055), [=](Stereo& out, double t) { string.play(out, t, 0.05, midi - 2, v * 0.45, pan); });
            part.add(s.seconds(beat), [=](Stereo& out, double t) { string.play(out, t, held, midi, v, pan); });
            s.note("lead", beat, std::min(v, 1.0));
        };
        // Un panneau, puis l'autre : grave à gauche, aigu à droite.
        one(at(0), 5, "C#3", 1.2, -0.5);            one(at(0), 5, "G#3", 0.8, -0.5);
        one(at(1, 2), 4, "G#4", 0.95, 0.5);         one(at(1, 2), 4, "D#5", 0.8, 0.5);
        one(at(2), 5, "A2", 1.2, -0.5);             one(at(2), 5, "E3", 0.8, -0.5);
        one(at(3, 2), 2, "B4", 0.95, 0.5);          one(at(3, 2), 2, "E5", 0.8, 0.5);
        one(at(4), 1.4, "G#5", 1.0, 0.35);          one(at(4, 1.5), 1.4, "E5", 0.9, -0.35);
        one(at(6), 1.4, "G#5", 1.0, 0.35);          one(at(6, 1.5), 1.4, "E5", 0.9, -0.35);
        one(at(6, 3), 2.5, "C#5", 0.95, 0.0);       one(at(6, 3), 2.5, "G#4", 0.7, 0.0);
        const auto slide = [&](int from, int to, double level) {
            s.melody(from, to, hook, 0.25, 0.95, [&, level](double t0, double held, double midi, double velocity, double) {
                if (velocity > 1.1) part.add(std::max(0.0, t0 - 0.050), [=](Stereo& out, double t) { string.play(out, t, 0.045, midi - 2, 0.42 * level, 0.18); });
                part.add(t0 + 0.004, [=](Stereo& out, double t) { string.play(out, t, held, midi, velocity * level, 0.18); });
            }, "lead");
            s.melody(from, to, below, 0.25, 0.95, part.voice(string, -0.12, 0.006, 0.62 * level), "");
        };
        slide(seul, seul + 7, 0.95);
        slide(trio, trio + 7, 0.95);
        slide(trio + 8, trio + 15, 0.85);
        s.melody(losanges, montee, ". . . . . . . . . . G#5 - F#5 - E5 - - - B4 - - - . . . . . . . . . . . . . . . . . . . . F#5 - E5 - D#5 - - - B4 - - - . . . . . . . . . . . . "
                                   ". . . . . . . . . . E5 - C#5 - B4 - - - G#4 - - - . . . . . . . . . . . . . . . . . . . . D#5 - E5 - F#5 - - - G#5 - - - - - . . . . . . . . . .", 0.25, 1.0, part.voice(string, 0.25, 0.006, 0.8), "lead");
        one(at(braise + 2), 1.4, "G#5", 0.85, 0.35);  one(at(braise + 2, 1.5), 2.0, "E5", 0.75, -0.35);
        one(at(braise + 4), 1.4, "G#5", 0.72, 0.35);  one(at(braise + 4, 1.5), 1.4, "E5", 0.62, -0.35);
        one(at(braise + 4, 3), 3, "C#5", 0.62, 0.0);
        one(at(braise + 6), 14, "C#3", 0.85, -0.3);   one(at(braise + 6) + 0.05, 14, "G#3", 0.55, -0.1);
        one(at(braise + 6) + 0.10, 14, "E4", 0.50, 0.1); one(at(braise + 6) + 0.15, 14, "D#5", 0.50, 0.3);
        auto t = part.render([&s](Stereo& a) {
            drive(a, 1.2, 0.45, 0.05);
            cabinet(a, 5600, 110, 2.0);
            chorus(a, 0.6, 1.6, 0.25);
            echo(a, s.seconds(0.75), 0.28, 0.16, 3600, true);
            reverb(a, 1.7, 1.0, 4800, 0.014, 0.24, 220);
        });
        t.mix(-19.6);
    }
    {   // La main droite : des cordes étouffées, en doubles croches, qui poussent le groove
        Part part(s, "melody", darks);
        const Pluck choked{0.5, 0.30, 0.10, 0.0004, 0.35, 0.025, 0.05};
        const auto tops = book({"E4 G#4 B4 D#5", "E4 G#4 A4 C#5", "E4 G#4 B4 C#5", "D#4 F#4 C5 E5"});
        const std::string scratch = "-.ox-.x.-ox.-.xo -.ox-.x-.ox.-xo.";
        comp(part, choked, trio + 8, trio + 15, tops, scratch, 0.28, 0.8, "", 0, 0.0, 0.15);
        comp(part, choked, plateau, plateau + 15, tops, scratch, 0.28, 0.9, "", 0, 0.0, 0.15);
        comp(part, choked, montee, montee + 6, {tops[3]}, "x.ox.ox.x.ox.ox.", 0.26, 0.7, "", 0, 0.0, 0.15);
        auto t = part.render([](Stereo& a) { drive(a, 1.5, 0.5, 0.05); cabinet(a, 5200, 260, 3.5); });
        sweepFilter(t.audio, Kind::Band, [](double b) { return 1500.0 * std::pow(2.0, 0.9 * std::sin(2 * kPi * b / 2.0)); }, constant(0.35), 1, s.beatsPerSecond());
        for (float& x : t.audio.l) x *= 0.55f;      // plutôt à droite
        together(t);
        t.mix(-26.0);
    }

    // ── La voix de synthèse ──────────────────────────────────────────────
    {   // Elle répond à la guitare, puis reprend le motif à sa place
        Part part(s, "melody", band);
        Saws voice;
        voice.voices = 2; voice.detune = 0.07; voice.spread = 0.3; voice.pulse = 0.35; voice.amp = {0.012, 0.4, 0.85, 0.07}; voice.cutoff = 3600; voice.opening = 0.8; voice.filter = {0.02, 0.3, 0.4, 0.1};
        voice.vibrato = 0.14; voice.glide = 0.055; voice.drive = 0.5;
        s.melody(trio + 8, trio + 15, answer, 0.25, 0.95, part.voice(voice, 0.0, 0.0, 0.8), "voice");
        const std::string slow = "G#4' - - - - - F#4 - E4 - - - - - B3 - C#4' - - - - - - - . . E4 - G#4 - B4 - B4' - - - - - G#4 - E4 - - - - - C#4 - D#4' - - - - - - - . . B3 - D#4 - F#4 - "
                                 "A4' - - - - - G#4 - F#4 - - - - - C#4 - E4' - - - - - - - . . F#4 - G#4 - B4 - C#5' - - - - - B4 - A4 - - - - - F#4 - G#4 - - - . . . . . . . . . . . .";
        s.melody(colonnes, colonnes + 7, slow, 0.25, 0.97, part.voice(voice, 0.0, 0.0, 0.9), "voice");
        s.melody(colonnes + 8, colonnes + 15, slow, 0.25, 0.97, part.voice(voice, 0.0, 0.0, 1.0), "voice");
        s.melody(colonnes + 8, colonnes + 15, slow, 0.25, 0.97, part.voice(voice, 0.25, 0.0, 0.45, 12.0), "");
        s.melody(montee + 7, plateau, ". . . . . . . . . . . . B4' - C5' -", 0.25, 0.9, part.voice(voice, 0.0), "pickup");
        s.melody(plateau, plateau + 15, hook, 0.25, 0.95, part.voice(voice, 0.0, 0.0, 1.0, -12.0), "voice");
        s.melody(plateau, plateau + 15, hook, 0.25, 0.95, part.voice(voice, 0.2, 0.0, 0.6), "lead");
        s.melody(plateau + 8, plateau + 15, below, 0.25, 0.95, part.voice(voice, -0.3, 0.0, 0.55), "");
        s.melody(plateau, plateau + 15, answer, 0.25, 0.95, part.voice(voice, -0.2, 0.0, 0.7), "");
        auto t = part.render([](Stereo&) {});
        // La bouche s'ouvre et se ferme : une syllabe par croche, jamais deux mesures pareilles.
        vowel(t.audio, [](double b) { return 1.5 + 1.5 * std::sin(2 * kPi * b * 0.5) * std::cos(2 * kPi * b * 0.1875); }, 0.72, s.beatsPerSecond());
        echo(t.audio, s.seconds(0.75), 0.30, 0.18, 3800, true);
        reverb(t.audio, 1.5, 0.9, 5200, 0.014, 0.18, 260);
        for (const Dark& dark : darks) if (!dark.room) {      // l'écho aussi se tait dans un noir
            const double from = s.seconds(dark.from) * kRate, to = s.seconds(dark.to) * kRate;
            for (auto i = static_cast<std::size_t>(from); i < std::min(t.audio.size(), static_cast<std::size_t>(to)); ++i) {
                const auto left = static_cast<float>(std::max(0.0, 1.0 - (static_cast<double>(i) - from) / (0.03 * kRate)));
                t.audio.l[i] *= left; t.audio.r[i] *= left;
            }
        }
        duck(t.audio, kicks, 0.18, 0.12);
        together(t);
        t.mix(-18.6);
    }
    {   // Les cuivres de synthèse : trois, trois, deux
        Part part(s, "melody", band);
        Saws brass;
        brass.voices = 6; brass.detune = 0.13; brass.spread = 0.9; brass.amp = {0.006, 0.20, 0.45, 0.05}; brass.cutoff = 650; brass.opening = 2.8; brass.filter = {0.012, 0.16, 0.22, 0.05}; brass.drive = 0.5;
        const auto play = [&](int from, int to, const std::vector<std::vector<double>>& chords, const std::string& pattern, double held, double level, const std::string& name) { comp(part, brass, from, to, chords, pattern, held, level, name, 1); };
        play(trio + 15, colonnes, {verse[3]}, stop, 1.6, 1.0, "stab");
        play(colonnes, colonnes + 7, fall, "X...............", 2.6, 0.8, "column");
        play(colonnes + 7, colonnes + 8, {fall[7]}, "X...............", 2.6, 1.0, "column");
        play(colonnes + 8, colonnes + 15, fall, "X.....X.....X...", 1.6, 0.9, "column");
        play(colonnes + 15, losanges, {fall[7]}, "X...............", 2.6, 1.0, "column");
        play(montee, montee + 6, lift, "X.....X.....X...", 1.5, 0.75, "stab");
        play(montee + 6, montee + 7, {lift[6]}, stop, 3.0, 1.1, "stab");
        play(plateau, plateau + 15, verse, "X.....X.....X... X.....X...o.X.o.", 1.5, 1.0, "stab");
        play(plateau + 15, braise, {verse[3]}, stop, 1.6, 1.1, "stab");
        play(braise, braise + 1, {verse[0]}, "X...............", 6.0, 0.9, "stab");
        auto t = part.render(room(1.1, 0.9, 5600, 0.22, 240));
        gain(t.audio, points({{at(montee), 0.45}, {at(montee + 6), 1.0}}), s.beatsPerSecond());
        equalize(t.audio, highPass(170));
        together(t);
        t.mix(-20.8);
    }
    {   // Des perles en doubles croches : l'électro du plateau
        Part part(s, "melody", band);
        Saws bead;
        bead.voices = 2; bead.pulse = 0.6; bead.detune = 0.06; bead.spread = 0.6; bead.amp = {0.002, 0.10, 0.0, 0.04}; bead.cutoff = 700; bead.opening = 3.0; bead.filter = {0.002, 0.08, 0.0, 0.04}; bead.resonance = 0.35;
        const auto pour = [&](int from, int to, const std::vector<std::vector<double>>& chords, double level) {
            static constexpr std::size_t kOrder[16] = {1, 3, 2, 4, 1, 4, 3, 2, 4, 2, 3, 1, 4, 3, 2, 3};
            for (int bar = from; bar < to; ++bar) for (int i = 0; i < 16; ++i) {
                const auto& notes = chords[static_cast<std::size_t>(bar - from) % chords.size()];
                const double midi = notes[std::min(kOrder[i], notes.size() - 1)] + (i % 4 == 3 ? 24 : 12), beat = at(bar, i * 0.25) + (i % 2 ? s.swing * 0.25 : 0.0), v = level * (i % 4 == 0 ? 1.0 : i % 2 ? 0.6 : 0.8);
                part.add(s.seconds(beat), [=](Stereo& out, double t) { bead.play(out, t, 0.08, midi, v, i % 2 ? 0.5 : -0.5); });
                s.note("arpeggio", beat, std::min(v, 1.0));
            }
        };
        pour(colonnes + 8, colonnes + 15, fall, 0.8);
        pour(montee, montee + 6, {verse[3]}, 0.8);
        pour(plateau, plateau + 15, verse, 1.0);
        auto t = part.render([&s](Stereo& a) { echo(a, s.seconds(0.75), 0.38, 0.30, 5200, true); reverb(a, 1.4, 0.9, 6000, 0.012, 0.18, 400); });
        sweepFilter(t.audio, Kind::Low, points({{at(colonnes + 8), 1600}, {at(colonnes + 15), 7000}, {at(montee), 600}, {at(montee + 6), 9000}, {at(plateau), 5000}, {at(plateau + 15), 14000}}, true), constant(0.1), 1, s.beatsPerSecond());
        duck(t.audio, kicks, 0.35, 0.16);
        together(t);
        t.mix(-24.5);
    }

    // ── Nappes ───────────────────────────────────────────────────────────
    {
        Part part(s, "pads", band);
        Saws air;
        air.voices = 6; air.detune = 0.14; air.spread = 1.0; air.amp = {0.25, 0.8, 0.9, 0.35}; air.cutoff = 1700; air.noise = 0.012;
        const auto lay = [&](int from, int to, const std::vector<std::vector<double>>& chords, int bars, double level) {
            for (int bar = from; bar < to; bar += bars) {
                const auto& notes = chords[static_cast<std::size_t>((bar - from) / bars) % chords.size()];
                for (std::size_t n = 1; n < notes.size(); ++n) part.add(s.seconds(at(bar)), [=, midi = notes[n], held = s.seconds(std::min(bars, to - bar) * 4)](Stereo& out, double t) { air.play(out, t, held, midi, level, (midi - 62) * 0.04); });
            }
        };
        lay(filament, seul, verse, 1, 0.5);
        lay(seul, seul + 7, verse, 1, 0.55);
        lay(trio, trio + 15, verse, 1, 0.6);
        lay(colonnes, colonnes + 15, fall, 1, 1.0);
        lay(losanges, montee, lozenge, 2, 0.9);
        lay(montee, montee + 7, lift, 1, 0.9);
        lay(plateau, plateau + 15, verse, 1, 1.0);
        lay(braise, braise + 3, {verse[0]}, 3, 0.8);
        lay(braise + 4, braise + 8, {verse[0]}, 4, 0.5);
        auto t = part.render(room(2.2, 1.2, 4600, 0.35));
        vowel(t.audio, [](double b) { return 2.2 + 1.6 * std::sin(2 * kPi * b / 32.0); }, 0.45, s.beatsPerSecond());
        chorus(t.audio, 0.4, 2.6, 0.4);
        equalize(t.audio, highPass(200));
        duck(t.audio, kicks, 0.42, 0.24);
        together(t);
        t.mix(-24.0);
    }
    {   // La poussière d'un vieux disque, au début et à la fin
        auto t = s.track("pads");
        dust(t.audio, 0.0, s.seconds(at(seul)), 1.0, 1977);
        dust(t.audio, s.seconds(at(braise + 2)), s.seconds(at(braise + 8)), 1.0, 1978);
        equalize(t.audio, highPass(500));
        t.mix(-38.0);
    }
    return s;
}

} // namespace music
