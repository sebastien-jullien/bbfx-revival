#include "Picture.h"
#include "../core/Animator.h"
#include "../core/Engine.h"
#include "../core/ParamSpec.h"
#include "../media/ImageLoader.h"

#include <OgreCamera.h>
#include <OgreMaterialManager.h>
#include <OgrePass.h>
#include <OgreRectangle2D.h>
#include <OgreRenderTexture.h>
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>
#include <OgreTechnique.h>
#include <OgreTextureManager.h>
#include <OgreTextureUnitState.h>
#include <OgreViewport.h>

#include <algorithm>

namespace bbfx {

std::string pictureOf(const AnimationNode& node) {
    const auto* spec = node.getParamSpec();
    if (!spec || !node.isEnabled()) return {};
    for (const char* mirror : {"texture_out", "current_texture", "texture"})
        if (const auto* p = spec->getParam(mirror); p && !p->stringVal.empty()) return p->stringVal;
    // Une vidéo ou un mélange montrent une matière : sa première texture est l'image.
    const auto* p = spec->getParam("material_out");
    if (!p || p->stringVal.empty()) return {};
    const auto material = Ogre::MaterialManager::getSingleton().getByName(p->stringVal, Ogre::RGN_AUTODETECT);
    if (!material || !material->getNumTechniques() || !material->getTechnique(0)->getNumPasses()) return {};
    const auto& units = material->getTechnique(0)->getPass(0)->getTextureUnitStates();
    return units.empty() ? std::string() : units[0]->getTextureName();
}

std::string linkedPicture(const AnimationNode& node, const char* port) {
    auto* animator = Animator::instance();
    if (!animator) return {};
    for (const auto* source : animator->getSourceNodes(node.getInputs().at(port)))
        if (source)
            if (auto name = pictureOf(*source); !name.empty()) return name;
    return {};
}

bool linkedSeeThrough(const AnimationNode& node, const char* port) {
    auto* animator = Animator::instance();
    if (!animator) return false;
    for (const auto* source : animator->getSourceNodes(node.getInputs().at(port))) {
        if (!source || pictureOf(*source).empty()) continue;
        const auto* spec = source->getParamSpec();
        const auto* key = spec ? spec->getParam("key") : nullptr;
        return key && key->type == ParamType::ENUM && key->stringVal != "none";
    }
    return false;
}

Ogre::TexturePtr pictureTexture(const std::string& name) {
    if (name.empty()) return nullptr;
    auto& textures = Ogre::TextureManager::getSingleton();
    auto texture = textures.getByName(name, Ogre::RGN_AUTODETECT);
    if (!texture && Ogre::ResourceGroupManager::getSingleton().resourceExistsInAnyGroup(name))
        texture = textures.create(name, Ogre::ResourceGroupManager::getSingleton().findGroupContainingResource(name));
    if (!texture) {
        const auto loaded = ImageLoader::load(name);
        return loaded.empty() ? nullptr : textures.getByName(loaded, Ogre::RGN_AUTODETECT);
    }
    if (!texture->isLoaded() && !texture->isManuallyLoaded()) {
        try { texture->load(); } catch (const Ogre::Exception&) { return nullptr; }     // fichier abîmé : OGRE l'a écrit au journal
    }
    return texture->getWidth() ? texture : nullptr;
}

// ── Une matière à plat ──

struct MaterialPicture::Table {
    Ogre::SceneManager* scene;
    Ogre::Rectangle2D sheet{true};
    Table() : scene(Engine::instance()->createStageScene()) {
        sheet.setCorners(-1.0f, 1.0f, 1.0f, -1.0f);
        sheet.setBoundingBox(Ogre::AxisAlignedBox::BOX_INFINITE);
        scene->getRootSceneNode()->attachObject(&sheet);
    }
    ~Table() {
        sheet.detachFromParent();
        if (auto* engine = Engine::instance()) engine->destroyStageScene(scene);
    }
};
std::weak_ptr<MaterialPicture::Table> MaterialPicture::sTable;

void MaterialPicture::draw(const Ogre::MaterialPtr& material, unsigned width, unsigned height) {
    if (!mTable && !(mTable = sTable.lock())) sTable = mTable = std::make_shared<Table>();
    width = std::clamp(width, 16u, 1920u);
    height = std::clamp(height, 16u, 1920u);
    if (!mTexture || mTexture->getWidth() != width || mTexture->getHeight() != height) {
        mTexture.rebuild(mName, width, height, Ogre::PF_BYTE_RGBA, Ogre::TU_RENDERTARGET);
        mTexture.target()->setAutoUpdated(false);
        auto* viewport = mTexture.target()->addViewport(mTable->scene->getCamera("MainCamera"));
        viewport->setBackgroundColour(Ogre::ColourValue(0.0f, 0.0f, 0.0f, 0.0f));
        viewport->setMaterialScheme(Ogre::MSN_SHADERGEN);
        viewport->setShadowsEnabled(false);
    }
    mTable->sheet.setMaterial(material);
    mTexture.target()->update();
}

void MaterialPicture::release() {
    mTexture.release();
    mTable.reset();
}

} // namespace bbfx
