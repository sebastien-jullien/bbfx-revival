#include "ShowCamera.h"

#include "nodes/ShotNode.h"
#include "../core/Animator.h"
#include "../core/Engine.h"
#include "../core/PrimitiveNodes.h"

#include <OgreCamera.h>
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>

#include <algorithm>

namespace bbfx {

CameraPose CameraPose::between(const CameraPose& a, const CameraPose& b, float part) {
    const auto mix = [part](const auto& x, const auto& y) { return x + (y - x) * part; };
    return {mix(a.position, b.position), Ogre::Quaternion::Slerp(part, a.turn, b.turn, true), mix(a.lens, b.lens),
            mix(a.focus, b.focus), mix(a.aperture, b.aperture), mix(a.shutter, b.shutter)};
}

ShowCamera& ShowCamera::instance() {
    static ShowCamera camera;
    return camera;
}

void ShowCamera::launch(ShotNode& shot, double late) {
    auto& rig = mRigs[shot.getScene()];
    rig.from = rig.shown;
    rig.blend = rig.placed && rig.shot != &shot ? shot.getBlend() : 0.0;
    rig.shot = &shot;
    rig.beat = late;
    rig.seconds = late * 60.0 / RootTimeNode::instance()->getBPM();
    rig.fresh = true;
    rig.ofMusic = false;
    mFree = false;
    mLastScene = shot.getScene();
    ++mLaunches;
}

std::optional<std::pair<std::string, double>> ShowCamera::getShown() const {
    const auto it = mFree ? mRigs.end() : mRigs.find(mLastScene);
    if (it == mRigs.end() || !it->second.shot) return std::nullopt;
    return std::pair{it->second.shot->getName(), it->second.beat};
}

void ShowCamera::forget(const ShotNode& shot) {
    for (auto& [scene, rig] : mRigs)
        if (rig.shot == &shot) rig.shot = nullptr;
}

void ShowCamera::unlaunch(const ShotNode& shot, double beat) {
    const auto it = mRigs.find(shot.getScene());
    if (it == mRigs.end() || it->second.shot != &shot) return;
    auto& rig = it->second;
    rig.shot = nullptr;
    rig.beat = beat;
    rig.seconds = beat * 60.0 / RootTimeNode::instance()->getBPM();
    rig.blend = 0.0;
    rig.fresh = rig.ofMusic = true;
}

void ShowCamera::hold() {
    if (const auto it = mRigs.find(mLastScene); it != mRigs.end()) it->second.ofMusic = true;
}

void ShowCamera::restartAt(double beat) {
    for (auto& [scene, rig] : mRigs) {
        rig.beat = beat;
        rig.seconds = beat * 60.0 / RootTimeNode::instance()->getBPM();
        rig.blend = 0.0;
        rig.fresh = true;
    }
    mLast = beat;
}

void ShowCamera::rest() {
    for (auto& [scene, rig] : mRigs) {
        rig.shot = nullptr;
        rig.beat = rig.seconds = 0.0;
    }
    mLastScene = nullptr;
}

const ShotNode* ShowCamera::getShot(Ogre::SceneManager* scene) const {
    const auto it = mRigs.find(scene);
    return it != mRigs.end() ? it->second.shot : nullptr;
}

void ShowCamera::give(Ogre::SceneManager* scene, Rig& rig, bool toShow) {
    auto* camera = scene->getCamera("MainCamera");
    if (toShow == (rig.node && camera->getParentSceneNode() == rig.node)) return;
    if (toShow && !rig.node) rig.node = scene->getRootSceneNode()->createChildSceneNode();
    camera->detachFromParent();
    // L'éditeur retrouve sa caméra à la place où il l'a laissée.
    (toShow ? rig.node : scene->getSceneNode(Engine::kEditorPlace))->attachObject(camera);
    if (!toShow) camera->setFOVy(Ogre::Degree(45.0f));
}

void ShowCamera::update(bool live, bool watched, float dt) {
    auto* time = RootTimeNode::instance();
    const double now = time->getExactBeat();
    // Reprendre la lecture ou passer en spectacle rend la main au show.
    if ((live && !mLive) || (watched && !mWatched)) mFree = false;
    mLive = live;
    mWatched = watched;
    // En pause, un plan lancé à la main se déroule quand même, au tempo.
    const double passed = live ? std::max(0.0, now - mLast) : dt * time->getBPM() / 60.0;
    mLast = now;

    // Un décor dont aucun plan n'a été lancé montre le premier de ses plans.
    if (!mFree)
        for (auto* shot : Animator::instance()->nodesOf<ShotNode>())
            if (shot->isEnabled() && !mRigs[shot->getScene()].shot) mRigs[shot->getScene()].shot = shot;

    for (auto& [scene, rig] : mRigs) {
        auto& lens = Engine::instance()->settingOf(scene).lens;
        const bool drives = rig.shot && rig.shot->isEnabled() && !mFree;
        give(scene, rig, drives);
        if (!drives) {
            if (rig.placed) lens = {};
            rig.placed = false;
            continue;
        }
        rig.ofMusic |= live;
        const bool cut = rig.fresh && rig.blend <= 0.0;     // rien ne relie cette image à la précédente : pas de filé
        if (!std::exchange(rig.fresh, false) && (live || !rig.ofMusic)) {
            rig.beat += passed;
            rig.seconds += passed * 60.0 / time->getBPM();
        }
        auto pose = rig.shot->poseAt(rig.beat, rig.seconds);
        if (rig.beat < rig.blend) {
            const float part = static_cast<float>(rig.beat / rig.blend);
            pose = CameraPose::between(rig.from, pose, part * part * (3.0f - 2.0f * part));
        }
        rig.shown = pose;
        rig.placed = true;
        rig.node->setPosition(pose.position);
        rig.node->setOrientation(pose.turn);
        scene->getCamera("MainCamera")->setFOVy(Ogre::Degree(pose.lens));
        lens = {pose.aperture, pose.focus, cut ? 0.0f : pose.shutter};
    }
}

} // namespace bbfx
