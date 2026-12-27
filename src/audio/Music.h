#pragma once

#include "MusicPlayer.h"
#include "TrackMap.h"

#include <nlohmann/json_fwd.hpp>

#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace bbfx {

class AudioCapture;
class RootTimeNode;

/// Le morceau du projet : son fichier, sa carte et sa lecture.
///
/// Le fichier est lu et analysé dans un fil à part ; la carte est gardée d'une séance à l'autre
/// (OBJ-360-110). Pendant la lecture, l'horloge de BBFx suit la carte son (OBJ-360-103).
class Music {
public:
    static Music& instance();

    // ── Le morceau ──
    /// Charge un fichier. Rend la main aussitôt : `isLoading()` puis `isReady()`.
    void load(const std::string& path);
    void unload();
    bool isLoading() const { return mLoading; }
    /// Le morceau peut être joué. Sa carte arrive un peu après la première fois.
    bool isReady() const { return mPlayer.getClip() != nullptr; }
    bool isAnalyzed() const { return mAnalyzed; }
    /// Avancement de l'analyse, de 0 à 1.
    float getProgress() const { return mProgress.load(std::memory_order_relaxed); }
    /// Chemin demandé, même si le fichier manque ; vide sans morceau.
    const std::string& getPath() const { return mPath; }
    const std::string& getError() const { return mError; }
    const std::string& getHash() const { return mHash; }
    MusicPlayer& getPlayer() { return mPlayer; }
    const MusicPlayer& getPlayer() const { return mPlayer; }
    const std::shared_ptr<const AudioClip>& getClip() const { return mPlayer.getClip(); }

    /// Le projet écoute le micro (spectacle en direct) ; un morceau qui joue passe avant lui.
    void setLive(bool on);
    bool isLive() const { return mLive; }
    /// Pourquoi le micro ne s'entend pas ; vide si tout va bien.
    std::string getLiveError() const;

    // ── Sa carte ──
    const TrackMap& getMap() const { return mMap; }
    /// Grille corrigée à la main : tempo, et premier temps en secondes (OBJ-360-114).
    void setGrid(double bpm, double firstBeat);
    /// Double (2) ou divise (0,5) le tempo ; le premier temps reste en place.
    void scaleTempo(double factor) { setGrid(mMap.bpm * factor, mMap.firstBeat); }
    /// Compteur qui avance à chaque changement de morceau ou de carte.
    unsigned getRevision() const { return mRevision; }

    // ── À chaque image ──
    /// Fait avancer l'horloge : elle suit le morceau quand il joue, le PC sinon.
    void drive(RootTimeNode& time, bool running);
    /// L'horloge vient d'ailleurs : le morceau se tait, sa carte continue de nourrir l'image.
    void mirror(const RootTimeNode& time, bool running);
    /// Arrivée au battement `leave`, la lecture continue à `land` ; `leave` négatif : aucun saut.
    /// Le son le fait de lui-même, l'horloge le suit (Transport).
    void setJump(double leave, double land);
    /// Instant du morceau au battement affiché, en secondes, lecture en cours ou non.
    double getSeconds() const { return mSeconds; }
    /// Le morceau s'entend en ce moment (ou s'exporte).
    bool isSounding() const { return mSounding; }

    /// Le projet garde le fichier, son empreinte, le retard, le volume et la grille corrigée.
    nlohmann::json toJson() const;
    void fromJson(const nlohmann::json& j);
    /// Attend la fin de la lecture et de l'analyse (export, tests).
    void waitReady();

private:
    struct Loaded {
        std::shared_ptr<const AudioClip> clip;
        std::string hash, error;
        TrackMap map;
        bool analyzed = false;
    };

    Music() = default;
    void poll();                        // reprend ce que le fil a fini
    static std::string mapFile(const std::string& hash);

    MusicPlayer mPlayer;
    TrackMap mMap;
    std::string mPath, mHash, mError;
    bool mLive = false;
    std::shared_ptr<AudioCapture> mMicrophone;  // tenu tant que le projet écoute le micro
    bool mLoading = false, mAnalyzed = false;
    unsigned mRevision = 0;
    double mSeconds = 0.0;
    double mLeave = -1.0, mLand = 0.0;
    bool mSounding = false;
    double mGridBpm = 0.0, mGridFirst = 0.0;    // grille corrigée, reposée sur la carte de l'analyse
    unsigned mSeeks = 0, mDrivenRevision = 0;

    std::mutex mMutex;                          // garde mResults
    std::vector<Loaded> mResults;
    std::atomic<float> mProgress{0.0f};
    std::atomic<bool> mCancel{false};
    std::thread mWorker;
    void stopWorker();

public:
    ~Music();
};

} // namespace bbfx
