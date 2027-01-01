#include "Shapes.h"
#include "../../core/Language.h"
#include "Fonts.h"
#include "../../fx/MeshSurfaces.h"
#include "../../fx/MeshTexCoords.h"

#include <OgreImage.h>
#include <OgreMaterialManager.h>
#include <OgreMesh.h>
#include <OgreMeshManager.h>
#include <OgrePass.h>
#include <OgreResourceGroupManager.h>
#include <OgreSubMesh.h>
#include <OgreTechnique.h>
#include <OgreTextureUnitState.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace bbfx {

/// Suite de points bien répartis dans un cube (suite de Roberts).
static Ogre::Vector3 even(int i) {
    const auto part = [i](double a) { const double v = 0.5 + a * (i + 1); return static_cast<float>(v - std::floor(v)); };
    return {part(0.8191725133961645), part(0.6710436067037893), part(0.5497004779019703)};
}

/// Centre et ramène à une taille de 1 ; la place vue de face vient des points eux-mêmes.
static void settle(ShapePoints& points) {
    if (points.empty()) throw std::runtime_error(tr("this shape is empty"));
    Ogre::Vector3 low = points[0].at, high = low;
    for (const auto& p : points) { low.makeFloor(p.at); high.makeCeil(p.at); }
    const auto size = high - low, centre = (low + high) * 0.5f;
    const float scale = 1.0f / std::max({size.x, size.y, size.z, 1e-6f});
    for (auto& p : points) {
        p.cell = {size.x > 1e-6f ? (p.at.x - low.x) / size.x : 0.5f, size.y > 1e-6f ? (high.y - p.at.y) / size.y : 0.5f};
        p.at = (p.at - centre) * scale;
    }
}

/// Une image ouverte, pas encore lue.
struct Picture {
    Ogre::DataStreamPtr stream;
    std::string kind;

    explicit operator bool() const { return static_cast<bool>(stream); }
    std::unique_ptr<Ogre::Image> read() const {
        auto image = std::make_unique<Ogre::Image>();
        image->load(stream, kind);
        if (Ogre::PixelUtil::isCompressed(image->getFormat())) throw std::runtime_error(tr("this compressed picture cannot be read as a shape: save it as PNG"));
        return image;
    }
};

static Picture openPicture(const std::string& name) {
    auto& groups = Ogre::ResourceGroupManager::getSingleton();
    if (name.empty() || !groups.resourceExistsInAnyGroup(name)) return {};
    const auto dot = name.rfind('.');
    return {groups.openResource(name, groups.findGroupContainingResource(name)), dot == std::string::npos ? std::string{} : name.substr(dot + 1)};
}

/// Image de couleur d'une matière : la première texture de sa première passe.
static Picture pictureOf(const Ogre::SubMesh& part) {
    const auto& material = part.getMaterial();
    if (!material || !material->getNumTechniques() || !material->getTechnique(0)->getNumPasses()) return {};
    const auto& units = material->getTechnique(0)->getPass(0)->getTextureUnitStates();
    return units.empty() ? Picture{} : openPicture(units[0]->getTextureName());
}

/// Une partie d'un maillage, avec son image.
struct Surface : MeshSurface { Picture picture; };

static ShapePoints pointsOfMesh(const std::string& name, const std::vector<Surface>& surfaces, int count);

int pictureTurn(const std::vector<MeshSurface>& surfaces, const Ogre::Quaternion& turn) {
    // Comment l'image avance sur la face tournée vers le haut : vers la droite, vers l'avant.
    float all = 0.0f, facing = 0.0f, acrossX = 0.0f, acrossZ = 0.0f, downX = 0.0f, downZ = 0.0f;
    for (const auto& surface : surfaces) {
        if (surface.coords.empty()) continue;
        for (std::size_t i = 0; i + 2 < surface.indexes.size(); i += 3) {
            Ogre::Vector3 at[3];
            Ogre::Vector2 uv[3];
            for (int k = 0; k < 3; ++k) {
                const std::size_t v = surface.indexes[i + k];
                at[k] = turn * Ogre::Vector3(&surface.places[v * 3]);
                uv[k] = {surface.coords[v * 2], surface.coords[v * 2 + 1]};
            }
            const auto a = at[1] - at[0], b = at[2] - at[0], cross = a.crossProduct(b);
            const float area = cross.length(), flat = a.x * b.z - b.x * a.z;
            all += area;
            // Vue d'en haut, la face avant tourne dans un sens, le dessous dans l'autre.
            if (area < 1e-12f || cross.y < 0.7f * area || std::abs(flat) < 1e-12f) continue;
            facing += area;
            const auto du = Ogre::Vector2(uv[1].x - uv[0].x, uv[2].x - uv[0].x), dv = Ogre::Vector2(uv[1].y - uv[0].y, uv[2].y - uv[0].y);
            acrossX += area * (du.x * b.z - du.y * a.z) / flat;
            acrossZ += area * (du.y * a.x - du.x * b.x) / flat;
            downX += area * (dv.x * b.z - dv.y * a.z) / flat;
            downZ += area * (dv.y * a.x - dv.x * b.x) / flat;
        }
    }
    if (facing < 0.1f * all) return 0;              // un modèle qui ne montre pas ce côté garde son image
    const bool lying = std::abs(acrossZ) + std::abs(downX) > 1.5f * (std::abs(acrossX) + std::abs(downZ));
    const float x = lying ? downX : acrossX, z = lying ? acrossZ : downZ;
    return (x < 0.0f ? 1 : 0) + (z < 0.0f ? 2 : 0) + (lying ? 4 : 0);
}

