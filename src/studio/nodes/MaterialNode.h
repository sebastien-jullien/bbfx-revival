#pragma once
#include "Covering.h"
#include "../../core/NodeSettings.h"
#include <OgreMaterial.h>
#include <memory>
#include <string>
#include <map>

namespace bbfx {

/// Couvre les objets reliés d'une matière.
///
/// Une matière physique (`Matter/…`, voir render/Matter.h) se règle en plus par les entrées du nœud :
/// il en pose alors une copie à lui. Les choisir remplit les entrées avec les valeurs de la matière.
class MaterialNode : public Covering {
public:
    MaterialNode(const std::string& name);
    ~MaterialNode() override;
    void rebuildFromParams() override;
    std::string getTypeName() const override { return "MaterialNode"; }

private:
    void takeSettings() override;
    /// Prend la matière choisie : une copie si elle est physique, elle-même sinon.
    void chooseMaterial(const std::string& name);
    /// Pose dans la copie les valeurs des entrées qui ont changé.
    void updateCopy();

    ParamSpec mSpec;
    Ogre::MaterialPtr mCopy;            // copie réglable d'une matière physique
    std::string mChosen;                // matière choisie, dont mCopy est la copie
    std::map<std::string, float> mSet;  // valeurs posées dans la copie
    std::unique_ptr<ColorSetting> mColor, mGlowColor;
};

} // namespace bbfx
