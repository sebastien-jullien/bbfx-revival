#pragma once

#include "../core/AnimationNode.h"
#include "../core/Gl.h"
#include "../core/ParamSpec.h"
#include "OwnedTexture.h"

#include <array>
#include <string>
#include <vector>

namespace bbfx {

class AudioCaptureNode;

/// Texture où le spectre du son défile : la colonne de droite est l'instant présent. Le processeur
/// calcule le spectre du moment et le confie à la carte, qui peint toute l'image.
///
/// Sans `AudioCaptureNode` relié, un signal d'essai avance avec `time_offset`.
class SpectrogramTextureNode : public AnimationNode {
public:
    enum class FreqScale { Linear, Log, Mel };
    enum class IntensityScale { Linear, Log, Db };
    enum class Colormap { Grayscale, Viridis, Plasma, Magma };

    explicit SpectrogramTextureNode(const std::string& name);
    ~SpectrogramTextureNode() override;

    void update() override;
    void restartAt(double) override { mRestart = true; }
    void cleanup() override;
    std::string getTypeName() const override { return "SpectrogramTextureNode"; }

    Ogre::TexturePtr getTexture() const { return mTex.get(); }
    const std::string& getTextureName() const { return mTexName; }
    /// Prochaine colonne à remplacer dans l'anneau.
    int getScrollOffset() const { return mScrollOffset; }

private:
    AudioCaptureNode* findAudio();

    ParamSpec mSpec;
    OwnedTexture mTex;
    std::string mTexName;
    gl::Texture mLevels;                ///< anneau des spectres : une colonne par soixantième de seconde, une ligne par fréquence
    gl::Program mProgram{"spectrogram.frag"};
    Colormap mColormap = Colormap::Grayscale;
    int mScrollOffset = 0;
    double mOwed = 0.0;                 ///< temps pas encore écrit, en colonnes
    bool mRestart = false;
};

} // namespace bbfx