ShapeRecipe shapeOfMesh(const std::string& name, int count) {
    Ogre::MeshPtr mesh;
    try {
        mesh = Ogre::MeshManager::getSingleton().load(name, Ogre::ResourceGroupManager::AUTODETECT_RESOURCE_GROUP_NAME);
    } catch (const std::exception&) {
        throw std::runtime_error(trWith("cannot open the model \"{}\"", name));
    }
    ensureTexCoords(*mesh);
    std::vector<Surface> surfaces;
    for (auto& surface : surfacesOf(*mesh)) {
        auto picture = pictureOf(*mesh->getSubMesh(surface.part));
        surfaces.push_back({std::move(surface), std::move(picture)});
    }
    return [name, surfaces = std::move(surfaces), count] { return pointsOfMesh(name, surfaces, count); };
}

static ShapePoints pointsOfMesh(const std::string& name, const std::vector<Surface>& surfaces, int count) {
    struct Face { Ogre::Vector3 at[3], normal[3]; Ogre::Vector2 uv[3]; int part; };
    std::vector<Face> faces;
    std::vector<double> upTo;                   // aire cumulée
    std::vector<std::unique_ptr<Ogre::Image>> pictures;
    double area = 0.0;
    for (std::size_t s = 0; s < surfaces.size(); ++s) {
        const auto& [places, normals, coords, indexes, vertexCount, part] = static_cast<const MeshSurface&>(surfaces[s]);
        const auto& picture = surfaces[s].picture;
        pictures.emplace_back();
        try { if (picture) pictures.back() = picture.read(); } catch (const std::exception&) {}      // illisible : la forme reste blanche
        for (std::size_t i = 0; i + 2 < indexes.size(); i += 3) {
            Face face;
            face.part = static_cast<int>(s);        // rang de la surface, donc de son image
            for (int k = 0; k < 3; ++k) {
                const auto v = indexes[i + k];
                if (v >= vertexCount) throw std::runtime_error(trWith("the model \"{}\" is damaged", name));
                face.at[k] = Ogre::Vector3(&places[v * 3]);
                face.uv[k] = coords.empty() ? Ogre::Vector2::ZERO : Ogre::Vector2(&coords[v * 2]);
            }
            const auto across = (face.at[1] - face.at[0]).crossProduct(face.at[2] - face.at[0]);
            const double size = across.length() * 0.5;
            if (!(size > 0.0)) continue;
            for (int k = 0; k < 3; ++k) face.normal[k] = normals.empty() ? across : Ogre::Vector3(&normals[indexes[i + k] * 3]);
            faces.push_back(face);
            upTo.push_back(area += size);
        }
    }
    if (faces.empty()) throw std::runtime_error(trWith("the model \"{}\" has no surface", name));

    // Chaque face a sa propre suite de points : une seule suite pour toutes laisserait des trous dans les faces fines.
    std::vector<int> placed(faces.size(), 0);
    ShapePoints points(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        const auto face = std::min<std::size_t>(std::lower_bound(upTo.begin(), upTo.end(), even(i).x * area) - upTo.begin(), faces.size() - 1);
        const auto pick = even(static_cast<int>(face % 9973) * 7 + placed[face]++);
        const auto& f = faces[face];
        const float root = std::sqrt(pick.y), a = 1.0f - root, b = root * (1.0f - pick.z), c = root * pick.z;
        auto& p = points[i];
        p.at = f.at[0] * a + f.at[1] * b + f.at[2] * c;
        p.up = (f.normal[0] * a + f.normal[1] * b + f.normal[2] * c).normalisedCopy();
        if (const auto& picture = pictures[f.part]) {
            const auto uv = f.uv[0] * a + f.uv[1] * b + f.uv[2] * c;
            const auto pixel = [](float v, std::uint32_t size) { return std::min(static_cast<std::uint32_t>((v - std::floor(v)) * size), size - 1); };
            p.color = picture->getColourAt(pixel(uv.x, picture->getWidth()), pixel(uv.y, picture->getHeight()), 0);
        }
    }
    settle(points);
    return points;
}

static ShapePoints pointsOfText(const std::vector<Font::Letter>& letters, int count);

ShapeRecipe shapeOfText(const std::string& font, const std::string& text, int count) {
    auto file = Font::get(font);
    auto letters = file->place(text, 0.08f);
    return [file = std::move(file), letters = std::move(letters), count] { return pointsOfText(letters, count); };     // la police garde ses lettres
}

