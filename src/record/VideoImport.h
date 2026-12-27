#pragma once

#include <atomic>
#include <functional>
#include <future>
#include <memory>
#include <string>
#include <vector>

namespace bbfx {

/// Convertit en arrière-plan les vidéos ordinaires (MP4, MOV, WebM…) pour BBFx, par `ffmpeg` : une
/// vidéo Ogg Theora aux images clés rapprochées, donc prête pour les sauts et la marche arrière, et
/// le son à côté, dans un fichier `.ogg` du même nom (OBJ-360-326).
class VideoImport {
public:
    using Ready = std::function<void(const std::string& video)>;

    static VideoImport& instance();
    ~VideoImport();

    /// Vidéos de l'utilisateur : `Documents\BBFx\videos`.
    static std::string folder();
    /// Vidéos livrées et vidéos de l'utilisateur, chemins complets pour ces dernières.
    static std::vector<std::string> list();
    /// Une vidéo que BBFx lit telle quelle : l'extension `.ogv`, ou un `.ogg` qui contient des images.
    static bool isReady(const std::string& path);
    /// Une vidéo à convertir d'abord.
    static bool isForeign(const std::string& path);

    /// Met la conversion en file. Lève une exception si `ffmpeg` manque.
    void add(const std::string& path, Ready ready);
    /// À chaque image : fait suivre les conversions finies.
    void update();
    bool isBusy() const { return mJob != nullptr || !mWaiting.empty(); }
    /// Avancement de la conversion en cours, de 0 à 1.
    float getProgress() const { return mJob ? mJob->progress.load() : 0.0f; }
    std::string getCurrent() const;

private:
    struct Job {
        std::string source, video, sound;
        Ready ready;
        std::atomic<bool> stop{false};
        std::atomic<float> progress{0.0f};
        std::future<std::string> done;      ///< raison de l'échec, vide si tout va bien
    };
    static std::string convert(Job& job);
    void next();

    std::vector<std::unique_ptr<Job>> mWaiting;
    std::unique_ptr<Job> mJob;
};

} // namespace bbfx
