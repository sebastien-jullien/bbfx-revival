#include "Songs.h"

namespace music {

using Kind = StateFilter::Kind;

namespace {

/// Ne garde le son que `seconds` après chaque coup, puis le coupe net : la réverbération des années 80.
void gateAfter(Stereo& s, const std::vector<double>& hits, double seconds) {
    std::vector<float> open(s.size(), 0.0f);
    const auto hold = static_cast<std::size_t>(seconds * kRate), fall = static_cast<std::size_t>(0.03 * kRate);
    for (double at : hits) {
        const auto start = static_cast<std::size_t>(at * kRate);
        for (std::size_t k = 0; k < hold + fall && start + k < s.size(); ++k)
            open[start + k] = std::max(open[start + k], k < hold ? 1.0f : 1.0f - static_cast<float>(k - hold) / static_cast<float>(fall));
    }
    for (std::size_t i = 0; i < s.size(); ++i) { s.l[i] *= open[i]; s.r[i] *= open[i]; }
}

/// Coupe le son au rythme d'un motif de doubles croches, entre deux battements.
void chop(Stereo& s, const std::string& pattern, double fromBeat, double toBeat, double beatsPerSecond) {
    double level = 1.0;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const double beat = static_cast<double>(i) / kRate * beatsPerSecond;
        double wanted = 1.0;
        if (beat >= fromBeat && beat < toBeat) wanted = pattern[static_cast<std::size_t>((beat - fromBeat) * 4) % pattern.size()] == 'x' ? 1.0 : 0.0;
        level += (wanted - level) * 0.012;
        s.l[i] *= static_cast<float>(level); s.r[i] *= static_cast<float>(level);
    }
}

Biquad highPass(double hz) { Biquad b; b.highPass(hz); return b; }

/// Son de fin lu à l'envers : aspire vers le temps `at`.
void reverseInto(Stereo& out, double at, double seconds, const std::function<void(Stereo&)>& make) {
    Stereo s(static_cast<std::size_t>(seconds * kRate));
    make(s);
    const auto end = static_cast<std::ptrdiff_t>(at * kRate);
    for (std::size_t k = 0; k < s.size(); ++k) {
        const auto i = end - 1 - static_cast<std::ptrdiff_t>(k);
        if (i < 0 || i >= static_cast<std::ptrdiff_t>(out.size())) continue;
        out.l[static_cast<std::size_t>(i)] += s.l[k]; out.r[static_cast<std::size_t>(i)] += s.r[k];
    }
}

} // namespace

