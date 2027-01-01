#pragma once

#include <condition_variable>
#include <cstdint>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace bbfx {

/// Écrit un fichier MP4 (H.264 et AAC) par `ffmpeg`, image après image (OBJ-360-140).
///
/// Les images passent par un fil à part : ffmpeg compresse pendant que l'image suivante se
/// calcule. Tant que `finish` n'a pas réussi, le fichier porte un autre nom.
class VideoEncoder {
public:
    struct Format {
        int width = 1920, height = 1080, fps = 60;
        std::string sound;          ///< fichier WAV, ou vide
    };

    VideoEncoder() = default;
    ~VideoEncoder() { cancel(); }
    VideoEncoder(const VideoEncoder&) = delete;
    VideoEncoder& operator=(const VideoEncoder&) = delete;

    /// Chemin de `ffmpeg` : à côté du programme, dans PATH ou à ses places habituelles. Vide s'il
    /// n'est pas installé.
    static std::string findFFmpeg();

    /// Lève une exception si l'encodage ne peut pas commencer.
    void start(const std::string& target, const Format& format);
    /// Une image, en rouge, vert, bleu sur huit bits. Lève une exception si ffmpeg s'est arrêté.
    void add(std::vector<unsigned char> image);
    /// Attend la fin et donne au fichier son nom. Lève une exception, avec la raison, en cas d'échec.
    void finish();
    /// Arrête et ne laisse rien.
    void cancel();
    bool isOpen() const { return mProcess != 0; }

private:
    void writeLoop();
    int closeProcess(bool kill);
    std::string reason() const;

    std::string mTarget, mPart, mLog;
    std::uintptr_t mProcess = 0, mPipe = 0;
    std::uintptr_t mJob = 0;            ///< Windows : ffmpeg et ce qu'il lance, arrêtés ensemble
    std::thread mWriter;
    std::mutex mMutex;
    std::condition_variable mChanged;
    std::deque<std::vector<unsigned char>> mQueue;
    bool mEnd = false, mBroken = false;
};

} // namespace bbfx
