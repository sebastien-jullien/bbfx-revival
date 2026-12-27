#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace bbfx {

struct SeekEntry {
    std::int64_t fileOffset;    ///< page Ogg où commence l'image
    float start;                ///< début de son affichage, en secondes
};

/// Table des images d'une vidéo, gardée sur le disque d'une fois sur l'autre.
class TheoraSeekMap {
public:
    void addFrame(std::int64_t fileOffset, float start, bool keyframe);

    bool empty() const { return mEntries.empty(); }
    int size() const { return static_cast<int>(mEntries.size()); }
    const SeekEntry& at(int index) const { return mEntries.at(index); }

    /// Dernière image clé jusqu'à `index` compris (0 s'il n'y en a pas).
    int keyframeBefore(int index) const;
    /// Nombre d'images clés qui commencent dans la même page que `keyframe`, avant elle.
    int keyframesBeforeInPage(int keyframe) const;
    /// À appeler après le dernier `addFrame`, avec la durée lue dans le fichier.
    void finish(float duration, float frameRate);
    /// Image affichée à l'instant `seconds`.
    int frameAt(double seconds) const;
    /// Début de l'image `index` ; après la dernière, durée de la vidéo.
    double startOf(int index) const;

    bool serialize(const std::string& filepath, std::size_t sourceFileSize) const;
    bool deserialize(const std::string& filepath, std::size_t sourceFileSize);
    static std::string cacheFilename(const std::string& videoFilename);

private:
    std::vector<SeekEntry> mEntries;
    std::vector<int> mKeyframes;
    float mDuration = 0.0f;
};

} // namespace bbfx
