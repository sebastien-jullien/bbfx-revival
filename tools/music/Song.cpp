#include "Song.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace music {

double parseNote(const std::string& name) {
    static const std::map<char, int> kSemitones = {{'C', 0}, {'D', 2}, {'E', 4}, {'F', 5}, {'G', 7}, {'A', 9}, {'B', 11}};
    const auto base = name.empty() ? kSemitones.end() : kSemitones.find(name[0]);
    if (base == kSemitones.end()) throw std::runtime_error("note inconnue : " + name);
    int semitone = base->second;
    std::size_t i = 1;
    for (; i < name.size() && (name[i] == '#' || name[i] == 'b'); ++i) semitone += name[i] == '#' ? 1 : -1;
    return 12.0 * (std::stoi(name.substr(i)) + 1) + semitone;
}

std::vector<Step> parseLine(const std::string& text) {
    std::vector<Step> steps;
    std::istringstream in(text);
    int at = 0;
    for (std::string word; in >> word;) {
        if (word == "|") continue;
        if (word == "-") { if (!steps.empty()) ++steps.back().length; }
        else {
            Step step;
            step.at = at;
            while (word.back() == '\'' || word.back() == ',') { step.velocity = word.back() == '\'' ? 1.25 : 0.6; word.pop_back(); }
            if (word != ".") step.midi = parseNote(word);
            steps.push_back(step);
        }
        ++at;
    }
    steps.push_back({at, 0, -1.0, 0.0});   // dernière ligne : longueur du motif
    return steps;
}

std::vector<double> parseChord(const std::string& text) {
    std::vector<double> notes;
    std::istringstream in(text);
    for (std::string word; in >> word;) notes.push_back(parseNote(word));
    return notes;
}

Curve points(std::vector<std::pair<double, double>> list, bool geometric) {
    return [list = std::move(list), geometric](double beat) {
        if (beat <= list.front().first) return list.front().second;
        for (std::size_t i = 1; i < list.size(); ++i) {
            const auto& [b0, v0] = list[i - 1];
            const auto& [b1, v1] = list[i];
            if (beat >= b1) continue;
            const double part = (beat - b0) / std::max(b1 - b0, 1e-9);
            return geometric ? v0 * std::pow(v1 / v0, part) : v0 + (v1 - v0) * part;
        }
        return list.back().second;
    };
}

Song::Song(std::string id, std::string title, double bpm, std::string key)
    : mId(std::move(id)), mTitle(std::move(title)), mKey(std::move(key)), mBpm(bpm) {}

int Song::section(const std::string& name, const std::string& kind, int bars) {
    mSections.push_back({name, kind, mBars, bars});
    mBars += bars;
    return mBars - bars;
}

void Song::rhythm(int from, int to, const std::string& pattern, const std::string& name, const Hit& hit) {
    std::string steps;
    for (char c : pattern) if (c != ' ' && c != '|') steps += c;
    if (steps.empty() || steps.size() % 16) throw std::runtime_error("motif incomplet : " + pattern);
    const int count = (to - from) * 16;
    for (int i = 0; i < count; ++i) {
        const char c = steps[static_cast<std::size_t>(i) % steps.size()];
        const double velocity = c == 'x' ? 1.0 : c == 'o' ? 0.62 : c == '-' ? 0.32 : 0.0;
        if (velocity <= 0.0) continue;
        const double beat = from * 4 + i * 0.25 + (i % 2 ? swing * 0.25 : 0.0);
        hit(seconds(beat), velocity);
        if (!name.empty()) note(name, beat, velocity);
    }
}

void Song::melody(int from, int to, const std::string& line, double stepBeats, double gate, const Play& play, const std::string& name) {
    const auto steps = parseLine(line);
    const double length = steps.back().at * stepBeats;
    double previous = -1.0;
    for (double start = from * 4; start < to * 4 - 1e-6; start += length)
        for (const auto& step : steps) {
            if (step.midi <= 0) continue;
            const bool late = stepBeats == 0.25 && step.at % 2;
            const double beat = start + step.at * stepBeats + (late ? swing * 0.25 : 0.0);
            if (beat >= to * 4 - 1e-6) continue;
            const double held = std::min((step.length - 1 + gate) * stepBeats, to * 4 - beat);
            play(seconds(beat), seconds(held), step.midi, step.velocity, previous);
            if (!name.empty()) note(name, beat, step.velocity);
            previous = step.midi;
        }
}

