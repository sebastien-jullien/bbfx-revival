#include "TheoraClip.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>

namespace bbfx {

bool TheoraClip::sSynchronous = false;

TheoraClip::TheoraClip(const std::string& filename, const std::string& instanceTag)
    : mReader(std::make_unique<TheoraReader>(filename))
{
    mReader->readHeaders();
    std::string name = "theora_" + filename + (instanceTag.empty() ? "" : "_" + instanceTag);
    std::replace_if(name.begin(), name.end(), [](char c) { return c == '/' || c == '\\' || c == '.'; }, '_');
    mBlitter = std::make_unique<TheoraBlitter>(name, mReader->getWidth(), mReader->getHeight());
    std::cout << "[theora_clip] Loaded: " << filename << " (" << getWidth() << "x" << getHeight() << ", "
              << getTotalFrameCount() << " frames, " << getDuration() << " s)" << std::endl;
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

void TheoraClip::loadReverseStream(const std::string& reverseFilename) {
    if (reverseFilename.empty()) return;
    try {
        auto twin = std::make_unique<TheoraReader>(reverseFilename);
        twin->readHeaders();
        if (twin->getWidth() != getWidth() || twin->getHeight() != getHeight())
            throw OggException("its size differs from the forward video: " + reverseFilename);
        mThread = {};       // le fil repart à la prochaine demande
        mReverseReader = std::move(twin);
    } catch (const std::exception& e) {
        std::cerr << "[theora_clip] Reverse video refused: " << e.what() << std::endl;
    }
}

void TheoraClip::setReverse(bool reverse) {
    if (reverse == mReversed) return;
    if (reverse && !mReverseReader) {
        std::cerr << "[theora_clip] No reverse video loaded: the clip keeps playing forward" << std::endl;
        return;
    }
    mReversed = reverse;
    // On repart de l'image à l'écran : d'abord sa jumelle, puis la précédente.
    if (mShownFrame >= 0) mTime = mReader->middleOf(mShownFrame);
    else if (reverse) mTime = getDuration();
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
    if (mLoop) {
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
        if (sSynchronous) mDone.wait_for(lock, std::chrono::seconds(5), [this] { return mReady.order == mOrder; });
        shown = mReady.order;
        readable = mReady.readable;
        mFresh = mReady.fresh && shown.jump == mOrder.jump;
        mReady.fresh = false;
        if (mFresh) std::swap(mPixels, mReady.pixels);
    }
    if (!mFresh) return;
    if (shown.frame == mOrder.frame) mHeld = false;
    if (!readable) return;
    mBlitter->upload(mPixels);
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
    std::unique_lock lock(mMutex);
    while (mWake.wait(lock, stop, [&] { return !(mOrder == done); })) {
        done = image.order = mOrder;
        lock.unlock();
        image.readable = read(done, image.pixels);
        image.fresh = true;
        lock.lock();
        std::swap(mReady, image);
        ++mDecoded;
        mDone.notify_all();
        if (stop.stop_requested()) break;
    }
}

bool TheoraClip::read(const Order& order, std::vector<std::uint8_t>& pixels) {
    auto& reader = order.reversed ? *mReverseReader : *mReader;
    const int frame = order.reversed ? std::max(0, reader.getTotalFrameCount() - 1 - order.frame) : order.frame;
    th_ycbcr_buffer planes;
    try {
        if (reader.decodeFrame(frame) && reader.getCurrentFrame(planes)) {
            TheoraBlitter::convert(planes, reader.getLeft(), reader.getTop(), reader.getWidth(), reader.getHeight(), pixels);
            return true;
        }
    } catch (const std::exception& e) {
        std::cerr << "[theora_clip] " << reader.getFilename() << ": " << e.what() << std::endl;
    }
    return false;
}

} // namespace bbfx
