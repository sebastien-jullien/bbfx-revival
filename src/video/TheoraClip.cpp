#include "TheoraClip.h"
#include "../core/Language.h"
#include <OgreMaterialManager.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>

namespace bbfx {

bool TheoraClip::sSynchronous = false;
std::atomic<int> TheoraClip::sSlow{0};

TheoraClip::Opened TheoraClip::openFile(const std::string& filename) {
    Opened opened{std::make_unique<TheoraReader>(filename), {}, false};
    opened.reader->readHeaders();
    th_ycbcr_buffer planes;
    if (opened.reader->decodeFrame(0) && opened.reader->getCurrentFrame(planes)) {
        opened.first.copy(planes);
        opened.readable = true;
    }
    return opened;
}

TheoraClip::TheoraClip(const std::string& filename, const std::string& instanceTag)
    : TheoraClip(openFile(filename), instanceTag) {}

TheoraClip::TheoraClip(Opened opened, const std::string& instanceTag)
    : mReader(std::move(opened.reader))
{
    const auto& filename = mReader->getFilename();
    std::string name = "theora_" + filename + (instanceTag.empty() ? "" : "_" + instanceTag);
    std::replace_if(name.begin(), name.end(), [](char c) { return c == '/' || c == '\\' || c == '.'; }, '_');
    // Un autre lecteur tient déjà ce nom : un numéro les sépare. (La matière d'une vidéo s'appelle comme elle, plus « _mat ».)
    const std::string own = name;
    for (int other = 2; Ogre::MaterialManager::getSingleton().getByName(name + "_mat", "General"); ++other)
        name = own + "_" + std::to_string(other);
    mBlitter = std::make_unique<TheoraBlitter>(name, mReader->getWidth(), mReader->getHeight());
    std::cout << "[theora_clip] Loaded: " << filename << " (" << getWidth() << "x" << getHeight() << ", "
              << getTotalFrameCount() << " frames, " << getDuration() << " s)" << std::endl;
    // La première image est là dès la création : rien ne montre une texture vide à sa place.
    if (opened.readable) {
        mBlitter->upload(opened.first, mReader->getLeft(), mReader->getTop());
        mMean = opened.first.mean();
    }
}

TheoraClip::~TheoraClip() = default;

// ── Commandes ───────────────────────────────────────────────────────────────

void TheoraClip::play() {
    // Relancer une vidéo arrivée au bout la reprend du début.
    if (!mPlaying && !mLoop && (mReversed ? mTime <= 0.0 : mTime >= getDuration())) stop();
    mPlaying = true;
}

void TheoraClip::pause() { mPlaying = false; }

void TheoraClip::stop() {
    mPlaying = false;
    setTime(mReversed ? getDuration() : 0.0f);
}

void TheoraClip::setTime(float seconds) {
    mTime = std::clamp(seconds, 0.0f, getDuration());
    mPlaced = true;
    // Un second saut pendant le premier ne l'annule pas : balayer la vidéo montre des images.
    if (mHeld || mReader->frameAt(mTime) == mOrder.frame) return;
    ++mJump;
    mHeld = true;
}

void TheoraClip::place(double seconds, bool backwards) {
    mTime = std::clamp(seconds, 0.0, static_cast<double>(getDuration()));
    mPlaced = true;
    mHeld = false;
    mReversed = backwards;
}

void TheoraClip::loadReverseStream(const std::string& reverseFilename) {
    try {
        std::unique_ptr<TheoraReader> twin;
        if (!reverseFilename.empty()) {
            twin = std::make_unique<TheoraReader>(reverseFilename);
            twin->readHeaders();
        }
        setTwin(std::move(twin));
    } catch (const std::exception& e) {
        std::cerr << "[theora_clip] Reverse video refused: " << e.what() << std::endl;
    }
}

void TheoraClip::setTwin(std::unique_ptr<TheoraReader> twin) {
    if (twin && (twin->getWidth() != getWidth() || twin->getHeight() != getHeight()))
        throw OggException(trWith("its size differs from the forward video: {}", twin->getFilename()));
    if (!twin && !mReverseReader) return;
    mThread = {};       // le fil repart à la prochaine demande…
    mOrder = {};        // …la même, s'il s'est arrêté avant de la servir
    mReverseReader = std::move(twin);
}

void TheoraClip::setReverse(bool reverse) {
    if (reverse == mReversed) return;
    mReversed = reverse;
    // On repart de l'image à l'écran : d'abord sa jumelle, puis la précédente. Un saut encore attendu garde sa place.
    if (!mHeld && mShownFrame >= 0) mTime = mReader->middleOf(mShownFrame);
    else if (reverse && mTime <= 0.0) mTime = getDuration();
    ++mJump;
    mHeld = true;
}

// ── À chaque image ──────────────────────────────────────────────────────────

void TheoraClip::frameUpdate(float dt) {
    if (!mPlaced && mPlaying && !mHeld) advance(static_cast<double>(dt) * mSpeed);
    mPlaced = false;
    request();
    show();
}

void TheoraClip::advance(double seconds) {
    const double duration = getDuration();
    mTime += mReversed ? -seconds : seconds;
    if (mTime >= 0.0 && mTime < duration) return;
    if (mBounce) {
        mTime = std::clamp(mTime < 0.0 ? -mTime : 2.0 * duration - mTime, 0.0, duration);
        mReversed = !mReversed;
    } else if (mLoop) {
        mTime = std::fmod(mTime, duration);
        if (mTime < 0.0) mTime += duration;
    } else {
        mTime = std::clamp(mTime, 0.0, duration);
        mPlaying = false;
    }
}

void TheoraClip::request() {
    const Order order{mReader->frameAt(mTime), mReversed, mJump};
    if (order == mOrder) return;
    {
        std::lock_guard lock(mMutex);
        mOrder = order;
    }
    if (mThread.joinable()) mWake.notify_one();
    else mThread = std::jthread([this](std::stop_token stop) { decode(std::move(stop)); });
}

void TheoraClip::show() {
    Order shown;
    bool readable = false;
    {
        std::unique_lock lock(mMutex);
        // Sans limite de temps : une image abandonnée laisserait la vidéo en retard jusqu'à la fin de l'export.
        if (sSynchronous) mDone.wait(lock, [this] { return mReady.order == mOrder; });
        shown = mReady.order;
        readable = mReady.readable;
        mFresh = mReady.fresh && shown.jump == mOrder.jump;
        mReady.fresh = false;
        if (mFresh) { std::swap(mPlanes, mReady.planes); mMean = mReady.mean; }
    }
    if (!mFresh) return;
    if (shown.frame == mOrder.frame) mHeld = false;
    if (!readable) return;
    mBlitter->upload(mPlanes, mReader->getLeft(), mReader->getTop());
    mShownFrame = shown.frame;
}

int TheoraClip::getDecodedCount() const {
    std::lock_guard lock(mMutex);
    return mDecoded;
}

// ── Fil de décodage ─────────────────────────────────────────────────────────

void TheoraClip::decode(std::stop_token stop) {
    Image image;
    Order done;
    bool ahead = false;         // des images d'avant restent à préparer
    std::unique_lock lock(mMutex);
    while (true) {
        const auto asked = [&] { return !(mOrder == done); };
        if (!ahead && !mWake.wait(lock, stop, asked)) break;
        if (stop.stop_requested()) break;
        if (!asked()) {
            lock.unlock();
            ahead = growRun(mNextRun);
            lock.lock();
            continue;
        }
        done = image.order = mOrder;
        lock.unlock();
        if (const int slow = sSlow.exchange(0)) std::this_thread::sleep_for(std::chrono::milliseconds(slow));
        image.readable = read(done, image);
        image.fresh = true;
        ahead = done.reversed && !mReverseReader;
        lock.lock();
        std::swap(mReady, image);
        ++mDecoded;
        mDone.notify_all();
    }
}

bool TheoraClip::read(const Order& order, Image& image) {
    if (order.reversed && !mReverseReader) return readBackwards(order.frame, image);
    auto& reader = order.reversed ? *mReverseReader : *mReader;
    const int frame = order.reversed ? std::max(0, reader.getTotalFrameCount() - 1 - order.frame) : order.frame;
    th_ycbcr_buffer planes;
    try {
        if (reader.decodeFrame(frame) && reader.getCurrentFrame(planes)) {
            image.planes.copy(planes);
            image.mean = image.planes.mean();
            return true;
        }
    } catch (const std::exception& e) {
        std::cerr << "[theora_clip] " << reader.getFilename() << ": " << e.what() << std::endl;
    }
    return false;
}

// ── À l'envers ──────────────────────────────────────────────────────────────

void TheoraClip::startRun(Run& run, int last) const {
    // 64 Mo par suite : une seconde en 1080p, plus en dessous.
    const auto size = static_cast<std::size_t>(getWidth()) * getHeight() * 3 / 2;
    const int most = static_cast<int>(std::clamp<std::size_t>(64u * 1024u * 1024u / std::max<std::size_t>(size, 1), 4, 90));
    run.last = last;
    run.first = last < 0 ? 0 : std::max(mReader->keyframeBefore(last), last - most + 1);
    run.frames.clear();
}

bool TheoraClip::growRun(Run& run) {
    const int frame = run.first + static_cast<int>(run.frames.size());
    if (frame > run.last) return false;
    th_ycbcr_buffer planes;
    try {
        if (!mReader->decodeFrame(frame) || !mReader->getCurrentFrame(planes)) { run.last = frame - 1; return false; }
    } catch (const std::exception&) { run.last = frame - 1; return false; }
    run.frames.emplace_back().copy(planes);
    return frame < run.last;
}

bool TheoraClip::readBackwards(int frame, Image& image) {
    if (!mRun.has(frame)) {
        if (mNextRun.has(frame) || (frame >= mNextRun.first && frame <= mNextRun.last)) std::swap(mRun, mNextRun);
        else startRun(mRun, frame);
        while (!mRun.has(frame) && growRun(mRun)) {}
        // La suivante finit juste avant ; au début de la vidéo, la boucle repart de la fin.
        startRun(mNextRun, mRun.first > 0 ? mRun.first - 1 : mReader->getTotalFrameCount() - 1);
    }
    if (!mRun.has(frame)) return false;
    image.planes = mRun.frames[static_cast<std::size_t>(frame - mRun.first)];
    image.mean = image.planes.mean();
    return true;
}

} // namespace bbfx
