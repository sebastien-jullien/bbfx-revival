#include "ShaderCache.h"
#include "Gl.h"
#include "UserPaths.h"
#include "Version.h"

#include <OgreDataStream.h>
#include <OgreGpuProgramManager.h>

#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace bbfx::ShaderCache {

namespace fs = std::filesystem;

static constexpr std::uintmax_t kLargest = 256u << 20;      // au-delà, on repart de zéro
static std::string sKey;
static std::size_t sRecalled = 0;

static std::string sVersion;        // « 3.3 », « 4.6 »

/// Une réserve par version d'OpenGL : le Studio et le moteur seul n'ont pas la même.
static fs::path fileOf(const char* ending) { return UserPaths::settingsDir() / ("shaders-" + sVersion + ending); }

/// Tout ce dont dépend un programme assemblé, sur une ligne.
static std::string keyOf() {
    std::size_t sum = 0;
    const auto add = [&sum](std::size_t part) { sum ^= part + 0x9e3779b97f4a7c15ull + (sum << 6) + (sum >> 2); };
    std::error_code ignored;
    for (const char* folder : {"resources/shaders", "resources/materials"})
        for (fs::recursive_directory_iterator it(UserPaths::programDir() / folder, ignored), end; it != end; it.increment(ignored)) {
            if (!it->is_regular_file(ignored)) continue;
            add(std::hash<std::string>{}(it->path().filename().string()));
            add(static_cast<std::size_t>(it->file_size(ignored)));
            add(static_cast<std::size_t>(it->last_write_time(ignored).time_since_epoch().count()));
        }
    const auto text = [](GLenum name) { const auto* t = reinterpret_cast<const char*>(glGetString(name)); return std::string(t ? t : "?"); };
    return std::string(BBFX_VERSION_STRING) + " | " + text(GL_RENDERER) + " | " + text(GL_VERSION) + " | " + std::to_string(sum);
}

void open() {
    auto& programs = Ogre::GpuProgramManager::getSingleton();
    if (!Ogre::GpuProgramManager::canGetCompiledShaderBuffer()) return;
    programs.setSaveMicrocodesToCache(true);
    const auto* told = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    sVersion = std::string(told ? told : "0.0").substr(0, 3);
    sKey = keyOf();
    std::error_code ignored;
    for (const char* shared : {"shaders.cache", "shaders.ready"}) fs::remove(UserPaths::settingsDir() / shared, ignored);      // la réserve commune d'avant
    if (const auto size = fs::file_size(fileOf(".cache"), ignored); ignored || size > kLargest) return;
    std::ifstream file(fileOf(".cache"), std::ios::binary);
    std::string bytes((std::istreambuf_iterator<char>(file)), {});
    // L'identité ferme le fichier : OGRE écrit toujours depuis le début.
    const auto end = bytes.rfind('\n');
    if (end == std::string::npos || bytes.substr(end + 1) != sKey) return;
    try {
        programs.loadMicrocodeCache(std::make_shared<Ogre::MemoryDataStream>(bytes.data(), end));
        // Le nombre de programmes suit deux en-têtes : celui du fichier (15 octets) et celui du bloc (14).
        std::uint32_t count = 0;
        if (end > 33) std::memcpy(&count, bytes.data() + 29, sizeof(count));
        sRecalled = count;
    } catch (const std::exception& e) {
        std::cerr << "[Image] The kept shaders are ignored: " << e.what() << std::endl;
    }
}

void save() {
    if (sKey.empty()) return;
    const auto file = fileOf(".cache");
    const auto draft = fs::path(file).concat(".tmp");
    std::error_code ignored;
    try {
        {
            std::fstream out(draft, std::ios::binary | std::ios::out | std::ios::in | std::ios::trunc);
            if (!out) return;
            // OGRE écrit depuis le début du fichier, et seulement s'il a du nouveau, puis ferme le fichier.
            Ogre::GpuProgramManager::getSingleton().saveMicrocodeCache(std::make_shared<Ogre::FileStreamDataStream>("shaders", &out, false));
        }
        if (fs::file_size(draft) == 0) {
            fs::remove(draft);
            return;
        }
        std::ofstream end(draft, std::ios::binary | std::ios::app);
        end << '\n' << sKey;
        end.close();
        if (!end) throw std::runtime_error("cannot write " + draft.string());
        fs::rename(draft, file);
    } catch (const std::exception& e) {
        std::cerr << "[Image] Shaders not kept: " << e.what() << std::endl;
        fs::remove(draft, ignored);
    }
}

bool take(std::uint32_t id, unsigned program) {
    auto& programs = Ogre::GpuProgramManager::getSingleton();
    if (!gl::ProgramBinary || !programs.isMicrocodeAvailableInCache(id)) return false;
    const auto& kept = programs.getMicrocodeFromCache(id);
    GLenum format = 0;
    std::memcpy(&format, kept->getPtr(), sizeof(format));
    gl::ProgramBinary(program, format, kept->getPtr() + sizeof(format), static_cast<GLsizei>(kept->size() - sizeof(format)));
    GLint done = 0;
    gl::GetProgramiv(program, GL_LINK_STATUS, &done);
    return done != 0;
}

void prepare(unsigned program) {
    if (gl::ProgramParameteri) gl::ProgramParameteri(program, GL_PROGRAM_BINARY_RETRIEVABLE_HINT, GL_TRUE);
}

void keep(std::uint32_t id, unsigned program) {
    auto& programs = Ogre::GpuProgramManager::getSingleton();
    if (!gl::GetProgramBinary || !programs.getSaveMicrocodesToCache()) return;
    GLint size = 0;
    gl::GetProgramiv(program, GL_PROGRAM_BINARY_LENGTH, &size);
    if (size <= 0) return;
    auto kept = Ogre::GpuProgramManager::createMicrocode(size + sizeof(GLenum));
    GLenum format = 0;
    gl::GetProgramBinary(program, size, nullptr, &format, kept->getPtr() + sizeof(GLenum));
    std::memcpy(kept->getPtr(), &format, sizeof(format));
    programs.addMicrocodeToCache(id, kept);
}

bool isPrepared() {
    if (sKey.empty()) return true;
    std::ifstream mark(fileOf(".ready"));
    std::string key;
    return sRecalled > 0 && std::getline(mark, key) && key == sKey;
}

void setPrepared() {
    if (!sKey.empty()) std::ofstream(fileOf(".ready")) << sKey << '\n';
}

bool isSupported() { return !sKey.empty(); }
std::size_t recalled() { return sRecalled; }

} // namespace bbfx::ShaderCache
