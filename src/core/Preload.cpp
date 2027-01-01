#include "Preload.h"
#include "KeptGlState.h"

#include <OgreCodec.h>
#include <OgreMaterialManager.h>
#include <OgrePass.h>
#include <OgreResourceGroupManager.h>
#include <OgreSubMesh.h>
#include <OgreTechnique.h>
#include <OgreTextureManager.h>
#include <OgreTextureUnitState.h>

#include <algorithm>
#include <chrono>
#include <filesystem>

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
    if (mAtOnce || !texture) return true;
    const auto& name = texture->getName();
    if (mReading.contains(name)) {      // d'abord : en route vers la carte, OGRE la croit déjà chargée
        noteWaiting();
        return false;
    }
    if (texture->isLoaded() || texture->isManuallyLoaded() || mRefused.contains(name)) return true;
    if ((texture->getUsage() & Ogre::TU_RENDERTARGET) || texture->getTextureType() != Ogre::TEX_TYPE_2D) return true;
    // Le fichier s'ouvre ici ; seuls sa lecture et son décodage se font à côté.
    const auto stream = Ogre::ResourceGroupManager::getSingleton().openResource(name, texture->getGroup(), nullptr, false);
    if (!stream || !isPicture(name)) return true;
    mReading.emplace(name, Reading{texture, std::async(std::launch::async, [stream, kind = name.substr(name.rfind('.') + 1)] {
        auto image = std::make_unique<Ogre::Image>();
        image->load(stream, kind);
        return fourBytes(std::move(image));
    }), nullptr, std::nullopt});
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

bool Preload::exists(const std::string& name) const {
    std::error_code ec;
    return Ogre::TextureManager::getSingleton().getByName(name, Ogre::RGN_AUTODETECT) || Ogre::ResourceGroupManager::getSingleton().resourceExistsInAnyGroup(name)
        || std::filesystem::is_regular_file(name, ec);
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

/// Quatre octets par point, sans réduction fournie ni conversion demandée : la carte les prend tels quels.
static bool isPlain(const Ogre::Texture& texture, const Ogre::Image& image) {
    return (image.getFormat() == Ogre::PF_X8B8G8R8 || image.getFormat() == Ogre::PF_A8B8G8R8) && image.getNumMipmaps() == 0 && image.getDepth() == 1
        && image.getNumFaces() == 1 && texture.getDesiredFormat() == Ogre::PF_UNKNOWN && texture.getDesiredIntegerBitDepth() == 0 && texture.getGamma() == 1.0f;
}

void Preload::update() {
    ++mFrame;
    // Une seule à la fois est en route vers la carte.
    auto next = std::find_if(mReading.begin(), mReading.end(), [](const auto& one) { return one.second.sending.has_value(); });
    if (next == mReading.end())
        next = std::find_if(mReading.begin(), mReading.end(), [](const auto& one) { return one.second.coming.wait_for(std::chrono::seconds(0)) == std::future_status::ready; });
    if (next == mReading.end()) return;
    auto& [texture, coming, image, sending] = next->second;
    try {
        if (!sending) {
            image = coming.get();
            if (!texture->isLoaded() && !isPlain(*texture, *image)) texture->loadImage(*image);
            if (!texture->isLoaded()) {
                texture->setWidth(image->getWidth());
                texture->setHeight(image->getHeight());
                texture->setDepth(1);
                texture->setFormat(image->getFormat());
                texture->createInternalResources();     // sa place est faite : pour OGRE, elle est chargée
                sending.emplace(image->getData(), static_cast<int>(image->getWidth()), static_cast<int>(image->getHeight()), GL_RGBA, GL_UNSIGNED_BYTE, 4);
            }
        }
        if (sending) {
            const KeptGlState kept;
            gl::load();
            glBindTexture(GL_TEXTURE_2D, gl::idOf(texture));
            while (!sending->step())
                if (!mAtOnce) return;
            if (texture->getNumMipmaps() > 0) gl::GenerateMipmap(GL_TEXTURE_2D);
        }
    } catch (const std::exception&) {
        mRefused.insert(texture->getName());
    }
    mReading.erase(next);
}

void Preload::release() {
    mReading.clear();       // attend les lectures en cours
}

} // namespace bbfx
