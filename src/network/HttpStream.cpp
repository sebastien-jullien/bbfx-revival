#include "network/HttpStream.h"
#include "network/HttpClient.h"
#include "core/Version.h"

#include <algorithm>
#include <cctype>
#include <utility>

#include <curl/curl.h>

namespace bbfx {

static constexpr std::size_t kLongestLine = 4u << 20;       // un service qui n'envoie jamais de fin de ligne

bool isSafeAddress(const std::string& url) {
    std::string low = url;
    std::transform(low.begin(), low.end(), low.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    const bool coded = low.starts_with("https://");
    if (!coded && !low.starts_with("http://")) return false;
    const auto host = low.substr(coded ? 8 : 7, low.find_first_of("/?#", coded ? 8 : 7) - (coded ? 8 : 7));
    if (host.empty() || host.find_first_of("@ \\\t\r\n") != std::string::npos) return false;    // « localhost@ailleurs » mène ailleurs
    if (coded) return true;
    const auto name = host.starts_with('[') ? host.substr(0, host.find(']') + 1) : host.substr(0, host.find(':'));
    return name == "localhost" || name == "127.0.0.1" || name == "[::1]";
}

HttpStream::HttpStream(std::string url, std::string body, std::map<std::string, std::string> headers) {
    HttpClient::instance();                                 // prépare la bibliothèque, une fois pour tout le programme
    mThread = std::thread([this, url = std::move(url), body = std::move(body), headers = std::move(headers)] { work(url, body, headers); });
}

HttpStream::~HttpStream() {
    mStop = true;
    if (mThread.joinable()) mThread.join();
}

void HttpStream::take(const char* data, std::size_t size) {
    const std::lock_guard lock(mLock);
    for (std::size_t i = 0; i < size; ++i) {
        if (data[i] == '\n' || mPartial.size() >= kLongestLine) mLines.push_back(std::exchange(mPartial, {}));
        if (data[i] != '\n' && data[i] != '\r') mPartial += data[i];
    }
}

void HttpStream::work(const std::string& url, const std::string& body, const std::map<std::string, std::string>& headers) {
    const auto end = [this](const std::string& error) {
        const std::lock_guard lock(mLock);
        if (!mPartial.empty()) mLines.push_back(std::exchange(mPartial, {}));
        mError = error;
        mOver = true;
    };
    CURL* c = curl_easy_init();
    if (!c) return end("curl_easy_init failed");
    curl_slist* list = nullptr;
    for (const auto& [name, value] : headers) list = curl_slist_append(list, (name + ": " + value).c_str());
    curl_easy_setopt(c, CURLOPT_PROTOCOLS_STR, "http,https");
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 0L);        // une clé ne part jamais vers une adresse que personne n'a choisie
    curl_easy_setopt(c, CURLOPT_URL, url.c_str());
    curl_easy_setopt(c, CURLOPT_POST, 1L);
    curl_easy_setopt(c, CURLOPT_POSTFIELDS, body.c_str());
    curl_easy_setopt(c, CURLOPT_POSTFIELDSIZE_LARGE, curl_off_t(body.size()));
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 20L);
    curl_easy_setopt(c, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(c, CURLOPT_USERAGENT, "bbfx/" BBFX_VERSION_STRING);
    if (list) curl_easy_setopt(c, CURLOPT_HTTPHEADER, list);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, this);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, +[](char* data, std::size_t size, std::size_t count, void* self) {
        static_cast<HttpStream*>(self)->take(data, size * count);
        return size * count;
    });
    // Appelée sans cesse, même quand rien n'arrive : c'est par là qu'on arrête.
    curl_easy_setopt(c, CURLOPT_NOPROGRESS, 0L);
    curl_easy_setopt(c, CURLOPT_XFERINFODATA, this);
    curl_easy_setopt(c, CURLOPT_XFERINFOFUNCTION, +[](void* self, curl_off_t, curl_off_t, curl_off_t, curl_off_t) { return static_cast<HttpStream*>(self)->mStop ? 1 : 0; });
    const CURLcode result = curl_easy_perform(c);
    long status = 0;
    curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &status);
    mStatus = static_cast<int>(status);
    curl_slist_free_all(list);
    curl_easy_cleanup(c);
    end(result == CURLE_OK ? std::string() : curl_easy_strerror(result));
}

std::optional<std::string> HttpStream::line() {
    const std::lock_guard lock(mLock);
    if (mLines.empty()) return std::nullopt;
    auto out = std::move(mLines.front());
    mLines.pop_front();
    return out;
}

bool HttpStream::over() const {
    const std::lock_guard lock(mLock);
    return mOver && mLines.empty();
}

std::string HttpStream::error() const {
    const std::lock_guard lock(mLock);
    return mError;
}

} // namespace bbfx