// ── 4. Néon 2084 — synthwave, la mineur ──────────────────────────────────────
Song neon() {
    Song s("neon", "Néon 2084", 104, "A minor");
    const int lever = s.section("Lever", "intro", 8), survol = s.section("Survol", "verse", 12), rue = s.section("Rue", "drop", 12);
    const int nuit = s.section("Nuit", "drop", 12), horizon = s.section("Horizon", "outro", 8);
    const int end = s.bars();
    s.tail = 4.5;
    s.room("drums", 1.3, 0.9, 5200, 0.01);
    s.room("melody", 2.6, 1.1, 5600, 0.03);
    s.room("pads", 4.0, 1.4, 5000, 0.02);

    {
        auto t = s.track("drums");
        const Kick kick{170, 50, 0.028, 0.24, 0.45, 2.0};
        const auto hit = [&](double at, double v) { kick.hit(t.audio, at, v); };
        s.rhythm(lever + 4, survol, "x.......x.......", "kick", hit);
        s.rhythm(survol, rue - 1, "x.......x....... x.......x.x.....", "kick", hit);
        s.rhythm(rue - 1, rue, "x.......x.......", "kick", hit);
        s.rhythm(rue, nuit, "x.....x.x....... x.....x.x..x....", "kick", hit);
        s.rhythm(nuit, horizon, "x...x...x...x... x...x...x...x.x.", "kick", hit);
        s.rhythm(horizon, end - 4, "x.......x.......", "kick", hit);
        t.mix(-17.5);
    }
    const auto kicks = s.times("kick");
    {
        auto t = s.track("drums");
        const Snare snare{188, 0.12, 0.2, 1700, 0.8, 0.9};
        const Clap clap{0.14, 1300, 0.010};
        const auto hit = [&](double at, double v) { snare.hit(t.audio, at, v); clap.hit(t.audio, at, v * 0.4); };
        s.rhythm(survol, horizon, "....x.......x...", "snare", hit);
        s.rhythm(horizon, end - 4, "....x.......x...", "snare", hit);
        Stereo hall = t.audio;
        t.mix(-20.5);
        auto wet = s.track("drums");
        wet.audio = std::move(hall);
        reverb(wet.audio, 2.6, 1.2, 7000, 0.0, 1.0, 260);
        gateAfter(wet.audio, s.times("snare"), 0.21);
        wet.mix(-22.5);
    }
    {
        auto t = s.track("drums");
        const Metal closed{0.03, 8200, 0.5, 1.1}, open{0.2, 7200, 0.5, 1.0}, crash{1.5, 4000, 0.55, 0.9};
        Random random(9);
        s.rhythm(survol, rue, "o.-.o.-.o.-.o.-.", "hat", [&](double at, double v) { closed.hit(t.audio, at, v, random.bipolar() * 0.25); });
        s.rhythm(rue, horizon, "o-o-o-o-o-o-o-o-", "hat", [&](double at, double v) { closed.hit(t.audio, at, v, random.bipolar() * 0.25); });
        s.rhythm(nuit, horizon, "..x...x...x...x.", "open_hat", [&](double at, double v) { open.hit(t.audio, at, v * 0.8, 0.15); });
        for (int b : {survol, rue, nuit, nuit + 8, horizon}) { crash.hit(t.audio, s.seconds(b * 4), 1.0, -0.25); s.note("crash", b * 4, 1.0); }
        t.mix(-26.0, 0.12);
    }
    {   // Descentes de toms à la fin des phrases
        auto t = s.track("drums");
        const auto fill = [&](int bar) {
            const double pitch[] = {220, 220, 174, 174, 130, 130, 98, 98};
            for (int i = 0; i < 8; ++i) {
                Drum{pitch[i], 1.7, 0.045, 0.22, 0.06, 0.2}.hit(t.audio, s.seconds(bar * 4 + 2 + i * 0.25), 0.9, 0.6 - 0.17 * i);
                s.note("tom", bar * 4 + 2 + i * 0.25, 0.9);
            }
        };
        for (int b : {survol - 1, rue - 1, rue + 5, nuit - 1, nuit + 5, horizon - 1}) fill(b);
        reverb(t.audio, 1.6, 1.0, 6000, 0.0, 0.4, 150);
        t.mix(-21.0);
    }
    const std::vector<std::string> roots = {"A", "F", "C", "G"};
    {   // Basse à l'octave
        auto t = s.track("bass");
        Saws bass;
        bass.voices = 2; bass.detune = 0.09; bass.spread = 0.2; bass.pulse = 0.25; bass.amp = {0.003, 0.14, 0.55, 0.05}; bass.cutoff = 260; bass.opening = 2.3; bass.filter = {0.002, 0.13, 0.12, 0.05}; bass.resonance = 0.25; bass.sub = 0.25; bass.drive = 0.5;
        for (int b = lever + 4; b < end; ++b) {
            const std::string root = roots[static_cast<std::size_t>(b / 2 % 4)], low = root + (root == "A" || root == "G" || root == "F" ? "1" : "2"), high = root + (root == "C" ? "3" : "2");
            const std::string calm = low + " . " + low + " . " + low + " . " + low + " . " + low + " . " + low + " . " + low + " . " + high + " .";
            const std::string busy = low + "' " + low + ", " + high + " " + low + ", " + low + "' " + low + ", " + high + " " + low + ", " + low + "' " + low + ", " + high + " " + low + ", " + low + "' " + low + ", " + high + " " + high;
            if (b >= horizon + 4) break;
            s.melody(b, b + 1, b < rue || b >= horizon ? calm : busy, 0.25, 0.8, solo(t, bass), "bass");
        }
        duck(t.audio, kicks, 0.7, 0.2);
        width(t.audio, 0.6, 150);
        t.mix(-18.0);
    }
    {   // Séquence qui clignote
        auto t = s.track("melody");
        Saws blink;
        blink.voices = 2; blink.detune = 0.08; blink.pulse = 0.8; blink.spread = 0.5; blink.amp = {0.002, 0.12, 0.15, 0.08}; blink.cutoff = 1200; blink.opening = 1.8; blink.filter = {0.001, 0.08, 0.0, 0.05}; blink.resonance = 0.3;
        const std::string notes = "A3 C4 E4 A4 | F3 A3 C4 F4 | C4 E4 G4 C5 | G3 B3 D4 G4";
        s.chords(lever, end - 2, notes, 2, arpeggio(s, solo(t, blink), 0.25, 0.6, 2));
        sweepFilter(t.audio, Kind::Low, points({{0, 350}, {survol * 4, 1800}, {rue * 4, 4200}, {horizon * 4, 5200}, {end * 4, 400}}, true), constant(0.35), 2, s.beatsPerSecond());
        echo(t.audio, s.seconds(0.75), 0.42, 0.35, 4500, true);
        duck(t.audio, kicks, 0.3, 0.2);
        t.mix(-24.0, 0.2);
    }
    {   // Thème, glissé et vibré
        auto t = s.track("melody");
        Saws lead;
        lead.voices = 3; lead.detune = 0.10; lead.spread = 0.4; lead.pulse = 0.15; lead.amp = {0.02, 0.3, 0.85, 0.2}; lead.cutoff = 2600; lead.opening = 1.0; lead.filter = {0.02, 0.35, 0.35, 0.2}; lead.resonance = 0.2; lead.vibrato = 0.22; lead.glide = 0.10;
        const std::string verse = "E5 - - - - D5 C5 D5 E5 - - - A4 - - - C5 - - - - B4 A4 B4 C5 - - - F4 - G4 - G4 - - - - A4 B4 C5 E5 - - - D5 - C5 - B4 - - - D5 - - - G4 - - - . . . .";
        const std::string refrain = "A5 - - G5 E5 - - - G5 - E5 D5 E5 - - - F5 - - E5 C5 - - - A4 - C5 D5 E5 - F5 - G5 - - E5 C5 - - - E5 - G5 - C6 - - - B5 - - A5 G5 - - - D5 - G5 - B5 - A5 G5";
        s.melody(survol + 4, rue, verse, 0.5, 0.97, solo(t, lead), "lead");
        s.melody(rue + 4, nuit, verse, 0.5, 0.97, solo(t, lead), "lead");
        s.melody(nuit, horizon, refrain, 0.5, 0.97, solo(t, lead), "lead");
        chorus(t.audio, 0.6, 2.2, 0.5);
        echo(t.audio, s.seconds(0.75), 0.38, 0.3, 4500, true);
        t.mix(-19.0, 0.3);
    }
    {
        auto t = s.track("pads");
        Saws pad;
        pad.voices = 6; pad.detune = 0.14; pad.spread = 0.9; pad.pulse = 0.2; pad.amp = {0.25, 0.8, 0.85, 0.8}; pad.cutoff = 4200;
        const std::string wide = "A2 E3 A3 C4 E4 | F2 C3 A3 C4 F4 | C3 G3 C4 E4 G4 | G2 D3 B3 D4 G4";
        s.chords(lever, end, wide, 2, together(t, pad, 0.7));
        sweepFilter(t.audio, Kind::Low, points({{0, 300}, {survol * 4, 1600}, {rue * 4, 2600}, {nuit * 4, 5200}, {horizon * 4, 3800}, {end * 4, 350}}, true), constant(0.2), 4, s.beatsPerSecond());
        chorus(t.audio, 0.45, 3.0, 0.7);
        equalize(t.audio, highPass(140));
        duck(t.audio, kicks, 0.4, 0.25);
        t.mix(-21.5, 0.3);
    }
    {
        auto t = s.track("pads");
        const Partials glass = Partials::bell(2.0);
        s.melody(lever, rue, ". . . . E6, . . . . . . . C6, . . . . . . . G5, . . . . . B5, . . . . .", 0.5, 1.0, solo(t, glass, 0.4), "chime");
        s.melody(horizon, end, "A5, . . . . . E6, . . . . . C6, . . .", 0.5, 1.0, solo(t, glass, -0.4), "chime");
        echo(t.audio, s.seconds(1.5), 0.5, 0.4, 5000, true);
        t.mix(-28.0, 0.6);
        auto fx = s.track("pads");
        const Impact boom{58, 2.2, 0.5};
        for (int b : {survol, rue, nuit, horizon}) boom.hit(fx.audio, s.seconds(b * 4), 1.0);
        const Sweep up{300, 8000, 0.45, 2.0, 0.2}, down{7000, 300, 0.4, 1.6, 0.0};
        for (int b : {survol, rue, nuit}) up.play(fx.audio, s.seconds((b - 2) * 4), s.seconds(8), 1.0);
        for (int b : {rue, nuit, horizon}) down.play(fx.audio, s.seconds(b * 4), s.seconds(8), 0.7);
        fx.mix(-27.0, 0.3);
    }
    return s;
}

