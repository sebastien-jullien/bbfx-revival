#include "DeformNode.h"
#include "Perlin.h"
#include "../audio/Sound.h"
#include "../core/NodeSettings.h"
#include "../core/PrimitiveNodes.h"

#include <algorithm>
#include <cmath>
#include <execution>

namespace bbfx {

using Ogre::Vector3;

namespace {

const std::vector<std::string> kKinds = {"twist", "sway", "melt", "slices", "shatter", "breathe", "ripple"};
enum Kind { Twist, Sway, Melt, Slices, Shatter, Breathe, Ripple };

float chance(int a, int b = 0, int c = 0) {
    std::uint32_t h = static_cast<std::uint32_t>(a) * 73856093u ^ static_cast<std::uint32_t>(b) * 19349663u ^ static_cast<std::uint32_t>(c) * 83492791u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return static_cast<float>((h ^ (h >> 16)) & 0xffffff) / 16777216.0f;
}

float smooth(float t) { t = std::clamp(t, 0.0f, 1.0f); return t * t * (3.0f - 2.0f * t); }

/// `q` : place dans l'objet, de -1 à 1 sur son plus grand côté. `n` : sa direction de surface.
Vector3 deform(const Vector3& q, const Vector3& n, const DeformNode::Shape& s, float tall) {
    const float high = std::clamp((q.y / tall + 1.0f) * 0.5f, 0.0f, 1.0f);       // du pied à la tête
    const float note = s.bands[static_cast<std::size_t>(high * 63.0f)] ;
    const float amount = s.amount;
    switch (s.kind) {
    case Twist: {
        const float turn = (amount * (q.y / tall) + note * 0.5f + s.jolt * 0.35f * (q.y / tall)) * 3.1416f + std::sin(s.time * 6.2832f) * amount * 0.25f;
        const float c = std::cos(turn), k = std::sin(turn);
        return {q.x * c - q.z * k, q.y, q.x * k + q.z * c};
    }
    case Sway: {
        const float lean = high * high, wide = 1.0f + s.detail * 0.12f;
        return {q.x + lean * std::sin(s.time * 6.2832f + high * wide) * (amount * 0.6f + s.jolt * 0.25f),
                q.y - lean * lean * amount * 0.08f, q.z + lean * std::cos(s.time * 4.4f + high * wide) * amount * 0.3f + note * 0.2f};
    }
    case Melt: {
        // Le haut coule le long du corps, plus vite par endroits, et s'étale au pied.
        const float vein = 0.5f + 0.5f * softNoise(q.x * s.detail * 0.5f + 7.0f, q.y * 0.7f + s.time * 0.4f, q.z * s.detail * 0.5f, s.creased);
        const float gone = std::clamp(amount + s.jolt * 0.08f, 0.0f, 1.0f) * (0.45f + 0.75f * vein);
        const float left = 1.0f - std::min(gone, 0.97f);
        const float height = high * left, puddle = 1.0f + gone * 1.1f * std::pow(1.0f - height, 6.0f);
        return {q.x * puddle, (height * 2.0f - 1.0f) * tall, q.z * puddle};
    }
    case Slices: {
        const int slice = static_cast<int>(high * std::max(2.0f, s.detail * 3.0f)), step = static_cast<int>(std::floor(s.time));
        const float move = smooth((s.time - std::floor(s.time)) * 5.0f);
        const float place = chance(slice, step - 1) + (chance(slice, step) - chance(slice, step - 1)) * move - 0.5f;
        const float side = chance(slice, step - 1, 5) + (chance(slice, step, 5) - chance(slice, step - 1, 5)) * move - 0.5f;
        return {q.x + place * (amount * 1.6f + note * 1.2f + s.jolt * 0.6f), q.y, q.z + side * (amount * 0.8f + note * 0.6f)};
    }
    case Shatter: {
        const float size = 2.0f / std::max(1.0f, s.detail);
        const int x = static_cast<int>(std::floor(q.x / size)), y = static_cast<int>(std::floor(q.y / size)), z = static_cast<int>(std::floor(q.z / size));
        const Vector3 heart((x + 0.5f) * size, (y + 0.5f) * size, (z + 0.5f) * size);
        const Vector3 away(chance(x, y, z) - 0.5f, chance(y, z, x) - 0.35f, chance(z, x, y) - 0.5f);
        const float force = amount * (0.6f + chance(x * 3, y, z)) + s.jolt * 0.3f + note * 0.3f;
        const Ogre::Quaternion turn(Ogre::Radian(force * 3.0f * (chance(z, y, x) - 0.5f) + force * 0.4f * std::sin(s.time * 3.0f + chance(x, z, y) * 6.0f)), (away + Vector3(0.01f, 0.02f, 0.01f)).normalisedCopy());
        return heart + turn * (q - heart) + (heart * 0.9f + away * 1.1f) * force;
    }
    case Breathe: {
        const float bump = 0.5f + 0.5f * softNoise(q.x * s.detail * 0.5f + s.time * 0.5f, q.y * s.detail * 0.5f, q.z * s.detail * 0.5f - s.time * 0.3f, s.creased);
        return q + n * ((0.5f + 0.5f * std::sin(s.time * 6.2832f)) * 0.35f + bump * 0.65f) * amount * 0.4f + n * (note * 0.35f * bump + s.jolt * 0.12f);
    }
    default: {
        const float ring = std::sqrt(q.x * q.x + q.z * q.z) + std::fabs(q.y) * 0.6f;
        const std::size_t band = static_cast<std::size_t>(std::clamp(ring * 0.6f, 0.0f, 1.0f) * 63.0f);
        return q + n * std::sin((ring * s.detail - s.time) * 6.2832f) * (amount * 0.12f + s.bands[band] * 0.12f + s.jolt * 0.06f);
    }
    }
}

class DeformShader : public SoftwareVertexShader {
public:
    using SoftwareVertexShader::SoftwareVertexShader;
    DeformNode::Shape shape;

