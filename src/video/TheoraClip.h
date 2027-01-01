#pragma once

#include "TheoraBlitter.h"
#include "TheoraReader.h"
#include <array>
#include <atomic>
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
    /// Une vidéo lue, avec son index et sa première image. Ne touche pas à la carte graphique.
    struct Opened {
        std::unique_ptr<TheoraReader> reader;
        VideoPlanes first;
        bool readable = false;
    };
    /// Se fait dans n'importe quel fil ; lève si la vidéo ne peut pas être lue.
    static Opened openFile(const std::string& filename);

    /// `instanceTag` distingue les textures de deux lecteurs du même fichier.
    explicit TheoraClip(const std::string& filename, const std::string& instanceTag = "");
    explicit TheoraClip(Opened opened, const std::string& instanceTag = "");
    virtual ~TheoraClip();

    void play();
    void pause();
    void stop();
    /// Reprend sans revenir au début.
    void resume() { mPlaying = true; }
    /// À appeler une fois par image affichée.
    void frameUpdate(float dt);

    /// Position en secondes, toujours comptée depuis le début de la vidéo à l'endroit.
    void setTime(float seconds);
    float getTime() const { return static_cast<float>(mTime); }
    /// Position imposée à chaque image par l'appelant (vidéo calée sur la musique) : la lecture suit,
    /// sans attendre l'image d'arrivée comme après un saut.
    void place(double seconds, bool backwards);
    float getDuration() const { return mReader->getDuration(); }
    const std::string& getFilename() const { return mReader->getFilename(); }

    bool isPlaying() const { return mPlaying; }
    /// Vrai si le dernier `frameUpdate` a montré une nouvelle image.
    bool isFrameReady() const { return mFresh; }
    void setLoop(bool loop) { mLoop = loop; }
    bool isLooping() const { return mLoop; }
    /// Arrivée au bout, la vidéo repart dans l'autre sens au lieu de reprendre du début.
    void setBounce(bool bounce) { mBounce = bounce; }
    void setTargetSpeed(float speed) { mSpeed = speed; }
    float getTargetSpeed() const { return mSpeed; }

    /// Vidéo jumelle dont les images sont rangées dans l'ordre inverse. Elle n'est plus nécessaire :
    /// sans elle, les images d'avant sont décodées à l'avance.
    void loadReverseStream(const std::string& reverseFilename);
    /// La même, déjà ouverte ; nulle : la retire. Lève si sa taille diffère.
    void setTwin(std::unique_ptr<TheoraReader> twin);
    /// Change de sens sur l'image affichée.
    void setReverse(bool reverse);
    bool isReversed() const { return mReversed; }

    const std::string& getMaterialName() const { return mBlitter->getMaterialName(); }
    const std::string& getTextureName() const { return mBlitter->getTextureName(); }
    int getWidth() const { return mReader->getWidth(); }
    int getHeight() const { return mReader->getHeight(); }
    /// Couleur moyenne de l'image à l'écran, de 0 à 1.
    const std::array<float, 3>& getMeanColor() const { return mMean; }

    int getTotalFrameCount() const { return mReader->getTotalFrameCount(); }
    /// Image à l'écran (-1 avant la première), et image où en est la lecture.
    int getShownFrame() const { return mShownFrame; }
    int getCurrentFrame() const { return mReader->frameAt(mTime); }
    /// Images décodées depuis l'ouverture.
    int getDecodedCount() const;

    /// Pendant un export, chaque image affichée attend l'image vidéo qui lui revient.
    static void setSynchronous(bool on) { sSynchronous = on; }
    /// Essais : la prochaine image demandée met ce temps de plus à venir.
    static void slowNext(int milliseconds) { sSlow = milliseconds; }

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
        VideoPlanes planes;
        std::array<float, 3> mean{};
        bool readable = false;
        bool fresh = false;
    };

    void advance(double seconds);
    void request();
    void show();
    void decode(std::stop_token stop);
    bool read(const Order& order, Image& image);

    /// Images gardées pour la lecture à l'envers. Le décodeur ne sait qu'avancer : il prépare une
    /// suite d'images pendant que la précédente est montrée.
    struct Run { int first = 0, last = -1; std::vector<VideoPlanes> frames; bool has(int frame) const { return frame >= first && frame < first + static_cast<int>(frames.size()); } };
    bool readBackwards(int frame, Image& image);
    void startRun(Run& run, int last) const;
    /// Décode une image de plus de cette suite ; faux quand elle est complète.
    bool growRun(Run& run);

    std::unique_ptr<TheoraReader> mReader;
    std::unique_ptr<TheoraReader> mReverseReader;
    std::unique_ptr<TheoraBlitter> mBlitter;

    // Fil principal seulement
    double mTime = 0.0;
    float mSpeed = 1.0f;
    bool mPlaying = false;
    bool mLoop = false;
    bool mBounce = false;
    bool mReversed = false;
    bool mHeld = true;          ///< la position attend que l'image d'arrivée d'un saut soit à l'écran
    bool mPlaced = false;       ///< position donnée par `setTime` : elle n'avance pas à cette image
    bool mFresh = false;
    unsigned mJump = 0;
    int mShownFrame = -1;
    VideoPlanes mPlanes;
    std::array<float, 3> mMean{};
    static bool sSynchronous;
    static std::atomic<int> sSlow;

    // Partagé avec le fil de décodage
    mutable std::mutex mMutex;
    std::condition_variable_any mWake, mDone;
    Order mOrder;
    Image mReady;
    int mDecoded = 0;

    Run mRun, mNextRun;         ///< fil de décodage seulement

    std::jthread mThread;       ///< en dernier : il s'arrête avant que le reste disparaisse
};

} // namespace bbfx
