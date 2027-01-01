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
#include <cmath>
#include <tuple>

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

/// L'image propre à une sortie : « slot_1_texture » pour « slot_1 ». Nulle si le nœud n'en a pas.
static const ParamDef* ownPicture(const AnimationPort& output) {
    const auto* node = output.getNode();
    const auto* spec = node ? node->getParamSpec() : nullptr;
    return spec ? spec->getParam(output.getName() + "_texture") : nullptr;
}

std::string offeredBy(const AnimationPort& output, std::initializer_list<const char*> settings) {
    if (const auto* own = ownPicture(output)) return own->stringVal;
    const auto* node = output.getNode();
    const auto* spec = node ? node->getParamSpec() : nullptr;
    if (!spec) return {};
    for (const char* setting : settings)
        if (const auto* p = spec->getParam(setting); p && !p->stringVal.empty()) return p->stringVal;
    return {};
}

bool isMovingMixture(const Ogre::MaterialPtr& material) {
    const auto* animator = Animator::instance();
    if (!animator || !material || material->getTechnique(0)->getPass(0)->getNumTextureUnitStates() < 2) return false;
    for (const auto& name : animator->getRegisteredNodeNames()) {
        const auto* node = animator->getRegisteredNode(name);
        const auto* spec = node ? node->getParamSpec() : nullptr;
        if (const auto* made = spec ? spec->getParam("material_out") : nullptr; made && made->stringVal == material->getName()) return true;
    }
    return false;
}

std::string linkedPicture(const AnimationNode& node, const char* port) {
    auto* animator = Animator::instance();
    if (!animator) return {};
    for (const auto* output : animator->getSourcePorts(node.getInputs().at(port))) {
        if (!output->getNode()->isEnabled()) continue;
        const auto* own = ownPicture(*output);
        if (auto name = own ? own->stringVal : pictureOf(*output->getNode()); !name.empty()) return name;
    }
    return {};
}

bool linkedSeeThrough(const AnimationNode& node, const char* port) {
    auto* animator = Animator::instance();
    if (!animator) return false;
    for (const auto* source : animator->getSourceNodes(node.getInputs().at(port))) {
        if (!source || pictureOf(*source).empty()) continue;
        const auto* spec = source->getParamSpec();
        const auto* key = spec ? spec->getParam("key") : nullptr;
        const auto* open = spec ? spec->getParam("see_through") : nullptr;
        return (key && key->type == ParamType::ENUM && key->stringVal != "none") || (open && open->type == ParamType::BOOL && open->boolVal);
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

std::pair<unsigned, unsigned> fitted(unsigned width, unsigned height, unsigned least, unsigned most) {
    const double wide = std::max(width, 1u), high = std::max(height, 1u);
    const double by = std::min(std::max(1.0, least / std::min(wide, high)), most / std::max(wide, high));
    const auto side = [&](double size) { return std::clamp(static_cast<unsigned>(std::lround(size * by)), 1u, most); };
    return {side(wide), side(high)};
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
    std::tie(width, height) = fitted(width, height, 16u, 1920u);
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
