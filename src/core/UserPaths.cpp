#include "UserPaths.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <system_error>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <crtdbg.h>
#include <shlobj.h>
#else
#include <SDL3/SDL_filesystem.h>
#include <fcntl.h>
#include <pwd.h>
#include <unistd.h>
#endif

namespace fs = std::filesystem;

namespace bbfx {

namespace {

fs::path& launchDir() {
    static fs::path dir = fs::current_path();
    return dir;
}

/// Un dossier relatif se compte depuis celui du lancement, pas depuis celui du programme.
const fs::path& overrideDir() {
    static const fs::path dir = [] {
#ifdef _WIN32
        const wchar_t* value = _wgetenv(L"BBFX_USER_DIR");
#else
        const char* value = std::getenv("BBFX_USER_DIR");
#endif
        return value && *value ? launchDir() / value : fs::path();
    }();
    return dir;
}

#ifdef _WIN32
fs::path knownFolder(REFKNOWNFOLDERID id) {
    wchar_t* raw = nullptr;
    fs::path result;
    if (SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &raw)) && raw) result = raw;
    CoTaskMemFree(raw);
    return result.empty() ? fs::current_path() : result;
}
#else
fs::path homeDir() {
    if (const char* home = std::getenv("HOME")) return home;
    if (const passwd* pw = getpwuid(getuid())) return pw->pw_dir;
    return fs::current_path();
}
#endif

fs::path ensure(fs::path dir) {
    std::error_code ec;
    fs::create_directories(dir, ec);
    if (ec) std::cerr << "[UserPaths] Folder not accessible: " << dir << " (" << ec.message() << ")" << std::endl;
    return dir;
}

} // namespace

fs::path UserPaths::programFile() {
#ifdef _WIN32
    std::wstring name(32768, L'\0');
    name.resize(GetModuleFileNameW(nullptr, name.data(), static_cast<DWORD>(name.size())));
    return name;
#else
    std::error_code ec;
    return fs::read_symlink("/proc/self/exe", ec);
#endif
}

void UserPaths::putInPlace(const fs::path& draft, const fs::path& file) {
#ifdef _WIN32
    const HANDLE written = CreateFileW(draft.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    const bool safe = written != INVALID_HANDLE_VALUE && FlushFileBuffers(written);
    const auto error = GetLastError();
    if (written != INVALID_HANDLE_VALUE) CloseHandle(written);
    if (!safe) throw fs::filesystem_error("the file could not be written to the disk", draft, std::error_code(static_cast<int>(error), std::system_category()));
#else
    const int written = ::open(draft.c_str(), O_RDONLY);
    const bool safe = written >= 0 && ::fsync(written) == 0;
    const int error = errno;
    if (written >= 0) ::close(written);
    if (!safe) throw fs::filesystem_error("the file could not be written to the disk", draft, std::error_code(error, std::system_category()));
    // Windows refuse de remplacer un fichier protégé ; Linux le ferait, si le dossier est ouvert.
    if (::access(file.c_str(), F_OK) == 0 && ::access(file.c_str(), W_OK) != 0)
        throw fs::filesystem_error("the file is read-only", file, std::make_error_code(std::errc::permission_denied));
#endif
    fs::rename(draft, file);
}

bool UserPaths::writeWhole(const fs::path& file, const std::string& content) {
    fs::path draft = file;
    draft += ".part";
    try {
        std::ofstream out(draft, std::ios::binary | std::ios::trunc);
        out.write(content.data(), static_cast<std::streamsize>(content.size()));
        out.close();
        if (!out) throw std::runtime_error("the file could not be written to the disk");
        putInPlace(draft, file);
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[UserPaths] " << file.string() << ": " << e.what() << std::endl;
        std::error_code ec;
        fs::remove(draft, ec);
        return false;
    }
}

fs::path UserPaths::programDir() {
    const auto file = programFile();
    return file.empty() ? fs::current_path() : file.parent_path();
}

void UserPaths::keepErrorsInLog() {
#ifdef _MSC_VER
    if (!isOverridden()) return;
    _set_error_mode(_OUT_TO_STDERR);
    _set_abort_behavior(0, _WRITE_ABORT_MSG);
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
#ifdef _DEBUG
    // Mémoire abîmée, vérification qui échoue : la bibliothèque du C l'écrit au journal et le programme s'arrête là, au lieu d'ouvrir une fenêtre.
    _CrtSetReportHook2(_CRT_RPTHOOK_INSTALL, [](int kind, char* message, int* stop) -> int {
        if (kind == _CRT_WARN) return FALSE;
        std::fputs(message, stderr);
        std::fflush(stderr);
        *stop = 1;
        return TRUE;
    });
#endif
#endif
}

fs::path UserPaths::sourceDir() {
    static const fs::path found = [] {
        std::error_code ec;
        for (fs::path folder = programDir();; folder = folder.parent_path()) {
            if (fs::exists(folder / "resources.cfg", ec) && fs::exists(folder / "lua", ec) && fs::exists(folder / "src", ec)) return folder;
            if (folder.empty() || folder == folder.parent_path()) return fs::path();
        }
    }();
    return found;
}

void UserPaths::enterProgramDir() {
    launchDir();
    fs::current_path(programDir());
}

std::string UserPaths::fromCommandLine(const std::string& argument) {
    std::error_code ec;
    const fs::path given = argument;
    if (given.is_relative() && fs::exists(launchDir() / given, ec)) return (launchDir() / given).lexically_normal().string();
    return argument;
}

std::string UserPaths::outputFromCommandLine(const std::string& argument) {
    const fs::path given = argument;
    return (given.is_relative() ? launchDir() / given : given).lexically_normal().string();
}

std::string UserPaths::fromFileUrl(const std::string& url) {
    std::string text = url.substr(std::min(url.find('/', std::string("file://").size()), url.size())), path;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const auto digit = [&](std::size_t at) { return at < text.size() && std::isxdigit(static_cast<unsigned char>(text[at])); };
        if (text[i] == '%' && digit(i + 1) && digit(i + 2)) {
            path += static_cast<char>(std::stoi(text.substr(i + 1, 2), nullptr, 16));
            i += 2;
        }
        else path += text[i];
    }
    return path;
}

