#include "TextureThumbnailCache.h"
#include "../core/Gl.h"
#include "../core/Preload.h"
#include <OgreTextureManager.h>
#include <OgreTexture.h>
#include <OgreResourceGroupManager.h>
#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#  include <GL/gl.h>
#else
#  include <GL/gl.h>
#endif
#include <iostream>
#include <cstring>

namespace bbfx {

TextureThumbnailCache::TextureThumbnailCache() {
    createPlaceholder();
}

TextureThumbnailCache::~TextureThumbnailCache() {
    invalidate();
    if (mPlaceholder) {
        GLuint id = static_cast<GLuint>(mPlaceholder);
        glDeleteTextures(1, &id);
        mPlaceholder = 0;
    }
}

void TextureThumbnailCache::createPlaceholder() {
    // Create a simple grey checkerboard placeholder
    const int sz = kThumbSize;
    std::vector<unsigned char> pixels(sz * sz * 4);
    for (int y = 0; y < sz; ++y) {
        for (int x = 0; x < sz; ++x) {
            int idx = (y * sz + x) * 4;
            unsigned char c = ((x / 8 + y / 8) % 2 == 0) ? 80 : 60;
            pixels[idx] = c; pixels[idx+1] = c; pixels[idx+2] = c; pixels[idx+3] = 255;
        }
    }
    // Draw a "?" in the center (simplified: just a small lighter block)
    for (int y = 24; y < 40; ++y) {
        for (int x = 24; x < 40; ++x) {
            int idx = (y * sz + x) * 4;
            pixels[idx] = 140; pixels[idx+1] = 140; pixels[idx+2] = 140; pixels[idx+3] = 255;
        }
    }
    GLuint glId;
    glGenTextures(1, &glId);
    glBindTexture(GL_TEXTURE_2D, glId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, sz, sz, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    glBindTexture(GL_TEXTURE_2D, 0);
    mPlaceholder = static_cast<ImTextureID>(glId);
}

ImTextureID TextureThumbnailCache::getThumbnail(const std::string& name) {
    // Elle se lit à part ; le damier la remplace en attendant.
    if (name.empty() || mBroken.contains(name) || !Preload::instance().readyPicture(name)) return mPlaceholder;
    try {
        auto& textures = Ogre::TextureManager::getSingleton();
        auto& groups = Ogre::ResourceGroupManager::getSingleton();
        auto texture = textures.getByName(name, Ogre::RGN_AUTODETECT);
        if (!texture) {
            if (!groups.resourceExistsInAnyGroup(name)) return mPlaceholder;     // elle peut encore arriver
            texture = textures.create(name, groups.findGroupContainingResource(name));
        }
        if (!texture->isLoaded()) texture->load();
        // Le numéro se relit à chaque image : une texture qui change de taille en change aussi.
        if (const auto id = gl::idOf(texture)) return static_cast<ImTextureID>(id);
    } catch (const std::exception& e) {
        std::cerr << "[ThumbCache] Failed to load texture '" << name << "': " << e.what() << std::endl;
    }
    mBroken.insert(name);
    return mPlaceholder;
}

void TextureThumbnailCache::invalidate() { mBroken.clear(); }

} // namespace bbfx