    void renderOneFrame(Real) override {
        if (!clonedMesh) return;
        if (mParts.empty()) learn();
        for (auto& part : mParts) bend(part);
    }

protected:
    void posed() override {
        if (mParts.empty()) learn();
        std::size_t next = 0;
        std::vector<const VertexData*> seen;
        for (std::size_t s = 0; s < clonedMesh->getNumSubMeshes(); ++s) {       // même ordre que `learn`
            const auto* sub = clonedMesh->getSubMesh(s);
            const auto* data = sub->useSharedVertices ? clonedMesh->sharedVertexData : sub->vertexData;
            if (!data || std::find(seen.begin(), seen.end(), data) != seen.end()) continue;
            seen.push_back(data);
            auto& rest = mParts[next++].places;
            const auto& places = mSubMeshCpuData[s].positions;
            for (std::size_t i = 0; i < rest.size() && (data->vertexStart + i) * 3 + 2 < places.size(); ++i)
                rest[i] = (Vector3(places.data() + (data->vertexStart + i) * 3) - mCentre) / mUnit;
        }
    }

private:
    struct Part {
        VertexData* data;
        std::vector<Vector3> places, normals;       // au repos, en parts de l'objet
        std::vector<Vector3> newPlaces, newNormals;
        std::vector<std::uint32_t> order;
    };
    std::vector<Part> mParts;
    Vector3 mCentre;
    float mUnit = 1.0f, mTall = 1.0f;

    static std::vector<Vector3> read(VertexData& data, VertexElementSemantic what) {
        const auto* element = data.vertexDeclaration->findElementBySemantic(what);
        std::vector<Vector3> out;
        if (!element) return out;
        auto buffer = data.vertexBufferBinding->getBuffer(element->getSource());
        out.resize(data.vertexCount);
        const auto* raw = static_cast<const std::uint8_t*>(buffer->lock(HardwareBuffer::HBL_READ_ONLY));
        for (std::size_t i = 0; i < out.size(); ++i)
            out[i] = Vector3(reinterpret_cast<const float*>(raw + (data.vertexStart + i) * buffer->getVertexSize() + element->getOffset()));
        buffer->unlock();
        return out;
    }
    static void write(VertexData& data, VertexElementSemantic what, const std::vector<Vector3>& values) {
        const auto* element = data.vertexDeclaration->findElementBySemantic(what);
        if (!element) return;
        auto buffer = data.vertexBufferBinding->getBuffer(element->getSource());
        // Le tampon porte aussi les coordonnées de texture : elles restent.
        auto* raw = static_cast<std::uint8_t*>(buffer->lock(HardwareBuffer::HBL_NORMAL));
        for (std::size_t i = 0; i < values.size(); ++i) {
            auto* out = reinterpret_cast<float*>(raw + (data.vertexStart + i) * buffer->getVertexSize() + element->getOffset());
            out[0] = values[i].x; out[1] = values[i].y; out[2] = values[i].z;
        }
        buffer->unlock();
    }

