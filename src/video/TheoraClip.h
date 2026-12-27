#pragma once

#include "TheoraBlitter.h"
#include "TheoraReader.h"
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace bbfx {

/// Lecteur vidéo. La position appartient à l'appelant : `frameUpdate` l'avance du temps écoulé et
/// demande l'image correspondante. Un fil la décode, la recopie hors de la mémoire du décodeur,
/// puis dort jusqu'à la demande suivante : en pause, il ne fait rien.
class TheoraClip {
public:
    /// `instanceTag` distingue les textures de deux lecteurs du même fichier.
    explicit TheoraClip(const std::string& filename, const std::string& instanceTag = "");
    virtual ~TheoraClip();

    void play();
    void pause();
    void stop();
    /// À appeler une fois par image affichée.
    void frameUpdate(float dt);

    /// Position en secondes, toujours comptée depuis le début de la vidéo à l'endroit.
    void setTime(float seconds);
    float getTime() const { return static_cast<float>(mTime); }
    float getDuration() const { return mReader->getDuration(); }

    bool isPlaying() const { return mPlaying; }
    /// Vrai si le dernier `frameUpdate` a montré une nouvelle image.
    bool isFrameReady() const { return mFresh; }
    void setLoop(bool loop) { mLoop = loop; }
    bool isLooping() const { return mLoop; }
    void setTargetSpeed(float speed) { mSpeed = speed; }
    float getTargetSpeed() const { return mSpeed; }

    /// Vidéo jumelle dont les images sont rangées dans l'ordre inverse : elle permet de jouer à
    /// l'envers sans redécoder depuis chaque image clé (outil `theora_reverse`).
    void loadReverseStream(const std::string& reverseFilename);
    /// Change de sens sur l'image affichée. Sans vidéo jumelle, ne fait rien.
    void setReverse(bool reverse);
    bool isReversed() const { return mReversed; }

    const std::string& getMaterialName() const { return mBlitter->getMaterialName(); }
    const std::string& getTextureName() const { return mBlitter->getTextureName(); }
    int getWidth() const { return mReader->getWidth(); }
    int getHeight() const { return mReader->getHeight(); }

    int getTotalFrameCount() const { return mReader->getTotalFrameCount(); }
    /// Image à l'écran (-1 avant la première), et image où en est la lecture.
    int getShownFrame() const { return mShownFrame; }
    int getCurrentFrame() const { return mReader->frameAt(mTime); }
    /// Images décodées depuis l'ouverture.
    int getDecodedCount() const;

    /// Pendant un export, chaque image affichée attend l'image vidéo qui lui revient.
    static void setSynchronous(bool on) { sSynchronous = on; }

private:
    /// Demande faite au fil de décodage. `jump` change à chaque saut : une image demandée avant
    /// lui n'est plus montrée après.
    struct Order {
        int frame = -1;
        bool reversed = false;
        unsigned jump = 0;
        bool operator==(const Order&) const = default;
    };
    struct Image {
        Order order;
        std::vector<std::uint8_t> pixels;
        bool readable = false;
        bool fresh = false;
    };

    void advance(double seconds);
    void request();
    void show();
    void decode(std::stop_token stop);
    bool read(const Order& order, std::vector<std::uint8_t>& pixels);

    std::unique_ptr<TheoraReader> mReader;
    std::unique_ptr<TheoraReader> mReverseReader;
    std::unique_ptr<TheoraBlitter> mBlitter;

    // Fil principal seulement
    double mTime = 0.0;
    float mSpeed = 1.0f;
    bool mPlaying = false;
    bool mLoop = false;
    bool mReversed = false;
    bool mHeld = true;          ///< la position attend que l'image d'arrivée d'un saut soit à l'écran
    bool mPlaced = false;       ///< position donnée par `setTime` : elle n'avance pas à cette image
    bool mFresh = false;
    unsigned mJump = 0;
    int mShownFrame = -1;
    std::vector<std::uint8_t> mPixels;
    static bool sSynchronous;

    // Partagé avec le fil de décodage
    mutable std::mutex mMutex;
    std::condition_variable_any mWake, mDone;
    Order mOrder;
    Image mReady;
    int mDecoded = 0;

    std::jthread mThread;       ///< en dernier : il s'arrête avant que le reste disparaisse
};

} // namespace bbfx
