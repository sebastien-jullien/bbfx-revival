#include "GitHubPublisher.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <sstream>

#include "../core/UserPaths.h"
#include "../network/HttpClient.h"
#include "../network/Secret.h"
#include "../studio/SettingsManager.h"

namespace bbfx {

namespace {

// Écriture d'avant la 3.5.3, encore lue pour être convertie.
constexpr uint8_t kScramble[] = {
    0x42, 0x42, 0x46, 0x78, 0x2D, 0x4C, 0x6F, 0x74, 0x56, 0x21,
};

std::map<std::string, std::string> authHeaders(const std::string& token) {
    return {
        { "Authorization", "Bearer " + token },
        { "Accept",        "application/vnd.github+json" },
        { "X-GitHub-Api-Version", "2022-11-28" },
        { "Content-Type",  "application/json" },
    };
}

/// Chemin d'un fichier du dépôt, écrit pour une adresse : une espace ou un accent ne la coupe plus.
std::string inAddress(const std::string& path) {
    static const char* const kHex = "0123456789ABCDEF";
    std::string out;
    for (const char ch : path) {
        const auto byte = static_cast<unsigned char>(ch);
        if (std::isalnum(byte) || std::strchr("/-._~", ch)) out += ch;
        else { out += '%'; out += kHex[byte >> 4]; out += kHex[byte & 15]; }
    }
    return out;
}

} // anonymous

std::string GitHubPublisher::api(const char* real) {
    const char* other = UserPaths::isOverridden() ? std::getenv("BBFX_GITHUB_API") : nullptr;
    return other && *other ? other : real;
}

void GitHubPublisher::protectStoredToken() {
    auto settings = SettingsManager::instance().get();
    if (settings.githubToken.empty() || secret::isLocked(settings.githubToken)) return;
    settings.githubToken = encodeToken(decodeToken(settings.githubToken));
    SettingsManager::instance().set(settings);
    SettingsManager::instance().save();
}

std::string GitHubPublisher::encodeToken(const std::string& raw) {
    const std::string kept = secret::lock(raw);
    if (kept.empty() && !raw.empty()) std::cerr << "[GitHub] This system cannot protect the token: it will not be kept" << std::endl;
    return kept;
}

std::string GitHubPublisher::decodeToken(const std::string& stored) {
    if (secret::isLocked(stored)) return secret::unlock(stored);
    std::string bin = secret::unbase64(stored);
    for (size_t i = 0; i < bin.size(); ++i) bin[i] = static_cast<char>(bin[i] ^ kScramble[i % sizeof(kScramble)]);
    return bin;
}

// ── OAuth device flow ─────────────────────────────────────────────────────

GitHubPublisher::DeviceCode GitHubPublisher::beginDeviceFlow() {
    DeviceCode c;
    nlohmann::json body;
    body["client_id"] = kClientId;
    body["scope"]     = "public_repo";

    std::map<std::string, std::string> h = {
        { "Accept",       "application/json" },
        { "Content-Type", "application/json" },
    };
    auto r = HttpClient::instance().postSync(
        api("https://github.com") + "/login/device/code", body.dump(), h, 20);
    if (r.status != 200) {
        c.error = "HTTP " + std::to_string(r.status) + " : " + r.body;
        return c;
    }
    try {
        auto j = nlohmann::json::parse(r.body);
        c.deviceCode      = j.value("device_code", "");
        c.userCode        = j.value("user_code",   "");
        c.verificationUri = j.value("verification_uri", "https://github.com/login/device");
        c.interval        = j.value("interval",  5);
        c.expiresIn       = j.value("expires_in", 900);
    } catch (const std::exception& e) {
        c.error = std::string("parse: ") + e.what();
    }
    return c;
}

GitHubPublisher::TokenResult GitHubPublisher::pollDeviceFlow(const DeviceCode& code) {
    TokenResult t;
    if (code.deviceCode.empty()) { t.error = "empty device code"; return t; }
    nlohmann::json body;
    body["client_id"]   = kClientId;
    body["device_code"] = code.deviceCode;
    body["grant_type"]  = "urn:ietf:params:oauth:grant-type:device_code";

    std::map<std::string, std::string> h = {
        { "Accept",       "application/json" },
        { "Content-Type", "application/json" },
    };
    auto r = HttpClient::instance().postSync(
        api("https://github.com") + "/login/oauth/access_token", body.dump(), h, 20);
    if (r.status != 200) {
        t.error = "HTTP " + std::to_string(r.status);
        return t;
    }
    try {
        auto j = nlohmann::json::parse(r.body);
        if (j.contains("access_token")) {
            t.token = j["access_token"].get<std::string>();
            return t;
        }
        t.error = j.value("error", "unknown");
        t.pending = (t.error == "authorization_pending" || t.error == "slow_down");
    } catch (const std::exception& e) {
        t.error = std::string("parse: ") + e.what();
    }
    return t;
}

void GitHubPublisher::storeToken(const std::string& token, const std::string& login) {
    auto s = SettingsManager::instance().get();
    s.githubToken = encodeToken(token);
    s.githubLogin = login;
    SettingsManager::instance().set(s);
    SettingsManager::instance().save();
    if (login.empty() && !token.empty()) whoami();      // sans nom, rien ne pourrait être publié
}

std::string GitHubPublisher::storedToken() const {
    return decodeToken(SettingsManager::instance().get().githubToken);
}

std::string GitHubPublisher::storedLogin() const {
    return SettingsManager::instance().get().githubLogin;
}

std::optional<std::string> GitHubPublisher::whoami() {
    auto token = storedToken();
    if (token.empty()) return std::nullopt;
    auto r = HttpClient::instance().getSync(api() + "/user", 15, authHeaders(token));
    if (r.status == 200) {
        try {
            auto j = nlohmann::json::parse(r.body);
            std::string login = j.value("login", "");
            if (!login.empty()) {
                // Update cached login if needed.
                if (storedLogin() != login) storeToken(token, login);
                return login;
            }
        } catch (...) {}
    }
    return std::nullopt;
}

// ── JSON HTTP helpers ─────────────────────────────────────────────────────

nlohmann::json GitHubPublisher::post(const std::string& url,
                                            const nlohmann::json& body,
                                            bool withAuth) {
    std::map<std::string, std::string> h = {
        { "Accept",       "application/vnd.github+json" },
        { "Content-Type", "application/json" },
        { "X-GitHub-Api-Version", "2022-11-28" },
    };
    if (withAuth) {
        auto token = storedToken();
        if (token.empty()) return {{"error", "no auth token"}};
        h["Authorization"] = "Bearer " + token;
    }
    auto r = HttpClient::instance().postSync(url, body.dump(), h, 30);
    if (r.status < 200 || r.status >= 300) {
        nlohmann::json j;
        j["error"]  = "HTTP " + std::to_string(r.status);
        j["body"]   = r.body;
        j["status"] = r.status;
        return j;
    }
    try { return nlohmann::json::parse(r.body); }
    catch (...) { return {}; }
}

nlohmann::json GitHubPublisher::put(const std::string& url, const nlohmann::json& body) {
    auto token = storedToken();
    if (token.empty()) return {{"error", "no auth token"}};
    auto h = authHeaders(token);
    auto r = HttpClient::instance().putSync(url, body.dump(), h, 30);
    if (r.status < 200 || r.status >= 300) {
        nlohmann::json j;
        j["error"]  = "HTTP " + std::to_string(r.status);
        j["body"]   = r.body;
        j["status"] = r.status;
        return j;
    }
    try { return nlohmann::json::parse(r.body); }
    catch (...) { return {}; }
}

// ── High-level publish steps ──────────────────────────────────────────────

bool GitHubPublisher::forkUpstream() {
    std::string url = api() + "/repos/" + kUpstreamOwner + "/" + kUpstreamRepo + "/forks";
    auto r = post(url, nlohmann::json::object(), /*withAuth=*/true);
    // GitHub returns 202 Accepted synchronously on fork (already exists
    // or was created).
    return !r.contains("error");
}

bool GitHubPublisher::ensureBranch(const std::string& branch, const std::string& fromSha) {
    std::string login = storedLogin();
    if (login.empty()) return false;
    std::string url = api() + "/repos/" + login + "/" + kUpstreamRepo + "/git/refs";
    nlohmann::json body;
    body["ref"] = "refs/heads/" + branch;
    body["sha"] = fromSha;
    auto r = post(url, body, /*withAuth=*/true);
    if (!r.contains("error")) return true;
    // Un 422 dit aussi « point de départ inconnu » : seule une branche déjà là convient.
    return r.value("status", 0) == 422 && r.value("body", std::string()).find("Reference already exists") != std::string::npos;
}

bool GitHubPublisher::commitFile(const std::string& branch,
                                        const std::string& path,
                                        const std::string& content,
                                        const std::string& message,
                                        std::optional<std::string> prevSha) {
    std::string login = storedLogin();
    if (login.empty()) return false;
    std::string url = api() + "/repos/" + login + "/" + kUpstreamRepo + "/contents/" + inAddress(path);
    nlohmann::json body;
    body["message"] = message;
    body["content"] = secret::base64(content);
    body["branch"]  = branch;
    if (prevSha)    body["sha"] = *prevSha;
    auto r = put(url, body);
    return !r.contains("error");
}

std::optional<std::string> GitHubPublisher::openPullRequest(
    const std::string& branch, const std::string& title, const std::string& bodyText)
{
    std::string login = storedLogin();
    if (login.empty()) return std::nullopt;
    std::string url = api() + "/repos/" + kUpstreamOwner + "/" + kUpstreamRepo + "/pulls";
    nlohmann::json body;
    body["title"] = title;
    body["head"]  = login + ":" + branch;
    body["base"]  = "main";
    body["body"]  = bodyText;
    auto r = post(url, body, /*withAuth=*/true);
    if (r.contains("error")) return std::nullopt;
    if (r.contains("html_url")) return r["html_url"].get<std::string>();
    return std::nullopt;
}

} // namespace bbfx
