#include "FixtureBodies.h"
#include "Drawable.h"
#include "OwnMatter.h"
#include "../../core/Language.h"
#include "../../core/Preload.h"
#include "../../fx/MeshTexCoords.h"

#include <OgreHardwareBufferManager.h>
#include <OgreMeshManager.h>
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>
#include <OgreSubMesh.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <utility>

namespace bbfx {

namespace {

constexpr int kPieces = 3;                              // embase, lyre, tête
/// Dans quelles poses une partie se montre.
enum When { Always, Hung, Across, Sling };
constexpr int kWhens = 4;

When whenOf(const std::string& part) { return part == "clamp" ? Hung : part == "low" ? Across : part == "sling" ? Sling : Always; }

/// Au-delà, la tête d'un panneau ne regarde plus à travers le bas de son étrier.
constexpr float kAcross = 35.0f;

struct Copy {
    float place[4], turn[4];
    bool operator==(const Copy&) const = default;
};
/// Les copies d'une pièce qui se montrent ensemble : un seul tampon pour toutes leurs parties.
struct Copies {
    bool used = false;                                  // une partie du corps s'en sert
    std::vector<Copy> now, sent;
    Ogre::HardwareVertexBufferSharedPtr buffer;
    std::size_t room = 0;
};
/// Une partie d'un maillage : sa matière et son dessin.
struct Part {
    int group = 0;
    std::string matter;
    std::unique_ptr<Drawable> drawn;
    std::unique_ptr<OwnMatter> dress;
    unsigned short slot = 0;
};

bool same(const light::Body& a, const light::Body& b) {
    return a.base == b.base && a.yoke == b.yoke && a.head == b.head && a.yokeDrop == b.yokeDrop && a.headDrop == b.headDrop && a.lensDrop == b.lensDrop && a.scale == b.scale;
}
Copy copyAt(const Ogre::Vector3& place, const Ogre::Quaternion& turn) { return {{place.x, place.y, place.z, 0.0f}, {turn.x, turn.y, turn.z, turn.w}}; }

/// Un mètre de ses maillages et de ses cotes, en unités de la scène.
float metreOf(const light::Body& body) { return light::kMetre * std::max(body.scale, 0.0f); }

Ogre::Quaternion yokeOf(const FixturePose& pose) { return pose.base * Ogre::Quaternion(Ogre::Degree(pose.pan), Ogre::Vector3::UNIT_Y); }
Ogre::Quaternion headOf(const Ogre::Quaternion& yoke, float tilt) { return yoke * Ogre::Quaternion(Ogre::Degree(-tilt), Ogre::Vector3::UNIT_X); }

} // namespace

struct FixtureBodies::Own {
    Ogre::SceneManager& scene;
    Ogre::SceneNode* node;
    light::Body wanted, body;                           // demandé, montré
    bool changed = false, shown = true;
    std::array<Ogre::MeshPtr, kPieces> meshes;
    std::array<Copies, kPieces * kWhens> copies;
    std::vector<Part> parts;
    std::string problem;
    float reach = 0.0f;                                 // ce qu'un appareil atteint autour de son accroche, en unités de la scène
    std::size_t triangles = 0;

    explicit Own(Ogre::SceneManager& s) : scene(s), node(s.getRootSceneNode()->createChildSceneNode()) {}
    ~Own() {
        undress();
        scene.destroySceneNode(node);
    }
    void undress() {
        for (auto& part : parts) part.drawn->detachFromParent();
        parts.clear();
    }