// ── 5. X-Ray Day — breakbeat, mi mineur ──────────────────────────────────────
Song xray() {
    Song s("xray", "X-Ray Day", 140, "E minor");
    const int ecran = s.section("Écran d'époque", "intro", 8), rupture = s.section("Rupture", "drop", 16), fanions = s.section("Fanions", "verse", 16);
    const int hachage = s.section("Hachage", "break", 16), doubles = s.section("Double", "drop", 16);
    const int end = s.bars();
    s.swing = 0.14;
    s.room("drums", 0.6, 0.45, 5200, 0.002);
    s.room("melody", 2.0, 1.0, 5200, 0.02);
    s.room("pads", 3.5, 1.3, 4600, 0.02);

    const std::string beat = "x.....x...x..... x..x..x...x...o.", back = "....x..-.-..x..- ....x..-.-..x.-o";
    {   // La batterie d'époque : un vieux disque dans un vieux poste
        auto t = s.track("drums");
        const Kick kick{170, 58, 0.03, 0.16, 0.3, 2.4};
        const Snare snare{210, 0.09, 0.14, 1600, 0.6, 1.0};
        s.rhythm(ecran, rupture - 1, beat, "kick", [&](double at, double v) { kick.hit(t.audio, at, v); });
        s.rhythm(ecran, rupture - 1, back, "snare", [&](double at, double v) { snare.hit(t.audio, at, v); });
        crush(t.audio, 7, 5, 0.8);
        sweepFilter(t.audio, Kind::High, constant(240), constant(0.2), 2, s.beatsPerSecond());
        sweepFilter(t.audio, Kind::Low, points({{0, 1500}, {(rupture - 1) * 4, 4200}}, true), constant(0.35), 2, s.beatsPerSecond());
        t.mix(-22.0, 0.1);
    }
    {
        auto t = s.track("drums");
        const Kick kick{200, 52, 0.026, 0.20, 0.5, 2.4};
        const auto hit = [&](double at, double v) { kick.hit(t.audio, at, v); };
        for (int b = rupture; b < hachage; b += 8) {
            s.rhythm(b, b + 7, beat, "kick", hit);
            s.rhythm(b + 7, b + 8, "x..x..x.x.x.....", "kick", hit);
        }
        s.rhythm(hachage, doubles - 1, "x.x...x..x....x. x.x...x..xx.x...", "kick", hit);
        for (int b = doubles; b < end; b += 8) {
            s.rhythm(b, b + 7, "x.....x...x...x. x..x..x...x...x.", "kick", hit);
            s.rhythm(b + 7, b + 8, "x..x..x.x.x.x...", "kick", hit);
        }
        t.mix(-17.5);
    }
    const auto kicks = s.times("kick");
    {
        auto t = s.track("drums");
        const Snare snare{205, 0.10, 0.16, 1700, 0.7, 1.0}, ghost{235, 0.05, 0.06, 2400, 0.4, 0.8};
        const auto hit = [&](double at, double v) { (v < 0.5 ? ghost : snare).hit(t.audio, at, v); };
        for (int b = rupture; b < hachage; b += 8) {
            s.rhythm(b, b + 7, back, "snare", hit);
            s.rhythm(b + 7, b + 8, "....x..-.o..x.xx", "snare", hit);
        }
        s.rhythm(hachage, doubles - 1, "....x..x....x..x ....x..x..x.x.ox", "snare", hit);
        roll(s, t, doubles - 1, doubles, "roll", ghost);
        for (int b = doubles; b < end; b += 8) {
            s.rhythm(b, b + 7, back, "snare", hit);
            s.rhythm(b + 7, b + 8, "....x..-.o..x.xx", "snare", hit);
        }
        drive(t.audio, 2.2, 0.6, 0.05);
        t.mix(-19.0, 0.18);
    }
    {
        auto t = s.track("drums");
        const Metal closed{0.032, 7600, 0.45, 1.0}, open{0.16, 6800, 0.45, 0.95}, crash{1.2, 4200, 0.55, 0.9};
        Random random(13);
        const auto tick = [&](double at, double v) { closed.hit(t.audio, at, v * (0.75 + 0.35 * random.unit()), 0.2); };
        s.rhythm(rupture, hachage, "x.o.x.oox.o.x.o.", "hat", tick);
        s.rhythm(hachage, doubles - 1, "xxo.xxo.xxo.xxoo", "hat", tick);
        s.rhythm(doubles, end, "x-o-x-oox-o-x-oo", "hat", tick);
        s.rhythm(rupture, end - 1, "..............x.", "open_hat", [&](double at, double v) { open.hit(t.audio, at, v, 0.2); });
        for (int b : {rupture, rupture + 8, fanions, fanions + 8, hachage, doubles, doubles + 8}) { crash.hit(t.audio, s.seconds(b * 4), 1.0, -0.2); s.note("crash", b * 4, 1.0); }
        t.mix(-25.0, 0.08);
    }
    {
        auto t = s.track("bass");
        Saws growl;
        growl.voices = 3; growl.detune = 0.16; growl.spread = 0.3; growl.pulse = 0.4; growl.amp = {0.003, 0.2, 0.7, 0.05}; growl.cutoff = 380; growl.opening = 2.6; growl.filter = {0.002, 0.15, 0.2, 0.05}; growl.resonance = 0.45; growl.drive = 2.2; growl.sub = 0.3; growl.glide = 0.03;
        const std::string riff = "E2' . . E2 . G2 . . A2' . . E2 . D2 . B1 E2' . . E2 . G2 . Bb2 A2' - G2 . E2 D2 E2 .";
        s.melody(rupture, fanions, riff, 0.25, 0.85, solo(t, growl), "bass");
        const char* list[] = {"E2", "C2", "G2", "D2"};
        for (int b = fanions; b < hachage; ++b) {
            const std::string r = list[(b - fanions) / 2 % 4];
            s.melody(b, b + 1, r + "' . . " + r + " . " + r + " . . " + r + "' . . " + r + " . . " + r + " .", 0.25, 0.85, solo(t, growl), "bass");
        }
        s.melody(hachage, doubles - 1, "E2' E2 . E2 . . E2' . F2 F2 . F2 . E2 . D2", 0.25, 0.6, solo(t, growl), "bass");
        s.melody(doubles, end, riff, 0.25, 0.85, solo(t, growl), "bass");
        duck(t.audio, kicks, 0.65, 0.12);
        width(t.audio, 0.8, 150);
        t.mix(-17.5, 0.04);
    }
    {   // L'orgue du poste, puis les fanions
        auto t = s.track("melody");
        Saws stab;
        stab.voices = 4; stab.detune = 0.12; stab.pulse = 0.5; stab.amp = {0.003, 0.2, 0.25, 0.08}; stab.cutoff = 1100; stab.opening = 2.0; stab.filter = {0.002, 0.14, 0.1, 0.08}; stab.resonance = 0.2;
        const auto chord = [&](const char* notes) { return [&t, &stab, list = parseChord(notes)](double at, double v) { for (double n : list) stab.play(t.audio, at, 0.13, n, v); }; };
        const char* chords[] = {"E4 G4 B4", "E4 G4 C5", "D4 G4 B4", "F#4 A4 D5"};
        for (int b = fanions; b < hachage; ++b) s.rhythm(b, b + 1, "x..x..x...x..x..", "stab", chord(chords[(b - fanions) / 2 % 4]));
        for (int b = doubles; b < end; ++b) s.rhythm(b, b + 1, "x..x..x...x..x..", "stab", chord(chords[(b - doubles) / 2 % 4]));
        s.rhythm(rupture, fanions, "................ ......x..x......", "stab", chord("E4 G4 Bb4"));
        echo(t.audio, s.seconds(0.75), 0.35, 0.25, 4200, true);
        duck(t.audio, kicks, 0.25, 0.12);
        t.mix(-21.5, 0.2);
    }
    {
        auto t = s.track("melody");
        Saws lead;
        lead.voices = 3; lead.detune = 0.14; lead.pulse = 0.7; lead.spread = 0.5; lead.amp = {0.004, 0.2, 0.75, 0.12}; lead.cutoff = 2600; lead.opening = 1.0; lead.vibrato = 0.18; lead.glide = 0.05; lead.drive = 0.8;
        const std::string line = "B4 - - E5 - - D5 - B4 - G4 - A4 - B4 - C5 - - E5 - - G5 - E5 - C5 - D5 - E5 - D5 - - B4 - - G4 - B4 - D5 - G5 - F#5 - F#5 - - D5 - - A4 - D5 - F#5 - A5 - G5 F#5";
        s.melody(ecran, rupture - 1, line, 0.25, 0.9, [&](double at, double held, double midi, double v, double before) { lead.play(t.audio, at, held, midi - 12, v * 0.4, 0.0, before > 0 ? before - 12 : -1); }, "lead");
        s.melody(fanions + 8, hachage, line, 0.5, 0.95, solo(t, lead), "lead");
        s.melody(doubles, end, line, 0.5, 0.95, solo(t, lead), "lead");
        echo(t.audio, s.seconds(0.75), 0.35, 0.28, 4800, true);
        t.mix(-20.0, 0.25);
    }
    {   // Accords tenus, coupés au rythme pendant le hachage
        auto t = s.track("pads");
        Saws pad;
        pad.voices = 7; pad.detune = 0.22; pad.spread = 1.0; pad.amp = {0.05, 0.8, 0.95, 0.3}; pad.cutoff = 5000;
        s.chords(ecran, rupture - 1, "E3 G3 B3", 4, together(t, pad, 0.35));
        const std::string wide = "E3 B3 E4 G4 | C3 G3 E4 G4 | G3 B3 D4 G4 | D3 A3 D4 F#4";
        s.chords(fanions, hachage, wide, 2, together(t, pad, 0.6));
        s.chords(hachage, doubles, "E3 B3 E4 G4 | F3 C4 F4 A4", 2, together(t, pad, 1.0));
        s.chords(doubles, end, wide, 2, together(t, pad, 0.6));
        chop(t.audio, "x.xx.xx.x.x.xxx.", hachage * 4, (hachage + 8) * 4, s.beatsPerSecond());
        chop(t.audio, "xx.xxx.xx.xx.x.x", (hachage + 8) * 4, doubles * 4, s.beatsPerSecond());
        sweepFilter(t.audio, Kind::Low, points({{0, 400}, {fanions * 4, 1400}, {hachage * 4, 1100}, {doubles * 4 - 1, 9000}, {doubles * 4, 3200}, {end * 4, 5000}}, true), constant(0.3), 4, s.beatsPerSecond());
        equalize(t.audio, highPass(150));
        t.mix(-21.5, 0.2);
    }
    {
        auto t = s.track("pads");
        const Impact boom{60, 1.8, 0.6};
        const Metal crash{1.4, 3600, 0.6, 0.9};
        for (int b : {rupture, fanions, hachage, doubles}) {
            boom.hit(t.audio, s.seconds(b * 4), 1.0);
            reverseInto(t.audio, s.seconds(b * 4), s.seconds(4), [&](Stereo& out) { crash.hit(out, 0.0, 1.0); });
        }
        for (int b = hachage; b < doubles; b += 2) reverseInto(t.audio, s.seconds(b * 4 + 6), s.seconds(1), [&](Stereo& out) { crash.hit(out, 0.0, 0.7); });
        Random random(21);   // craquements du disque
        for (double at = 0; at < s.seconds((rupture - 1) * 4); at += 0.02 + 0.12 * random.unit())
            Drum{2400 + 2600.0 * random.unit(), 1.0, 0.01, 0.002, 1.0, 0.0}.hit(t.audio, at, 0.10 + 0.25 * random.unit(), random.bipolar());
        t.mix(-25.0, 0.15);
    }
    return s;
}

