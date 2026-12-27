#include "Surroundings.h"
#include "../../core/Preload.h"

#include <OgreBitwise.h>
#include <OgreResourceGroupManager.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace bbfx {

static constexpr int kSide = 256, kLevels = 7;

const std::vector<std::string>& Surroundings::made() {
    static const std::vector<std::string> names = {"studio_softbox", "studio_neon", "studio_rim", "studio_dusk"};
    return names;
}

std::vector<std::string> Surroundings::available() {
    auto names = made();
    const auto files = Ogre::ResourceGroupManager::getSingleton().findResourceNames(Ogre::RGN_DEFAULT, "*.hdr");
    if (files) for (const auto& file : *files) names.push_back(file.substr(0, file.size() - 4));      // « venice_sunset » suffit
    std::sort(names.begin() + made().size(), names.end());
    return names;
}

// ── Images .hdr (Radiance RGBE) ─────────────────────────────────────────────

Surroundings::Picture Surroundings::readRadiance(const std::string& text) {
    const auto broken = [] { return std::runtime_error("not a usable .hdr picture"); };
    std::size_t at = text.find("\n\n");
    if (text.rfind("#?", 0) != 0 || at == std::string::npos) throw broken();
    at += 2;
    const std::size_t line = text.find('\n', at);
    Picture image;
    if (line == std::string::npos || std::sscanf(text.substr(at, line - at).c_str(), "-Y %d +X %d", &image.height, &image.width) != 2) throw broken();
    if (image.width < 8 || image.width > 32767 || image.height < 4 || image.height > 16384) throw broken();
    at = line + 1;
    const auto byte = [&]() -> unsigned char { if (at >= text.size()) throw broken(); return static_cast<unsigned char>(text[at++]); };
    image.pixels.resize(static_cast<std::size_t>(image.width) * image.height * 4, Ogre::Bitwise::floatToHalf(1.0f));
    std::vector<unsigned char> row(static_cast<std::size_t>(image.width) * 4);
    for (int y = 0; y < image.height; ++y) {
        unsigned char head[4] = {byte(), byte(), byte(), byte()};
        if (head[0] == 2 && head[1] == 2 && ((head[2] << 8) | head[3]) == image.width) {
            for (int c = 0; c < 4; ++c)
                for (int x = 0; x < image.width;) {
                    int count = byte();
                    const bool run = count > 128;
                    if (run) count -= 128;
                    if (count == 0 || x + count > image.width) throw broken();
                    unsigned char value = run ? byte() : static_cast<unsigned char>(0);
                    for (; count > 0; --count, ++x) row[static_cast<std::size_t>(x) * 4 + c] = run ? value : byte();
                }
        } else {
            std::copy(head, head + 4, row.begin());
            for (std::size_t i = 4; i < row.size(); ++i) row[i] = byte();
        }
        for (int x = 0; x < image.width; ++x) {
            const auto* p = &row[static_cast<std::size_t>(x) * 4];
            const float scale = p[3] ? std::ldexp(1.0f, p[3] - 136) : 0.0f;
            for (int c = 0; c < 3; ++c) image.pixels[(static_cast<std::size_t>(y) * image.width + x) * 4 + c] = Ogre::Bitwise::floatToHalf(std::min(p[c] * scale, 65000.0f));
        }
    }
    return image;
}

// ── Préparation ─────────────────────────────────────────────────────────────

static void drawIntoFace(GLuint cube, int face, int level) {
    gl::drawInto(0, kSide >> level, kSide >> level);
    gl::FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, cube, level);
}

static GLuint makeCube(int levels) {
    GLuint cube = 0;
    glGenTextures(1, &cube);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cube);
    for (int level = 0; level < levels; ++level)
        for (int face = 0; face < 6; ++face)
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, level, GL_RGBA16F, kSide >> level, kSide >> level, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAX_LEVEL, levels - 1);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    for (const GLenum edge : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_TEXTURE_WRAP_R}) glTexParameteri(GL_TEXTURE_CUBE_MAP, edge, GL_CLAMP_TO_EDGE);
    return cube;
}

/// Direction du centre d'un point d'une face, comme la carte graphique la comprend.
static Ogre::Vector3 cubeDirection(int face, float u, float v) {
    switch (face) {
    case 0: return {1, -v, -u};
    case 1: return {-1, -v, u};
    case 2: return {u, 1, v};
    case 3: return {u, -1, -v};
    case 4: return {u, -v, 1};
    default: return {-u, -v, -1};
    }
}

