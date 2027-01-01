#include "../core/UserPaths.h"
#include "StudioApp.h"
#include "SettingsManager.h"
#include "../platform.h"
#include "../core/Animator.h"
#include "../core/CrashDump.h"
#include "../core/Language.h"
#include "../core/PrimitiveNodes.h"
#include "../bindings/bbfx_bindings.h"
#include "bbfx_imgui_bindings.h"
#include "../plugin/PluginManager.h"
#include "../plugin/PluginValidator.h"
#include "../plugin/DeepLinkHandler.h"
#include "../plugin/GitHubPublisher.h"
#include "SettingsManager.h"
#include <ogre_lua/ogre_lua.h>

#include <sol/sol.hpp>
#include <SDL3/SDL.h>
#include <iostream>
#include <filesystem>
#include <cstdlib>

/// Un démarrage raté se lit à l'écran : personne ne regarde le terminal.
static void tellFailure(const std::string& why) {
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "BBFx",
        bbfx::trWith("BBFx could not start.\n\nCheck first that the graphics driver is up to date: BBFx needs OpenGL 3.3.\n\n{}", why).c_str(), nullptr);
}

int main(int argc, char* argv[]) {
    bool tells = !bbfx::UserPaths::isOverridden();     // ni pendant un essai, ni pour une commande sans fenêtre, ni une fois ouvert
    try {
        bbfx::UserPaths::keepErrorsInLog();
        bbfx::keepCrashDumps();
        bbfx::UserPaths::enterProgramDir();
        auto projectRoot = bbfx::UserPaths::sourceDir();

        sol::state lua;
        lua.open_libraries(sol::lib::base, sol::lib::math, sol::lib::string,
                           sol::lib::table, sol::lib::io, sol::lib::os,
                           sol::lib::package, sol::lib::coroutine, sol::lib::utf8);

        // Prepend lua/ to package.path
        std::string packagePath = lua["package"]["path"].get<std::string>();
        if (!projectRoot.empty()) {
            packagePath = (projectRoot / "lua" / "?.lua").string() + ";" + packagePath;
        }
        packagePath = std::string("lua/?.lua;") + packagePath;
        lua["package"]["path"] = packagePath;

        // Register bindings
        ogre_lua::register_all(lua);
        const bbfx::BbfxBindings bindings(lua);
        // v3.5 Lot P — ImGui widget bindings (Studio-only, headless has no
        // ImGui context). Must come before plugin scan so plugins with
        // `ui` permission see bbfx.ui.* populated.
        bbfx::registerImguiBindings(lua);

        // v3.5 Lot D: load settings first so autoEnableFromSettings() below
        // knows which plugins to turn on. StudioApp will load() again in its
        // constructor, which is idempotent.
        bbfx::SettingsManager::instance().load();
        bbfx::GitHubPublisher::protectStoredToken();

        // v3.5 Lot A: scan installed plugins so they are discoverable by
        // bbfx.plugin.list() and by the Studio panels registered later.
        // v3.5 Lot B: also register the sol::state so load/enable can run
        // init.lua inside the plugin sandbox.
        bbfx::PluginManager::instance().setLuaState(lua);
        bbfx::PluginManager::instance().scanDirectories();
        {
            const auto ids = bbfx::PluginManager::instance().listPlugins();
            std::cout << "[Studio] Plugins: found " << ids.size()
                      << " at " << bbfx::PluginManager::instance().getUserPluginsDir()
                      << std::endl;
        }

        // Create core singletons (owned here, shared via singletons)
        bbfx::Animator animator;
        bbfx::RootTimeNode timeNode;

        // Full registration: add ports to DAG graph + set listener (same as Lua addNode)
        for (auto& [name, port] : timeNode.getInputs())  animator.add(port);
        for (auto& [name, port] : timeNode.getOutputs()) animator.add(port);
        timeNode.setListener(&animator);
        animator.registerNode(&timeNode);

        // Parse arguments
        std::string initialScript;
        std::string initialDemo;
        std::string initialProject;
        std::string deepLink;
        bool playShow = false;
        bool showcase = false;
        bool forceDefault = false;
        bool forceReset = false;
        bool fullscreen = false;
        std::optional<bbfx::StudioApp::RenderRequest> render;
        const auto usage = [](const char* expected) {
            std::cerr << "[Studio] expected: " << expected << std::endl;
            return 1;
        };
        for (int i = 1; i < argc; ++i) {
            std::string arg = argv[i];
            if (arg == "--default" || arg == "--reset") {
                forceDefault = true;
                forceReset = true;
            } else if (arg == "--clear") {
                // Factory reset: delete settings + layout from disk
                auto& settings = bbfx::SettingsManager::instance();
                settings.set(bbfx::Settings{}); // defaults
                settings.save();
                std::filesystem::remove(bbfx::UserPaths::settingsFile("imgui.ini"));
                std::cout << "[Studio] --clear: factory reset (settings + layout deleted)" << std::endl;
                forceDefault = true;
            } else if (arg == "--build") {
                // Un programme ouvert ne peut pas être remplacé : c'est au lanceur de compiler.
                std::cout << "[Studio] --build belongs to the launcher: .\\bbfx-studio --build (on Linux, bash bbfx-studio --build)" << std::endl;
            } else if (arg == "--d3d11") {
                // Les programmes graphiques du Studio sont écrits pour OpenGL ; seul bbfx.exe accepte Direct3D 11.
                std::cout << "[Studio] --d3d11 is for bbfx.exe only: the Studio draws with OpenGL" << std::endl;
            } else if (arg == "--silent") {
                // Aucun son, quoi que disent les réglages : essais, export, salle qui dort.
                SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
            } else if (arg == "--render" && i + 2 < argc) {
                // --render projet fichier.mp4 [--size 1920x1080] [--fps 60] [--section nom | --bars 1-8 | --seconds 10] [--loop]
                const std::string what = argv[++i];      // un projet, ou le nom d'un show livré
                if (bbfx::StudioApp::deliveredScript(what).empty()) initialProject = bbfx::UserPaths::fromCommandLine(what);
                else initialDemo = what;        // un nom, à garder tel quel
                tells = false;
                render.emplace().target = bbfx::UserPaths::outputFromCommandLine(argv[++i]);
                SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
            } else if (render && arg == "--size" && i + 1 < argc) {
                if (std::sscanf(argv[++i], "%dx%d", &render->width, &render->height) != 2) return usage("--size 1920x1080");
            } else if (render && arg == "--fps" && i + 1 < argc) {
                if (render->fps = std::atoi(argv[++i]); render->fps < 1) return usage("--fps 60");
            } else if (render && arg == "--section" && i + 1 < argc) {
                render->section = argv[++i];
            } else if (render && arg == "--bars" && i + 1 < argc) {
                if (std::sscanf(argv[++i], "%d-%d", &render->firstBar, &render->lastBar) != 2 || render->firstBar < 1) return usage("--bars 1-8");
            } else if (render && arg == "--seconds" && i + 1 < argc) {
                if (render->seconds = std::atof(argv[++i]); render->seconds <= 0.0) return usage("--seconds 10");
            } else if (render && arg == "--loop") {
                render->loop = true;
            } else if (arg == "--fullscreen" || arg == "-f") {
                fullscreen = true;
            } else if (arg == "--demo" && i + 1 < argc) {
                // Lot AV.5 — charge directement le builder d'une démo au démarrage
                // (skip default project load). Usage : --demo demo_video_wall
                initialDemo = argv[++i];
            } else if (arg == "--show" && i + 1 < argc) {
                // Ouvre un show livré et le joue : --show ignition
                initialDemo = argv[++i];
                playShow = true;
            } else if (arg == "--showcase") {
                // Tous les shows, l'un après l'autre, sans personne : salon, vitrine, salle d'attente.
                showcase = true;
            } else if (arg == "--deep-link" && i + 1 < argc) {
                deepLink = argv[++i];
            } else if (arg.rfind("file://", 0) == 0) {
                // Un double-clic, sous certains bureaux de Linux, donne une adresse au lieu d'un chemin.
                initialProject = bbfx::UserPaths::fromFileUrl(arg);
            } else if (arg.rfind("bbfx://", 0) == 0) {
                // Browsers may pass the URL directly as the single argument.
                deepLink = arg;
            } else if ((arg == "--install" || arg == "--uninstall" ||
                         arg == "--validate-plugin" || arg == "--export-plugin" ||
                         arg == "--list-plugins")
                        /* no trailing arg needed for --list-plugins */) {
                // v3.5 Lot U — plugin CLI ops. Execute non-interactively
                // and exit with status 0 on success, 1 on failure. The
                // caller chains these before opening the GUI.
                const std::string& op = arg;
                tells = false;
                std::string target;
                if (op != "--list-plugins") {
                    if (i + 1 >= argc) {
                        std::cerr << "[Studio] " << op << " requires an argument" << std::endl;
                        return 1;
                    }
                    ++i;
                    target = op == "--uninstall" ? std::string(argv[i]) : bbfx::UserPaths::fromCommandLine(argv[i]);     // un identifiant n'est pas un chemin
                }
                bbfx::PluginManager::instance().scanDirectories();
                int rc = 0;
                if (op == "--install") {
                    std::string err;
                    auto id = bbfx::PluginManager::instance().installFromPath(target, &err);
                    if (id.empty()) {
                        std::cerr << "install failed: " << err << std::endl;
                        rc = 1;
                    } else {
                        // Ni vue 3D ni son ici : le plugin démarre avec le prochain Studio.
                        bbfx::PluginManager::instance().persistEnabled(id, true);
                        std::cout << "installed " << id << ": it starts with the Studio" << std::endl;
                    }
                } else if (op == "--uninstall") {
                    if (!bbfx::PluginManager::instance().uninstall(target)) {
                        std::cerr << "uninstall failed: " << target << std::endl;
                        rc = 1;
                    } else {
                        std::cout << "uninstalled " << target << std::endl;
                    }
                } else if (op == "--validate-plugin") {
                    auto res = bbfx::PluginValidator::validatePath(target);
                    if (!res.ok) {
                        for (auto& e : res.errors) std::cerr << "  - " << e << std::endl;
                        std::cerr << "validate failed: " << target << std::endl;
                        rc = 1;
                    } else {
                        std::cout << "valid: " << target << std::endl;
                    }
                } else if (op == "--export-plugin") {
                    std::cout << "export: interactive mode - use File > Export Plugin"
                               << std::endl;
                    rc = 0;
                } else if (op == "--list-plugins") {
                    for (const auto& id : bbfx::PluginManager::instance().listPlugins()) {
                        std::cout << id << std::endl;
                    }
                }
                return rc;
            } else if (arg == "--render") {
                return usage("--render project.bbfx-project film.mp4");
            } else if (arg == "--show" || arg == "--demo") {
                return usage("--show ignition");
            } else if (arg == "--size" || arg == "--fps" || arg == "--section" || arg == "--bars" || arg == "--seconds" || arg == "--loop") {
                return usage("--render project.bbfx-project film.mp4, then --size, --fps, --section, --bars, --seconds or --loop");
            } else if (arg[0] != '-') {
                // Un projet (double-clic dans l'explorateur) ou un script de scène.
                auto kind = std::filesystem::path(arg).extension().string();
                std::ranges::transform(kind, kind.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                const bool project = kind == ".bbfx-project";
                (project ? initialProject : initialScript) = bbfx::UserPaths::fromCommandLine(arg);
            }
        }

        // --reset: bypass saved project + layout for this session (like first launch)
        // Does NOT modify settings on disk.
        if (forceReset) {
            const auto layout = bbfx::UserPaths::settingsFile("imgui.ini");
            std::filesystem::remove(layout);
            std::cout << "[Studio] --reset: removed " << layout.string() << std::endl;
            forceDefault = true;
            std::cout << "[Studio] --reset: fresh session (default template + reset layout)" << std::endl;
        }

        if (forceDefault) {
            std::cout << "[Studio] --default: will load default template" << std::endl;
        }

        // Run the Studio application
        bbfx::StudioApp app(lua, initialScript, forceDefault, forceReset, initialDemo, initialProject);
        if (playShow) app.playAtStart();
        if (showcase) app.showcaseAtStart();
        if (fullscreen) app.setFullScreen(true);

        if (!deepLink.empty()) app.followAtStart(deepLink);

        if (render) app.renderAndQuit(*render);
        tells = false;
        app.run();
        return app.exitCode();

    } catch (const Ogre::Exception& e) {
        std::cerr << "OGRE Exception: " << e.getFullDescription() << '\n';
        if (tells) tellFailure(e.getDescription());
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << '\n';
        if (tells) tellFailure(e.what());
        return 1;
    }
}
