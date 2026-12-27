#pragma once

#include "../../core/NodeSettings.h"
#include "../render/Drawable.h"
#include "../render/OwnMatter.h"
#include "../render/Shapes.h"

#include <OgreHardwareVertexBuffer.h>
#include <OgreMesh.h>

#include <memory>
#include <string>

namespace Ogre { class SceneManager; class SceneNode; }

namespace bbfx {

/// Jusqu'à 20 000 copies d'un modèle, dessinées en une fois. Leur répartition est calculée ici
/// quand elle change ; leur mouvement l'est par la carte graphique, à chaque image (swarm.glsl).
class SwarmNode : public AnimationNode {
public:
    SwarmNode(const std::string& name, Ogre::SceneManager* scene);
    ~SwarmNode() override;
    void update() override;
    void cleanup() override;
    void setEnabled(bool en) override;
    void setUserVisible(bool v) override;
    std::string getTypeName() const override { return "SwarmNode"; }

    static constexpr int kMostCopies = 20000;
    static const std::vector<std::string>& layouts();

private:
    /// Ce qui décide d'une répartition : la même demande rend la même.
    std::string wanted(const std::string& layout, int count) const;
    ShapePoints arrange(const std::string& layout, int count, int columns) const;
    void takeMesh(const std::string& name);
    void place(int count);
    void show(bool shown);

    Ogre::SceneManager* mScene;
    Ogre::SceneNode* mNode = nullptr;
    std::unique_ptr<Drawable> mBody;
    std::unique_ptr<OwnMatter> mMatter;
    Ogre::MeshPtr mMesh;
    std::string mMeshName, mPlaced;
    Ogre::HardwareVertexBufferSharedPtr mCopies;
    Ogre::Vector3 mCentre = Ogre::Vector3::ZERO;
    float mUnit = 1.0f, mHalfHeight = 0.5f;     // du maillage : 1 / taille, puis demi-hauteur ramenée à 1
    std::size_t mTriangles = 0;
    int mColumns = 1, mRows = 1;
    ParamSpec mSpec;
    std::unique_ptr<ColorSetting> mColor, mSecond;
};

} // namespace bbfx
