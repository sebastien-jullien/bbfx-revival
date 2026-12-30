#include "Cameras.h"
#include "../core/SdlSystems.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <set>
#include <stdexcept>
#include <utility>

namespace bbfx {

namespace {

constexpr double kKept = 0.5;           // une caméra que plus aucun nœud ne demande s'éteint après ce temps
constexpr double kSilence = 4.0;        // sans image depuis tout ce temps, elle est perdue
constexpr double kBlank = 0.5;          // une image d'une seule clarté attend ce temps avant d'être crue
constexpr auto kBetweenTries = std::chrono::seconds(2);
constexpr auto kBetweenLooks = std::chrono::milliseconds(2);

// ── Les caméras du système ──

/// Débranchées pendant qu'elles filmaient. SDL le dit par un événement, et donne en attendant des images vides.
class Removed {
public:
    static Removed& instance() { static Removed one; return one; }
    bool has(SDL_CameraID id) { const std::scoped_lock lock(mMutex); return mGone.count(id) > 0; }
    void watch() { if (!std::exchange(mWatching, true)) SDL_AddEventWatch(&Removed::heard, this); }
    void forget() { SDL_RemoveEventWatch(&Removed::heard, this); mWatching = false; }

private:
    static bool SDLCALL heard(void* self, SDL_Event* event) {
        if (event->type == SDL_EVENT_CAMERA_DEVICE_REMOVED || event->type == SDL_EVENT_CAMERA_DEVICE_DENIED) {
            auto& me = *static_cast<Removed*>(self);
            const std::scoped_lock lock(me.mMutex);
            me.mGone.insert(event->cdevice.which);
        }
        return true;
    }
    std::mutex mMutex;
    std::set<SDL_CameraID> mGone;
    bool mWatching = false;
};

class SystemCamera : public CameraDevice {
public:
    SystemCamera(SDL_CameraID id, const SDL_CameraSpec* spec) : mId(id), mCamera(SDL_OpenCamera(id, spec)) {
        if (!mCamera) throw std::runtime_error(SDL_GetError());
        if (spec) mMode = {spec->width, spec->height, static_cast<float>(spec->framerate_numerator) / static_cast<float>(std::max(spec->framerate_denominator, 1))};
    }
    ~SystemCamera() override { SDL_CloseCamera(mCamera); }
    bool isLost() const override { return Removed::instance().has(mId); }
    CameraMode mode() const override { return mMode; }

    bool next(CameraPicture& into) override {
        // Une image restée derrière une plus récente ne sert plus à personne.
        SDL_Surface* newest = nullptr;
        Uint64 when = 0, latest = 0;
        while (auto* frame = SDL_AcquireCameraFrame(mCamera, &when)) {
            if (newest && when < latest) { SDL_ReleaseCameraFrame(mCamera, frame); continue; }
            if (newest) SDL_ReleaseCameraFrame(mCamera, newest);
            newest = frame;
            latest = when;
        }
        if (!newest) return false;
        const bool done = copy(*newest, into);
        SDL_ReleaseCameraFrame(mCamera, newest);
        return done;
    }

private:
    bool copy(const SDL_Surface& from, CameraPicture& into) {
        into.resize(from.w, from.h);
        mMode.width = into.width;
        mMode.height = into.height;
        const auto colours = SDL_GetSurfaceColorspace(const_cast<SDL_Surface*>(&from));
        const bool parts = SDL_ISPIXELFORMAT_FOURCC(from.format) && from.format != SDL_PIXELFORMAT_MJPG;
        into.wide = parts && SDL_ISCOLORSPACE_MATRIX_BT709(colours);
        into.full = from.format == SDL_PIXELFORMAT_MJPG || (parts && SDL_ISCOLORSPACE_FULL_RANGE(colours));
        return SDL_ConvertPixels(into.width, into.height, from.format, from.pixels, from.pitch, SDL_PIXELFORMAT_NV12, into.bytes.data(), into.width);
    }

    SDL_CameraID mId;
    SDL_Camera* mCamera;
    CameraMode mMode;
};

class SystemCameras : public CameraDriver {
public:
    ~SystemCameras() override { stop(); }