void Song::chords(int from, int to, const std::string& progression, double barsEach, const PlayChord& play) {
    std::vector<std::vector<double>> list;
    std::istringstream in(progression);
    for (std::string part; std::getline(in, part, '|');) list.push_back(parseChord(part));
    int index = 0;
    for (double bar = from; bar < to - 1e-6; bar += barsEach, ++index)
        play(seconds(bar * 4), seconds(std::min(barsEach, to - bar) * 4), list[static_cast<std::size_t>(index) % list.size()], index);
}

std::vector<double> Song::times(const std::string& name) const {
    std::vector<double> out;
    if (const auto it = mScore.find(name); it != mScore.end()) for (const auto& [beat, velocity] : it->second) out.push_back(seconds(beat));
    return out;
}

void Song::room(const std::string& stem, double secs, double size, double dampHz, double preDelay) { mRooms[stem] = {secs, size, dampHz, preDelay}; }

void Song::Track::mix(double lufs, double room) {
    const double now = loudness(audio);
    if (now < -69.0) throw std::runtime_error("piste muette dans " + mSong.mId + " / " + mStem);
    const auto g = static_cast<float>(decibels(lufs - now));
    auto& stem = mSong.mStems.try_emplace(mStem, audio.size()).first->second;
    auto& send = mSong.mSends.try_emplace(mStem, audio.size()).first->second;
    const auto wet = static_cast<float>(room);
    for (std::size_t i = 0; i < audio.size(); ++i) {
        stem.l[i] += audio.l[i] * g; stem.r[i] += audio.r[i] * g;
        send.l[i] += audio.l[i] * g * wet; send.r[i] += audio.r[i] * g * wet;
    }
    audio = Stereo();
}

namespace {

void writeWav(const std::filesystem::path& path, const Stereo& s) {
    std::ofstream out(path, std::ios::binary);
    const auto put = [&](auto value) { out.write(reinterpret_cast<const char*>(&value), sizeof value); };
    const auto bytes = static_cast<std::uint32_t>(s.size() * 8);
    out.write("RIFF", 4); put(bytes + 36); out.write("WAVEfmt ", 8); put(std::uint32_t(16));
    put(std::uint16_t(3)); put(std::uint16_t(2)); put(std::uint32_t(kRate)); put(std::uint32_t(kRate * 8)); put(std::uint16_t(8)); put(std::uint16_t(32));
    out.write("data", 4); put(bytes);
    std::vector<float> both(s.size() * 2);
    for (std::size_t i = 0; i < s.size(); ++i) { both[i * 2] = s.l[i]; both[i * 2 + 1] = s.r[i]; }
    out.write(reinterpret_cast<const char*>(both.data()), static_cast<std::streamsize>(bytes));
    if (!out) throw std::runtime_error("écriture impossible : " + path.string());
}

} // namespace

