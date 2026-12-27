#include "ImageLoader.h"

#include <filesystem>
#include <fstream>
#include <iostream>

#include <OgreDataStream.h>
#include <OgreImage.h>
#include <OgreResourceGroupManager.h>
#include <OgreTexture.h>
#include <OgreTextureManager.h>

namespace bbfx {

std::string ImageLoader::load(const std::string& source) {
    if (source.empty()) return {};

    auto& tm = Ogre::TextureManager::getSingleton();
    try {
        // Un fichier est chargé sous son chemin complet : deux dossiers peuvent contenir le même
        // nom. Le reste est un nom de texture déjà connu d'OGRE.
        std::error_code ec;
        const std::filesystem::path path = std::filesystem::absolute(source, ec);
        if (!std::filesystem::is_regular_file(path, ec)) {
            auto known = tm.getByName(source);
            if (!known) known = tm.load(source, Ogre::ResourceGroupManager::AUTODETECT_RESOURCE_GROUP_NAME);
            return known ? known->getName() : std::string();
        }
        const std::string name = path.generic_string();
        if (auto existing = tm.getByName(name)) return existing->getName();
        auto* file = OGRE_NEW_T(std::ifstream, Ogre::MEMCATEGORY_GENERAL)(path, std::ios::binary);
        Ogre::DataStreamPtr stream(OGRE_NEW Ogre::FileStreamDataStream(name, file, true));
        std::string type = path.extension().string();
        Ogre::Image image;
        image.load(stream, type.empty() ? type : type.substr(1));
        return tm.loadImage(name, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME, image)->getName();
    } catch (const std::exception& e) {
        std::cerr << "[ImageLoader] cannot load " << source << ": " << e.what() << std::endl;
    }
    return {};
}

void ImageLoader::release(const std::string& textureName) {
    // Un script peut garder son image jusqu'après la fermeture d'OGRE, qui l'a déjà libérée.
    auto* tm = Ogre::TextureManager::getSingletonPtr();
    if (textureName.empty() || !tm) return;
    try {
        auto tex = tm->getByName(textureName);
        if (tex) tm->remove(tex);
    } catch (...) {}
}

} // namespace bbfx
