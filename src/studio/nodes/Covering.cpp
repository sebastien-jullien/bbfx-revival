#include "Covering.h"
#include "SceneObjectNode.h"
#include "../../core/Animator.h"

#include <OgreMaterialManager.h>
#include <OgrePass.h>
#include <OgreTechnique.h>

#include <algorithm>

namespace bbfx {

std::string Covering::materialFor(const AnimationNode& object) {
    const auto* animator = Animator::instance();
    const Covering* last = nullptr;
    if (animator)
        for (const auto* one : animator->nodesOf<Covering>())
            if (one->isEnabled() && !one->mMaterial.empty() && one->getApplySeq(object.getName()) > (last ? last->getApplySeq(object.getName()) : 0)) last = one;
    return last ? last->mMaterial : std::string();
}

unsigned Covering::getApplySeq(const std::string& target) const {
    const auto found = mRank.find(target);
    return found != mRank.end() ? found->second : 0;
}

void Covering::dress(AnimationNode& target, bool) {
    if (auto* object = dynamic_cast<SceneObjectNode*>(&target)) object->dress();
}

void Covering::dressAll() {
    auto* animator = Animator::instance();
    if (!animator) return;
    const bool shown = isEnabled() && animator->getRegisteredNode(getName()) == this;
    for (const auto& name : mTargets)
        if (auto* target = animator->getRegisteredNode(name)) dress(*target, shown);
}

void Covering::cover(const std::string& material) {
    if (material == mMaterial) return;
    mMaterial = material;
    dressAll();
}

void Covering::followLinks() {
    auto* animator = Animator::instance();
    if (!animator) return;
    std::vector<std::string> now;
    for (const auto* source : animator->getSourceNodes(getInputs().at("entity"))) now.push_back(source->getName());
    if (now == mTargets) return;
    const auto before = std::exchange(mTargets, now);
    const auto has = [](const std::vector<std::string>& list, const std::string& name) { return std::find(list.begin(), list.end(), name) != list.end(); };
    for (const auto& name : before)
        if (!has(now, name)) {
            mRank.erase(name);
            if (auto* target = animator->getRegisteredNode(name)) dress(*target, false);
        }
    for (const auto& name : now)
        if (!has(before, name)) {
            mRank[name] = nextCascadeApplySeq();
            if (auto* target = animator->getRegisteredNode(name)) dress(*target, isEnabled());
        }
    showTargets(mTargets);
}

void Covering::update() {
    followLinks();
    takeSettings();
}

void Covering::setEnabled(bool en) {
    AnimationNode::setEnabled(en);
    if (en) takeSettings();
    dressAll();
}

void Covering::onLinkChanged() {
    if (isEnabled()) takeSettings();
    followLinks();
}

void Covering::cleanup() {
    mMaterial.clear();
    dressAll();         // d'abord : une matière portée ne se retire pas
    mTargets.clear();
    mRank.clear();
    for (const auto& name : mMade) Ogre::MaterialManager::getSingleton().remove(name, Ogre::RGN_DEFAULT);
    mMade.clear();
}

std::string Covering::wrapped(const char* prefix, const std::string& texture, const std::string& lighting) {
    const auto name = prefix + getName() + "_" + texture + "_" + lighting;
    auto& materials = Ogre::MaterialManager::getSingleton();
    if (materials.getByName(name, Ogre::RGN_DEFAULT)) return name;
    mMade.insert(name);
    auto* pass = materials.create(name, Ogre::RGN_DEFAULT)->getTechnique(0)->getPass(0);
    pass->createTextureUnitState(texture);
    pass->setLightingEnabled(lighting != "unlit");
    if (lighting != "unlit") {
        pass->setDiffuse(1.0f, 1.0f, 1.0f, 1.0f);
        pass->setAmbient(1.0f, 1.0f, 1.0f);
    }
    if (lighting == "emissive") pass->setSelfIllumination(1.0f, 1.0f, 1.0f);
    return name;
}

} // namespace bbfx
