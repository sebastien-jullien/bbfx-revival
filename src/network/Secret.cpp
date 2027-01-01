#include "Secret.h"
#include "../core/Sha256.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <wincrypt.h>
#include <sddl.h>
#pragma comment(lib, "crypt32.lib")
#pragma comment(lib, "advapi32.lib")
#else
#include <dlfcn.h>
#include <fcntl.h>
#include <unistd.h>
#endif

#include <random>

namespace bbfx::secret {

namespace {
constexpr std::size_t kBlock = 64;
#ifdef _WIN32
constexpr const char* kLocked = "dpapi:";
#else
constexpr const char* kLocked = "vault:";
#endif
constexpr const char* kLetters = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
} // namespace

std::string random(std::size_t bytes) {
    std::random_device source;      // générateur du système, prévu pour des secrets
    std::string out(bytes, '\0');
    for (auto& c : out) c = static_cast<char>(source() & 0xFF);
    return out;
}

std::string digest(const std::string& bytes) {
    return *unhex(Sha256::hashBuffer(bytes.data(), bytes.size()));
}

std::string sign(const std::string& key, const std::string& text) {
    std::string inner(kBlock, 0x36), outer(kBlock, 0x5C);
    const std::string used = key.size() > kBlock ? digest(key) : key;
    for (std::size_t i = 0; i < used.size(); ++i) {
        inner[i] = static_cast<char>(inner[i] ^ used[i]);
        outer[i] = static_cast<char>(outer[i] ^ used[i]);
    }
    return digest(outer + digest(inner + text));
}

std::string stretch(const std::string& password, const std::string& salt, unsigned rounds) {
    std::string turn = sign(password, salt + std::string("\0\0\0\1", 4)), out = turn;
    for (unsigned i = 1; i < rounds; ++i) {
        turn = sign(password, turn);
        for (std::size_t k = 0; k < out.size(); ++k) out[k] = static_cast<char>(out[k] ^ turn[k]);
    }
    return out;
}

bool same(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    unsigned char difference = 0;
    for (std::size_t i = 0; i < a.size(); ++i) difference |= static_cast<unsigned char>(a[i] ^ b[i]);
    return difference == 0;
}

std::string hex(const std::string& bytes) {
    static const char* digits = "0123456789abcdef";
    std::string out;
    out.reserve(bytes.size() * 2);
    for (const unsigned char c : bytes) out += digits[c >> 4], out += digits[c & 15];
    return out;
}

std::optional<std::string> unhex(const std::string& text) {
    const auto digit = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; };
    if (text.size() % 2) return std::nullopt;
    std::string out;
    for (std::size_t i = 0; i < text.size(); i += 2) {
        const int high = digit(text[i]), low = digit(text[i + 1]);
        if (high < 0 || low < 0) return std::nullopt;
        out += static_cast<char>(high << 4 | low);
    }
    return out;
}

std::string base64(const std::string& bytes) {
    std::string out;
    for (std::size_t i = 0; i < bytes.size(); i += 3) {
        const auto at = [&](std::size_t k) { return k < bytes.size() ? static_cast<unsigned char>(bytes[k]) : 0u; };
        const unsigned three = at(i) << 16 | at(i + 1) << 8 | at(i + 2);
        out += kLetters[three >> 18 & 63];
        out += kLetters[three >> 12 & 63];
        out += i + 1 < bytes.size() ? kLetters[three >> 6 & 63] : '=';
        out += i + 2 < bytes.size() ? kLetters[three & 63] : '=';
    }
    return out;
}

std::string unbase64(const std::string& text) {
    static const std::string letters = kLetters;
    std::string out;
    unsigned held = 0;
    int bits = 0;
    for (const char c : text) {
        const auto value = letters.find(c);
        if (value == std::string::npos) break;
        held = held << 6 | static_cast<unsigned>(value);
        if ((bits += 6) >= 8) out += static_cast<char>(held >> (bits -= 8) & 0xFF);
    }
    return out;
}

#ifdef _WIN32
/// Chiffre ou déchiffre pour le compte Windows courant. Vide si Windows refuse.
static std::string protect(const std::string& bytes, bool on) {
    DATA_BLOB in{static_cast<DWORD>(bytes.size()), reinterpret_cast<BYTE*>(const_cast<char*>(bytes.data()))}, out{};
    const BOOL ok = on ? CryptProtectData(&in, L"BBFx", nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out)
                       : CryptUnprotectData(&in, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out);
    if (!ok) return {};
    std::string result(reinterpret_cast<char*>(out.pbData), out.cbData);
    SecureZeroMemory(out.pbData, out.cbData);
    LocalFree(out.pbData);
    return result;
}

