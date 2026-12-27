#pragma once
#include <functional>
#include <string>

namespace bbfx { class StudioEngine; }

namespace bbfx {

/// Exporte le spectacle en suite d'images PNG, à partir de la tête de lecture.
///
/// Pendant l'export le temps avance d'un pas fixe, l'inverse de la cadence : le résultat est à la
/// bonne vitesse même si le PC met plus longtemps que prévu à calculer chaque image.
class ExportDialog {
public:
    struct Settings {
        int width = 1920;
        int height = 1080;
        int fps = 60;
        int seconds = 30;
        std::string folder;
    };

    /// Ouvre la fenêtre, avec un dossier daté neuf.
    void open();
    void render(StudioEngine& engine);

    /// Lance un export. Rend false, avec la raison dans `getError`, s'il est impossible.
    bool start(StudioEngine& engine, const Settings& settings);
    /// À appeler une fois l'image rendue : l'enregistre si un export est en cours.
    void captureFrame(StudioEngine& engine);
    void stop(StudioEngine& engine);

    bool isExporting() const { return mExporting; }
    int getFrameCount() const { return mCaptured; }
    const std::string& getError() const { return mError; }
    const Settings& getSettings() const { return mSettings; }

    /// Appelé au début (true) et à la fin (false) d'un export.
    void setStateCallback(std::function<void(bool)> callback) { mOnState = std::move(callback); }

private:
    Settings mSettings;
    bool mOpen = false;
    bool mExporting = false;
    bool mFinished = false;    // le résultat est à l'écran
    int mCaptured = 0;
    int mTotal = 0;
    std::string mError;
    std::function<void(bool)> mOnState;
};

} // namespace bbfx