    void learn() {
        const auto box = originalMesh->getBounds();
        mCentre = box.getCenter();
        const Vector3 half = box.getHalfSize();
        mUnit = std::max({half.x, half.y, half.z, 1e-4f});
        mTall = std::max(half.y / mUnit, 1e-3f);
        std::vector<VertexData*> seen;
        for (auto* sub : clonedMesh->getSubMeshes()) {
            auto* data = sub->useSharedVertices ? clonedMesh->sharedVertexData : sub->vertexData;
            if (!data || std::find(seen.begin(), seen.end(), data) != seen.end()) continue;
            seen.push_back(data);
            Part part{data, read(*data, VES_POSITION), read(*data, VES_NORMAL), {}, {}, {}};
            for (auto& place : part.places) place = (place - mCentre) / mUnit;
            if (part.normals.empty()) for (const auto& place : part.places) part.normals.push_back(place.normalisedCopy());
            part.newPlaces.resize(part.places.size());
            part.newNormals.resize(part.places.size());
            part.order.resize(part.places.size());
            for (std::uint32_t i = 0; i < part.order.size(); ++i) part.order[i] = i;
            mParts.push_back(std::move(part));
        }
        // Les pièces s'écartent : la boîte doit les contenir, sinon elles disparaissent au bord de l'image.
        AxisAlignedBox wide(mCentre - Vector3(mUnit * 3.0f), mCentre + Vector3(mUnit * 3.0f));
        clonedMesh->_setBounds(wide, false);
        clonedMesh->_setBoundingSphereRadius(mUnit * 5.2f);
    }

    void bend(Part& part) {
        std::for_each(std::execution::par, part.order.begin(), part.order.end(), [&](std::uint32_t i) {
            const Vector3 q = part.places[i], n = part.normals[i];
            // La surface déformée se lit sur deux voisins de la même surface : aucune couture aux bords des images.
            const Vector3 u = n.perpendicular().normalisedCopy() * 0.004f, v = n.crossProduct(u);
            const Vector3 here = deform(q, n, shape, mTall);
            const Vector3 facing = (deform(q + u, n, shape, mTall) - here).crossProduct(deform(q + v, n, shape, mTall) - here);
            part.newPlaces[i] = here * mUnit + mCentre;
            part.newNormals[i] = facing.squaredLength() > 1e-16f ? facing.normalisedCopy() : n;
        });
        write(*part.data, VES_POSITION, part.newPlaces);
        write(*part.data, VES_NORMAL, part.newNormals);
    }
};

} // namespace

DeformNode::DeformNode(const std::string& name) : MeshFxNode(name, "sphere.mesh", "deform_" + name) {
    NodeSettings(*this, mSpec)
        .choice("kind", "Shape", "twist", kKinds)
        .number("amount", "Amount", 0.5f, 0.0f, 2.0f)
        .number("detail", "Detail", 4.0f, 1.0f, 24.0f, "Number of slices, of pieces, of waves")
        .number("speed", "Speed", 0.25f, -4.0f, 4.0f, "Of its own movement: turns per beat")
        .number("sound", "Sound", 0.5f, 0.0f, 3.0f, "Every height of the object follows its own note. No link needed")
        .number("hits", "Hits", 0.5f, 0.0f, 3.0f, "Jumps on every kick")
        .choice("noise", "Noise", "smooth", {"smooth", "creased"}, "smooth: even bumps.\ncreased: with folds, as in the projects made before BBFx 3.9.");
    declareTarget();
}

std::unique_ptr<SoftwareVertexShader> DeformNode::makeShader(const std::string& mesh, const std::string& clone) {
    auto shader = std::make_unique<DeformShader>(mesh, clone);
    shader->setDagDrivenTime(true);
    return shader;
}

void DeformNode::update() {
    follow();
    const double beat = RootTimeNode::instance() ? RootTimeNode::instance()->getExactBeat() : 0.0;
    // Un retour en arrière reprend la même allure ; en lecture la vitesse peut changer sans à-coup.
    const double moved = beat - std::exchange(mBeat, beat), speed = valueOf(*this, "speed");
    mTime = moved < 0.0 || moved > 4.0 ? beat * speed : mTime + moved * speed;
    const auto& sound = Sound::instance();
    Shape shape;
    shape.kind = static_cast<int>(std::find(kKinds.begin(), kKinds.end(), mSpec.getParam("kind")->stringVal) - kKinds.begin());
    shape.amount = valueOf(*this, "amount");
    shape.detail = valueOf(*this, "detail");
    shape.creased = mSpec.getParam("noise")->stringVal == "creased";
    shape.time = static_cast<float>(mTime);
    shape.jolt = Sound::pulse(sound.kick(), 0.25f) * valueOf(*this, "hits");
    const float loud = valueOf(*this, "sound");
    for (std::size_t i = 0; i < shape.bands.size(); ++i) {      // adouci : une couture par note se verrait
        const auto& bands = sound.getBands();
        const std::size_t last = bands.size() - 1;
        shape.bands[i] = (bands[i > 1 ? i - 2 : 0] + 2.0f * bands[i > 0 ? i - 1 : 0] + 3.0f * bands[i] + 2.0f * bands[std::min(i + 1, last)] + bands[std::min(i + 2, last)]) / 9.0f * loud;
    }
    for (auto& [target, clone] : mClones) {
        if (!clone.shown) continue;
        auto& shader = static_cast<DeformShader&>(*clone.shader);
        shader.shape = shape;
        shader.renderOneFrame(0.0f);
    }
}

} // namespace bbfx
