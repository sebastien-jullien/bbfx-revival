#include "MeshFxNode.h"
#include "../core/Animator.h"
#include "../studio/nodes/SceneObjectNode.h"
#include "../core/Engine.h"
#include "../core/Language.h"
#include "../core/Meter.h"
#include <OgreMeshManager.h>
#include <OgreEntity.h>
#include <OgreSubEntity.h>
#include <OgreMaterial.h>
#include <OgreSceneManager.h>
#include <iostream>
#include <algorithm>
#include <utility>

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
    linkedObjects();
    makeClones();
    createDeferredEntities();
    placeClones();
    std::string error;
    if (mOther) error = tr("Only a 3D object can be deformed");
    else if (!mRefused.empty()) error = trWith("This model cannot be deformed: {}", mRefused.begin()->second);
    if (error != mSaid) setErrorText(mSaid = error);
}

SceneObjectNode* MeshFxNode::findTargetSceneObj(const std::string& targetName) {
    if (targetName.empty()) return nullptr;
    auto* animator = Animator::instance();
    if (!animator) return nullptr;
    auto* targetNode = animator->getRegisteredNode(targetName);
    return targetNode ? dynamic_cast<SceneObjectNode*>(targetNode) : nullptr;
}

/// Le maillage que l'objet montre vraiment : importé, reçu par `mesh_source` ou nommé. Vide tant qu'il n'en montre pas.
std::string MeshFxNode::meshOf(const std::string& targetName) {
    const auto* object = findTargetSceneObj(targetName);
    return object && object->getEntity() ? object->getMeshName() : std::string();
}

void MeshFxNode::addCloneForTarget(const std::string& targetName, const std::string& mesh) {
    const std::string suffix = "_" + std::to_string(sCloneCounter++);
    FxClone clone;
    clone.sourceMesh = mesh;
    clone.cloneMeshName = mPrefix + suffix;
    clone.entityName = "fx_ent" + suffix;
    clone.sceneNodeName = "fx_sn" + suffix;
    try {
        clone.shader = makeShader(mesh, clone.cloneMeshName);
        clone.shader->setDagDrivenTime(true);
        clone.shader->enable();
    } catch (const std::exception& e) {
        std::cerr << "[MeshFx] '" << mesh << "' cannot be deformed: " << e.what() << std::endl;
        mRefused[targetName] = mesh;        // l'objet reste tel quel ; un autre modèle sera essayé
        return;
    }
    if (const auto source = Ogre::MeshManager::getSingleton().getByName(mesh, Ogre::RGN_AUTODETECT)) clone.sourceHandle = source->getHandle();
    mRefused.erase(targetName);
    mClones[targetName] = std::move(clone);
}

void MeshFxNode::removeClone(const std::string& targetName) {
    auto it = mClones.find(targetName);
    if (it == mClones.end()) return;

    auto& clone = it->second;
    clone.shader->disable();

    // L'objet revient, si cette copie le remplaçait.
    if (auto* object = clone.worn ? findTargetSceneObj(targetName) : nullptr) object->setFxHidden(false);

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
            entity->getUserObjectBindings().setUserAny("bbfx_still_box", Ogre::Any(clone.shader->getStillBounds()));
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
    bool left = false;
    for (auto& [name, clone] : mClones) {
        if (en) { clone.shader->enable(); continue; }       // `follow` remontre la copie à la même image
        clone.shader->disable();
        setCloneVisible(name, false);
        if (!std::exchange(clone.worn, false)) continue;
        left = true;
        if (auto* object = findTargetSceneObj(name)) object->setFxHidden(false);
    }
    // Une autre déformation des mêmes objets prend la suite sans attendre : elle est peut-être déjà calculée pour cette image.
    if (auto* animator = left ? Animator::instance() : nullptr)
        for (auto* other : animator->nodesOf<MeshFxNode>())
            if (other != this && other->isEnabled()) other->placeClones();
}

void MeshFxNode::linkedObjects() {
    std::vector<std::string> names;
    mOther = false;
    if (const auto* animator = Animator::instance())
        for (const auto* source : animator->getSourceNodes(getInputs().at("entity"))) {
            if (dynamic_cast<const SceneObjectNode*>(source)) names.push_back(source->getName());
            else mOther = true;
        }
    for (const auto& before : mTargetNodeNames)
        if (std::find(names.begin(), names.end(), before) == names.end()) {
            removeClone(before);
            mRanks.erase(before);
            mRefused.erase(before);
        }
    for (const auto& name : names)
        if (!mRanks.count(name)) mRanks[name] = nextCascadeApplySeq();
    if (names != mTargetNodeNames) showTargets(names);
    mTargetNodeNames = std::move(names);
}

