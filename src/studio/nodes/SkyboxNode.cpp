#include "SkyboxNode.h"
#include "MaterialOpacity.h"
#include <OgreMaterialManager.h>
#include <OgreTechnique.h>
#include <OgrePass.h>
#include <OgreTextureManager.h>
#include <OgreHardwarePixelBuffer.h>
#include <OgreColourValue.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <vector>

namespace bbfx {

static int sSkyCounter = 0;
/// Nœud dont le ciel est montré, par décor : un décor n'en a qu'un, le dernier posé.
static std::map<Ogre::SceneManager*, const SkyboxNode*> sShown;

SkyboxNode::SkyboxNode(const std::string& name, Ogre::SceneManager* scene)
    : AnimationNode(name), mScene(scene) {
    ParamDef typeDef; typeDef.name = "sky_type"; typeDef.label = "Type"; typeDef.type = ParamType::ENUM;
    typeDef.stringVal = "color"; typeDef.choices = {"skybox", "color", "gradient"};
    mSpec.addParam(typeDef);
    ParamDef bgDef; bgDef.name = "bg_color"; bgDef.label = "Background"; bgDef.type = ParamType::COLOR;
    bgDef.colorVal[0] = 0.05f; bgDef.colorVal[1] = 0.05f; bgDef.colorVal[2] = 0.1f;
    mSpec.addParam(bgDef);
    // D11 — matériau de cubemap pour le type "skybox" (ressources BBFx/*SkyBox).
    ParamDef matDef; matDef.name = "material"; matDef.label = "Skybox Material"; matDef.type = ParamType::STRING;
    matDef.stringVal = "BBFx/StormySkyBox";
    mSpec.addParam(matDef);
    setParamSpec(&mSpec);
    addInput(new AnimationPort("rotation", 0.0f));

    std::string id = std::to_string(++sSkyCounter);
    mColorMatName    = "SkyboxNode_color_"   + id;
    mGradientMatName = "SkyboxNode_grad_"     + id;
    mGradientTexName = "SkyboxNode_gradtex_"  + id;
}

SkyboxNode::~SkyboxNode() {
    removeSky();
    // Libère les matériaux/texture créés au runtime (sinon fuite à chaque cycle create/delete).
    auto& mm = Ogre::MaterialManager::getSingleton();
    if (!mColorMatName.empty()    && mm.getByName(mColorMatName,    Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME)) mm.remove(mColorMatName,    Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
    if (!mGradientMatName.empty() && mm.getByName(mGradientMatName, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME)) mm.remove(mGradientMatName, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
    auto& tm = Ogre::TextureManager::getSingleton();
    if (!mGradientTexName.empty() && tm.getByName(mGradientTexName, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME)) tm.remove(mGradientTexName, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
}

void SkyboxNode::removeSky() {
    mAppliedType.clear();
    const auto shown = sShown.find(mScene);
    if (shown == sShown.end() || shown->second != this) return;
    mScene->setSkyBox(false, Ogre::BLANKSTRING);
    mScene->setSkyDome(false, Ogre::BLANKSTRING);
    sShown.erase(shown);
}

void SkyboxNode::setEnabled(bool en) {
    AnimationNode::setEnabled(en);
    if (!en) removeSky();
}

/// Cube blanc d'un point : OGRE attend un cube à la première couche de tout ciel, et le signale à chaque changement sinon.
/// Blanc, il laisse la couleur telle qu'elle est.
static Ogre::TexturePtr whiteCube() {
    auto& textures = Ogre::TextureManager::getSingleton();
    const Ogre::String& group = Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME;
    auto cube = textures.getByName("BBFx/WhiteCube", group);
    if (cube) return cube;
    cube = textures.createManual("BBFx/WhiteCube", group, Ogre::TEX_TYPE_CUBE_MAP, 1, 1, 0, Ogre::PF_BYTE_RGBA, Ogre::TU_STATIC_WRITE_ONLY);
    const std::array<uint8_t, 4> white{255, 255, 255, 255};
    for (size_t side = 0; side < 6; ++side)
        cube->getBuffer(side)->blitFromMemory(Ogre::PixelBox(1, 1, 1, Ogre::PF_BYTE_RGBA, const_cast<uint8_t*>(white.data())));
    return cube;
}

void SkyboxNode::ensureColorMaterial(float r, float g, float b) {
    auto& mm = Ogre::MaterialManager::getSingleton();
    Ogre::MaterialPtr mat = mm.getByName(mColorMatName, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
    if (!mat) {
        mat = mm.create(mColorMatName, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
        auto* pass = mat->getTechnique(0)->getPass(0);
        pass->setDepthWriteEnabled(false);
        pass->setCullingMode(Ogre::CULL_NONE);
        auto* layer = pass->createTextureUnitState();
        layer->setTexture(whiteCube());
        layer->setTextureAddressingMode(Ogre::TextureUnitState::TAM_CLAMP);
    }
    onEveryPass(*mat, [&](Ogre::Pass& pass) { setUnlitColor(pass, Ogre::ColourValue(r, g, b)); });
}

void SkyboxNode::ensureGradientMaterial(float r, float g, float b) {
    constexpr int kSize = 64;
    auto& tm = Ogre::TextureManager::getSingleton();
    Ogre::TexturePtr tex = tm.getByName(mGradientTexName, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
    if (!tex) {
        tex = tm.createManual(mGradientTexName, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME,
                              Ogre::TEX_TYPE_CUBE_MAP, kSize, kSize, 0, Ogre::PF_BYTE_RGBA, Ogre::TU_STATIC_WRITE_ONLY);
    }
    // Six faces : bg_color au zénith, un quart de cette couleur au nadir, selon la hauteur du regard.
    std::vector<uint8_t> face(kSize * kSize * 4);
    for (size_t side = 0; side < 6; ++side) {
        for (int y = 0; y < kSize; ++y) {
            for (int x = 0; x < kSize; ++x) {
                const float across = 2.0f * (x + 0.5f) / kSize - 1.0f;
                const float down = 2.0f * (y + 0.5f) / kSize - 1.0f;
                const float up = side == 2 ? 1.0f : side == 3 ? -1.0f : -down;
                const float height = up / std::sqrt(1.0f + across * across + down * down);
                const float level = 0.625f + 0.375f * height;
                const auto byte = [level](float c) { return static_cast<uint8_t>(std::lround(std::clamp(c * level, 0.0f, 1.0f) * 255.0f)); };
                uint8_t* px = &face[(static_cast<size_t>(y) * kSize + x) * 4];
                px[0] = byte(r); px[1] = byte(g); px[2] = byte(b); px[3] = 255;
            }
        }
        tex->getBuffer(side)->blitFromMemory(Ogre::PixelBox(kSize, kSize, 1, Ogre::PF_BYTE_RGBA, face.data()));
    }

    auto& mm = Ogre::MaterialManager::getSingleton();
    Ogre::MaterialPtr mat = mm.getByName(mGradientMatName, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
    if (!mat) {
        mat = mm.create(mGradientMatName, Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
        auto* pass = mat->getTechnique(0)->getPass(0);
        pass->setLightingEnabled(false);
        pass->setDepthWriteEnabled(false);
        auto* layer = pass->createTextureUnitState();
        layer->setTexture(tex);
        layer->setTextureAddressingMode(Ogre::TextureUnitState::TAM_CLAMP);
    }
}

void SkyboxNode::update() {
    if (!mScene) return;

    auto* typeParam = mSpec.getParam("sky_type");
    auto* bgParam   = mSpec.getParam("bg_color");
    auto* matParam  = mSpec.getParam("material");
    std::string type = typeParam ? typeParam->stringVal : "color";
    float r = bgParam ? bgParam->colorVal[0] : 0.05f;
    float g = bgParam ? bgParam->colorVal[1] : 0.05f;
    float b = bgParam ? bgParam->colorVal[2] : 0.1f;
    std::string skyMat = matParam ? matParam->stringVal : "BBFx/StormySkyBox";

    // D11 — ne reconstruire/appliquer qu'au changement réel (type, couleur, matériau).
    // Sans ciel montré, un autre nœud vient de retirer le sien : celui-ci reprend la place.
    bool dirty = !sShown.count(mScene) || (type != mAppliedType) || (skyMat != mAppliedMaterial) ||
                 (r != mAppliedR) || (g != mAppliedG) || (b != mAppliedB);
    if (dirty) {
        if (type == "skybox") {
            mScene->setSkyDome(false, Ogre::BLANKSTRING);
            mScene->setSkyBox(true, skyMat, 5000.0f);
        } else if (type == "gradient") {
            ensureGradientMaterial(r, g, b);
            mScene->setSkyDome(false, Ogre::BLANKSTRING);
            mScene->setSkyBox(true, mGradientMatName, 5000.0f);
        } else { // "color"
            ensureColorMaterial(r, g, b);
            mScene->setSkyDome(false, Ogre::BLANKSTRING);
            mScene->setSkyBox(true, mColorMatName, 5000.0f);
        }
        sShown[mScene] = this;
        mAppliedType = type; mAppliedMaterial = skyMat;
        mAppliedR = r; mAppliedG = g; mAppliedB = b;
    }

    // Rotation du ciel (maintenant que le skybox/skydome existe réellement).
    auto& ins = getInputs();
    auto rotIt = ins.find("rotation");
    if (const auto shown = sShown.find(mScene); rotIt != ins.end() && shown != sShown.end() && shown->second == this) {
        float rot = rotIt->second->getValue();
        if (auto* sky = mScene->getSkyNode()) sky->setOrientation(Ogre::Quaternion(Ogre::Degree(rot), Ogre::Vector3::UNIT_Y));
    }
}
} // namespace bbfx
