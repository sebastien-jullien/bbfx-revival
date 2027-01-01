#include "Music.h"
#include "AudioCapture.h"

#include "../core/LeftRunning.h"
#include "../core/PrimitiveNodes.h"
#include "../core/Sha256.h"
#include "../core/UserPaths.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <thread>
#include <utility>

namespace bbfx {

Music& Music::instance() {
    static Music music;
    return music;
}

Music::Music() : mWork(std::make_shared<Work>()) {}

Music::~Music() { mWork->cancel = true; }

void Music::stopWorker() {
    mWork->cancel = true;
    mWork = std::make_shared<Work>();
    leaveRunning(mWorker);
}

std::string Music::mapFile(const std::string& hash) {
    const auto folder = UserPaths::settingsFile("music");
    std::error_code ignored;
    std::filesystem::create_directories(folder, ignored);
    return (folder / (hash + ".json")).string();
}

/// La carte de ce fichier ; rien s'il manque ou ne se lit pas.
static std::optional<TrackMap> readMap(const std::string& path) {
    std::ifstream file(path);
    if (!file) return std::nullopt;
    try {
        return TrackMap::fromJson(nlohmann::json::parse(file));
    } catch (const std::exception& e) {
        std::cerr << "[music] " << path << " ignored: " << e.what() << std::endl;
        return std::nullopt;
    }
}

// ── Le morceau ──────────────────────────────────────────────────────────────

void Music::load(const std::string& path) {
    unload();
    mPath = path;
    if (path.empty()) return;
    mLoading = true;
    mWorker = std::async(std::launch::async, [work = mWork, path] {
        const auto give = [&work](Loaded&& result) {
            const std::lock_guard lock(work->mutex);
            work->results.push_back(std::move(result));
        };
        Loaded result;
        try {
            const auto clip = std::make_shared<AudioClip>(AudioClip::read(path));
            if (work->cancel) return;
            result.clip = clip;
            result.hash = Sha256::hashFile(path);
            if (work->cancel) return;
            // La carte livrée avec un morceau est exacte : seule une correction faite ici passe avant.
            auto known = readMap(mapFile(result.hash));
            // Les premières cartes d'un morceau au-dessus de 44,1 kHz annoncent des coups qui n'existent pas : on refait l'analyse.
            if (known && !known->corrected && known->analysis < 2 && clip->sampleRate > 44100) known.reset();
            const auto beside = known && known->corrected ? std::nullopt : readMap(std::filesystem::path(path).replace_extension(".map.json").string());
            if (const auto& map = beside ? beside : known) {
                result.map = *map;
                result.analyzed = true;
            }
            if (!result.analyzed) {
                give(Loaded(result));       // on peut déjà écouter
                result.map = analyzeTrack(clip->mono(), clip->sampleRate, &work->progress, &work->cancel);
                if (work->cancel) return;
                result.analyzed = true;
                UserPaths::writeWhole(mapFile(result.hash), result.map.toJson().dump());
            }
        } catch (const std::exception& e) {
            result.error = e.what();
        }
        give(std::move(result));
    });
}

void Music::unload() {
    stopWorker();
    mPlayer.setClip(nullptr);
    mMap = mHeard = {};
    mPath.clear();
    mHash.clear();
    mError.clear();
    mLoading = mAnalyzed = false;
    mGridBpm = mGridFirst = 0.0;
    mSeconds = 0.0;
    mSounding = false;
    ++mRevision;
}

void Music::reset() {
    setLive(false);
    unload();
    mPlayer.setVolume(1.0f);
    mPlayer.setLatency(0.0f);
}

void Music::setLive(bool on) {
    mLive = on;
    mMicrophone = on ? AudioCapture::shared() : nullptr;
}

std::string Music::getLiveError() const { return mMicrophone ? mMicrophone->getError() : std::string(); }

void Music::poll() {
    std::vector<Loaded> results;
    {
        const std::lock_guard lock(mWork->mutex);
        results.swap(mWork->results);
    }
    for (auto& result : results) {
        ++mRevision;
        if (!result.error.empty()) {
            mError = result.error;
            mLoading = false;
            std::cerr << "[music] " << mError << std::endl;
            continue;
        }
        if (!mPlayer.getClip()) mPlayer.setClip(result.clip);
        mHash = result.hash;
        mHeard = std::move(result.map);
        mAnalyzed = result.analyzed;
        mLoading = !mAnalyzed;
        if (!mAnalyzed) {
            mHeard.duration = result.clip->duration();
            if (auto* time = RootTimeNode::instance()) mHeard.bpm = time->getBPM();   // en attendant l'analyse
        }
        regrid();
    }
}

void Music::waitReady() {
    while (mLoading) {
        poll();
        if (mLoading) std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}

// Toute correction repart de la carte de l'analyse : l'annuler rend exactement celle d'avant.
void Music::regrid() {
    mMap = mHeard;
    if (mGridBpm > 0.0) {
        mMap.setTempo(mGridBpm);
        mMap.firstBeat = mGridFirst;
        mMap.corrected = true;
    }
    ++mRevision;
}

void Music::putGrid(const Grid& grid) {
    if (!isReady()) return;
    mGridBpm = grid.bpm;
    mGridFirst = grid.first;
    regrid();
}

void Music::setGrid(double bpm, double firstBeat) {
    if (bpm >= 20.0 && bpm <= 400.0) putGrid({bpm, firstBeat});
}

// ── Lecture ─────────────────────────────────────────────────────────────────

void Music::setJump(double leave, double land) {
    if (leave == mLeave && land == mLand) return;
    mLeave = leave;
    mLand = land;
    if (isReady()) mPlayer.setJump(leave < 0.0 ? -1.0 : mMap.secondsAt(leave), mMap.secondsAt(land));
}

void Music::drive(RootTimeNode& time, bool running) {
    poll();
    mSounding = false;
    if (!isReady()) {
        running ? time.update() : time.idle();
        return;
    }
    const bool newMap = mDrivenRevision != mRevision;
    if (newMap) {
        mDrivenRevision = mRevision;
        if (mLeave >= 0.0) mPlayer.setJump(mMap.secondsAt(mLeave), mMap.secondsAt(mLand));
    }
    // Avec un morceau, le tempo est le sien. Le corriger, c'est corriger sa grille.
    time.setBPM(static_cast<float>(mMap.bpm));

    const double target = mMap.secondsAt(time.getExactBeat());
    const bool inside = target >= 0.0 && target < mMap.duration - 0.01;
    if (time.getFixedStep() > 0.0f) {       // export : l'image avance d'un pas exact, sans le son
        mPlayer.pause();
        running ? time.update() : time.idle();
        mSeconds = mMap.secondsAt(time.getExactBeat());
        mSounding = running && inside;
        return;
    }
    if (time.getSeeks() != mSeeks || (running && !mPlayer.isPlaying() && inside)) {
        mSeeks = time.getSeeks();
        mPlayer.seek(target);
    }
    if (running && inside) mPlayer.play();
    else if (!running) mPlayer.pause();

    const double position = mPlayer.getPosition();
    if (!running) time.idle();
    else if (!mPlayer.isPlaying()) time.update();
    else {
        const double now = time.getExactBeat();
        double beat = mMap.beatAt(position);
        // Le son a passé le saut ; l'horloge le fera à partir du temps continu.
        if (mLeave >= 0.0 && now < mLeave && mPlayer.hasJumped() && (mLand > mLeave || beat < now - (mLeave - mLand) / 2))
            beat = mLeave + (beat - mLand);
        if (newMap) time.seekToBeat(static_cast<float>(beat)), mSeeks = time.getSeeks();
        else time.follow(std::max(beat, now));
        mSounding = position < mMap.duration;       // au-delà, une boucle plus longue que le morceau tourne en silence
    }
    mSeconds = mMap.secondsAt(time.getExactBeat());
}

void Music::mirror(const RootTimeNode& time, bool running) {
    poll();
    mPlayer.pause();
    mSounding = false;
    if (!isReady()) return;
    // Comme dans drive : un lecteur neuf ne connaît pas encore la boucle.
    if (std::exchange(mDrivenRevision, mRevision) != mRevision && mLeave >= 0.0)
        mPlayer.setJump(mMap.secondsAt(mLeave), mMap.secondsAt(mLand));
    mSeconds = mMap.secondsAt(time.getExactBeat());
    mSounding = running && mSeconds >= 0.0 && mSeconds < mMap.duration - 0.01;
}

// ── Projet ──────────────────────────────────────────────────────────────────

nlohmann::json Music::toJson() const {
    if (mPath.empty()) return mLive ? nlohmann::json{{"live", true}} : nlohmann::json();
    nlohmann::json j = {{"path", mPath}, {"sha256", mHash}, {"latency_ms", mPlayer.getLatency()}, {"volume", mPlayer.getVolume()}};
    if (mLive) j["live"] = true;
    if (mGridBpm > 0.0) j["grid"] = {{"bpm", mGridBpm}, {"first_beat_s", mGridFirst}};
    return j;
}

void Music::fromJson(const nlohmann::json& j) {
    setLive(j.is_object() && j.value("live", false));
    if (!j.is_object() || !j.contains("path")) {
        unload();
        return;
    }
    load(j.value("path", ""));
    mHash = j.value("sha256", "");
    mPlayer.setLatency(j.value("latency_ms", 0.0f));
    mPlayer.setVolume(j.value("volume", 1.0f));
    if (const auto grid = j.find("grid"); grid != j.end() && grid->is_object()) {
        mGridBpm = grid->value("bpm", 0.0);
        mGridFirst = grid->value("first_beat_s", 0.0);
    }
}

} // namespace bbfx
