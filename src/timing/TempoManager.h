#pragma once

#include <functional>
#include <mutex>
#include <string>
#include <vector>

namespace bbfx {

/// Tempo vu par les plugins (`bbfx.tempo.*`).
///
/// Le tempo et le battement sont ceux de RootTimeNode ; rien n'est gardé ici. `Source`
/// note seulement qui le plugin veut suivre.
///
/// Callbacks are scheduled on "next beat", "next bar" (4 beats), or
/// "every Nth subdivision" and fire during update() (main-thread only).
class TempoManager {
public:
    enum class Source { AUDIO, MIDI_CLOCK, MANUAL };
    static const char* sourceName(Source s);
    static Source      sourceFromString(const std::string& s);

    static TempoManager& instance();

    void  setSource(Source s);
    Source getSource() const;

    /// Change le tempo du logiciel, comme la saisie dans la timeline.
    void  setManualBPM(float bpm);
    float getBPM() const;

    // Battements depuis le départ. `getBeatPhase()` va de 0 à 1 ; `getBeat()` n'est pas
    // borné (pour les mesures : `math.floor(beat/4)`).
    float getBeat()       const;
    float getBeatPhase()  const;

    /// Call once per frame from the engine update loop — computes the
    /// beat increment and fires any due callbacks.
    void update();

    // Callback registration — returns an integer handle.
    using Callback = std::function<void()>;
    int onNextBeat(Callback cb);
    int onNextBar (Callback cb);
    int onSubdivision(int n, Callback cb);
    void off(int handle);

private:
    TempoManager() = default;
    TempoManager(const TempoManager&) = delete;
    TempoManager& operator=(const TempoManager&) = delete;

    struct Pending {
        int     handle;
        float   fireAtBeat;   // < 0 means always-fire (subdivision)
        int     subdivision;   // 0 = one-shot
        Callback cb;
    };

    mutable std::mutex mMutex;
    Source mSource     = Source::MANUAL;
    float  mLastBeat   = 0.0f;
    int    mNextHandle = 1;
    std::vector<Pending> mPending;
};

} // namespace bbfx
