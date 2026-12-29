// bbfx-mcp — le pont entre un programme d'IA et BBFx, sur l'entrée et la sortie standard.
//
//   bbfx-mcp --channel <canal.json> --docs <dossier> [--conversation <identifiant>]
#include "Bridge.h"

#include <condition_variable>
#include <deque>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>

int main(int count, char** words) {
    std::ios::sync_with_stdio(false);
    bbfx::mcp::Bridge::Options options;
    for (int i = 1; i + 1 < count; i += 2) {
        const std::string name = words[i], value = words[i + 1];
        const std::filesystem::path path(std::u8string(value.begin(), value.end()));
        if (name == "--channel") options.channel = path;
        else if (name == "--docs") options.docs = path;
        else if (name == "--conversation") options.conversation = value;
    }
    if (options.channel.empty() || options.docs.empty()) {
        std::cerr << "bbfx-mcp --channel <canal.json> --docs <folder> [--conversation <id>]\n"
                     "Started by an AI program. BBFx gives the whole line: Settings > Assistant > Copy the MCP configuration.\n";
        return 2;
    }
    bbfx::mcp::Bridge bridge(options, [](const nlohmann::json& line) {
        std::cout << line.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace) << '\n' << std::flush;
    });

    std::mutex mutex;
    std::condition_variable arrived;
    std::deque<std::string> lines;
    bool ended = false;
    std::thread reader([&] {
        for (std::string line; std::getline(std::cin, line);) {
            { std::lock_guard lock(mutex); lines.push_back(std::move(line)); }
            arrived.notify_one();
        }
        { std::lock_guard lock(mutex); ended = true; }
        arrived.notify_one();
    });
    for (bool over = false; !over;) {
        std::deque<std::string> read;
        {
            std::unique_lock lock(mutex);
            // Un appel en cours se regarde de près ; le reste du temps, seule une nouvelle demande réveille le pont.
            arrived.wait_for(lock, std::chrono::milliseconds(bridge.busy() ? 5 : 500), [&] { return !lines.empty() || ended; });
            read.swap(lines);
            over = ended;
        }
        if (!read.empty()) bridge.turn();           // BBFx s'est peut-être fermé depuis la dernière demande
        for (const auto& line : read) bridge.read(line);
        bridge.turn();
    }
    reader.join();
    return 0;
}
