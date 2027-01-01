#pragma once

#include <algorithm>
#include <functional>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace bbfx {

/// Tempo vu par les plugins (`bbfx.tempo.*`).
///
/// Le tempo et le battement sont ceux de RootTimeNode ; rien n'est gardé ici. `Source` dit si une
/// horloge MIDI les conduit. `AUDIO` vaut `MANUAL` : le tempo entendu par un BeatDetectorNode est suivi dans les deux cas.
///
/// Une fonction est appelée au prochain battement, à la prochaine mesure (4 battements) ou à chaque
/// subdivision, dans update(), sur le fil principal.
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

    /// Appelle les fonctions dont le moment est passé pendant l'image, boucles et sauts compris. Une fois par
    /// image, aussitôt après Transport::advance : une fonction donnée par un nœud attend ainsi l'image suivante.
    void update();

    // Chaque inscription rend sa poignée, à donner à `off`.
    using Callback = std::function<void()>;
    int onNextBeat(Callback cb) { return add(1.0, true, std::move(cb)); }
    int onNextBar(Callback cb) { return add(0.25, true, std::move(cb)); }
    int onSubdivision(int n, Callback cb) { return add(std::max(1, n), false, std::move(cb)); }
    void off(int handle);
    /// Oublie toutes les fonctions données, avant la fermeture de Lua.
    void clear();

private:
    TempoManager() = default;
    TempoManager(const TempoManager&) = delete;
    TempoManager& operator=(const TempoManager&) = delete;

    int add(double rate, bool once, Callback cb);
    struct Pending {
        int      handle;
        double   rate;         // appels par battement
        bool     once;
        Callback cb;
    };

    mutable std::mutex mMutex;
    Source mSource     = Source::MANUAL;
    int    mNextHandle = 1;
    std::vector<Pending> mPending;
};

} // namespace bbfx
