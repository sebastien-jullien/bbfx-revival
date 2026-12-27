#pragma once

#include "../core/Gl.h"
#include "../fx/OwnedTexture.h"

#include <OgreMaterial.h>
#include <OgreVector.h>

#include <string>

namespace bbfx {

/// Une image retravaillée par la carte graphique : incrustation, et grain d'un écran.
class PictureLook {
public:
    enum Key { kNone, kColor, kDark, kLight };          ///< ce qui devient transparent
    enum Screen { kPlain, kTube, kDiodes };

    struct Setting {
        int key = kNone;
        Ogre::Vector3 color{0.0f, 1.0f, 0.0f};
        float reach = 0.3f, soft = 0.1f, spill = 1.0f;
        int screen = kPlain;
        float lines = 240.0f, strength = 1.0f;
        bool operator==(const Setting&) const = default;
        bool isPlain() const { return key == kNone && screen == kPlain; }
    };

    explicit PictureLook(const std::string& name);
    ~PictureLook();

    /// Recalcule l'image. `time` en secondes fait vivre l'écran cathodique.
    void draw(const Ogre::TexturePtr& source, const Setting& setting, float time);

    const std::string& getTextureName() const { return mName; }
    const std::string& getMaterialName() const { return mMaterialName; }

private:
    std::string mName, mMaterialName;
    OwnedTexture mTexture;
    Ogre::MaterialPtr mMaterial;
    gl::Program mProgram{"picture_look.frag"};
};

} // namespace bbfx
