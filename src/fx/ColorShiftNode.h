#pragma once

#include "../core/AnimationNode.h"
#include "../core/ParamSpec.h"
#include <OgreColourValue.h>
#include <OgreMaterial.h>
#include <OgreVector.h>
#include <string>
#include <vector>

namespace bbfx {

class SceneObjectNode;

/// Teinte les objets reliés à son entrée `entity`. Une matière que porte aussi un objet non relié est copiée pour eux ;
/// celle que donne un autre nœud (matière, mélange, shader, images par face) reste partagée, car ce nœud continue de la faire vivre.
class ColorShiftNode : public AnimationNode {
public:
    explicit ColorShiftNode(const std::string& nodeName = "ColorShiftNode");
    ~ColorShiftNode() override;
    void update() override;
    void cleanup() override;
    void setEnabled(bool en) override;
    std::string getTypeName() const override { return "ColorShiftNode"; }

private:
    /// Une matière teintée, et les couleurs qu'elle portait.
    struct Tinted {
        Ogre::MaterialPtr material;
        Ogre::ColourValue emissive, diffuse, ambient;
        Ogre::Vector4 color{1.0f}, glow{0.0f};          // couleurs d'une matière physique
    };
    /// Une matière et sa copie, portée par les seuls objets reliés.
    struct Copy { Ogre::MaterialPtr from, own; };

    void separate(const std::vector<SceneObjectNode*>& objects);
    /// Rend leur matière aux objets qui en portent une copie, sauf à ceux-ci.
    void undress(const std::vector<SceneObjectNode*>& except) const;
    void giveBack();
    void tint(const Ogre::MaterialPtr& material, const Ogre::ColourValue& now);
    /// La même matière, teintée aussi par un autre nœud de cette sorte.
    const Tinted* tintedByAnother(const Ogre::MaterialPtr& material) const;
    static void restore(const Tinted& one);
    static Ogre::ColourValue hsvToRgb(float h, float s, float v);

    ParamSpec mSpec;
    std::vector<Tinted> mTinted;        // une fois par matière
    std::vector<Copy> mCopies;
    Ogre::ColourValue mShown;           // dernière couleur posée
    int mRevision = 0;                  // retouches des matières déjà vues : les copies se refont
};

} // namespace bbfx
