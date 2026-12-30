#include "TheoraSeekMap.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <thread>

namespace bbfx {

void TheoraSeekMap::addFrame(std::int64_t fileOffset, float start, bool keyframe) {
    if (keyframe) mKeyframes.push_back(size());
    mEntries.push_back({fileOffset, start});
}

int TheoraSeekMap::keyframeBefore(int index) const {
    const auto next = std::upper_bound(mKeyframes.begin(), mKeyframes.end(), index);
    return next == mKeyframes.begin() ? 0 : *std::prev(next);
}

int TheoraSeekMap::keyframesBeforeInPage(int keyframe) const {
    const auto page = at(keyframe).fileOffset;
    return static_cast<int>(std::count_if(mKeyframes.begin(), mKeyframes.end(),
                                          [&](int k) { return k < keyframe && at(k).fileOffset == page; }));
}

void TheoraSeekMap::finish(float duration, float frameRate) {
    mDuration = duration;
    const auto later = [](const SeekEntry& a, const SeekEntry& b) { return a.start >= b.start; };
    if (empty() || (duration > mEntries.back().start &&
                    std::adjacent_find(mEntries.begin(), mEntries.end(), later) == mEntries.end())) return;
    // Heures inexploitables (vidéos inversées par `theora_reverse`) : cadence régulière.
    for (int i = 0; i < size(); ++i) mEntries[i].start = i / frameRate;
    mDuration = size() / frameRate;
}

int TheoraSeekMap::frameAt(double seconds) const {
    const auto next = std::upper_bound(mEntries.begin(), mEntries.end(), seconds,
                                       [](double t, const SeekEntry& e) { return t < e.start; });
    return std::max(0, static_cast<int>(next - mEntries.begin()) - 1);
}

double TheoraSeekMap::startOf(int index) const {
    return index < size() ? at(index).start : mDuration;
}

bool TheoraSeekMap::serialize(const std::string& filepath, std::size_t sourceFileSize) const {
    // Plusieurs fils ouvrent la même vidéo : la table n'apparaît qu'une fois entière.
    std::ostringstream unique;
    unique << filepath << "." << std::this_thread::get_id();
    std::ofstream out(unique.str());
    out.precision(9);
    out << "v4 " << sourceFileSize << " " << mDuration << "\n" << mEntries.size() << "\n";
    for (const auto& e : mEntries) out << e.fileOffset << " " << e.start << "\n";
    out << mKeyframes.size() << "\n";
    for (int k : mKeyframes) out << k << "\n";
    out.close();
    std::error_code failed;
    if (out) std::filesystem::rename(unique.str(), filepath, failed);
    if (out && !failed) return true;
    std::filesystem::remove(unique.str(), failed);
    return false;
}

bool TheoraSeekMap::deserialize(const std::string& filepath, std::size_t sourceFileSize) {
    std::ifstream in(filepath);
    std::string version;
    std::size_t fileSize = 0, count = 0;
    TheoraSeekMap map;
    // Autre version du format, ou vidéo remplacée depuis : la table se refait.
    if (!(in >> version >> fileSize >> map.mDuration >> count) || version != "v4" || fileSize != sourceFileSize || count > fileSize) return false;
    map.mEntries.resize(count);
    for (auto& e : map.mEntries) in >> e.fileOffset >> e.start;
    if (!(in >> count) || count > map.mEntries.size()) return false;
    map.mKeyframes.resize(count);
    for (int& k : map.mKeyframes) in >> k;
    if (!in || std::any_of(map.mKeyframes.begin(), map.mKeyframes.end(), [&](int k) { return k < 0 || k >= map.size(); })) return false;
    *this = std::move(map);
    return true;
}

std::string TheoraSeekMap::cacheFilename(const std::string& videoFilename) {
    std::string safeName = videoFilename;
    std::replace_if(safeName.begin(), safeName.end(), [](char c) { return c == '/' || c == '\\' || c == ':'; }, '_');
    return (std::filesystem::temp_directory_path() / ("bbfx_seekmap_" + safeName + ".dat")).string();
}

} // namespace bbfx
