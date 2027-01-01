// Compose, joue et mixe les morceaux du pack : bbfx-music <dossier> [nom…]
// Écrit pour chacun le mixage, ses pistes séparées et sa partition exacte.

#include "Songs.h"

#include <chrono>
#include <cstdio>
#include <exception>
#include <string>

int main(int argc, char** argv) {
    using music::Song;
    const std::pair<const char*, Song (*)()> all[] = {
        {"ignition", music::ignition}, {"cathedrale", music::cathedrale}, {"nuee", music::nuee}, {"revival", music::revival},
#ifndef BBFX_MUSIC_LOT1
        {"neon", music::neon}, {"xray", music::xray}, {"organique", music::organique}, {"regie", music::regie}, {"facade", music::facade},
        {"vertige", music::vertige}, {"encre", music::encre}, {"lumiere", music::lumiere},
#endif
    };
    if (argc < 2) { std::fprintf(stderr, "Usage: bbfx-music <folder> [song...]\n"); return 2; }
    int done = 0;
    for (const auto& [name, compose] : all) {
        bool wanted = argc == 2 && std::string(name) != "revival";     // la version longue se demande par son nom
        for (int i = 2; i < argc; ++i) wanted |= std::string(argv[i]) == name;
        if (!wanted) continue;
        try {
            const auto start = std::chrono::steady_clock::now();
            compose().write(argv[1]);
            std::printf("  %.0f s\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count());
            ++done;
        } catch (const std::exception& e) {
            std::fprintf(stderr, "%s: %s\n", name, e.what());
            return 1;
        }
    }
    return done ? 0 : 2;
}
