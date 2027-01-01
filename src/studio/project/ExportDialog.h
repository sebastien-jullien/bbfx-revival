#pragma once

#include "ShowExporter.h"

#include <string>

namespace bbfx {

class StudioEngine;

/// Fenêtre d'export : quelle partie du show, en vidéo ou en images, à quelle taille.
class ExportDialog {
public:
    explicit ExportDialog(ShowExporter& exporter) : mExporter(exporter) {}

    /// Ouvre la fenêtre, avec un nom daté neuf.
    void open();
    /// Pour exporter une prise.
    void open(std::shared_ptr<const Take> take);
    /// Montre l'avancement d'un export lancé ailleurs.
    void follow() { mOpen = mStarted = true; }
    void render(StudioEngine& engine);
    /// Ce qui est écrit dans la case du fichier ou du dossier.
    const std::string& getTarget() const { return mTarget; }
    /// Battement où finit le show : sa partition, ou son morceau s'il est plus long. Zéro sans l'un ni l'autre.
    static double showEnd();

private:
    enum class Part { Playhead, Whole, Section, Bars, Take };
    /// L'export décrit par la fenêtre.
    ShowExporter::Job job() const;
    void renderSettings(StudioEngine& engine);
    std::string freshTarget() const;

    ShowExporter& mExporter;
    bool mOpen = false, mStarted = false;
    bool mRefused = false;      // le dernier départ a échoué : sa raison est montrée
    bool mEncoder = false;      // ffmpeg est là, cherché à l'ouverture
    bool mListOpen = false;     // une liste est dépliée : Échap la referme, pas la fenêtre
    bool mVideo = true, mLoop = false;
    int mWidth = 1920, mHeight = 1080, mFps = 60;
    Part mPart = Part::Playhead;
    int mSeconds = 30, mFirstBar = 1, mLastBar = 8;
    std::string mSection, mTarget;
    std::shared_ptr<const Take> mTake;
};

} // namespace bbfx
