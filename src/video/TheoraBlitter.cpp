#include "TheoraBlitter.h"
#include "../core/KeptGlState.h"

#include <OgreMaterialManager.h>
#include <OgrePass.h>
#include <OgreTechnique.h>

#include <algorithm>

namespace bbfx {

void VideoPlanes::copy(const th_ycbcr_buffer planes) {
    std::size_t size = 0;
    for (int i = 0; i < 3; ++i) {
        width[i] = planes[i].width;
        height[i] = planes[i].height;
        size += static_cast<std::size_t>(width[i]) * height[i];
    }
    bytes.resize(size);
    auto* to = bytes.data();
    for (int i = 0; i < 3; ++i)
        for (int row = 0; row < height[i]; ++row, to += width[i])
            std::copy_n(planes[i].data + static_cast<std::ptrdiff_t>(planes[i].stride) * row, width[i], to);
}

std::size_t VideoPlanes::offset(int plane) const {
    std::size_t at = 0;
    for (int i = 0; i < plane; ++i) at += static_cast<std::size_t>(width[i]) * height[i];
    return at;
}

std::array<float, 3> VideoPlanes::mean() const {
    // Un point sur 61 suffit, sans tomber sur un motif régulier.
    std::array<double, 3> sum{};
    for (int i = 0; i < 3; ++i) {
        const auto* from = bytes.data() + offset(i);
        const int size = width[i] * height[i];
        long long total = 0;
        int count = 0;
        for (int at = 0; at < size; at += 61, ++count) total += from[at];
        sum[i] = count ? static_cast<double>(total) / count : 128.0;
    }
    const double y = 1.164 * (sum[0] - 16.0), cb = sum[1] - 128.0, cr = sum[2] - 128.0;
    const auto part = [](double v) { return static_cast<float>(std::clamp(v / 255.0, 0.0, 1.0)); };
    return {part(y + 1.596 * cr), part(y - 0.391 * cb - 0.813 * cr), part(y + 2.018 * cb)};
}

TheoraBlitter::TheoraBlitter(const std::string& textureName, int width, int height)
    : mTextureName(textureName), mMaterialName(textureName + "_mat"), mWidth(width), mHeight(height)
{
    mTexture.rebuild(mTextureName, static_cast<unsigned>(width), static_cast<unsigned>(height), Ogre::PF_BYTE_RGBA, Ogre::TU_RENDERTARGET);
    auto material = Ogre::MaterialManager::getSingleton().create(mMaterialName, "General");
    auto* pass = material->getTechnique(0)->getPass(0);
    pass->createTextureUnitState(mTextureName);
    pass->setLightingEnabled(false);
}

TheoraBlitter::~TheoraBlitter() {
    if (mBuffer) gl::DeleteBuffers(1, &mBuffer);
    // OGRE garde ses matières tant qu'on ne les retire pas : le même fichier ne pourrait pas se rouvrir.
    auto& materials = Ogre::MaterialManager::getSingleton();
    if (materials.getByName(mMaterialName)) materials.remove(mMaterialName);
}

void TheoraBlitter::upload(const VideoPlanes& image, int left, int top) {
    const KeptGlState kept;
    // Les octets partent dans un tampon neuf : la carte les prend quand elle veut, on ne l'attend pas.
    if (!mBuffer) gl::GenBuffers(1, &mBuffer);
    gl::BindBuffer(GL_PIXEL_UNPACK_BUFFER, mBuffer);
    gl::BufferData(GL_PIXEL_UNPACK_BUFFER, static_cast<GLsizeiptr>(image.bytes.size()), image.bytes.data(), GL_STREAM_DRAW);
    GLint alignment = 4;
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &alignment);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    for (int i = 0; i < 3; ++i) {
        // `ensure` remplit une texture neuve de noir : le tampon ne doit pas être actif à ce moment-là.
        gl::BindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
        mPlanes[i].ensure(image.width[i], image.height[i], GL_R8);
        gl::BindBuffer(GL_PIXEL_UNPACK_BUFFER, mBuffer);
        glBindTexture(GL_TEXTURE_2D, mPlanes[i].id());
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, image.width[i], image.height[i], GL_RED, GL_UNSIGNED_BYTE, reinterpret_cast<const void*>(image.offset(i)));
    }
    glPixelStorei(GL_UNPACK_ALIGNMENT, alignment);
    gl::BindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);

    gl::drawInto(gl::idOf(mTexture.get()), mWidth, mHeight);
    if (!mProgram.use()) return;
    mProgram.read("lumaTex", mPlanes[0].id()).read("blueTex", mPlanes[1].id()).read("redTex", mPlanes[2].id())
        .set("corner", static_cast<float>(left), static_cast<float>(top))
        .set("lumaSize", static_cast<float>(image.width[0]), static_cast<float>(image.height[0]));
    gl::drawScreen();
}

} // namespace bbfx