static ShapePoints pointsOfText(const std::vector<Font::Letter>& letters, int count) {
    // Les lettres pleines, peintes dans un masque : une suite régulière sur tout le mot remplit chaque lettre sans trou.
    struct Face { Ogre::Vector2 at[3]; };
    std::vector<Face> faces;
    Ogre::Vector2 low(1e9f, 1e9f), high(-1e9f, -1e9f);
    for (const auto& letter : letters) {
        std::vector<Ogre::Vector2> all;
        for (const auto& contour : letter.glyph->contours) all.insert(all.end(), contour.begin(), contour.end());
        const auto triangles = fillShape(letter.glyph->contours);
        for (std::size_t i = 0; i + 2 < triangles.size(); i += 3) {
            Face face;
            for (int k = 0; k < 3; ++k) {
                face.at[k] = all[triangles[i + k]] + letter.at;
                low.makeFloor(face.at[k]);
                high.makeCeil(face.at[k]);
            }
            faces.push_back(face);
        }
    }
    const auto whole = high - low;
    if (faces.empty() || !(whole.x > 0.0f) || !(whole.y > 0.0f)) throw std::runtime_error(tr("there is no text to draw"));
    const float cell = std::max(whole.x / 4096.0f, whole.y / 1024.0f);
    const int wide = static_cast<int>(whole.x / cell) + 1, tall = static_cast<int>(whole.y / cell) + 1;
    std::vector<char> inside(static_cast<std::size_t>(wide) * tall, 0);
    std::size_t full = 0;
    for (const auto& face : faces) {
        const Ogre::Vector2 a = (face.at[0] - low) / cell, b = (face.at[1] - low) / cell, c = (face.at[2] - low) / cell;
        const float turn = (b - a).crossProduct(c - a);
        if (turn == 0.0f) continue;
        const int x0 = std::max(static_cast<int>(std::min({a.x, b.x, c.x})), 0), x1 = std::min(static_cast<int>(std::max({a.x, b.x, c.x})), wide - 1);
        const int y0 = std::max(static_cast<int>(std::min({a.y, b.y, c.y})), 0), y1 = std::min(static_cast<int>(std::max({a.y, b.y, c.y})), tall - 1);
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                const Ogre::Vector2 p(x + 0.5f, y + 0.5f);
                const float u = (b - a).crossProduct(p - a) / turn, v = (c - b).crossProduct(p - b) / turn, w = (a - c).crossProduct(p - c) / turn;
                auto& here = inside[static_cast<std::size_t>(y) * wide + x];
                if (!here && u >= 0.0f && v >= 0.0f && w >= 0.0f) { here = 1; ++full; }
            }
    }
    if (!full) throw std::runtime_error(tr("there is no text to draw"));
    ShapePoints points(static_cast<std::size_t>(count));
    for (int i = 0, tried = 0; i < count; ++tried) {
        const auto pick = even(tried);
        const float x = pick.x * wide, y = pick.y * tall;
        if (!inside[static_cast<std::size_t>(std::min(static_cast<int>(y), tall - 1)) * wide + std::min(static_cast<int>(x), wide - 1)]) continue;
        points[i].at = {low.x + x * cell, low.y + y * cell, 0.0f};
        points[i++].up = Ogre::Vector3::UNIT_Z;
    }
    settle(points);
    return points;
}

static ShapePoints pointsOfPicture(const std::string& name, const Ogre::Image& image, int count);

ShapeRecipe shapeOfPicture(const std::string& name, int count) {
    auto picture = openPicture(name);
    if (!picture) throw std::runtime_error(trWith("no picture is called \"{}\"", name));
    return [name, picture = std::move(picture), count] { return pointsOfPicture(name, *picture.read(), count); };
}

static ShapePoints pointsOfPicture(const std::string& name, const Ogre::Image& image, int count) {
    const auto width = image.getWidth(), height = image.getHeight();
    const std::uint32_t step = std::max(1u, std::max(width, height) / 512u);
    // Un point tombe d'autant plus souvent sur un endroit qu'il est clair et opaque.
    std::vector<std::pair<std::uint32_t, std::uint32_t>> places;
    std::vector<double> upTo;
    double light = 0.0;
    for (std::uint32_t y = 0; y < height; y += step)
        for (std::uint32_t x = 0; x < width; x += step) {
            const auto c = image.getColourAt(x, y, 0);
            const float level = c.a * (0.299f * c.r + 0.587f * c.g + 0.114f * c.b);
            if (level < 0.06f) continue;
            places.emplace_back(x, y);
            upTo.push_back(light += level);
        }
    if (places.empty()) throw std::runtime_error(trWith("the picture \"{}\" is black", name));
    ShapePoints points(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        const auto pick = even(i);
        const auto [x, y] = places[std::min<std::size_t>(std::lower_bound(upTo.begin(), upTo.end(), pick.x * light) - upTo.begin(), places.size() - 1)];
        points[i].at = {x + pick.y * step, height - (y + pick.z * step), 0.0f};
        points[i].up = Ogre::Vector3::UNIT_Z;
        points[i].color = image.getColourAt(x, y, 0);
        points[i].color.a = 1.0f;
    }
    settle(points);
    return points;
}

} // namespace bbfx
