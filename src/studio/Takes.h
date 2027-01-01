#pragma once

#include "StageState.h"
#include "../core/AutomationData.h"
#include "../core/Transport.h"
#include "../record/Take.h"

#include <functional>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace bbfx {

class AnimationNode;
class AnimationPort;
class PerformanceModePanel;
class TimelinePanel;

/// Enregistre ce qu'une personne fait pendant un spectacle, et le rejoue à l'identique
/// (OBJ-360-720 à 722).
///
/// Enregistrer, c'est comparer les commandes d'une image à l'autre : un geste compte, qu'il vienne de la
/// souris, du clavier, du MIDI, d'une manette ou d'un autre PC. Ce que le show fait de lui-même (partition,
/// pistes, accords de la timeline) n'est pas un geste : il le refera à la relecture.
class Takes {
public:
    /// Vrai si une piste de la timeline conduit cette entrée.
    bool isAutomated(const PortRef& port) const;
    Takes(PerformanceModePanel& stage, TimelinePanel& timeline) : mStage(stage), mTimeline(timeline) {}
    ~Takes() { release(); }

    // ── Enregistrer ──
    bool record(const std::string& file);
    /// Faux si le fichier n'est pas entier sur le disque.
    bool finishRecording();
    bool isRecording() const { return mWriter.isOpen(); }
    void refuseWriting() { mWriter.refuse(); }      ///< comme un disque plein (essais)
    /// PANIC : un geste qui ne se voit pas tout entier dans les commandes.
    void notePanic(bool all);

    // ── Rejouer ──
    /// Remet l'état de départ et rejoue. La lecture en cours y va.
    void play(Take take);
    void stop();
    bool isPlaying() const { return mReplaying; }
    const Take& getTake() const { return mTake; }
    /// Secondes jouées ou enregistrées.
    double getTime() const { return mClock; }
    /// Nœuds que la prise commande et que ce projet n'a pas.
    const std::set<std::string>& getMissing() const { return mMissing; }
    /// Une touche d'une prise de la 3.5.
    std::function<void(int key)> onKey;
    std::function<void(bool all)> onPanic;
    std::function<void()> onEnd;

    // ── À chaque image, dans cet ordre (StudioApp::playFrame) ──
    /// Avant que la lecture avance.
    void prepare();
    /// Les commandes changées depuis l'image précédente sont des gestes. `moved` : position choisie à la main.
    void listen(const std::optional<Transport::Step>& step, bool moved, double seconds);
    /// La partition vient de se placer : l'état de départ de la prise passe après elle.
    void restage();
    /// Rejoue ce que l'image a atteint.
    void replay(const std::optional<Transport::Step>& step, double seconds);
    /// Un nœud change de nom : la suite de la prise le suit.
    void renameNode(const std::string& from, const std::string& to);
    /// Ce que le show vient de faire de lui-même n'est pas un geste.
    void absorb();

    // ── Rendre modifiable ──
    struct Tracks {
        std::vector<AutomationLane> lanes;
        std::vector<TriggerEvent> events;
        std::vector<std::string> notes;     ///< ce qui ne devient pas une piste
        bool any = false;                   ///< quelque chose est devenu une piste ou une action
    };
    /// Les gestes d'une prise en pistes et en actions, ajoutés à ceux du projet.
    static Tracks toTracks(const Take& take, const AutomationData& project);

private:
    void compare(double beat);
    void write(Take::Gesture gesture, double beat);
    void apply(const Take::Gesture& gesture, double now);
    AnimationNode* give(const PortRef& output, float value);
    void release();

    PerformanceModePanel& mStage;
    TimelinePanel& mTimeline;

    // Enregistrement
    TakeWriter mWriter;
    std::unordered_map<const AnimationPort*, float> mKnown;
    StageState mKnownStage;
    unsigned mKnownShot = 0;
    std::uint64_t mKnownLight = 0;
    float mKnownTempo = 0.0f;
    std::string mKnownSound;
    double mNextSound = 0.0;

    // Relecture
    Take mTake;
    std::size_t mNext = 0;
    bool mReplaying = false, mAtStart = false;
    unsigned mSeeks = 0;
    std::set<std::string> mMissing;

    // Les deux
    double mClock = 0.0, mBeat = 0.0;
    bool mRuns = false;         // la lecture tourne
};

} // namespace bbfx