// ── 6. Organique — house, sol mineur ─────────────────────────────────────────
Song organique() {
    Song s("organique", "Organique", 122, "G minor");
    const int goutte = s.section("Goutte", "intro", 8), fusion = s.section("Fusion", "drop", 16), traversee = s.section("Traversée", "verse", 16);
    const int encre = s.section("Encre", "break", 12), retour = s.section("Retour", "drop", 8);
    const int end = s.bars();
    s.swing = 0.18;
    s.tail = 4.5;
    s.room("drums", 0.9, 0.6, 5200, 0.004);
    s.room("melody", 2.4, 1.1, 5000, 0.02);
    s.room("pads", 4.5, 1.5, 4600, 0.03);
    const std::string nine = "Bb3 D4 F4 A4 | G3 Bb3 D4 F4 | Bb3 D4 Eb4 G4 | F#3 A3 C4 Eb4";
    const std::string low[] = {"G", "Eb", "C", "D"};

    {
        auto t = s.track("drums");
        const Kick kick{165, 49, 0.03, 0.25, 0.32, 1.7};
        const auto hit = [&](double at, double v) { kick.hit(t.audio, at, v); };
        s.rhythm(goutte + 4, fusion - 1, "x...x...x...x...", "kick", hit);
        for (auto [from, to] : {std::pair(fusion, traversee), std::pair(traversee, encre), std::pair(retour, end)}) {
            s.rhythm(from, to - 1, "x...x...x...x...", "kick", hit);
            s.rhythm(to - 1, to, "x...x...x...x..o", "kick", hit);
        }
        t.mix(-17.0);
    }
    const auto kicks = s.times("kick");
    {
        auto t = s.track("drums");
        const Clap clap{0.13, 1350, 0.010};
        const Drum rim{820, 1.05, 0.005, 0.035, 0.3, 0.5};
        s.rhythm(fusion, encre, "....x.......x...", "snare", [&](double at, double v) { clap.hit(t.audio, at, v); });
        s.rhythm(encre + 8, retour, "....x.......x...", "snare", [&](double at, double v) { clap.hit(t.audio, at, v * 0.6); });
        s.rhythm(retour, end, "....x.......x...", "snare", [&](double at, double v) { clap.hit(t.audio, at, v); });
        t.mix(-22.0, 0.2);
        auto wood = s.track("drums");
        s.rhythm(fusion, encre, "...x..x....x..x. ..x..x...x.x....", "perc", [&](double at, double v) { rim.hit(wood.audio, at, v, -0.35); });
        s.rhythm(retour, end, "...x..x....x..x.", "perc", [&](double at, double v) { rim.hit(wood.audio, at, v, -0.35); });
        wood.mix(-28.5, 0.3);
    }
    {
        auto t = s.track("drums");
        const Metal shaker{0.05, 6800, 0.95, 1.0, 0.012}, open{0.15, 7400, 0.5, 1.0};
        Random random(17);
        const auto shake = [&](double at, double v) { shaker.hit(t.audio, at, v * (0.8 + 0.3 * random.unit()), 0.3); };
        s.rhythm(goutte + 4, encre, "-o-x-o-x-o-x-o-x", "hat", shake);
        s.rhythm(encre + 4, end, "-o-x-o-x-o-x-o-x", "hat", shake);
        s.rhythm(fusion + 4, encre, "..x...x...x...x.", "open_hat", [&](double at, double v) { open.hit(t.audio, at, v * 0.8, -0.1); });
        s.rhythm(retour, end, "..x...x...x...x.", "open_hat", [&](double at, double v) { open.hit(t.audio, at, v * 0.8, -0.1); });
        t.mix(-26.0, 0.08);
    }
    {
        auto t = s.track("drums");
        const Drum high{262, 1.15, 0.02, 0.10, 0.12, 0.35}, mid{196, 1.2, 0.025, 0.13, 0.12, 0.35};
        s.rhythm(traversee, encre, "x..-..x.-.x...-. ..x.-.x..x..x.-x", "", [&](double at, double v) { high.hit(t.audio, at, v * 0.8, 0.5); });
        s.rhythm(traversee, encre, "...x....x....x..", "", [&](double at, double v) { mid.hit(t.audio, at, v * 0.8, 0.2); });
        t.mix(-26.5, 0.2);
    }
    {
        auto t = s.track("bass");
        Saws bass;
        bass.voices = 1; bass.pulse = 0.3; bass.amp = {0.004, 0.18, 0.6, 0.06}; bass.cutoff = 190; bass.opening = 1.7; bass.filter = {0.003, 0.14, 0.1, 0.06}; bass.resonance = 0.25; bass.sub = 0.35; bass.glide = 0.03;
        const auto play = [&](int from, int to) {
            for (int b = from; b < to; ++b) {
                const std::string n = low[b / 2 % 4], a = n + (n == "G" ? "1" : "2"), up = n + (n == "G" ? "2" : "3");
                s.melody(b, b + 1, b % 2 ? a + "' . . " + a + " . . " + up + " . . " + a + " . " + a + " . . " + up + " " + a : a + "' . . " + a + " . . " + a + " . . " + a + " . " + up + " . " + a + " . .", 0.25, 0.85, solo(t, bass), "bass");
            }
        };
        play(fusion, encre); play(retour, end);
        duck(t.audio, kicks, 0.7, 0.18);
        width(t.audio, 0.0, 0);
        t.mix(-18.0);
    }
    {   // Piano électrique
        auto t = s.track("melody");
        Fm keys;
        keys.ratio = 1.0; keys.index = 1.5; keys.indexDecay = 0.5; keys.ratio2 = 14.0; keys.index2 = 0.35; keys.index2Decay = 0.05; keys.amp = {0.003, 1.1, 0.0, 0.25}; keys.tremolo = 0.18; keys.spread = 0.05;
        int index = 0;
        const auto play = [&](int from, int to, const std::string& pattern) {
            std::vector<std::vector<double>> chords;
            for (const char* c : {"G2 Bb3 D4 F4 A4", "Eb3 G3 Bb3 D4 F4", "C3 Bb3 D4 Eb4 G4", "D3 F#3 A3 C4 Eb4"}) chords.push_back(parseChord(c));
            for (int b = from; b < to; ++b)
                s.rhythm(b, b + 1, pattern, "chord", [&](double at, double v) { for (double n : chords[static_cast<std::size_t>(b / 2 % 4)]) keys.play(t.audio, at, v > 0.9 ? 0.6 : 0.22, n, v * 0.8, (++index % 5 - 2) * 0.15); });
        };
        play(goutte, fusion, "x...............");
        play(fusion, encre, "x..o..o...x..o..");
        play(encre, retour, "x.........o.....");
        play(retour, end, "x..o..o...x..o..");
        chorus(t.audio, 0.7, 1.8, 0.4);
        duck(t.audio, kicks, 0.3, 0.2);
        t.mix(-20.5, 0.25);
    }
    {   // Voix d'eau : des gouttes accordées
        auto t = s.track("melody");
        Random random(23);
        const std::vector<double> scale = parseChord("G5 A5 Bb5 D6 F6 G6 A6");
        const auto drip = [&](double at, double v, double midi) {
            const double hz = noteFrequency(midi);
            Drum{hz, 0.55, 0.018, 0.09, 0.02, 0.1}.hit(t.audio, at, v, random.bipolar() * 0.8);
        };
        for (int i = 0; i < goutte * 16 + 8 * 16; ++i) if (i % 6 == 0 || random.unit() < 0.10) drip(s.seconds(i * 0.25), 0.5 + 0.5 * random.unit(), scale[random.next() % scale.size()]);
        for (int i = encre * 16; i < retour * 16; ++i) if (random.unit() < 0.16) drip(s.seconds(i * 0.25), 0.4 + 0.5 * random.unit(), scale[random.next() % scale.size()]);
        echo(t.audio, s.seconds(0.75), 0.55, 0.45, 5000, true);
        t.mix(-25.0, 0.6);
    }
    {
        auto t = s.track("melody");
        Saws flute;
        flute.voices = 2; flute.detune = 0.05; flute.amp = {0.05, 0.3, 0.85, 0.18}; flute.cutoff = 1500; flute.noise = 0.05; flute.vibrato = 0.16; flute.glide = 0.06; flute.opening = 0.6;
        const std::string line = "D5 - - F5 - - D5 C5 Bb4 - - - A4 - Bb4 - D5 - - - . . Bb4 C5 D5 - F5 - G5 - - - Eb5 - - D5 - - C5 Bb4 C5 - - - G4 - Bb4 - A4 - - C5 - - Eb5 - D5 - C5 - A4 - - .";
        s.melody(traversee, encre, line, 0.5, 0.95, solo(t, flute), "lead");
        s.melody(retour, end, line, 0.5, 0.95, solo(t, flute), "lead");
        echo(t.audio, s.seconds(0.75), 0.4, 0.3, 4000, true);
        t.mix(-21.0, 0.35);
    }
    {
        auto t = s.track("pads");
        Saws breath;
        breath.voices = 6; breath.detune = 0.16; breath.spread = 1.0; breath.amp = {0.6, 0.8, 0.9, 1.0}; breath.cutoff = 4200; breath.noise = 0.02;
        s.chords(goutte, end, nine, 2, together(t, breath, 0.7));
        vowel(t.audio, [](double b) { return 1.6 + 1.5 * std::sin(2 * kPi * b / 12.0); }, 0.9, s.beatsPerSecond());
        const Curve swell = points({{0, 0.5}, {fusion * 4, 0.8}, {encre * 4, 0.9}, {(encre + 8) * 4, 1.6}, {retour * 4, 0.9}, {end * 4, 0.8}});
        gain(t.audio, swell, s.beatsPerSecond());
        equalize(t.audio, highPass(170));
        duck(t.audio, kicks, 0.6, 0.28);
        t.mix(-22.5, 0.4);
    }
    {
        auto t = s.track("pads");
        const Impact boom{54, 2.4, 0.4};
        for (int b : {fusion, traversee, encre, retour}) { boom.hit(t.audio, s.seconds(b * 4), 1.0); s.note("crash", b * 4, 1.0); }
        const Sweep up{250, 6500, 0.5, 2.0, 0.0}, down{6000, 250, 0.45, 1.6, 0.0};
        up.play(t.audio, s.seconds((fusion - 4) * 4), s.seconds(16), 0.9);
        up.play(t.audio, s.seconds((retour - 4) * 4), s.seconds(16), 1.0);
        for (int b : {fusion, encre, retour}) down.play(t.audio, s.seconds(b * 4), s.seconds(12), 0.7);
        t.mix(-27.0, 0.4);
    }
    return s;
}

