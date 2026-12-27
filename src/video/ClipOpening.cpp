#include "ClipOpening.h"
#include "../core/Preload.h"
#include <chrono>
#include <utility>
#include <vector>

namespace bbfx {

static bool isOver(const std::future<TheoraClip::Opened>& opened) {
    return opened.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
}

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

void ClipOpening::cancel() {
    // Un fil ne s'interrompt pas : il finit de son côté, sans que personne ne l'attende.
    static std::vector<std::future<TheoraClip::Opened>> sLeft;
    std::erase_if(sLeft, isOver);
    if (mOpened.valid() && !isOver(mOpened)) sLeft.push_back(std::move(mOpened));
    mOpened = {};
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
