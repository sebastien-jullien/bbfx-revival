#include "AssetManifest.h"
#include "Sha256.h"
#include "UserPaths.h"
#include "../network/HttpClient.h"
#include <OgreDataStream.h>
#include <OgreException.h>
#include <OgreImage.h>
#include <OgreTextureManager.h>
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include <thread>
#include <sol/sol.hpp>

namespace bbfx {

AssetManifest& AssetManifest::instance() {
    static AssetManifest s;
    return s;
}

// v3.5.2 final: SHA-256 (RFC 6234) via self-contained implementation in
// `Sha256.h/.cpp`. Replaces the earlier FNV-1a 64-bit placeholder. Output
// remains a hex string but jumps to 64 chars (256 bit). All cache paths
// derived from `getCachePath(hash)` use the leading 2 hex chars as the
// shard prefix (`<root>/<hash[0..1]>/<hash>`), so the layout transition
// is transparent — any cached entry just needs to be re-hashed once on
// first project load (legacy 16-char hashes are silently rejected and
// will be recomputed at the next save).
std::string AssetManifest::computeFileHash(const std::string& filepath) {
    return Sha256::hashFile(filepath);
}

std::string AssetManifest::computeBufferHash(const void* data, size_t size) {
    return Sha256::hashBuffer(data, size);
}

std::string AssetManifest::getCacheRoot() {
    const std::string root = (UserPaths::cacheDir() / "cache").string();
    std::error_code ec;
    std::filesystem::create_directories(root, ec);
    return root;
}

/// Une empreinte devient un chemin : 64 chiffres hexadécimaux, et rien d'autre. Vide sinon.
static std::string asHash(std::string text) {
    if (text.size() != 64 || !std::ranges::all_of(text, [](unsigned char c) { return std::isxdigit(c) != 0; })) return {};
    for (char& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return text;
}

std::string AssetManifest::getCachePath(const std::string& given) {
    const auto hash = asHash(given);
    return hash.empty() ? std::string() : getCacheRoot() + "/" + hash.substr(0, 2) + "/" + hash;
}

bool AssetManifest::isCached(const std::string& hash) {
    const auto path = getCachePath(hash);
    std::error_code ec;
    return !path.empty() && std::filesystem::exists(path, ec);
}

std::string AssetManifest::resolve(const std::string& name) const {
    const auto* entry = getEntry(name);
    return entry ? entry->filename : std::string();
}

std::string AssetManifest::resolveAndLoad(const std::string& name) const {
    const auto* entry = getEntry(name);
    if (!entry || entry->filename.empty()) return {};
    const std::string& filename = entry->filename;
    auto& tm = Ogre::TextureManager::getSingleton();
    if (tm.getByName(filename)) return filename;
    const bool cached = isCached(entry->hash);
    try {
        if (cached) {
            // Le cache range un fichier sous son empreinte : son nom et son genre sont ceux du catalogue.
            std::ifstream file(getCachePath(entry->hash), std::ios::binary);
            auto kind = std::filesystem::path(filename).extension().string();
            if (!kind.empty()) kind.erase(0, 1);
            Ogre::Image picture;
            picture.load(Ogre::DataStreamPtr(OGRE_NEW Ogre::FileStreamDataStream(filename, &file, false)), kind);
            tm.loadImage(filename, "AssetCache", picture);
        } else {
            tm.load(filename, "AssetCache");
        }
    } catch (const std::exception& e) {
        // Pas encore téléchargée : l'appelant prend une image livrée. Déjà là, mais illisible : le journal le dit.
        if (cached) std::cerr << "[AssetManifest] " << filename << ": " << e.what() << std::endl;
    }
    return filename;
}

void AssetManifest::addEntry(const Entry& e) {
    mEntries[e.name] = e;
    ++mChanges;
}

const AssetManifest::Entry* AssetManifest::getEntry(const std::string& name) const {
    auto it = mEntries.find(name);
    return (it == mEntries.end()) ? nullptr : &it->second;
}

void AssetManifest::clearAll() { mEntries.clear(); ++mChanges; }

// ── Téléchargement ─────────────────────────────────────────────────────────

/// Contenus dont l'empreinte a déjà été contrôlée depuis le lancement : un gros fichier met du temps à relire.
static std::set<std::string> sChecked;

void AssetManifest::fetch(const std::string& url, const std::string& expectedHash, std::function<void(const std::string& path, const std::string& error)> done) {
    constexpr std::uint64_t kMostBytes = 500ull * 1024 * 1024;
    const auto hash = asHash(expectedHash);
    std::string error;
    if (url.rfind("https://", 0) != 0) error = "Refused: URL must use HTTPS (got: " + url + ")";
    else if (hash.empty()) error = "Refused: expectedHash must be the 64 hexadecimal digits of a SHA-256";
    const auto path = getCachePath(hash);
    if (!error.empty() || (sChecked.contains(hash) && isCached(hash))) {
        HttpClient::instance().later([done = std::move(done), path = error.empty() ? path : std::string(), error] { done(path, error); });
        return;
    }
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(path).parent_path(), ec);

    HttpDownloadRequest req;
    req.url = url;
    req.destPath = path;
    req.expectedSha256 = hash;
    req.timeoutSeconds = 120;
    req.maxBytes = kMostBytes;
    req.onComplete = [done = std::move(done), hash](bool ok, const std::string& file, const std::string& why) {
        std::error_code failed;
        if (ok) sChecked.insert(hash);
        else if (computeFileHash(file) != hash) std::filesystem::remove(file, failed);      // resté d'un transfert coupé, par une version d'avant
        done(ok ? file : std::string(), ok ? std::string() : why.empty() ? "Download failed" : why);
    };
    HttpClient::instance().download(std::move(req));
}

std::string AssetManifest::downloadToCache(const std::string& url, const std::string& expectedHash, std::string& outError, int patience) {
    // Un contenu déjà là se rend tout de suite, même quand un long transfert occupe le réseau.
    const auto hash = asHash(expectedHash);
    if (url.rfind("https://", 0) == 0 && isCached(hash) && !sChecked.contains(hash) && computeFileHash(getCachePath(hash)) == hash) sChecked.insert(hash);

    // La réponse peut arriver après notre attente : elle vit aussi longtemps que la demande.
    struct Answer { bool done = false; std::string path, error; };
    const auto answer = std::make_shared<Answer>();
    fetch(url, expectedHash, [answer](const std::string& path, const std::string& error) { *answer = {true, path, error}; });
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(patience);
    HttpClient::instance().pumpMainThread();
    while (!answer->done && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        HttpClient::instance().pumpMainThread();
    }
    outError = answer->done ? answer->error : "Download timeout";
    return answer->path;
}

nlohmann::json AssetManifest::toJson() const {
    nlohmann::json j;
    j["version"] = 1;
    j["entries"] = nlohmann::json::array();
    for (auto& [name, e] : mEntries) {
        nlohmann::json je;
        je["name"]       = e.name;
        je["filename"]   = e.filename;
        je["hash"]       = e.hash;
        je["size_bytes"] = (uint64_t)e.size_bytes;
        je["type"]       = e.type;
        je["source_url"] = e.source_url;
        je["category"]   = e.category;
        je["license"]    = e.license;
        je["author"]     = e.author;
        j["entries"].push_back(je);
    }
    return j;
}

void AssetManifest::fromJson(const nlohmann::json& j) {
    mEntries.clear();
    ++mChanges;
    if (!j.is_object() || !j.contains("entries") || !j["entries"].is_array()) return;
    for (auto& je : j["entries"]) {
        Entry e;
        e.name       = je.value("name", "");
        e.filename   = je.value("filename", "");
        e.hash       = je.value("hash", "");
        e.size_bytes = je.value("size_bytes", (uint64_t)0);
        e.type       = je.value("type", "");
        e.source_url = je.value("source_url", "");
        e.category   = je.value("category", "");
        e.license    = je.value("license", "");
        e.author     = je.value("author", "");
        if (!e.name.empty()) mEntries[e.name] = e;
    }
}

size_t AssetManifest::loadFromLuaFile(sol::state& lua, const std::string& luaPath) {
    std::error_code ec;
    if (!std::filesystem::exists(luaPath, ec)) {
        // Missing manifest is not an error — pipeline may not have been run yet.
        return 0;
    }
    // Un catalogue n'est qu'une table : il se lit sans rien pouvoir appeler, car il vient parfois d'un plugin.
    const sol::environment nothing(lua, sol::create);
    sol::protected_function_result res = lua.safe_script_file(luaPath, nothing, sol::script_pass_on_error, sol::load_mode::text);
    if (!res.valid()) {
        sol::error err = res;
        std::cerr << "[AssetManifest] " << luaPath << ": " << err.what() << std::endl;
        return 0;
    }
    if (res.get_type() != sol::type::table) {
        std::cerr << "[AssetManifest] " << luaPath << ": did not return a table" << std::endl;
        return 0;
    }
    sol::table tbl = res;

    size_t added = 0;
    for (auto& kv : tbl) {
        if (!kv.first.is<std::string>() || !kv.second.is<sol::table>()) continue;
        sol::table row = kv.second;
        Entry e;
        e.name       = kv.first.as<std::string>();
        e.filename   = row.get_or<std::string>("file", "");
        e.hash       = row.get_or<std::string>("hash_sha256", "");
        e.size_bytes = row.get_or<uint64_t>("size_bytes", 0u);
        e.type       = row.get_or<std::string>("type", "");
        e.source_url = row.get_or<std::string>("source_url", "");
        e.category   = row.get_or<std::string>("category", "");
        e.license    = row.get_or<std::string>("license", "");
        e.author     = row.get_or<std::string>("author", "");
        if (e.name.empty()) continue;
        // Validate hash length (64 hex chars for SHA-256). Accept empty (legacy)
        // but warn on malformed.
        if (!e.hash.empty() && e.hash.size() != 64) {
            std::cerr << "[AssetManifest] " << e.name
                      << ": invalid hash length " << e.hash.size() << " (expected 64)" << std::endl;
        }
        mEntries[e.name] = e;
        ++added;
    }
    ++mChanges;
    return added;
}

} // namespace bbfx
