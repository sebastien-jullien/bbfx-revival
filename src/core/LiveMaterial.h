#pragma once

#include <OgreMaterial.h>
#include <OgreMaterialManager.h>
#include <OgrePass.h>
#include <OgreRTShaderSystem.h>
#include <OgreTechnique.h>
#include <algorithm>

/// Changer une matière déjà affichée.
///
/// Une matière sans programme écrit à la main est montrée par une seconde technique, que le générateur
/// d'OGRE tire de la première : un changement fait sur la seule première reste invisible. Refaire cette
/// technique détruit et recompile un programme ; ici la valeur est posée sur les deux.
namespace bbfx {

/// Applique un changement à la première passe de chaque technique.
template <class Change>
void onEveryPass(Ogre::Material& material, Change&& change) {
    for (auto* technique : material.getTechniques())
        if (technique->getNumPasses() > 0) change(*technique->getPass(0));
}

/// Fait refaire le shader : seulement quand la formule change, jamais pour une valeur.
inline void rebuildShader(Ogre::Material& material) {
    if (auto* shaders = Ogre::RTShader::ShaderGenerator::getSingletonPtr())
        shaders->invalidateMaterial(Ogre::RTShader::ShaderGenerator::DEFAULT_SCHEME_NAME, material);
}

/// Copie d'une matière, à soi. Une matière déjà affichée porte aussi sa technique générée, que le
/// générateur ne connaîtrait pas chez la copie : elle resterait figée. Il lui en fera une neuve.
inline Ogre::MaterialPtr copyMaterial(const Ogre::MaterialPtr& source, const std::string& name,
                                      const std::string& group = Ogre::RGN_DEFAULT) {
    source->load();
    auto copy = source->clone(name, group);
    for (auto i = static_cast<unsigned short>(copy->getNumTechniques()); i-- > 0;)
        if (copy->getTechnique(i)->getSchemeName() == Ogre::RTShader::ShaderGenerator::DEFAULT_SCHEME_NAME) copy->removeTechnique(i);
    copy->compile();
    return copy;
}

/// Reflets visibles : le shader généré n'en contient le calcul que s'ils existaient à sa création.
inline bool shines(const Ogre::Pass& pass) {
    return pass.getShininess() > 0.0f && pass.getSpecular() != Ogre::ColourValue::Black;
}

/// Le shader généré sait-il déplacer cette couche ? Il ne l'apprend que si elle bougeait à sa création.
inline bool movesLayer(Ogre::Pass& pass, unsigned short layer) {
    if (!pass.hasVertexProgram()) return false;
    const auto& known = pass.getVertexProgramParameters()->getAutoConstantList();
    return std::any_of(known.begin(), known.end(), [layer](const auto& entry) {
        return entry.paramType == Ogre::GpuProgramParameters::ACT_TEXTURE_MATRIX && entry.data == layer;
    });
}

/// Déplace, tourne ou agrandit une couche de texture.
template <class Change>
void moveLayer(Ogre::Material& material, unsigned short layer, Change&& change) {
    bool rebuild = false;
    onEveryPass(material, [&](Ogre::Pass& pass) {
        if (layer >= pass.getNumTextureUnitStates()) return;
        auto* unit = pass.getTextureUnitState(layer);
        change(*unit);
        const bool generated = pass.getParent()->getSchemeName() == Ogre::RTShader::ShaderGenerator::DEFAULT_SCHEME_NAME;
        rebuild |= generated && unit->getTextureTransform() != Ogre::Matrix4::IDENTITY && !movesLayer(pass, layer);
    });
    if (rebuild) rebuildShader(material);
}

} // namespace bbfx
