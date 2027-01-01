#include "plugin/GithubReactionsFetcher.h"

#include "../studio/SettingsManager.h"
#include <chrono>

#include <nlohmann/json.hpp>

#include "network/HttpClient.h"
#include "plugin/GitHubPublisher.h"

namespace bbfx {

GithubReactionsFetcher& GithubReactionsFetcher::instance() {
    static GithubReactionsFetcher inst;
    return inst;
}

void GithubReactionsFetcher::setRepo(const std::string& ownerSlashRepo) {
    std::lock_guard<std::mutex> lk(mMtx);
    mOwnerSlashRepo = ownerSlashRepo;
}

GithubReactionsFetcher::Result
GithubReactionsFetcher::cached(int issueNumber) const {
    std::lock_guard<std::mutex> lk(mMtx);
    auto it = mCache.find(issueNumber);
    if (it == mCache.end()) return Result{};
    auto age = std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::steady_clock::now() - it->second.at).count();
    if (age > SettingsManager::instance().get().communityCacheTTL) return Result{};
    return it->second.r;
}

bool GithubReactionsFetcher::shouldAsk(int issueNumber) const {
    std::lock_guard<std::mutex> lk(mMtx);
    if (mRunning.contains(issueNumber)) return false;
    const auto it = mCache.find(issueNumber);
    return it == mCache.end() || it->second.r.valid || std::chrono::steady_clock::now() - it->second.at > std::chrono::minutes(10);
}

void GithubReactionsFetcher::injectForTests(int issueNumber, Result r) {
    std::lock_guard<std::mutex> lk(mMtx);
    mCache[issueNumber] = { r, std::chrono::steady_clock::now() };
}

void GithubReactionsFetcher::fetch(int issueNumber,
                                    std::function<void(Result)> onComplete) {
    Result cached = this->cached(issueNumber);
    if (cached.valid) {
        if (onComplete) onComplete(cached);
        return;
    }

    std::string url;
    {
        std::lock_guard<std::mutex> lk(mMtx);
        // La discussion porte les totaux ; la liste des réactions n'en donne que trente par page.
        url = GitHubPublisher::api() + "/repos/" + mOwnerSlashRepo + "/issues/" + std::to_string(issueNumber);
        mRunning.insert(issueNumber);
    }

    HttpClient::instance().get(url, [this, issueNumber, onComplete]
                                     (HttpResponse resp) mutable {
        Result r;
        if (resp.status == 200 && resp.error.empty()) {
            try {
                const auto j = nlohmann::json::parse(resp.body);
                const auto& counts = j.at("reactions");
                r.thumbsUp = counts.value("+1", 0);
                r.thumbsDown = counts.value("-1", 0);
                const int total = r.thumbsUp + r.thumbsDown;
                r.rating = total == 0 ? 0.0f : (float(r.thumbsUp) / total) * 5.0f;
                r.valid = true;
            } catch (const std::exception&) {
                // malformed body — leave r.valid=false
            }
        }
        {
            std::lock_guard<std::mutex> lk(mMtx);
            mCache[issueNumber] = { r, std::chrono::steady_clock::now() };
            mRunning.erase(issueNumber);
        }
        if (onComplete) onComplete(r);
    }, 15);
}

} // namespace bbfx