    std::vector<CameraInfo> list() override {
        if (!start()) return {};
        std::vector<Known> known;
        std::vector<CameraInfo> found;
        int count = 0;
        auto* ids = SDL_GetCameras(&count);
        for (int i = 0; ids && i < count; ++i) {
            Known one{ids[i], {}, {}};
            const char* name = SDL_GetCameraName(ids[i]);
            const std::string plain = name && *name ? name : "Camera";
            one.name = plain;
            for (int same = 2; std::ranges::any_of(known, [&](const Known& other) { return other.name == one.name; }); ++same) one.name = plain + " " + std::to_string(same);
            int formats = 0;
            if (auto** specs = SDL_GetCameraSupportedFormats(ids[i], &formats)) {
                for (int s = 0; s < formats; ++s) one.specs.push_back(*specs[s]);
                SDL_free(specs);
            }
            CameraInfo info{one.name, {}};
            for (const auto& spec : one.specs)
                if (const auto mode = modeOf(spec); spec.width % 2 == 0 && spec.height % 2 == 0 && std::ranges::find(info.modes, mode) == info.modes.end()) info.modes.push_back(mode);
            known.push_back(std::move(one));
            found.push_back(std::move(info));
        }
        SDL_free(ids);
        const std::scoped_lock lock(mMutex);
        mKnown = std::move(known);
        return found;
    }

    std::unique_ptr<CameraDevice> open(const std::string& name, const CameraMode& mode) override {
        Known one;
        {
            const std::scoped_lock lock(mMutex);
            const auto known = std::ranges::find_if(mKnown, [&](const Known& k) { return k.name == name; });
            if (known == mKnown.end() || Removed::instance().has(known->id)) return nullptr;
            one = *known;
        }
        Removed::instance().watch();
        const SDL_CameraSpec* best = nullptr;
        for (const auto& spec : one.specs)
            if (modeOf(spec) == mode && (!best || rank(spec) < rank(*best))) best = &spec;
        return std::make_unique<SystemCamera>(one.id, best);
    }

    void renew() override { stop(); }
    unsigned changes() override { return SDL_hid_device_change_count(); }

private:
    struct Known { SDL_CameraID id = 0; std::string name; std::vector<SDL_CameraSpec> specs; };

    static CameraMode modeOf(const SDL_CameraSpec& spec) {
        return {spec.width, spec.height, std::round(100.0f * static_cast<float>(spec.framerate_numerator) / static_cast<float>(std::max(spec.framerate_denominator, 1))) / 100.0f};
    }
    /// À taille et cadence égales : ce qui demande le moins de travail d'abord.
    static int rank(const SDL_CameraSpec& spec) {
        if (spec.format == SDL_PIXELFORMAT_NV12) return 0;
        if (spec.format == SDL_PIXELFORMAT_MJPG) return 3;
        return SDL_ISPIXELFORMAT_FOURCC(spec.format) ? 1 : 2;
    }
    bool start() {
        if (mStarted) return true;
        mStarted = startSdl(SDL_INIT_CAMERA);
        if (!mStarted) std::cerr << "[Cameras] " << SDL_GetError() << std::endl;
        return mStarted;
    }
    void stop() {
        if (!std::exchange(mStarted, false)) return;
        const std::scoped_lock lock(sdlSystems());
        SDL_QuitSubSystem(SDL_INIT_CAMERA);
    }

