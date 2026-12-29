#pragma once

#include "../network/LineClient.h"
#include "../studio/assistant/Documentation.h"

#include <nlohmann/json.hpp>

#include <chrono>
#include <filesystem>
#include <functional>
#include <map>
#include <string>

namespace bbfx::mcp {

/// Le pont entre un programme d'IA et BBFx : il parle MCP d'un côté, la boucle locale de l'autre. Il ne tient
/// que le catalogue et la documentation ; tout le reste passe par BBFx.
class Bridge {
public:
    struct Options {
        std::filesystem::path channel;      ///< `canal.json`, écrit par BBFx tant qu'il est ouvert
        std::filesystem::path docs;         ///< dossier de la documentation
        std::string conversation;           ///< donnée par l'assistant de BBFx ; vide pour un autre programme
    };
    using Out = std::function<void(const nlohmann::json&)>;
    Bridge(Options options, Out out);

    /// Une ligne reçue du programme d'IA.
    void read(const std::string& line);
    /// Ce qu'apporte BBFx, les délais et les nouvelles d'un appel qui dure. À appeler souvent.
    void turn();
    /// Vrai tant qu'un appel attend sa réponse.
    bool busy() const { return !mCalls.empty(); }

private:
    using Clock = std::chrono::steady_clock;
    enum class Link { Off, Opening, Greeting, Ready };
    struct Asked {
        nlohmann::json id, token;           // identifiant et jeton d'avancement donnés par le programme
        std::string tool;
        nlohmann::json args;
        bool sent = false, card = false;
        Clock::time_point nextNews;
        int news = 0;
    };

    void request(const nlohmann::json& message);
    void call(const nlohmann::json& id, const nlohmann::json& params);
    void connect();
    void disconnect();
    void greet(const std::string& line);
    void receive(const std::string& line);
    void sendWaiting();
    /// Sans BBFx, la documentation répond ; le reste explique quoi faire.
    void answerAlone(const std::string& why);
    void result(const nlohmann::json& id, const std::string& text, bool good, const std::string& picture = {});
    void reply(const nlohmann::json& id, nlohmann::json result);
    void fail(const nlohmann::json& id, int code, const std::string& text);

    Options mOptions;
    Out mOut;
    assistant::Documentation mDocs;
    LineClient mClient;
    Link mLink = Link::Off;
    Clock::time_point mSince;
    std::string mKey, mName = "MCP";
    std::map<int, Asked> mCalls;
    int mNext = 1;
};

} // namespace bbfx::mcp
