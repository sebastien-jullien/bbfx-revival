#pragma once

#include "../../core/Meter.h"

#include <cstdint>
#include <map>
#include <memory>
#include <utility>

namespace bbfx {

/// Des textures de travail, un jeu par taille d'image. Plusieurs vues se dessinent dans la même image (sortie avec sa
/// caméra, scène en préparation) : chacune retrouve les siennes, rien n'est refait. Un jeu inutile depuis un moment est rendu.
template <class Set>
class BySize {
public:
    Set& at(std::uint32_t width, std::uint32_t height) {
        const unsigned now = Meter::instance().getFrame();
        auto& kept = mSets[{width, height}];
        if (!kept.set) kept.set = std::make_unique<Set>();
        kept.used = now;
        std::erase_if(mSets, [now](const auto& one) { return now - one.second.used > kPatience; });
        return *kept.set;
    }
    void clear() { mSets.clear(); }
    std::size_t size() const { return mSets.size(); }

private:
    static constexpr unsigned kPatience = 90;       // images
    struct Kept { std::unique_ptr<Set> set; unsigned used = 0; };
    std::map<std::pair<std::uint32_t, std::uint32_t>, Kept> mSets;
};

} // namespace bbfx
