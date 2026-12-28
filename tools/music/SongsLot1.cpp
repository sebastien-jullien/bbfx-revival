#include "Songs.h"

namespace music {

using Kind = StateFilter::Kind;

void roll(Song& song, Song::Track& track, int from, int to, const std::string& name, const Snare& snare) {
    const double beats = (to - from) * 4;
    for (double beat = 0; beat < beats - 1e-6;) {
        const double part = beat / beats;
        const double step = part < 0.5 ? 1.0 : part < 0.75 ? 0.5 : 0.25;
        const double velocity = 0.35 + 0.65 * part * part;
        snare.hit(track.audio, song.seconds(from * 4 + beat), velocity);
        song.note(name, from * 4 + beat, velocity);
        beat += step;
    }
}

Song::PlayChord arpeggio(Song& song, Song::Play play, double step, double gate, int octaves, const std::vector<int>& order) {
    return [&song, play, step, gate, octaves, order](double at, double held, const std::vector<double>& notes, int) {
        std::vector<double> up;
        for (int o = 0; o < octaves; ++o) for (double n : notes) up.push_back(n + 12 * o);
        const double length = song.seconds(step);
        double previous = -1;
        for (int i = 0; i * length < held - 1e-6; ++i) {
            const int size = static_cast<int>(up.size()), turn = std::max(1, 2 * size - 2);
            const int k = order.empty() ? (i % turn < size ? i % turn : turn - i % turn) : order[static_cast<std::size_t>(i) % order.size()] % size;
            const double note = up[static_cast<std::size_t>(k)];
            play(at + i * length, length * gate, note, i % 4 == 0 ? 1.0 : 0.72, previous);
            previous = note;
        }
    };
}

/// Le défilé des angles, dans la bande-annonce : (temps, durée) de chaque vue, de quatre temps à un huitième. `annonce.lua` compte
/// les mêmes.
static std::vector<std::pair<double, double>> parade_cuts() {
    std::vector<std::pair<double, double>> cuts;
    double beat = 0;
    for (const auto& [held, times] : {std::pair{4.0, 2}, {2.0, 4}, {1.0, 8}, {0.5, 12}, {0.25, 16}, {0.125, 32}}) for (int i = 0; i < times; ++i, beat += held) cuts.emplace_back(beat, held);
    return cuts;
}

// ── 1. Ignition — techno, fa mineur ──────────────────────────────────────────
/// `drop` : mesures du premier drop, par huit ; `calm` : celles de la descente. Au-delà de seize mesures, c'est la version longue :
/// un drop y reprend son souffle et gagne une voix, et le final s'ouvre sur l'arrêt, le défilé et le mur de la bande-annonce.
static Song ignition(const char* id, const char* title, int drop, int calm) {
    Song s(id, title, 128, "F minor");
    const int brume = s.section("Brume", "intro", 8), eveil = s.section("Éveil", "build", 8), forge = s.section("Forge", "drop", drop);
    const bool isLong = drop > 16;
    const int survol = s.section("Survol", "break", calm), braise = s.section("Braise", "build", 8), final = s.section("Ignition", "drop", isLong ? 40 : drop);
    // La version longue : tout s'arrête, les angles défilent de plus en plus vite, le mur se découvre, puis tout repart sur le nom.
    const int still = isLong ? s.section("Arrêt", "break", 2) : s.bars(), parade = isLong ? s.section("Défilé", "build", 10) : still;
    const int wall = isLong ? s.section("Mur", "drop", 14) : still, again = isLong ? s.section("Le nom", "drop", 6) : still;
    const int end = s.bars();
    const auto breath = [&](int bar) { return isLong && (bar == forge + 15 || bar == final + 15 || bar == final + 27 || bar == final + 35); };      // une mesure presque sans batterie
    const std::vector<std::pair<int, int>> drops = isLong ? std::vector<std::pair<int, int>>{{final, still}, {again, end}} : std::vector<std::pair<int, int>>{{final, end}};
    if (isLong) {
        s.hush(still * 4, parade * 4, {"drums", "bass", "melody"});
        s.hush(wall * 4 - 2, wall * 4, {"drums", "bass", "melody"});              // le souffle retenu : la première vue est revenue
    }
    const double blast = again * 4 - 6;                                           // le mur éclate six temps avant le nom
    s.room("drums", 0.9, 0.6, 6500, 0.004);
    s.room("melody", 2.6, 1.1, 5600, 0.02);
    s.room("pads", 5.5, 1.5, 4200, 0.03);
    const std::string prog = "F2 | Db2 | Ab2 | Eb2";

    // Batterie
    {
        auto t = s.track("drums");
        const Kick full{205, 46, 0.030, 0.31, 0.42, 2.2}, soft{130, 46, 0.034, 0.30, 0.05, 1.3};
        const auto hit = [&](const Kick& k) { return [&t, &k](double at, double v) { k.hit(t.audio, at, v); }; };
        s.rhythm(brume + 4, eveil, "x...x...x...x...", "kick", hit(soft));
        s.rhythm(eveil, forge - 1, "x...x...x...x...", "kick", hit(full));
        s.rhythm(forge - 1, forge, "x...............", "kick", hit(full));
        for (int b = forge; b < survol; b += 8) {
            s.rhythm(b, b + 7, "x...x...x...x...", "kick", hit(full));
            s.rhythm(b + 7, b + 8, breath(b + 7) ? "x..............." : "x...x...x..x..x.", "kick", hit(full));
        }
        s.rhythm(braise + 4, final - 1, "x...x...x...x...", "kick", hit(full));
        for (const auto& [from, to] : drops) for (int b = from; b < to; ++b)
            s.rhythm(b, b + 1, breath(b) ? "x..............." : (b - from) % 8 == 7 ? "x...x...x...x.x." : "x...x...x...x...", "kick", hit(full));
        if (isLong) {       // le mur : à demi-allure, puis de nouveau à chaque temps
            s.rhythm(wall, wall + 7, "x.........x.....", "kick", hit(full));
            s.rhythm(wall + 7, wall + 8, "x.........x.x.x.", "kick", hit(full));
            s.rhythm(wall + 8, wall + 11, "x...x...x...x...", "kick", hit(full));
        }
        t.mix(-16.5);
    }
    const auto kicks = s.times("kick");
    {   // Traîne grave de la grosse caisse
        auto t = s.track("drums");
        const Kick thud{140, 46, 0.03, 0.2, 0.3, 1.6};
        for (double at : kicks) if (at >= s.seconds(eveil * 4)) thud.hit(t.audio, at, 1.0);
        reverb(t.audio, 1.5, 0.9, 1400, 0.02, 1.0, 30);
        sweepFilter(t.audio, Kind::Low, constant(130), constant(0.2), 4, s.beatsPerSecond());
        drive(t.audio, 3.0, 0.7, 0.0);
        duck(t.audio, kicks, 0.95, 0.24);
        width(t.audio, 0.0, 0);
        t.mix(-23.5);
    }
    {
        auto t = s.track("drums");
        const Clap clap{0.15, 1450, 0.011};
        const Snare body{205, 0.09, 0.12, 2200, 0.5, 0.7};
        const auto hit = [&](double at, double v) { clap.hit(t.audio, at, v); body.hit(t.audio, at, v * 0.6); };
        s.rhythm(eveil + 4, forge - 2, "....x.......x...", "snare", hit);
        s.rhythm(forge, survol - 1, "....x.......x...", "snare", hit);
        s.rhythm(survol - 1, survol, "....x.......x-ox", "snare", hit);
        for (const auto& [from, to] : drops) s.rhythm(from, to - 1, "....x.......x...", "snare", hit);
        for (const auto& [from, to] : drops) s.rhythm(to - 1, to, "....x...........", "snare", hit);
        if (isLong) {
            s.rhythm(wall, wall + 8, "........x.......", "snare", hit);
            s.rhythm(wall + 8, wall + 11, "....x.......x...", "snare", hit);
        }
        t.mix(-22.0, 0.22);
    }
    {
        auto t = s.track("drums");
        const Snare tight{225, 0.07, 0.09, 2600, 0.5, 0.9};
        roll(s, t, forge - 2, forge, "roll", tight);
        roll(s, t, final - 4, final, "roll", tight);
        if (isLong) for (int b : {forge + 15, final + 15, final + 27, final + 35}) roll(s, t, b, b + 1, "roll", tight);
        sweepFilter(t.audio, Kind::High, points({{(forge - 2) * 4, 200}, {forge * 4 - 0.1, 900}, {(final - 4) * 4, 200}, {final * 4 - 0.1, 1100}}, true), constant(0.1), 2, s.beatsPerSecond());
        t.mix(-24.0, 0.3);
    }
    if (isLong) {           // Le défilé, puis la vague : un coup à chaque changement de vue, lourds d'abord, puis de plus en plus serrés
        auto t = s.track("drums");
        const Kick heavy{150, 41, 0.040, 0.42, 0.35, 2.2};
        const Drum low{98, 1.5, 0.03, 0.16, 0.12, 0.3};
        const Snare tight{225, 0.07, 0.09, 2600, 0.5, 0.9};
        for (const auto& [beat, held] : parade_cuts()) {
            const double at = s.seconds(parade * 4 + beat), v = 0.35 + 0.65 * beat / 38;
            if (held >= 0.5) heavy.hit(t.audio, at, 1.0 - 0.3 * beat / 30);
            if (held < 1) low.hit(t.audio, at, v, beat * 2 - std::floor(beat * 2) < 0.25 ? -0.3 : 0.3);
            tight.hit(t.audio, at, v * 0.7);
            s.note("cut", parade * 4 + beat, v);
        }
        // La vague, jusqu'à l'explosion : un roulement qui se resserre et qui monte.
        for (double beat = (wall + 11) * 4; beat < blast - 1e-6; beat += beat < blast - 4 ? 0.5 : beat < blast - 1.5 ? 0.25 : 0.125) {
            const double v = 0.3 + 0.8 * (beat - (wall + 11) * 4) / 6;
            low.hit(t.audio, s.seconds(beat), v);
            tight.hit(t.audio, s.seconds(beat), v);
            s.note("roll", beat, v);
        }
        t.mix(-18.5, 0.25);
    }
    if (isLong) {           // L'explosion : trois coups en un, le plus fort de tout le morceau
        auto t = s.track("drums");
        const Kick heavy{190, 34, 0.060, 1.1, 0.6, 2.8};
        const Metal crash{2.2, 3600, 0.6, 0.9};
        const Clap clap{0.4, 1100, 0.014};
        for (double beat : {blast, blast + 0.5}) heavy.hit(t.audio, s.seconds(beat), beat > blast ? 0.6 : 1.0);
        // Le bouquet : une gerbe sur chaque temps, jusqu'au nom. `annonce.lua` les tire aux mêmes temps.
        const Metal shower{0.9, 5200, 0.6, 0.9};
        for (const auto& [beat, v, pan] : {std::tuple{2.0, 0.55, -0.5}, {3.0, 0.6, 0.5}, {4.0, 0.7, 0.2}, {4.5, 0.6, -0.4}, {5.0, 0.8, 0.0}}) {
            heavy.hit(t.audio, s.seconds(blast + beat), v * 0.8);
            clap.hit(t.audio, s.seconds(blast + beat), v * 0.7);
            shower.hit(t.audio, s.seconds(blast + beat), v, pan);
        }
        crash.hit(t.audio, s.seconds(blast), 0.9, -0.5);
        crash.hit(t.audio, s.seconds(blast), 0.9, 0.5);
        clap.hit(t.audio, s.seconds(blast), 1.0);
        s.note("crash", blast, 1.0);
        t.mix(-13.5, 0.35);
    }
    {
        auto t = s.track("drums");
        const Metal closed{0.034, 8600, 0.45, 1.05}, open{0.17, 7600, 0.45, 1.0};
        Random random(7);
        const auto tick = [&](double at, double v) { closed.hit(t.audio, at, v * (0.8 + 0.3 * random.unit()), random.bipolar() * 0.3); };
        s.rhythm(eveil, forge - 1, "..o...o...o...o.", "hat", tick);
        s.rhythm(forge, survol, "-.o--.o--.o--.oo", "hat", tick);
        for (const auto& [from, to] : drops) s.rhythm(from, to, "o-o-o-o-o-o-o-oo", "hat", tick);
        if (isLong) s.rhythm(wall + 4, wall + 11, "..o...o...o...o.", "hat", tick);
        const auto splash = [&](double at, double v) { open.hit(t.audio, at, v, 0.1); };
        s.rhythm(forge + 4, survol, "..x...x...x...x.", "open_hat", splash);
        for (const auto& [from, to] : drops) s.rhythm(from, to, "..x...x...x...x.", "open_hat", splash);
        equalize(t.audio, [] { Biquad b; b.highPass(6200); return b; }());
        t.mix(-27.0, 0.06);
    }
    {
        auto t = s.track("drums");
        const Metal ride{0.34, 5200, 0.2, 1.7}, crash{1.3, 4200, 0.55, 0.9};
        s.rhythm(forge + 8, survol, "x...x...x...x...", "", [&](double at, double v) { ride.hit(t.audio, at, v * 0.55, 0.35); });
        for (const auto& [from, to] : drops) s.rhythm(from == final ? from + 8 : from, to, "x.o.x.o.x.o.x.o.", "", [&](double at, double v) { ride.hit(t.audio, at, v * 0.6, 0.35); });
        const auto open = [&](int b) { crash.hit(t.audio, s.seconds(b * 4), 1.0, -0.2); s.note("crash", b * 4, 1.0); };
        open(eveil);
        for (int b = forge; b < survol; b += 8) open(b);
        for (int b = final; b < still; b += 8) open(b);
        if (isLong) for (int b : {final + 20, wall, wall + 4, wall + 8, again}) open(b);
        t.mix(-29.5, 0.2);
    }
    {
        auto t = s.track("drums");
        const Drum low{98, 1.5, 0.03, 0.16, 0.12, 0.3}, high{174.6, 1.35, 0.02, 0.10, 0.15, 0.35};
        s.rhythm(eveil, survol, "...x..x....x..x.", "perc", [&](double at, double v) { high.hit(t.audio, at, v * 0.8, 0.4); });
        s.rhythm(forge, survol, "......o..o......", "perc", [&](double at, double v) { low.hit(t.audio, at, v, -0.4); });
        for (const auto& [from, to] : drops) s.rhythm(from, to, "...x..x...ox..x.", "perc", [&](double at, double v) { high.hit(t.audio, at, v * 0.8, 0.4); });
        echo(t.audio, s.seconds(0.75), 0.35, 0.22, 3500, true);
        t.mix(-29.0, 0.25);
    }

    // Basse
    {
        auto t = s.track("bass");
        Saws bass;
        bass.voices = 2; bass.detune = 0.07; bass.spread = 0.1; bass.pulse = 0.35; bass.sub = 0.0;
        bass.amp = {0.003, 0.09, 0.45, 0.04}; bass.cutoff = 170; bass.opening = 2.6; bass.filter = {0.002, 0.11, 0.05, 0.05};
        bass.resonance = 0.35; bass.drive = 0.8;
        const std::string rolling = ". F1 F1, F1' . F1 F1, F1 . F1 F1, F1' . F1 Ab1 F1";
        s.melody(eveil, forge - 1, ". F1 F1, F1 . F1 F1, F1", 0.25, 0.75, solo(t, bass), "bass");
        s.melody(forge, forge + 8, rolling, 0.25, 0.8, solo(t, bass), "bass");
        s.melody(forge + 8, survol, rolling + " . F1 F1, F1' . F1 F1, C2 . Eb2 F1, F1' . Ab1 Bb1 C2", 0.25, 0.8, solo(t, bass), "bass");
        const char* roots[] = {"F1", "Db2", "Ab1", "Eb1"};
        for (const auto& [from, to] : drops) for (int b = from; b < to; ++b) {
            const std::string r = roots[(b - from) / 2 % 4];
            s.melody(b, b + 1, ". " + r + " " + r + ", " + r + "' . " + r + " " + r + ", " + r + " . " + r + " " + r + ", " + r + "' . " + r + " " + r + " " + r + "'", 0.25, 0.8, solo(t, bass), "bass");
        }
        sweepFilter(t.audio, Kind::Low, points({{eveil * 4, 220}, {forge * 4 - 4, 900}, {forge * 4, 1500}, {survol * 4, 2600}, {final * 4, 2000}, {end * 4, 3200}}, true), constant(0.15), 2, s.beatsPerSecond());
        duck(t.audio, kicks, 0.9, 0.17);
        width(t.audio, 0.6, 160);
        t.mix(-18.5);
    }
    {
        auto t = s.track("bass");
        Saws sub;
        sub.voices = 1; sub.pulse = 0; sub.cutoff = 95; sub.sub = 0; sub.resonance = 0.0; sub.amp = {0.01, 0.1, 1.0, 0.05};
        s.melody(forge, survol, "F1 - - - - - - - - - - - - - - -", 0.25, 0.98, solo(t, sub));
        for (const auto& [from, to] : drops) s.chords(from, to, "F1 | Db1 | Ab1 | Eb1", 2, together(t, sub, 1.0));
        if (isLong) s.chords(wall, wall + 11, "F1 | Db1 | Ab1 | Eb1", 2, together(t, sub, 1.0));
        duck(t.audio, kicks, 1.0, 0.26);
        width(t.audio, 0.0, 0);
        t.mix(-24.0);
    }

    // Mélodie
    {   // Ligne acide
        auto t = s.track("melody");
        Saws acid;
        acid.voices = 1; acid.pulse = 0.2; acid.amp = {0.002, 0.14, 0.35, 0.05}; acid.cutoff = 6500; acid.resonance = 0.1; acid.glide = 0.05;
        const std::string line = "F3 . F3, Ab3 . F3 C4' . F3, . Eb3 F3 . Ab3' . C4 F3 . F3, Bb3 . Ab3 F3' . C3, . Eb3 F3 . Eb4' . C4";
        s.melody(eveil + 4, forge - 1, line, 0.25, 0.7, solo(t, acid), "arp");
        s.melody(forge, survol, line, 0.25, 0.7, solo(t, acid), "arp");
        if (isLong) {       // elle revient avec les effets, puis s'ouvre pendant le défilé
            s.melody(final + 20, final + 28, line, 0.25, 0.7, solo(t, acid), "arp");
            s.melody(parade + 4, wall, line, 0.25, 0.7, solo(t, acid), "arp");
        }
        const auto cut = isLong ? points({{(eveil + 4) * 4, 260}, {forge * 4 - 4, 1500}, {forge * 4, 480}, {(forge + 8) * 4, 1900}, {(forge + 12) * 4, 1100}, {survol * 4, 4800},
                                          {(final + 20) * 4, 900}, {(final + 28) * 4, 4200}, {(parade + 4) * 4, 260}, {wall * 4 - 2, 5200}}, true) : points({{(eveil + 4) * 4, 260}, {forge * 4 - 4, 1500}, {forge * 4, 480}, {(forge + 8) * 4, 1900}, {(forge + 12) * 4, 1100}, {survol * 4, 4800}}, true);
        sweepFilter(t.audio, Kind::Low, [cut](double b) { return cut(b) * (1.0 + 0.5 * std::sin(2 * kPi * b / 1.5)); }, constant(0.82), 4, s.beatsPerSecond());
        drive(t.audio, 2.6, 0.8, 0.05);
        echo(t.audio, s.seconds(0.75), 0.42, 0.28, 3200, true);
        duck(t.audio, kicks, 0.35, 0.18);
        t.mix(-22.5, 0.12);
    }
    {   // Accord bref et ses échos
        auto t = s.track("melody");
        Saws stab;
        stab.voices = 4; stab.detune = 0.14; stab.pulse = 0.3; stab.amp = {0.003, 0.16, 0.0, 0.08}; stab.cutoff = 420; stab.opening = 2.4; stab.filter = {0.002, 0.13, 0.0, 0.08}; stab.resonance = 0.3;
        const auto hit = [&](double at, double v) { for (const char* n : {"F3", "Ab3", "C4", "G4"}) stab.play(t.audio, at, 0.16, parseNote(n), v, 0.0); };
        s.rhythm(brume + 4, eveil, "...x............", "stab", hit);
        s.rhythm(eveil, forge - 1, "...x......x.....", "stab", hit);
        s.rhythm(forge, survol, "...x......x..... ......x..x......", "stab", hit);
        echo(t.audio, s.seconds(0.75), 0.62, 0.55, 2400, true);
        sweepFilter(t.audio, Kind::Low, points({{brume * 4, 700}, {forge * 4, 2600}, {survol * 4, 5200}}, true), constant(0.1), 2, s.beatsPerSecond());
        duck(t.audio, kicks, 0.5, 0.22);
        t.mix(-24.5, 0.35);
    }
    const std::string theme =
        "C5 - - Ab4 - - G4 F4 - - C5 - Eb5 - C5 - Db5 - - C5 - - Ab4 - - - F4 - Ab4 - C5 - "
        "Eb5 - - C5 - - Bb4 Ab4 - - Eb5 - F5 - Eb5 - Bb4 - - G4 - - Bb4 - - - C5 - Db5 - C5 Bb4";
    {   // Thème du final, annoncé dans la plongée
        auto t = s.track("melody");
        Saws lead;
        lead.voices = 9; lead.detune = 0.24; lead.spread = 0.9; lead.amp = {0.006, 0.3, 0.8, 0.22}; lead.cutoff = 5200; lead.opening = 0.8; lead.filter = {0.004, 0.25, 0.2, 0.2}; lead.vibrato = 0.10; lead.glide = 0.06;
        // La version longue laisse la place à la ligne acide pendant les effets ; le mur reprend le thème, lié, avant le nom.
        const std::vector<std::pair<int, int>> sung = isLong ? std::vector<std::pair<int, int>>{{final, final + 20}, {final + 28, still - 4}, {wall, wall + 11}, {again, end}} : drops;
        for (const auto& [from, to] : sung) s.melody(from, to, theme, 0.5, 0.96, solo(t, lead), "lead");
        Saws octave = lead;
        octave.voices = 5; octave.cutoff = 3200;
        for (const auto& [from, to] : sung) s.melody(from == final ? from + 8 : from, to, theme, 0.5, 0.96, [&](double at, double held, double midi, double v, double before) { octave.play(t.audio, at, held, midi - 12, v * 0.7, 0.0, before > 0 ? before - 12 : -1); });
        equalize(t.audio, [] { Biquad b; b.highPass(260); return b; }());
        echo(t.audio, s.seconds(0.75), 0.36, 0.24, 5200, true);
        duck(t.audio, kicks, 0.42, 0.22);
        t.mix(-18.5, 0.24);
    }
    {
        auto t = s.track("melody");
        Fm bell;
        bell.ratio = 2.0; bell.index = 1.6; bell.indexDecay = 0.16; bell.amp = {0.002, 0.5, 0.0, 0.5}; bell.spread = 0.05;
        const std::string rising = "F4 Ab4 C5 G5 | Db4 F4 Ab4 Eb5 | Ab4 C5 Eb5 Bb5 | Eb4 G4 Bb4 F5";
        if (isLong) s.melody(forge + 16, survol, theme, 0.5, 0.5, solo(t, bell), "lead");
        s.melody(survol, braise + 4, theme, 0.5, 0.5, solo(t, bell), "lead");
        s.chords(braise, final - 1, rising, 2, arpeggio(s, solo(t, bell), 0.25, 0.6, 1));
        if (isLong) for (const auto& [from, to] : {std::pair{final + 16, still}, {wall, wall + 11}, {again, end}}) s.chords(from, to, rising, 2, arpeggio(s, solo(t, bell), 0.25, 0.6, 1));
        echo(t.audio, s.seconds(0.75), 0.5, 0.4, 5000, true);
        t.mix(-23.0, 0.5);
    }

    // Nappes et souffles
    {
        auto t = s.track("pads");
        Saws pad;
        pad.voices = 7; pad.detune = 0.2; pad.amp = {0.9, 1.0, 0.9, 1.4}; pad.cutoff = 5200; pad.vibrato = 0.0;
        const std::string wide = "F3 Ab3 C4 G4 | Db3 F3 Ab3 Eb4 | Ab3 C4 Eb4 Bb4 | Eb3 G3 Bb3 F4";
        s.chords(survol, final - 1, wide, 2, together(t, pad, 0.7));
        for (const auto& [from, to] : drops) s.chords(from, to, wide, 2, together(t, pad, 0.7));
        if (isLong) for (const auto& [from, to] : {std::pair{still, wall}, {wall, again}}) s.chords(from, to, wide, 2, together(t, pad, 0.7));
        sweepFilter(t.audio, Kind::Low, isLong ? points({{survol * 4, 380}, {braise * 4, 1500}, {final * 4 - 4, 6500}, {final * 4, 2600}, {still * 4, 4200}, {parade * 4, 320}, {wall * 4 - 2, 5200}, {wall * 4, 4200}, {end * 4, 4200}}, true)
                                               : points({{survol * 4, 380}, {braise * 4, 1500}, {final * 4 - 4, 6500}, {final * 4, 2600}, {end * 4, 4200}}, true), constant(0.25), 4, s.beatsPerSecond());
        equalize(t.audio, [] { Biquad b; b.highPass(150); return b; }());
        duck(t.audio, kicks, 0.65, 0.28);
        t.mix(-23.5, 0.3);
    }
    {
        auto t = s.track("pads");
        Saws drone;
        drone.voices = 5; drone.detune = 0.09; drone.amp = {2.5, 1.0, 1.0, 2.0}; drone.cutoff = 900; drone.noise = 0.015;
        s.chords(brume, eveil + 4, "F1 F2 C3", 12, together(t, drone, 0.8));
        s.chords(forge, survol, "F2 C3", 16, together(t, drone, 0.4));
        const auto open = points({{0, 110}, {eveil * 4, 420}, {(eveil + 4) * 4, 900}, {forge * 4, 260}, {survol * 4, 500}}, true);
        sweepFilter(t.audio, Kind::Low, [open](double b) { return open(b) * (1 + 0.35 * std::sin(2 * kPi * b / 7.0)); }, constant(0.45), 4, s.beatsPerSecond());
        duck(t.audio, kicks, 0.6, 0.3);
        t.mix(-24.0, 0.35);
    }
    {
        auto t = s.track("pads");
        Fm iron;
        iron.ratio = 1.414; iron.index = 4.5; iron.indexDecay = 0.8; iron.ratio2 = 3.73; iron.index2 = 1.2; iron.index2Decay = 0.3; iron.amp = {0.002, 2.2, 0.0, 1.0};
        s.melody(brume, eveil, ". . F2 . . . . Ab2, . . . C3, . . . . . . F2 . . . Eb3, . . . . . . Gb2 . .", 1.0, 1.0, solo(t, iron, 0.2), "metal");
        s.melody(survol, braise, ". . . . F2, . . . . . . . C3, . . .", 1.0, 1.0, solo(t, iron, -0.3), "metal");
        if (isLong) for (const auto& [beat, note, pan] : {std::tuple{0.0, "F2", 0.0}, {3.0, "C3", 0.4}, {4.5, "Gb3", -0.4}, {8.0, "F2", 0.0}, {12.0, "Ab2", 0.4}, {16.0, "C3", -0.4}})
            iron.play(t.audio, s.seconds(still * 4 + beat), 2.0, parseNote(note), 1.0, pan);
        t.mix(-28.0, 0.9);
    }
    {
        auto t = s.track("pads");
        const Impact boom{58, 2.6, 0.5};
        for (int b : {eveil, forge, survol, final}) boom.hit(t.audio, s.seconds(b * 4), 1.0);
        boom.hit(t.audio, s.seconds(end * 4), 1.0);
        if (isLong) for (double beat : {still * 4.0, parade * 4.0, wall * 4.0, blast, blast + 0.5, again * 4.0}) boom.hit(t.audio, s.seconds(beat), 1.0);
        t.mix(-26.0, 0.3);
    }
    {
        auto t = s.track("pads");
        const Sweep up{260, 9000, 0.5, 2.2, 0.35}, down{8000, 300, 0.4, 1.6, 0.0}, wind{500, 900, 0.75, 0.3, 0.0};
        up.play(t.audio, s.seconds((eveil + 4) * 4), s.seconds(16), 1.0);
        up.play(t.audio, s.seconds(braise * 4), s.seconds(32), 1.0);
        for (int b : {forge, survol, final}) down.play(t.audio, s.seconds(b * 4), s.seconds(12), 0.7);
        if (isLong) {
            down.play(t.audio, s.seconds(still * 4), s.seconds(6), 1.0);
            up.play(t.audio, s.seconds(parade * 4 + 8), s.seconds(30), 1.2);
            up.play(t.audio, s.seconds((wall + 8) * 4), s.seconds(blast - (wall + 8) * 4), 1.2);
            down.play(t.audio, s.seconds(blast), s.seconds(5), 1.2);
            up.play(t.audio, s.seconds(blast + 3), s.seconds(3), 1.0);
        }
        wind.play(t.audio, 0.0, s.seconds(32), 0.35);
        wind.play(t.audio, s.seconds(survol * 4), s.seconds(32), 0.3);
        t.mix(-27.5, 0.4);
    }
    return s;
}
Song ignition() { return ignition("ignition", "Ignition", 16, 8); }
Song revival() { return ignition("revival", "Ignition, version longue", 32, 4); }      // la bande-annonce

// ── 2. Cathédrale — lent, ré mineur ──────────────────────────────────────────
Song cathedrale() {
    Song s("cathedrale", "Cathédrale", 84, "D minor");
    const int entree = s.section("Entrée", "intro", 8), galerie = s.section("Galerie", "verse", 12), dissolution = s.section("Dissolution", "break", 12);
    const int renaissance = s.section("Renaissance", "drop", 8), sortie = s.section("Sortie", "outro", 4);
    const int end = s.bars();
    s.tail = 6.0;
    s.room("drums", 2.8, 1.2, 4200, 0.02);
    s.room("melody", 4.5, 1.5, 5200, 0.035);
    s.room("pads", 6.5, 1.7, 4600, 0.04);
    s.room("bass", 1.2, 1.0, 1500);
    const std::string minor = "D3 F3 A3 | Bb2 D3 F3 | C3 F3 A3 | C3 E3 G3 | D3 F3 A3 | D3 G3 Bb3 | D3 F3 Bb3 | C#3 E3 A3";
    const std::string major = "D3 F#3 A3 D4 | C#3 E3 A3 E4 | D3 F#3 B3 D4 | C#3 F#3 A3 C#4 | D3 G3 B3 D4 | D3 F#3 A3 F#4 | D3 G3 B3 G4 | C#3 E3 A3 E4";

    {   // Grosse caisse profonde
        auto t = s.track("drums");
        const Kick kick{120, 41, 0.05, 0.42, 0.14, 1.5};
        const auto hit = [&](double at, double v) { kick.hit(t.audio, at, v); };
        s.rhythm(entree + 4, galerie, "x...............", "kick", hit);
        s.rhythm(galerie, dissolution, "x......x..x..... x......x..x...o.", "kick", hit);
        s.rhythm(renaissance, sortie, "x..o...x..x..... x..o...x..x..oo.", "kick", hit);
        s.rhythm(sortie, sortie + 1, "x...............", "kick", hit);
        t.mix(-19.0, 0.10);
    }
    {
        auto t = s.track("drums");
        const Snare snare{165, 0.13, 0.26, 1500, 0.7, 0.9};
        const Clap clap{0.22, 1200, 0.014};
        const auto hit = [&](double at, double v) { snare.hit(t.audio, at, v); clap.hit(t.audio, at, v * 0.5); };
        s.rhythm(galerie + 2, dissolution, "....x.......x...", "snare", hit);
        s.rhythm(renaissance, sortie, "....x.......x... ....x.......x.-o", "snare", hit);
        t.mix(-23.0, 0.4);
    }
    {
        auto t = s.track("drums");
        const Metal hat{0.05, 8200, 0.6, 1.0}, shimmer{1.8, 3800, 0.6, 0.8};
        Random random(3);
        s.rhythm(galerie + 4, dissolution, "o.-.o.-.o.-.o.--", "hat", [&](double at, double v) { hat.hit(t.audio, at, v, random.bipolar() * 0.4); });
        s.rhythm(renaissance, sortie, "o--.o-o.o--.o-oo", "hat", [&](double at, double v) { hat.hit(t.audio, at, v, random.bipolar() * 0.4); });
        for (int b : {galerie, renaissance, renaissance + 4, sortie}) { shimmer.hit(t.audio, s.seconds(b * 4), 0.8, 0.2); s.note("crash", b * 4, 1.0); }
        t.mix(-30.0, 0.3);
    }
    {   // Timbales : la montée vers la renaissance
        auto t = s.track("drums");
        const Drum timpani{73.4, 1.25, 0.04, 0.7, 0.08, 0.5}, fifth{55, 1.25, 0.04, 0.8, 0.08, 0.5};
        for (int i = 0; i < 48; ++i) {
            const double beat = (renaissance - 6) * 4 + i * 0.5, v = 0.2 + 0.8 * std::pow(i / 47.0, 1.6);
            (i % 4 == 3 ? fifth : timpani).hit(t.audio, s.seconds(beat), v * (i % 2 ? 0.7 : 1.0), i % 2 ? 0.25 : -0.25);
            s.note("tom", beat, v);
        }
        for (int b = renaissance; b < sortie; b += 2) timpani.hit(t.audio, s.seconds(b * 4), 1.0);
        t.mix(-24.0, 0.35);
    }

    {
        auto t = s.track("bass");
        Saws bass;
        bass.voices = 2; bass.detune = 0.05; bass.spread = 0.1; bass.amp = {0.03, 0.4, 0.8, 0.25}; bass.cutoff = 260; bass.opening = 1.0; bass.filter = {0.02, 0.4, 0.2, 0.2}; bass.sub = 0.35;
        const auto root = [&](const std::string& list, int from, int to) {
            s.chords(from, to, list, 1, [&](double at, double held, const std::vector<double>& n, int) {
                bass.play(t.audio, at, held * 0.62, n[0], 1.0);
                bass.play(t.audio, at + held * 0.625, held * 0.33, n[0], 0.8);
            });
        };
        root("D2 | Bb1 | F2 | C2 | D2 | G1 | Bb1 | A1", galerie, dissolution);
        root("D2 | A1 | B1 | F#1 | G1 | D2 | G1 | A1", renaissance, sortie);
        s.chords(sortie, end, "D2", 4, together(t, bass, 0.9));
        duck(t.audio, s.times("kick"), 0.55, 0.25);
        width(t.audio, 0.4, 150);
        t.mix(-20.5);
    }

    {   // Orgue
        auto t = s.track("pads");
        const Partials soft = Partials::organ(0.25), full = Partials::organ(1.0);
        s.chords(entree, entree + 4, "D2 A2", 4, together(t, soft, 0.55));
        s.chords(entree + 4, galerie, "D2 A2 D3 | D2 Bb2 D3 | C2 A2 F3 | A1 A2 E3", 1, together(t, soft, 0.6));
        s.chords(galerie, dissolution, minor, 1, together(t, soft, 0.7, 0.98));
        s.chords(renaissance, sortie, major, 1, together(t, full, 1.0, 0.98));
        s.chords(renaissance, sortie, "D2 | A1 | B1 | F#1 | G1 | D2 | G1 | A1", 1, together(t, full, 1.0, 0.98));
        s.chords(sortie, end, "D2 A2 D3 F#3 A3 D4", 4, together(t, full, 0.8));
        t.mix(-21.0, 0.45);
    }
    {   // Chœur
        auto t = s.track("pads");
        Saws voices;
        voices.voices = 6; voices.detune = 0.17; voices.spread = 0.9; voices.amp = {0.5, 0.8, 0.95, 0.9}; voices.cutoff = 5200; voices.noise = 0.02;
        s.chords(entree + 4, galerie, "D4 A4 | D4 Bb4 | F4 A4 | E4 A4", 1, together(t, voices, 0.6));
        s.chords(galerie + 4, dissolution, "D4 F4 A4 | D4 G4 Bb4 | D4 F4 Bb4 | C#4 E4 A4", 1, together(t, voices, 0.6));
        s.chords(dissolution, renaissance, "G3 Bb3 D4 G4 | F3 A3 D4 F4 | Eb3 G3 Bb3 Eb4 | E3 A3 C#4 E4", 3, together(t, voices, 0.75));
        s.chords(renaissance, sortie, major, 1, [&](double at, double held, const std::vector<double>& n, int) { for (double x : n) voices.play(t.audio, at, held, x + 12, 0.8, 0.0); });
        s.chords(sortie, end, "D4 F#4 A4 D5", 4, together(t, voices, 0.7));
        vowel(t.audio, [](double b) { return 0.35 + 0.35 * std::sin(2 * kPi * b / 16.0) + 0.0; }, 0.85, s.beatsPerSecond());
        equalize(t.audio, [] { Biquad b; b.highPass(180); return b; }());
        t.mix(-22.0, 0.65);
    }
    {   // Cordes : le thème
        auto t = s.track("melody");
        Saws strings;
        strings.voices = 6; strings.detune = 0.13; strings.spread = 0.6; strings.amp = {0.12, 0.4, 0.9, 0.35}; strings.cutoff = 2600; strings.opening = 0.4; strings.vibrato = 0.13; strings.glide = 0.07;
        const std::string theme = "A4 - F4 A4 D5 - C5 Bb4 C5 - A4 F4 G4 - - E4 F4 - A4 D5 Bb4 - G4 D5 D5 - F5 D5 C#5 - - E5";
        s.melody(galerie + 4, dissolution, theme, 1.0, 0.97, solo(t, strings), "lead");
        const std::string light = "F#5 - D5 A5 E5 - C#5 E5 D5 - F#5 B5 A5 - F#5 C#5 D5 - G5 B5 A5 - F#5 D5 B4 - D5 G5 E5 - C#5 E5";
        s.melody(renaissance, sortie, light, 1.0, 0.97, solo(t, strings), "lead");
        s.melody(renaissance, sortie, light, 1.0, 0.97, [&](double at, double held, double midi, double v, double before) { strings.play(t.audio, at, held, midi - 12, v * 0.8, 0.3, before > 0 ? before - 12 : -1); });
        s.melody(sortie, end, "D5 - - - - - - - - - - - . . . .", 1.0, 1.0, solo(t, strings));
        t.mix(-20.5, 0.4);
    }
    {   // Cloches
        auto t = s.track("melody");
        const Partials deep = Partials::bell(5.5), small = Partials::bell(2.4);
        s.melody(entree, galerie, "D3 . . . . . . .", 1.0, 1.0, solo(t, deep), "bell");
        for (int b : {galerie, dissolution, renaissance, renaissance + 4, sortie, sortie + 2}) { deep.play(t.audio, s.seconds(b * 4), 4.0, parseNote("D3"), 1.0); s.note("bell", b * 4, 1.0); }
        s.melody(galerie, dissolution, ". . D6, . . A5, . . . F5, . . . . C6, .", 0.5, 1.0, solo(t, small, 0.35), "chime");
        s.chords(renaissance, sortie, "D5 F#5 A5 | C#5 E5 A5 | B4 D5 F#5 | A4 C#5 F#5 | B4 D5 G5 | A4 D5 F#5 | B4 D5 G5 | A4 C#5 E5", 1, arpeggio(s, solo(t, small, -0.2), 0.5, 1.0, 2));
        t.mix(-25.0, 0.55);
    }
    {   // Le buste se défait : une pluie de notes de plus en plus serrée
        auto t = s.track("melody");
        Fm grain;
        grain.ratio = 3.0; grain.index = 0.9; grain.indexDecay = 0.08; grain.amp = {0.002, 0.28, 0.0, 0.3}; grain.spread = 0.04;
        Random random(11);
        const std::vector<std::vector<double>> chords = {parseChord("G4 Bb4 D5 G5 A5"), parseChord("F4 A4 D5 F5 A5"), parseChord("Eb4 G4 Bb4 D5 G5"), parseChord("E4 A4 C#5 E5 G5")};
        for (int i = 0; i < 12 * 16; ++i) {
            const double part = i / 192.0;
            if (random.unit() > 0.25 + 0.75 * part) continue;
            const auto& notes = chords[static_cast<std::size_t>(i / 48)];
            const double midi = notes[random.next() % notes.size()] + (random.unit() < part * 0.6 ? 12 : 0);
            grain.play(t.audio, s.seconds(dissolution * 4 + i * 0.25), 0.2, midi, 0.45 + 0.55 * random.unit(), random.bipolar() * 0.8);
            s.note("grain", dissolution * 4 + i * 0.25, 0.5);
        }
        echo(t.audio, s.seconds(0.75), 0.55, 0.45, 4800, true);
        t.mix(-24.0, 0.7);
    }
    {
        auto t = s.track("pads");
        const Impact boom{52, 3.2, 0.35};
        for (int b : {galerie, dissolution, renaissance}) boom.hit(t.audio, s.seconds(b * 4), 1.0);
        const Sweep up{200, 7000, 0.35, 2.4, 0.0};
        up.play(t.audio, s.seconds((renaissance - 4) * 4), s.seconds(16), 0.6);
        t.mix(-27.0, 0.5);
    }
    return s;
}

// ── 3. Nuée — drum and bass, mi mineur ───────────────────────────────────────
Song nuee() {
    Song s("nuee", "Nuée", 172, "E minor");
    const int naissance = s.section("Naissance", "intro", 16), nage = s.section("Nage", "drop", 24), formes = s.section("Formes", "verse", 24);
    const int tempete = s.section("Tempête", "drop", 16), dispersion = s.section("Dispersion", "outro", 8);
    const int end = s.bars();
    s.swing = 0.10;
    s.tail = 4.5;
    s.room("drums", 0.7, 0.5, 6800, 0.003);
    s.room("melody", 2.8, 1.2, 6000, 0.02);
    s.room("pads", 5.0, 1.5, 4800, 0.03);
    const std::string wide = "E3 G3 B3 F#4 | C3 G3 B3 E4 | G3 B3 D4 A4 | D3 A3 D4 F#4";

    {
        auto t = s.track("drums");
        const Kick kick{210, 52, 0.022, 0.17, 0.5, 2.0};
        const auto hit = [&](double at, double v) { kick.hit(t.audio, at, v); };
        s.rhythm(naissance + 8, nage - 1, "x...............", "kick", hit);
        for (int b = nage; b < tempete; b += 8) {
            s.rhythm(b, b + 7, "x.........x..... x.........x..o..", "kick", hit);
            s.rhythm(b + 7, b + 8, b + 8 == tempete ? "x..............." : "x..x......x.x...", "kick", hit);
        }
        s.rhythm(tempete, dispersion, "x.x.......xx.... x..x......x...x.", "kick", hit);
        t.mix(-18.0, 0.02);
    }
    const auto kicks = s.times("kick");
    {
        auto t = s.track("drums");
        const Snare snare{198, 0.10, 0.17, 1900, 0.75, 1.0}, ghost{230, 0.05, 0.07, 2600, 0.4, 0.8};
        const auto hit = [&](double at, double v) { (v < 0.5 ? ghost : snare).hit(t.audio, at, v); };
        for (int b = nage; b < tempete; b += 8) {
            s.rhythm(b, b + 7, "....x..-.-..x... ....x..-.-..x..-", "snare", hit);
            s.rhythm(b + 7, b + 8, b + 8 == tempete ? "................" : "....x..-.o..x.ox", "snare", hit);
        }
        s.rhythm(tempete, dispersion, "....x..-.-.-x..o ....x.-o.-..x.oo", "snare", hit);
        roll(s, t, nage - 4, nage, "roll", ghost);
        roll(s, t, tempete - 1, tempete, "roll", ghost);
        t.mix(-19.0, 0.10);
    }
    {
        auto t = s.track("drums");
        const Metal closed{0.028, 8800, 0.5, 1.15}, ride{0.22, 6000, 0.3, 1.5}, crash{1.1, 4300, 0.55, 0.95};
        Random random(5);
        const auto tick = [&](double at, double v) { closed.hit(t.audio, at, v * (0.75 + 0.35 * random.unit()), random.bipolar() * 0.35); };
        s.rhythm(naissance + 8, nage, "..-...-...-...-.", "hat", tick);
        s.rhythm(nage, formes, "o.o-o.o-o.o-o.oo", "hat", tick);
        s.rhythm(formes, tempete, "o-o-o-o-o-o-o-oo", "hat", tick);
        s.rhythm(tempete, dispersion, "o-oo-ooo-oo-oooo", "hat", tick);
        s.rhythm(formes, dispersion, "x...x...x...x...", "", [&](double at, double v) { ride.hit(t.audio, at, v * 0.4, 0.3); });
        for (int b : {nage, nage + 8, nage + 16, formes, formes + 8, formes + 16, tempete, tempete + 8, dispersion}) { crash.hit(t.audio, s.seconds(b * 4), 0.9, b % 16 ? 0.3 : -0.3); s.note("crash", b * 4, 1.0); }
        t.mix(-26.5, 0.08);
    }
    {
        auto t = s.track("drums");
        const Drum bongo{330, 1.2, 0.015, 0.07, 0.2, 0.4}, deep{210, 1.3, 0.02, 0.09, 0.15, 0.4};
        s.rhythm(nage + 8, tempete, "..x..x....x..x.. .x....x..x.....x", "perc", [&](double at, double v) { bongo.hit(t.audio, at, v * 0.8, 0.5); });
        s.rhythm(nage + 8, tempete, "......x........x", "perc", [&](double at, double v) { deep.hit(t.audio, at, v, -0.5); });
        t.mix(-31.0, 0.25);
    }

    {   // Infrabasse
        auto t = s.track("bass");
        Saws sub;
        sub.voices = 1; sub.cutoff = 130; sub.amp = {0.008, 0.2, 0.95, 0.06}; sub.resonance = 0.0; sub.glide = 0.05;
        const std::string line = "E1 - - - - - - - - - . . E1 - G1 - E1 - - - - - - - - - . . D2 - B1 - C2 - - - - - - - - - . . C2 - E2 - C2 - - - - - - - - - . . B1 - G1 - "
                                 "G1 - - - - - - - - - . . G1 - B1 - G1 - - - - - - - - - . . D2 - B1 - D2 - - - - - - - - - . . D2 - A1 - D2 - - - - - - - F#1 - - - . . . .";
        s.melody(nage, tempete - 1, line, 0.25, 0.95, solo(t, sub), "bass");
        duck(t.audio, kicks, 0.8, 0.12);
        width(t.audio, 0.0, 0);
        t.mix(-21.5);
    }
    {   // Basse mouvante
        auto t = s.track("bass");
        Saws reese;
        reese.voices = 3; reese.detune = 0.32; reese.spread = 0.5; reese.pulse = 0.2; reese.amp = {0.01, 0.2, 0.9, 0.06}; reese.cutoff = 4200; reese.glide = 0.04;
        const std::string calm = "E2 - - - - - - - - - . . E2 - G2 - E2 - - - - - - - - - . . D3 - B2 - C3 - - - - - - - - - . . C3 - E3 - C3 - - - - - - - - - . . B2 - G2 - "
                                 "G2 - - - - - - - - - . . G2 - B2 - G2 - - - - - - - - - . . D3 - B2 - D3 - - - - - - - - - . . D3 - A2 - D3 - - - - - - - F#2 - - - . . . .";
        s.melody(nage + 8, tempete - 1, calm, 0.25, 0.9, solo(t, reese));
        const std::string storm = "E2 - . E2 . E2 G2 - . E2 - . F2 - - . E2 - . E2 . Bb2 A2 - G2 - . E2 F2 - G2 . "
                                  "E2 - . E2 . E2 G2 - . E2 - . B2 - - . C3 - - B2 - . G2 - F2 - . F2 E2 - D2 .";
        s.melody(tempete, dispersion, storm, 0.25, 0.9, solo(t, reese), "bass");
        const auto open = points({{(nage + 8) * 4, 260}, {formes * 4, 520}, {(tempete - 1) * 4, 1100}, {tempete * 4, 900}, {dispersion * 4, 2400}}, true);
        sweepFilter(t.audio, Kind::Low, [open, tempete](double b) {
            const double wobble = b < tempete * 4 ? 0.35 * std::sin(2 * kPi * b / 8) : 0.8 * std::sin(2 * kPi * b * (std::fmod(b, 8) < 4 ? 1.0 : 2.0) * 0.75);
            return open(b) * std::pow(2.0, wobble);
        }, constant(0.42), 4, s.beatsPerSecond());
        drive(t.audio, 3.2, 0.75, 0.08);
        phaser(t.audio, 0.23, 3.5, 0.35, 0.6);
        equalize(t.audio, [] { Biquad b; b.highPass(85); return b; }());
        duck(t.audio, kicks, 0.7, 0.10);
        duck(t.audio, s.times("snare"), 0.25, 0.08);
        width(t.audio, 1.0, 170);
        t.mix(-20.5);
    }

    {   // Arpège : le banc qui frétille
        auto t = s.track("melody");
        Fm pluck;
        pluck.ratio = 2.0; pluck.index = 1.5; pluck.indexDecay = 0.09; pluck.ratio2 = 7.0; pluck.index2 = 0.4; pluck.index2Decay = 0.03; pluck.amp = {0.002, 0.22, 0.0, 0.18}; pluck.spread = 0.04;
        const std::string notes = "E4 B4 E5 F#5 | C4 G4 B4 E5 | G4 B4 D5 A5 | D4 A4 D5 F#5";
        const std::vector<int> order = {0, 2, 1, 3, 2, 1, 3, 2, 0, 3, 1, 2, 3, 1, 2, 3};
        s.chords(naissance, nage, notes, 2, arpeggio(s, solo(t, pluck), 0.5, 0.7, 1, order));
        s.chords(nage, tempete, notes, 2, arpeggio(s, solo(t, pluck), 0.25, 0.7, 1, order));
        s.chords(dispersion, end, notes, 2, arpeggio(s, solo(t, pluck), 0.5, 0.7, 1, order));
        sweepFilter(t.audio, Kind::Low, points({{0, 700}, {nage * 4 - 1, 7000}, {nage * 4, 2600}, {formes * 4, 6500}, {dispersion * 4, 6000}, {end * 4, 900}}, true), constant(0.2), 2, s.beatsPerSecond());
        echo(t.audio, s.seconds(0.75), 0.45, 0.35, 5200, true);
        duck(t.audio, s.times("snare"), 0.2, 0.1);
        t.mix(-24.0, 0.35);
    }
    {   // Thème : trois formes, trois phrases
        auto t = s.track("melody");
        Saws lead;
        lead.voices = 5; lead.detune = 0.15; lead.spread = 0.7; lead.amp = {0.015, 0.3, 0.8, 0.25}; lead.cutoff = 3000; lead.opening = 0.8; lead.filter = {0.01, 0.3, 0.2, 0.2}; lead.vibrato = 0.14; lead.glide = 0.08;
        s.melody(formes, formes + 8, "B4 - - - E5 - F#5 - G5 - - - F#5 - E5 - - - - - B4 - E5 - D5 - - - B4 - - - A4 - B4 - D5 - - - B4 - - - G4 - A4 - F#4 - - - - - - - . . . .", 0.5, 0.97, solo(t, lead), "lead");
        s.melody(formes + 8, formes + 16, "E5 - - - G5 - B5 - A5 - G5 - F#5 - E5 - G5 - - - E5 - C5 - E5 - - - D5 - B4 - D5 - - - B4 - D5 - G5 - - - F#5 - D5 - F#5 - - - A5 - F#5 - E5 - D5 - . . . .", 0.5, 0.97, solo(t, lead), "lead");
        s.melody(formes + 16, tempete - 1, "B5 - - - - - A5 - G5 - - - F#5 - G5 - E5 - - - - - G5 - B5 - - - A5 - G5 - D6 - - - - - B5 - A5 - - - G5 - A5 - F#5 - - - A5 - D6 - C6 - B5 - A5 - F#5 -", 0.5, 0.97, solo(t, lead), "lead");
        echo(t.audio, s.seconds(1.5), 0.35, 0.28, 4800, true);
        t.mix(-20.5, 0.35);
    }
    {
        auto t = s.track("melody");
        Saws alarm;
        alarm.voices = 5; alarm.detune = 0.3; alarm.pulse = 0.4; alarm.amp = {0.003, 0.12, 0.25, 0.07}; alarm.cutoff = 900; alarm.opening = 2.4; alarm.filter = {0.002, 0.12, 0.1, 0.06}; alarm.resonance = 0.35;
        const auto hit = [&](double at, double v) { for (const char* n : {"E4", "G4", "Bb4"}) alarm.play(t.audio, at, 0.09, parseNote(n), v); };
        s.rhythm(tempete, dispersion, "x..x..x...x..x.. ......x..x..x...", "stab", hit);
        echo(t.audio, s.seconds(0.75), 0.4, 0.35, 4200, true);
        t.mix(-23.0, 0.25);
    }
    {
        auto t = s.track("pads");
        Saws pad;
        pad.voices = 7; pad.detune = 0.19; pad.spread = 1.0; pad.amp = {0.8, 1.0, 0.9, 1.3}; pad.cutoff = 5000;
        s.chords(naissance, tempete, wide, 4, together(t, pad, 0.7));
        s.chords(dispersion, end, wide, 2, together(t, pad, 0.7));
        const auto open = points({{0, 260}, {nage * 4 - 4, 3800}, {nage * 4, 1200}, {formes * 4, 2400}, {tempete * 4, 5200}, {dispersion * 4, 3000}, {end * 4, 500}}, true);
        sweepFilter(t.audio, Kind::Low, [open](double b) { return open(b) * (1 + 0.25 * std::sin(2 * kPi * b / 11)); }, constant(0.2), 4, s.beatsPerSecond());
        equalize(t.audio, [] { Biquad b; b.highPass(170); return b; }());
        duck(t.audio, kicks, 0.35, 0.2);
        t.mix(-24.0, 0.4);
    }
    {
        auto t = s.track("pads");
        Saws dark;
        dark.voices = 5; dark.detune = 0.25; dark.amp = {0.3, 1.0, 1.0, 0.8}; dark.cutoff = 1500;
        s.chords(tempete, dispersion, "E3 Bb3 E4 | F3 C4 F4", 2, together(t, dark, 0.7));
        const Impact boom{60, 2.0, 0.5};
        t.mix(-26.0, 0.4);
        auto fx = s.track("pads");
        for (int b : {nage, formes, tempete, dispersion}) boom.hit(fx.audio, s.seconds(b * 4), 1.0);
        const Sweep up{300, 10000, 0.45, 2.0, 0.25}, down{9000, 400, 0.35, 1.5, 0.0}, sea{600, 1400, 0.4, 0.4, 0.0};
        up.play(fx.audio, s.seconds((nage - 8) * 4), s.seconds(32), 1.0);
        up.play(fx.audio, s.seconds((tempete - 4) * 4), s.seconds(16), 1.0);
        for (int b : {nage, tempete, dispersion}) down.play(fx.audio, s.seconds(b * 4), s.seconds(16), 0.7);
        sea.play(fx.audio, 0.0, s.seconds(32), 0.3);
        fx.mix(-26.5, 0.4);
    }
    return s;
}

} // namespace music
