#pragma once

#include "../bbfx.h"
#include "../core/AnimationNode.h"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include <atomic>

struct SDL_AudioStream;
union SDL_Event;

// Forward declare SDLCALL for the callback signature
#ifndef SDLCALL
#ifdef _WIN32
#define SDLCALL __cdecl
#else
#define SDLCALL
#endif
#endif

namespace bbfx {

/// Audio capture via SDL3_audio.
/// Opens a recording device (microphone), mono float32, and stores samples
/// in a thread-safe ring buffer accessible from the main thread.
class AudioCapture {
public:
    /// `bufferSize` est porté à la puissance de deux suivante, de 256 à 8192 : l'analyse du spectre en a besoin.
    AudioCapture(int sampleRate = 44100, int bufferSize = 2048);
    ~AudioCapture();

    /// Capture commune à tous les nœuds audio du Studio, ouverte à la première
    /// demande. Le micro se libère avec le dernier nœud qui la tient (OBJ-353-121).
    static std::shared_ptr<AudioCapture> shared();
    /// La capture commune si quelqu'un la tient ; nulle sinon, sans ouvrir le micro.
    static std::shared_ptr<AudioCapture> open();
    /// À donner à chaque évènement du PC : un micro branché après coup se met à servir. (Un micro débranché puis
    /// rebranché reprend tout seul.)
    static void noteEvent(const SDL_Event& event);

    /// Rend faux si aucun micro n'est utilisable ; `getError()` dit pourquoi.
    bool start();
    const std::string& getError() const { return mError; }
    void stop();
    bool isRunning() const { return mRunning.load(); }

    /// Copie les derniers échantillons s'il en est arrivé depuis `seen`, que chaque lecteur
    /// garde pour lui : plusieurs nœuds peuvent lire le même micro.
    bool poll(std::vector<float>& out, std::uint64_t& seen);
    /// Ajoute des échantillons. Un seul fil écrit à la fois : celui du micro, ou les tests
    /// une fois la capture arrêtée.
    void write(const float* samples, int count);

    /// Échantillons reçus depuis le début.
    std::uint64_t getReceived() const { return mWritten.load(std::memory_order_acquire); }

    int getSampleRate() const { return mSampleRate; }
    int getBufferSize() const { return mBufferSize; }

private:
    static void SDLCALL audioCallback(void* userdata, SDL_AudioStream* stream,
                                       int additional_amount, int total_amount);

    int mSampleRate;
    int mBufferSize;
    SDL_AudioStream* mStream = nullptr;
    std::atomic<bool> mRunning{false};

    // Anneau à un seul écrivain. Le fil du micro n'attend jamais : il pose ses échantillons
    // puis avance `mWritten`. L'anneau est assez long pour qu'il ne rattrape pas une lecture.
    static constexpr int kBlocksKept = 8;
    int mCapacity;
    std::unique_ptr<std::atomic<float>[]> mRing;
    std::atomic<std::uint64_t> mWritten{0};   ///< échantillons reçus depuis le début
    std::string mError;
};

/// Nœud de capture : lit à chaque image le micro, ou le morceau du projet (réglage `source`).
/// Sorties : `audio` (à relier à un analyseur ou à un spectrogramme) et
/// `samples_ready` (1 quand de nouveaux échantillons sont arrivés).
class AudioCaptureNode : public AnimationNode {
public:
    /// Le micro commun, ouvert seulement tant que le nœud l'écoute.
    explicit AudioCaptureNode(const string& name);
    /// La capture vit au moins aussi longtemps que le nœud.
    AudioCaptureNode(const string& name, std::shared_ptr<AudioCapture> capture);
    ~AudioCaptureNode() override = default;

    void update() override;
    std::string getTypeName() const override { return "AudioCaptureNode"; }

    /// Access the latest sample buffer (for downstream nodes like AudioAnalyzer)
    const std::vector<float>& getSamples() const { return mSamples; }
    bool hasFreshData() const { return mFreshData; }
    /// Numéro du dernier bloc reçu : un lecteur sait s'il l'a déjà traité.
    uint64_t getSerial() const { return mSerial; }
    /// Vrai tant que des échantillons arrivent (faux sans micro, ou micro débranché).
    bool isReceiving() const;
    int getSampleRate() const { return mRate; }

private:
    std::shared_ptr<AudioCapture> mCapture;
    std::vector<float> mSamples;
    std::uint64_t mSeen = 0;     ///< repère de lecture dans la capture
    bool mFreshData = false;
    uint64_t mSerial = 0;
    uint64_t mLastDataTick = 0;
    ParamSpec mSpec;
    double mHeard = -1.0;        ///< dernier instant du morceau rendu
    bool mShared = false;        ///< le micro commun, que le nœud prend et rend lui-même
    bool mSilent = false;        ///< le silence d'un export a été rendu
    int mRate = 44100;           ///< taux des derniers échantillons
    bool readMusic();
    bool readMicrophone();
};

} // namespace bbfx
