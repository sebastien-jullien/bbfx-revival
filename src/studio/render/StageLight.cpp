#include "StageLight.h"

#include "Lamp.h"
#include "../../core/KeptGlState.h"
#include "../StudioEngine.h"
#include "../../core/Engine.h"
#include "../../core/PrimitiveNodes.h"

#include <OgreCamera.h>
#include <OgreHardwarePixelBuffer.h>
#include <OgreRenderTexture.h>
#include <OgreRoot.h>
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>
#include <OgreViewport.h>

#include <algorithm>
#include <cmath>

namespace bbfx {

static constexpr int kAtlasWidth = 4096, kAtlasHeight = 2048;
static constexpr GLuint kBlockPlace = 2;        // OGRE donne cette place au premier bloc de chaque programme

/// Largeur du terrain dont un soleil dessine l'ombre.
static float sunWidth(float reach) { return reach > 0.0f ? reach : 260.0f; }

static std::array<float, 16> columns(const Ogre::Matrix4& m) {
    std::array<float, 16> out;
    for (int c = 0; c < 4; ++c) for (int r = 0; r < 4; ++r) out[c * 4 + r] = static_cast<float>(m[r][c]);
    return out;
}
static std::array<float, 4> four(const Ogre::Vector3& v, float w = 0.0f) { return {v.x, v.y, v.z, w}; }
static Ogre::Vector3 linear(const Ogre::ColourValue& c) {
    const auto one = [](float x) { return std::pow(std::max(x, 0.0f), 2.2f); };
    return {one(c.r), one(c.g), one(c.b)};
}
static Ogre::Matrix4 storedViewProj(const Ogre::Camera& camera) {
    Ogre::Matrix4 projection = camera.getProjectionMatrixWithRSDepth();
    for (int i = 0; i < 4; ++i) projection[1][i] = -projection[1][i];
    return projection * Ogre::Matrix4(camera.getViewMatrix(true));
}

std::array<Ogre::Camera*, StageLight::kShadows + 1>& StageLight::camerasOf(Ogre::SceneManager& scene) {
    auto& cameras = mCameras[&scene];
    if (!cameras[0])
        for (std::size_t i = 0; i < cameras.size(); ++i) {
            cameras[i] = scene.createCamera("BbfxHelper" + std::to_string(i));
            cameras[i]->setAutoAspectRatio(false);
            scene.getRootSceneNode()->createChildSceneNode()->attachObject(cameras[i]);
        }
    return cameras;
}

void StageLight::gatherLights(const HdrChain::View& view) {
    int count = 0;
    mCasters.fill({});
    int spots = 0;
    std::vector<const Ogre::Light*> lights;
    for (const auto& [name, object] : view.scene.getMovableObjects("Light"))
        if (const auto* light = static_cast<const Ogre::Light*>(object); light->isVisible() && light->isAttached()) lights.push_back(light);
    // Les lampes à ombre d'abord : la liste a une fin.
    std::stable_sort(lights.begin(), lights.end(), [](const auto* a, const auto* b) { return lampOf(*a).shadow > lampOf(*b).shadow; });
    for (const auto* light : lights) {
        if (count == kMaxLights) break;
        const auto lamp = lampOf(*light);
        const auto type = light->getType();
        const bool sun = type == Ogre::Light::LT_DIRECTIONAL, spot = type == Ogre::Light::LT_SPOTLIGHT;
        int slot = -1;
        if (lamp.shadow && sun && !mCasters[0].light) slot = 0;
        else if (lamp.shadow && spot && spots < kShadows - 1) slot = ++spots;
        if (slot >= 0) mCasters[slot] = {light, light->getSpotlightOuterAngle().valueRadians(), lamp.reach};
        const float power = light->getPowerScale();
        if (power <= 1e-3f) { if (slot > 0) --spots; if (slot >= 0) mCasters[slot] = {}; continue; }
        mBlock.place[count] = four(light->getDerivedPosition(), sun ? 0.0f : spot ? 2.0f : 1.0f);
        mBlock.path[count] = four(light->getDerivedDirection(), std::cos(light->getSpotlightOuterAngle().valueRadians() * 0.5f));
        // Un soleil n'a pas de cône : à cette place, la largeur d'un point de sa carte d'ombre.
        mBlock.color[count] = four(linear(light->getDiffuseColour()) * power, sun ? sunWidth(lamp.reach) / kAtlasHeight : std::cos(light->getSpotlightInnerAngle().valueRadians() * 0.5f));
        mBlock.more[count] = {lamp.reach, static_cast<float>(slot), static_cast<float>(lamp.pattern), lamp.beam};
        ++count;
    }
    mBlock.counts = {static_cast<float>(count), 1.0f / kAtlasHeight, 0.0f, 0.0f};
}

void StageLight::lookFrom(const Ogre::Camera& camera, uint32_t width, uint32_t height) {
    const auto viewProj = storedViewProj(camera);
    mBlock.viewProj = columns(viewProj);
    mBlock.invViewProj = columns(viewProj.inverse());
    auto eye = camera.getDerivedPosition();
    if (camera.isReflected()) eye = camera.getReflectionMatrix() * eye;
    mBlock.eye = four(eye, camera.getFarClipDistance());
    mBlock.screen = {static_cast<float>(width), static_cast<float>(height), 1.0f / width, 1.0f / height};
}

void StageLight::upload() {
    gl::load();
    if (!mBuffer) gl::GenBuffers(1, &mBuffer);
    gl::BindBuffer(GL_UNIFORM_BUFFER, mBuffer);
    gl::BufferData(GL_UNIFORM_BUFFER, sizeof(Block), &mBlock, GL_DYNAMIC_DRAW);
    gl::BindBuffer(GL_UNIFORM_BUFFER, 0);
    gl::BindBufferBase(GL_UNIFORM_BUFFER, kBlockPlace, mBuffer);
}

void StageLight::bind() {
    const auto put = [](int unit, GLenum kind, GLuint texture) {
        gl::ActiveTexture(GL_TEXTURE0 + unit);
        gl::BindSampler(unit, 0);
        glBindTexture(kind, texture);
    };
    put(10, GL_TEXTURE_CUBE_MAP, mAround);
    put(11, GL_TEXTURE_2D, gl::idOf(mShadowMap.get()));
    put(12, GL_TEXTURE_2D, mMirror.id());
    gl::ActiveTexture(GL_TEXTURE0);
}

void StageLight::drawShadows(const HdrChain::View& view) {
    if (std::none_of(mCasters.begin(), mCasters.end(), [](const Caster& c) { return c.light; })) return;
    auto& cameras = camerasOf(view.scene);
    if (!mShadowMaterials) mShadowMaterials = std::make_unique<ShadowMaterials>();
    if (!mShadowMap) {
        mShadowMap.rebuild("StudioShadowMap", kAtlasWidth, kAtlasHeight, Ogre::PF_DEPTH32F, Ogre::TU_RENDERTARGET);
        auto* target = mShadowMap.target();
        target->setAutoUpdated(false);
        for (int i = 0; i < kShadows; ++i) {
            const float left = i == 0 ? 0.0f : 0.5f + 0.25f * ((i - 1) & 1), top = i == 0 ? 0.0f : 0.5f * ((i - 1) >> 1);
            auto* viewport = target->addViewport(cameras[i], i, left, top, i == 0 ? 0.5f : 0.25f, i == 0 ? 1.0f : 0.5f);
            viewport->setMaterialScheme(kShadowScheme);
            viewport->setOverlaysEnabled(false);
            viewport->setSkiesEnabled(false);
            viewport->setClearEveryFrame(true, Ogre::FBT_DEPTH);
            viewport->setVisibilityMask(~(StudioEngine::kEditorAids | kFloor));
        }
        const KeptGlState kept;
        glBindTexture(GL_TEXTURE_2D, gl::idOf(mShadowMap.get()));
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    auto* target = mShadowMap.target();
    target->_beginUpdate();
    for (int i = 0; i < kShadows; ++i) {
        if (!mCasters[i].light) continue;
        const auto& caster = mCasters[i];
        auto* camera = cameras[i];
        auto* node = camera->getParentSceneNode();
        const auto direction = caster.light->getDerivedDirection();
        node->setDirection(direction, Ogre::Node::TS_WORLD);
        if (i == 0) {
            // Le soleil couvre ce que regarde la caméra ; pas à pas d'un point, sinon les bords tremblent.
            const float size = sunWidth(caster.reach), step = size / kAtlasHeight;
            auto centre = view.camera.getDerivedPosition() + view.camera.getDerivedDirection() * size * 0.35f;
            const auto turn = node->_getDerivedOrientation();
            auto own = turn.Inverse() * centre;
            own.x = std::floor(own.x / step) * step;
            own.y = std::floor(own.y / step) * step;
            camera->setProjectionType(Ogre::PT_ORTHOGRAPHIC);
            camera->setOrthoWindow(size, size);
            camera->setNearClipDistance(1.0f);
            camera->setFarClipDistance(size * 4.0f);
            node->setPosition(turn * own - direction * size * 2.0f);
        } else {
            camera->setProjectionType(Ogre::PT_PERSPECTIVE);
            camera->setFOVy(Ogre::Radian(std::min(caster.angle * 1.06f + 0.02f, 2.9f)));
            camera->setAspectRatio(1.0f);
            camera->setNearClipDistance(0.8f);
            camera->setFarClipDistance(caster.reach > 0.0f ? caster.reach : 600.0f);
            node->setPosition(caster.light->getDerivedPosition());
        }
        node->_update(true, true);
        auto* viewport = target->getViewportByZOrder(i);
        if (viewport->getCamera() != camera) viewport->setCamera(camera);
        target->_updateViewport(viewport, false);
        // Du monde à la case de cette lampe.
        const float left = i == 0 ? 0.0f : 0.5f + 0.25f * ((i - 1) & 1), top = i == 0 ? 0.0f : 0.5f * ((i - 1) >> 1);
        const float wide = i == 0 ? 0.5f : 0.25f, high = i == 0 ? 1.0f : 0.5f;
        const Ogre::Matrix4 toPlace(wide * 0.5f, 0, 0, left + wide * 0.5f, 0, high * 0.5f, 0, top + high * 0.5f, 0, 0, 0.5f, 0.5f, 0, 0, 0, 1);
        mBlock.shadow[i] = columns(toPlace * storedViewProj(*camera));
    }
    target->_endUpdate();
    // À l'export, la carte d'ombre est remise à la carte graphique avant que l'image ne la lise. Sans cela, avec le
    // pilote AMD, une image sur cinq mille environ se dessine sans aucune ombre (REL-263). En direct, cette remise
    // couperait l'image en deux et occuperait la carte bien plus longtemps (CAD-021) : elle n'y est pas faite.
    if (RootTimeNode::instance()->getFixedStep() > 0.0f) glFlush();
}

void StageLight::drawMirror(const HdrChain::View& view, uint32_t width, uint32_t height) {
    auto* camera = camerasOf(view.scene)[kShadows];
    const auto& source = view.camera;
    auto* node = camera->getParentSceneNode();
    node->setPosition(source.getDerivedPosition());
    node->setOrientation(source.getDerivedOrientation());
    node->_update(true, true);
    camera->setFOVy(source.getFOVy());
    camera->setAspectRatio(static_cast<float>(width) / height);
    camera->setNearClipDistance(source.getNearClipDistance());
    camera->setFarClipDistance(source.getFarClipDistance());
    const Ogre::Plane floor(Ogre::Vector3::UNIT_Y, view.air.mirrorHeight);
    camera->enableReflection(floor);
    camera->enableCustomNearClipPlane(floor);

    const uint32_t w = std::max(width / 2, 64u), h = std::max(height / 2, 64u);
    if (!mMirrorScene || mMirrorScene->getWidth() != w || mMirrorScene->getHeight() != h) {
        mMirrorScene.rebuild("StudioFloorPicture", w, h, Ogre::PF_FLOAT16_RGBA, Ogre::TU_RENDERTARGET);
        mMirrorScene.target()->setAutoUpdated(false);
        auto* viewport = mMirrorScene.target()->addViewport(camera);
        viewport->setOverlaysEnabled(false);
        viewport->setVisibilityMask(~(StudioEngine::kEditorAids | kFloor));
    }
    auto* viewport = mMirrorScene.target()->getViewport(0);
    if (viewport->getCamera() != camera) viewport->setCamera(camera);
    viewport->setBackgroundColour(view.background);

    lookFrom(*camera, w, h);
    upload();
    bind();
    mMirrorScene.target()->update();

    const KeptGlState kept;
    int levels = 1;
    while (std::min(w, h) >> levels >= 4) ++levels;
    mMirror.ensure(static_cast<int>(w), static_cast<int>(h), GL_RGBA16F, levels);
    gl::drawInto(mMirror);
    if (mCopy.use()) { mCopy.read("imageTex", gl::idOf(mMirrorScene.get())); gl::drawScreen(); }
    gl::ActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, mMirror.id());
    gl::GenerateMipmap(GL_TEXTURE_2D);
}

void StageLight::prepare(const HdrChain::View& view, uint32_t width, uint32_t height) {
    gl::load();
    gatherLights(view);
    const auto& air = view.air;
    {
        const KeptGlState kept;
        // Sans EnvironmentNode, un studio neutre éclaire les objets ; faiblement si le décor a ses lampes.
        static const std::string kPlain = "studio_softbox";
        const float strength = air.given ? air.aroundStrength : mBlock.counts[0] > 0.0f ? 0.2f : 0.8f;
        const auto* light = mSurroundings.get(air.given ? air.around : kPlain, mShownAround[&view.scene]);
        mAround = light ? light->cube : 0;
        const float turn = air.turn * 3.14159265f / 180.0f;
        mBlock.around = {std::cos(turn), std::sin(turn), strength, light ? static_cast<float>(light->lastLevel) : 0.0f};
        mBlock.counts[3] = light ? 1.0f : 0.0f;
        for (int i = 0; i < 9; ++i) {
            const auto v = light ? light->soft[i] : Ogre::Vector4::ZERO;
            mBlock.soft[i] = {v.x, v.y, v.z, v.w};
        }
    }
    mBlock.ambient = four(linear(air.ambient));
    mBlock.air = {air.airColor.r, air.airColor.g, air.airColor.b, air.density};
    mBlock.ground = {air.ground, air.groundHeight, air.drift, air.patches};
    mBlock.airMore = {air.start, air.dust, air.mirrorHeight, air.sky ? 1.0f : 0.0f};
    const auto* time = RootTimeNode::instance();
    const auto& sound = Sound::instance();
    for (int i = 0; i < Sound::kBands; ++i) mBlock.bands[i / 4][i % 4] = sound.getBands()[i];
    mBlock.sound = {sound.low(), sound.mid(), sound.high(), sound.energy()};
    mBlock.hits = {Sound::pulse(sound.kick(), 0.25f), Sound::pulse(sound.snare(), 0.2f), Sound::pulse(sound.hat(), 0.08f), 0.0f};
    mBlock.time = {view.time, time ? static_cast<float>(time->getExactBeat()) : view.time * 2.0f, view.dt, 0.0f};

    lookFrom(view.camera, width, height);
    mBlock.mirrorViewProj = mBlock.viewProj;
    upload();               // les formes calculées par un programme en ont besoin pour leur ombre
    drawShadows(view);
    if (air.mirror) drawMirror(view, width, height);
    lookFrom(view.camera, width, height);
    mBlock.counts[2] = air.mirror ? 1.0f : 0.0f;
    upload();
    bind();
}

void StageLight::mistIsLaid() {
    mBlock.time[3] = 1.0f;
    upload();
}

GLuint StageLight::haze(const HdrChain::View& view, const HdrChain::Buffers& buffers) {
    const int count = static_cast<int>(mBlock.counts[0]);
    const bool beams = view.air.dust > 0.0f && std::any_of(mBlock.more, mBlock.more + count, [](const Vec4& more) { return more[3] > 0.0f; });
    if (!beams && !view.air.misty()) return 0;
    mHaze.ensure(std::max(1, buffers.width / 2), std::max(1, buffers.height / 2), GL_RGBA16F);
    gl::drawInto(mHaze);
    if (!mHazeProgram.use()) return 0;
    bind();
    mHazeProgram.read("depthTex", buffers.depth).set("steps", 18.0f);
    gl::drawScreen();
    return mHaze.id();
}

void StageLight::forget(Ogre::SceneManager* scene) {
    mCameras.erase(scene);
    mShownAround.erase(scene);
    // Les vues gardent leur dernière caméra : elles ne doivent pas survivre à la sienne.
    mShadowMap.release();
    mMirrorScene.release();
}

void StageLight::release() {
    mShadowMaterials.reset();
    if (mBuffer && gl::DeleteBuffers) gl::DeleteBuffers(1, &mBuffer);
    mBuffer = 0;
    mShadowMap.release();
    mMirrorScene.release();
    mMirror.release();
    mHaze.release();
    mCopy.release();
    mHazeProgram.release();
    mSurroundings.release();
    mCameras.clear();
}

} // namespace bbfx