// ── 7. Régie — tech house, do mineur ─────────────────────────────────────────
Song regie() {
    Song s("regie", "Régie", 126, "C minor");
    const int ouverture = s.section("Ouverture", "intro", 8), pulse = s.section("Pulse", "verse", 8), montee = s.section("Montée", "build", 8);
    const int plein = s.section("Plein", "drop", 16), pause = s.section("Pause", "break", 8), relance = s.section("Relance", "drop", 16);
    const int end = s.bars();
    s.swing = 0.16;
    s.room("drums", 0.7, 0.5, 6000, 0.003);
    s.room("melody", 2.0, 1.0, 5200, 0.02);
    s.room("pads", 3.6, 1.4, 4800, 0.02);

    {
        auto t = s.track("drums");
        const Kick kick{185, 49, 0.028, 0.23, 0.45, 2.0};
        const auto hit = [&](double at, double v) { kick.hit(t.audio, at, v); };
        s.rhythm(ouverture, montee, "x...x...x...x...", "kick", hit);
        s.rhythm(montee, plein - 1, "x...x...x...x...", "kick", hit);
        for (auto [from, to] : {std::pair(plein, pause), std::pair(relance, end)})
            for (int b = from; b < to; b += 8) {
                s.rhythm(b, b + 7, "x...x...x...x...", "kick", hit);
                s.rhythm(b + 7, b + 8, "x...x...x..x..x.", "kick", hit);
            }
        t.mix(-16.8);
    }
    const auto kicks = s.times("kick");
    {
        auto t = s.track("drums");
        const Clap clap{0.12, 1500, 0.009};
        const Snare tight{220, 0.06, 0.09, 2500, 0.5, 0.9};
        s.rhythm(pulse, plein - 2, "....x.......x...", "snare", [&](double at, double v) { clap.hit(t.audio, at, v); });
        s.rhythm(plein, pause, "....x.......x... ....x.......x..-", "snare", [&](double at, double v) { clap.hit(t.audio, at, v); });
        s.rhythm(relance, end, "....x.......x... ....x.......x..-", "snare", [&](double at, double v) { clap.hit(t.audio, at, v); });
        roll(s, t, plein - 2, plein, "roll", tight);
        roll(s, t, relance - 2, relance, "roll", tight);
        t.mix(-21.5, 0.15);
    }
    {
        auto t = s.track("drums");
        const Metal closed{0.03, 8400, 0.5, 1.1}, open{0.15, 7400, 0.5, 1.0}, ride{0.25, 5600, 0.3, 1.6};
        Random random(31);
        const auto tick = [&](double at, double v) { closed.hit(t.audio, at, v * (0.8 + 0.3 * random.unit()), random.bipolar() * 0.3); };
        s.rhythm(ouverture + 4, plein - 1, "-.o--.o--.o--.oo", "hat", tick);
        s.rhythm(plein, pause, "o-x-o-x-o-x-o-xo", "hat", tick);
        s.rhythm(relance, end, "o-x-o-x-o-x-o-xo", "hat", tick);
        s.rhythm(pulse + 4, plein - 1, "..x...x...x...x.", "open_hat", [&](double at, double v) { open.hit(t.audio, at, v, 0.1); });
        s.rhythm(plein, pause, "..x...x...x...x.", "open_hat", [&](double at, double v) { open.hit(t.audio, at, v, 0.1); });
        s.rhythm(relance, end, "..x...x...x...x.", "open_hat", [&](double at, double v) { open.hit(t.audio, at, v, 0.1); });
        s.rhythm(relance + 8, end, "x...x...x...x...", "", [&](double at, double v) { ride.hit(t.audio, at, v * 0.5, 0.3); });
        t.mix(-25.5, 0.06);
    }
    {
        auto t = s.track("drums");
        const Drum block{640, 1.1, 0.006, 0.05, 0.2, 0.5}, conga{233, 1.2, 0.02, 0.10, 0.12, 0.35};
        s.rhythm(pulse, end, "x..x..x...x.x...", "perc", [&](double at, double v) { block.hit(t.audio, at, v * 0.7, 0.45); });
        s.rhythm(plein, end, "..o..xo...o..x.o", "perc", [&](double at, double v) { conga.hit(t.audio, at, v, -0.4); });
        t.mix(-27.0, 0.2);
    }
    {
        auto t = s.track("bass");
        Saws bass;
        bass.voices = 2; bass.detune = 0.05; bass.spread = 0.1; bass.pulse = 0.5; bass.amp = {0.003, 0.12, 0.4, 0.05}; bass.cutoff = 210; bass.opening = 2.5; bass.filter = {0.002, 0.1, 0.05, 0.05}; bass.resonance = 0.4; bass.drive = 1.0; bass.sub = 0.3;
        const std::string a = ". . C2' . . C2 . Eb2 . . C2' . Bb1 . C2 .", b = ". . C2' . . C2 . Eb2 . . F2' . Eb2 C2 . Bb1";
        s.melody(pulse, plein - 1, a + " " + b, 0.25, 0.8, solo(t, bass), "bass");
        s.melody(plein, pause, a + " " + b + " " + a + " . . G2' . . F2 . Eb2 . . C2' . Bb1 G1 Bb1 .", 0.25, 0.8, solo(t, bass), "bass");
        s.melody(relance, end, a + " " + b + " " + a + " . . G2' . . F2 . Eb2 . . C2' . Bb1 G1 Bb1 .", 0.25, 0.8, solo(t, bass), "bass");
        duck(t.audio, kicks, 0.85, 0.16);
        width(t.audio, 0.5, 150);
        t.mix(-17.8);
    }
    {
        auto t = s.track("melody");
        Saws stab;
        stab.voices = 5; stab.detune = 0.15; stab.pulse = 0.3; stab.amp = {0.003, 0.18, 0.1, 0.1}; stab.cutoff = 700; stab.opening = 2.6; stab.filter = {0.002, 0.13, 0.0, 0.08}; stab.resonance = 0.25;
        const auto chord = [&](const char* notes) { return [&t, &stab, list = parseChord(notes)](double at, double v) { for (double n : list) stab.play(t.audio, at, 0.14, n, v); }; };
        const char* chords[] = {"C4 Eb4 G4 Bb4", "C4 Eb4 Ab4 C5", "Bb3 D4 F4 Bb4", "C4 Eb4 G4 Bb4"};
        for (int b = montee; b < end; ++b) if (b < pause || b >= pause + 4) s.rhythm(b, b + 1, b % 2 ? "...x......x..x.." : "x.....x....x....", "stab", chord(chords[b / 2 % 4]));
        const auto cut = points({{montee * 4, 700}, {plein * 4 - 1, 6000}, {plein * 4, 3000}, {pause * 4, 5000}, {(pause + 4) * 4, 900}, {relance * 4 - 1, 7000}, {relance * 4, 4200}}, true);
        sweepFilter(t.audio, Kind::Low, cut, constant(0.3), 2, s.beatsPerSecond());
        echo(t.audio, s.seconds(0.75), 0.42, 0.35, 4500, true);
        duck(t.audio, kicks, 0.4, 0.18);
        t.mix(-20.5, 0.22);
    }
    {
        auto t = s.track("melody");
        Fm bleep;
        bleep.ratio = 3.0; bleep.index = 1.2; bleep.indexDecay = 0.07; bleep.amp = {0.002, 0.16, 0.0, 0.1}; bleep.spread = 0.03;
        s.melody(ouverture, plein, "G4 . . C5 . . Eb5 . . D5 . C5 . . Bb4 . G4 . . C5 . . F5 . . Eb5 . C5 . Bb4 . C5", 0.25, 0.7, solo(t, bleep), "arp");
        s.melody(pause, end, "G4 . . C5 . . Eb5 . . D5 . C5 . . Bb4 . G4 . . C5 . . F5 . . Eb5 . C5 . Bb4 . C5", 0.25, 0.7, solo(t, bleep), "arp");
        echo(t.audio, s.seconds(0.5), 0.45, 0.4, 5200, true);
        t.mix(-23.5, 0.25);
        auto lead = s.track("melody");
        Saws voice;
        voice.voices = 7; voice.detune = 0.2; voice.spread = 0.9; voice.amp = {0.005, 0.3, 0.75, 0.2}; voice.cutoff = 4200; voice.opening = 0.8; voice.vibrato = 0.1; voice.glide = 0.05;
        s.melody(relance, end, "G5 - - Eb5 - - C5 - D5 - Eb5 - G5 - - - Ab5 - - G5 - - Eb5 - C5 - Eb5 - Ab5 - - - F5 - - D5 - - Bb4 - C5 - D5 - F5 - - - G5 - - F5 - - Eb5 - D5 - Bb4 - C5 - . .", 0.5, 0.95, solo(lead, voice), "lead");
        echo(lead.audio, s.seconds(0.75), 0.35, 0.25, 5000, true);
        duck(lead.audio, kicks, 0.4, 0.2);
        lead.mix(-20.5, 0.22);
    }
    {
        auto t = s.track("pads");
        Saws pad;
        pad.voices = 6; pad.detune = 0.18; pad.spread = 1.0; pad.amp = {0.5, 0.8, 0.9, 0.9}; pad.cutoff = 4800;
        s.chords(montee, end, "C3 G3 Bb3 Eb4 | Ab2 Eb3 C4 G4 | Bb2 F3 D4 F4 | C3 G3 Bb3 Eb4", 2, together(t, pad, 0.7));
        sweepFilter(t.audio, Kind::Low, points({{montee * 4, 300}, {plein * 4 - 1, 5000}, {plein * 4, 1200}, {pause * 4, 1000}, {relance * 4 - 1, 7000}, {relance * 4, 2600}}, true), constant(0.25), 4, s.beatsPerSecond());
        equalize(t.audio, highPass(150));
        duck(t.audio, kicks, 0.7, 0.26);
        t.mix(-23.0, 0.3);
        auto fx = s.track("pads");
        const Impact boom{58, 2.0, 0.5};
        for (int b : {pulse, montee, plein, pause, relance}) { boom.hit(fx.audio, s.seconds(b * 4), 1.0); s.note("crash", b * 4, 1.0); }
        const Sweep up{280, 9000, 0.5, 2.1, 0.3}, down{8000, 300, 0.4, 1.6, 0.0};
        up.play(fx.audio, s.seconds(montee * 4), s.seconds(32), 1.0);
        up.play(fx.audio, s.seconds((relance - 4) * 4), s.seconds(16), 1.0);
        for (int b : {plein, pause, relance}) down.play(fx.audio, s.seconds(b * 4), s.seconds(8), 0.7);
        fx.mix(-26.5, 0.3);
    }
    return s;
}

