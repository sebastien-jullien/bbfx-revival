#pragma once

#include "Matter.h"
#include "../../core/Preload.h"

#include <OgreMaterialManager.h>
#include <OgrePass.h>
#include <OgreTechnique.h>
#include <OgreTextureUnitState.h>

#include <string>

namespace bbfx {

/// La matière d'un nœud qui dessine lui-même (essaim, texte, forme sculptée) : son propre programme
/// de sommets, habillé avec les valeurs et les images de la matière choisie.
class OwnMatter {
public:
    /// `base` : matière de bbfx_matters.material dont les programmes sont ceux du nœud.
    explicit OwnMatter(const std::string& base) {
        static int sCount = 0;
        const auto source = Ogre::MaterialManager::getSingleton().getByName(base, Ogre::RGN_AUTODETECT);
        source->load();
        mMaterial = source->clone(base + "_" + std::to_string(++sCount), Ogre::RGN_DEFAULT);
        mMaterial->load();
    }
    ~OwnMatter() { if (auto* materials = Ogre::MaterialManager::getSingletonPtr()) materials->remove(mMaterial); }
    OwnMatter(const OwnMatter&) = delete;
    OwnMatter& operator=(const OwnMatter&) = delete;

    const Ogre::MaterialPtr& get() const { return mMaterial; }
    Ogre::Pass* pass(int technique = 0) const { return mMaterial->getTechnique(static_cast<unsigned short>(technique))->getPass(0); }

    /// Prend l'allure de cette matière : toutes ses valeurs si elle est physique, sa première image sinon.
    /// Sans effet si c'est déjà la sienne. `picture` la recouvre : un écran si `screen` > 0, une peinture sinon.
    /// `seeThrough` : l'image a des trous, l'objet disparaît là où elle est vide.
    void wear(const std::string& name, const std::string& picture, float screen, bool seeThrough = false) {
        const auto key = name + '\n' + picture + '\n' + std::to_string(screen) + (seeThrough ? "\nclear\n" : "\n") + std::to_string(matter::revision());
        if (key == mWorn || !Preload::instance().ready(name) || !Preload::instance().readyPicture(picture)) return;        // l'allure d'avant reste le temps de lire les images
        mWorn = key;
        const auto source = Ogre::MaterialManager::getSingleton().getByName(name.empty() ? "BBFx/PlainMatter" : name, Ogre::RGN_AUTODETECT);
        const auto plain = Ogre::MaterialManager::getSingleton().getByName("BBFx/PlainMatter", Ogre::RGN_AUTODETECT);
        const bool physical = source && matter::is(*source);
        const auto& from = physical ? source : plain;
        from->load();
        auto* target = pass();
        target->getFragmentProgramParameters()->copyMatchingNamedConstantsFrom(*from->getTechnique(0)->getPass(0)->getFragmentProgramParameters());
        for (const auto& image : matter::pictures()) matter::setPicture(*mMaterial, image.unit, matter::picture(*from, image.unit));
        if (!physical && source && source->getNumTechniques() && source->getTechnique(0)->getNumPasses()) {
            const auto& units = source->getTechnique(0)->getPass(0)->getTextureUnitStates();
            if (!units.empty()) matter::setPicture(*mMaterial, 0, units[0]->getTextureName());
        }
        if (!picture.empty()) {
            matter::set(*mMaterial, "matter", Ogre::Vector4(0.0f));
            if (screen > 0.0f) {        // un écran donne sa propre lumière
                matter::set(*mMaterial, "color", {0.02f, 0.02f, 0.02f, 1.0f});
                matter::set(*mMaterial, "glow", {1.0f, 1.0f, 1.0f, screen});
                matter::setPicture(*mMaterial, 0, "");
                matter::setPicture(*mMaterial, 3, picture);
            } else {
                matter::set(*mMaterial, "color", Ogre::Vector4(1.0f));
                matter::setPicture(*mMaterial, 0, picture);
            }
        }
        matter::setOpacity(*mMaterial, matter::get(*mMaterial, "color").w, seeThrough && !picture.empty());
        for (int t = 1; t < static_cast<int>(mMaterial->getNumTechniques()); ++t) mMaterial->getTechnique(t)->getPass(0)->setDepthWriteEnabled(true);
    }

    /// Pose une constante dans les programmes de sommets de toutes les techniques : l'ombre suit la forme.
    template <class T> void shape(const char* name, const T& value) {
        for (int t = 0; t < static_cast<int>(mMaterial->getNumTechniques()); ++t) {
            const auto params = pass(t)->getVertexProgramParameters();
            if (params->_findNamedConstantDefinition(name)) params->setNamedConstant(name, value);
        }
    }

private:
    Ogre::MaterialPtr mMaterial;
    std::string mWorn = "\r";
};

} // namespace bbfx
