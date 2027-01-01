#pragma once

#include "../../core/NodeSettings.h"
#include "../../core/Pace.h"
#include "../../fx/MeshSurfaces.h"
#include "../render/Drawable.h"
#include "../render/OwnMatter.h"
#include "../render/Shapes.h"

#include <OgreHardwareVertexBuffer.h>
#include <OgreMesh.h>

#include <future>
#include <memory>
#include <string>
#include <vector>

namespace Ogre { class SceneManager; class SceneNode; }

namespace bbfx {

/// Jusqu'à 20 000 copies d'un modèle, dessinées en une fois. Leur répartition est calculée ici
/// quand elle change ; leur mouvement l'est par la carte graphique, à chaque image (swarm.glsl).
class SwarmNode : public AnimationNode {
public:
    SwarmNode(const std::string& name, Ogre::SceneManager* scene);
    ~SwarmNode() override;
    void update() override;
    void restartAt(double) override { mWaves.restart(); mNoise.restart(); mSpin.restart(); mSpunAt = mRest = 0.0; }
    void cleanup() override;
    void setEnabled(bool en) override;
    void setUserVisible(bool v) override;
    std::string getTypeName() const override { return "SwarmNode"; }

    static constexpr int kMostCopies = 20000;
    static const std::vector<std::string>& layouts();

private:
    /// Ce qui décide d'une répartition : la même demande rend la même.
    std::string wanted(const std::string& layout, int count) const;
    ShapeRecipe arrange(const std::string& layout, int count, int columns) const;
    void takeMesh(const std::string& name);
    void place(int count);
    void dress(int count);
    void show(bool shown);

    Ogre::SceneManager* mScene;
    Ogre::SceneNode* mNode = nullptr;
    std::unique_ptr<Drawable> mBody, mFront;    // la matière ; la profondeur seule, dessinée d'abord
    std::unique_ptr<OwnMatter> mMatter, mDepth;
    bool mSolid = true;                         // la matière cache tout ce qui est derrière
    Ogre::MeshPtr mMesh;
    struct Copy { float placeA[4], turnA[4], placeB[4], turnB[4], cell[4]; };
    struct Placed { std::vector<Copy> copies; int columns = 1, rows = 1; float farthest = 0.5f; std::string error; };
    static Placed placed(const ShapeRecipe& first, const ShapeRecipe& second, const ShapeRecipe& grid, int count, int columns);
    std::string mMeshName, mPlaced, mPlacing;   // répartition montrée, répartition en route
    std::future<Placed> mComing;
    Ogre::HardwareVertexBufferSharedPtr mCopies;
    int mPlacedCount = 0, mDrawn = 0;
    Ogre::Vector3 mCentre = Ogre::Vector3::ZERO;
    float mUnit = 1.0f, mHalfHeight = 0.5f;     // du maillage : 1 / taille, puis demi-hauteur ramenée à 1
    std::size_t mTriangles = 0;
    int mColumns = 1, mRows = 1;
    float mFarthest = 0.5f;                     // du centre à la copie la plus lointaine, pour une taille de 1
    std::string mMeshError, mPlaceError;
    std::vector<MeshSurface> mSurfaces;         // du modèle, lues quand le sens de l'image les demande
    std::string mTurnOf;                        // modèle et rotation dont le sens de l'image est connu
    int mPictureTurn = 0;
    ParamSpec mSpec;
    Pace mWaves, mNoise, mSpin;
    double mSpunAt = 0.0, mRest = 0.0;          // battement d'avant ; ce qu'il a fallu tourner pour se poser droit
    std::unique_ptr<ColorSetting> mColor, mSecond;
};

} // namespace bbfx
