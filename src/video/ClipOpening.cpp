#include "ClipOpening.h"
#include "../core/LeftRunning.h"
#include "../core/Preload.h"
#include <utility>

namespace bbfx {

ClipOpening::~ClipOpening() { cancel(); }

ClipOpening& ClipOpening::operator=(ClipOpening&& other) noexcept {
    cancel();
    mOpened = std::move(other.mOpened);
    return *this;
}

void ClipOpening::start(const std::string& filename) {
    cancel();
    mOpened = std::async(std::launch::async, [filename] { return TheoraClip::openFile(filename); });
}

void ClipOpening::cancel() { leaveRunning(mOpened); }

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
