#include "OpenExternal.h"

#include <algorithm>
#include <cctype>
#include <iostream>

#include <SDL3/SDL_misc.h>
#include <SDL3/SDL_error.h>

namespace bbfx {

namespace {

bool openUrl(const std::string& url) {
    if (SDL_OpenURL(url.c_str())) return true;
    std::cerr << "[Studio] Cannot open " << url << ": " << SDL_GetError() << std::endl;
    return false;
}

} // namespace

bool isOpenableLink(const std::string& url) {
    std::string start = url.substr(0, 8);
    std::transform(start.begin(), start.end(), start.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (start.rfind("http://", 0) != 0 && start.rfind("https://", 0) != 0) return false;
    // Une adresse correcte écrit ces caractères sous leur forme %XX.
    return std::none_of(url.begin(), url.end(), [](unsigned char c) { return c <= 0x20 || c == 0x7f || std::string("\"<>\\^`{|}").find(static_cast<char>(c)) != std::string::npos; });
}

bool openLink(const std::string& url) {
    if (isOpenableLink(url)) return openUrl(url);
    if (!url.empty()) std::cerr << "[Studio] Link refused: " << url << std::endl;
    return false;
}

std::string inAddress(std::string_view text, std::string_view kept) {
    static constexpr char hex[] = "0123456789ABCDEF";
    std::string out;
    for (const char one : text) {
        const auto c = static_cast<unsigned char>(one);
        if (std::isalnum(c) || kept.find(one) != std::string_view::npos) out += one;
        else { out += '%'; out += hex[c >> 4]; out += hex[c & 15]; }
    }
    return out;
}

bool openFolder(const std::filesystem::path& folder) {
    std::error_code ec;
    if (!std::filesystem::is_directory(folder, ec)) return false;
    const auto path = std::filesystem::absolute(folder, ec).generic_u8string();
    const std::string text(path.begin(), path.end());
    return openUrl("file:///" + inAddress(text, "/:-_.~"));
}

} // namespace bbfx
