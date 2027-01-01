#include "Gl.h"
#include "ContentPlace.h"
#include "PrimitiveNodes.h"
#include "ShaderCache.h"

#include <OgreResourceGroupManager.h>
#include <SDL3/SDL.h>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#else
/// De GL/glx.h, qui amène avec lui les noms de Xlib (None, Bool, Status…).
extern "C" void (*glXGetProcAddressARB(const GLubyte*))(void);
#endif

#include <algorithm>
#include <cstring>
#include <iostream>
#include <regex>
#include <stdexcept>
#include <utility>
#include <vector>

namespace bbfx::gl {

#define BBFX_GL_DEFINE(type, name) PFNGL##type##PROC name = nullptr;
BBFX_GL_CALLS(BBFX_GL_DEFINE)
#undef BBFX_GL_DEFINE
PFNGLGETPROGRAMBINARYPROC GetProgramBinary = nullptr;
PFNGLPROGRAMBINARYPROC ProgramBinary = nullptr;
PFNGLPROGRAMPARAMETERIPROC ProgramParameteri = nullptr;

static GLuint sFramebuffer = 0, sNoVertices = 0;
static int sWide = 0, sHigh = 0, sWideBefore = 0, sHighBefore = 0;     // la passe en cours et la précédente
static int sGrown = 0, sCutAt = 0;

/// Le Studio reçoit son contexte de SDL ; le moteur seul, d'OGRE : SDL n'y connaît alors rien.
static void* addressOf(const char* name) {
    if (auto* found = reinterpret_cast<void*>(SDL_GL_GetProcAddress(name))) return found;
#ifdef _WIN32
    return reinterpret_cast<void*>(wglGetProcAddress(name));
#else
    return reinterpret_cast<void*>(glXGetProcAddressARB(reinterpret_cast<const GLubyte*>(name)));
#endif
}

static PFNGLMAPBUFFERRANGEPROC sMapRange = nullptr;
static PFNGLUNMAPBUFFERPROC sUnmap = nullptr;
static PFNGLGETBUFFERSUBDATAPROC sDriverRead = nullptr;

/// La lecture d'un tampon, sans vider la file de la carte. Celle du pilote AMD attend tout ce qui est en cours : 43 ms en
/// moyenne quand d'autres programmes occupent la carte, même pour un tampon rempli depuis longtemps. Ouvert en lecture, le
/// même tampon se recopie en 0,05 ms et n'attend que ce qui le remplit.
static void APIENTRY readBuffer(GLenum target, GLintptr offset, GLsizeiptr size, void* data) {
    if (const void* seen = size > 0 ? sMapRange(target, offset, size, GL_MAP_READ_BIT) : nullptr) {
        std::memcpy(data, seen, static_cast<std::size_t>(size));
        sUnmap(target);
    } else sDriverRead(target, offset, size, data);
}

void load() {
    if (UseProgram) return;
#define BBFX_GL_FETCH(type, name) \
    name = reinterpret_cast<PFNGL##type##PROC>(addressOf("gl" #name)); \
    if (!(name)) throw std::runtime_error("the graphics driver lacks gl" #name);
    BBFX_GL_CALLS(BBFX_GL_FETCH)
#undef BBFX_GL_FETCH
    sMapRange = reinterpret_cast<PFNGLMAPBUFFERRANGEPROC>(addressOf("glMapBufferRange"));
    sUnmap = reinterpret_cast<PFNGLUNMAPBUFFERPROC>(addressOf("glUnmapBuffer"));
    sDriverRead = GetBufferSubData;
    if (sMapRange && sUnmap) GetBufferSubData = &readBuffer;
    GetProgramBinary = reinterpret_cast<PFNGLGETPROGRAMBINARYPROC>(addressOf("glGetProgramBinary"));
    ProgramBinary = reinterpret_cast<PFNGLPROGRAMBINARYPROC>(addressOf("glProgramBinary"));
    ProgramParameteri = reinterpret_cast<PFNGLPROGRAMPARAMETERIPROC>(addressOf("glProgramParameteri"));
}

static const GLenum kCompilerThreads = 0x91B0;      // GL_MAX_SHADER_COMPILER_THREADS_KHR

static void (APIENTRY* compilerThreadsSetting())(GLuint) {
    using Setting = void (APIENTRY*)(GLuint);
    if (const auto found = reinterpret_cast<Setting>(addressOf("glMaxShaderCompilerThreadsKHR"))) return found;
    return reinterpret_cast<Setting>(addressOf("glMaxShaderCompilerThreadsARB"));
}

void compileInPlace() {
    if (const auto setting = compilerThreadsSetting()) setting(0);
}

int compilerThreads() {
    GLint count = -1;
    if (compilerThreadsSetting()) glGetIntegerv(kCompilerThreads, &count);
    return count;
}

// ── Programmes ──────────────────────────────────────────────────────────────

static std::string sourceOf(const std::string& file, int depth = 0) {
    if (depth > 8) throw std::runtime_error(file + ": too many nested includes");
    const auto [group, name] = contentPlace(file);
    const auto stream = Ogre::ResourceGroupManager::getSingleton().openResource(name, group);
    const std::string text = stream->getAsString();
    static const std::regex include(R"(#include\s*[<"]([^>"]+)[>"])");
    std::string result;
    auto rest = text.cbegin();
    for (std::sregex_iterator it(text.begin(), text.end(), include), end; it != end; ++it) {
        result.append(rest, (*it)[0].first);
        result += sourceOf((*it)[1].str(), depth + 1);
        rest = (*it)[0].second;
    }
    return result.append(rest, text.cend());
}

static GLuint compile(GLenum kind, const std::string& file, const std::string& text) {
    const char* source = text.c_str();
    const GLuint shader = CreateShader(kind);
    ShaderSource(shader, 1, &source, nullptr);
    CompileShader(shader);
    GLint done = 0;
    GetShaderiv(shader, GL_COMPILE_STATUS, &done);
    if (done) return shader;
    char reason[2048] = {};
    GetShaderInfoLog(shader, sizeof(reason) - 1, nullptr, reason);
    DeleteShader(shader);
    throw std::runtime_error(file + ":\n" + reason);
}

Program::~Program() { release(); }

void Program::release() {
    if (mId && DeleteProgram) DeleteProgram(mId);
    mId = 0;
    mBroken = false;
    mPlaces.clear();
}

bool Program::use() {
    load();
    mUnit = 0;
    if (!mId && !mBroken) {
        try {
            const std::string vertexText = sourceOf(mVertex), fragmentText = sourceOf(mFragment);
            const auto kept = Ogre::FastHash(fragmentText.data(), fragmentText.size(), Ogre::FastHash(vertexText.data(), vertexText.size()));
            mId = CreateProgram();
            if (!ShaderCache::take(kept, mId)) {
                const GLuint vertex = compile(GL_VERTEX_SHADER, mVertex, vertexText), fragment = compile(GL_FRAGMENT_SHADER, mFragment, fragmentText);
                for (const GLuint shader : {vertex, fragment}) { AttachShader(mId, shader); DeleteShader(shader); }
                ShaderCache::prepare(mId);
                LinkProgram(mId);
                GLint done = 0;
                GetProgramiv(mId, GL_LINK_STATUS, &done);
                if (!done) {
                    char reason[2048] = {};
                    GetProgramInfoLog(mId, sizeof(reason) - 1, nullptr, reason);
                    throw std::runtime_error(mFragment + ":\n" + reason);
                }
                ShaderCache::keep(kept, mId);
            }
            // Réglages et textures communs à tout le décor, toujours aux mêmes places (StageLight).
            UseProgram(mId);
            if (const GLuint block = GetUniformBlockIndex(mId, "BbfxScene"); block != GL_INVALID_INDEX) UniformBlockBinding(mId, block, 2);
            for (const auto& [name, unit] : {std::pair{"aroundTex", 10}, std::pair{"shadowTex", 11}, std::pair{"mirrorTex", 12},
                                             std::pair{"fieldTex", 14}, std::pair{"fieldPictures", 15}})
                if (const GLint place = GetUniformLocation(mId, name); place >= 0) Uniform1i(place, unit);
        } catch (const std::exception& problem) {
            std::cerr << "[Image] " << problem.what() << std::endl;
            release();
            mBroken = true;
        }
    }
    if (mBroken) return false;
    UseProgram(mId);
    return true;
}

GLint Program::at(const char* name) {
    const auto known = mPlaces.find(name);
    if (known != mPlaces.end()) return known->second;
    return mPlaces[name] = GetUniformLocation(mId, name);
}

Program& Program::set(const char* name, float value) { Uniform1f(at(name), value); return *this; }
Program& Program::set(const char* name, int value) { Uniform1i(at(name), value); return *this; }
Program& Program::set(const char* name, float x, float y) { Uniform2f(at(name), x, y); return *this; }
Program& Program::set(const char* name, const Ogre::Vector3& v) { Uniform3f(at(name), v.x, v.y, v.z); return *this; }
Program& Program::set(const char* name, const Ogre::Vector4& v) { Uniform4f(at(name), v.x, v.y, v.z, v.w); return *this; }
Program& Program::set(const char* name, const Ogre::Matrix4& value) {
    UniformMatrix4fv(at(name), 1, GL_TRUE, value[0]);       // OGRE range ses matrices par lignes
    return *this;
}

Program& Program::read(const char* name, GLuint texture, GLenum kind) {
    ActiveTexture(GL_TEXTURE0 + mUnit);
    BindSampler(mUnit, 0);
    glBindTexture(kind, texture);
    return set(name, mUnit++);
}

// ── Textures et cibles ──────────────────────────────────────────────────────

bool Texture::ensure(int width, int height, GLint format, int levels, GLint filter, GLint wrap) {
    if (mId && width == mWidth && height == mHeight && format == mFormat && levels == mLevels) return false;
    load();
    if (!mId) glGenTextures(1, &mId);
    mWidth = width; mHeight = height; mFormat = format; mLevels = levels;
    glBindTexture(GL_TEXTURE_2D, mId);
    const bool depth = format == GL_DEPTH_COMPONENT16;
    for (int level = 0; level < levels; ++level)
        glTexImage2D(GL_TEXTURE_2D, level, format, this->width(level), this->height(level), 0, depth ? GL_DEPTH_COMPONENT : GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, levels - 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, levels > 1 ? GL_LINEAR_MIPMAP_LINEAR : filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
    glBindTexture(GL_TEXTURE_2D, 0);
    if (depth) return true;
    const float black[4] = {};
    for (int level = 0; level < levels; ++level) { drawInto(*this, level); ClearBufferfv(GL_COLOR, 0, black); }
    return true;
}

void Texture::release() {
    if (mId) glDeleteTextures(1, &mId);
    mId = 0;
    mWidth = mHeight = 0;
}

bool Sending::step() {
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    const int rows = std::min(std::max(1, static_cast<int>((std::size_t{2} << 20) / std::max<std::size_t>(mRow, 1))), mHeight - mSent);
    if (rows > 0) glTexSubImage2D(GL_TEXTURE_2D, 0, 0, mSent, mWidth, rows, mFormat, mType, mPoints + mSent * mRow);
    mSent += rows;
    return isDone();
}

void drawInto(GLuint texture, int width, int height, int level) {
    load();
    if (!sFramebuffer) GenFramebuffers(1, &sFramebuffer);
    BindFramebuffer(GL_FRAMEBUFFER, sFramebuffer);
    FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, level);
    glViewport(0, 0, width, height);
    sWide = width;
    sHigh = height;
}

void drawNothing() {
    if (!sNoVertices) GenVertexArrays(1, &sNoVertices);
    BindVertexArray(sNoVertices);
}

static void drawOnce() {
    const bool cut = sCutAt > 0 && sGrown == sCutAt;
    if (cut) {
        sCutAt = 0;
        glEnable(GL_SCISSOR_TEST);
        glScissor(0, 0, sWideBefore, sHighBefore);
    }
    glDrawArrays(GL_TRIANGLES, 0, 3);
    if (cut) glDisable(GL_SCISSOR_TEST);
}

void drawScreen() {
    drawNothing();
    const bool grows = sWide > sWideBefore || sHigh > sHighBefore;
    if (grows) ++sGrown;
    drawOnce();
    // Compter les points écrits pour ne refaire que les passes coupées attendrait la carte dix fois par image.
    const auto* time = RootTimeNode::instance();
    if (grows && time && time->getFixedStep() > 0.0f && !glIsEnabled(GL_BLEND)) drawOnce();
    sWideBefore = sWide;
    sHighBefore = sHigh;
}

void drawnBefore(int width, int height) {
    sWideBefore = width;
    sHighBefore = height;
}

int cutGrowingPass(int rank) {
    sCutAt = rank;
    return std::exchange(sGrown, 0);
}

GLuint idOf(const Ogre::TexturePtr& texture) {
    GLuint id = 0;
    if (texture) texture->getCustomAttribute("GLID", &id);
    return id;
}

void releaseShared() {
    if (sFramebuffer) DeleteFramebuffers(1, &sFramebuffer);
    if (sNoVertices) DeleteVertexArrays(1, &sNoVertices);
    sFramebuffer = sNoVertices = 0;
}

} // namespace bbfx::gl
