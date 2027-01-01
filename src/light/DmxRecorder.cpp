#include "DmxRecorder.h"
#include "../core/Language.h"
#include "../core/UserPaths.h"

#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <system_error>

namespace bbfx::light {

namespace {

constexpr std::size_t kBlock = 256 << 10;
constexpr std::uint64_t kMostBytes = DmxTape::kLargest - (4 << 20);
constexpr const char* kUnwritten = trLater("The recording could not be written: the disk may be full, or the folder closed.");

double nowSeconds() { return static_cast<double>(SDL_GetTicksNS()) * 1e-9; }

void put(std::vector<std::uint8_t>& into, std::uint64_t value) {
    for (; value > 127; value >>= 7) into.push_back(static_cast<std::uint8_t>(value | 128));
    into.push_back(static_cast<std::uint8_t>(value));
}

} // namespace

bool DmxRecorder::start(const std::filesystem::path& file, double startedAt) {
    using Step = State::Step;
    if (const std::lock_guard lock(mGuard); mState.step == Step::recording || mState.step == Step::finishing) return false;
    if (mThread.joinable()) mThread.join();             // il a fini
    const std::lock_guard lock(mGuard);
    mState = {};
    mFile = file;
    mDraft = file.parent_path() / (file.stem() += std::string(".part") + DmxTape::kExtension);
    mState.file = mFile.string();
    std::ofstream out(mDraft, std::ios::binary | std::ios::trunc);
    if (!out) {
        mState.step = Step::failed;
        mState.error = kUnwritten;
        return false;
    }
    mPages.clear();
    mPending.assign(DmxTape::kMagic.begin(), DmxTape::kMagic.end());
    mPending.push_back(0);
    const auto from = static_cast<std::uint64_t>(std::llround(std::max(startedAt, 0.0) * 1e6));
    put(mPending, from);
    mState.startedAt = static_cast<double>(from) * 1e-6;
    mState.step = Step::recording;
    mFrom = nowSeconds();
    mLast = 0;
    mOver = false;
    mRecording = true;
    mThread = std::thread([this, out = std::move(out)]() mutable { run(std::move(out)); });
    return true;
}

/// Sous la garde : note la durée et laisse le fil finir.
void DmxRecorder::finish() {
    if (mState.step != State::Step::recording) return;
    mRecording = false;
    const auto moment = std::max(mLast, static_cast<std::uint64_t>(std::llround((nowSeconds() - mFrom) * 1e6)));
    put(mPending, moment - mLast);
    put(mPending, 0);
    mState.seconds = static_cast<double>(moment) * 1e-6;
    mState.step = State::Step::finishing;
    mOver = true;
    mWake.notify_one();
}

void DmxRecorder::stop() {
    const std::lock_guard lock(mGuard);
    finish();
}

void DmxRecorder::close() {
    stop();
    if (mThread.joinable()) mThread.join();
}

DmxRecorder::State DmxRecorder::getState() const {
    const std::lock_guard lock(mGuard);
    auto state = mState;
    if (state.step == State::Step::recording) state.seconds = nowSeconds() - mFrom;
    return state;
}

void DmxRecorder::hear(const DmxTape::Key& key, const Universe* values, double now) {
    if (!mRecording) return;
    const auto from = SDL_GetTicksNS();
    const std::lock_guard lock(mGuard);
    if (mState.step != State::Step::recording) return;
    const auto known = mPages.find(key);
    if (known == mPages.end() && (!values || mPages.size() == DmxTape::kMostPages)) return;
    auto& page = known == mPages.end() ? mPages[key] : known->second;
    mRuns.clear();
    if (values && page.values != *values)
        for (int i = 0; i < static_cast<int>(values->size()); ++i) {
            const auto at = static_cast<std::size_t>(i);
            if (page.values[at] == (*values)[at]) continue;
            if (!mRuns.empty() && i - mRuns.back().second <= 2) mRuns.back().second = i + 1;    // une plage de plus en coûterait autant
            else mRuns.emplace_back(i, i + 1);
        }
    if (mRuns.empty() && page.heard == (values != nullptr)) {
        mState.cost += static_cast<double>(SDL_GetTicksNS() - from) * 1e-6;
        return;
    }
    const auto moment = std::max(mLast, static_cast<std::uint64_t>(std::llround(std::max(now - mFrom, 0.0) * 1e6)));
    const auto before = mPending.size();
    put(mPending, moment - mLast);
    put(mPending, DmxTape::numberOf(key));
    put(mPending, values ? mRuns.size() + 1 : 0);
    int channel = 0;
    for (const auto& [first, last] : mRuns) {
        put(mPending, static_cast<std::uint64_t>(first - channel));
        put(mPending, static_cast<std::uint64_t>(last - first));
        mPending.insert(mPending.end(), values->begin() + first, values->begin() + last);
        channel = last;
    }
    mLast = moment;
    page.heard = values != nullptr;
    if (values) page.values = *values;
    ++mState.changes;
    mState.bytes += mPending.size() - before;
    mState.universes = mPages.size();
    mState.cost += static_cast<double>(SDL_GetTicksNS() - from) * 1e-6;
    if (mPending.size() >= kBlock) mWake.notify_one();
    if (mState.bytes >= kMostBytes) {
        mState.error = trLater("The recording is full: it stopped at 2 GB.");
        finish();
    }
}

// ── Fil du disque ──

void DmxRecorder::run(std::ofstream out) {
    using Step = State::Step;
    Bytes block;
    std::uint32_t check = 0;
    const auto write = [&](const Bytes& bytes) { out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size())); };
    std::unique_lock lock(mGuard);
    for (bool over = false, head = true; !over; head = false) {
        mWake.wait_for(lock, std::chrono::milliseconds(500), [&] { return mOver || mPending.size() >= kBlock; });
        over = mOver;
        block.clear();
        std::swap(block, mPending);
        lock.unlock();
        check = DmxTape::checked(check, block.data() + (head ? DmxTape::kMagic.size() + 1 : 0), block.data() + block.size());
        write(block);
        out.flush();                                    // un arrêt net n'en perd qu'une demi-seconde
        lock.lock();
        if (!out) {
            mRecording = false;
            mState.step = Step::failed;
            mState.error = kUnwritten;
            mState.file = mDraft.string();              // ce qui y est se relit
            return;
        }
    }
    const bool nothing = mState.changes == 0;
    lock.unlock();
    std::error_code ec;
    bool kept = false;
    if (!nothing) {
        write({static_cast<std::uint8_t>(check), static_cast<std::uint8_t>(check >> 8), static_cast<std::uint8_t>(check >> 16), static_cast<std::uint8_t>(check >> 24)});
        out.seekp(static_cast<std::streamoff>(DmxTape::kMagic.size()));
        out.put(1);
    }
    out.close();
    if (nothing) std::filesystem::remove(mDraft, ec);   // un essai pour rien
    else if (out) {
        try {
            UserPaths::putInPlace(mDraft, mFile);
            kept = true;
        } catch (const std::exception& e) {
            std::cerr << "[Lights] " << e.what() << std::endl;
        }
    }
    lock.lock();
    mState.step = nothing ? Step::empty : kept ? Step::kept : Step::failed;
    if (!nothing && !kept) {
        mState.error = kUnwritten;
        mState.file = mDraft.string();
    }
}

} // namespace bbfx::light
