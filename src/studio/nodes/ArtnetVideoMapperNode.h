#pragma once

#include "../../core/NodeSettings.h"
#include "../../fx/SmallPicture.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace bbfx {

/// Vidéo vers LED : une image ramenée à une grille de LED, dans l'ordre du câble, puis répartie sur autant d'univers qu'il faut.
/// Une LED ne se coupe pas entre deux univers : 170 LED RGB ou 128 LED RGBW par univers.
class ArtnetVideoMapperNode : public AnimationNode {
public:
    explicit ArtnetVideoMapperNode(const std::string& name);
    void update() override;
    void cleanup() override;
    void restartAt(double seconds) override;
    std::string getTypeName() const override { return "ArtnetVideoMapperNode"; }

    int getLastPacketCount() const { return static_cast<int>(mUniverses.size()); }
    /// Les octets du mur entier, dans l'ordre des LED.
    const std::vector<std::uint8_t>& getLastReorderedBuffer() const { return mOrdered; }
    /// Pour les essais : l'image, en rouge, vert, bleu, ligne par ligne, à la place d'une source reliée.
    void _setSourcePixels(const std::vector<std::uint8_t>& rgb);
    /// Range les points dans l'ordre du câble, une liste d'octets par univers. N'envoie rien.
    std::vector<std::vector<std::uint8_t>> processToUniverses();

private:
    /// Tout ce dont dépendent les octets, l'image à part.
    struct Wall {
        int wide = 0, high = 0, layout = 0, format = 0, first = 1;
        bool brightest = false;
        float gamma = 0.0f;
        bool operator==(const Wall&) const = default;
    };
    Wall wall() const;
    int whole(const char* name, int low, int high) const;
    int pick(const char* name) const;
    bool look(const Wall& wall);

    ParamSpec mSpec;
    SmallPicture mSmall;
    std::string mShown;                                 // la texture lue ; l'ancienne reste tant que la neuve se charge
    std::vector<std::uint8_t> mSource, mOrdered;
    std::vector<std::vector<std::uint8_t>> mUniverses;
    Wall mWall;
    double mDue = 0.0;                                  // prochaine lecture
    bool mTaught = false;                               // l'image vient de `_setSourcePixels`
};

} // namespace bbfx
