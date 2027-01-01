#include "ImageLoader.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>

#include <OgreDataStream.h>
#include <OgreImage.h>
#include <OgreResourceGroupManager.h>
#include <OgreTexture.h>
#include <OgreTextureManager.h>

namespace bbfx {

namespace {
/// Ce qui a été lu d'un fichier : combien le montrent. Le reste est aux contenus de BBFx, et ne se retire pas.
std::map<std::string, int> sUsers;
}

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
            if (!known) {
                // Demandée à OGRE, une image absente y laisserait une texture vide de ce nom, que d'autres croiraient trouvée.
                if (!Ogre::ResourceGroupManager::getSingleton().resourceExistsInAnyGroup(source)) {
                    std::cerr << "[ImageLoader] cannot load " << source << ": not found" << std::endl;
                    return {};
                }
                known = tm.load(source, Ogre::ResourceGroupManager::AUTODETECT_RESOURCE_GROUP_NAME);
            }
            return known ? known->getName() : std::string();
        }
        const std::string name = path.generic_string();
        if (auto existing = tm.getByName(name)) {
            if (const auto known = sUsers.find(name); known != sUsers.end()) ++known->second;
            return existing->getName();
        }
        auto* file = OGRE_NEW_T(std::ifstream, Ogre::MEMCATEGORY_GENERAL)(path, std::ios::binary);
        Ogre::DataStreamPtr stream(OGRE_NEW Ogre::FileStreamDataStream(name, file, true));
        std::string type = path.extension().string();
        Ogre::Image image;
        image.load(stream, type.empty() ? type : type.substr(1));
        tm.loadImage(name, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME, image);
        sUsers[name] = 1;
        return name;
    } catch (const std::exception& e) {
        std::cerr << "[ImageLoader] cannot load " << source << ": " << e.what() << std::endl;
    }
    return {};
}

void ImageLoader::share(const std::string& textureName) { ++sUsers[textureName]; }

void ImageLoader::release(const std::string& textureName) {
    const auto known = sUsers.find(textureName);
    if (known == sUsers.end() || --known->second > 0) return;      // un contenu de BBFx, ou montrée ailleurs
    sUsers.erase(known);
    // Un script peut garder son image jusqu'après la fermeture d'OGRE, qui l'a déjà libérée.
    auto* tm = Ogre::TextureManager::getSingletonPtr();
    if (!tm) return;
    try {
        auto tex = tm->getByName(textureName);
        if (tex) tm->remove(tex);
    } catch (...) {}
}

} // namespace bbfx
