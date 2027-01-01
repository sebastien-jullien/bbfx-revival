#pragma once

#include "../../record/Take.h"
#include "../../record/VideoEncoder.h"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace bbfx {

class StudioEngine;

/// Exporte une partie du show en vidéo avec sa musique, ou en images PNG et en fichier son.
///
/// Le temps avance d'un pas exact, l'inverse de la cadence : le résultat est à la bonne vitesse
/// même si le PC met plus longtemps que prévu à calculer chaque image. L'image n montre le
/// spectacle n pas après le début, et le son part du même instant (OBJ-360-141).
class ShowExporter {
public:
    struct Job {
        std::string target;             ///< fichier `.mp4`, ou dossier d'images
        bool video = true;
        int width = 1920, height = 1080, fps = 60;
        double from = 0.0, to = 32.0;   ///< battements
        bool loop = false;              ///< la fin rejoint le début sans raccord visible
        std::shared_ptr<const Take> take{};     ///< rejoue cette prise, d'un bout à l'autre
    };

    /// Rend false, avec la raison dans `getError`, si l'export est impossible.
    bool start(StudioEngine& engine, const Job& job);
    ~ShowExporter();
    /// À appeler une fois l'image rendue.
    void captureFrame(StudioEngine& engine);
    /// Arrête en route : une vidéo inachevée disparaît, les images déjà écrites restent.
    void stop(StudioEngine& engine);

    bool isExporting() const { return mExporting; }
    /// Images écrites, et à écrire.
    int getFrameCount() const { return mWritten; }
    int getTotal() const { return mTotal; }
    /// Secondes restantes, d'après la vitesse tenue jusqu'ici.
    double getRemaining() const;
    const std::string& getError() const { return mError; }
    const Job& getJob() const { return mJob; }
    /// Fichier son écrit à côté des images ; vide sans morceau.
    const std::string& getSoundFile() const { return mSound; }

    /// Avant une boucle ou une prise, le temps court vers son début alors que la partition reste à cet instant :
    /// la scène de la boucle est déjà là.
    std::optional<double> getHeldBeat() const { return isLeadIn() && (mJob.loop || mJob.take) ? std::optional(mJob.from) : std::nullopt; }
    /// L'export joue les battements qui précèdent la première image écrite.
    bool isLeadIn() const { return mExporting && mLeadIn > 0; }

    /// Appelé au début (true) et à la fin (false) d'un export.
    void setStateCallback(std::function<void(bool)> callback) { mOnState = std::move(callback); }
    /// Une prise à exporter commence.
    std::function<void(const Take&)> onTake;

private:
    void finish(StudioEngine& engine);
    void close(StudioEngine& engine);
    void write(StudioEngine& engine, std::vector<unsigned char> image);

    Job mJob;
    VideoEncoder mEncoder;
    bool mExporting = false;
    int mWritten = 0, mTotal = 0;
    int mLeadIn = 0;                                    // images jouées avant la première écrite
    std::vector<std::vector<unsigned char>> mBefore;    // celles qui précèdent le début d'une boucle
    double mReturn = 0.0;                               // tête de lecture à remettre en place
    double mStarted = 0.0;                              // horloge du PC, à la première image écrite
    std::string mError, mSound;
    std::function<void(bool)> mOnState;
};

} // namespace bbfx
