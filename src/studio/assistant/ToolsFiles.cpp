#include "Tools.h"
#include "../NodeTypeRegistry.h"
#include "../OutputManager.h"
#include "../PresetLoader.h"
#include "../ResourceEnumerator.h"
#include "../SceneCode.h"
#include "../SettingsManager.h"
#include "../StudioApp.h"
#include "../SurfaceMap.h"
#include "../commands/CommandManager.h"
#include "../commands/NodeCommands.h"
#include "../nodes/LiveCameraNode.h"
#include "../nodes/SceneNode.h"
#include "../../audio/Music.h"
#include "../../core/Animator.h"
#include "../../core/KnownCode.h"
#include "../../core/Language.h"
#include "../../core/PlainText.h"
#include "../../core/PrimitiveNodes.h"
#include "../../core/Score.h"
#include "../../core/Stage.h"
#include "../../core/UserPaths.h"
#include "../../record/VideoEncoder.h"
#include "../../video/Cameras.h"
#include "../../core/LuaAnimationNode.h"

#include <SDL3/SDL.h>
#include <sol/sol.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <format>
#include <fstream>
#include <set>
#include <tuple>

namespace bbfx::assistant {

namespace fs = std::filesystem;
using nlohmann::json;

namespace {

// ── Sorties ──

struct Screen { int index = -1; std::string name; SDL_Rect at{}; bool ours = false; };

std::vector<Screen> screens(SDL_Window* window) {
    std::vector<Screen> all;
    int count = 0;
    auto* ids = SDL_GetDisplays(&count);
    const auto here = SDL_GetDisplayForWindow(window);
    for (int i = 0; ids && i < count; ++i) {
        Screen one{i, {}, {}, ids[i] == here};
        const char* name = SDL_GetDisplayName(ids[i]);
        one.name = std::to_string(i + 1) + (name ? std::string(", ") + name : std::string());
        SDL_GetDisplayBounds(ids[i], &one.at);
        all.push_back(std::move(one));
    }
    SDL_free(ids);
    return all;
}

OutputSlot& slotNamed(OutputManager& outputs, int id) {
    if (auto* slot = outputs.getSlot(id)) return *slot;
    std::vector<std::string> known;
    for (const auto& slot : outputs.getAllSlots()) known.push_back(std::to_string(slot.id));
    throw std::invalid_argument("There is no output " + std::to_string(id) + (known.empty() ? ": none is open." : "; those open: " + joined(known) + "."));
}

Outcome setOutput(const Desk& desk, const json& args) {
    auto& engine = *desk.app.getEngine();
    auto* outputs = engine.getOutputManager();
    if (!outputs) return Reply::refused("invalid", "This BBFx has no outputs.");
    const std::string action = args.at("action");
    if (action != "open" && !args.contains("output")) throw std::invalid_argument(action + ": \"output\" is missing.");
    const int id = action == "open" ? -1 : slotNamed(*outputs, args["output"]).id;
    const auto all = screens(engine.getSDLWindow());
    std::optional<Screen> screen;
    if (args.contains("screen")) {
        const int index = args["screen"].get<int>() - 1;
        if (index >= static_cast<int>(all.size())) throw std::invalid_argument("This PC has " + std::to_string(all.size()) + " screens.");
        screen = all[static_cast<std::size_t>(index)];
    }
    Request request;
    request.title = action == "open" ? std::string(tr("Open an output")) : trWith(action == "close" ? trLater("Close output {}") : trLater("Change output {}"), id);
    if (action != "close") {
        if (screen) request.lines.push_back(trWith("On screen {}", screen->name));
        if (args.contains("fullscreen")) request.lines.push_back(args["fullscreen"].get<bool>() ? tr("Fills the screen") : tr("In a window"));
        if (args.contains("picture_size")) request.lines.push_back(std::string(tr("Picture size")) + ": " + tr(PictureSize::choice(args["picture_size"]).label));
        const bool fills = args.value("fullscreen", id >= 0 && outputs->getSlot(id)->fullscreen);
        const int chosen = screen ? screen->index : id >= 0 ? outputs->getSlot(id)->monitorIndex : -1;
        const int target = std::max(chosen, 0);                 // sans écran choisi, une sortie va sur le premier (`monitorBounds`)
        if (chosen < 0 && (fills || action == "open") && target < static_cast<int>(all.size())) request.lines.push_back(trWith("On screen {}", all[static_cast<std::size_t>(target)].name));
        if (fills && std::any_of(all.begin(), all.end(), [&](const Screen& one) { return one.index == target && one.ours; })) request.lines.push_back(tr("It will cover BBFx on this screen; Escape hides it."));
        if (action == "change" && request.lines.empty()) throw std::invalid_argument("change: say what to change, screen, fullscreen or picture_size.");
    }
    request.act = [&app = desk.app, outputs, args, action, id, screen]() -> Outcome {
        if (action == "close") {
            slotNamed(*outputs, id);
            outputs->removeOutput(id);
            return Reply::done("Closed output " + std::to_string(id) + ".", trWith("closed output {}", id));
        }
        const int target = action == "open" ? outputs->addOutput(screen ? screen->at.w : 1920, screen ? screen->at.h : 1080) : slotNamed(*outputs, id).id;
        if (screen) outputs->setMonitor(target, screen->index);
        if (args.contains("fullscreen") && outputs->getSlot(target)->fullscreen != args["fullscreen"].get<bool>()) outputs->toggleFullscreen(target);
        if (args.contains("picture_size")) {
            auto settings = SettingsManager::instance().get();
            settings.pictureSize = args["picture_size"];
            SettingsManager::instance().set(settings);
            SettingsManager::instance().save();
        }
        // La fenêtre naît à la première image.
        return Later([outputs, target, action, frames = 0]() mutable -> std::optional<Reply> {
            if (++frames < 5) return std::nullopt;
            const auto* open = outputs->getSlot(target);
            if (!open) return Reply::refused("invalid", "This output is closed already.");
            const auto& slot = *open;
            return Reply::done(std::format("Done. Output {}: {} x {}, {}{}.", target, slot.width, slot.height, slot.monitorIndex >= 0 ? "screen " + std::to_string(slot.monitorIndex + 1) : std::string("no screen chosen"),
                                           slot.fullscreen ? ", fills the screen" : ", in a window"),
                               trWith(action == "open" ? trLater("opened output {}") : trLater("changed output {}"), target));
        });
    };
    return request;
}

Outcome liveCamera(const Desk& desk, const json& args) {
    auto& cameras = Cameras::instance();
    auto& consent = desk.app.getCameraConsent();
    if (!args.at("on").get<bool>()) {
        consent.answer(false);
        return Reply::done("The camera is off. A film plays in its place.", tr("turned the camera off"));
    }
    if (cameras.isAllowed()) return Reply::done(cameras.isOn() ? "The camera is already on: " + cameras.namesOn() + "." : "The camera is already allowed, but none answers.");
    const auto found = cameras.list();
    if (cameras.isListed() && found.empty()) return Reply::refused("invalid", "This PC has no camera. A LiveCameraNode plays a film in its place.");
    std::vector<std::string> names;
    for (const auto& one : found) names.push_back(one.name);
    Request request;
    request.title = tr("Turn the camera on");
    if (!names.empty()) request.lines.push_back(trWith("Cameras of this PC: {}", joined(names)));
    request.lines.push_back(tr("What it films goes into the picture, and to the screens and programs that receive it."));
    request.lines.push_back(tr("Each photo that the assistant takes will ask you first."));
    request.accept = tr("Turn it on");
    request.act = [&consent]() -> Outcome {
        consent.answer(true);
        // La caméra s'ouvre dans son propre fil ; certaines mettent plusieurs secondes.
        return Later([since = std::chrono::steady_clock::now()]() -> std::optional<Reply> {
            const auto& cameras = Cameras::instance();
            const bool wanted = !Animator::instance()->nodesOf<LiveCameraNode>().empty();
            if (wanted && !LiveCameraNode::isAnyLive() && std::chrono::steady_clock::now() - since < std::chrono::seconds(6)) return std::nullopt;
            return Reply::done(!wanted ? "The camera is allowed for this project: a LiveCameraNode will show it. Each photo you ask for then needs the user's approval."
                               : LiveCameraNode::isAnyLive() ? "The camera is on: " + cameras.namesOn() + ". Each photo you ask for with picture now needs the user's approval."
                                                             : "The camera is allowed for this project, but none answers: a film plays in its place.", tr("turned the camera on"));
        });
    };
    return request;
}

Outcome setZone(const Desk& desk, const json& args) {
    auto* outputs = desk.app.getEngine()->getOutputManager();
    auto* map = desk.app.getSurfaceMap();
    if (!outputs || !map) return Reply::refused("invalid", "This BBFx has no outputs.");
    const int id = slotNamed(*outputs, args.at("output")).id;
    const float x = args.at("x"), y = args.at("y"), width = args.at("width"), height = args.at("height");
    if (x + width > 1.0001f || y + height > 1.0001f) throw std::invalid_argument("The zone goes past the picture: x + width and y + height must stay within 1.");
    const auto percent = [](float part) { return shortNumber(std::round(part * 1000.0f) / 10.0f) + " %"; };
    Request request;
    request.title = trWith("Give output {} a part of the picture", id);
    request.lines = {trWith("From the left: {}", percent(x)), trWith("From the top: {}", percent(y)), trWith("Width: {}", percent(width)), trWith("Height: {}", percent(height))};
    if (const auto* shown = map->getZone(outputs->getSlot(id)->zoneId); shown && shown->customCamera)
        request.lines.push_back(tr("It will show the picture of the project again, not the one of its own camera."));
    request.act = [outputs, map, args, id, x, y, width, height]() -> Outcome {
        const auto title = trWith("Give output {} a part of the picture", id);
        int at = slotNamed(*outputs, id).zoneId;
        if (const auto* zone = map->getZone(at)) {
            auto wanted = *zone;
            wanted.x = x, wanted.y = y, wanted.width = width, wanted.height = height;
            wanted.customCamera = false;                        // une partie de l'image commune, et non sa propre caméra
            if (args.contains("name")) wanted.name = args["name"];
            const auto put = [map](const Zone& from) {
                return [map, from] {
                    if (auto* one = map->getZone(from.id))
                        std::tie(one->name, one->x, one->y, one->width, one->height, one->customCamera) = std::tie(from.name, from.x, from.y, from.width, from.height, from.customCamera);
                };
            };
            CommandManager::instance().execute(std::make_unique<LambdaCommand>(title, put(wanted), put(*zone)));
        } else {
            const auto made = std::make_shared<int>(-1);
            const std::string name = args.value("name", std::string());
            CommandManager::instance().execute(std::make_unique<LambdaCommand>(title,
                [=] {
                    if (!outputs->getSlot(id)) return;          // sortie fermée depuis
                    *made = map->addZone(name, x, y, width, height);
                    outputs->assignZone(*made, id);
                },
                [=] { outputs->removeZone(*made); }));
            at = *made;
        }
        const auto* zone = map->getZone(at);
        return Reply::done("Done: output " + std::to_string(id) + " shows zone " + std::to_string(zone->id) + ", \"" + zone->name + "\".", trWith("changed output {}", id));
    };
    return request;
}

// ── Projets ──

std::string nameOf(const fs::path& file) { return file.stem().string(); }

/// Ce que `open_project` ouvre, une fois trouvé.
struct Opening { std::string title; std::function<bool()> open; };     // rend faux quand rien ne s'est ouvert

Opening openingOf(StudioApp& app, sol::state& lua, const std::string& kind, const std::string& name) {
    if (kind == "new") return {tr("Start an empty project"), [&app] { app.newProject(); return true; }};
    if (name.empty()) throw std::invalid_argument(kind + ": \"name\" is missing.");
    if (kind == "recent") {
        std::vector<std::string> known;
        for (const auto& path : SettingsManager::instance().get().recentProjects) {
            std::error_code ec;
            if (!fs::exists(path, ec)) continue;
            if (path == name || nameOf(path) == name || fs::path(path).filename().string() == name) return {trWith("Open the project {}", nameOf(path)), [&app, path] { return app.loadProject(path); }};
            known.push_back(nameOf(path));
        }
        throw std::invalid_argument(unknownName("No recent project is called", name, known));
    }
    const auto in = [&](const std::vector<std::string>& known, const std::string& what) {
        if (std::find(known.begin(), known.end(), name) == known.end()) throw std::invalid_argument(unknownName("No " + what + " is called", name, known));
    };
    if (kind == "template") {
        in(ResourceEnumerator::listTemplates(), "template");
        return {trWith("Open the template {}", name), [&app, name] { app.openTemplate(name); return true; }};
    }
    if (kind == "example") {
        in(ResourceEnumerator::listDemos(), "example");
        return {trWith("Open the example {}", name), [&app, name] { app.openDemo(name); return true; }};
    }
    auto& contents = app.getShowRoom().getGallery().getContents();
    while (contents.readNext(lua)) {}
    const auto sort = kind == "show" ? Content::Kind::Show : Content::Kind::Scene;
    std::vector<std::string> known;
    for (const auto* one : contents.of(sort)) known.push_back(one->key);
    in(known, kind);
    const auto title = contents.find(sort, name)->title;
    if (kind == "show") return {trWith("Open the show {}", title), [&app, name] { app.openShow(name); return true; }};
    return {trWith("Start a project with the scene {}", title), [&app, &lua, name] {
        app.newProject();
        PresetLoader::load(PresetLoader::reserve(name), lua);
        return true;
    }};
}

Outcome openProject(const Desk& desk, const json& args) {
    const auto opening = openingOf(desk.app, desk.lua, args.at("kind"), args.value("name", std::string()));
    Request request;
    request.title = opening.title;
    request.lines.push_back(tr("It replaces the project now open."));
    if (desk.app.isModified()) request.lines.push_back(tr("BBFx will first ask what to do with your unsaved changes."));
    request.act = [&app = desk.app, opening]() -> Outcome {
        auto opened = std::make_shared<std::optional<bool>>();
        app.leaveProject([opened, open = opening.open] { *opened = open(); });
        return Later([&app, opened, title = opening.title, frames = 0]() mutable -> std::optional<Reply> {
            if (!opened->has_value()) {
                if (app.isAskingToLeave() || ++frames < 3) return std::nullopt;
                return Reply::refused("refused", "The user kept the project that was open.");
            }
            if (!**opened) return Reply::refused("invalid", "This project cannot be opened; BBFx has told the user why. The project that was open is still there.");
            if (++frames < 15 || app.isAskingAboutCode()) return std::nullopt;      // le contenu se pose en quelques images
            std::string text = "Done. The project now holds " + std::to_string(Animator::instance()->getVisibleNodeNames().size()) + " nodes; state tells more.";
            if (const auto& problems = app.loadProblems(); !problems.empty()) text += "\nWhat could not be restored: " + joined(problems, "; ") + ".";
            if (const auto held = app.heldCode(); !held.empty()) text += "\n" + std::to_string(held.size()) + " nodes hold Lua code that the user has not allowed: it does not run.";
            return Reply::done(text, title);
        });
    };
    return request;
}

/// Un nom de fichier, jamais un chemin.
std::string fileName(const std::string& asked) {
    std::string name;
    for (const char c : asked)
        if (static_cast<unsigned char>(c) >= 32 && std::string_view("<>:\"/\\|?*").find(c) == std::string_view::npos) name += c;
    while (!name.empty() && (name.back() == ' ' || name.back() == '.')) name.pop_back();
    name.erase(0, name.find_first_not_of(" ."));
    if (name.empty()) throw std::invalid_argument("\"" + asked + "\" is not a possible file name.");
    return name;
}

fs::path pathOf(const std::string& text) { return fs::path(reinterpret_cast<const char8_t*>(text.c_str())); }
std::string textOf(const fs::path& path) {
    const auto text = path.u8string();
    return {reinterpret_cast<const char*>(text.data()), text.size()};
}

Outcome saveProject(const Desk& desk, const json& args) {
    auto& app = desk.app;
    static const std::string kExtension = ".bbfx-project";
    std::string path = app.getProjectPath();
    if (args.contains("name")) {
        auto name = fileName(args["name"]);
        if (name.ends_with(kExtension)) name.resize(name.size() - kExtension.size());
        const auto file = UserPaths::documentsDir("projects") / pathOf(name + kExtension);
        std::error_code ec;
        if (fs::exists(file, ec) && !fs::equivalent(file, fs::path(path), ec)) return Reply::refused("invalid", "A project is already called \"" + name + "\" there: choose another name.");
        path = file.string();
    } else if (path.empty()) {
        return Reply::refused("invalid", "This project was never saved: give it a name.");
    }
    Request request;
    request.title = tr("Save the project");
    request.lines.push_back(path);
    request.act = [&app, path]() -> Outcome {
        if (!app.saveProject(path)) return Reply::refused("invalid", "The file could not be written; BBFx has told the user why.");
        return Reply::done("Saved: " + path, tr("saved the project"));
    };
    return request;
}

Outcome exportFilm(const Desk& desk, const json& args) {
    auto& exporter = desk.app.getExporter();
    if (exporter.isExporting()) return Reply::refused("busy", "A film is already being exported.");
    if (VideoEncoder::findFFmpeg().empty()) return Reply::refused("invalid", std::string("FFmpeg is missing on this PC, and videos need it. The menu ") + tr("File") + " > " + tr("Export...") + " still writes PNG pictures and a sound file.");
    if (auto& music = Music::instance(); music.isLoading()) return Reply::refused("busy", "The track is still being read: try again in a few seconds.");
    ShowExporter::Job job;
    const auto& size = PictureSize::choice(args.value("size", std::string("1080p")));
    job.width = static_cast<int>(size.width), job.height = static_cast<int>(size.height), job.fps = args.value("fps", 60);
    const auto& score = Score::instance();
    if (args.contains("section")) {
        const int index = score.find(args["section"]);
        std::vector<std::string> known;
        for (const auto& one : score.sections) known.push_back(one.name);
        if (index < 0) throw std::invalid_argument(unknownName("No section is called", args["section"], known));
        job.from = score.sections[static_cast<std::size_t>(index)].start();
        job.to = job.from + score.sections[static_cast<std::size_t>(index)].length();
    } else {
        job.from = (args.value("from_bar", 1.0) - 1.0) * Score::kBeatsPerBar;
        job.to = args.contains("to_bar") ? args["to_bar"].get<double>() * Score::kBeatsPerBar : ExportDialog::showEnd();
        if (job.to <= job.from)
            throw std::invalid_argument(args.contains("to_bar") ? std::string("to_bar comes before from_bar.")
                                        : job.to > 0.0          ? std::format("The show ends at bar {}: from_bar is after it.", static_cast<int>(std::ceil(job.to / Score::kBeatsPerBar)))
                                                                : std::string("This project has neither score nor track, so no end: give to_bar."));
    }
    const auto folder = UserPaths::documentsDir("exports");
    auto file = args.contains("name") ? folder / pathOf(fileName(args["name"]) + ".mp4") : UserPaths::datedFile(folder, ".mp4");
    std::error_code ec;
    for (int i = 2; fs::exists(file, ec); ++i) file = folder / pathOf(fileName(args["name"]) + " " + std::to_string(i) + ".mp4");
    job.target = file.string();
    const double seconds = (job.to - job.from) * 60.0 / RootTimeNode::instance()->getBPM();
    Request request;
    request.title = tr("Export the show as a video");
    request.lines = {textOf(file), trWith("{} x {}, {} images per second", job.width, job.height, job.fps),
                     trWith("From bar {} to bar {}, {} seconds", static_cast<int>(job.from / Score::kBeatsPerBar) + 1, static_cast<int>(std::ceil(job.to / Score::kBeatsPerBar)), static_cast<int>(std::lround(seconds)))};
    request.act = [&app = desk.app, job]() -> Outcome {
        auto& worker = app.getExporter();
        if (!worker.start(*app.getEngine(), job)) return Reply::refused("invalid", "The export cannot start: " + worker.getError());
        app.getExportDialog().follow();
        return Reply::done("The export has started: " + std::to_string(worker.getTotal()) + " images to compute, into " + job.target + ". Nothing can change in the project until it ends; state tells where it is.", tr("started the export"));
    };
    return request;
}

// ── Code ──

std::string shownScene() {
    const auto& shown = Stages::instance().getMix().to;
    return shown ? shown->getName() : std::string();
}

/// Une faute d'écriture se voit avant de demander quoi que ce soit.
void checkLua(sol::state& lua, const std::string& code, const std::string& name) {
    const auto chunk = lua.load("return function(node)\n" + code + "\nend", "=" + name);
    if (chunk.valid()) return;
    const sol::error error = chunk;
    throw std::invalid_argument(std::string("This code does not read: ") + error.what());
}

Outcome writeScript(const Desk& desk, const json& args) {
    const std::string name = args.at("node"), code = args.at("code");
    auto* animator = Animator::instance();
    const auto* known = Animator::isInternal(name) ? nullptr : animator->getRegisteredNode(name);
    if (name.empty() || Animator::isInternal(name)) throw std::invalid_argument("\"" + name + "\" is not a possible name.");
    if (known && known->getTypeName() != "LuaAnimationNode") throw std::invalid_argument("\"" + name + "\" is a " + known->getTypeName() + ": only a LuaAnimationNode holds code that can be written.");
    checkLua(desk.lua, code, name);
    Request request;
    request.title = trWith(known ? trLater("Change the Lua code of {}") : trLater("Create {}, a node with this Lua code"), name);
    request.lines.push_back(tr("This code runs with your rights: it could read, change and delete your files. Read it before you accept."));
    request.note = args.at("about");
    request.code = code;
    request.accept = tr("Accept this code");
    request.act = [&lua = desk.lua, name, code]() -> Outcome {
        auto* all = Animator::instance();
        auto* node = dynamic_cast<LuaAnimationNode*>(all->getRegisteredNode(name));
        if (!node && all->getRegisteredNode(name)) return Reply::refused("invalid", "Another node has taken the name \"" + name + "\" meanwhile.");
        KnownCode::instance().learn(code);
        KnownCode::instance().keep();
        if (node) {
            const auto target = [name] { return dynamic_cast<LuaAnimationNode*>(Animator::instance()->getRegisteredNode(name)); };
            CommandManager::instance().execute(std::make_unique<LambdaCommand>(trWith("Edit code of '{}'", name),
                [&lua, target, code] { if (auto* one = target()) one->setSource(lua, code); },
                // L'accord vaut pour le nouveau code seulement : l'ancien revient tel qu'il était, retenu s'il l'était.
                [target, before = node->getCode()] { if (auto* one = target()) one->restoreCode(before); }));
        } else {
            CommandManager::instance().execute(std::make_unique<CreateNodeCommand>("LuaAnimationNode", name, lua, json{{"source", code}, {"scene", shownScene()}}));
        }
        return Later([name, frames = 0]() mutable -> std::optional<Reply> {
            if (++frames < 5) return std::nullopt;
            const auto* made = Animator::instance()->getRegisteredNode(name);
            if (!made) return Reply::refused("invalid", "The node could not be created; the Console says why.");
            if (!made->getErrorText().empty()) return Reply::done("The code is in place, but it fails: " + made->getErrorText() + "\nCorrect it and call write_script again.", trWith("wrote the code of {}", name));
            std::vector<std::string> inputs, outputs;
            for (const auto& [port, one] : made->getInputs()) inputs.push_back(port);
            for (const auto& [port, one] : made->getOutputs()) outputs.push_back(port + " = " + shortNumber(one->getValue()));
            return Reply::done("The code runs. Inputs: " + joined(inputs) + ". Outputs now: " + joined(outputs) + ".", trWith("wrote the code of {}", name));
        });
    };
    return request;
}

/// Un nom de fichier simple, tiré d'un titre : « Marée d'encre » donne « maree_d_encre ».
std::string keyOf(const std::string& title) {
    std::string key;
    for (const unsigned char c : withoutAccents(title)) {
        if (std::isalnum(c) && c < 128) key += static_cast<char>(std::tolower(c));
        else if (!key.empty() && key.back() != '_') key += '_';
    }
    while (!key.empty() && key.back() == '_') key.pop_back();
    if (key.empty()) throw std::invalid_argument("\"" + title + "\" is not a possible title: use letters or digits.");
    return key;
}

/// Les nœuds d'une scène écrite existent-ils, et ses liens vont-ils quelque part ?
void checkScene(const json& scene) {
    std::map<std::string, std::string> types;
    for (const auto& node : scene["nodes"]) {
        const std::string type = node["type"];
        if (!NodeTypeRegistry::instance().getType(type)) throw std::invalid_argument(unknownName("No node type is called", type, NodeTypeRegistry::instance().getTypeNames()));
        types[node["name"]] = type;
    }
    if (std::none_of(types.begin(), types.end(), [](const auto& one) { return one.second == "SceneNode"; })) throw std::invalid_argument("This code gives no scene: start it with local st, stage = require(\"show\").stage(\"Title\", { … }).");
}

Outcome writeScene(const Desk& desk, const json& args) {
    const std::string title = args.at("name"), code = args.at("code");
    auto key = keyOf(title);
    json scene;
    try { scene = SceneCode::read(code, key); }
    catch (const std::exception& e) { return Reply::refused("invalid", std::string("This scene does not read: ") + e.what()); }
    checkScene(scene);
    // Le nom d'un contenu livré, ou d'un preset de l'utilisateur, reste le sien.
    const auto mine = SceneCode::list();
    const bool replaces = std::find(mine.begin(), mine.end(), key) != mine.end();
    if (!replaces)
        while (!ResourceEnumerator::presetFile(key).empty() && fs::exists(ResourceEnumerator::presetFile(key))) key += "_2";
    Request request;
    request.title = trWith(replaces ? trLater("Replace your scene {}") : trLater("Add the scene {} to the gallery"), title);
    request.lines = {textOf(SceneCode::file(key)), trCounted(static_cast<long long>(scene["nodes"].size()), "%d node", "%d nodes")};
    request.note = args.at("about");
    request.code = code;
    request.accept = tr("Accept this code");
    std::vector<std::string> inside;
    for (const auto& node : scene["nodes"])
        for (const char* from : {"settings", "state"})
            if (node.contains(from) && node[from].is_object() && node[from].contains("source") && node[from]["source"].is_string()) inside.push_back(node[from]["source"]);
    // Une scène peut assembler ce texte par morceaux : la carte montre alors aussi ce qui en sort, donc ce qui tournera.
    for (const auto& source : inside)
        if (code.find(source) == std::string::npos) request.code += std::string("\n\n-- ") + tr("What this scene gives to a Lua node:") + "\n" + source;
    if (!inside.empty()) request.lines.push_back(tr("It holds Lua nodes, whose code runs with your rights: it could read, change and delete your files. Read it before you accept."));
    request.act = [&app = desk.app, key, code, title, inside, replaces]() -> Outcome {
        const auto file = SceneCode::file(key), draft = fs::path(file.string() + ".new");
        {
            std::ofstream out(draft, std::ios::binary | std::ios::trunc);
            out << code;
            out.close();
            if (!out) return Reply::refused("invalid", "The file could not be written: " + textOf(file));
        }
        UserPaths::putInPlace(draft, file);
        for (const auto& source : inside) KnownCode::instance().learn(source);
        KnownCode::instance().keep();
        app.getShowRoom().getGallery().getContents().refresh();
        app.getPresetBrowserPanel()->forget(key);
        return Reply::done(std::string(replaces ? "Replaced" : "Added") + " the scene \"" + key + "\", in the gallery with the user's own scenes. To see it in this project: add_content, kind \"scene\", name \"" + key + "\"; its answer tells about any setting BBFx does not know.",
                           trWith("wrote the scene {}", title));
    };
    return request;
}

} // namespace

void addFiling(Works& works) {
    works["set_output"] = {setOutput, {}};
    works["live_camera"] = {liveCamera, {}};
    works["set_zone"] = {setZone, {}};
    works["open_project"] = {openProject, {}};
    works["save_project"] = {saveProject, {}};
    works["export_film"] = {exportFilm, {}};
    works["write_script"] = {writeScript, {}};
    works["write_scene"] = {writeScene, {}};
}

} // namespace bbfx::assistant