double Song::write(const std::string& folder) {
    namespace fs = std::filesystem;
    fs::create_directories(folder);
    Stereo mix(length());
    for (auto& [name, stem] : mStems) {
        const Room room = mRooms.count(name) ? mRooms[name] : Room{};
        auto& send = mSends[name];
        for (const Hush& hush : mHushes) {
            if (std::find(hush.stems.begin(), hush.stems.end(), name) == hush.stems.end()) continue;
            const double from = seconds(hush.from) * kRate, to = seconds(hush.to) * kRate, out = 0.012 * kRate, in = 0.002 * kRate;
            for (auto i = static_cast<std::size_t>(from); i < std::min(stem.size(), static_cast<std::size_t>(to)); ++i) {
                const double at = static_cast<double>(i);
                const auto left = static_cast<float>(std::max({0.0, 1.0 - (at - from) / out, 1.0 - (to - at) / in}));
                for (Stereo* s : {&stem, &send}) { s->l[i] *= left; s->r[i] *= left; }
            }
        }
        reverb(send, room.seconds, room.size, room.damp, room.preDelay, 1.0, 220);
        for (std::size_t i = 0; i < stem.size(); ++i) { stem.l[i] += send.l[i]; stem.r[i] += send.r[i]; }
        send = Stereo();
        // Même couleur sur toutes les pistes : grave net, présence, air.
        Biquad clean, warm, presence, air;
        clean.highPass(27);
        warm.peak(210, 0.7, -1.8);
        presence.highShelf(1700, 2.2);
        air.highShelf(6500, 1.8);
        for (const Biquad& filter : {clean, warm, presence, air}) equalize(stem, filter);
        for (std::size_t i = 0; i < stem.size(); ++i) { mix.l[i] += stem.l[i]; mix.r[i] += stem.r[i]; }
    }
    // Le même gain, à chaque instant, sur toutes les pistes : leur somme reste le mixage.
    std::vector<float> level(mix.size(), 1.0f);
    const auto fadeOut = static_cast<std::size_t>(std::min(tail * 0.6, 2.0) * kRate), fadeIn = static_cast<std::size_t>(0.0005 * kRate);
    double push = 0.0, result = 0.0;
    for (int pass = 0; pass < 6; ++pass) {
        Stereo loud = mix;
        const auto g = static_cast<float>(decibels(push));
        for (std::size_t i = 0; i < loud.size(); ++i) { loud.l[i] *= g; loud.r[i] *= g; }
        level = limiterGain(loud, decibels(-1.6), 0.004, 0.09);
        for (std::size_t i = 0; i < level.size(); ++i) {
            // La fenêtre du limiteur regarde devant : le gain est déjà en place quand la crête arrive.
            level[i] *= g;
            if (i < fadeIn) level[i] *= static_cast<float>(i) / static_cast<float>(fadeIn);
            if (i + fadeOut > level.size()) level[i] *= static_cast<float>(std::pow(static_cast<double>(level.size() - i) / static_cast<double>(fadeOut), 1.5));
            loud.l[i] = mix.l[i] * level[i]; loud.r[i] = mix.r[i] * level[i];
        }
        result = loudness(loud);
        if (std::abs(result - target) < 0.05) break;
        push += target - result;
    }
    const auto apply = [&](Stereo& s) { for (std::size_t i = 0; i < s.size(); ++i) { s.l[i] *= level[i]; s.r[i] *= level[i]; } };
    apply(mix);
    const fs::path base = fs::path(folder);
    writeWav(base / (mId + ".wav"), mix);
    for (auto& [name, stem] : mStems) { apply(stem); writeWav(base / (mId + "." + name + ".wav"), stem); }
    double peak = 0.0;
    for (std::size_t i = 0; i < mix.size(); ++i) peak = std::max({peak, std::abs(static_cast<double>(mix.l[i])), std::abs(static_cast<double>(mix.r[i]))});

    std::ofstream out(base / (mId + ".json"), std::ios::binary);
    out << std::setprecision(10) << "{\n  \"title\": \"" << mTitle << "\",\n  \"bpm\": " << mBpm << ",\n  \"key\": \"" << mKey
        << "\",\n  \"beats_per_bar\": 4,\n  \"first_beat_s\": 0.0,\n  \"bars\": " << mBars << ",\n  \"duration_s\": " << static_cast<double>(length()) / kRate << ",\n  \"stems\": [";
    const char* comma = "";
    for (const auto& [name, stem] : mStems) { out << comma << '"' << name << '"'; comma = ", "; }
    out << "],\n  \"sections\": [";
    comma = "\n";
    for (const auto& s : mSections) {
        out << comma << "    { \"name\": \"" << s.name << "\", \"kind\": \"" << s.kind << "\", \"bar\": " << s.start << ", \"bars\": " << s.bars << " }";
        comma = ",\n";
    }
    out << "\n  ],\n  \"events\": {";
    comma = "\n";
    for (auto& [name, list] : mScore) {
        std::sort(list.begin(), list.end());
        out << comma << "    \"" << name << "\": [";
        const char* inner = "";
        for (const auto& [beat, velocity] : list) { out << inner << '[' << std::round(beat * 1000) / 1000 << ", " << std::round(std::min(velocity, 1.0) * 100) / 100 << ']'; inner = ", "; }
        out << ']';
        comma = ",\n";
    }
    out << "\n  }\n}\n";
    std::printf("%-12s %5.1f BPM  %3d mesures  %6.1f s  %6.2f LUFS  crête %5.2f dB  gain %+5.1f dB\n", mId.c_str(), mBpm, mBars,
                static_cast<double>(length()) / kRate, result, 20 * std::log10(peak), push);
    return result;
}

} // namespace music
