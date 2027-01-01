#pragma once

#include "TheoraClip.h"
#include <atomic>
#include <future>
#include <memory>
#include <string>

namespace bbfx {

/// Ouvre une vidéo dans un autre fil : la lire, faire son index et décoder sa première image prend du temps,
/// et l'image du show ne doit pas l'attendre.
class ClipOpening {
public:
    ClipOpening() = default;
    ClipOpening(ClipOpening&&) = default;
    ClipOpening& operator=(ClipOpening&& other) noexcept;
    ~ClipOpening();

    void start(const std::string& filename);
    void cancel();
    bool isActive() const { return mOpened.valid(); }
    /// La vidéo dès qu'elle est prête, nul d'ici là. Lève si elle ne peut pas être lue.
    /// À l'export et à l'ouverture d'un projet, attend qu'elle le soit (voir `Preload::setAtOnce`).
    std::unique_ptr<TheoraClip> take(const std::string& instanceTag);

private:
    std::future<TheoraClip::Opened> mOpened;
    std::shared_ptr<std::atomic<bool>> mDropped;      // levé quand personne n'attend plus la vidéo
};

} // namespace bbfx
