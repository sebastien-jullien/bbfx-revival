#include "Secret.h"
#include "../core/Sha256.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <wincrypt.h>
#pragma comment(lib, "crypt32.lib")
#endif

#include <random>

namespace bbfx::secret {

namespace {
constexpr std::size_t kBlock = 64;
constexpr const char* kLocked = "dpapi:";
constexpr const char* kLetters = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
} // namespace

std::string random(std::size_t bytes) {
    std::random_device source;      // générateur de Windows, prévu pour des secrets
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

std::string lock(const std::string& raw) {
    const std::string bytes = raw.empty() ? raw : protect(raw, true);
    return bytes.empty() ? bytes : kLocked + base64(bytes);
}

std::string unlock(const std::string& kept) {
    const std::string mark = kLocked;
    return kept.rfind(mark, 0) == 0 ? protect(unbase64(kept.substr(mark.size())), false) : std::string();
}
#else
std::string lock(const std::string&) { return {}; }     // sans coffre du système, rien n'est gardé
std::string unlock(const std::string&) { return {}; }
#endif

} // namespace bbfx::secret
