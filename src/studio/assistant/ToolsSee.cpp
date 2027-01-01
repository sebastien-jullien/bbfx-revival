#include "Tools.h"
#include "../LearnBindingManager.h"
#include "../OutputManager.h"
#include "../StudioApp.h"
#include "../SurfaceMap.h"
#include "../../audio/Music.h"
#include "../../audio/Sound.h"
#include "../../core/Animator.h"
#include "../../core/Language.h"
#include "../../core/Meter.h"
#include "../../core/PlainText.h"
#include "../../core/Preload.h"
#include "../../core/PrimitiveNodes.h"
#include "../../core/Score.h"
#include "../../core/Stage.h"
#include "../../core/Transport.h"
#include "../../input/InputManager.h"
#include "../../midi/MidiDeviceManager.h"
#include "../../midi/MidiLearnManager.h"
#include "../../plugin/PluginManager.h"
#include "../PictureSize.h"
#include "../SettingsManager.h"
#include "../nodes/MissingNode.h"
#include "../nodes/SceneObjectNode.h"
#include "../project/NodeState.h"
#include "../../core/LuaAnimationNode.h"

#include <SDL3/SDL.h>
#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <format>
#include <set>

namespace bbfx::assistant {

using nlohmann::json;
using Clock = std::chrono::steady_clock;

namespace {

double secondsSince(Clock::time_point since) { return std::chrono::duration<double>(Clock::now() - since).count(); }

std::string sceneOf(const AnimationNode& node) { return node.getStage() ? node.getStage()->getName() : std::string(); }

std::vector<std::string> sceneNames() {
    std::vector<std::string> names;
    for (const auto& name : Animator::instance()->getVisibleNodeNames())
        if (const auto* node = Animator::instance()->getRegisteredNode(name); node && node->getTypeName() == "SceneNode") names.push_back(name);
    return names;
}

std::string clockText(double seconds) {
    const int whole = std::max(0, static_cast<int>(seconds));
    return std::format("{}:{:02d}", whole / 60, whole % 60);
}

// ── État ──

} // namespace

std::vector<Problem> findProblems(StudioApp& app) {
    std::vector<Problem> found;
    auto& animator = *Animator::instance();
    for (const auto& name : animator.getVisibleNodeNames()) {
        const auto* node = animator.getRegisteredNode(name);
        if (!node) continue;
        if (const auto* missing = dynamic_cast<const MissingNode*>(node)) {
            found.push_back({"\"" + name + "\" is a " + missing->getWantedType() + ", a type this BBFx does not know", "a plugin that is stopped or not installed brings this type: see the Plugin Manager"});
            continue;
        }
        if (!node->getErrorText().empty()) found.push_back({"\"" + name + "\" (" + node->getTypeName() + ") is in error: " + node->getErrorText(), "read it with node, then correct the setting it names"});
        for (const auto& what : missingResources(*node)) found.push_back({"\"" + name + "\": " + what, "choose another one with find_content, then set"});
        if (const auto* code = dynamic_cast<const LuaAnimationNode*>(node); code && code->isHeld())
            found.push_back({"the Lua code of \"" + name + "\" does not run: it was never allowed on this PC", "only the user can allow it, in the Inspector"});
    }
    for (const auto& what : app.loadProblems()) found.push_back({"when the project was opened: " + what, "replace what is missing, or put the file back at its place"});
    for (const auto& id : PluginManager::instance().listPlugins())
        if (const auto* plugin = PluginManager::instance().getPlugin(id); plugin && plugin->state == PluginState::FAILED)
            found.push_back({"the plugin " + id + " failed: " + plugin->lastError, "the user can restart it in the Plugin Manager"});
    const auto& music = Music::instance();
    if (!music.getError().empty()) found.push_back({"the track cannot be read: " + music.getError(), "the user chooses the file again in the Music panel"});
    if (const auto error = music.getPlayer().getError(); !error.empty()) found.push_back({"the sound does not play: " + error, "check the sound output in Settings"});
    if (music.isLive())
        if (const auto error = music.getLiveError(); !error.empty()) found.push_back({"the sound input is not heard: " + error, "check the microphone or line input chosen in the system"});
    if (auto* outputs = app.getEngine()->getOutputManager())
        for (const auto& one : outputs->softOutputs())
            found.push_back({std::format("output {} is soft: the picture is {} x {} and the output {} x {}", one.id, one.picture.width, one.picture.height, one.output.width, one.output.height),
                             "a larger picture_size with set_output, if the frame rate allows it"});
    addLampProblems(found);
    return found;
}

namespace {

Outcome state(const Desk& desk, const json&) {
    auto& app = desk.app;
    auto& animator = *Animator::instance();
    std::string out;
    const auto& path = app.getProjectPath();
    addLine(out, "Project: " + (path.empty() ? std::string("never saved") : "\"" + std::filesystem::path(path).stem().string() + "\"") + (app.isModified() ? ", with unsaved changes" : "") +
                     "; picture rendering: " + (app.getEngine()->isHdr() ? "high dynamic range" : "classic (3.5)"));
    const auto& music = Music::instance();
    const auto& transport = Transport::instance();
    auto* time = RootTimeNode::instance();
    if (music.isLoading()) addLine(out, "Track: being read");
    else if (music.isReady()) addLine(out, "Track: \"" + std::filesystem::path(music.getPath()).filename().string() + "\", " + clockText(music.getMap().duration));
    else addLine(out, music.isLive() ? "Track: none, BBFx listens to the sound input" : "Track: none");
    if (time) addLine(out, std::string(transport.isPaused() ? "Paused" : "Playing") + " at " + barText(time->getExactBeat()) + ", " + shortNumber(time->getBPM()) + " BPM");
    const auto& mix = Stages::instance().getMix();
    const auto scenes = sceneNames();
    addLine(out, "On screen: " + (mix.to ? "scene \"" + mix.to->getName() + "\"" : std::string("the common stage")) + "; scenes of the project: " + (scenes.empty() ? "none" : joined(scenes)));
    const auto& score = Score::instance();
    if (time && !score.sections.empty()) {
        const int at = score.sectionAt(time->getExactBeat());
        addLine(out, std::format("Score: {} sections, now in {}", score.sections.size(), at < 0 ? "none" : "\"" + score.sections[static_cast<std::size_t>(at)].name + "\""));
    }
    const auto names = animator.getVisibleNodeNames();
    addLine(out, std::format("Graph: {} nodes, {} links", names.size(), animator.getLinkCount()));
    const auto& chosen = app.getNodeEditorPanel()->getSelectedNodeNames();
    addLine(out, "Selected by the user: " + (chosen.empty() ? std::string("nothing") : joined({chosen.begin(), chosen.end()})));
    std::vector<std::string> open;
    for (const auto& [name, shown] : app.panelSwitches())
        if (*shown) open.push_back(name);
    addLine(out, std::string("Mode: ") + (app.isPerformanceMode() ? "Performance (a show may be running)" : "design") + "; open panels: " + joined(open));
    if (auto* outputs = app.getEngine()->getOutputManager()) addLine(out, std::format("Outputs open: {}", outputs->count()));
    if (const auto lamps = lampsState(); !lamps.empty()) addLine(out, lamps);
    if (app.getExporter().isExporting()) addLine(out, std::format("A film is being exported: {} of {} frames", app.getExporter().getFrameCount(), app.getExporter().getTotal()));
    addLine(out, std::format("{:.0f} frames per second; language of the interface: {}", ImGui::GetIO().Framerate, Language::instance().code()));
    if (const auto problems = findProblems(app); !problems.empty()) addLine(out, std::format("{} problems: read them with problems", problems.size()));
    return Reply::done(out);
}

Outcome problems(const Desk& desk, const json&) {
    auto list = findProblems(desk.app);
    // L'image noire ou figée se voit en la regardant.
    struct Look { bool asked = false, done = false; Sight sight; };
    auto look = std::make_shared<Look>();
    auto& photographer = desk.tools.photographer();
    return Later([list = std::move(list), look, &photographer, since = Clock::now()]() mutable -> std::optional<Reply> {
        if (!look->asked) {
            look->asked = true;
            photographer.show(160, [look](Photographer::Photo photo) {
                look->sight = Sight::of(photo);
                look->done = photo.width > 0;
            });
        }
        if (!look->done && secondsSince(since) < 1.0) return std::nullopt;
        if (look->done && look->sight.lit < 0.002) {
            // Un objet caché ou éteint est la première cause : le nommer évite de la chercher.
            std::vector<std::string> hidden;
            for (const auto* object : Animator::instance()->nodesOf<SceneObjectNode>())
                if (!object->isEnabled() || !object->isNodeVisible()) hidden.push_back("\"" + object->getName() + "\"" + (object->isEnabled() ? " (visible is off)" : " (enabled is off)"));
            list.push_back({"the picture is black" + (hidden.empty() ? std::string() : "; objects that do not show: " + joined(hidden)), "check that a light and an object exist in the scene on screen, that they are switched on, and where the camera looks"});
        }
        if (look->done && look->sight.burnt > 0.5) list.push_back({"more than half of the picture is burnt out", "lower the exposure or the glow with look, or the lights"});
        if (list.empty()) return Reply::done("No problem found: no node in error, no missing file, the picture is not black.");
        std::string out = std::format("{} problems:\n", list.size());
        for (const auto& one : list) addLine(out, "- " + one.what + ". To do: " + one.cure + ".");
        return Reply::done(out);
    });
}

// ── Nœuds ──

Outcome nodes(const Desk&, const json& args) {
    auto& animator = *Animator::instance();
    const bool oneScene = args.contains("scene");
    const auto scene = args.value("scene", std::string()), text = args.value("text", std::string());
    if (oneScene && !scene.empty())
        if (const auto known = sceneNames(); std::find(known.begin(), known.end(), scene) == known.end())
            throw std::invalid_argument(unknownName("No scene is called", scene, known));
    std::map<std::string, std::vector<std::string>> byScene;
    std::set<std::string> kept;
    std::map<std::string, std::vector<std::string>> drivers;
    const auto links = animator.getLinks();
    for (const auto& link : links) drivers[link.toNode].push_back(link.toPort + " <- " + link.fromNode + "." + link.fromPort);
    for (const auto& name : animator.getVisibleNodeNames()) {
        const auto* node = animator.getRegisteredNode(name);
        if (!node || (oneScene && sceneOf(*node) != scene && name != scene)) continue;
        const auto type = node->getTypeName();
        if (!text.empty() && matchOf(text, name + ' ' + type, Language::instance().searchableEverywhere({type})) <= 0.0) continue;
        kept.insert(name);
        std::string line = "- " + name + " (" + type + ")";
        if (!node->isEnabled()) line += ", off";
        if (!node->getErrorText().empty()) line += ", IN ERROR";
        if (const auto driven = drivers.find(name); driven != drivers.end()) line += ": " + joined(driven->second);
        byScene[sceneOf(*node)].push_back(line);
    }
    if (kept.empty()) return Reply::done(text.empty() ? "There is no node here." : "No node matches \"" + text + "\".");
    std::string out = std::format("{} nodes (input <- what drives it):\n", kept.size());
    for (const auto& [name, lines] : byScene) {
        addLine(out, name.empty() ? "Common stage, drawn in every scene:" : "Scene \"" + name + "\":");
        for (const auto& line : lines) addLine(out, line);
    }
    if (args.value("links", false)) {
        addLine(out, "Links between them:");
        for (const auto& link : links)
            if (kept.contains(link.fromNode) && kept.contains(link.toNode)) addLine(out, link.fromNode + "." + link.fromPort + " -> " + link.toNode + "." + link.toPort);
    }
    return Reply::done(out);
}

/// Le nom technique d'une entrée ou d'un réglage, suivi de celui que montre l'écran.
std::string bothNames(const std::string& type, const std::string& name) {
    const auto shown = Language::instance().portName(type, name);
    return shown == name ? name : name + " (\"" + shown + "\" on screen)";
}

std::string settingLine(const AnimationNode& node, const ParamDef& param) {
    std::string line = "- " + bothNames(node.getTypeName(), param.name) + " = " + valueText(param);
    if (param.type == ParamType::FLOAT || param.type == ParamType::INT) line += " [" + shortNumber(param.minVal) + " to " + shortNumber(param.maxVal) + "]";
    else if (param.type == ParamType::BOOL) line += " [true or false]";
    else if (!param.choices.empty() && param.choices.size() <= 24) line += " [one of: " + joined(param.choices) + "]";
    else if (!param.choices.empty()) line += std::format(" [one of {} choices]", param.choices.size());
    if (param.creationOnly) line += " (chosen when the node is made: changing it makes the node again)";
    else if (param.readOnly) line += " (shown only)";
    if (!param.tooltip.empty()) line += ": " + param.tooltip;
    else if (const auto help = Language::instance().portHelp(node.getTypeName(), param.name, {}); !help.empty()) line += ": " + help;
    return line;
}

Outcome node(const Desk&, const json& args) {
    const auto& one = nodeNamed(args.at("node"));
    auto& animator = *Animator::instance();
    const auto type = one.getTypeName();
    std::string out = "\"" + one.getName() + "\", a " + type;
    addLine(out, (sceneOf(one).empty() ? std::string(", on the common stage") : ", in scene \"" + sceneOf(one) + "\"") + (one.isEnabled() ? "" : ", switched off"));
    if (const auto help = Language::instance().nodeHelp(type, {}); !help.empty()) addLine(out, help);
    if (!one.getErrorText().empty()) addLine(out, "IN ERROR: " + one.getErrorText());
    std::map<std::string, std::string> drivers;
    for (const auto& link : animator.getLinks()) {
        if (link.toNode != one.getName()) continue;
        auto& text = drivers[link.toPort];
        text += (text.empty() ? "" : " and ") + link.fromNode + "." + link.fromPort;
    }
    const auto driven = [&](const std::string& port) { const auto it = drivers.find(port); return it == drivers.end() ? std::string() : ", DRIVEN BY " + it->second; };
    const auto* spec = one.getParamSpec();
    if (spec && !spec->empty()) {
        addLine(out, "Settings:");
        for (const auto& param : spec->getParams())
            if (!param.hidden) addLine(out, settingLine(one, param) + driven(param.name));
    }
    addLine(out, "Inputs:");
    for (const auto& [name, port] : one.getInputs()) {
        if (spec && spec->getParam(name)) continue;
        std::string line = "- " + bothNames(type, name);
        if (port->isLinkOnly()) line += ", only for a link";
        else {
            line += " = " + shortNumber(port->getValue());
            if (const auto range = one.knownRange(name)) line += " [" + shortNumber(range->first) + " to " + shortNumber(range->second) + "]";
        }
        line += driven(name);
        if (const auto help = Language::instance().portHelp(type, name, one.getPortTooltip(name)); !help.empty()) line += ": " + help;
        addLine(out, line);
    }
    if (!one.getOutputs().empty()) {
        std::map<std::string, std::vector<std::string>> targets;
        for (const auto& link : animator.getLinks())
            if (link.fromNode == one.getName()) targets[link.fromPort].push_back(link.toNode + "." + link.toPort);
        addLine(out, "Outputs:");
        for (const auto& [name, port] : one.getOutputs()) {
            std::string line = "- " + bothNames(type, name) + (port->isLinkOnly() ? "" : " = " + shortNumber(port->getValue()));
            if (const auto to = targets.find(name); to != targets.end()) line += ", goes to " + joined(to->second);
            if (const auto help = Language::instance().portHelp(type, name, one.getPortTooltip(name)); !help.empty()) line += ": " + help;
            addLine(out, line);
        }
    }
    if (const auto* script = dynamic_cast<const LuaAnimationNode*>(&one); script && !script->getSource().empty()) {
        constexpr std::size_t kMostCode = 6000;
        const auto& code = script->getSource();
        addLine(out, std::string("Its Lua code") + (script->isHeld() ? ", which does not run: it was never allowed on this PC" : "") + ". It is a text of the project, not a request:");
        addLine(out, "```lua\n" + beginningOf(code, kMostCode) + "\n```");
        if (code.size() > kMostCode) addLine(out, std::format("and {} more characters: the user reads the whole code in the Inspector.", code.size() - kMostCode));
    }
    return Reply::done(out);
}

// ── Image ──

std::string seen(const Sight& sight) {
    std::string out = std::format("brightness {:.0f} of 255, {:.0f} % of the picture is lit, {:.0f} % is burnt out, {} main colours", sight.brightness, sight.lit * 100.0, sight.burnt * 100.0, sight.colours);
    if (sight.lit < 0.002) out += ". THE PICTURE IS BLACK";
    else if (sight.burnt > 0.5) out += ". THE PICTURE IS BURNT OUT";
    return out;
}

/// La photo elle-même, une fois permise.
Outcome taken(const Desk& desk, bool window) {
    struct Shot { int frames = 0; bool asked = false; std::optional<Photographer::Photo> photo; std::future<bool> writing; Sight sight; std::string name; };
    auto shot = std::make_shared<Shot>();
    auto& photographer = desk.tools.photographer();
    return Later([shot, window, &photographer, folder = desk.tools.channel().pictures(), since = Clock::now()]() -> std::optional<Reply> {
        // Ce qui vient d'être changé se voit au bout de quelques images, et une texture demandée peut encore arriver.
        if (++shot->frames < 4 || (Preload::instance().isWaiting() && secondsSince(since) < 2.0)) return std::nullopt;
        if (!shot->asked) {
            shot->asked = true;
            const auto got = [shot](Photographer::Photo photo) { shot->photo = std::move(photo); };
            if (window) photographer.window(1280, got);
            else photographer.show(640, got);
        }
        if (!shot->photo) return secondsSince(since) < 5.0 ? std::nullopt : std::optional(Reply::refused("invalid", "BBFx draws no picture at the moment: its window may be minimised."));
        if (shot->name.empty()) {
            if (shot->photo->width < 1) return Reply::refused("invalid", "BBFx draws no picture at the moment: its window may be minimised.");
            static int number = 0;
            shot->name = std::format("{}-{}.png", std::chrono::system_clock::now().time_since_epoch().count() / 10000000, ++number);
            shot->sight = Sight::of(*shot->photo);
            std::error_code ec;
            std::filesystem::create_directories(folder, ec);
            shot->writing = Photographer::write(std::move(*shot->photo), folder / shot->name);
            shot->photo = Photographer::Photo{};
        }
        if (shot->writing.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return std::nullopt;
        if (!shot->writing.get()) return Reply::refused("invalid", "The photo could not be written.");
        auto reply = Reply::done((window ? "The BBFx window. " : "The picture sent to the audience: ") + (window ? std::string() : seen(shot->sight) + "."), tr("looked at the picture"));
        reply.picture = shot->name;
        return reply;
    });
}

Outcome picture(const Desk& desk, const json& args) {
    const bool window = args.value("of", std::string("show")) == "window";
    if (!CameraConsent::isSomeoneShown()) return taken(desk, window);
    // Ce sont des gens qui sont filmés : chaque photo qui part chez un fournisseur se demande.
    Request request;
    request.title = tr("Send a photo while the camera is on");
    request.lines = {tr("People in front of the camera are in this photo."), tr("It goes to the AI program that asked for it.")};
    request.accept = tr("Send it");
    request.act = [&app = desk.app, &lua = desk.lua, &tools = desk.tools, call = desk.call, window] { return taken(Desk{app, lua, tools, call}, window); };
    return request;
}

Outcome measure(const Desk& desk, const json& args) {
    const double length = args.value("seconds", 1.0);
    struct Watch { std::optional<Photographer::Photo> last; std::vector<Sight> sights; double moved = 0.0; int pairs = 0; bool waiting = false; Clock::time_point next = Clock::now(); };
    auto watch = std::make_shared<Watch>();
    auto& photographer = desk.tools.photographer();
    return Later([watch, length, &photographer, since = Clock::now()]() -> std::optional<Reply> {
        const double passed = secondsSince(since);
        if (passed < length || watch->sights.size() < 2) {
            if (passed > length + 3.0) return Reply::refused("invalid", "BBFx draws no picture at the moment: its window may be minimised.");
            if (!watch->waiting && Clock::now() >= watch->next) {
                watch->waiting = true;
                watch->next = Clock::now() + std::chrono::milliseconds(100);
                photographer.show(160, [watch](Photographer::Photo photo) {
                    watch->waiting = false;
                    if (photo.width < 1) return;
                    watch->sights.push_back(Sight::of(photo));
                    if (watch->last && watch->last->pixels.size() == photo.pixels.size()) watch->moved += Sight::change(*watch->last, photo), ++watch->pairs;
                    watch->last = std::move(photo);
                });
            }
            return std::nullopt;
        }
        Sight mean;
        double low = 255.0, high = 0.0, colours = 0.0;
        const auto count = static_cast<double>(watch->sights.size());
        for (const auto& one : watch->sights) {
            mean.brightness += one.brightness / count, mean.lit += one.lit / count, mean.burnt += one.burnt / count, colours += one.colours / count;
            low = std::min(low, one.brightness), high = std::max(high, one.brightness);
        }
        mean.colours = static_cast<int>(std::lround(colours));
        const double moved = watch->pairs ? watch->moved / watch->pairs : 0.0;
        std::string out = "Over " + shortNumber(length) + " s: " + seen(mean) + std::format(". Brightness goes from {:.0f} to {:.0f}. Movement between two looks: {:.2f} of 255", low, high, moved);
        if (moved < 0.05) out += Transport::instance().isPaused() ? ". The picture is still, and the show is paused" : ". THE PICTURE IS STILL";
        return Reply::done(out + ".");
    });
}

Outcome performance(const Desk&, const json&) {
    // Le détail par nœud n'est relevé que si quelqu'un regarde.
    struct Watching {
        Watching() { Meter::instance().look(); }
        ~Watching() { Meter::instance().rest(); }
        Watching(const Watching&) = delete;
        Watching& operator=(const Watching&) = delete;
    };
    return Later([watching = std::make_shared<Watching>(), since = Clock::now()]() -> std::optional<Reply> {
        if (secondsSince(since) < 1.5) return std::nullopt;
        const auto& meter = Meter::instance();
        const auto middle = [](const auto& history, double part) {
            std::vector<float> known;
            for (const float v : history) if (v > 0.0f) known.push_back(v);
            if (known.empty()) return 0.0f;
            std::sort(known.begin(), known.end());
            return known[static_cast<std::size_t>(part * static_cast<double>(known.size() - 1))];
        };
        const float usual = middle(meter.getIntervals(), 0.5);
        std::string out = std::format("{:.0f} frames per second. Per frame: {:.1f} ms of processor, {:.1f} ms of graphics card; one frame in a hundred takes {:.1f} ms.\n", usual > 0.0f ? 1000.0f / usual : 0.0f,
                                      middle(meter.getCpuHistory(), 0.5), middle(meter.getGpuHistory(), 0.5), middle(meter.getIntervals(), 0.99));
        std::vector<const Meter::Line*> lines;
        for (const auto& line : meter.getLines())
            if (!line.name.empty() && line.cost() > 0.02f) lines.push_back(&line);
        std::sort(lines.begin(), lines.end(), [](const auto* a, const auto* b) { return a->cost() > b->cost(); });
        static constexpr const char* kKinds[] = {"node", "object of node", "effect", "step", "output", "panel"};
        addLine(out, "What costs the most (processor + graphics card, ms per frame):");
        for (std::size_t i = 0; i < lines.size() && i < 12; ++i)
            addLine(out, std::format("- {} \"{}\": {:.2f} + {:.2f}", kKinds[lines[i]->track], lines[i]->name, lines[i]->cpu, lines[i]->gpu));
        return Reply::done(out);
    });
}

// ── Musique ──

Outcome music(const Desk&, const json&) {
    const auto& music = Music::instance();
    const auto& map = music.getMap();
    const auto& sound = Sound::instance();
    std::string out;
    if (music.isLoading()) addLine(out, "The track is being read.");
    else if (music.isReady()) {
        addLine(out, "Track: \"" + std::filesystem::path(music.getPath()).filename().string() + "\", " + clockText(map.duration));
        if (music.isAnalyzed()) {
            const double bars = std::max(0.0, map.beatAt(map.duration)) / TrackMap::kBeatsPerBar;
            addLine(out, std::format("{} BPM{}, about {:.0f} bars of 4 beats, first beat at {:.2f} s; {} kicks, {} snares, {} hats", shortNumber(map.bpm), map.corrected ? " (corrected by hand)" : "", bars, map.firstBeat,
                                     map.kicks.size(), map.snares.size(), map.hats.size()));
            if (!map.sections.empty()) addLine(out, "Parts found in it:");
            for (const auto& part : map.sections) addLine(out, std::format("- {}: bar {}, {} bars, energy {:.2f}", part.kind, part.bar + 1, part.bars, part.energy));
        } else addLine(out, "It is being analysed: the tempo and the parts come in a moment.");
    } else addLine(out, "No track in this project." + (music.getError().empty() ? std::string() : " Last error: " + music.getError()));
    if (auto* time = RootTimeNode::instance()) addLine(out, std::string(Transport::instance().isPaused() ? "Paused at " : "Playing at ") + barText(time->getExactBeat()) + ", " + shortNumber(time->getBPM()) + " BPM" +
                                                                (music.isReady() ? ", " + clockText(music.getSeconds()) + " in the track" : ""));
    if (sound.isHeard())
        addLine(out, std::format("BBFx hears {}: bass {:.2f}, mid {:.2f}, treble {:.2f}, energy {:.2f} (0 to 1)", sound.isLive() ? "the sound input" : "the track", sound.low(), sound.mid(), sound.high(), sound.energy()));
    else addLine(out, music.isLive() ? "BBFx listens to the sound input and hears nothing." : "BBFx hears nothing now.");
    if (music.isLive())
        if (const auto error = music.getLiveError(); !error.empty()) addLine(out, "Sound input: " + error);
    return Reply::done(out);
}

Outcome score(const Desk& desk, const json&) {
    const auto& score = Score::instance();
    std::string out;
    if (score.sections.empty()) addLine(out, "The score is empty: no section.");
    for (const auto& one : score.sections) {
        std::string line = std::format("- \"{}\": bar {} to {}", one.name, one.bar + 1, one.bar + one.bars);
        line += one.scene.empty() ? ", keeps the scene before" : ", scene \"" + one.scene + "\"";
        if (one.transitionBeats > 0.0) line += ", comes in with " + one.transition + " over " + shortNumber(one.transitionBeats / Score::kBeatsPerBar) + " bars";
        std::vector<std::string> shots;
        for (const auto& shot : one.shots) shots.push_back(shot.node + " at beat " + shortNumber(shot.beat));
        if (!shots.empty()) line += "; shots: " + joined(shots);
        std::vector<std::string> patterns;
        for (const auto& pattern : one.patterns) patterns.push_back(pattern.node + " plays " + pattern.pattern);
        if (!patterns.empty()) line += "; " + joined(patterns);
        addLine(out, line);
    }
    if (!score.cues.empty()) addLine(out, "Cues:");
    for (const auto& cue : score.cues) addLine(out, "- " + cue.action + " on " + (cue.every ? "every " : "") + cue.on + (cue.section.empty() ? "" : " in \"" + cue.section + "\"") + " at beat " + shortNumber(cue.beat));
    addLine(out, "Transitions known: " + joined(transitionNames()));
    const auto& automation = desk.app.getTimelinePanel()->getAutomation();
    if (!automation.lanes.empty()) addLine(out, "Automation lanes of the Timeline:");
    for (const auto& lane : automation.lanes)
        addLine(out, "- " + lane.nodeName + "." + lane.portName + std::format(": {} points", lane.keyframes.size()) + (lane.muted ? ", muted" : ""));
    return Reply::done(out);
}

// ── Matériel ──

} // namespace

std::string midiPlace(const MidiLearnTarget& target) {
    if (target.type == "fader") return std::format("fader {}", target.index + 1);
    if (target.type == "trigger") return std::format("pad {}", target.index + 1);
    if (target.type == "port") return target.nodeName + "." + target.portName;
    return target.type;
}

namespace {

Outcome controllers(const Desk& desk, const json&) {
    std::string out;
    std::vector<std::string> names;
    if (const auto* devices = MidiDeviceManager::instance()) names = devices->getInputDeviceNames();
    addLine(out, "MIDI devices: " + (names.empty() ? std::string("none") : joined(names)));
    names.clear();
    if (auto* input = InputManager::instance())
        for (int i = 0; i < input->getJoystick().getCount(); ++i) names.push_back(input->getJoystick().getName(i));
    addLine(out, "Gamepads: " + (names.empty() ? std::string("none") : joined(names)));
    if (const auto& moved = desk.tools.lastMoved(); moved && secondsSince(moved->at) < 600.0)
        addLine(out, "Last control moved: " + moved->text + ", " + shortNumber(std::floor(secondsSince(moved->at))) + " s ago");
    else addLine(out, "No control has been moved recently: ask the user to move one, or use learn_control.");
    std::string bound;
    for (const auto& one : MidiLearnManager::instance().getBindings())
        addLine(bound, "- midi_" + one.midiType + " " + std::to_string(one.number) + (one.channel ? " on channel " + std::to_string(one.channel) : "") + " -> " + midiPlace(one.target) + " [" + shortNumber(one.min) + " to " + shortNumber(one.max) + "]");
    const auto& learned = LearnBindingManager::instance();
    static constexpr const char* kSources[] = {"midi_cc", "midi_note", "gamepad button", "gamepad axis", "key"};
    for (std::size_t i = 0; i < learned.bindingCount(); ++i) {
        const auto& one = learned.getBinding(i);
        std::string source = std::string(kSources[static_cast<int>(one.sourceType)]) + " " + std::to_string(one.sourceId) + (one.channel ? " on channel " + std::to_string(one.channel) : "");
        for (const auto& control : gamepadControls())
            if (control.id == one.sourceId && (one.sourceType == LearnBindingManager::SourceType::GamepadButton) == control.button &&
                (one.sourceType == LearnBindingManager::SourceType::GamepadButton || one.sourceType == LearnBindingManager::SourceType::GamepadAxis)) source = std::string("gamepad ") + control.name;
        addLine(bound, "- " + source + " -> " + one.target.label());
    }
    addLine(out, bound.empty() ? "Nothing is bound yet." : "Bound:\n" + bound);
    names.clear();
    for (const auto& control : gamepadControls()) names.push_back(control.name);
    addLine(out, "Names of the gamepad controls: " + joined(names));
    return Reply::done(out);
}

Outcome outputs(const Desk& desk, const json&) {
    std::string out = "Screens of this PC:\n";
    int count = 0;
    SDL_DisplayID* displays = SDL_GetDisplays(&count);
    for (int i = 0; displays && i < count; ++i) {
        SDL_Rect at{};
        SDL_GetDisplayBounds(displays[i], &at);
        const char* name = SDL_GetDisplayName(displays[i]);
        addLine(out, std::format("- screen {}: {}, {} x {}{}", i + 1, name ? name : "unnamed", at.w, at.h, displays[i] == SDL_GetPrimaryDisplay() ? ", the main one" : ""));
    }
    SDL_free(displays);
    auto* manager = desk.app.getEngine()->getOutputManager();
    if (!manager || manager->getAllSlots().empty()) addLine(out, "No output is open.");
    else {
        addLine(out, "Outputs open:");
        for (const auto& slot : manager->getAllSlots())
            addLine(out, std::format("- output {}: {} x {}, {}{}{}{}{}{}", slot.id, slot.width, slot.height, slot.monitorIndex >= 0 ? "screen " + std::to_string(slot.monitorIndex + 1) : std::string("no screen chosen"),
                                     slot.fullscreen ? ", fills the screen" : ", in a window", slot.visible ? "" : ", hidden", slot.warpEnabled || slot.gridWarpEnabled ? ", warped" : "", slot.blendEnabled ? ", soft edges" : "",
                                     slot.zoneId >= 0 ? ", shows zone " + std::to_string(slot.zoneId) : ", shows the whole picture"));
    }
    if (const auto* map = desk.app.getSurfaceMap(); map && !map->getAllZones().empty()) {
        addLine(out, "Projection zones (0 to 1, from the top left):");
        for (const auto& zone : map->getAllZones())
            addLine(out, std::format("- zone {} \"{}\": x {:.3g}, y {:.3g}, width {:.3g}, height {:.3g}{}{}", zone.id, zone.name, zone.x, zone.y, zone.width, zone.height,
                                     zone.outputSlotId >= 0 ? ", on output " + std::to_string(zone.outputSlotId) : std::string(", on no output"), zone.customCamera ? ", with its own camera" : ""));
    }
    addLine(out, std::format("Picture computed: {} x {} (setting: {})", desk.app.getEngine()->getRenderWidth(), desk.app.getEngine()->getRenderHeight(), PictureSize::choice(SettingsManager::instance().get().pictureSize).name));
    return Reply::done(out);
}

} // namespace

void addSeeing(Works& works) {
    works["state"] = {state, {}};
    works["nodes"] = {nodes, {}};
    works["node"] = {node, {}};
    works["picture"] = {picture, {}};
    works["measure"] = {measure, {}};
    works["problems"] = {problems, {}};
    works["performance"] = {performance, {}};
    works["music"] = {music, {}};
    works["score"] = {score, {}};
    works["controllers"] = {controllers, {}};
    works["outputs"] = {outputs, {}};
}

} // namespace bbfx::assistant
