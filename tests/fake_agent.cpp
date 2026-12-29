// Un faux Claude Code et un faux Codex, pour essayer l'assistant sans abonnement ni Internet.
//
// Il répond aux mêmes commandes que les vrais, écrit les mêmes lignes et passe par la même boucle locale. Ce qu'il joue
// est dans le fichier nommé par BBFX_FAKE_AGENT ; ce qu'il a reçu est écrit à côté, dans « <fichier>.heard ».
// Il est Codex quand son nom contient « codex ».
#include "../src/mcp/Bridge.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace fs = std::filesystem;
using nlohmann::json;
using namespace std::chrono_literals;

static fs::path pathOf(const std::string& text) { return fs::path(std::u8string(text.begin(), text.end())); }
static std::string textOf(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), {});
}
/// Une valeur de réglage de Codex : du TOML, dont les textes sont entre apostrophes et sans échappement.
static json tomlOf(std::string text) {
    std::string out;
    for (const char c : text) out += c == '\'' ? std::string("\"") : c == '\\' ? std::string("\\\\") : std::string(1, c);
    return json::parse(out, nullptr, false);
}
static void say(const json& line) { std::cout << line.dump() << '\n' << std::flush; }

/// Demande un outil par la boucle locale et attend sa réponse.
static std::string useTool(bbfx::mcp::Bridge& bridge, std::vector<json>& out, const std::string& name, const json& args) {
    static int id = 100;
    const int mine = ++id;
    bridge.read(json{{"jsonrpc", "2.0"}, {"id", mine}, {"method", "tools/call"}, {"params", {{"name", name}, {"arguments", args}}}}.dump());
    for (const auto until = std::chrono::steady_clock::now() + 60s; std::chrono::steady_clock::now() < until; std::this_thread::sleep_for(5ms)) {
        bridge.turn();
        for (const auto& line : out)
            if (line.contains("id") && line["id"] == mine && line.contains("result")) {
                std::string text;
                for (const auto& part : line["result"]["content"]) text += part.value("type", "") == "text" ? part.value("text", "") : "[picture]";
                return (line["result"].value("isError", false) ? "refused: " : "") + text;
            }
    }
    return "no answer";
}

