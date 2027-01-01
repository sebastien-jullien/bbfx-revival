#pragma once

#include "../../core/NodeSettings.h"

#include <OgreQuaternion.h>
#include <OgreVector.h>

#include <array>
#include <memory>
#include <string>

namespace Ogre { class SceneManager; class SceneNode; }

namespace bbfx {

class Drawable;
class OwnMatter;

/// Structure de scène en treillis : pont droit, arche, cercle, mât, grille, cadre. Longueurs en mètres.
///
/// Le maillage est calculé ici, et refait seulement quand une cote change. Origine : le milieu, sauf le mât et l'arche,
/// posés au sol. `position.*` donne la place du nœud aux autres (voir `placeOf`).
class TrussNode : public AnimationNode {
public:
    TrussNode(const std::string& name, Ogre::SceneManager* scene);
    ~TrussNode() override;
    void update() override;
    void cleanup() override;
    void setEnabled(bool en) override;
    void setUserVisible(bool v) override;
    std::string getTypeName() const override { return "TrussNode"; }

private:
    /// Ce qui décide du maillage : la même demande garde le même.
    struct Asked {
        std::string shape, section;
        std::array<float, 8> sizes{};
        int inner = 0;
        bool plates = false;
        bool operator==(const Asked&) const = default;
    };
    Asked asked() const;
    void build(const Asked& what);
    void hideUseless(const std::string& shape);
    void show(bool shown);

    Ogre::SceneManager* mScene;
    ParamSpec mSpec;
    Ogre::SceneNode* mNode = nullptr;
    std::unique_ptr<Drawable> mDrawn;
    std::unique_ptr<OwnMatter> mMatter;
    Asked mBuilt;
};

} // namespace bbfx
