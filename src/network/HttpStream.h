#pragma once

#include <atomic>
#include <deque>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <thread>

namespace bbfx {

/// Une réponse lue ligne par ligne pendant qu'elle arrive, dans son propre fil : une page qui s'écrit pendant des
/// minutes ne retient ni l'image, ni les autres demandes. Elle ne suit aucun renvoi vers une autre adresse.
class HttpStream {
public:
    HttpStream(std::string url, std::string body, std::map<std::string, std::string> headers);
    ~HttpStream();
    HttpStream(const HttpStream&) = delete;
    HttpStream& operator=(const HttpStream&) = delete;

    /// La prochaine ligne arrivée. La dernière vient même sans retour à la ligne.
    std::optional<std::string> line();
    /// Fini, et toutes ses lignes lues.
    bool over() const;
    /// Code HTTP ; 0 si personne n'a répondu.
    int status() const { return mStatus; }
    /// Pourquoi la demande n'a pas abouti ; vide sinon.
    std::string error() const;
    void stop() { mStop = true; }

private:
    void work(const std::string& url, const std::string& body, const std::map<std::string, std::string>& headers);
    void take(const char* data, std::size_t size);

    mutable std::mutex mLock;
    std::deque<std::string> mLines;
    std::string mPartial, mError;
    std::atomic<int> mStatus{0};
    std::atomic<bool> mStop{false}, mOver{false};
    std::thread mThread;
};

/// Cette adresse est chiffrée, ou celle de ce PC.
bool isSafeAddress(const std::string& url);

} // namespace bbfx
