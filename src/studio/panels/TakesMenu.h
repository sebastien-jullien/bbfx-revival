#pragma once

#include <filesystem>
#include <functional>
#include <future>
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
    struct Entry {
        std::string file, name, error;
        std::filesystem::file_time_type written;
        int seconds = -1;           ///< pas encore lue
        long long gestures = 0;
    };
    /// Relève les prises du dossier ; celles qui n'ont pas changé gardent ce qui en a été lu.
    void refresh();
    /// Range la prise qui vient d'être lue, et demande la suivante : une longue prise n'arrête pas l'image.
    void follow();

    Takes& mTakes;
    std::vector<Entry> mEntries;
    std::future<Entry> mReading;
};

} // namespace bbfx