    /// Les maillages demandés, s'ils sont prêts à être montrés. Ceux d'avant restent d'ici là.
    bool load(std::array<Ogre::MeshPtr, kPieces>& out) {
        const std::string* const names[kPieces] = {&wanted.base, &wanted.yoke, &wanted.head};
        auto& all = Ogre::MeshManager::getSingleton();
        problem.clear();
        bool ready = true;
        for (int p = 0; p < kPieces; ++p) {
            if (names[p]->empty()) continue;
            try {
                out[p] = all.load(*names[p], Ogre::RGN_AUTODETECT);
                ensureTexCoords(*out[p]);
                ready &= Preload::instance().ready(*out[p]);
            } catch (const std::exception&) {
                out[p].reset();
                problem = trWith("cannot open the model \"{}\"", *names[p]);
            }
        }
        return ready;
    }
    void dress() {
        std::array<Ogre::MeshPtr, kPieces> wantedMeshes;
        if (!load(wantedMeshes)) return;
        changed = false;
        undress();
        body = wanted;
        meshes = wantedMeshes;
        reach = 0.0f;
        triangles = 0;
        const float drops[kPieces] = {0.0f, body.yokeDrop, body.yokeDrop + body.headDrop};
        for (int p = 0; p < kPieces; ++p) {
            const auto& mesh = meshes[p];
            if (!mesh) continue;
            float reached = 0.0f;
            const auto& names = mesh->getSubMeshNameMap();
            for (unsigned short s = 0; s < mesh->getNumSubMeshes(); ++s) {
                const auto* source = mesh->getSubMesh(s);
                const auto named = std::find_if(names.begin(), names.end(), [s](const auto& one) { return one.second == s; });
                const auto* vertices = source->useSharedVertices ? mesh->sharedVertexData : source->vertexData;
                reached = std::max(reached, farthest(*vertices));
                triangles += (source->indexData && source->indexData->indexCount ? source->indexData->indexCount : vertices->vertexCount) / 3;
                add(p * kWhens + whenOf(named == names.end() ? std::string() : named->first), *source, *vertices);
            }
            reach = std::max(reach, (drops[p] + reached) * metreOf(body));
        }
        for (auto& group : copies) group.used = false;
        for (const auto& part : parts) copies[part.group].used = true;
    }
    /// Distance du point le plus loin de l'origine. Les coins vides qui gardent la place d'un maillage de scène
    /// (stage.py, `reach`) sont sur la diagonale : ils ne comptent pas.
    static float farthest(const Ogre::VertexData& vertices) {
        const auto* place = vertices.vertexDeclaration->findElementBySemantic(Ogre::VES_POSITION);
        const auto buffer = vertices.vertexBufferBinding->getBuffer(place->getSource());
        std::vector<unsigned char> bytes(buffer->getSizeInBytes());
        buffer->readData(0, bytes.size(), bytes.data());
        float most = 0.0f;
        for (std::size_t i = 0; i < vertices.vertexCount; ++i) {
            float at[3];
            std::memcpy(at, bytes.data() + (vertices.vertexStart + i) * buffer->getVertexSize() + place->getOffset(), sizeof at);
            const bool corner = std::abs(std::abs(at[0]) - std::abs(at[1])) < 1e-6f && std::abs(std::abs(at[1]) - std::abs(at[2])) < 1e-6f;
            if (!corner) most = std::max(most, std::hypot(at[0], at[1], at[2]));
        }
        return most;
    }
    void add(int group, const Ogre::SubMesh& source, const Ogre::VertexData& vertices) {
        static int sCount = 0;
        auto& part = parts.emplace_back();
        part.group = group;
        part.matter = source.getMaterialName();
        part.dress = std::make_unique<OwnMatter>("BBFx/BodyMatter");
        part.dress->shape("metre", metreOf(body));
        part.drawn = std::make_unique<Drawable>("Body_" + std::to_string(++sCount));
        part.drawn->setMaterial(part.dress->get());
        auto& own = part.drawn->addPart();
        own.vertices.reset(vertices.clone(false));
        auto* declaration = own.vertices->vertexDeclaration;
        part.slot = own.vertices->vertexBufferBinding->getNextIndex();
        for (unsigned short i = 1; i < 8; ++i) declaration->removeElement(Ogre::VES_TEXTURE_COORDINATES, i);
        for (unsigned short i = 0; i < 2; ++i) declaration->addElement(part.slot, i * 16u, Ogre::VET_FLOAT4, Ogre::VES_TEXTURE_COORDINATES, i + 1);
        own.operation.vertexData = own.vertices.get();
        own.operation.operationType = source.operationType;
        own.operation.useIndexes = source.indexData && source.indexData->indexCount > 0;
        own.operation.indexData = own.operation.useIndexes ? source.indexData : nullptr;
        node->attachObject(part.drawn.get());
    }