Surroundings::Making::~Making() {
    if (picture) glDeleteTextures(1, &picture);
    if (sharp) glDeleteTextures(1, &sharp);
    if (reader) gl::DeleteBuffers(1, &reader);
}

std::unique_ptr<Surroundings::Making> Surroundings::begin(const std::string& name) const {
    auto making = std::make_unique<Making>();
    if (std::find(made().begin(), made().end(), name) != made().end()) return making;
    const auto stream = Ogre::ResourceGroupManager::getSingleton().openResource(name + ".hdr", Ogre::ResourceGroupManager::AUTODETECT_RESOURCE_GROUP_NAME);
    making->reading = std::async(std::launch::async, [stream] { return readRadiance(stream->getAsString()); });
    return making;
}

/// Petit niveau du cube où se relève la lumière douce : six faces, quatre demi-précisions par point.
constexpr int kSmallLevel = 4, kSmall = kSide >> kSmallLevel, kSmallFace = kSmall * kSmall * 4;

/// Demande les points à la carte ; `softLight` les prend quelques images plus tard, sans l'attendre.
static GLuint askSmall(GLuint cube) {
    GLuint reader = 0;
    gl::GenBuffers(1, &reader);
    gl::BindBuffer(GL_PIXEL_PACK_BUFFER, reader);
    gl::BufferData(GL_PIXEL_PACK_BUFFER, 6 * kSmallFace * sizeof(std::uint16_t), nullptr, GL_STREAM_READ);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cube);
    for (std::size_t face = 0; face < 6; ++face)
        glGetTexImage(GL_TEXTURE_CUBE_MAP_POSITIVE_X + static_cast<GLenum>(face), kSmallLevel, GL_RGBA, GL_HALF_FLOAT,
                      reinterpret_cast<void*>(face * kSmallFace * sizeof(std::uint16_t)));
    gl::BindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    return reader;
}

/// Neuf harmoniques sphériques.
static std::array<Ogre::Vector4, 9> softLight(GLuint reader) {
    std::array<Ogre::Vector4, 9> soft;
    std::array<Ogre::Vector3, 9> sum;
    sum.fill(Ogre::Vector3::ZERO);
    std::vector<std::uint16_t> pixels(6 * kSmallFace);
    gl::BindBuffer(GL_PIXEL_PACK_BUFFER, reader);
    gl::GetBufferSubData(GL_PIXEL_PACK_BUFFER, 0, static_cast<GLsizeiptr>(pixels.size() * sizeof(std::uint16_t)), pixels.data());
    gl::BindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    float total = 0.0f;
    for (int face = 0; face < 6; ++face) {
        for (int y = 0; y < kSmall; ++y)
            for (int x = 0; x < kSmall; ++x) {
                const float u = 2.0f * (x + 0.5f) / kSmall - 1.0f, v = 2.0f * (y + 0.5f) / kSmall - 1.0f;
                const float solid = 1.0f / std::pow(1.0f + u * u + v * v, 1.5f);
                const auto d = cubeDirection(face, u, v).normalisedCopy();
                const auto* p = &pixels[static_cast<std::size_t>(face) * kSmallFace + (static_cast<std::size_t>(y) * kSmall + x) * 4];
                const Ogre::Vector3 colour(Ogre::Bitwise::halfToFloat(p[0]), Ogre::Bitwise::halfToFloat(p[1]), Ogre::Bitwise::halfToFloat(p[2]));
                const float base[9] = {0.282095f, 0.488603f * d.y, 0.488603f * d.z, 0.488603f * d.x, 1.092548f * d.x * d.y, 1.092548f * d.y * d.z,
                                       0.315392f * (3.0f * d.z * d.z - 1.0f), 1.092548f * d.x * d.z, 0.546274f * (d.x * d.x - d.y * d.y)};
                for (int i = 0; i < 9; ++i) sum[i] += colour * (base[i] * solid);
                total += solid;
            }
    }
    // Chaque terme porte déjà sa constante et l'étalement d'une surface mate, divisé par pi.
    static constexpr float kFinal[9] = {0.282095f, 0.488603f * 2.0f / 3.0f, 0.488603f * 2.0f / 3.0f, 0.488603f * 2.0f / 3.0f, 1.092548f / 4.0f,
                                        1.092548f / 4.0f, 0.315392f / 4.0f, 1.092548f / 4.0f, 0.546274f / 4.0f};
    for (int i = 0; i < 9; ++i) {
        const auto v = sum[i] * (4.0f * 3.14159265f / total) * kFinal[i];
        soft[i] = {v.x, v.y, v.z, 0.0f};
    }
    return soft;
}