fs::path UserPaths::settingsFile(const std::string& name) {
    const auto file = settingsDir() / name;
    std::error_code ec;
    if (!isOverridden() && !fs::exists(file, ec) && fs::exists(programDir() / name, ec))
        fs::copy_file(programDir() / name, file, ec);
    return file;
}

fs::path UserPaths::documentsDir(const std::string& folder) { return ensure(documentsDir() / folder); }

fs::path UserPaths::datedFile(const fs::path& folder, const std::string& extension) {
    const std::time_t now = std::time(nullptr);
    char stem[40] = {};
    std::strftime(stem, sizeof(stem), "BBFx_%Y-%m-%d_%H-%M-%S", std::localtime(&now));
    fs::path file = folder / (std::string(stem) + extension);
    std::error_code ec;
    for (int i = 2; fs::exists(file, ec); ++i) file = folder / (std::string(stem) + "_" + std::to_string(i) + extension);
    return file;
}

bool UserPaths::isOverridden() { return !overrideDir().empty(); }

fs::path UserPaths::settingsDir() {
    if (isOverridden()) return ensure(overrideDir() / "settings");
#ifdef _WIN32
    return ensure(knownFolder(FOLDERID_RoamingAppData) / "BBFx");
#else
    const char* chosen = std::getenv("XDG_CONFIG_HOME");
    return ensure((chosen && *chosen ? fs::path(chosen) : homeDir() / ".config") / "BBFx");
#endif
}

fs::path UserPaths::documentsDir() {
    if (isOverridden()) return ensure(overrideDir() / "documents");
#ifdef _WIN32
    return ensure(knownFolder(FOLDERID_Documents) / "BBFx");
#else
    // Le dossier du bureau, dans sa langue ; « Documents » sur un système qui n'en a pas.
    const char* theirs = SDL_GetUserFolder(SDL_FOLDER_DOCUMENTS);
    return ensure((theirs ? fs::path(theirs) : homeDir() / "Documents") / "BBFx");
#endif
}

fs::path UserPaths::cacheDir() {
    if (isOverridden()) return ensure(overrideDir() / "cache");
#ifdef _WIN32
    return ensure(knownFolder(FOLDERID_Profile) / ".bbfx");
#else
    return ensure(homeDir() / ".bbfx");
#endif
}

} // namespace bbfx
