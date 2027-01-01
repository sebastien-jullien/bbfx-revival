#include "PluginHotReloader.h"

#include <iostream>
#include <utility>

#include "PluginManager.h"
#include "../core/FolderOrder.h"

namespace bbfx {

namespace fs = std::filesystem;

PluginHotReloader& PluginHotReloader::instance() {
    static PluginHotReloader inst;
    return inst;
}

void PluginHotReloader::invalidateAll() {
    mLastScan = {};
}

size_t PluginHotReloader::watchedFileCount() const {
    size_t n = 0;
    for (auto& kv : mWatched) n += kv.second.size();
    return n;
}

PluginHotReloader::Dates PluginHotReloader::datesOf(const std::string& id) const {
    Dates dates;
    const auto* info = PluginManager::instance().getPlugin(id);
    if (!info) return dates;
    const auto note = [&](const fs::path& file) {
        std::error_code ec;
        const auto when = fs::last_write_time(file, ec);
        if (!ec) dates[file.string()] = when;
    };
    note(info->directoryPath / "manifest.json");
    note(info->directoryPath / info->manifest.entry);
    for (const auto* sub : { "nodes", "presets" })
        for (const auto& entry : entriesOf(info->directoryPath / sub))
            if (entry.path().extension() == ".lua") note(entry.path());
    return dates;
}

void PluginHotReloader::noteCurrent(const std::string& id) {
    mWatched[id] = datesOf(id);
    mPending.erase(id);
}

void PluginHotReloader::tick() {
    if (!mEnabled) return;
    const auto now = std::chrono::steady_clock::now();
    if (now - mLastScan < std::chrono::milliseconds(500)) return;
    mLastScan = now;
    scan(/*atOnce=*/false);
}

void PluginHotReloader::checkNow() {
    mLastScan = std::chrono::steady_clock::now();
    scan(/*atOnce=*/true);
}

void PluginHotReloader::scan(bool atOnce) {
    auto& pm = PluginManager::instance();
    std::erase_if(mWatched, [&](const auto& watched) { return !pm.getPlugin(watched.first); });
    for (const auto& id : pm.listPlugins()) {
        auto dates = datesOf(id);
        const auto known = mWatched.find(id);
        if (known == mWatched.end()) {          // premier passage : l'état de départ
            mWatched[id] = std::move(dates);
            continue;
        }
        if (known->second == dates) continue;
        known->second = std::move(dates);
        mPending.insert(id);
        mLastChange = std::chrono::steady_clock::now();
    }
    // Une demi-seconde de calme : plusieurs fichiers enregistrés d'affilée ne font qu'un rechargement.
    if (mPending.empty() || (!atOnce && std::chrono::steady_clock::now() - mLastChange < std::chrono::milliseconds(500))) return;
    for (const auto& id : std::exchange(mPending, {})) {
        std::cout << "[HotReloader] reloading plugin " << id << std::endl;
        if (pm.reload(id, mBroken.count(id) > 0)) {
            mBroken.erase(id);
            ++mReloads;
        } else {
            mBroken.insert(id);
            std::cerr << "[HotReloader] reload failed for " << id
                      << " - check Plugin Errors panel" << std::endl;
        }
    }
}

} // namespace bbfx
