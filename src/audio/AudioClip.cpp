#include "AudioClip.h"
#include "../core/Language.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>

#pragma warning(push, 0)
#pragma warning(disable : 4701)      // relevé par le générateur de code dans stb_vorbis : /external ne le couvre pas
#define DR_WAV_IMPLEMENTATION
#define DR_FLAC_IMPLEMENTATION
#define DR_MP3_IMPLEMENTATION
#include <dr_flac.h>
#include <dr_mp3.h>
#include <dr_wav.h>
#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#include <stb_vorbis.c>
#undef L
#undef C
#undef R
#pragma warning(pop)

namespace bbfx {

namespace {

std::vector<unsigned char> readFile(const std::string& path) {
    const std::filesystem::path place(reinterpret_cast<const char8_t*>(path.c_str()));
    std::ifstream file(place, std::ios::binary | std::ios::ate);
    // Linux ouvre un dossier comme un fichier, et lui donne une taille immense.
    std::error_code ec;
    if (!file || !std::filesystem::is_regular_file(place, ec)) throw std::runtime_error(trWith("cannot open {}", path));
    std::vector<unsigned char> bytes(static_cast<std::size_t>(file.tellg()));
    file.seekg(0);
    file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    return bytes;
}

/// Ramène tout fichier à deux voies : mono copié des deux côtés, voies en trop réparties.
void toStereo(AudioClip& clip, const std::int16_t* source, std::int64_t frames, unsigned channels) {
    clip.samples.resize(static_cast<std::size_t>(frames) * 2);
    if (channels == 2) {
        std::copy_n(source, clip.samples.size(), clip.samples.begin());
        return;
    }
    for (std::int64_t i = 0; i < frames; ++i) {
        for (unsigned side = 0; side < 2; ++side) {
            int sum = 0, count = 0;
            for (unsigned c = channels == 1 ? 0 : side; c < channels; c += 2, ++count) sum += source[i * channels + c];
            clip.samples[static_cast<std::size_t>(i) * 2 + side] = static_cast<std::int16_t>(sum / std::max(1, count));
        }
    }
}

template <class Free>
void take(AudioClip& clip, std::int16_t* data, std::int64_t frames, unsigned channels, unsigned rate, Free release) {
    const std::unique_ptr<std::int16_t, Free> owned(data, release);
    if (!data || frames <= 0 || channels == 0 || rate == 0) throw std::runtime_error(tr("no sound could be read"));
    clip.sampleRate = static_cast<int>(rate);
    toStereo(clip, data, frames, channels);
}

} // namespace

AudioClip AudioClip::read(const std::string& path) {
    const auto bytes = readFile(path);
    // Une étiquette ID3 précède parfois un FLAC : le format se lit derrière elle.
    const auto size7 = [&](std::size_t at) { return static_cast<std::size_t>(bytes[at] & 0x7F); };
    const std::size_t tag = bytes.size() >= 10 && std::memcmp(bytes.data(), "ID3", 3) == 0
        ? 10 + ((size7(6) << 21) | (size7(7) << 14) | (size7(8) << 7) | size7(9)) : 0;
    const auto starts = [&](const char* mark, std::size_t at = 0) {
        return bytes.size() >= at + 4 && std::memcmp(bytes.data() + at, mark, 4) == 0;
    };
    AudioClip clip;
    clip.path = path;
    unsigned channels = 0, rate = 0;
    try {
        if ((starts("RIFF") || starts("RF64")) && starts("WAVE", 8)) {
            drwav_uint64 frames = 0;
            auto* data = drwav_open_memory_and_read_pcm_frames_s16(bytes.data(), bytes.size(), &channels, &rate, &frames, nullptr);
            take(clip, data, static_cast<std::int64_t>(frames), channels, rate, [](std::int16_t* p) { drwav_free(p, nullptr); });
        } else if (starts("fLaC", tag)) {
            drflac_uint64 frames = 0;
            auto* data = drflac_open_memory_and_read_pcm_frames_s16(bytes.data(), bytes.size(), &channels, &rate, &frames, nullptr);
            take(clip, data, static_cast<std::int64_t>(frames), channels, rate, [](std::int16_t* p) { drflac_free(p, nullptr); });
        } else if (starts("OggS")) {
            int ch = 0, hz = 0;
            short* data = nullptr;
            const int frames = stb_vorbis_decode_memory(bytes.data(), static_cast<int>(bytes.size()), &ch, &hz, &data);
            take(clip, data, frames, static_cast<unsigned>(ch), static_cast<unsigned>(hz), [](std::int16_t* p) { std::free(p); });
        } else if (starts("ID3\x03") || starts("ID3\x04") || starts("ID3\x02") || (bytes.size() > 2 && bytes[0] == 0xFF && (bytes[1] & 0xE0) == 0xE0)) {
            drmp3_config config{};
            drmp3_uint64 frames = 0;
            auto* data = drmp3_open_memory_and_read_pcm_frames_s16(bytes.data(), bytes.size(), &config, &frames, nullptr);
            take(clip, data, static_cast<std::int64_t>(frames), config.channels, config.sampleRate, [](std::int16_t* p) { drmp3_free(p, nullptr); });
        } else {
            throw std::runtime_error(tr("unknown sound format (WAV, FLAC, MP3 and Ogg Vorbis are read)"));
        }
    } catch (const std::exception& e) {
        throw std::runtime_error(path + ": " + e.what());
    }
    return clip;
}

bool AudioClip::isKnown(const std::string& path) {
    const auto dot = path.rfind('.');
    if (dot == std::string::npos) return false;
    std::string extension = path.substr(dot + 1);
    std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    for (const char* known : {"wav", "flac", "mp3", "ogg", "oga"})
        if (extension == known) return true;
    return false;
}

std::vector<float> AudioClip::monoBefore(double seconds, int count) const {
    std::vector<float> out(static_cast<std::size_t>(std::max(0, count)), 0.0f);
    const auto end = static_cast<std::int64_t>(std::llround(seconds * sampleRate));
    for (int i = 0; i < count; ++i) {
        const std::int64_t frame = end - count + i;
        if (frame < 0 || frame >= frames()) continue;
        const auto at = static_cast<std::size_t>(frame) * 2;
        out[static_cast<std::size_t>(i)] = (samples[at] + samples[at + 1]) / 65536.0f;
    }
    return out;
}

std::vector<float> AudioClip::mono() const {
    std::vector<float> out(static_cast<std::size_t>(frames()));
    for (std::size_t i = 0; i < out.size(); ++i) out[i] = (samples[i * 2] + samples[i * 2 + 1]) / 65536.0f;
    return out;
}

void AudioClip::writeWav(const std::string& target, const std::vector<std::pair<double, double>>& pieces) const {
    std::vector<std::int16_t> part;
    double end = 0.0;           // le reste d'arrondi d'un morceau ne s'ajoute pas au suivant
    for (const auto& [from, to] : pieces) {
        const auto first = static_cast<std::int64_t>(std::llround(from * sampleRate));
        const auto start = static_cast<std::int64_t>(part.size() / 2);
        end += to - from;
        const auto count = std::max<std::int64_t>(0, static_cast<std::int64_t>(std::llround(end * sampleRate)) - start);
        part.resize(static_cast<std::size_t>(start + count) * 2, 0);
        for (std::int64_t i = 0; i < count; ++i) {
            const std::int64_t frame = first + i;
            if (frame < 0 || frame >= frames()) continue;
            std::copy_n(samples.begin() + frame * 2, 2, part.begin() + (start + i) * 2);
        }
    }
    std::ofstream file(std::filesystem::path(reinterpret_cast<const char8_t*>(target.c_str())), std::ios::binary);
    const auto put = [&](std::uint32_t value, int bytes) { file.write(reinterpret_cast<const char*>(&value), bytes); };
    const auto size = static_cast<std::uint32_t>(part.size() * 2);
    file << "RIFF"; put(36 + size, 4); file << "WAVEfmt "; put(16, 4); put(1, 2); put(2, 2);
    put(static_cast<std::uint32_t>(sampleRate), 4); put(static_cast<std::uint32_t>(sampleRate) * 4, 4); put(4, 2); put(16, 2);
    file << "data"; put(size, 4);
    file.write(reinterpret_cast<const char*>(part.data()), size);
    if (!file) throw std::runtime_error(trWith("cannot write {}", target));
}

} // namespace bbfx
