#include "Preload.h"

#include <OgreCodec.h>
#include <OgreMaterialManager.h>
#include <OgrePass.h>
#include <OgreResourceGroupManager.h>
#include <OgreSubMesh.h>
#include <OgreTechnique.h>
#include <OgreTextureManager.h>
#include <OgreTextureUnitState.h>

#include <chrono>

namespace bbfx {

Preload& Preload::instance() {
    static Preload one;
    return one;
}

/// Trois octets par point deviennent quatre : la carte les prend tels quels, sans arrêter l'image pour les convertir.
static std::unique_ptr<Ogre::Image> fourBytes(std::unique_ptr<Ogre::Image> image) {
    if (image->getFormat() != Ogre::PF_BYTE_RGB || image->getNumMipmaps() > 0 || image->getDepth() > 1 || image->getNumFaces() > 1) return image;
    auto wide = std::make_unique<Ogre::Image>(Ogre::PF_X8B8G8R8, image->getWidth(), image->getHeight());
    const auto* from = image->getData();
    auto* to = wide->getData();
    for (std::size_t i = 0, count = std::size_t{image->getWidth()} * image->getHeight(); i < count; ++i, from += 3, to += 4) {
        to[0] = from[0];
        to[1] = from[1];
        to[2] = from[2];
        to[3] = 255;
    }
    return wide;
}

/// Un nom de fichier qu'OGRE sait décoder.
static bool isPicture(const std::string& name) {
    const auto dot = name.rfind('.');
    return dot != std::string::npos && Ogre::Codec::isCodecRegistered(name.substr(dot + 1));
}

bool Preload::ready(const Ogre::TexturePtr& texture) {
    if (mAtOnce || !texture || texture->isLoaded() || texture->isManuallyLoaded()) return true;
    if ((texture->getUsage() & Ogre::TU_RENDERTARGET) || texture->getTextureType() != Ogre::TEX_TYPE_2D) return true;
    const auto& name = texture->getName();
    if (mRefused.contains(name)) return true;
    if (mReading.contains(name)) {
        noteWaiting();
        return false;
    }
    // Le fichier s'ouvre ici ; seuls sa lecture et son décodage se font à côté.
    const auto stream = Ogre::ResourceGroupManager::getSingleton().openResource(name, texture->getGroup(), nullptr, false);
    if (!stream || !isPicture(name)) return true;
    mReading.emplace(name, Reading{texture, std::async(std::launch::async, [stream, kind = name.substr(name.rfind('.') + 1)] {
        auto image = std::make_unique<Ogre::Image>();
        image->load(stream, kind);
        return fourBytes(std::move(image));
    })});
    noteWaiting();
    return false;
}

bool Preload::ready(const Ogre::MaterialPtr& material) {
    if (mAtOnce || !material || material->isLoaded()) return true;
    bool all = true;
    for (const auto* technique : material->getTechniques())
        for (const auto* pass : technique->getPasses())
            for (const auto* unit : pass->getTextureUnitStates())
                for (unsigned frame = 0; frame < unit->getNumFrames(); ++frame)      // par le nom : demander la texture la chargerait
                    if (!ready(Ogre::TextureManager::getSingleton().getByName(unit->getFrameTextureName(frame), material->getGroup()))) all = false;
    return all;
}

bool Preload::readyPicture(const std::string& name) {
    if (mAtOnce || !isPicture(name)) return true;
    auto& textures = Ogre::TextureManager::getSingleton();
    auto texture = textures.getByName(name, Ogre::RGN_AUTODETECT);
    auto& groups = Ogre::ResourceGroupManager::getSingleton();
    if (!texture && groups.resourceExistsInAnyGroup(name)) texture = textures.create(name, groups.findGroupContainingResource(name));
    return ready(texture);
}

bool Preload::ready(const std::string& materialName) {
    return mAtOnce || ready(Ogre::MaterialManager::getSingleton().getByName(materialName, Ogre::RGN_AUTODETECT));
}

bool Preload::ready(const Ogre::Mesh& mesh) {
    bool all = true;
    for (const auto* part : mesh.getSubMeshes())
        if (!ready(part->getMaterial())) all = false;
    return all;
}

void Preload::update() {
    ++mFrame;
    for (auto it = mReading.begin(); it != mReading.end(); ++it) {
        if (it->second.image.wait_for(std::chrono::seconds(0)) != std::future_status::ready) continue;
        auto [texture, reading] = std::move(it->second);
        mReading.erase(it);
        try {
            const auto image = reading.get();
            if (!texture->isLoaded()) texture->loadImage(*image);
        } catch (const std::exception&) {
            mRefused.insert(texture->getName());
        }
        return;
    }
}

void Preload::release() {
    mReading.clear();       // attend les lectures en cours
}

} // namespace bbfx