bool Surroundings::advance(Making& making, const std::string& name) {
    gl::load();
    glEnable(0x884F /*GL_TEXTURE_CUBE_MAP_SEAMLESS*/);
    if (making.reading.valid()) {
        making.photo = making.reading.get();
        glGenTextures(1, &making.picture);
        glBindTexture(GL_TEXTURE_2D, making.picture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, making.photo.width, making.photo.height, 0, GL_RGBA, GL_HALF_FLOAT, nullptr);
        making.sending.emplace(making.photo.pixels.data(), making.photo.width, making.photo.height, GL_RGBA, GL_HALF_FLOAT, 4 * sizeof(std::uint16_t));
        return false;
    }
    if (making.sending) {       // une bande par image
        glBindTexture(GL_TEXTURE_2D, making.picture);
        if (!making.sending->step()) return false;
        making.sending.reset();
        making.photo = {};
        gl::GenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        return false;
    }
    const int step = making.step++;
    if (!making.light) {
        const auto& known = made();
        const auto kind = std::find(known.begin(), known.end(), name);
        making.sharp = makeCube(kLevels);
        making.light = std::make_unique<SurroundingLight>();
        making.light->cube = makeCube(kLevels);
        making.light->lastLevel = kLevels - 1;
        for (int face = 0; face < 6 && mMake.use(); ++face) {
            drawIntoFace(making.sharp, face, 0);
            mMake.read("pictureTex", making.picture).set("face", face).set("kind", kind == known.end() ? 0 : static_cast<int>(kind - known.begin()) + 1);
            gl::drawScreen();
        }
        glBindTexture(GL_TEXTURE_CUBE_MAP, making.sharp);
        gl::GenerateMipmap(GL_TEXTURE_CUBE_MAP);
        making.step = 2;
        return false;
    }
    // Un niveau par image, le plus fin en premier ; puis la lumière douce.
    if (const int level = step - 2; level < kLevels) {
        for (int face = 0; face < 6 && mSoften.use(); ++face) {
            drawIntoFace(making.light->cube, face, level);
            mSoften.read("cubeTex", making.sharp, GL_TEXTURE_CUBE_MAP).set("face", face).set("rough", static_cast<float>(level) / (kLevels - 1)).set("side", static_cast<float>(kSide));
            gl::drawScreen();
        }
        return false;
    }
    if (!making.reader) making.reader = askSmall(making.sharp);
    if (step < 2 + kLevels + 3) return false;
    making.light->soft = softLight(making.reader);
    return true;
}

const SurroundingLight* Surroundings::get(const std::string& name, std::string& shown) {
    if (name.empty()) {
        shown.clear();
        return nullptr;
    }
    if (const auto it = mReady.find(name); it != mReady.end()) {
        shown = name;
        return it->second.get();
    }
    auto& preload = Preload::instance();
    try {
        auto& making = mMaking[name];
        if (!making) making = begin(name);
        const bool read = !making->reading.valid() || making->reading.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
        bool done = false;
        if (preload.isAtOnce()) while (!done) done = advance(*making, name);
        else if (read && making->frame != preload.getFrame()) done = advance(*making, name);     // plusieurs vues la demandent dans l'image
        making->frame = preload.getFrame();
        if (done) {
            mReady[name] = std::move(making->light);
            mMaking.erase(name);
            shown = name;
            return mReady[name].get();
        }
    } catch (const std::exception& problem) {
        std::cerr << "[Image] Surroundings '" << name << "': " << problem.what() << std::endl;
        mReady[name] = nullptr;
        mMaking.erase(name);
        shown = name;
        return nullptr;
    }
    preload.noteWaiting();
    const auto before = mReady.find(shown);
    return before == mReady.end() ? nullptr : before->second.get();
}

void Surroundings::release() {
    mMaking.clear();
    mReady.clear();
    mMake.release();
    mSoften.release();
}

} // namespace bbfx
