#pragma once

#include <functional>
#include <string>
#include <vector>

namespace bbfx {

class Takes;

/// Les prises enregistrées avec REC : les rejouer, en faire une vidéo ou des pistes (OBJ-360-720 à 722).
class TakesMenu {
public:
    explicit TakesMenu(Takes& takes) : mTakes(takes) {}

    /// Le bouton de la timeline et son menu.
    void render();

    std::function<void(const std::string& file)> onPlay, onVideo, onTracks;

private:
    struct Entry { std::string file, name, about; };
    void refresh();

    Takes& mTakes;
    std::vector<Entry> mEntries;
};

} // namespace bbfx
