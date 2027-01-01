#include "ShowExporter.h"
#include "../../core/Language.h"
#include "../StudioEngine.h"
#include "../../audio/Music.h"
#include "../../core/PrimitiveNodes.h"
#include "../../core/Transport.h"

#include <OgreDataStream.h>
#include <OgreImage.h>
#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace bbfx {

namespace fs = std::filesystem;

// Le temps que les particules et les traînées prennent leur régime, en battements.
static constexpr double kLeadBeats = 16.0;
// Fin d'une boucle fondue avec ce qui précède son début : assez court pour ne pas se voir.
static constexpr double kSeamSeconds = 0.5;
static constexpr std::size_t kSeamBytes = std::size_t{600} << 20;

static double clock() { return static_cast<double>(SDL_GetTicksNS()) * 1e-9; }

ShowExporter::~ShowExporter() {
    if (!mExporting || !mJob.video) return;
    mEncoder.cancel();              // ffmpeg tient le fichier son jusque-là
    std::error_code ec;
    if (!mSound.empty()) fs::remove(mSound, ec);
}

bool ShowExporter::start(StudioEngine& engine, const Job& job) {
    if (mExporting) return false;
    auto* time = RootTimeNode::instance();
    mJob = job;
    // Les vidéos H.264 ont une largeur et une hauteur paires.
    mJob.width = std::clamp(mJob.width, 64, 7680) & ~1;
    mJob.height = std::clamp(mJob.height, 64, 4320) & ~1;
    mJob.fps = std::clamp(mJob.fps, 1, 120);
    mError.clear();
    mSound.clear();
    mBefore.clear();
    mWritten = 0;
    if (Music::instance().isLoading()) return mError = tr("The track is still being read: try again in a few seconds."), false;
    if (mJob.take) mJob.from = mJob.take->beat;
    const double beatsPerFrame = (mJob.take && !Music::instance().isReady() ? mJob.take->bpm : time->getBPM()) / 60.0 / mJob.fps;
    mTotal = static_cast<int>(std::lround(mJob.take ? mJob.take->seconds() * mJob.fps : (mJob.to - mJob.from) / beatsPerFrame));
    if (mTotal < 1) return mError = tr("There is nothing to export: the end comes before the start."), false;

    const fs::path target = mJob.target;
    std::error_code ec;
    if (mJob.target.empty()) return mError = tr("Choose where to save it."), false;
    if (mJob.video) {
        if (VideoEncoder::findFFmpeg().empty())
            return mError = tr("Making a video needs ffmpeg, which is not installed on this PC. Export images and sound instead, or install ffmpeg (ffmpeg.org)."), false;
        if (fs::exists(target, ec)) return mError = tr("This file already exists: choose another name."), false;
        if (target.has_parent_path()) fs::create_directories(target.parent_path(), ec);
    } else {
        fs::create_directories(target, ec);
        if (ec || !fs::is_directory(target, ec)) return mError = tr("This folder cannot be created."), false;
        if (fs::exists(target / "frame_000001.png", ec)) return mError = tr("This folder already holds an export: choose another one."), false;
        if (Music::instance().getClip() && fs::exists(target / "sound.wav", ec))
            return mError = tr("This folder already holds a file named sound.wav: choose another one."), false;
    }

    try {
        const auto& music = Music::instance();
        if (const auto& clip = music.getClip()) {
            mSound = mJob.video ? mJob.target + ".sound.wav" : (target / "sound.wav").string();
            const auto& map = music.getMap();
            clip->writeWav(mSound, mJob.take ? mJob.take->soundPieces(map) : std::vector{std::pair{map.secondsAt(mJob.from), map.secondsAt(mJob.to)}});
        }
        if (mJob.video) mEncoder.start(mJob.target, {mJob.width, mJob.height, mJob.fps, mSound});
    } catch (const std::exception& e) {
        if (!mSound.empty()) fs::remove(mSound, ec);
        mSound.clear();
        mError = trWith("The export cannot start: {}", e.what());
        return false;
    }

    // Une partie prise au milieu du show commence comme si on venait de jouer ce qui précède.
    const double lead = mJob.loop ? kLeadBeats : std::min(kLeadBeats, mJob.from);
    mLeadIn = std::max(mJob.take ? 4 : 0, static_cast<int>(std::lround(lead / beatsPerFrame)));     // une prise se met en place avant sa première image
    mReturn = time->getExactBeat();
    mExporting = true;
    engine.lockRenderSize(static_cast<uint32_t>(mJob.width), static_cast<uint32_t>(mJob.height));
    engine.playFixed(mJob.fps);
    if (mOnState) mOnState(true);
    if (mJob.take && onTake) onTake(*mJob.take);
    Transport::instance().cancelJump();         // un saut demandé avant la pause partirait au milieu du film
    time->startAt(mJob.from - mLeadIn * beatsPerFrame);
    engine.startEffects(time->getTotalTime());
    std::cout << "[Export] " << mTotal << " images, " << mJob.width << "x" << mJob.height << " @" << mJob.fps
              << " -> " << mJob.target << std::endl;
    return true;
}

