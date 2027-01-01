#pragma once

#include "DmxTape.h"

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace bbfx::light {

/// Écrit un DmxTape pendant qu'un show arrive, un fichier à la fois. `hear` compare et note, au fil de réception ; le disque a
/// le sien : ni l'écoute ni l'image ne l'attendent. Le fichier ne prend son nom qu'une fois fini ; d'ici là, il se termine par
/// « .part.bbfx-dmx », et se relit aussi si le PC s'arrête.
class DmxRecorder {
public:
    ~DmxRecorder() { close(); }

    /// Faux si un autre est en cours, ou si le fichier ne peut pas être créé. `startedAt` : secondes du morceau ou du projet.
    bool start(const std::filesystem::path& file, double startedAt);
    /// Le reste s'écrit tout seul ; n'attend pas.
    void stop();
    /// Finit, et attend que tout soit sur le disque.
    void close();
    bool isRecording() const { return mRecording; }
    /// Ce qu'un univers vaut maintenant ; nul : plus personne ne l'envoie. `now` : l'heure d'arrivée, à l'horloge de SDL.
    void hear(const DmxTape::Key& key, const Universe* values, double now);

    struct State {
        enum class Step { idle, recording, finishing, kept, empty, failed } step = Step::idle;
        double startedAt = 0.0, seconds = 0.0;
        std::size_t universes = 0;
        std::uint64_t changes = 0, bytes = 0;
        double cost = 0.0;                                      ///< millisecondes passées à comparer et à noter, en tout
        std::string file, error;                                ///< `error` en anglais ; traduite quand on la montre
    };
    State getState() const;

private:
    using Bytes = std::vector<std::uint8_t>;
    void finish();
    void run(std::ofstream out);

    std::map<DmxTape::Key, DmxTape::Page> mPages;               // dernières valeurs notées ; au fil de réception
    std::vector<std::pair<int, int>> mRuns;

    mutable std::mutex mGuard;                                  // ce qui suit
    std::condition_variable mWake;
    State mState;
    Bytes mPending;
    std::filesystem::path mFile, mDraft;
    double mFrom = 0.0;
    std::uint64_t mLast = 0;                                    // microsecondes depuis le départ
    bool mOver = false;
    std::atomic<bool> mRecording = false;
    std::thread mThread;
};

} // namespace bbfx::light
