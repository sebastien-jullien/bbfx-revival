#include "TextureBlitter.h"
#include "../core/KeptGlState.h"

namespace bbfx {

static constexpr int kSize = 512;

TextureBlitter::TextureBlitter(const string& textureName) { mTexture.ensure(textureName, kSize, kSize); }

void TextureBlitter::blit(float r, float g, float b, float a, int pattern) {
    const KeptGlState kept;
    gl::drawInto(gl::idOf(mTexture.get()), kSize, kSize);
    if (!mProgram.use()) return;
    mProgram.set("color", Ogre::Vector4(r, g, b, a)).set("pattern", pattern).set("size", static_cast<float>(kSize));
    gl::drawScreen();
}

} // namespace bbfx
