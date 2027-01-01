#include "ColorShiftNode.h"
#include "../core/LiveMaterial.h"
#include "../core/Animator.h"
#include "../core/NodeSettings.h"
#include "../studio/nodes/Covering.h"
#include "../studio/nodes/FacesNode.h"
#include "../studio/nodes/SceneObjectNode.h"
#include "../studio/render/Matter.h"
#include "ShaderFxNode.h"
#include <OgreEntity.h>
#include <OgreMaterialManager.h>
#include <OgreSubEntity.h>
#include <OgreTechnique.h>
#include <algorithm>
#include <cmath>
#include <set>

namespace bbfx {

ColorShiftNode::ColorShiftNode(const std::string& nodeName)
    : AnimationNode(nodeName)
{
    // Entity input — visual anchor for linking from SceneObjectNode
    addInput(new AnimationPort("entity", 0.0f, true));
    // HSV controls
    addInput(new AnimationPort("hue_shift", 0.0f));
    addInput(new AnimationPort("saturation", 1.0f));
    addInput(new AnimationPort("brightness", 1.0f));
    NodeSettings(*this, mSpec).choice("scope", "Tints", "linked", {"linked", "every_object"},
        "linked: the linked objects only.\nevery_object: the first linked object and all those that wear the same material, as in the projects made before BBFx 3.9.");
    setParamSpec(&mSpec);
}

ColorShiftNode::~ColorShiftNode() = default;

Ogre::ColourValue ColorShiftNode::hsvToRgb(float h, float s, float v) {
    // Normalize hue to 0-360
    h = std::fmod(h, 360.0f);
    if (h < 0.0f) h += 360.0f;

    float c = v * s;
    float x = c * (1.0f - std::fabs(std::fmod(h / 60.0f, 2.0f) - 1.0f));
    float m = v - c;

    float r, g, b;
    if (h < 60.0f)       { r = c; g = x; b = 0; }
    else if (h < 120.0f) { r = x; g = c; b = 0; }
    else if (h < 180.0f) { r = 0; g = c; b = x; }
    else if (h < 240.0f) { r = 0; g = x; b = c; }
    else if (h < 300.0f) { r = x; g = 0; b = c; }
    else                 { r = c; g = 0; b = x; }

    return Ogre::ColourValue(r + m, g + m, b + m, 1.0f);
}

void ColorShiftNode::setEnabled(bool en) {
    AnimationNode::setEnabled(en);
    if (!en) giveBack();
}

void ColorShiftNode::cleanup() { giveBack(); }

/// Une image d'écran donne sa lumière par `glow` et garde une couleur presque noire (`OwnMatter::wear`).
static bool isScreen(const Ogre::Vector4& color, const Ogre::Vector4& glow) {
    return glow.w > 0.0f && std::max({color.x, color.y, color.z}) <= 0.02f;
}

/// La teinte prend la place de la couleur ; la dernière valeur, transparence ou force, reste.
static Ogre::Vector4 tinted(const Ogre::Vector4& own, const Ogre::ColourValue& tint, float part = 1.0f) {
    return {tint.r * part, tint.g * part, tint.b * part, own.w};
}

void ColorShiftNode::restore(const Tinted& one) {
    onEveryPass(*one.material, [&](Ogre::Pass& pass) {
        pass.setEmissive(one.emissive);
        pass.setDiffuse(one.diffuse);
        pass.setAmbient(one.ambient);
    });
    if (!matter::is(*one.material)) return;
    matter::set(*one.material, "color", one.color);
    matter::set(*one.material, "glow", one.glow);
}

const ColorShiftNode::Tinted* ColorShiftNode::tintedByAnother(const Ogre::MaterialPtr& material) const {
    for (const auto* other : Animator::instance()->nodesOf<ColorShiftNode>())
        if (other != this)
            for (const auto& one : other->mTinted)
                if (one.material == material) return &one;
    return nullptr;
}

void ColorShiftNode::undress(const std::vector<SceneObjectNode*>& except) const {
    const auto* animator = mCopies.empty() ? nullptr : Animator::instance();
    if (!animator) return;
    for (const auto* object : animator->nodesOf<SceneObjectNode>()) {
        if (!object->getEntity() || std::find(except.begin(), except.end(), object) != except.end()) continue;
        for (auto* part : object->getEntity()->getSubEntities())
            for (const auto& copy : mCopies)
                if (part->getMaterial() == copy.own) { part->setMaterial(copy.from); break; }
    }
}

/// Une matière que porte aussi un objet non relié est copiée : la teinte ne vaut que pour les objets reliés.
void ColorShiftNode::separate(const std::vector<SceneObjectNode*>& objects) {
    undress(objects);
    std::set<const Ogre::Material*> elsewhere;
    for (const auto* other : Animator::instance()->nodesOf<SceneObjectNode>())
        if (other->getEntity() && std::find(objects.begin(), objects.end(), other) == objects.end())
            for (const auto* part : other->getEntity()->getSubEntities()) elsewhere.insert(part->getMaterial().get());
    for (auto* object : objects) {
        if (ShaderFxNode::wornBy(*object) || FacesNode::wornBy(*object) || !Covering::materialFor(*object).empty()) continue;
        for (auto* part : object->getEntity()->getSubEntities()) {
            const auto worn = part->getMaterial();
            if (!worn || !elsewhere.count(worn.get())) continue;
            // Teintée avant qu'un autre objet la prenne : elle reprend ses couleurs avant la copie.
            std::erase_if(mTinted, [&](const Tinted& one) {
                if (one.material != worn) return false;
                restore(one);
                return true;
            });
            auto copy = std::find_if(mCopies.begin(), mCopies.end(), [&](const Copy& one) { return one.from == worn; });
            if (copy == mCopies.end()) {
                static int sCopies = 0;
                copy = mCopies.insert(copy, Copy{worn, copyMaterial(worn, getName() + "/tint/" + std::to_string(++sCopies))});
            }
            part->setMaterial(copy->own);
        }
    }
}

void ColorShiftNode::giveBack() {
    for (const auto& one : mTinted) restore(one);
    mTinted.clear();
    undress({});
    for (const auto& copy : mCopies) Ogre::MaterialManager::getSingleton().remove(copy.own);
    mCopies.clear();
}

void ColorShiftNode::tint(const Ogre::MaterialPtr& material, const Ogre::ColourValue& now) {
    if (material->getNumTechniques() == 0 || material->getTechnique(0)->getNumPasses() == 0) return;
    const auto& pass = *material->getTechnique(0)->getPass(0);
    const bool physical = matter::is(*material);
    const auto* another = tintedByAnother(material);
    auto known = std::find_if(mTinted.begin(), mTinted.end(), [&](const Tinted& one) { return one.material == material; });
    const bool fresh = known == mTinted.end();
    if (fresh) {
        if (another) mTinted.push_back(*another);
        else mTinted.emplace_back();
        known = mTinted.end() - 1;
        known->material = material;
    }
    // Ce que la matière porte et qu'on n'a pas posé vient de son nœud ou de l'éditeur : c'est sa vraie couleur.
    bool lay = now != mShown;
    const auto learn = [&](auto& original, const auto& worn, const auto& laid) {
        if (!fresh && worn == laid) return;
        lay = true;
        if (!another) original = worn;
    };
    learn(known->emissive, pass.getEmissive(), mShown);
    learn(known->diffuse, pass.getDiffuse(), mShown);
    learn(known->ambient, pass.getAmbient(), mShown);
    if (physical) {
        const auto color = matter::get(*material, "color"), glow = matter::get(*material, "glow");
        const bool was = isScreen(known->color, known->glow);
        const auto laidColor = tinted(known->color, mShown, was ? 0.02f : 1.0f), laidGlow = was ? tinted(known->glow, mShown) : known->glow;
        learn(known->color, color, laidColor);
        learn(known->glow, glow, laidGlow);
    }
    if (!lay) return;
    onEveryPass(*material, [&](Ogre::Pass& shown) {
        shown.setEmissive(now);
        shown.setDiffuse(now);
        shown.setAmbient(now);
    });
    if (!physical) return;
    const bool screen = isScreen(known->color, known->glow);
    matter::set(*material, "color", tinted(known->color, now, screen ? 0.02f : 1.0f));
    matter::set(*material, "glow", screen ? tinted(known->glow, now) : known->glow);
}

void ColorShiftNode::update() {
    const bool every = mSpec.getParam("scope")->stringVal == "every_object";
    std::vector<SceneObjectNode*> objects;
    for (auto* source : Animator::instance()->getSourceNodes(getInputs().at("entity"))) {
        if (auto* object = dynamic_cast<SceneObjectNode*>(source); object && object->getEntity()) objects.push_back(object);
        if (every) break;
    }
    if (objects.empty()) return giveBack();
    if (!mCopies.empty() && (every || mRevision != matter::revision())) giveBack();
    mRevision = matter::revision();
    if (!every) separate(objects);

    std::vector<Ogre::MaterialPtr> worn;
    for (const auto* object : objects)
        for (const auto* part : object->getEntity()->getSubEntities())
            if (const auto& material = part->getMaterial(); material && std::find(worn.begin(), worn.end(), material) == worn.end()) worn.push_back(material);
    std::erase_if(mTinted, [&](const Tinted& one) {
        if (std::find(worn.begin(), worn.end(), one.material) != worn.end()) return false;
        restore(one);
        return true;
    });
    const auto now = hsvToRgb(valueOf(*this, "hue_shift"), valueOf(*this, "saturation"), valueOf(*this, "brightness"));
    for (const auto& material : worn) tint(material, now);
    mShown = now;
}

} // namespace bbfx
