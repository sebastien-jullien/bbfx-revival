// Les deux morceaux de la 3.8 : « Vertige » et « Encre ».

#include "Songs.h"

namespace music {

using Kind = StateFilter::Kind;

namespace {

Biquad highPass(double hz) { Biquad b; b.highPass(hz); return b; }

/// Part d'une hauteur dans un son sans haut ni bas : forte au milieu, éteinte aux deux bouts.
double middle(double midi) { const double away = (midi - 66.0) / 17.0; return std::exp(-away * away); }

/// Un son qui glisse sans jamais arriver : huit octaves à la fois, chacune paraît quand une autre s'éteint.
/// `octaves` : octaves par seconde, négatif = il tombe.
void endlessGlide(Stereo& out, double at, double seconds, double midi, double octaves, double level) {
    const auto from = static_cast<std::size_t>(at * kRate), count = static_cast<std::size_t>(seconds * kRate);
    for (int voice = 0; voice < 8; ++voice) for (int side = 0; side < 2; ++side) {
        double phase = 0.13 * voice + 0.31 * side;
        for (std::size_t i = 0; i < count && from + i < out.size(); ++i) {
            const double t = static_cast<double>(i) / kRate;
            double high = midi + 12.0 * (voice + octaves * t) - 12.0 * 8.0 * std::floor((midi - 18.0 + 12.0 * (voice + octaves * t)) / 96.0);
            const double part = middle(high);
            phase += noteFrequency(high + (side ? 0.06 : -0.06)) / kRate;
            phase -= std::floor(phase);
            const double edge = std::min({t / 0.6, (seconds - t) / 0.25, 1.0});
            const float y = static_cast<float>((std::sin(2 * kPi * phase) + 0.25 * std::sin(4 * kPi * phase)) * part * edge * level);
            (side ? out.r : out.l)[from + i] += y;
        }
    }
}

/// Une marche d'un escalier de notes qui monte (ou descend) sans fin : la même note à toutes les octaves.
void endlessStep(Stereo& out, double at, double held, double midi, double velocity, const Fm& voice, double pan) {
    const double low = 24.0 + std::fmod(midi, 12.0);
    for (int octave = 0; octave < 7; ++octave) {
        const double high = low + 12.0 * octave, part = middle(high);
        if (part > 0.04) voice.play(out, at, held, high, velocity * part, pan);
    }
}

/// Craquements et souffle d'un vieux disque.
void oldRecord(Stereo& out, double at, double seconds, double level, std::uint32_t seed) {
    Random random(seed);
    const auto from = static_cast<std::size_t>(at * kRate), count = static_cast<std::size_t>(seconds * kRate);
    float slowL = 0, slowR = 0, click = 0, side = 0;
    for (std::size_t i = 0; i < count && from + i < out.size(); ++i) {
        slowL += (random.bipolar() - slowL) * 0.35f;
        slowR += (random.bipolar() - slowR) * 0.35f;
        if (random.unit() < 0.00016f) { click = 0.3f + 1.2f * random.unit() * random.unit(); side = random.bipolar(); }
        click *= 0.93f;
        const float pop = click * random.bipolar();
        out.l[from + i] += static_cast<float>(level) * (0.045f * slowL + pop * (1 - side * 0.6f));
        out.r[from + i] += static_cast<float>(level) * (0.045f * slowR + pop * (1 + side * 0.6f));
    }
}

} // namespace

// ── 9. Vertige — trance, fa dièse mineur ─────────────────────────────────────
// Un son tombe sans fin sous le premier drop, un escalier de notes monte sans fin dans le silence.
Song vertige() {
    Song s("vertige", "Vertige", 138, "F# minor");
    const int bord = s.section("Bord", "intro", 8), chute = s.section("Chute", "drop", 16), escaliers = s.section("Escaliers", "break", 12);
    const int canyon = s.section("Canyon", "drop", 16), sortie = s.section("Sortie", "drop", 16);
    const int end = s.bars();
    s.tail = 5.0;
    // Le coup d'arrêt : une mesure où seule la salle résonne. Puis le souffle retenu avant le canyon.
    s.hush(escaliers * 4, escaliers * 4 + 4, {"drums", "bass", "melody"});
    s.hush(canyon * 4 - 2, canyon * 4, {"drums", "bass", "melody"});
    s.room("drums", 1.0, 0.7, 6200, 0.004);
    s.room("melody", 3.0, 1.2, 5800, 0.02);
    s.room("pads", 6.0, 1.6, 4600, 0.03);
    const std::string fall = "F#2 A3 C#4 F#4 | D2 A3 D4 F#4 | B1 B3 D4 F#4 | C#2 G#3 C#4 E4";
    const std::string lift = "D2 A3 D4 F#4 | E2 B3 E4 G#4 | F#2 A3 C#4 F#4 | A1 A3 C#4 E4";
    const auto fallRoot = [](int bar) { return std::vector<std::string>{"F#1", "D1", "B0", "C#1"}[static_cast<std::size_t>(bar / 2 % 4)]; };
    const auto liftRoot = [](int bar) { return std::vector<std::string>{"D1", "E1", "F#1", "A0"}[static_cast<std::size_t>(bar / 2 % 4)]; };

    {   // Grosse caisse
        auto t = s.track("drums");
        const Kick full{215, 47, 0.027, 0.27, 0.5, 2.2}, far{120, 47, 0.034, 0.32, 0.02, 1.2};
        const auto hit = [&](const Kick& k) { return [&t, &k](double at, double v) { k.hit(t.audio, at, v); }; };
        s.rhythm(bord + 2, bord + 6, "x.......x.......", "kick", hit(far));
        s.rhythm(bord + 6, chute - 1, "x...x...x...x...", "kick", hit(far));
        for (const int from : {chute, chute + 8, canyon, canyon + 8, sortie}) {
            s.rhythm(from, from + 7, "x...x...x...x...", "kick", hit(full));
            s.rhythm(from + 7, from + 8, from == chute + 8 ? "x...x...x......." : "x...x...x..x..x.", "kick", hit(full));
        }
        s.rhythm(canyon - 4, canyon - 2, "x...x...x...x...", "kick", hit(far));
        s.rhythm(sortie + 8, end - 4, "x...x...x...x...", "kick", hit(full));
        s.rhythm(end - 4, end - 1, "x...............", "kick", hit(far));
        t.mix(-16.8);
    }
    const auto kicks = s.times("kick");
    {   // Claps, et les roulements qui annoncent chaque départ
        auto t = s.track("drums");
        const Clap clap{0.17, 1500, 0.012};
        const Snare body{210, 0.08, 0.12, 2300, 0.45, 0.7};
        const auto hit = [&](double at, double v) { clap.hit(t.audio, at, v); body.hit(t.audio, at, v * 0.5); };
        s.rhythm(chute, escaliers, "....x.......x...", "snare", hit);
        s.rhythm(canyon, end - 4, "....x.......x...", "snare", hit);
        t.mix(-22.0, 0.25);
        auto rolls = s.track("drums");
        const Snare tight{230, 0.06, 0.09, 2700, 0.5, 0.9};
        roll(s, rolls, chute - 2, chute, "roll", tight);
        roll(s, rolls, canyon - 4, canyon, "roll", tight);
        roll(s, rolls, sortie - 1, sortie, "roll", tight);
        sweepFilter(rolls.audio, Kind::High, points({{(chute - 2) * 4, 220}, {chute * 4 - 0.1, 1000}, {(canyon - 4) * 4, 200}, {canyon * 4 - 0.1, 1300}, {(sortie - 1) * 4, 300}, {sortie * 4, 900}}, true), constant(0.1), 2, s.beatsPerSecond());
        rolls.mix(-24.0, 0.35);
    }
    {   // Charlestons et cymbales
        auto t = s.track("drums");
        const Metal closed{0.03, 8800, 0.5, 1.08}, open{0.15, 7600, 0.5, 1.0}, crash{1.7, 4200, 0.55, 0.92}, ride{0.3, 5400, 0.2, 1.65};
        Random random(38);
        const auto tick = [&](double at, double v) { closed.hit(t.audio, at, v * (0.8 + 0.3 * random.unit()), random.bipolar() * 0.35); };
        const auto splash = [&](double at, double v) { open.hit(t.audio, at, v, 0.1); };
        s.rhythm(bord + 4, chute - 1, "..o...o...o...o.", "hat", tick);
        for (const auto& [from, to] : {std::pair{chute, escaliers}, std::pair{canyon, end - 4}}) {
            s.rhythm(from, to, "o-o-o-o-o-o-o-oo", "hat", tick);
            s.rhythm(from, to, "..x...x...x...x.", "open_hat", splash);
        }
        s.rhythm(chute + 8, escaliers, "x...x...x...x...", "", [&](double at, double v) { ride.hit(t.audio, at, v * 0.5, 0.35); });
        s.rhythm(canyon + 8, end - 4, "x.o.x.o.x.o.x.o.", "", [&](double at, double v) { ride.hit(t.audio, at, v * 0.5, 0.35); });
        for (int b : {chute, chute + 8, escaliers, canyon, canyon + 8, sortie, sortie + 8, end - 4}) {
            if (b != escaliers) crash.hit(t.audio, s.seconds(b * 4), 1.0, b % 16 ? 0.25 : -0.25);
            s.note("crash", b * 4, 1.0);
        }
        equalize(t.audio, highPass(5200));
        t.mix(-26.0, 0.1);
    }
    {   // Basse : trois doubles croches entre deux coups
        auto t = s.track("bass");
        Saws bass;
        bass.voices = 2; bass.detune = 0.05; bass.spread = 0.1; bass.sub = 0.5; bass.amp = {0.002, 0.09, 0.5, 0.03}; bass.cutoff = 190; bass.opening = 2.0; bass.filter = {0.001, 0.09, 0.1, 0.03}; bass.resonance = 0.2; bass.drive = 0.5;
        const auto play = [&](int from, int to, const auto& root) {
            for (int b = from; b < to; ++b) {
                const std::string n = root(b - from), beat = ". " + n + ", " + n + "' " + n + " ";
                s.melody(b, b + 1, beat + beat + beat + beat, 0.25, 0.8, solo(t, bass), "bass");
            }
        };
        play(chute, escaliers, fallRoot);
        play(canyon, end - 4, liftRoot);
        duck(t.audio, kicks, 0.85, 0.09);
        width(t.audio, 0.0, 0);
        t.mix(-17.8);
    }
    {   // Ligne acide : elle glisse d'une note à l'autre et s'ouvre peu à peu
        auto t = s.track("bass");
        Saws acid;
        acid.voices = 1; acid.amp = {0.002, 0.16, 0.45, 0.04}; acid.cutoff = 260; acid.opening = 2.6; acid.filter = {0.001, 0.12, 0.0, 0.04}; acid.resonance = 0.78; acid.glide = 0.035; acid.drive = 0.7;
        const std::string line = "F#2' F#2 F#3 . F#2 A2' . F#2 C#3 . F#2' E3 . F#2 A2 C#3' | F#2' . F#3 F#2 . E3' F#2 . A2 B2' . F#2 C#3' . E3 F#3";
        s.melody(chute + 4, escaliers, line, 0.25, 0.9, solo(t, acid), "acid");
        s.melody(canyon + 8, end - 4, line, 0.25, 0.9, solo(t, acid), "acid");
        sweepFilter(t.audio, Kind::Low, points({{(chute + 4) * 4, 500}, {escaliers * 4 - 1, 5200}, {(canyon + 8) * 4, 1400}, {(end - 4) * 4, 7000}}, true), constant(0.25), 2, s.beatsPerSecond());
        duck(t.audio, kicks, 0.5, 0.12);
        equalize(t.audio, highPass(180));
        echo(t.audio, s.seconds(0.75), 0.35, 0.22, 4200, true);
        t.mix(-23.5, 0.15);
    }
    {   // La chute : un son qui tombe sans fin, sous le bord et sous le premier drop
        auto t = s.track("pads");
        endlessGlide(t.audio, 0.0, s.seconds(chute * 4), 66, -0.11, 0.5);
        endlessGlide(t.audio, s.seconds(chute * 4), s.seconds((escaliers - chute) * 4), 66, -0.32, 0.6);
        endlessGlide(t.audio, s.seconds((canyon - 4) * 4), s.seconds(14), 66, 0.55, 0.8);
        phaser(t.audio, 0.11, 0.7, 0.4, 0.35);
        duck(t.audio, kicks, 0.6, 0.2);
        t.mix(-25.0, 0.45);
    }
    {   // L'escalier : la même gamme monte, une marche par croche, et ne se retrouve jamais plus haut
        auto t = s.track("melody");
        Fm step;
        step.ratio = 2.0; step.index = 1.1; step.indexDecay = 0.18; step.ratio2 = 7.0; step.index2 = 0.4; step.index2Decay = 0.05; step.amp = {0.002, 0.7, 0.0, 0.3};
        const auto climb = [&](int from, int to, const std::vector<double>& scale, double every, double level) {
            int i = 0;
            for (double beat = from * 4; beat < to * 4 - 1e-6; beat += every, ++i) {
                const double velocity = level * (i % 4 == 0 ? 1.0 : 0.7);
                endlessStep(t.audio, s.seconds(beat), s.seconds(every * 1.6), scale[static_cast<std::size_t>(i) % scale.size()], velocity, step, i % 2 ? 0.3 : -0.3);
                s.note("stair", beat, velocity);
            }
        };
        const auto up = parseChord("F#3 G#3 A3 B3 C#4 D4 E4");
        climb(escaliers + 1, escaliers + 8, up, 0.5, 0.8);
        climb(escaliers + 8, canyon, up, 0.25, 0.9);
        // Dans la descente du bord, la même gamme, à l'envers et de loin.
        std::vector<double> down(up.rbegin(), up.rend());
        climb(bord, chute, down, 1.0, 0.45);
        echo(t.audio, s.seconds(0.75), 0.45, 0.35, 5200, true);
        t.mix(-20.5, 0.5);
    }
    {   // Arpège serré
        auto t = s.track("melody");
        Saws pluck;
        pluck.voices = 3; pluck.detune = 0.10; pluck.spread = 0.6; pluck.amp = {0.001, 0.11, 0.0, 0.07}; pluck.cutoff = 900; pluck.opening = 2.8; pluck.filter = {0.001, 0.09, 0.0, 0.05}; pluck.resonance = 0.25;
        s.chords(bord + 4, escaliers, "F#3 A3 C#4 E4 | D3 F#3 A3 C#4 | B2 D3 F#3 A3 | C#3 E3 G#3 B3", 2, arpeggio(s, solo(t, pluck), 0.25, 0.55, 2, {0, 3, 5, 2, 7, 4, 1, 6}));
        s.chords(canyon, end - 2, "D3 F#3 A3 C#4 | E3 G#3 B3 D4 | F#3 A3 C#4 E4 | A2 C#3 E3 G#3", 2, arpeggio(s, solo(t, pluck), 0.25, 0.55, 2, {0, 3, 5, 2, 7, 4, 1, 6}));
        sweepFilter(t.audio, Kind::Low, points({{0, 300}, {chute * 4, 2600}, {escaliers * 4, 5200}, {canyon * 4, 3000}, {sortie * 4, 8000}, {end * 4, 500}}, true), constant(0.3), 2, s.beatsPerSecond());
        echo(t.audio, s.seconds(0.75), 0.48, 0.35, 5000, true);
        duck(t.audio, kicks, 0.45, 0.16);
        t.mix(-22.5, 0.25);
    }
    {   // Grands accords, coupés en doubles croches sous la chute, larges au canyon
        auto t = s.track("melody");
        Saws wide;
        wide.voices = 7; wide.detune = 0.17; wide.spread = 1.0; wide.amp = {0.004, 0.3, 0.8, 0.12}; wide.cutoff = 5200; wide.opening = 0.8;
        const auto stab = [&](int from, int to, const std::string& chords, const std::string& pattern) {
            std::vector<std::vector<double>> each;
            std::string one;
            for (char c : chords + "|") { if (c == '|') { each.push_back(parseChord(one)); one.clear(); } else one += c; }
            for (int b = from; b < to; ++b)
                s.rhythm(b, b + 1, pattern, "chord", [&](double at, double v) {
                    const auto& notes = each[static_cast<std::size_t>((b - from) / 2 % 4)];
                    for (std::size_t i = 1; i < notes.size(); ++i) wide.play(t.audio, at, s.seconds(v > 0.9 ? 0.4 : 0.2), notes[i] + 12, v * 0.75, i % 2 ? 0.2 : -0.2);
                });
        };
        stab(chute + 8, escaliers, fall, "x..x..x.x..x..o.");
        stab(canyon, sortie, lift, "x..o..x...x..o..");
        stab(sortie, end - 4, lift, "x.xox.xox.xox.xo");
        duck(t.audio, kicks, 0.7, 0.2);
        equalize(t.audio, highPass(240));
        t.mix(-20.5, 0.3);
    }
    {   // Thème
        auto t = s.track("melody");
        Saws lead;
        lead.voices = 7; lead.detune = 0.13; lead.spread = 0.7; lead.amp = {0.006, 0.4, 0.8, 0.14}; lead.cutoff = 4200; lead.opening = 1.0; lead.filter = {0.004, 0.3, 0.4, 0.1}; lead.vibrato = 0.08; lead.glide = 0.03;
        const std::string theme = "F#5 - - A5 - - F#5 - D5 - - E5 - - F#5 - G#5 - - B5 - - G#5 - E5 - - F#5 - - G#5 - "
                                  "A5 - - C#6 - - A5 - F#5 - - G#5 - - A5 - E5 - - - C#5 - E5 - A5 - G#5 - E5 - - -";
        const std::string answer = "F#5 - - A5 - - D6 - - - A5 - F#5 - A5 - G#5 - - B5 - - E6 - - - B5 - G#5 - B5 - "
                                   "A5 - - C#6 - - F#6 - - - C#6 - A5 - C#6 - E6 - - D6 - - C#6 - B5 - A5 - G#5 - - -";
        s.melody(canyon, sortie, theme, 0.25, 0.92, solo(t, lead), "lead");
        s.melody(sortie, end - 4, answer, 0.25, 0.92, solo(t, lead), "lead");
        // Au milieu des escaliers, le thème passe une première fois, tout seul et à mi-voix.
        Saws hum = lead;
        hum.voices = 2; hum.cutoff = 900; hum.amp = {0.06, 0.4, 0.8, 0.5};
        auto soft = s.track("melody");
        s.melody(escaliers + 4, escaliers + 8, theme, 0.25, 0.95, solo(soft, hum), "");
        reverb(soft.audio, 3.5, 1.3, 5000, 0.02, 0.5, 200);
        soft.mix(-24.0, 0.4);
        echo(t.audio, s.seconds(0.75), 0.4, 0.28, 5200, true);
        duck(t.audio, kicks, 0.35, 0.16);
        t.mix(-18.3, 0.3);
    }
    {   // Nappes : presque rien au bord, toute la lumière dans les escaliers
        auto t = s.track("pads");
        Saws pad;
        pad.voices = 6; pad.detune = 0.15; pad.spread = 1.0; pad.amp = {0.7, 0.8, 0.9, 1.4}; pad.cutoff = 5200; pad.noise = 0.02;
        s.chords(bord, escaliers, fall, 2, together(t, pad, 0.6));
        s.chords(escaliers, canyon, "D2 A3 C#4 F#4 A4 | E2 B3 D4 G#4 B4 | F#2 A3 C#4 E4 A4", 4, together(t, pad, 0.8));
        s.chords(canyon, end, lift, 2, together(t, pad, 0.65));
        sweepFilter(t.audio, Kind::Low, points({{0, 260}, {chute * 4, 1200}, {escaliers * 4 - 0.5, 2000}, {escaliers * 4, 7000}, {canyon * 4, 3600}, {sortie * 4, 6000}, {end * 4, 500}}, true), constant(0.12), 2, s.beatsPerSecond());
        chorus(t.audio, 0.4, 3.2, 0.6);
        equalize(t.audio, highPass(150));
        duck(t.audio, kicks, 0.6, 0.24);
        t.mix(-21.0, 0.4);
    }
    {   // Souffles et chocs
        auto t = s.track("pads");
        const Impact boom{52, 2.8, 0.5};
        for (int b : {chute, escaliers, canyon, sortie, end - 4}) boom.hit(t.audio, s.seconds(b * 4), b == escaliers ? 0.8 : 1.0);
        const Sweep up{280, 9500, 0.5, 2.2, 0.2}, down{8500, 260, 0.45, 1.6, 0.1};
        up.play(t.audio, s.seconds((chute - 4) * 4), s.seconds(16), 0.9);
        up.play(t.audio, s.seconds((canyon - 4) * 4), s.seconds(14), 1.0);
        up.play(t.audio, s.seconds((sortie - 2) * 4), s.seconds(8), 0.8);
        for (int b : {chute, escaliers, canyon, sortie, end - 4}) down.play(t.audio, s.seconds(b * 4), s.seconds(12), 0.7);
        t.mix(-26.0, 0.35);
    }
    return s;
}

// ── 10. Encre — hip-hop lent, si bémol mineur ────────────────────────────────
// Un vieux disque, un piano, une batterie qui traîne. Chaque note du piano est une goutte.
Song encre() {
    Song s("encre", "Encre", 92, "Bb minor");
    const int papier = s.section("Papier", "intro", 4), taches = s.section("Taches", "verse", 12), affiches = s.section("Affiches", "drop", 12);
    const int trame = s.section("Points", "break", 12), lavis = s.section("Lavis", "outro", 8);
    const int end = s.bars();
    s.swing = 0.30;
    s.tail = 5.0;
    s.room("drums", 0.8, 0.5, 4200, 0.004);
    s.room("melody", 2.6, 1.1, 4600, 0.02);
    s.room("pads", 5.0, 1.5, 4200, 0.03);
    const char* chords[] = {"Bb2 Db4 F4 Ab4 C5", "Gb2 Bb3 Db4 F4 Ab4", "Eb2 Bb3 Db4 Gb4 F4", "F2 A3 Eb4 Gb4 C5"};
    const char* roots[] = {"Bb1", "Gb1", "Eb1", "F1"};

    {   // Grosse caisse, sèche et sourde
        auto t = s.track("drums");
        const Kick dusty{135, 49, 0.030, 0.23, 0.3, 2.4}, heavy{150, 41, 0.045, 0.62, 0.35, 2.0};
        const auto hit = [&](double at, double v) { dusty.hit(t.audio, at, v); };
        const auto deep = [&](double at, double v) { heavy.hit(t.audio, at, v); };
        s.rhythm(taches, affiches - 1, "x......x..x..... x.....x...x..-..", "kick", hit);
        s.rhythm(affiches - 1, affiches, "x......x........", "kick", hit);
        s.rhythm(affiches, trame - 1, "x......x..x...x. x..x......x.....", "kick", deep);
        s.rhythm(trame - 1, trame, "x......x..x.x.x.", "kick", deep);
        s.rhythm(trame + 4, lavis, "x.........x.....", "kick", hit);
        s.rhythm(lavis, lavis + 4, "x......x..x.....", "kick", hit);
        t.mix(-16.5);
    }
    const auto kicks = s.times("kick");
    {   // Caisse claire en retard d'un cheveu, et ses notes fantômes
        auto t = s.track("drums");
        const Snare snare{196, 0.11, 0.17, 1500, 0.75, 0.9};
        const Clap clap{0.13, 1250, 0.012};
        const auto hit = [&](double at, double v) { snare.hit(t.audio, at + 0.012, v); if (v > 0.9) clap.hit(t.audio, at + 0.016, v * 0.5); };
        s.rhythm(taches, affiches, "....x..-.-..x... ....x..-....x.-o", "snare", hit);
        s.rhythm(affiches, trame, "....x..-.-..x..- ....x..-.o..x.oo", "snare", hit);
        s.rhythm(trame + 4, lavis, "........x.......", "snare", hit);
        s.rhythm(lavis, lavis + 4, "....x.......x...", "snare", hit);
        crush(t.audio, 11, 2, 0.35);
        t.mix(-20.0, 0.18);
    }
    {
        auto t = s.track("drums");
        const Metal closed{0.032, 7400, 0.6, 1.0}, open{0.16, 6800, 0.55, 1.0}, crash{1.4, 3800, 0.6, 0.9};
        Random random(92);
        const auto tick = [&](double at, double v) { closed.hit(t.audio, at, v * (0.75 + 0.35 * random.unit()), 0.15 + random.bipolar() * 0.2); };
        s.rhythm(taches, affiches, "x.o.x.o.x.o.x.o. x.o.x.ooo.o.x.o.", "hat", tick);
        s.rhythm(affiches, trame, "xoo.xoo.xooox.oo x.ooxoo.xoo.oooo", "hat", tick);
        s.rhythm(trame, lavis, "-.o.-.o.-.o.-.oo", "hat", tick);
        s.rhythm(lavis, lavis + 4, "x.o.x.o.x.o.x.o.", "hat", tick);
        s.rhythm(taches + 4, trame, "..............x. ................", "open_hat", [&](double at, double v) { open.hit(t.audio, at, v * 0.8, 0.2); });
        for (int b : {taches, affiches, affiches + 8, trame, lavis}) { crash.hit(t.audio, s.seconds(b * 4), 0.8, -0.3); s.note("crash", b * 4, 1.0); }
        crush(t.audio, 10, 2, 0.3);
        t.mix(-27.0, 0.08);
    }
    {   // Basse ronde, puis lourde sous les affiches
        auto t = s.track("bass");
        Saws round, deep;
        round.voices = 1; round.amp = {0.006, 0.3, 0.6, 0.08}; round.cutoff = 240; round.opening = 1.0; round.filter = {0.004, 0.2, 0.2, 0.08}; round.sub = 0.7; round.glide = 0.04;
        deep.voices = 1; deep.pulse = 0.2; deep.amp = {0.004, 0.9, 0.5, 0.12}; deep.cutoff = 150; deep.opening = 1.4; deep.filter = {0.003, 0.25, 0.2, 0.1}; deep.sub = 1.0; deep.glide = 0.06; deep.drive = 0.8;
        for (int b = taches; b < lavis + 4; ++b) {
            const std::string n = roots[(b - taches) % 4], up = n.substr(0, n.size() - 1) + "2";
            if (b >= affiches && b < trame) s.melody(b, b + 1, n + "' - - . . . . " + n + " . . " + n + " - . . " + up + " .", 0.25, 0.95, solo(t, deep), "bass");
            else if (b >= trame && b < trame + 4) s.melody(b, b + 1, n + " - - - - - - - - - - - . . . .", 0.25, 0.95, solo(t, round), "bass");
            else s.melody(b, b + 1, n + " - . . . . . " + n + " - . " + up + " . . " + n + ", . .", 0.25, 0.9, solo(t, round), "bass");
        }
        duck(t.audio, kicks, 0.5, 0.14);
        width(t.audio, 0.0, 0);
        t.mix(-17.8);
    }
    {   // Le piano : une goutte par note
        auto t = s.track("melody");
        Fm keys;
        keys.ratio = 1.0; keys.index = 1.25; keys.indexDecay = 0.35; keys.ratio2 = 3.0; keys.index2 = 0.5; keys.index2Decay = 0.08; keys.amp = {0.002, 1.5, 0.0, 0.5};
        const auto drop = [&](double at, double held, double midi, double velocity, double) {
            keys.play(t.audio, at, held, midi, velocity, (midi - 72) * 0.03);
            keys.play(t.audio, at + 0.004, held, midi - 12, velocity * 0.45, (midi - 72) * 0.03);
        };
        const std::string alone = "F5' - - - - - - - . . . . . . . . Db5 - - - - - Ab4 - - - . . . . . . Bb4 - - - - - . . F5, - - - - - . . C5 - - - - - A4 - - - . . Eb5, - . .";
        const std::string turning = "F5' . . Db5 . . Ab4 . . . Bb4, . Db5 . . . F5 . . Db5 . . Bb4 . . . Ab4, . Gb4 . . . "
                                    "Bb4' . . Db5 . . Gb5 . . . F5, . Db5 . . . C5 . . Eb5 . . A4 . . . C5, . F4 . Gb4 .";
        s.melody(papier, taches, alone, 0.25, 1.0, drop, "piano");
        s.melody(taches, affiches, turning, 0.25, 1.0, drop, "piano");
        s.melody(lavis, lavis + 4, turning, 0.25, 1.0, drop, "piano");
        s.melody(lavis + 4, end, alone, 0.25, 1.0, drop, "piano");
        for (int b = taches; b < end - 4; ++b) {
            if (b >= affiches && b < lavis) continue;
            const auto notes = parseChord(chords[(b - taches) % 4]);
            for (double n : notes) keys.play(t.audio, s.seconds(b * 4), s.seconds(3), n - (n > 60 ? 0 : 0), 0.28, (n - 60) * 0.02);
        }
        chorus(t.audio, 0.3, 1.4, 0.25);        // la platine n'est pas tout à fait ronde
        crush(t.audio, 12, 1, 0.25);
        t.mix(-18.5, 0.35);
    }
    {   // Les affiches : des cuivres secs, un par mot
        auto t = s.track("melody");
        Saws brass;
        brass.voices = 5; brass.detune = 0.12; brass.spread = 0.7; brass.amp = {0.012, 0.16, 0.35, 0.05}; brass.cutoff = 700; brass.opening = 2.4; brass.filter = {0.02, 0.14, 0.2, 0.05}; brass.drive = 0.4;
        for (int b = affiches; b < trame; ++b) {
            const auto notes = parseChord(chords[(b - affiches) % 4]);
            const std::string pattern = b % 2 ? "x.....x.....x.x." : "x.......x..x....";
            s.rhythm(b, b + 1, pattern, "stab", [&](double at, double v) { for (std::size_t i = 1; i < notes.size(); ++i) brass.play(t.audio, at, 0.16, notes[i], v * 0.8, i % 2 ? 0.25 : -0.25); });
        }
        // Une réponse, haut perchée, une mesure sur deux.
        Saws whistle;
        whistle.voices = 1; whistle.pulse = 0.4; whistle.amp = {0.01, 0.25, 0.6, 0.08}; whistle.cutoff = 2400; whistle.vibrato = 0.18; whistle.glide = 0.05;
        auto high = s.track("melody");
        s.melody(affiches, trame, ". . . . . . . . . . . . . . . . . . F6 - Eb6 . Db6 . . Bb5 - . . Ab5 Bb5 .", 0.25, 0.9, solo(high, whistle, 0.2), "lead");
        echo(high.audio, s.seconds(0.75), 0.4, 0.35, 3600, true);
        high.mix(-25.0, 0.3);
        t.mix(-20.0, 0.22);
    }
    {   // Les points : une pluie de notes de verre, de plus en plus serrée
        auto t = s.track("melody");
        const Partials glass = Partials::bell(1.1);
        Random random(29);
        for (int b = trame; b < lavis; ++b) {
            const auto notes = parseChord(chords[(b - trame) % 4]);
            const double part = static_cast<double>(b - trame) / (lavis - trame);
            for (int i = 0; i < 16; ++i) {
                if (random.unit() > 0.35 + 0.5 * part && i % 4) continue;
                const double beat = b * 4 + i * 0.25 + (i % 2 ? s.swing * 0.25 : 0.0), v = 0.35 + 0.5 * random.unit();
                glass.play(t.audio, s.seconds(beat), 0.2, notes[1 + random.next() % (notes.size() - 1)] + 12 * (1 + static_cast<int>(random.next() % 2)), v, random.bipolar() * 0.8);
                s.note("dot", beat, v);
            }
        }
        echo(t.audio, s.seconds(0.75), 0.5, 0.4, 5200, true);
        t.mix(-22.0, 0.5);
    }
    {   // Nappe : des voix sans paroles
        auto t = s.track("pads");
        Saws breath;
        breath.voices = 6; breath.detune = 0.14; breath.spread = 1.0; breath.amp = {0.9, 0.8, 0.9, 1.6}; breath.cutoff = 2600; breath.noise = 0.03;
        for (int b = taches; b < end; ++b)
            if ((b - taches) % 1 == 0) for (double n : parseChord(chords[(b - taches) % 4])) if (n > 50) breath.play(t.audio, s.seconds(b * 4), s.seconds(4), n, 0.5, (n - 62) * 0.05);
        vowel(t.audio, [](double b) { return 2.4 + 1.4 * std::sin(2 * kPi * b / 32.0); }, 0.7, s.beatsPerSecond());
        gain(t.audio, points({{0, 0.2}, {taches * 4, 0.35}, {affiches * 4 - 1, 0.6}, {affiches * 4, 0.3}, {trame * 4 - 1, 0.4}, {trame * 4 + 4, 1.2}, {lavis * 4, 0.9}, {end * 4, 0.3}}), s.beatsPerSecond());
        equalize(t.audio, highPass(180));
        duck(t.audio, kicks, 0.35, 0.25);
        t.mix(-25.0, 0.5);
    }
    {   // Le disque, les gouttes et les chocs
        auto t = s.track("pads");
        oldRecord(t.audio, 0.0, s.seconds(end * 4) + s.tail - 0.5, 1.0, 1992);
        gain(t.audio, points({{0, 1.0}, {taches * 4, 0.7}, {affiches * 4, 0.35}, {trame * 4, 0.6}, {lavis * 4, 0.9}, {end * 4, 1.1}}), s.beatsPerSecond());
        equalize(t.audio, highPass(320));
        t.mix(-34.0);
        auto fx = s.track("pads");
        for (const auto& [beat, hz] : {std::pair{0.0, 640.0}, {4.0, 520.0}, {(end - 4) * 4.0, 560.0}, {(end - 2) * 4.0, 430.0}}) Drum{hz, 0.45, 0.022, 0.12, 0.02, 0.1}.hit(fx.audio, s.seconds(beat), 1.0, 0.1);
        const Impact boom{50, 2.6, 0.35};
        for (int b : {taches, affiches, trame, lavis}) boom.hit(fx.audio, s.seconds(b * 4), 0.9);
        const Sweep up{250, 6000, 0.4, 2.0, 0.0}, down{5200, 240, 0.4, 1.6, 0.0};
        for (int b : {affiches, trame}) up.play(fx.audio, s.seconds((b - 2) * 4), s.seconds(8), 0.8);
        for (int b : {affiches, trame, lavis}) down.play(fx.audio, s.seconds(b * 4), s.seconds(8), 0.6);
        fx.mix(-27.0, 0.45);
    }
    return s;
}

} // namespace music
