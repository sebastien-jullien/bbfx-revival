#include "plugin/DeepLinkRegistry.h"

#include <filesystem>
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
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
    (void)program;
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
    return {};
#endif
}

} // namespace bbfx