    std::mutex mMutex;
    std::vector<Known> mKnown;
    bool mStarted = false;
};

/// Un PC sans caméra : ce que voient les essais.
class NoCamera : public CameraDriver {
public:
    std::vector<CameraInfo> list() override { return {}; }
    std::unique_ptr<CameraDevice> open(const std::string&, const CameraMode&) override { return nullptr; }
};

std::shared_ptr<CameraDriver> systemDriver() {
    const char* asked = std::getenv("BBFX_CAMERA");
    if (asked && std::strcmp(asked, "off") == 0) return std::make_shared<NoCamera>();
    return std::make_shared<SystemCameras>();
}

} // namespace

// ── Une image ──

void CameraPicture::resize(int w, int h) {
    width = w & ~1;
    height = h & ~1;
    bytes.resize(static_cast<std::size_t>(width) * height * 3 / 2);
}

void CameraPicture::measure() {
    // Un point sur 61, sans tomber sur un motif régulier : le bruit d'un capteur suffit à faire une différence.
    const std::size_t size = static_cast<std::size_t>(width) * height;
    std::uint64_t sum = 0, count = 0;
    blank = true;
    for (std::size_t place = 0; place < size; place += 61, ++count) {
        sum += bytes[place];
        blank = blank && bytes[place] == bytes[0];
    }
    const float level = count ? static_cast<float>(sum) / static_cast<float>(count) : 0.0f;
    mean = std::clamp(full ? level / 255.0f : (level - 16.0f) / 219.0f, 0.0f, 1.0f);
}

// ── Une caméra ──

CameraFeed::CameraFeed(std::string name) : mName(std::move(name)), mThread([this](std::stop_token stop) { run(stop); }) {}
CameraFeed::~CameraFeed() = default;

std::string CameraFeed::getWhy() const { const std::scoped_lock lock(mMutex); return mWhy; }
CameraMode CameraFeed::getMode() const { const std::scoped_lock lock(mMutex); return mMode; }
std::shared_ptr<const CameraPicture> CameraFeed::latest() const { const std::scoped_lock lock(mMutex); return mLatest; }

void CameraFeed::want(bool on, const CameraMode& mode) {
    {
        const std::scoped_lock lock(mMutex);
        if (mWanted == on && (!on || mAsked == mode)) return;
        mWanted = on;
        mAsked = mode;
        if (!on) {                      // rien ne reste de ce qu'elle a filmé
            mLatest.reset();
            mState = State::Off;
        } else if (mState == State::Off) mState = State::Opening;
    }
    wake();
}

void CameraFeed::say(State state, std::string why) {
    mState = mWanted ? state : State::Off;
    if (why == mWhy) return;
    mWhy = std::move(why);
    if (!mWhy.empty()) std::cerr << "[Cameras] " << mName << ": " << mWhy << std::endl;
}

void CameraFeed::run(std::stop_token stop) {
    std::unique_ptr<CameraDevice> device;
    CameraMode opened;
    double heard = 0.0, blankSince = -1.0;
    std::unique_lock lock(mMutex);
    const auto close = [&] {
        lock.unlock();
        device.reset();
        mOpen = false;
        Cameras::instance().mWake.notify_all();
        lock.lock();
    };
    while (!stop.stop_requested()) {
        auto& cameras = Cameras::instance();
        if (device && (!mWanted || cameras.isRenewing() || !(mAsked == opened))) close();
        if (!mWanted) { mWake.wait(lock, stop, [this] { return mWanted; }); continue; }
        if (cameras.isRenewing()) { mWake.wait_for(lock, stop, std::chrono::milliseconds(20), [&] { return !cameras.isRenewing(); }); continue; }
        if (!device) {
            const auto asked = mAsked;
            std::string why;
            lock.unlock();
            mOpen = true;               // d'abord : un relevé qui repart de zéro attend alors que ce soit fini
            const bool early = cameras.isRenewing();
            if (!early) try { device = cameras.driver()->open(mName, asked); } catch (const std::exception& e) { why = e.what(); }
            lock.lock();
            if (!device) {
                mOpen = false;
                cameras.mWake.notify_all();
                if (early) continue;
                say(why.empty() ? State::Lost : State::Failed, why.empty() ? "not plugged in" : why);
                mWake.wait_for(lock, stop, kBetweenTries, [&] { return !mWanted || cameras.isRenewing() || !(mAsked == asked); });
                continue;
            }
            opened = asked;
            mMode = device->mode();
            heard = Cameras::now();
            blankSince = -1.0;
        }
        lock.unlock();
        CameraPicture picture;
        const bool arrived = device->next(picture);
        if (arrived) picture.measure();
        const double now = Cameras::now();
        bool shown = arrived;
        if (arrived && picture.blank) {
            if (blankSince < 0.0) blankSince = now;
            shown = now - blankSince > kBlank;
        } else if (arrived) blankSince = -1.0;
        const bool lost = device->isLost();
        picture.at = now;
        lock.lock();
        if (lost || (!arrived && now - heard > kSilence)) {
            close();
            say(State::Lost, lost ? "unplugged" : "no picture any more");
            mWake.wait_for(lock, stop, kBetweenTries, [&] { return !mWanted || cameras.isRenewing(); });
            continue;
        }
        if (arrived) heard = now;
        if (shown && mWanted) {
            mMode = {picture.width, picture.height, device->mode().rate};
            mLatest = std::make_shared<const CameraPicture>(std::move(picture));
            ++mCount;
            say(State::Live);
        }
        mWake.wait_for(lock, stop, kBetweenLooks, [&] { return !mWanted || cameras.isRenewing() || !(mAsked == opened); });
    }
    if (device) close();
}

// ── Toutes les caméras ──

Cameras& Cameras::instance() {
    static Cameras one;
    return one;
}

Cameras::Cameras() = default;
Cameras::~Cameras() { shutdown(); }

double Cameras::now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

std::shared_ptr<CameraDriver> Cameras::driver() const { const std::scoped_lock lock(mMutex); return mDriver; }

std::vector<CameraInfo> Cameras::list() {
    const std::scoped_lock lock(mMutex);
    if (!mDriver) mDriver = systemDriver();
    if (!mLooker.joinable()) {
        mLooking = true;
        mLooker = std::jthread([this](std::stop_token stop) { look(stop); });
    }
    return mFound;
}

void Cameras::look(std::stop_token stop) {
    std::unique_lock lock(mMutex);
    while (mWake.wait(lock, stop, [this] { return mLooking; })) {
        auto driver = mDriver;
        const bool fresh = std::exchange(mFresh, false);
        if (fresh) {
            mRenewing = true;
            for (const auto& feed : mFeeds) feed->wake();
            while (!stop.stop_requested() && std::ranges::any_of(mFeeds, [](const auto& feed) { return feed->mOpen.load(); })) mWake.wait_for(lock, std::chrono::milliseconds(10));
            if (stop.stop_requested()) break;
            mRetired.reset();                   // plus rien ne vient d'elle
        }
        lock.unlock();
        if (fresh) driver->renew();
        auto found = driver->list();
        lock.lock();
        mFound = std::move(found);
        mLooking = driver != mDriver;           // changée entre-temps : à refaire
        mFresh = mLooking;
        mLookedAt = now();
        mRenewing = false;
        mListed = true;
        ++mListing;
        for (const auto& feed : mFeeds) feed->wake();
    }
    mRenewing = false;
}

CameraMode Cameras::nearest(const std::vector<CameraMode>& offered, const CameraMode& wanted) {
    const float width = wanted.width > 0 ? static_cast<float>(wanted.width) : 1280.0f, height = wanted.height > 0 ? static_cast<float>(wanted.height) : 720.0f;
    const float rate = wanted.rate > 0.0f ? wanted.rate : 30.0f;
    const auto far = [&](const CameraMode& mode) {
        const float w = static_cast<float>(std::max(mode.width, 1)), h = static_cast<float>(std::max(mode.height, 1)), behind = (rate - mode.rate) / rate;
        return 4.0f * std::abs(std::log(w * h / (width * height))) + 2.0f * std::abs(std::log(w / h * height / width)) + (behind > 0.0f ? 6.0f * behind : -0.1f * behind);
    };
    const auto best = std::ranges::min_element(offered, {}, far);
    return best == offered.end() ? wanted : *best;
}

std::shared_ptr<CameraFeed> Cameras::want(const std::string& name, const CameraMode& mode) {
    auto found = list();
    if (!mListed) return nullptr;
    const std::scoped_lock lock(mMutex);
    std::string chosen = name;
    if (chosen.empty()) {               // celle qui filme déjà, plutôt que la première d'une liste qui vient de changer
        const auto live = std::ranges::find_if(mFeeds, [](const auto& feed) { return feed->getState() == CameraFeed::State::Live || feed->latest(); });
        if (live != mFeeds.end()) chosen = (*live)->getName();
        else if (!found.empty()) chosen = found.front().name;
        else return nullptr;
    }
    const auto info = std::ranges::find_if(found, [&](const CameraInfo& one) { return one.name == chosen; });
    const auto best = info == found.end() ? mode : nearest(info->modes, mode);
    auto feed = std::ranges::find_if(mFeeds, [&](const auto& one) { return one->getName() == chosen; });
    if (feed == mFeeds.end()) {
        mFeeds.push_back(std::make_shared<CameraFeed>(chosen));
        feed = mFeeds.end() - 1;
        mWishes.emplace_back();
    }
    // Deux nœuds sur la même caméra : la plus grande image convient aux deux.
    auto& wish = mWishes[static_cast<std::size_t>(feed - mFeeds.begin())];
    if (!wish.fresh || best.width * best.height > wish.mode.width * wish.mode.height) wish.mode = best;
    wish.fresh = true;
    wish.at = now();
    return *feed;
}

void Cameras::allow(bool on) {
    if (mAllowed.exchange(on) == on || on) return;
    const std::scoped_lock lock(mMutex);
    for (const auto& feed : mFeeds) feed->want(false, {});
}

bool Cameras::isOn() const {
    const std::scoped_lock lock(mMutex);
    return std::ranges::any_of(mFeeds, [](const auto& feed) { return feed->mOpen.load() || feed->getState() == CameraFeed::State::Live; });
}

std::string Cameras::namesOn() const {
    const std::scoped_lock lock(mMutex);
    std::string names;
    for (const auto& feed : mFeeds)
        if (feed->mOpen || feed->getState() == CameraFeed::State::Live) names += (names.empty() ? "" : ", ") + feed->getName();
    return names;
}

void Cameras::update() {
    if (!mListed) return;
    const double time = now();
    const std::scoped_lock lock(mMutex);
    bool missing = false, live = false;
    for (std::size_t i = 0; i < mFeeds.size(); ++i) {
        auto& wish = mWishes[i];
        const bool asked = mAllowed && wish.at >= 0.0 && time - wish.at < kKept;
        if (asked) {
            if (wish.fresh) mFeeds[i]->want(true, wish.mode);
            const auto state = mFeeds[i]->getState();
            missing = missing || state == CameraFeed::State::Lost || state == CameraFeed::State::Failed;
            live = live || state == CameraFeed::State::Live;
        } else mFeeds[i]->want(false, {});
        wish.fresh = false;
    }
    const unsigned changes = mDriver->changes();
    if (mChanges && *mChanges != changes) mChangedAt = time;
    mChanges = changes;
    if (mLooking) return;
    // Un appareil branché met un instant à être prêt. Repartir de zéro coupe les autres caméras une seconde : seulement
    // s'il en manque une, ou si aucune ne filme.
    if (mChangedAt >= 0.0 && time - mChangedAt > 0.8 && (missing || !live)) {
        mChangedAt = -1.0;
        mLooking = mFresh = true;
        mWake.notify_all();
    } else if (missing && time - mLookedAt > 2.0) {      // ailleurs que sous Windows, SDL suit de lui-même ce qui se branche
        mLooking = true;
        mWake.notify_all();
    }
}

void Cameras::pretend(std::shared_ptr<CameraDriver> driver) {
    const std::scoped_lock lock(mMutex);
    for (const auto& feed : mFeeds) feed->want(false, {});
    mRetired = std::exchange(mDriver, driver ? std::move(driver) : systemDriver());
    mChanges.reset();
    mListed = false;
    mFound.clear();
    mLooking = mFresh = mLooker.joinable();
    mWake.notify_all();
}

void Cameras::shutdown() {
    mAllowed = false;
    std::jthread looker;
    std::vector<std::shared_ptr<CameraFeed>> feeds;
    {
        const std::scoped_lock lock(mMutex);
        looker.swap(mLooker);
        for (const auto& feed : mFeeds) feed->want(false, {});
    }
    if (looker.joinable()) {
        looker.request_stop();
        looker.join();
    }
    {
        const std::scoped_lock lock(mMutex);
        feeds.swap(mFeeds);
        mWishes.clear();
    }
    for (const auto& feed : feeds) {
        feed->mThread.request_stop();
        if (feed->mThread.joinable()) feed->mThread.join();
    }
    if (mDriver) Removed::instance().forget();
    mRetired.reset();
    mDriver.reset();
    mFound.clear();
    mListed = false;
}

} // namespace bbfx