#else
/// La clé de BBFx, gardée par le trousseau du bureau (GNOME, KDE…) ; vide s'il n'y en a pas ou s'il refuse.
/// La bibliothèque est cherchée au moment de s'en servir : sans elle, BBFx marche, et ne garde aucun secret.
static const std::string& vaultKey() {
    static const std::string key = []() -> std::string {
        // Ce que déclare libsecret/secret.h.
        struct Attribute { const char* name; int type; };
        struct Schema { const char* name; int flags; Attribute attributes[32]; int reserved; void* more[7]; };
        static const Schema schema = {"io.github.bbfx.Key", 0, {{"use", 0}}, 0, {}};
        using Lookup = char* (*)(const Schema*, void*, void**, ...);
        using Store = int (*)(const Schema*, const char*, const char*, const char*, void*, void**, ...);
        using Free = void (*)(char*);
        using Search = void* (*)(const Schema*, int, void*, void**, ...);
        void* library = ::dlopen("libsecret-1.so.0", RTLD_LAZY);
        if (!library) return {};
        const auto lookup = reinterpret_cast<Lookup>(::dlsym(library, "secret_password_lookup_sync"));
        const auto store = reinterpret_cast<Store>(::dlsym(library, "secret_password_store_sync"));
        const auto release = reinterpret_cast<Free>(::dlsym(library, "secret_password_free"));
        const auto search = reinterpret_cast<Search>(::dlsym(library, "secret_password_search_sync"));
        if (!lookup || !store || !release || !search) return {};
        const char* const none = nullptr;
        const auto read = [&]() -> std::string {
            char* const found = lookup(&schema, nullptr, nullptr, "use", "settings", none);
            const std::string text = found ? found : "";
            if (found) release(found);
            const auto bytes = unhex(text);
            return bytes && bytes->size() == 32 ? *bytes : std::string();
        };
        if (auto known = read(); !known.empty()) return known;
        // Une clé existe mais reste fermée, ou le trousseau ne répond pas : en écrire une autre rendrait illisible tout ce
        // qui est gardé. La recherche trouve aussi ce qui est fermé, sans rien demander.
        void* error = nullptr;
        if (search(&schema, 0, nullptr, &error, "use", "settings", none) || error) return {};
        if (!store(&schema, "default", "BBFx", hex(random(32)).c_str(), nullptr, nullptr, "use", "settings", none)) return {};
        return read();
    }();
    return key;
}

/// Mélange ces octets à une suite que seule la clé permet de refaire.
static std::string mixed(std::string bytes, const std::string& key, const std::string& salt) {
    std::string flow;
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        if (i % 32 == 0) flow = sign(key, "flow" + salt + std::to_string(i / 32));
        bytes[i] = static_cast<char>(bytes[i] ^ flow[i % 32]);
    }
    return bytes;
}

/// Chiffre ou déchiffre avec la clé du trousseau. Vide sans elle, ou si le texte a été touché.
static std::string protect(const std::string& bytes, bool on) {
    const auto& key = vaultKey();
    if (key.empty()) return {};
    if (on) {
        const std::string salt = random(16), body = mixed(bytes, key, salt);
        return salt + body + sign(key, "seal" + salt + body);
    }
    if (bytes.size() < 48) return {};
    const std::string salt = bytes.substr(0, 16), body = bytes.substr(16, bytes.size() - 48);
    return same(bytes.substr(bytes.size() - 32), sign(key, "seal" + salt + body)) ? mixed(body, key, salt) : std::string();
}
#endif

bool isLocked(const std::string& kept) { return kept.rfind(kLocked, 0) == 0; }

std::string lock(const std::string& raw) {
    const std::string bytes = raw.empty() ? raw : protect(raw, true);
    return bytes.empty() ? bytes : kLocked + base64(bytes);
}

std::string unlock(const std::string& kept) {
    return isLocked(kept) ? protect(unbase64(kept.substr(std::string(kLocked).size())), false) : std::string();
}

#ifdef _WIN32
/// Le compte qui a lancé BBFx, écrit comme Windows l'attend dans une liste de droits.
static std::wstring thisAccount() {
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) return {};
    DWORD size = 0;
    GetTokenInformation(token, TokenUser, nullptr, 0, &size);
    std::string room(size, '\0');
    std::wstring name;
    LPWSTR text = nullptr;
    if (size && GetTokenInformation(token, TokenUser, room.data(), size, &size)
        && ConvertSidToStringSidW(reinterpret_cast<TOKEN_USER*>(room.data())->User.Sid, &text)) {
        name = text;
        LocalFree(text);
    }
    CloseHandle(token);
    return name;
}

/// Un fichier neuf, avec ces seuls droits : ceux du dossier ne s'y ajoutent pas.
static bool writeNew(const std::filesystem::path& file, const std::string& text) {
    const auto account = thisAccount();
    if (account.empty()) return false;
    SECURITY_ATTRIBUTES rights{sizeof(SECURITY_ATTRIBUTES), nullptr, FALSE};
    if (!ConvertStringSecurityDescriptorToSecurityDescriptorW((L"D:P(A;;FA;;;" + account + L")").c_str(), SDDL_REVISION_1, &rights.lpSecurityDescriptor, nullptr)) return false;
    const HANDLE out = CreateFileW(file.c_str(), GENERIC_WRITE, 0, &rights, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    LocalFree(rights.lpSecurityDescriptor);
    if (out == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    const bool whole = WriteFile(out, text.data(), static_cast<DWORD>(text.size()), &written, nullptr) && written == text.size();
    CloseHandle(out);
    return whole;
}
#else
static bool writeNew(const std::filesystem::path& file, const std::string& text) {
    const int out = ::open(file.c_str(), O_WRONLY | O_CREAT | O_EXCL, S_IRUSR | S_IWUSR);
    if (out < 0) return false;
    const bool whole = ::write(out, text.data(), text.size()) == static_cast<ssize_t>(text.size());
    ::close(out);
    return whole;
}
#endif

bool writeForMeOnly(const std::filesystem::path& file, const std::string& text) {
    auto draft = file;
    draft += ".new";
    std::error_code ec;
    std::filesystem::remove(draft, ec);         // resté d'un arrêt brutal : il garderait ses anciens droits
    if (writeNew(draft, text)) std::filesystem::rename(draft, file, ec);
    else ec = std::make_error_code(std::errc::permission_denied);
    std::error_code ignored;
    if (ec) std::filesystem::remove(draft, ignored);
    return !ec;
}

} // namespace bbfx::secret
