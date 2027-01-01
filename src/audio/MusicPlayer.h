#pragma once

#include "AudioClip.h"

#include <SDL3/SDL_audio.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

union SDL_Event;

namespace bbfx {

/// Lecteur du morceau. La carte son est l'horloge : `getPosition()` rend l'instant entendu.
///
/// La sortie reste ouverte tant qu'un morceau est chargé et reçoit du silence en pause : lancer,
/// arrêter ou déplacer la lecture est immédiat, et une image longue ne coupe pas le son.
class MusicPlayer {
public:
    MusicPlayer() = default;
    ~MusicPlayer();
    MusicPlayer(const MusicPlayer&) = delete;
    MusicPlayer& operator=(const MusicPlayer&) = delete;

    /// Remplace le morceau ; nul pour le retirer. La lecture s'arrête au début.
    void setClip(std::shared_ptr<const AudioClip> clip);
    const std::shared_ptr<const AudioClip>& getClip() const { return mClip; }

    void play();
    void pause();
    /// Vrai entre play() et pause(), et tant que la fin n'est pas atteinte.
    bool isPlaying() const { return mPlaying; }
    void seek(double seconds);
    /// Arrivée à l'instant `leave`, la lecture continue à `land`, sans blanc ni claquement. Un
    /// retour en arrière se répète (boucle), un saut en avant n'a lieu qu'une fois. `leave`
    /// négatif : aucun saut.
    void setJump(double leave, double land);

    /// Position entendue, en secondes. À appeler une fois par image.
    double getPosition();
    /// Le saut demandé a été entendu, d'après le dernier getPosition().
    bool hasJumped() const { return mJumped; }

    /// Retard ajouté à la main, en millisecondes, de -200 à 200 (OBJ-360-104) : positif quand
    /// l'image doit attendre une sono ou un projecteur lent.
    void setLatency(float milliseconds);
    float getLatency() const { return mLatency; }
    /// Retard estimé de la sortie, en millisecondes.
    float getOutputLatency() const { return static_cast<float>(mOutputLatency * 1000.0); }
    /// Ce qui est déjà parti vers l'oreille, en secondes : retard de la sortie et réglage Délai.
    double getLead() const { return std::max(0.0, mOutputLatency + mLatency * 0.001); }

    void setVolume(float volume);
    float getVolume() const { return mVolume; }
    void setMuted(bool muted);

    /// Sorties de ce PC. Un nom vide désigne celle de Windows.
    static std::vector<std::string> devices();
    void setDevice(const std::string& name);
    const std::string& getDevice() const { return mDevice; }
    /// À donner à chaque évènement du PC : une sortie branchée ou débranchée fait rouvrir la bonne.
    void noteEvent(const SDL_Event& event);
    bool isOpen() const { return mStream != nullptr; }
    /// Ferme la sortie. Le morceau reste chargé ; il ne s'entend plus jusqu'à la prochaine ouverture.
    void close();
    /// Pourquoi la sortie n'a pas pu s'ouvrir ; vide si tout va bien. Le temps avance quand même.
    const std::string& getError() const { return mError; }

    /// Échantillons demandés par la sortie depuis son ouverture (contrôle des coupures).
    std::int64_t getSent();

private:
    /// Suite de la lecture à partir d'un échantillon envoyé : quelle partie du morceau il porte.
    struct Span {
        std::int64_t sentAt = 0;
        double frame = 0.0;          ///< position dans le morceau à cet échantillon
        bool playing = false;
        double leave = -1.0, land = 0.0;
        double tail = 0.0;           ///< ce qui se jouait juste avant, pendant que le volume descend
        /// `since` : échantillons depuis le saut, ou -1 ; `over` : fin du morceau, sans retour prévu après elle.
        struct Place { double frame; double since; bool over; };
        Place at(double sent, double end) const;
    };

    static void SDLCALL feed(void* self, SDL_AudioStream* stream, int additional, int total);
    void write(float* out, int frames);          // fil du son
    void open();
    void reopen();                               // même place, même lecture, sur la sortie du moment
    void begin(double frame, bool playing);      // nouvelle suite, à partir du prochain échantillon
    double heard();                              // échantillons entendus, lissés

    std::shared_ptr<const AudioClip> mClip;
    SDL_AudioStream* mStream = nullptr;
    std::string mDevice, mError;
    std::string mOpened;                         // sortie choisie, si c'est bien elle qui joue
    SDL_AudioDeviceID mOpenedId = 0;
    double mOutputLatency = 0.0;                 // secondes
    float mLatency = 0.0f;
    float mVolume = 1.0f;
    bool mMuted = false;
    bool mPlaying = false;
    double mLeave = -1.0, mLand = 0.0;           // en échantillons
    bool mJumped = false;

    // Partagé avec le fil du son, sous le verrou du flux SDL, tenu quelques nanosecondes.
    Span mNow, mBefore;
    std::int64_t mSent = 0;                      // échantillons remis à la sortie
    std::int64_t mBlockStart = 0;                // premier du dernier bloc remis
    std::uint64_t mBlockTime = 0;                // et l'heure où il a été remis, en nanosecondes
    float mGain = 0.0f, mTargetGain = 1.0f;      // le volume glisse, sans claquement

    // Lissage de la position : l'horloge du PC entre deux blocs, recalée sur la carte son.
    double mSmoothed = 0.0;
    std::uint64_t mSmoothedTime = 0;
    bool mSettled = false;
};

} // namespace bbfx