void ShowExporter::captureFrame(StudioEngine& engine) {
    if (!mExporting) return;
    try {
        const std::size_t bytes = static_cast<std::size_t>(mJob.width) * static_cast<std::size_t>(mJob.height) * 3;
        const int seam = !mJob.loop ? 0 : static_cast<int>(std::min({kSeamSeconds * mJob.fps, mTotal / 2.0, static_cast<double>(kSeamBytes) / static_cast<double>(bytes)}));
        if (mLeadIn > 0) {
            if (mLeadIn <= seam) mBefore.push_back(engine.copyFrame());
            // La partie demandée commence exactement à son premier battement.
            if (--mLeadIn == 0) RootTimeNode::instance()->startAt(mJob.from);
            return;
        }
        if (mWritten == 0) mStarted = clock();
        auto image = engine.copyFrame();
        if (const int left = mTotal - mWritten; left <= static_cast<int>(mBefore.size())) {
            const auto& other = mBefore[mBefore.size() - static_cast<std::size_t>(left)];
            const int part = 256 * (static_cast<int>(mBefore.size()) - left + 1) / (static_cast<int>(mBefore.size()) + 1);
            for (std::size_t i = 0; i < image.size(); ++i)
                image[i] = static_cast<unsigned char>((image[i] * (256 - part) + other[i] * part + 128) >> 8);
        }
        write(engine, std::move(image));
        if (++mWritten >= mTotal) finish(engine);
    } catch (const std::exception& e) {
        mError = trWith("Image {} could not be saved: {}", mWritten + 1, e.what());
        std::cerr << "[Export] " << mError << std::endl;
        stop(engine);
    }
}

void ShowExporter::write(StudioEngine&, std::vector<unsigned char> image) {
    if (mJob.video) {
        mEncoder.add(std::move(image));
        return;
    }
    char name[32];
    std::snprintf(name, sizeof(name), "frame_%06d.png", mWritten + 1);
    Ogre::Image picture(Ogre::PF_BYTE_RGB, static_cast<Ogre::uint32>(mJob.width), static_cast<Ogre::uint32>(mJob.height), 1, image.data(), false);
    // OGRE ne dit pas qu'une écriture s'est arrêtée en route : le fichier s'écrit ici.
    const auto file = fs::path(mJob.target) / name;
    const auto bytes = picture.encode("png")->getAsString();
    std::ofstream out(file, std::ios::binary);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    out.close();                    // ce qui attendait encore s'écrit ici
    if (out) return;
    std::error_code ec;
    fs::remove(file, ec);           // les images gardées sont toutes entières
    throw std::runtime_error(tr("the file could not be written entirely (disk full?)"));
}

void ShowExporter::finish(StudioEngine& engine) {
    try {
        mEncoder.finish();
    } catch (const std::exception& e) {
        mError = trWith("The video could not be finished: {}", e.what());
        std::cerr << "[Export] " << mError << std::endl;
    }
    close(engine);
}

void ShowExporter::stop(StudioEngine& engine) {
    if (!mExporting) return;
    mEncoder.cancel();
    close(engine);
}

void ShowExporter::close(StudioEngine& engine) {
    std::error_code ec;
    if (mJob.video && !mSound.empty()) fs::remove(mSound, ec);
    mExporting = false;
    mBefore.clear();
    engine.playLive();
    engine.lockRenderSize(0, 0);
    RootTimeNode::instance()->seekToBeat(static_cast<float>(mReturn));
    if (mOnState) mOnState(false);
    std::cout << "[Export] " << mWritten << " images -> " << mJob.target << std::endl;
}

double ShowExporter::getRemaining() const {
    return mWritten > 0 ? (clock() - mStarted) / mWritten * (mTotal - mWritten) : 0.0;
}

} // namespace bbfx
