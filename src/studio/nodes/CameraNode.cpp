#include "CameraNode.h"
#include "../../core/Animator.h"
#include "../../core/Engine.h"
#include <algorithm>
#include <cmath>
#include <iostream>
namespace bbfx {

static int sCamCounter = 0;
bool CameraNode::sEditorCameraActive = true;

// Simple Perlin-like noise hash for shake
static float hashF(float x, float y) {
    float h = std::sin(x * 127.1f + y * 311.7f) * 43758.5453f;
    return h - std::floor(h);
}

static float noise1D(float t) {
    float i = std::floor(t);
    float f = t - i;
    f = f * f * (3.0f - 2.0f * f);
    return (1.0f - f) * (hashF(i, 0.0f) * 2.0f - 1.0f) +
           f * (hashF(i + 1.0f, 0.0f) * 2.0f - 1.0f);
}

CameraNode::CameraNode(const std::string& name, Ogre::SceneManager* scene)
    : AnimationNode(name), mScene(scene) {
    // Mode enum — extended with all 6 modes
    ParamDef modeDef; modeDef.name = "mode"; modeDef.label = "Mode"; modeDef.type = ParamType::ENUM;
    modeDef.stringVal = "orbit"; modeDef.choices = {"orbit", "fly_through", "shake", "dolly_zoom", "track", "crane"};
    mSpec.addParam(modeDef);

    // Common params
    ParamDef fovDef; fovDef.name = "fov"; fovDef.label = "FOV"; fovDef.type = ParamType::FLOAT;
    fovDef.floatVal = 45.0f; fovDef.minVal = 10; fovDef.maxVal = 120;
    mSpec.addParam(fovDef);

    ParamDef lookDef; lookDef.name = "look_at"; lookDef.label = "Look At"; lookDef.type = ParamType::ENUM;
    lookDef.stringVal = "object"; lookDef.choices = {"object", "scene"};
    lookDef.tooltip = "object: the middle of the first visible object. scene: the origin of the scene.";
    mSpec.addParam(lookDef);

    // Orbit params
    ParamDef radDef; radDef.name = "orbit_radius"; radDef.label = "Radius"; radDef.type = ParamType::FLOAT;
    radDef.floatVal = 220.0f; radDef.minVal = 1; radDef.maxVal = 1000;
    radDef.tooltip = "Distance to what the camera looks at. An object is about 80 units wide.";
    mSpec.addParam(radDef);
    ParamDef spdDef; spdDef.name = "orbit_speed"; spdDef.label = "Speed"; spdDef.type = ParamType::FLOAT;
    spdDef.floatVal = 0.5f; spdDef.minVal = 0; spdDef.maxVal = 5;
    mSpec.addParam(spdDef);
    ParamDef hDef; hDef.name = "orbit_height"; hDef.label = "Height"; hDef.type = ParamType::FLOAT;
    hDef.floatVal = 40.0f; hDef.minVal = -200; hDef.maxVal = 200;
    mSpec.addParam(hDef);

    // Fly-through params
    ParamDef flySpdDef; flySpdDef.name = "fly_speed"; flySpdDef.label = "Fly Speed"; flySpdDef.type = ParamType::FLOAT;
    flySpdDef.floatVal = 10.0f; flySpdDef.minVal = 0; flySpdDef.maxVal = 50;
    mSpec.addParam(flySpdDef);
    ParamDef flyAxisDef; flyAxisDef.name = "fly_axis"; flyAxisDef.label = "Fly Axis"; flyAxisDef.type = ParamType::INT;
    flyAxisDef.intVal = 2; flyAxisDef.minVal = 0; flyAxisDef.maxVal = 2;
    mSpec.addParam(flyAxisDef);

    // Shake params
    ParamDef shakeDef; shakeDef.name = "shake_intensity"; shakeDef.label = "Shake"; shakeDef.type = ParamType::FLOAT;
    shakeDef.floatVal = 0.0f; shakeDef.minVal = 0; shakeDef.maxVal = 1;
    mSpec.addParam(shakeDef);

    // Dolly zoom params
    ParamDef dollySpdDef; dollySpdDef.name = "dolly_speed"; dollySpdDef.label = "Dolly Speed"; dollySpdDef.type = ParamType::FLOAT;
    dollySpdDef.floatVal = 4.0f; dollySpdDef.minVal = 0; dollySpdDef.maxVal = 10;
    mSpec.addParam(dollySpdDef);
    ParamDef targetDistDef; targetDistDef.name = "target_distance"; targetDistDef.label = "Target Dist"; targetDistDef.type = ParamType::FLOAT;
    targetDistDef.floatVal = 250.0f; targetDistDef.minVal = 1; targetDistDef.maxVal = 1000;
    targetDistDef.tooltip = "Middle distance of the dolly zoom: the camera goes from half of it to one and a half times.";
    mSpec.addParam(targetDistDef);

    // Track params
    ParamDef dampDef; dampDef.name = "damping"; dampDef.label = "Damping"; dampDef.type = ParamType::FLOAT;
    dampDef.floatVal = 0.01f; dampDef.minVal = 0; dampDef.maxVal = 1;
    mSpec.addParam(dampDef);

    ParamDef trackDef; trackDef.name = "track_distance"; trackDef.label = "Track Distance"; trackDef.type = ParamType::FLOAT;
    trackDef.floatVal = 200.0f; trackDef.minVal = 1; trackDef.maxVal = 1000;
    trackDef.tooltip = "Distance kept behind the followed object.";
    mSpec.addParam(trackDef);

    // Crane params
    ParamDef craneRadDef; craneRadDef.name = "crane_radius"; craneRadDef.label = "Crane Radius"; craneRadDef.type = ParamType::FLOAT;
    craneRadDef.floatVal = 200.0f; craneRadDef.minVal = 1; craneRadDef.maxVal = 1000;
    craneRadDef.tooltip = "Distance to what the camera looks at.";
    mSpec.addParam(craneRadDef);
    ParamDef craneAmpDef; craneAmpDef.name = "crane_amplitude"; craneAmpDef.label = "Crane Amp"; craneAmpDef.type = ParamType::FLOAT;
    craneAmpDef.floatVal = 60.0f; craneAmpDef.minVal = 0; craneAmpDef.maxVal = 500;
    mSpec.addParam(craneAmpDef);
    ParamDef craneSpdDef; craneSpdDef.name = "crane_speed"; craneSpdDef.label = "Crane Speed"; craneSpdDef.type = ParamType::FLOAT;
    craneSpdDef.floatVal = 0.6f; craneSpdDef.minVal = 0; craneSpdDef.maxVal = 3;
    mSpec.addParam(craneSpdDef);

    // Transition params
    ParamDef transDef; transDef.name = "transition_time"; transDef.label = "Trans Time"; transDef.type = ParamType::FLOAT;
    transDef.floatVal = 1.0f; transDef.minVal = 0.1f; transDef.maxVal = 10;
    mSpec.addParam(transDef);

    setParamSpec(&mSpec);

    // DAG input ports
    addInput(new AnimationPort("dt", 0.016f));
    addInput(new AnimationPort("fov", 45.0f));
    addInput(new AnimationPort("orbit_radius", 220.0f));
    addInput(new AnimationPort("orbit_speed", 0.5f));
    addInput(new AnimationPort("orbit_height", 40.0f));
    addInput(new AnimationPort("fly_speed", 10.0f));
    addInput(new AnimationPort("shake_intensity", 0.0f));
    addInput(new AnimationPort("dolly_speed", 4.0f));
    addInput(new AnimationPort("track_distance", 200.0f));
    addInput(new AnimationPort("crane_radius", 200.0f));
    addInput(new AnimationPort("crane_amplitude", 60.0f));
    addInput(new AnimationPort("crane_speed", 0.6f));
    addInput(new AnimationPort("damping", 0.01f));

    if (mScene) {
        try {
            mCamera = mScene->getCamera("MainCamera");
            mScriptPlace = mCamera->getParentSceneNode();
            mOriginalFov = mCamera->getFOVy().valueDegrees();
            for (const auto* other : Animator::instance()->nodesOf<CameraNode>())
                if (other != this && other->mOwnNode == mScriptPlace) {     // ce support et cet angle partent avec cet autre nœud
                    mScriptPlace = other->mScriptPlace;
                    mOriginalFov = other->mOriginalFov;
                    break;
                }
            std::string id = std::to_string(++sCamCounter);
            mOwnNode = mScene->getRootSceneNode()->createChildSceneNode("camctrl_" + id);
            // L'horizon reste droit : sans cela, chaque changement de direction garde un peu d'inclinaison.
            mOwnNode->setFixedYawAxis(true);
        } catch (...) {}
    }

}

void CameraNode::giveBack() {
    if (!mCamera || !mOwnNode || mCamera->getParentSceneNode() != mOwnNode) return;
    mOwnNode->detachObject(mCamera);
    const bool editor = mScene->hasSceneNode(Engine::kEditorPlace);
    if (auto* place = editor ? mScene->getSceneNode(Engine::kEditorPlace) : mScriptPlace) place->attachObject(mCamera);
    mCamera->setFOVy(Ogre::Degree(editor ? 45.0f : mOriginalFov));      // celui de l'éditeur, comme le rend ShowCamera
}

void CameraNode::setEnabled(bool en) {
    AnimationNode::setEnabled(en);
    if (!en) giveBack();
}

void CameraNode::cleanup() {
    giveBack();
    if (mScene && mOwnNode) {
        try { mScene->destroySceneNode(mOwnNode); } catch (...) {}
        mOwnNode = nullptr;
    }
    mCamera = nullptr;
    mScriptPlace = nullptr;
}

void CameraNode::update() {
    if (!mCamera || !mOwnNode) return;
    auto& in = getInputs();
    float dt = in.at("dt")->getValue();
    mTime += dt;

    float fov = std::clamp(in.at("fov")->getValue(), 1.0f, 170.0f);     // à 0 ou 180, plus rien à voir

    // Read mode from ParamSpec
    std::string mode = "orbit";
    auto* mp = mSpec.getParam("mode");
    if (mp && !mp->stringVal.empty()) mode = mp->stringVal;

    // D12 — armement d'une transition au changement de mode. Le sous-système
    // updateTransition() existait mais n'était jamais déclenché (`mTransitioning`
    // jamais mis à true) → `transition_time` était un contrôle mort. On capture la
    // pose courante comme point de départ et on blende vers la pose live du nouveau
    // mode pendant `transition_time` secondes.
    if (!mPrevMode.empty() && mode != mPrevMode) {
        auto* ttDef = mSpec.getParam("transition_time");
        float tt = ttDef ? ttDef->floatVal : 0.0f;
        if (tt > 0.001f) {
            mTransitioning = true;
            mTransitionElapsed = 0.0f;
            mTransitionDuration = tt;
            mTransitionStartPos = mOwnNode->getPosition();
            mTransitionStartOri = mOwnNode->getOrientation();
            mTransitionStartFov = mShownFov;
        }
    }
    mPrevMode = mode;

    followAim(dt);

    // Dispatch to mode-specific update
    if (mode == "orbit") {
        updateOrbit(in.at("orbit_radius")->getValue(),
                    in.at("orbit_speed")->getValue(),
                    in.at("orbit_height")->getValue());
    } else if (mode == "fly_through") {
        auto* axisDef = mSpec.getParam("fly_axis");
        int axis = axisDef ? axisDef->intVal : 2;
        updateFlyThrough(dt, in.at("fly_speed")->getValue(), axis);
    } else if (mode == "shake") {
        // Shake is additive on orbit
        updateOrbit(in.at("orbit_radius")->getValue(),
                    in.at("orbit_speed")->getValue(),
                    in.at("orbit_height")->getValue());
        updateShake(in.at("shake_intensity")->getValue());
    } else if (mode == "dolly_zoom") {
        auto* tdDef = mSpec.getParam("target_distance");
        fov = updateDollyZoom(in.at("dolly_speed")->getValue(), tdDef ? tdDef->floatVal : 250.0f, fov);
    } else if (mode == "track") {
        updateTrack(dt, in.at("damping")->getValue(), in.at("track_distance")->getValue());
    } else if (mode == "crane") {
        updateCrane(in.at("crane_radius")->getValue(),
                    in.at("crane_amplitude")->getValue(),
                    in.at("crane_speed")->getValue());
    } else {
        // Fallback to orbit
        updateOrbit(in.at("orbit_radius")->getValue(),
                    in.at("orbit_speed")->getValue(),
                    in.at("orbit_height")->getValue());
    }

    // Handle active transition (overrides position/orientation). Le mode vient de
    // poser mOwnNode sur la cible LIVE → on la capture comme point d'arrivée (elle
    // peut bouger, ex. orbit), puis updateTransition() blende depuis la pose figée.
    if (mTransitioning) {
        mTransitionEndPos = mOwnNode->getPosition();
        mTransitionEndOri = mOwnNode->getOrientation();
        mTransitionEndFov = fov;
        fov = updateTransition(dt);
    }
    mShownFov = fov;

    // Only attach camera when editor camera is NOT active
    if (!sEditorCameraActive) {
        if (mCamera->getParentSceneNode() != mOwnNode) {
            if (mCamera->getParentSceneNode())
                mCamera->getParentSceneNode()->detachObject(mCamera);
            mOwnNode->attachObject(mCamera);
        }
        mCamera->setFOVy(Ogre::Degree(fov));
    } else giveBack();          // la caméra de l'éditeur a été redemandée
}

std::optional<Ogre::Vector3> CameraNode::middleOfObject() const {
    // Un sol et le contour d'une sélection ne se choisissent pas à la souris : ils ne se visent pas non plus.
    for (const auto& [name, object] : mScene->getMovableObjects("Entity"))
        if (object->getQueryFlags() && object->isAttached() && object->isVisible() && object->getBoundingBox().isFinite())
            return object->getWorldBoundingBox(true).getCenter();
    return std::nullopt;
}

void CameraNode::followAim(float dt) {
    const auto* look = mSpec.getParam("look_at");
    const auto middle = look && look->stringVal == "object" ? middleOfObject() : std::nullopt;
    const Ogre::Vector3 wanted = middle.value_or(Ogre::Vector3::ZERO);
    // Une visée lente : un objet qui saute sur le temps continue de se voir sauter.
    constexpr float kSeconds = 2.0f;
    mAim += (wanted - mAim) * (mAimed ? 1.0f - std::exp(-dt / kSeconds) : 1.0f);
    mAimed = middle.has_value() || (look && look->stringVal != "object");
}

void CameraNode::updateOrbit(float radius, float speed, float height) {
    float angle = static_cast<float>(mPace.at(mTime, speed));
    float x = radius * std::sin(angle);
    float z = radius * std::cos(angle);
    mOwnNode->setPosition(mAim + Ogre::Vector3(x, height, z));
    mOwnNode->lookAt(mAim, Ogre::Node::TS_WORLD);
}

void CameraNode::updateFlyThrough(float dt, float speed, int axis) {
    mFlyPos += dt * std::abs(speed) * mFlyDir;

    // Ping-pong at limits (±100 units)
    const float limit = 100.0f;
    if (mFlyPos > limit) { mFlyPos = limit; mFlyDir = -1.0f; }
    if (mFlyPos < -limit) { mFlyPos = -limit; mFlyDir = 1.0f; }

    Ogre::Vector3 pos(0, 5, 0);
    (axis == 0 ? pos.x : axis == 1 ? pos.y : pos.z) = mFlyPos;
    mOwnNode->setPosition(pos);
    // À la verticale, l'horizon n'aide plus : on lève ou on baisse la tête d'un quart de tour.
    if (axis == 1) mOwnNode->setOrientation(Ogre::Quaternion(Ogre::Degree(90.0f * mFlyDir), Ogre::Vector3::UNIT_X));
    else mOwnNode->setDirection(axis == 0 ? Ogre::Vector3(mFlyDir, 0, 0) : Ogre::Vector3(0, 0, mFlyDir), Ogre::Node::TS_WORLD);
}

void CameraNode::updateShake(float intensity) {
    if (intensity < 0.001f) return;

    // Exponential decay when intensity is active
    mShakeDecay = intensity;

    Ogre::Vector3 pos = mOwnNode->getPosition();
    const float moment = static_cast<float>(std::fmod(mTime, 3600.0) * 30.0);
    float offsetX = noise1D(moment) * mShakeDecay * 2.0f;
    float offsetY = noise1D(moment + 100.0f) * mShakeDecay * 2.0f;
    float offsetZ = noise1D(moment + 200.0f) * mShakeDecay * 2.0f;
    pos += Ogre::Vector3(offsetX, offsetY, offsetZ);
    mOwnNode->setPosition(pos);
}

float CameraNode::updateDollyZoom(float speed, float targetDist, float fov) {
    // La distance va et vient ; l'angle compense, et ce qui est au centre garde sa taille.
    const float dist = std::max(targetDist * (1.0f + 0.5f * std::sin(static_cast<float>(mPace.at(mTime, speed)))), 1.0f);
    mOwnNode->setPosition(mAim + Ogre::Vector3(0, 5, dist));
    mOwnNode->lookAt(mAim, Ogre::Node::TS_WORLD);
    const float half = targetDist * Ogre::Math::Tan(Ogre::Degree(fov * 0.5f));
    return std::clamp(Ogre::Radian(2.0f * std::atan(half / dist)).valueDegrees(), 5.0f, 150.0f);
}

void CameraNode::updateTrack(float dt, float damping, float distance) {
    const auto middle = middleOfObject();
    const Ogre::Vector3 target = middle.value_or(Ogre::Vector3::ZERO);

    // Derrière et un peu au-dessus ; d'un coup au premier objet, comme la visée des autres modes.
    const Ogre::Vector3 wanted = target + Ogre::Vector3(0, 0.4f, 1.0f) * distance, now = mOwnNode->getPosition();
    const float part = mTracked ? 1.0f - std::pow(std::clamp(damping, 0.0f, 1.0f), dt * 60.0f) : 1.0f;
    mTracked = mTracked || middle;
    mOwnNode->setPosition(now + (wanted - now) * part);
    mOwnNode->lookAt(target, Ogre::Node::TS_WORLD);
}

void CameraNode::updateCrane(float radius, float amplitude, float speed) {
    const float angle = static_cast<float>(mPace.at(mTime, speed));
    mOwnNode->setPosition(mAim + Ogre::Vector3(radius * std::sin(angle), amplitude * std::sin(angle * 0.7f) + 0.4f * radius, radius * std::cos(angle)));
    mOwnNode->lookAt(mAim, Ogre::Node::TS_WORLD);
}

float CameraNode::updateTransition(float dt) {
    mTransitionElapsed += dt;
    float t = std::min(mTransitionElapsed / mTransitionDuration, 1.0f);
    // Smoothstep
    t = t * t * (3.0f - 2.0f * t);

    Ogre::Vector3 pos = mTransitionStartPos + (mTransitionEndPos - mTransitionStartPos) * t;
    Ogre::Quaternion ori = Ogre::Quaternion::Slerp(t, mTransitionStartOri, mTransitionEndOri, true);
    mOwnNode->setPosition(pos);
    mOwnNode->setOrientation(ori);

    if (mTransitionElapsed >= mTransitionDuration) mTransitioning = false;
    return mTransitionStartFov + (mTransitionEndFov - mTransitionStartFov) * t;
}

} // namespace bbfx
