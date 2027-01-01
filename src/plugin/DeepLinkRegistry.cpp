#include "plugin/DeepLinkRegistry.h"

#include <filesystem>
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#else
#include <cstdlib>
#include <fstream>
#endif

namespace bbfx {

#ifdef _WIN32
namespace {

// Write a (REG_SZ) string value. Creates the key if needed.
bool writeReg(HKEY root, const std::wstring& subkey,
              const std::wstring& valueName, const std::wstring& data) {
    HKEY h = nullptr;
    LONG r = RegCreateKeyExW(root, subkey.c_str(), 0, nullptr,
                              REG_OPTION_NON_VOLATILE, KEY_WRITE,
                              nullptr, &h, nullptr);
    if (r != ERROR_SUCCESS) return false;
    r = RegSetValueExW(h, valueName.empty() ? nullptr : valueName.c_str(),
                       0, REG_SZ,
                       reinterpret_cast<const BYTE*>(data.c_str()),
                       static_cast<DWORD>((data.size() + 1) * sizeof(wchar_t)));
    RegCloseKey(h);
    return r == ERROR_SUCCESS;
}

std::wstring toWide(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    std::wstring w(n ? n - 1 : 0, L'\0');
    if (n > 1) MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, w.data(), n);
    return w;
}

} // anonymous
#else
namespace {

namespace fs = std::filesystem;

constexpr const char* kEntry = "bbfx-studio.desktop";

/// Dossier des réglages de bureau de l'utilisateur.
fs::path dataHome() {
    if (const char* given = std::getenv("XDG_DATA_HOME"); given && *given) return given;
    const char* home = std::getenv("HOME");
    return fs::path(home ? home : ".") / ".local" / "share";
}

/// Le chemin entre guillemets, comme l'attend une ligne « Exec » : deux niveaux d'échappement, et « % » doublé.
std::string quoted(const std::string& path) {
    std::string out = "\"";
    for (const char c : path) {
        if (c == '"' || c == '`' || c == '$' || c == '\\') out += "\\\\";
        out += c;
        if (c == '%' || c == '\\') out += c;
    }
    return out + "\"";
}

/// Lance un outil du bureau sur ces fichiers, sans rien afficher.
bool run(const std::string& tool, const std::string& arguments) {
    return std::system((tool + ' ' + arguments + " >/dev/null 2>&1").c_str()) == 0;
}

/// Un chemin pour la ligne de commande : rien n'y est interprété.
std::string plain(const fs::path& path) {
    std::string out = "'";
    for (const char c : path.string()) out += c == '\'' ? std::string("'\\''") : std::string(1, c);
    return out + "'";
}

bool write(const fs::path& file, const std::string& text) {
    std::error_code ec;
    fs::create_directories(file.parent_path(), ec);
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    out << text;
    return static_cast<bool>(out.flush());
}

} // anonymous
#endif

bool DeepLinkRegistry::associate(const std::string& program) {
#ifdef _WIN32
    const std::wstring exe = L"\"" + toWide(program) + L"\"";
    const std::wstring classes = L"Software\\Classes\\", project = classes + L"BBFxStudio.Project", link = classes + L"bbfx";
    const bool ok = writeReg(HKEY_CURRENT_USER, link, L"", L"URL:BBFx Protocol")
        && writeReg(HKEY_CURRENT_USER, link, L"URL Protocol", L"")
        && writeReg(HKEY_CURRENT_USER, link + L"\\DefaultIcon", L"", exe + L",0")
        && writeReg(HKEY_CURRENT_USER, link + L"\\shell\\open\\command", L"", exe + L" --deep-link \"%1\"")
        && writeReg(HKEY_CURRENT_USER, classes + L".bbfx-project", L"", L"BBFxStudio.Project")
        && writeReg(HKEY_CURRENT_USER, project, L"", L"BBFx Studio Project")
        && writeReg(HKEY_CURRENT_USER, project + L"\\DefaultIcon", L"", exe + L",0")
        && writeReg(HKEY_CURRENT_USER, project + L"\\shell\\open\\command", L"", exe + L" \"%1\"");
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
    if (!ok) std::cerr << "[Links] Cannot write HKCU\\Software\\Classes" << std::endl;
    return ok;
#else
    const auto base = dataHome();
    // L'icône du programme, à côté de lui.
    const auto icon = fs::path(program).parent_path() / "resources" / "icon.png";
    const bool ok = write(base / "applications" / kEntry,
        "[Desktop Entry]\nType=Application\nName=BBFx Studio\nComment=Real-time 3D animation for live shows\n"
        "TryExec=" + program + "\nExec=" + quoted(program) + " %u\nIcon=" + icon.string() + "\nTerminal=false\nCategories=AudioVideo;Graphics;\n"
        "MimeType=application/x-bbfx-project;x-scheme-handler/bbfx;\n")
        && write(base / "mime" / "packages" / "bbfx-studio.xml",
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<mime-info xmlns=\"http://www.freedesktop.org/standards/shared-mime-info\">\n"
        "  <mime-type type=\"application/x-bbfx-project\">\n    <comment>BBFx Studio Project</comment>\n"
        "    <sub-class-of type=\"application/json\"/>\n    <glob pattern=\"*.bbfx-project\"/>\n  </mime-type>\n</mime-info>\n");
    if (!ok) {
        std::cerr << "[Links] Cannot write in " << base.string() << std::endl;
        return false;
    }
    // Les outils du bureau relisent ces deux fichiers ; les deux premiers peuvent manquer sur un système réduit.
    run("update-mime-database", plain(base / "mime"));
    run("update-desktop-database", plain(base / "applications"));
    std::string kinds = kEntry;
    kinds += " application/x-bbfx-project x-scheme-handler/bbfx";
    if (run("xdg-mime default", kinds)) return true;
    std::cerr << "[Links] xdg-mime is missing or refused: projects and links may not open with BBFx" << std::endl;
    return false;
#endif
}

std::string DeepLinkRegistry::associatedProgram() {
#ifdef _WIN32
    wchar_t command[2048] = {};
    DWORD bytes = sizeof(command);
    if (RegGetValueW(HKEY_CLASSES_ROOT, L"bbfx\\shell\\open\\command", nullptr, RRF_RT_REG_SZ, nullptr, command, &bytes) != ERROR_SUCCESS) return {};
    const std::wstring text = command;
    const auto end = text.find(L'"', 1);
    return text.empty() || text[0] != L'"' || end == std::wstring::npos ? "" : std::filesystem::path(text.substr(1, end - 1)).string();
#else
    const std::string mark = "TryExec=";
    std::ifstream entry(dataHome() / "applications" / kEntry);
    for (std::string line; std::getline(entry, line);)
        if (line.rfind(mark, 0) == 0) return line.substr(mark.size());
    return {};
#endif
}

} // namespace bbfx
