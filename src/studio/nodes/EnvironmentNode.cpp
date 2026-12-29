#include "EnvironmentNode.h"
#include "../../core/Language.h"
#include "../../core/Meter.h"
#include "../render/Matter.h"
#include "../render/StageLight.h"
#include "../../core/Engine.h"

#include <OgreEntity.h>
#include <OgreMaterialManager.h>
#include <OgreMeshManager.h>
#include <OgrePass.h>
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>
#include <OgreTechnique.h>

#include <algorithm>

namespace bbfx {

static int sCounter = 0;

/// Nom montré d'une matière de sol : « Wet Asphalt » pour « Matter/Wet Asphalt ».
static std::vector<std::string> floorNames() {
    std::vector<std::string> names = {"none"};
    for (const auto& name : matter::library()) names.push_back(name.substr(7));
    return names;
}

EnvironmentNode::EnvironmentNode(const std::string& name, Ogre::SceneManager* scene) : AnimationNode(name), mScene(scene) {
    auto pictures = Surroundings::available();
    pictures.insert(pictures.begin(), "none");
    NodeSettings(*this, mSpec)
        .choice("surroundings", "Surroundings", "studio_softbox", std::move(pictures), "What lights the physical materials and shows in them")
        .number("strength", "Strength", 1.0f, 0.0f, 4.0f, "Light of the surroundings")
        .number("rotation", "Rotation", 0.0f, -360.0f, 360.0f, "Turns the surroundings, in degrees")
        .color("ambient", "Ambient", Ogre::ColourValue(0.03f, 0.03f, 0.035f), "Plain light added everywhere")
        .number("background", "Background", 0.0f, 0.0f, 2.0f, "Shows the surroundings behind the scene. 0: hidden")
        .number("background_blur", "Background blur", 0.35f, 0.0f, 1.0f)
        .choice("floor", "Floor", "none", floorNames(), "Material of the floor")
        .number("floor_height", "Floor height", -20.0f, -200.0f, 200.0f)
        .number("floor_size", "Floor size", 400.0f, 20.0f, 2000.0f, "It melts into the dark at this distance")
        .number("floor_mirror", "Floor mirror", 1.0f, 0.0f, 1.0f, "How much the scene shows in the floor")
        .number("floor_gloss", "Floor gloss", 1.0f, 0.0f, 2.0f, "0: dull. 1: as the material. 2: perfectly smooth")
        .number("floor_relief", "Floor relief", 1.0f, 0.0f, 3.0f);
    setParamSpec(&mSpec);
    mAmbient = std::make_unique<ColorSetting>(*this, mSpec, "ambient");
    if (!mScene) return;

    const auto id = std::to_string(++sCounter);
    auto& materials = Ogre::MaterialManager::getSingleton();
    mSkyMaterial = materials.getByName("BBFx/SkyAround", Ogre::RGN_AUTODETECT)->clone("EnvSky_" + id, Ogre::RGN_DEFAULT);
    mSkyMaterial->load();
    mSky = std::make_unique<Ogre::Rectangle2D>(true);
    mSky->setCorners(-1.0f, 1.0f, 1.0f, -1.0f);
    mSky->setBoundingBox(Ogre::AxisAlignedBox::BOX_INFINITE);
    mSky->setMaterial(mSkyMaterial);
    mSky->setRenderQueueGroup(Ogre::RENDER_QUEUE_SKIES_EARLY);
    mSky->setCastShadows(false);
    mSky->setQueryFlags(0);
    mScene->getRootSceneNode()->attachObject(mSky.get());

    auto& meshes = Ogre::MeshManager::getSingleton();
    if (!meshes.resourceExists("BbfxFloor", Ogre::RGN_DEFAULT))
        meshes.createPlane("BbfxFloor", Ogre::RGN_DEFAULT, Ogre::Plane(Ogre::Vector3::UNIT_Y, 0.0f), 2.0f, 2.0f, 1, 1, true, 1, 1.0f, 1.0f, Ogre::Vector3::UNIT_Z);
    mFloor = mScene->createEntity("EnvFloor_" + id, "BbfxFloor", Ogre::RGN_DEFAULT);
    mFloor->setVisibilityFlags(StageLight::kFloor);
    mFloor->setQueryFlags(0);
    mFloor->setCastShadows(false);
    // Après les objets pleins, qui en cachent souvent une grande part, et avant les transparents, qui se mélangent à lui.
    mFloor->setRenderQueueGroup(Ogre::RENDER_QUEUE_6);
    mFloorNode = mScene->getRootSceneNode()->createChildSceneNode();
    Meter::own(*mFloorNode, *this);
    mFloorNode->attachObject(mFloor);
    showParts(false);
}

EnvironmentNode::~EnvironmentNode() { cleanup(); }

void EnvironmentNode::showParts(bool shown) {
    if (mSky) mSky->setVisible(shown && mBackground);
    if (mFloor) mFloor->setVisible(shown && mFloorMaterial);
}

void EnvironmentNode::setEnabled(bool en) {
    AnimationNode::setEnabled(en);
    if (en || !mScene) return;
    showParts(false);
    auto& air = Engine::instance()->settingOf(mScene).air;
    air.given = air.mirror = air.sky = false;
}

void EnvironmentNode::setUserVisible(bool v) {
    AnimationNode::setUserVisible(v);
    showParts(v && mEnabled);
}

void EnvironmentNode::update() {
    if (!mScene) return;
    auto& air = Engine::instance()->settingOf(mScene).air;
    const auto& around = mSpec.getParam("surroundings")->stringVal;
    air.given = true;
    air.around = around == "none" ? std::string() : around;
    air.aroundStrength = std::max(valueOf(*this, "strength"), 0.0f);
    air.turn = valueOf(*this, "rotation");
    air.ambient = mAmbient->read();

    const float background = valueOf(*this, "background");
    mBackground = background > 0.0f && !air.around.empty();
    if (mBackground) {
        const auto params = mSkyMaterial->getTechnique(0)->getPass(0)->getFragmentProgramParameters();
        params->setNamedConstant("strength", background);
        params->setNamedConstant("blur", std::clamp(valueOf(*this, "background_blur"), 0.0f, 1.0f));
    }
    air.sky = mBackground && isUserVisible();
    updateFloor();
    air.mirror = mFloorMaterial && isUserVisible() && valueOf(*this, "floor_mirror") > 0.0f;
    air.mirrorHeight = valueOf(*this, "floor_height");
    showParts(isUserVisible());
}

void EnvironmentNode::updateFloor() {
    const auto& chosen = mSpec.getParam("floor")->stringVal;
    auto& materials = Ogre::MaterialManager::getSingleton();
    if (chosen != mFloorMatter) {
        mFloorMatter = chosen;
        const auto before = std::exchange(mFloorMaterial, nullptr);
        const auto source = chosen == "none" ? nullptr : materials.getByName("Matter/" + chosen, Ogre::RGN_AUTODETECT);
        if (source) {
            static int sFloors = 0;
            source->load();
            mFloorMaterial = source->clone("EnvFloor_" + std::to_string(++sFloors), Ogre::RGN_DEFAULT);
            auto* pass = mFloorMaterial->getTechnique(0)->getPass(0);
            pass->setSceneBlending(Ogre::SBT_TRANSPARENT_ALPHA);      // il se fond au loin
            pass->setDepthWriteEnabled(true);
            mFloor->setMaterial(mFloorMaterial);
        }
        if (before) materials.remove(before);
        setErrorText(source || chosen == "none" ? "" : trWith("floor material not found: {}", chosen));
    }
    if (!mFloorMaterial) return;
    const float size = std::max(valueOf(*this, "floor_size"), 1.0f);
    mFloorNode->setPosition(0.0f, valueOf(*this, "floor_height"), 0.0f);
    mFloorNode->setScale(size, 1.0f, size);
    const auto source = materials.getByName("Matter/" + mFloorMatter, Ogre::RGN_AUTODETECT);
    const float gloss = std::clamp(valueOf(*this, "floor_gloss"), 0.0f, 2.0f);
    const auto put = [&](const char* name, float value) { matter::set(*mFloorMaterial, name, Ogre::Vector4(value)); };
    const float rough = matter::get(*source, "roughness").x;
    put("roughness", std::clamp(gloss < 1.0f ? 1.0f + (rough - 1.0f) * gloss : rough * (2.0f - gloss), 0.02f, 1.0f));
    put("relief", matter::get(*source, "relief").x * std::max(valueOf(*this, "floor_relief"), 0.0f));
    put("mirror", std::clamp(valueOf(*this, "floor_mirror"), 0.0f, 1.0f));
    put("edgeFade", size);
}

void EnvironmentNode::cleanup() {
    if (!mScene) return;
    auto& air = Engine::instance()->settingOf(mScene).air;
    const Atmosphere plain;
    air.given = false;
    air.turn = plain.turn;
    air.ambient = plain.ambient;
    air.mirror = air.sky = false;
    if (mSky) mSky->detachFromParent();
    mSky.reset();
    if (mFloorNode) {
        mFloorNode->detachAllObjects();
        mScene->destroyEntity(mFloor);
        mScene->destroySceneNode(mFloorNode);
        mFloor = nullptr;
        mFloorNode = nullptr;
    }
    auto& materials = Ogre::MaterialManager::getSingleton();
    for (auto* material : {&mSkyMaterial, &mFloorMaterial})
        if (*material) materials.remove(*material), material->reset();
    mScene = nullptr;
}

} // namespace bbfx