// ── 8. Façade — électronique, si mineur ──────────────────────────────────────
Song facade() {
    Song s("facade", "Façade", 110, "B minor");
    const int contours = s.section("Contours", "intro", 8), briques = s.section("Briques", "build", 16), fenetres = s.section("Fenêtres", "verse", 16);
    const int ouverture = s.section("Ouverture", "drop", 16);
    const int end = s.bars();
    s.tail = 5.0;
    s.room("drums", 1.4, 0.9, 5600, 0.008);
    s.room("melody", 3.0, 1.2, 5600, 0.025);
    s.room("pads", 5.0, 1.5, 5000, 0.03);
    const std::string prog = "B3 D4 F#4 A4 | G3 B3 D4 F#4 | D4 F#4 A4 C#5 | A3 C#4 E4 B4";
    const char* roots[] = {"B1", "G1", "D2", "A1"};

    {
        auto t = s.track("drums");
        const Kick kick{160, 47, 0.034, 0.30, 0.35, 1.8};
        const auto hit = [&](double at, double v) { kick.hit(t.audio, at, v); };
        s.rhythm(contours + 4, briques, "x...............", "kick", hit);
        s.rhythm(briques, briques + 8, "x.......x.......", "kick", hit);
        s.rhythm(briques + 8, fenetres - 1, "x.....x...x.....", "kick", hit);
        s.rhythm(fenetres, ouverture - 1, "x.....x...x..... x.....x...x...o.", "kick", hit);
        s.rhythm(ouverture, end, "x...x...x...x... x...x...x...x.o.", "kick", hit);
        t.mix(-17.5, 0.03);
    }
    const auto kicks = s.times("kick");
    {
        auto t = s.track("drums");
        const Snare snare{180, 0.11, 0.2, 1700, 0.7, 0.9};
        const Clap clap{0.18, 1300, 0.012};
        s.rhythm(briques + 8, ouverture - 1, "....x.......x...", "snare", [&](double at, double v) { snare.hit(t.audio, at, v); });
        s.rhythm(ouverture, end, "....x.......x... ....x.......x.-o", "snare", [&](double at, double v) { snare.hit(t.audio, at, v); clap.hit(t.audio, at, v * 0.6); });
        roll(s, t, ouverture - 2, ouverture, "roll", Snare{220, 0.06, 0.09, 2400, 0.5, 0.9});
        t.mix(-20.5, 0.25);
    }
    {   // Les briques : des blocs qui se posent de gauche à droite, de plus en plus nombreux
        auto t = s.track("drums");
        const double pitch[] = {247, 370, 294, 440, 330, 494, 277, 415};
        Random random(41);
        for (int i = briques * 16; i < end * 16; ++i) {
            const double part = std::clamp((i - briques * 16) / 256.0, 0.0, 1.0);
            const bool main = i % 16 == 0 || i % 16 == 3 || i % 16 == 6 || i % 16 == 10 || i % 16 == 13;
            if (!main && random.unit() > part * 0.55) continue;
            const double v = main ? 0.9 : 0.45, at = i * 0.25;
            Drum{pitch[i % 8], 1.25, 0.01, 0.07, 0.35, 0.45}.hit(t.audio, s.seconds(at), v, (i % 8) / 3.5 - 1.0);
            s.note("brick", at, v);
        }
        t.mix(-22.5, 0.3);
    }
    {
        auto t = s.track("drums");
        const Metal closed{0.03, 8600, 0.5, 1.1}, open{0.2, 7200, 0.5, 1.0}, crash{1.6, 4000, 0.55, 0.9};
        Random random(43);
        const auto tick = [&](double at, double v) { closed.hit(t.audio, at, v, random.bipolar() * 0.5); };
        s.rhythm(briques + 4, fenetres, "o.-.o.-.o.-.o.--", "hat", tick);
        s.rhythm(fenetres, end, "o--oo--oo--oo-oo", "hat", tick);
        s.rhythm(ouverture, end, "..x...x...x...x.", "open_hat", [&](double at, double v) { open.hit(t.audio, at, v * 0.8, 0.1); });
        for (int b : {briques, briques + 8, fenetres, fenetres + 8, ouverture, ouverture + 8}) { crash.hit(t.audio, s.seconds(b * 4), 1.0, -0.2); s.note("crash", b * 4, 1.0); }
        t.mix(-26.0, 0.15);
    }
    {
        auto t = s.track("bass");
        Saws bass;
        bass.voices = 3; bass.detune = 0.10; bass.spread = 0.3; bass.pulse = 0.2; bass.amp = {0.005, 0.3, 0.75, 0.1}; bass.cutoff = 300; bass.opening = 1.8; bass.filter = {0.004, 0.25, 0.25, 0.1}; bass.resonance = 0.2; bass.sub = 0.35; bass.drive = 0.6;
        for (int b = briques; b < end; ++b) {
            const std::string r = roots[b / 2 % 4];
            if (b < fenetres) s.melody(b, b + 1, r + " - - - - - . . " + r + " - . . " + r + " - . .", 0.25, 0.95, solo(t, bass), "bass");
            else if (b < ouverture) s.melody(b, b + 1, r + " - - . . . " + r + " - . . " + r + " - . " + r + " " + r + " .", 0.25, 0.9, solo(t, bass), "bass");
            else s.melody(b, b + 1, r + "' . " + r + " " + r + " . " + r + " " + r + "' . " + r + " . " + r + " " + r + " . " + r + " " + r + "' " + r, 0.25, 0.85, solo(t, bass), "bass");
        }
        duck(t.audio, kicks, 0.65, 0.2);
        width(t.audio, 0.6, 150);
        t.mix(-18.5);
    }
    {   // Les arêtes : une ligne de lumière qui parcourt les accords
        auto t = s.track("melody");
        Fm line;
        line.ratio = 2.0; line.index = 1.3; line.indexDecay = 0.12; line.ratio2 = 5.0; line.index2 = 0.3; line.index2Decay = 0.03; line.amp = {0.002, 0.32, 0.0, 0.25}; line.spread = 0.04;
        s.chords(contours, briques, prog, 2, arpeggio(s, solo(t, line), 0.5, 0.7, 2));
        s.chords(briques, end, prog, 2, arpeggio(s, solo(t, line), 0.25, 0.7, 2, {0, 3, 1, 4, 2, 5, 3, 6, 1, 4, 2, 7, 3, 5, 1, 6}));
        echo(t.audio, s.seconds(0.75), 0.45, 0.38, 5200, true);
        duck(t.audio, kicks, 0.2, 0.2);
        t.mix(-22.5, 0.4);
    }
    {
        auto t = s.track("melody");
        Saws lead;
        lead.voices = 5; lead.detune = 0.15; lead.spread = 0.6; lead.amp = {0.02, 0.3, 0.8, 0.25}; lead.cutoff = 2800; lead.opening = 0.9; lead.vibrato = 0.15; lead.glide = 0.07;
        const std::string verse = "F#5 - - - D5 - - - C#5 - D5 - B4 - - - D5 - - - B4 - - - A4 - B4 - G4 - - - A4 - - - D5 - - - F#5 - E5 - D5 - - - E5 - - - C#5 - - - B4 - A4 - . . . .";
        const std::string open = "B5 - - A5 F#5 - - - A5 - F#5 E5 F#5 - - - G5 - - F#5 D5 - - - B4 - D5 - G5 - - - F#5 - - E5 D5 - - - F#5 - A5 - D6 - - - C#6 - - B5 A5 - - - E5 - A5 - C#6 - B5 A5";
        s.melody(fenetres, ouverture, verse, 0.5, 0.97, solo(t, lead), "lead");
        Saws wide = lead;
        wide.voices = 9; wide.detune = 0.22; wide.cutoff = 4800; wide.spread = 0.9;
        s.melody(ouverture, end, open, 0.5, 0.97, solo(t, wide), "lead");
        echo(t.audio, s.seconds(0.75), 0.38, 0.28, 5000, true);
        duck(t.audio, kicks, 0.3, 0.2);
        t.mix(-19.0, 0.3);
    }
    {
        auto t = s.track("pads");
        Saws pad;
        pad.voices = 7; pad.detune = 0.18; pad.spread = 1.0; pad.amp = {0.6, 0.9, 0.9, 1.2}; pad.cutoff = 5200;
        s.chords(contours, end, "B2 F#3 D4 A4 | G2 D3 B3 F#4 | D3 A3 F#4 C#5 | A2 E3 C#4 B4", 2, together(t, pad, 0.7));
        sweepFilter(t.audio, Kind::Low, points({{0, 240}, {briques * 4, 700}, {fenetres * 4, 2200}, {ouverture * 4 - 1, 7000}, {ouverture * 4, 4200}, {end * 4, 5200}}, true), constant(0.2), 4, s.beatsPerSecond());
        equalize(t.audio, highPass(140));
        duck(t.audio, kicks, 0.5, 0.26);
        t.mix(-22.0, 0.35);
        auto fx = s.track("pads");
        const Impact boom{56, 2.6, 0.5};
        for (int b : {briques, fenetres, ouverture}) boom.hit(fx.audio, s.seconds(b * 4), 1.0);
        boom.hit(fx.audio, s.seconds(end * 4), 1.0);
        const Sweep up{260, 8500, 0.45, 2.1, 0.25}, down{7500, 300, 0.4, 1.6, 0.0};
        up.play(fx.audio, s.seconds((fenetres - 2) * 4), s.seconds(8), 0.8);
        up.play(fx.audio, s.seconds((ouverture - 4) * 4), s.seconds(16), 1.0);
        for (int b : {fenetres, ouverture}) down.play(fx.audio, s.seconds(b * 4), s.seconds(8), 0.7);
        fx.mix(-26.5, 0.35);
    }
    return s;
}

} // namespace music