    void arrange(const std::vector<FixturePose>& poses) {
        for (auto& group : copies) group.now.clear();
        const float metre = metreOf(body);
        Ogre::AxisAlignedBox box;
        for (const auto& pose : poses) {
            const auto yoke = yokeOf(pose), head = headOf(yoke, pose.tilt);
            const auto down = pose.base * Ogre::Vector3::NEGATIVE_UNIT_Y;
            const Copy each[kPieces] = {copyAt(pose.place, pose.base), copyAt(pose.place + down * (body.yokeDrop * metre), yoke),
                                        copyAt(pose.laid ? pose.place : pose.place + down * ((body.yokeDrop + body.headDrop) * metre), head)};
            const float turned = std::abs(std::remainder(pose.tilt, 360.0f));
            const bool hung = down.y < -0.5f;
            const bool shows[kWhens] = {true, hung, turned > kAcross, hung && turned <= kAcross};
            for (int p = pose.laid ? kPieces - 1 : 0; p < kPieces; ++p)
                for (int w = 0; w < kWhens; ++w)
                    if (shows[w] && copies[p * kWhens + w].used) copies[p * kWhens + w].now.push_back(each[p]);
            box.merge(pose.place);
        }
        if (box.isNull()) box.setExtents(Ogre::Vector3::ZERO, Ogre::Vector3::ZERO);
        const Ogre::Vector3 around(reach);
        box.setExtents(box.getMinimum() - around, box.getMaximum() + around);
        std::array<bool, kPieces * kWhens> fresh{};
        for (std::size_t g = 0; g < copies.size(); ++g) fresh[g] = send(copies[g]);
        for (auto& part : parts) {
            auto& group = copies[part.group];
            auto& operation = part.drawn->getParts().front()->operation;
            auto* binding = operation.vertexData->vertexBufferBinding;
            if (group.buffer && (fresh[part.group] || !binding->isBufferBound(part.slot))) binding->setBinding(part.slot, group.buffer);
            operation.numberOfInstances = static_cast<std::uint32_t>(group.now.size());
            if (part.drawn->getBoundingBox() != box) part.drawn->setBounds(box);
            part.drawn->setVisible(shown && !group.now.empty() && group.buffer);
        }
    }
    /// Donne les places à la carte si elles ont changé. Vrai si le tampon est neuf.
    static bool send(Copies& group) {
        if (group.now.empty() || group.now == group.sent) return false;
        const bool fresh = group.now.size() > group.room;
        if (fresh) {
            group.room = std::max<std::size_t>(group.now.size(), 16);
            group.buffer = Ogre::HardwareBufferManager::getSingleton().createVertexBuffer(sizeof(Copy), group.room, Ogre::HBU_CPU_TO_GPU);
            group.buffer->setIsInstanceData(true);
            group.buffer->setInstanceDataStepRate(1);
        }
        group.buffer->writeData(0, group.now.size() * sizeof(Copy), group.now.data(), true);
        group.sent = group.now;
        return fresh;
    }
    void wear() {
        for (auto& part : parts) part.dress->wear(part.matter, "", 0.0f);
    }
};

FixtureBodies::FixtureBodies(Ogre::SceneManager& scene) : mOwn(std::make_unique<Own>(scene)) {}
FixtureBodies::~FixtureBodies() = default;

void FixtureBodies::take(const light::Body& body) {
    if (same(body, mOwn->wanted)) return;
    mOwn->wanted = body;
    mOwn->changed = true;
}
void FixtureBodies::place(const std::vector<FixturePose>& poses) {
    if (mOwn->changed) mOwn->dress();
    mOwn->wear();
    mOwn->arrange(poses);
}
void FixtureBodies::show(bool shown) {
    if (std::exchange(mOwn->shown, shown) == shown) return;
    for (auto& part : mOwn->parts) part.drawn->setVisible(shown && !mOwn->copies[part.group].now.empty());
}

Ogre::SceneNode* FixtureBodies::getNode() const { return mOwn->node; }
const std::string& FixtureBodies::getProblem() const { return mOwn->problem; }
std::size_t FixtureBodies::getTriangles() const { return mOwn->triangles; }

void FixtureBodies::aim(const light::Body& body, const FixturePose& pose, Ogre::Vector3& lens, Ogre::Vector3& way, Ogre::Vector3& up) {
    const float metre = metreOf(body);
    const auto head = headOf(yokeOf(pose), pose.tilt);
    way = head * Ogre::Vector3::NEGATIVE_UNIT_Y;
    up = head * Ogre::Vector3::NEGATIVE_UNIT_Z;
    lens = pose.place + pose.base * Ogre::Vector3(0.0f, pose.laid ? 0.0f : -(body.yokeDrop + body.headDrop) * metre, 0.0f) + way * (body.lensDrop * metre);
}

} // namespace bbfx