/// La copie attend, comme l'objet, que les images du modèle soient lues : sinon OGRE les lit toutes sur place et
/// l'image s'arrête un quart de seconde.
void MeshFxNode::makeClones() {
    for (const auto& name : mTargetNodeNames) {
        const auto mesh = meshOf(name);
        if (mesh.empty()) { removeClone(name); continue; }
        const auto source = Ogre::MeshManager::getSingleton().getByName(mesh, Ogre::RGN_AUTODETECT);
        const auto known = mClones.find(name);
        if (known != mClones.end() && known->second.sourceMesh == mesh && (!source || known->second.sourceHandle == source->getHandle())) continue;
        if (const auto refused = mRefused.find(name); refused != mRefused.end() && refused->second == mesh) continue;
        if (!SceneObjectNode::isMeshReady(mesh)) continue;      // l'ancienne copie reste, le temps de la lecture
        const float moment = known != mClones.end() ? known->second.shader->moment() : 0.0f;
        removeClone(name);
        addCloneForTarget(name, mesh);
        if (const auto made = mClones.find(name); made != mClones.end()) made->second.shader->resumeAt(moment);
    }
}

bool MeshFxNode::wins(const std::string& object) const {
    const auto mine = mRanks.find(object);
    if (mine == mRanks.end()) return false;
    for (const auto* other : Animator::instance()->nodesOf<MeshFxNode>()) {
        if (other == this || !other->isEnabled()) continue;
        const auto clone = other->mClones.find(object);
        const auto rank = other->mRanks.find(object);
        if (clone != other->mClones.end() && clone->second.entityCreated && rank != other->mRanks.end() && rank->second > mine->second) return false;
    }
    return true;
}

void MeshFxNode::placeClones() {
    auto* scene = getScene();
    if (!scene) return;
    for (const auto& name : mTargetNodeNames) {
        auto* object = findTargetSceneObj(name);
        const auto found = mClones.find(name);
        if (!object || !object->getSceneNode() || found == mClones.end()) continue;
        auto& clone = found->second;
        clone.worn = clone.entityCreated && wins(name);
        clone.shown = clone.worn && object->isNodeVisible();
        setCloneVisible(name, clone.shown);
        if (!clone.worn) continue;
        object->setFxHidden(true);          // la copie prend sa place ; `isNodeVisible` dit toujours ce que veut l'utilisateur
        const auto* body = object->getEntity();
        try {
            if (scene->hasSceneNode(clone.sceneNodeName)) {
                auto* place = scene->getSceneNode(clone.sceneNodeName);
                place->setPosition(object->getSceneNode()->_getDerivedPosition());
                place->setScale(object->getSceneNode()->_getDerivedScale());
                place->setOrientation(object->getSceneNode()->_getDerivedOrientation());
            }
            if (!body || !wearsTarget() || !scene->hasEntity(clone.entityName)) continue;
            if (clone.shown) clone.shader->pose(*body);
            const auto* copy = scene->getEntity(clone.entityName);
            for (std::size_t i = 0; i < std::min(body->getNumSubEntities(), copy->getNumSubEntities()); ++i)
                if (const auto& worn = body->getSubEntity(i)->getMaterial(); worn && worn != copy->getSubEntity(i)->getMaterial())
                    copy->getSubEntity(i)->setMaterial(worn);
        } catch (const std::exception& e) {
            std::cerr << "[MeshFx] '" << name << "': " << e.what() << std::endl;
        }
    }
}

void MeshFxNode::deformOwnCopy() {
    FxClone copy;
    copy.cloneMeshName = mPrefix;
    copy.shader = makeShader(mFallbackMesh, mPrefix);
    copy.shader->enable();
    copy.entityCreated = copy.worn = true;      // l'objet est au script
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
        if (auto* object = clone.worn ? findTargetSceneObj(name) : nullptr) object->setFxHidden(false);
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

/// Appelé hors de `tick`, donc sans garde : aucune copie ici, `follow` les fait à l'image suivante.
void MeshFxNode::onLinkChanged() { linkedObjects(); }

} // namespace bbfx
