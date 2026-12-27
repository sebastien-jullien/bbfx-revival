#include "SceneObjectNode.h"
#include "../../core/Preload.h"
#include "../../core/Meter.h"
#include "Placed.h"
#include "../render/Matter.h"
#include "../../fx/Picture.h"
#include "../../fx/MeshTexCoords.h"
#include "EntityRef.h"
#include "../../core/Animator.h"
#include <utility>
#include <OgreEntity.h>
#include <OgreSubEntity.h>
#include <OgreSubMesh.h>
#include <OgreMesh.h>
#include <OgreMaterialManager.h>
#include <OgreMeshManager.h>
#include <OgreTextureManager.h>
#include <cmath>
#include <iostream>

namespace bbfx {

static int sSceneObjCounter = 0;

SceneObjectNode::SceneObjectNode(const std::string& name, Ogre::SceneManager* scene)
    : AnimationNode(name), mScene(scene)
{
    // ParamSpec
    ParamDef meshDef;
    meshDef.name = "mesh_file"; meshDef.label = "Mesh"; meshDef.type = ParamType::MESH;
    meshDef.stringVal = "geosphere4500.mesh";
    mSpec.addParam(meshDef);

    ParamDef matDef;
    matDef.name = "material"; matDef.label = "Material"; matDef.type = ParamType::MATERIAL;
    matDef.tooltip = "Covers the whole object. Empty: the object keeps the materials of its mesh.";
    mSpec.addParam(matDef);

    ParamDef visDef;
    visDef.name = "visible"; visDef.label = "Visible"; visDef.type = ParamType::BOOL;
    visDef.boolVal = true;
    mSpec.addParam(visDef);

    ParamDef parentDef;
    parentDef.name = "parent_node"; parentDef.label = "Parent"; parentDef.type = ParamType::STRING;
    parentDef.stringVal = "";
    mSpec.addParam(parentDef);

    setParamSpec(&mSpec);

    // Animatable ports
    addInput(new AnimationPort("position.x", 0.0f));
    addInput(new AnimationPort("position.y", 0.0f));
    addInput(new AnimationPort("position.z", 0.0f));
    addInput(new AnimationPort("scale.x", 1.0f));
    addInput(new AnimationPort("scale.y", 1.0f));
    addInput(new AnimationPort("scale.z", 1.0f));
    addInput(new AnimationPort("rotation.x", 0.0f));
    addInput(new AnimationPort("rotation.y", 0.0f));
    addInput(new AnimationPort("rotation.z", 0.0f));
    addInput(new AnimationPort("visible", 1.0f));
    addInput(new AnimationPort("mesh_source", 0.0f, true));

    NodeSettings(*this, mSpec)
        .link("material_source", "Link a video, a texture or a mix: it covers the object")
        .count("picture_part", "Picture on part", 0, 0, 32, "0: the whole object. 1, 2...: only that part, the screen of a television for example")
        .choice("picture_place", "Picture on", "model", {"model", "projected", "wrapped"},
                "Model: as the object was unfolded. Projected: thrown on it like a slide. Wrapped: from three sides")
        .number("picture_size", "Picture size", 0.0f, 0.0f, 500.0f, "Projected or wrapped. 0: the size of the object")
        .number("picture_repeat", "Picture repeat", 1.0f, 0.1f, 20.0f)
        .link("projector", "Link an object or a light: the projected picture comes from there")
        .number("screen", "Screen light", 1.2f, 0.0f, 10.0f, "0: the picture is painted on. Above: it shines like a screen");

    // Entity output — used as visual link anchor for FX nodes
    addOutput(new AnimationPort("entity", 0.0f));

    createDefaultObject();
}

SceneObjectNode::~SceneObjectNode() {
    cleanup();
}

Ogre::Entity* SceneObjectNode::createEntity(const std::string& name, const std::string& mesh) {
    ensureTexCoords(*Ogre::MeshManager::getSingleton().load(mesh, Ogre::ResourceGroupManager::AUTODETECT_RESOURCE_GROUP_NAME));
    return mScene->createEntity(name, mesh);
}

bool SceneObjectNode::isMeshReady(const std::string& mesh) {
    auto& preload = Preload::instance();
    if (preload.isAtOnce()) return true;
    try {
        return preload.ready(*Ogre::MeshManager::getSingleton().load(mesh, Ogre::ResourceGroupManager::AUTODETECT_RESOURCE_GROUP_NAME));
    } catch (const Ogre::Exception&) {
        return true;        // introuvable ou illisible : createEntity le dira
    }
}

void SceneObjectNode::createDefaultObject() {
    if (!mScene) return;
    std::string id = std::to_string(++sSceneObjCounter);
    std::string meshName = "geosphere4500.mesh";
    auto* meshParam = mSpec.getParam("mesh_file");
    if (meshParam && !meshParam->stringVal.empty()) meshName = meshParam->stringVal;
    mSceneNode = mScene->getRootSceneNode()->createChildSceneNode(getName() + "_sn_" + id);
    Meter::own(*mSceneNode, *this);
    if (!isMeshReady(meshName)) return;         // `update` le posera
    mCurrentMesh = meshName;

    try {
        auto* entity = createEntity(getName() + "_entity_" + id, meshName);
        mMovable = entity;
        EntityRef::born(entity);
        ++mEntityVersion;
        mSceneNode->attachObject(entity);
        fitDisplayScale();
    } catch (const std::exception& e) {
        std::cerr << "[SceneObjectNode] Failed to create mesh '" << meshName << "': " << e.what() << std::endl;
        mMeshError = "Mesh not found or unreadable: " + meshName;
    }
}

void SceneObjectNode::fitDisplayScale() {
    // Un maillage d'une unité est un point, un maillage de cinquante unités de rayon entoure la caméra.
    constexpr float kSmallest = 10.0f, kLargest = 50.0f, kDisplayed = 40.0f;
    const auto* entity = getEntity();
    if (!entity) return;
    const Ogre::Vector3 half = entity->getMesh()->getBounds().getHalfSize();
    const float size = (half.x + half.y + half.z) / 3.0f;
    const float scale = size > 0.0f && (size < kSmallest || size > kLargest) ? kDisplayed / size : 1.0f;
    // Seules les échelles encore à leur valeur d'office changent avec le maillage.
    for (const char* axis : {"scale.x", "scale.y", "scale.z"})
        if (auto* port = getInputs().at(axis); port->getValue() == mDisplayScale) port->setValue(scale);
    mDisplayScale = scale;
}

std::string SceneObjectNode::wantedMesh() const {
    if (auto* animator = Animator::instance()) {
        const auto sources = animator->getSourceNodes(getInputs().at("mesh_source"));
        for (const auto* source : sources) {
            const auto* spec = source->getParamSpec();
            if (!spec) continue;
            for (const char* mirror : {"mesh_out", "meshName"})
                if (const auto* p = spec->getParam(mirror); p && !p->stringVal.empty()) return p->stringVal;
        }
        if (!sources.empty()) return mCurrentMesh;   // rien de prêt : on garde ce qui est affiché
    }
    const auto* param = mSpec.getParam("mesh_file");
    return param ? param->stringVal : std::string();
}

void SceneObjectNode::update() {
    const auto wanted = wantedMesh();
    bool changed = !wanted.empty() && wanted != mCurrentMesh;
    if (!changed && !wanted.empty() && getEntity()) {
        // Un maillage calculé peut être republié sous le même nom.
        const auto mesh = Ogre::MeshManager::getSingleton().getByName(wanted);
        changed = mesh && mesh->isManuallyLoaded() && mesh->getHandle() != getEntity()->getMesh()->getHandle();
    }
    if (changed && mScene && isMeshReady(wanted)) {
        // Destroy old entity and create new one
        if (mMovable && mSceneNode) {
            mSceneNode->detachObject(mMovable);
            EntityRef::died(getEntity());
            mScene->destroyMovableObject(mMovable);
            mMovable = nullptr;
        }
        mCurrentMesh = wanted;
        std::string id = std::to_string(++sSceneObjCounter);
        mMeshError.clear();
        try {
            auto* entity = createEntity("sceneobj_ent_" + id, mCurrentMesh);
            mMovable = entity;
            mCurrentMaterial.clear();   // un objet neuf porte les matières de son maillage
            EntityRef::born(entity);
            ++mEntityVersion;
            if (mSceneNode) mSceneNode->attachObject(entity);
            fitDisplayScale();
        } catch (const std::exception&) {
            mMovable = nullptr;
            mMeshError = "Mesh not found or unreadable: " + mCurrentMesh;
        }
    }

    dress();
    if (!mSceneNode) return;

    // Periodically refresh which ports are DAG-linked
    if (mDAGPriority && ++mLinkRefreshCounter >= 30) {
        mLinkRefreshCounter = 0;
        onLinkChanged();
    }

    auto& in = getInputs();

    // Effective offsets: when DAG Priority is ON, zero offset on axes with active DAG links.
    Ogre::Vector3 effPos = mOffsetPos;
    Ogre::Vector3 effRot = mOffsetRot;
    Ogre::Vector3 effScl = mOffsetScale;
    if (mDAGPriority) {
        if (mLinkedPosX) effPos.x = 0.0f;
        if (mLinkedPosY) effPos.y = 0.0f;
        if (mLinkedPosZ) effPos.z = 0.0f;
        if (mLinkedRotX) effRot.x = 0.0f;
        if (mLinkedRotY) effRot.y = 0.0f;
        if (mLinkedRotZ) effRot.z = 0.0f;
        if (mLinkedSclX) effScl.x = 1.0f;
        if (mLinkedSclY) effScl.y = 1.0f;
        if (mLinkedSclZ) effScl.z = 1.0f;
    }

    // Position & Scale: always set ABSOLUTE values (DAG + offset).
    // These don't compound because we set, not add.
    // Garde NaN/inf : une valeur de port non-finie (div/0 amont, feedback) corromprait
    // le transform et le culling OGRE — on ignore alors la composante fautive.
    {
        float px = in.at("position.x")->getValue() + effPos.x;
        float py = in.at("position.y")->getValue() + effPos.y;
        float pz = in.at("position.z")->getValue() + effPos.z;
        if (std::isfinite(px) && std::isfinite(py) && std::isfinite(pz))
            mSceneNode->setPosition(px, py, pz);
    }

    {
        float sx = in.at("scale.x")->getValue() * effScl.x;
        float sy = in.at("scale.y")->getValue() * effScl.y;
        float sz = in.at("scale.z")->getValue() * effScl.z;
        if (sx > 0.001f && sy > 0.001f && sz > 0.001f)
            mSceneNode->setScale(sx, sy, sz);
    }

    // Rotation: two modes depending on whether DAG ports drive rotation.
    float dagRx = in.at("rotation.x")->getValue();
    float dagRy = in.at("rotation.y")->getValue();
    float dagRz = in.at("rotation.z")->getValue();
    bool rotFromDAG = mLinkedRotX || mLinkedRotY || mLinkedRotZ ||
        std::abs(dagRx) > 0.001f || std::abs(dagRy) > 0.001f || std::abs(dagRz) > 0.001f;

    if (rotFromDAG && std::isfinite(dagRx) && std::isfinite(dagRy) && std::isfinite(dagRz)) {
        // DAG ports drive rotation — set absolute orientation from DAG + offset
        float rx = dagRx + effRot.x, ry = dagRy + effRot.y, rz = dagRz + effRot.z;
        Ogre::Quaternion qx(Ogre::Degree(rx), Ogre::Vector3::UNIT_X);
        Ogre::Quaternion qy(Ogre::Degree(ry), Ogre::Vector3::UNIT_Y);
        Ogre::Quaternion qz(Ogre::Degree(rz), Ogre::Vector3::UNIT_Z);
        mSceneNode->setOrientation(qy * qx * qz);
        mTurned = true;
    } else if (mTurned) {
        // De retour à zéro : l'objet se redresse, puis un script relié peut de nouveau le tourner.
        mSceneNode->setOrientation(Ogre::Quaternion::IDENTITY);
        mTurned = false;
    } else if (effRot != Ogre::Vector3::ZERO) {
        // No DAG rotation — Lua script may control via entity link (setOrientation each frame).
        // Compose gizmo offset ON TOP of whatever Lua set. Safe: Lua resets base each frame.
        Ogre::Quaternion current = mSceneNode->getOrientation();
        Ogre::Quaternion qx(Ogre::Degree(effRot.x), Ogre::Vector3::UNIT_X);
        Ogre::Quaternion qy(Ogre::Degree(effRot.y), Ogre::Vector3::UNIT_Y);
        Ogre::Quaternion qz(Ogre::Degree(effRot.z), Ogre::Vector3::UNIT_Z);
        mSceneNode->setOrientation(current * qy * qx * qz);
    }

    // L'entrée décide ; la case de l'Inspecteur l'écrit quand on la change. Timeline et faders agissent donc aussi.
    auto* visible = in.at("visible");
    const auto* box = mSpec.getParam("visible");
    if (box && mLinkedVis) mVisibleSetting = !box->boolVal;         // lien retiré : la case reprend la main
    else if (box && std::exchange(mVisibleSetting, box->boolVal) != box->boolVal) visible->setValue(box->boolVal ? 1.0f : 0.0f);
    mSceneNode->setVisible(visible->getValue() >= 0.5f && mEnabled && mUserVisible && !mFxHidden);
}

void SceneObjectNode::dress() {
    auto* entity = getEntity();
    if (!entity) {
        setErrorText(mMeshError);
        return;
    }
    // Une matière introuvable est signalée, l'objet garde la sienne ; elle est posée dès qu'elle existe.
    const auto& wanted = mSpec.getParam("material")->stringVal;
    const bool missing = !wanted.empty() && wanted != mCurrentMaterial
        && !Ogre::MaterialManager::getSingleton().getByName(wanted, Ogre::RGN_AUTODETECT);
    setErrorText(mMeshError.empty() && missing ? "Material not found: " + wanted : mMeshError);
    const std::string chosen = missing || (wanted != mCurrentMaterial && !Preload::instance().ready(wanted)) ? mCurrentMaterial : wanted;
    if (const auto picture = linkedPicture(*this, "material_source"); !picture.empty()) {
        if (!mPainted) {
            mPainted = std::make_unique<OwnMatter>("BBFx/PlainMatter");
            mPaintedVersion = -1;
        }
        mPainted->wear(chosen, picture, std::max(valueOf(*this, "screen"), 0.0f), linkedSeeThrough(*this, "material_source"));
        layPicture();
        const int part = mSpec.getParam("picture_part")->intVal, count = static_cast<int>(entity->getNumSubEntities());
        if (mPaintedVersion != mEntityVersion || mPaintedPart != part || mCurrentMaterial != chosen) {
            wearOwnMaterials(*entity, chosen);
            if (part <= 0 || part > count) entity->setMaterial(mPainted->get());
            else entity->getSubEntity(part - 1)->setMaterial(mPainted->get());
        }
        mPaintedVersion = mEntityVersion;
        mPaintedPart = part;
        return;
    }
    if (chosen != mCurrentMaterial || mPainted) wearOwnMaterials(*entity, chosen);
    mPainted.reset();
}

/// Une matière choisie couvre tout l'objet ; sans choix, chaque partie retrouve celle du maillage.
void SceneObjectNode::wearOwnMaterials(Ogre::Entity& entity, const std::string& chosen) {
    mCurrentMaterial = chosen;
    for (unsigned s = 0; s < entity.getNumSubEntities(); ++s) {
        auto* part = entity.getSubEntity(s);
        if (!chosen.empty()) part->setMaterialName(chosen);
        else if (const auto own = part->getSubMesh()->getMaterial()) part->setMaterial(own);
    }
}

void SceneObjectNode::layPicture() {
    const auto& place = mSpec.getParam("picture_place")->stringVal;
    const auto& bounds = getEntity()->getWorldBoundingBox(true);
    const auto whole = bounds.isFinite() ? bounds.getSize() : Ogre::Vector3(1.0f);
    const float asked = valueOf(*this, "picture_size"), size = asked > 0.0f ? asked : std::max({whole.x, whole.y, whole.z, 0.01f});
    const float repeat = std::max(valueOf(*this, "picture_repeat"), 0.01f);
    auto& material = *mPainted->get();
    matter::set(material, "laid", {place == "projected" ? 1.0f : place == "wrapped" ? 2.0f : 0.0f, size, 0.0f, 0.0f});
    matter::set(material, "tiles", {repeat, repeat, 0.0f, 0.0f});
    if (place != "projected") return;

    // Du monde vers l'image : vue de face, ou depuis le projecteur relié. L'image garde ses proportions.
    const auto texture = Ogre::TextureManager::getSingleton().getByName(linkedPicture(*this, "material_source"), Ogre::RGN_AUTODETECT);
    const float shape = texture && texture->getHeight() ? static_cast<float>(texture->getWidth()) / texture->getHeight() : 1.0f;
    const auto middle = bounds.isFinite() ? bounds.getCenter() : mSceneNode->_getDerivedPosition();
    Ogre::Matrix4 from = Ogre::Matrix4::ZERO;
    const auto lamp = linkedPlace(*this, "projector");
    const auto row = [&from](int line, const Ogre::Vector3& way, float rest) { for (int i = 0; i < 3; ++i) from[line][i] = way[i]; from[line][3] = rest; };
    if (lamp && (*lamp - middle).length() > 0.01f) {
        auto ahead = middle - *lamp;
        const float distance = ahead.normalise(), open = distance / size;
        auto right = ahead.crossProduct(std::abs(ahead.y) > 0.99f ? Ogre::Vector3::UNIT_Z : Ogre::Vector3::UNIT_Y);
        right.normalise();
        const auto up = right.crossProduct(ahead);
        const auto across = right * open + ahead * 0.5f, down = up * -open * shape + ahead * 0.5f;
        row(0, across, -across.dotProduct(*lamp));
        row(1, down, -down.dotProduct(*lamp));
        row(3, ahead, -ahead.dotProduct(*lamp));
    } else {
        row(0, Ogre::Vector3(1.0f / size, 0.0f, 0.0f), 0.5f - middle.x / size);
        row(1, Ogre::Vector3(0.0f, -shape / size, 0.0f), 0.5f + middle.y * shape / size);
        from[3][3] = 1.0f;
    }
    mPainted->pass()->getFragmentProgramParameters()->setNamedConstant("laidFrom", from);
}

void SceneObjectNode::onLinkChanged() {
    auto* animator = Animator::instance();
    if (!animator) return;

    // Check each transform port: does it have an incoming edge from an enabled node?
    auto checkPort = [&](const std::string& portName) -> bool {
        auto& inputs = getInputs();
        auto it = inputs.find(portName);
        if (it == inputs.end()) return false;
        auto sources = animator->getSourceNodes(it->second);
        for (auto* src : sources) {
            if (src && src->isEnabled()) return true;
        }
        return false;
    };

    mLinkedPosX = checkPort("position.x");
    mLinkedPosY = checkPort("position.y");
    mLinkedPosZ = checkPort("position.z");
    mLinkedRotX = checkPort("rotation.x");
    mLinkedRotY = checkPort("rotation.y");
    mLinkedRotZ = checkPort("rotation.z");
    mLinkedSclX = checkPort("scale.x");
    mLinkedSclY = checkPort("scale.y");
    mLinkedSclZ = checkPort("scale.z");
    mLinkedVis  = checkPort("visible");
}

bool SceneObjectNode::isNodeVisible() const {
    if (!mEnabled || !mUserVisible) return false;
    const auto* box = mSpec.getParam("visible");
    if (box && box->boolVal != mVisibleSetting && !mLinkedVis) return box->boolVal;      // case changée à l'instant
    return getInputs().at("visible")->getValue() >= 0.5f;
}

void SceneObjectNode::setEnabled(bool en) {
    bool wasDisabled = !mEnabled;
    AnimationNode::setEnabled(en);
    if (mSceneNode) mSceneNode->setVisible(en && mUserVisible);
    // Re-apply current port values immediately so rotation/position resume
    if (en && wasDisabled && mSceneNode) update();
}

void SceneObjectNode::setUserVisible(bool v) {
    AnimationNode::setUserVisible(v);
    if (mSceneNode) mSceneNode->setVisible(v && mEnabled);
}

void SceneObjectNode::cleanup() {
    if (mScene && mSceneNode) {
        if (mMovable) mSceneNode->detachObject(mMovable);
        mScene->destroySceneNode(mSceneNode);
        EntityRef::died(getEntity());
        if (mMovable) mScene->destroyMovableObject(mMovable);
        mSceneNode = nullptr;
        mMovable = nullptr;
    }
    mPainted.reset();
}

} // namespace bbfx
