#include "MeshFxNode.h"
#include "../core/Animator.h"
#include "../studio/nodes/SceneObjectNode.h"
#include "../core/Engine.h"
#include "../core/Meter.h"
#include <OgreMeshManager.h>
#include <OgreEntity.h>
#include <OgreSubEntity.h>
#include <OgreMaterial.h>
#include <OgreSceneManager.h>
#include <iostream>
#include <algorithm>

namespace bbfx {

static int sCloneCounter = 0;

MeshFxNode::MeshFxNode(const std::string& name, std::string fallbackMesh, std::string prefix)
    : AnimationNode(name), mFallbackMesh(std::move(fallbackMesh)), mPrefix(std::move(prefix)) {}

void MeshFxNode::declareTarget() {
    addInput(new AnimationPort("entity", 0.0f, true));  // multiLink
    ParamDef targetDef;
    targetDef.name = "target_entity";
    targetDef.type = ParamType::STRING;
    targetDef.readOnly = true; // N1 — mirror read-only (cible via le port entity-link)
    targetDef.tooltip = "Object linked to the entity input.";
    mSpec.addParam(targetDef);
    setParamSpec(&mSpec);
}

void MeshFxNode::follow() {
    createDeferredEntities();
    resolveTargets();
}

SceneObjectNode* MeshFxNode::findTargetSceneObj(const std::string& targetName) {
    if (targetName.empty()) return nullptr;
    auto* animator = Animator::instance();
    if (!animator) return nullptr;
    auto* targetNode = animator->getRegisteredNode(targetName);
    return targetNode ? dynamic_cast<SceneObjectNode*>(targetNode) : nullptr;
}

std::string MeshFxNode::meshOf(const std::string& targetName) {
    if (auto* sceneObj = findTargetSceneObj(targetName))
        if (auto* spec = sceneObj->getParamSpec())
            if (auto* mesh = spec->getParam("mesh_file"); mesh && !mesh->stringVal.empty()) return mesh->stringVal;
    return mFallbackMesh;
}

void MeshFxNode::addCloneForTarget(const std::string& targetName) {
    if (mClones.count(targetName)) return;
    const std::string sourceMesh = meshOf(targetName);

    // Create unique clone names
    std::string suffix = "_" + std::to_string(sCloneCounter++);
    std::string cloneName = mPrefix + suffix;
    std::string entName = "fx_ent" + suffix;
    std::string snName = "fx_sn" + suffix;

    FxClone clone;
    clone.sourceMesh = sourceMesh;
    clone.cloneMeshName = cloneName;
    clone.entityName = entName;
    clone.sceneNodeName = snName;
    clone.shader = makeShader(sourceMesh, cloneName);
    clone.shader->enable();
    clone.entityCreated = false;

    mClones[targetName] = std::move(clone);
}

void MeshFxNode::removeClone(const std::string& targetName) {
    auto it = mClones.find(targetName);
    if (it == mClones.end()) return;

    auto& clone = it->second;
    clone.shader->disable();

    // Restore target visibility (undo the setFxHidden(true) from resolveTargets)
    auto* sceneObj = findTargetSceneObj(targetName);
    if (sceneObj)
        sceneObj->setFxHidden(false);

    // Remove OGRE objects
    auto* sceneMgr = getScene();
    if (sceneMgr && clone.entityCreated) {
        try {
            if (sceneMgr->hasSceneNode(clone.sceneNodeName)) {
                auto* sn = sceneMgr->getSceneNode(clone.sceneNodeName);
                sn->detachAllObjects();
                sceneMgr->destroySceneNode(sn);
            }
            if (sceneMgr->hasEntity(clone.entityName)) {
                sceneMgr->destroyEntity(clone.entityName);
            }
        } catch (...) {}
    }

    mClones.erase(it);
}

void MeshFxNode::setCloneVisible(const std::string& targetName, bool vis) {
    auto it = mClones.find(targetName);
    if (it == mClones.end()) return;
    auto* sceneMgr = getScene();
    if (!sceneMgr) return;
    try {
        if (sceneMgr->hasSceneNode(it->second.sceneNodeName))
            sceneMgr->getSceneNode(it->second.sceneNodeName)->setVisible(vis);
    } catch (...) {}
}

void MeshFxNode::createDeferredEntities() {
    auto* sceneMgr = getScene();
    if (!sceneMgr) return;

    for (auto& [targetName, clone] : mClones) {
        if (clone.entityCreated) continue;
        auto cloneMesh = Ogre::MeshManager::getSingleton().getByName(clone.cloneMeshName);
        if (!cloneMesh) continue;
        try {
            auto* entity = sceneMgr->createEntity(clone.entityName, clone.cloneMeshName);
            // Tag clone entity with the target DAG node name so ViewportPicker
            // can map picks on FX clones back to the original SceneObjectNode
            entity->getUserObjectBindings().setUserAny(
                "bbfx_target_dag", Ogre::Any(targetName));
            auto* sceneNode = sceneMgr->getRootSceneNode()->createChildSceneNode(clone.sceneNodeName);
            sceneNode->attachObject(entity);
            Meter::own(*sceneNode, *this);
            clone.entityCreated = true;
        } catch (const std::exception& e) {
            std::cerr << "[MeshFx] Entity creation failed: " << e.what() << std::endl;
        }
    }
}

void MeshFxNode::setEnabled(bool en) {
    AnimationNode::setEnabled(en);
    if (en) {
        for (auto& [name, clone] : mClones) clone.shader->enable();
    } else {
        for (auto& [name, clone] : mClones) clone.shader->disable();
    }
}

void MeshFxNode::resolveTargets() {
    // Read target list from the DAG graph
    std::vector<std::string> newTargets;
    auto* animator = Animator::instance();
    if (animator) {
        auto& inputs = getInputs();
        auto it = inputs.find("entity");
        if (it != inputs.end()) {
            auto sources = animator->getSourceNodes(it->second);
            for (auto* srcNode : sources) {
                if (srcNode && !srcNode->getName().empty())
                    newTargets.push_back(srcNode->getName());
            }
        }
    }

    // Detect removed targets
    for (auto& old : mTargetNodeNames) {
        if (std::find(newTargets.begin(), newTargets.end(), old) == newTargets.end()) {
            removeClone(old);
        }
    }

    // Detect added targets. La copie attend, comme l'objet, que les images du modèle soient lues : sinon OGRE les
    // lit toutes sur place et l'image s'arrête un quart de seconde.
    std::vector<std::string> followed;
    for (auto& nt : newTargets) {
        const auto known = mClones.find(nt);
        const std::string mesh = meshOf(nt);
        if (known == mClones.end() || known->second.sourceMesh != mesh) {
            if (!SceneObjectNode::isMeshReady(mesh)) {
                if (known != mClones.end()) followed.push_back(nt);     // l'ancienne copie reste, le temps de la lecture
                continue;
            }
            if (known != mClones.end()) removeClone(nt);                // l'objet a changé de modèle
            addCloneForTarget(nt);
        }
        followed.push_back(nt);
    }

    mTargetNodeNames = followed;
    showTargets(newTargets);

    // Sync each clone with its target
    auto* sceneMgr = getScene();

    for (auto& targetName : mTargetNodeNames) {
        auto* sceneObj = findTargetSceneObj(targetName);
        if (!sceneObj || !sceneObj->getSceneNode()) continue;
        auto it = mClones.find(targetName);
        if (it == mClones.end()) continue;

        if (!sceneObj->isEnabled()) {
            setCloneVisible(targetName, false);
            continue;
        }

        // Respect the SceneObjectNode's intended visibility (ParamSpec BOOL / DAG port).
        // The clone replaces the original, so the original must stay hidden.
        // Use setFxHidden(true) — separate from mUserVisible so isNodeVisible() still works.
        setCloneVisible(targetName, sceneObj->isNodeVisible());

        sceneObj->setFxHidden(true);

        // Position clone at target + transfer materials
        if (sceneMgr && it->second.entityCreated) {
            try {
                if (sceneMgr->hasSceneNode(it->second.sceneNodeName)) {
                    auto* fxSn = sceneMgr->getSceneNode(it->second.sceneNodeName);
                    fxSn->setPosition(sceneObj->getSceneNode()->_getDerivedPosition());
                    fxSn->setScale(sceneObj->getSceneNode()->_getDerivedScale());
                    fxSn->setOrientation(sceneObj->getSceneNode()->_getDerivedOrientation());
                }
                // Transfer materials from original entity to clone
                auto* origEntity = sceneObj->getEntity();
                if (origEntity && wearsTarget() && sceneMgr->hasEntity(it->second.entityName)) {
                    auto* cloneEntity = sceneMgr->getEntity(it->second.entityName);
                    const auto origSubs = origEntity->getNumSubEntities();
                    const auto cloneSubs = cloneEntity->getNumSubEntities();

                    // Transfer materials from original to clone
                    const auto numSubs = std::min(origSubs, cloneSubs);
                    for (std::size_t i = 0; i < numSubs; ++i) {
                        auto matName = origEntity->getSubEntity(i)->getMaterialName();
                        auto cloneMatName = cloneEntity->getSubEntity(i)->getMaterialName();
                        if (!matName.empty() && matName != cloneMatName) {
                            cloneEntity->getSubEntity(i)->setMaterialName(matName);
                        }
                    }
                }
            } catch (...) {}
        }
    }
}

void MeshFxNode::deformOwnCopy() {
    FxClone copy;
    copy.cloneMeshName = mPrefix;
    copy.shader = makeShader(mFallbackMesh, mPrefix);
    copy.shader->enable();
    copy.entityCreated = true;   // l'objet est au script
    mClones[""] = std::move(copy);
}

void MeshFxNode::enable() {
    for (auto& [name, clone] : mClones) clone.shader->enable();
}

void MeshFxNode::disable() {
    for (auto& [name, clone] : mClones) clone.shader->disable();
}

void MeshFxNode::cleanup() {
    // Disable all shaders, restore target visibilities, and DESTROY clone OGRE objects
    auto* sceneMgr = getScene();
    for (auto& [name, clone] : mClones) {
        clone.shader->disable();
        auto* sceneObj = findTargetSceneObj(name);
        if (sceneObj)
            sceneObj->setFxHidden(false);
        // Destroy clone OGRE objects (not just hide)
        if (sceneMgr && clone.entityCreated && !clone.sceneNodeName.empty()) {
            try {
                if (sceneMgr->hasSceneNode(clone.sceneNodeName)) {
                    auto* sn = sceneMgr->getSceneNode(clone.sceneNodeName);
                    sn->detachAllObjects();
                    sceneMgr->destroySceneNode(sn);
                }
                if (sceneMgr->hasEntity(clone.entityName)) {
                    sceneMgr->destroyEntity(clone.entityName);
                }
            } catch (...) {}
        }
    }
    mClones.clear();
}

void MeshFxNode::onLinkChanged() {
    resolveTargets();
}

} // namespace bbfx
