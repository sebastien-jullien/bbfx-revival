#include "TextureBlitter.h"
#include <algorithm>
#include <cstring>
#include <vector>

namespace bbfx {

using namespace Ogre;

TextureBlitter::TextureBlitter(const string& textureName)
    : mTextureName(textureName) {
    mTexture = TextureManager::getSingleton().createManual(
        mTextureName,
        ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME,
        TEX_TYPE_2D,
        512, 512, 1, 0,
        PF_X8R8G8B8,
        TU_DYNAMIC_WRITE_ONLY);
}

TextureBlitter::~TextureBlitter() {
    mTexture.reset();
    // Retire la texture manuelle du TextureManager (mTexture.reset() seul ne fait
    // que lâcher la ref locale → la texture reste enregistrée = fuite).
    auto& tm = TextureManager::getSingleton();
    if (!mTextureName.empty() && tm.getByName(mTextureName, ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME))
        tm.remove(mTextureName, ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
}

void TextureBlitter::blit(float r, float g, float b, float a, int pattern) {
    auto buffer = mTexture->getBuffer();
    buffer->lock(HardwareBuffer::HBL_DISCARD);
    const PixelBox& pb = buffer->getCurrentLock();

    size_t height = pb.getHeight();
    size_t width = pb.getWidth();
    const PixelFormat pf = pb.format;
    size_t pixelSize = PixelUtil::getNumElemBytes(pf);
    size_t rowStride = pb.rowPitch * pixelSize; // rowPitch en éléments → octets

    const ColourValue fg(r, g, b, a);
    const ColourValue bg(0, 0, 0, a);
    const size_t cell = 32; // taille de cellule pour checker / stripes

    const auto colourAt = [&](size_t x, size_t y) {
        const auto ramp = [&](size_t at, size_t size) {
            const float t = size > 1 ? float(at) / float(size - 1) : 0.0f;
            return ColourValue(r * t, g * t, b * t, a);
        };
        switch (pattern) {
            case 1:  return ((x / cell + y / cell) & 1) ? bg : fg;  // damier
            case 2:  return ramp(x, width);                         // dégradé horizontal
            case 3:  return ramp(y, height);                        // dégradé vertical
            case 4:  return ((y / cell) & 1) ? bg : fg;             // bandes horizontales
            case 5:  return ((x / cell) & 1) ? bg : fg;             // bandes verticales
            default: return fg;                                     // uni
        }
    };
    // Une ligne ne se recalcule que si elle diffère de la précédente.
    std::vector<unsigned char> line(width * pixelSize);
    const bool sameAcross = pattern != 1 && pattern != 2 && pattern != 5;
    const bool sameDown = pattern != 1 && pattern != 3 && pattern != 4;
    auto* row = static_cast<unsigned char*>(pb.data);
    for (size_t y = 0; y < height; y++, row += rowStride) {
        if (y == 0 || (!sameDown && (pattern == 3 || y % cell == 0))) {
            const size_t distinct = sameAcross ? 1 : width;
            for (size_t x = 0; x < distinct; x++) PixelUtil::packColour(colourAt(x, y), pf, &line[x * pixelSize]);
            for (size_t done = distinct * pixelSize; done < line.size(); done *= 2)
                memcpy(&line[done], line.data(), std::min(done, line.size() - done));
        }
        memcpy(row, line.data(), line.size());
    }
    buffer->unlock();
}

} // namespace bbfx
