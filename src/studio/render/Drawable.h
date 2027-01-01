#pragma once

#include <OgreCamera.h>
#include <OgreMaterial.h>
#include <OgreMovableObject.h>
#include <OgreNode.h>
#include <OgreRenderOperation.h>
#include <OgreRenderQueue.h>
#include <OgreRenderable.h>
#include <OgreVertexIndexData.h>

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace bbfx {

/// Un objet de la scène dessiné par ses propres programmes : une matière et une ou plusieurs listes
/// de triangles. Se rattache à un nœud de scène comme un objet d'OGRE.
class Drawable : public Ogre::MovableObject {
public:
    class Part : public Ogre::Renderable {
    public:
        explicit Part(const Drawable& owner) : mOwner(owner) { mUseIdentityProjection = mUseIdentityView = false; }
        const Ogre::MaterialPtr& getMaterial() const override { return mOwner.mMaterial; }
        void getRenderOperation(Ogre::RenderOperation& op) override { op = operation; op.srcRenderable = this; }
        void getWorldTransforms(Ogre::Matrix4* out) const override { *out = mOwner._getParentNodeFullTransform(); }
        Ogre::Real getSquaredViewDepth(const Ogre::Camera* camera) const override {
            return mOwner.getParentNode() ? mOwner.getParentNode()->getSquaredViewDepth(camera) : 0.0f;
        }
        const Drawable& getOwner() const { return mOwner; }
        bool preRender(Ogre::SceneManager* scene, Ogre::RenderSystem*) override {
            if (mOwner.beforeDrawing) mOwner.beforeDrawing(*scene);
            return true;
        }
        const Ogre::LightList& getLights() const override { static const Ogre::LightList kNone; return kNone; }

        Ogre::RenderOperation operation;
        std::unique_ptr<Ogre::VertexData> vertices;
        std::unique_ptr<Ogre::IndexData> indexes;       ///< les siens ; ceux d'un maillage restent au maillage
    private:
        const Drawable& mOwner;
    };

    explicit Drawable(const std::string& name) : Ogre::MovableObject(name) { setQueryFlags(0); }

    /// Ajoute une liste de triangles faite de `count` sommets calculés par le programme (`gl_VertexID`).
    Part& addCounted(std::size_t count, Ogre::RenderOperation::OperationType type = Ogre::RenderOperation::OT_TRIANGLE_LIST) {
        auto& part = addPart();
        part.vertices = std::make_unique<Ogre::VertexData>();
        part.vertices->vertexCount = static_cast<Ogre::uint32>(count);
        part.operation.vertexData = part.vertices.get();
        part.operation.operationType = type;
        part.operation.useIndexes = false;
        return part;
    }
    Part& addPart() { mParts.push_back(std::make_unique<Part>(*this)); return *mParts.back(); }
    void clearParts() { mParts.clear(); }
    std::vector<std::unique_ptr<Part>>& getParts() { return mParts; }

    /// Appelé juste avant chaque dessin, une fois par vue : tout est prêt, sauf ce que cet objet calcule pour cette vue.
    std::function<void(Ogre::SceneManager&)> beforeDrawing;

    void setMaterial(const Ogre::MaterialPtr& material) { mMaterial = material; }
    const Ogre::MaterialPtr& getMaterial() const { return mMaterial; }
    void setBounds(const Ogre::AxisAlignedBox& box) {
        mBox = box;
        mRadius = box.isFinite() ? std::max(box.getMinimum().length(), box.getMaximum().length()) : 1e6f;
        if (getParentNode()) getParentNode()->needUpdate();
    }

    const Ogre::String& getMovableType() const override { static const Ogre::String kType = "BbfxDrawable"; return kType; }
    const Ogre::AxisAlignedBox& getBoundingBox() const override { return mBox; }
    Ogre::Real getBoundingRadius() const override { return mRadius; }
    /// Pendant le dessin des cartes d'ombre : seuls comptent ceux qui font une ombre (`setCastShadows`). OGRE ne le demande
    /// que pour ses propres ombres ; sans cela, une foule sans ombre passerait tout entière dans chaque carte.
    static inline bool sCastersOnly = false;
    static inline int sCast = 0;                        ///< combien y sont entrés, toutes cartes comptées
    void _updateRenderQueue(Ogre::RenderQueue* queue) override {
        if (!mMaterial || (sCastersOnly && !getCastShadows())) return;
        if (sCastersOnly) ++sCast;
        for (const auto& part : mParts)
            if (part->operation.vertexData) queue->addRenderable(part.get(), mRenderQueueID, mRenderQueuePriority);
    }
    void visitRenderables(Ogre::Renderable::Visitor* visitor, bool) override {
        for (const auto& part : mParts) visitor->visit(part.get(), 0, false);
    }

private:
    Ogre::MaterialPtr mMaterial;
    std::vector<std::unique_ptr<Part>> mParts;
    Ogre::AxisAlignedBox mBox = Ogre::AxisAlignedBox::BOX_INFINITE;
    Ogre::Real mRadius = 1e6f;
};

} // namespace bbfx