int main(int count, char** words) {
#ifdef _WIN32
    _setmode(_fileno(stdin), _O_BINARY);
#endif
    const std::vector<std::string> args(words + 1, words + count);
    const bool codex = fs::path(words[0]).filename().string().find("codex") != std::string::npos;
    const auto has = [&](const std::string& one) { return std::find(args.begin(), args.end(), one) != args.end(); };
    const auto after = [&](const std::string& one) {
        const auto at = std::find(args.begin(), args.end(), one);
        return at == args.end() || at + 1 == args.end() ? std::string() : *(at + 1);
    };
    // Le petit-fils : il écrit qu'il vit, jusqu'à ce qu'on l'arrête.
    if (const auto file = after("--beat"); !file.empty()) {
        for (int i = 0; i < 1200; ++i) {
            std::ofstream(pathOf(file)) << i;
            std::this_thread::sleep_for(100ms);
        }
        return 0;
    }
    const char* named = std::getenv("BBFX_FAKE_AGENT");
    const fs::path file = named ? pathOf(named) : fs::path();
    const auto play = json::parse(textOf(file), nullptr, false);
    const auto told = [&](const char* name) { return play.is_object() ? play.value(name, std::string()) : std::string(); };

    if (has("--version")) {
        std::cout << (codex ? "codex-cli 9.9.9" : "9.9.9 (Claude Code)") << '\n';
        return 0;
    }
    if (codex && has("login")) {
        std::cerr << (told("mode") == "logout" ? "Not logged in" : "Logged in using ChatGPT") << '\n';
        return 0;
    }
    if (codex && has("features")) {
        if (told("mode") == "silent") std::this_thread::sleep_for(6s);          // un PC surchargé
        if (told("mode") != "features") std::cout << "shell_tool  stable  true\nunified_exec  experimental  false\nweb_search  stable  true\napps  experimental  true\n";
        return 0;
    }
    if (!codex && has("auth")) {
        std::cout << (told("mode") == "logout" ? R"({"loggedIn": false})" : R"({"loggedIn": true, "authMethod": "claude.ai"})") << '\n';
        return 0;
    }

    // Une question.
    const std::string asked(std::istreambuf_iterator<char>(std::cin), {});
    json heard{{"args", args}, {"input", asked}, {"folder", fs::current_path().generic_string()}, {"files", json::array()}, {"keys", json::array()}};
    for (const auto& one : fs::directory_iterator(fs::current_path())) heard["files"].push_back(one.path().filename().string());
    for (const char* key : {"ANTHROPIC_API_KEY", "ANTHROPIC_AUTH_TOKEN", "OPENAI_API_KEY", "CODEX_API_KEY"})
        if (std::getenv(key)) heard["keys"].push_back(key);
    bbfx::mcp::Bridge::Options options;
    json bridge;
    if (codex) {
        heard["guide"] = textOf("AGENTS.md");
        for (std::size_t i = 0; i + 1 < args.size(); ++i) {
            if (args[i] != "-c") continue;
            if (const std::string mark = "mcp_servers.bbfx.args="; args[i + 1].starts_with(mark)) bridge["args"] = tomlOf(args[i + 1].substr(mark.size()));
            if (const std::string mark = "mcp_servers.bbfx.command="; args[i + 1].starts_with(mark)) bridge["command"] = tomlOf(args[i + 1].substr(mark.size()));
        }
    } else {
        heard["guide"] = textOf(pathOf(after("--system-prompt-file")));
        bridge = json::parse(textOf(pathOf(after("--mcp-config"))), nullptr, false)["mcpServers"]["bbfx"];
    }
    heard["bridge"] = bridge["command"].is_string() && fs::is_regular_file(pathOf(bridge["command"].get<std::string>()));
    for (std::size_t i = 0; i + 1 < bridge["args"].size(); i += 2) {
        const auto name = bridge["args"][i].get<std::string>(), value = bridge["args"][i + 1].get<std::string>();
        if (name == "--channel") options.channel = pathOf(value);
        else if (name == "--docs") options.docs = pathOf(value);
        else if (name == "--conversation") options.conversation = value;
    }
    const auto note = [&] { std::ofstream(fs::path(file) += ".heard", std::ios::binary) << heard.dump(1); };
    note();

    const auto session = std::string("session-") + (codex ? "codex" : "claude");
    if (codex) say({{"type", "thread.started"}, {"thread_id", session}});
    else say({{"type", "system"}, {"subtype", "init"}, {"session_id", session}});
    const auto fail = [&](const std::string& why) {
        if (codex) say({{"type", "turn.failed"}, {"error", {{"message", why}}}});
        else say({{"type", "result"}, {"subtype", "success"}, {"is_error", true}, {"result", why}, {"session_id", session}});
        return 1;
    };
    const auto mode = told("mode");
    if (mode == "quota") return fail(codex ? "You've hit your usage limit. Try again later." : "Claude AI usage limit reached|1767000000");
    if (mode == "logout") return fail(codex ? "401 Unauthorized" : "Not logged in. Please run /login");
    if (mode == "offline") return fail(codex ? "stream disconnected before completion: error sending request, network unreachable" : "API Error: Connection error.");
    if (mode == "model") return fail(codex ? "The 'x' model is not supported when using Codex with a ChatGPT account." : "model not found: x");
    if (mode == "crash") {
        std::cerr << "something broke\n";
        return 3;
    }
    std::vector<json> out;
    bbfx::mcp::Bridge link(options, [&out](const json& line) { out.push_back(line); });
    link.read(json{{"jsonrpc", "2.0"}, {"id", 1}, {"method", "initialize"}, {"params", {{"protocolVersion", "2025-06-18"}, {"clientInfo", {{"name", "fake"}, {"version", "1"}}}, {"capabilities", json::object()}}}}.dump());
    link.read(json{{"jsonrpc", "2.0"}, {"method", "notifications/initialized"}}.dump());
    if (mode == "slow") {
        // Une réponse sans fin, et un programme lancé par ce programme : tous deux doivent s'arrêter ensemble.
        const auto self = fs::absolute(words[0]).string(), beat = (fs::path(file) += ".beat").string();
#ifdef _WIN32
        const auto line = "\"\"" + self + "\" --beat \"" + beat + "\"\"";
#else
        const auto line = "\"" + self + "\" --beat \"" + beat + "\"";
#endif
        std::thread([line] { std::exit(std::system(line.c_str())); }).detach();
    }
    long long index = 0;
    json tools = play.is_object() ? play.value("tools", json::array()) : json::array();
    for (const auto& one : tools) {
        const bool given = one.contains("args") && one["args"].is_object();        // une table Lua vide devient une liste
        const auto reply = useTool(link, out, one.value("name", ""), given ? one["args"] : json::object());
        heard["replies"].push_back(reply);
        note();
    }
    const auto text = told("say").empty() ? std::string("Le graphe est lu.") : told("say");
    if (codex) say({{"type", "item.completed"}, {"item", {{"id", "item_1"}, {"type", "agent_message"}, {"text", text}}}});
    else {
        say({{"type", "stream_event"}, {"event", {{"type", "content_block_start"}, {"index", index}, {"content_block", {{"type", "text"}, {"text", ""}}}}}});
        for (std::size_t at = 0; at < text.size();) {
            std::size_t size = std::min<std::size_t>(12, text.size() - at);
            while (at + size < text.size() && (static_cast<unsigned char>(text[at + size]) & 0xC0) == 0x80) ++size;
            say({{"type", "stream_event"}, {"event", {{"type", "content_block_delta"}, {"index", index}, {"delta", {{"type", "text_delta"}, {"text", text.substr(at, size)}}}}}});
            std::this_thread::sleep_for(15ms);
            at += size;
        }
    }
    if (mode == "slow") std::this_thread::sleep_for(120s);
    if (codex) say({{"type", "turn.completed"}, {"usage", {{"input_tokens", 200}, {"output_tokens", 30}}}});
    else say({{"type", "result"}, {"subtype", "success"}, {"is_error", false}, {"result", text}, {"session_id", session}, {"usage", {{"input_tokens", 200}, {"output_tokens", 30}}}});
    return 0;
}
