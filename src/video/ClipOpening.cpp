#include "ClipOpening.h"
#include "../core/LeftRunning.h"
#include "../core/Preload.h"
#include <utility>

namespace bbfx {

ClipOpening::~ClipOpening() { cancel(); }

ClipOpening& ClipOpening::operator=(ClipOpening&& other) noexcept {
    cancel();
    mOpened = std::move(other.mOpened);
    mDropped = std::move(other.mDropped);
    return *this;
}

void ClipOpening::start(const std::string& filename) {
    cancel();
    mDropped = std::make_shared<std::atomic<bool>>(false);
    mOpened = std::async(std::launch::async, [filename, dropped = mDropped] {
        auto opened = TheoraClip::openFile(filename);
        if (*dropped) return TheoraClip::Opened{};      // abandonnée : son fichier se referme ici
        return opened;
    });
}

void ClipOpening::cancel() {
    if (mDropped) *mDropped = true;
    leaveRunning(mOpened);
}

std::unique_ptr<TheoraClip> ClipOpening::take(const std::string& instanceTag) {
    if (!mOpened.valid()) return nullptr;
    auto& preload = Preload::instance();
    if (!preload.isAtOnce() && !isOver(mOpened)) {
        preload.noteWaiting();
        return nullptr;
    }
    return std::make_unique<TheoraClip>(mOpened.get(), instanceTag);
}

} // namespace bbfx
