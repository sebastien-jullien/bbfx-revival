#include "MeshSurfaces.h"
#include "MeshTexCoords.h"

#include <OgreMesh.h>
#include <OgreSubMesh.h>

#include <cmath>
#include <cstring>

namespace bbfx {

std::vector<MeshSurface> surfacesOf(const Ogre::Mesh& mesh) {
    std::vector<MeshSurface> surfaces;
    for (std::size_t s = 0; s < mesh.getNumSubMeshes(); ++s) {
        const auto* part = mesh.getSubMesh(s);
        const auto* vertices = part->useSharedVertices ? mesh.sharedVertexData : part->vertexData;
        if (part->operationType != Ogre::RenderOperation::OT_TRIANGLE_LIST || !vertices) continue;
        const auto read = [&](Ogre::VertexElementSemantic what, int parts) {
            std::vector<float> out;
            const auto* element = vertices->vertexDeclaration->findElementBySemantic(what);
            if (!element || Ogre::VertexElement::getBaseType(element->getType()) != Ogre::VET_FLOAT1) return out;
            const auto buffer = vertices->vertexBufferBinding->getBuffer(element->getSource());
            const auto raw = readBuffer(buffer);
            out.resize(vertices->vertexCount * parts);
            for (std::size_t v = 0; v < vertices->vertexCount; ++v)
                std::memcpy(&out[v * parts], raw.data() + (v + vertices->vertexStart) * buffer->getVertexSize() + element->getOffset(), sizeof(float) * parts);
            return out;
        };
        MeshSurface surface{read(Ogre::VES_POSITION, 3), read(Ogre::VES_NORMAL, 3), read(Ogre::VES_TEXTURE_COORDINATES, 2), {}, vertices->vertexCount, s};
        if (surface.places.empty()) continue;
        auto& indexes = surface.indexes;
        if (const auto* list = part->indexData; list && list->indexCount) {
            const auto raw = readBuffer(list->indexBuffer);
            const bool wide = list->indexBuffer->getType() == Ogre::HardwareIndexBuffer::IT_32BIT;
            for (std::size_t i = list->indexStart; i < list->indexStart + list->indexCount; ++i) {
                std::uint32_t index = 0;
                std::memcpy(&index, raw.data() + i * (wide ? 4 : 2), wide ? 4 : 2);
                indexes.push_back(index);
            }
        } else {
            for (std::uint32_t i = 0; i < vertices->vertexCount; ++i) indexes.push_back(i);
        }
        surfaces.push_back(std::move(surface));
    }
    return surfaces;
}

std::vector<PictureSpan> pictureSpans(const Ogre::Mesh& mesh) {
    std::vector<PictureSpan> spans(mesh.getNumSubMeshes());
    // Une partie peut tenir en plusieurs surfaces : ses mesures se prennent sur l'ensemble.
    struct Seen { Ogre::Vector3 facing{0.0f}; Ogre::Vector2 low{1e30f}, high{-1e30f}; std::vector<Ogre::Vector3> places; };
    std::vector<Seen> seen(spans.size());
    for (const auto& surface : surfacesOf(mesh)) {
        auto& whole = seen[surface.part];
        for (std::size_t i = 0; i + 2 < surface.indexes.size(); i += 3) {
            const auto place = [&](int k) { return Ogre::Vector3(&surface.places[surface.indexes[i + k] * 3]); };
            whole.facing += (place(1) - place(0)).crossProduct(place(2) - place(0));
            for (int k = 0; k < 3; ++k) {
                whole.places.push_back(place(k));
                if (surface.coords.empty()) continue;
                const Ogre::Vector2 uv(&surface.coords[surface.indexes[i + k] * 2]);
                whole.low.makeFloor(uv);
                whole.high.makeCeil(uv);
            }
        }
        if (surface.coords.empty()) continue;
        Ogre::Vector3 across(0.0f), down(0.0f);
        float all = 0.0f;
        for (std::size_t i = 0; i + 2 < surface.indexes.size(); i += 3) {
            const auto place = [&](int k) { return Ogre::Vector3(&surface.places[surface.indexes[i + k] * 3]); };
            const auto uv = [&](int k) { return Ogre::Vector2(&surface.coords[surface.indexes[i + k] * 2]); };
            const auto a = place(1) - place(0), b = place(2) - place(0);
            const auto s = uv(1) - uv(0), t = uv(2) - uv(0);
            const float area = a.crossProduct(b).length(), turn = s.x * t.y - t.x * s.y;
            if (area < 1e-12f || std::abs(turn) < 1e-12f) continue;
            const auto u = (a * t.y - b * s.y) / turn, v = (b * s.x - a * t.x) / turn;
            across += u * u * area;
            down += v * v * area;
            all += area;
        }
        if (all <= 0.0f) continue;
        const auto root = [&](const Ogre::Vector3& sum) { return Ogre::Vector3(std::sqrt(sum.x / all), std::sqrt(sum.y / all), std::sqrt(sum.z / all)); };
        spans[surface.part].across = root(across);
        spans[surface.part].down = root(down);
    }
    for (std::size_t part = 0; part < spans.size(); ++part) {
        auto& span = spans[part];
        const auto& whole = seen[part];
        const auto close = [](float a, float b) { return std::abs(a - b) < 0.03f; };
        span.covers = close(whole.low.x, 0.0f) && close(whole.low.y, 0.0f) && close(whole.high.x, 1.0f) && close(whole.high.y, 1.0f);
        // Bien en face : le haut de l'image va vers le haut, ou vers le fond pour une partie couchée.
        const auto facing = whole.facing.squaredLength() > 1e-20f ? whole.facing.normalisedCopy() : Ogre::Vector3::UNIT_Z;
        const auto top = std::abs(facing.y) > 0.9f ? Ogre::Vector3(0.0f, 0.0f, facing.y > 0.0f ? -1.0f : 1.0f) : Ogre::Vector3::UNIT_Y;
        const auto right = top.crossProduct(facing).normalisedCopy(), up = facing.crossProduct(right);
        Ogre::Vector2 low(1e30f), high(-1e30f);
        float ahead = 0.0f;
        for (const auto& p : whole.places) {
            ahead += facing.dotProduct(p) / static_cast<float>(whole.places.size());
            const Ogre::Vector2 at(right.dotProduct(p), up.dotProduct(p));
            low.makeFloor(at);
            high.makeCeil(at);
        }
        if (whole.places.empty() || high.x - low.x < 1e-6f || high.y - low.y < 1e-6f) continue;
        const float across = 1.0f / (high.x - low.x), down = 1.0f / (high.y - low.y);
        span.wide = right / across;
        span.high = up / down;
        span.flat = Ogre::Matrix4(right.x * across, right.y * across, right.z * across, -low.x * across,
                                  -up.x * down, -up.y * down, -up.z * down, high.y * down,
                                  facing.x * down, facing.y * down, facing.z * down, -ahead * down, 0.0f, 0.0f, 0.0f, 1.0f);
    }
    return spans;
}

} // namespace bbfx
