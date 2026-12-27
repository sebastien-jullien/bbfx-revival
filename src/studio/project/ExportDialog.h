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
    void render(StudioEngine& engine);

private:
    enum class Part { Playhead, Whole, Section, Bars, Take };
    /// L'export décrit par la fenêtre.
    ShowExporter::Job job() const;
    void renderSettings(StudioEngine& engine);
    std::string freshTarget() const;

    ShowExporter& mExporter;
    bool mOpen = false, mStarted = false;
    bool mVideo = true, mLoop = false;
    int mWidth = 1920, mHeight = 1080, mFps = 60;
    Part mPart = Part::Playhead;
    int mSeconds = 30, mFirstBar = 1, mLastBar = 8;
    std::string mSection, mTarget;
    std::shared_ptr<const Take> mTake;
};

} // namespace bbfx
