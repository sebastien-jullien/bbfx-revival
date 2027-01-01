#include "Tools.h"
#include "../StudioApp.h"
#include "../commands/CommandManager.h"
#include "../nodes/SceneNode.h"
#include "../panels/PerformanceModePanel.h"
#include "../panels/ScoreTrack.h"
#include "../panels/TimelinePanel.h"
#include "../../audio/Music.h"
#include "../../core/Animator.h"
#include "../../core/Language.h"
#include "../../core/PrimitiveNodes.h"
#include "../../core/Score.h"
#include "../../core/Transport.h"

#include <algorithm>
#include <cmath>

namespace bbfx::assistant {

using nlohmann::json;

namespace {

// ── Transport ──

/// Le battement demandé par `go`.
double placeAsked(const json& args) {
    if (args.contains("section")) {
        const auto& score = Score::instance();
        const int index = score.find(args["section"]);
        if (index >= 0) return score.sections[static_cast<std::size_t>(index)].start();
        std::vector<std::string> known;
        for (const auto& one : score.sections) known.push_back(one.name);
        throw std::invalid_argument(unknownName("No section is called", args["section"], known));
    }
    if (args.contains("bar")) return (args["bar"].get<double>() - 1.0) * Score::kBeatsPerBar;
    if (!args.contains("seconds")) throw std::invalid_argument("go: give bar, section or seconds.");
    const auto& music = Music::instance();
    return std::max(0.0, music.isReady() ? music.getMap().beatAt(args["seconds"]) : args["seconds"].get<double>() * args.value("bpm", static_cast<double>(RootTimeNode::instance()->getBPM())) / 60.0);
}

/// Change le tempo du projet, d'un geste annulable.
void giveTempo(float wanted) {
    const float before = RootTimeNode::instance()->getBPM();
    if (wanted == before) return;
    const auto put = [](float bpm) {
        // Un morceau chargé depuis a son propre tempo.
        return [bpm] { if (auto* clock = RootTimeNode::instance(); clock && Music::instance().getPath().empty()) clock->setBPM(bpm); };
    };
    CommandManager::instance().execute(std::make_unique<LambdaCommand>(trWith("Set the tempo to {} BPM", shortNumber(wanted)), put(wanted), put(before)));
}

Outcome transport(const Desk& desk, const json& args) {
    auto& lead = Transport::instance();
    auto& music = Music::instance();
    if (!args.contains("action") && !args.contains("bpm")) throw std::invalid_argument("give an action, a tempo, or both.");
    if (lead.isFollowing()) return Reply::refused("invalid", "BBFx is following another clock (another BBFx, or Ableton Link): it decides of the tempo, the place and the pause.");
    if (args.contains("bpm") && !music.getPath().empty()) return Reply::refused("invalid", "A track leads the project: the tempo is the track's own.");
    const auto action = args.value("action", std::string());
    const double beat = action == "go" ? placeAsked(args) : 0.0;        // une place inconnue se dit avant tout changement
    std::string text, said;
    if (args.contains("bpm")) {
        giveTempo(args["bpm"]);
        addLine(text, "The tempo is " + shortNumber(args["bpm"]) + " BPM.");
        said = trWith("set the tempo to {} BPM", shortNumber(args["bpm"]));
    }
    if (action == "play") {
        lead.setPaused(false);
        addLine(text, "Playing.");
        said = tr("started playing");
    } else if (action == "pause") {
        lead.setPaused(true);
        addLine(text, "Paused.");
        said = tr("paused");
    } else if (action == "stop") {
        desk.app.getTimelinePanel()->stop();
        addLine(text, "Stopped, back at the start.");
        said = tr("stopped");
    } else if (action == "go") {
        const bool playing = !lead.isPaused();
        lead.jump(beat, Score::kBeatsPerBar);
        addLine(text, playing ? "BBFx goes to " + barText(beat) + " at the end of the present bar." : "Now at " + barText(beat) + ", paused.");
        said = trWith("went to bar {}", static_cast<int>(beat / Score::kBeatsPerBar) + 1);
    }
    return Reply::done(text, said);
}

Told tellTransport(const Desk&, const json& args) {
    if (!args.contains("action") && !args.contains("bpm")) throw std::invalid_argument("give an action, a tempo, or both.");
    const auto action = args.value("action", std::string());
    const auto tempo = args.contains("bpm") ? trWith("Set the tempo to {} BPM", shortNumber(args["bpm"])) : std::string();
    if (action.empty()) return {tempo, {}};
    Told told;
    if (action == "go") told.title = trWith("Go to bar {}", static_cast<int>(placeAsked(args) / Score::kBeatsPerBar) + 1);
    else told.title = tr(action == "play" ? trLater("Play") : action == "pause" ? trLater("Pause") : trLater("Stop"));
    if (!tempo.empty()) told.lines.push_back(tempo);
    return told;
}

// ── Scènes et pads ──

SceneNode& sceneNamed(const std::string& name) {
    if (auto* scene = SceneNode::find(name)) return *scene;
    std::vector<std::string> known;
    for (const auto* scene : Animator::instance()->nodesOf<SceneNode>()) known.push_back(scene->getName());
    throw std::invalid_argument(unknownName("No scene is called", name, known));
}

Outcome goToScene(const Desk&, const json& args) {
    auto& scene = sceneNamed(args.at("scene"));
    const auto when = args.value("when", std::string("now"));
    if (!scene.isEnabled()) return Reply::refused("invalid", "This scene is off: turn it on first, set enabled to 1.");
    if (scene.isShown()) return Reply::done("This scene is already on screen.");
    // En pause, aucun battement n'arrive : elle entre tout de suite.
    const bool now = when == "now" || Transport::instance().isPaused();
    scene.show(now ? 0 : when == "beat" ? 1 : Score::kBeatsPerBar);
    std::string text = "Scene \"" + scene.getName() + "\" " + (now ? "comes on screen." : "comes on screen on the next " + when + ".");
    if (!Score::instance().sections.empty() && !Transport::instance().isPaused()) text += " The score will change it again at the next section that names a scene.";
    return Reply::done(text, trWith("showed the scene {}", scene.getName()));
}

Told tellScene(const Desk&, const json& args) { return {trWith("Show the scene {}", sceneNamed(args.at("scene")).getName()), {}}; }

/// Le pad demandé : sa page et sa place, comptées à partir de 0.
std::pair<int, int> padAsked(const Desk& desk, const json& args) {
    const auto& panel = *desk.app.getPerformanceModePanel();
    const auto& pages = panel.getTriggerPages();
    const int page = args.contains("page") ? args["page"].get<int>() - 1 : panel.getCurrentTriggerPage(), slot = args.at("pad").get<int>() - 1;
    if (page >= static_cast<int>(pages.size())) throw std::invalid_argument("There are " + std::to_string(pages.size()) + " pages of pads.");
    const auto& pad = pages[static_cast<std::size_t>(page)].at(static_cast<std::size_t>(slot));
    if (pad.action.empty() && pad.macroActions.empty()) {
        std::vector<std::string> set;
        for (std::size_t p = 0; p < pages.size(); ++p)
            for (std::size_t s = 0; s < pages[p].size(); ++s)
                if (!pages[p][s].action.empty() || !pages[p][s].macroActions.empty()) set.push_back("page " + std::to_string(p + 1) + " pad " + std::to_string(s + 1) + " \"" + pages[p][s].label + "\"");
        throw std::invalid_argument("This pad does nothing. " + (set.empty() ? std::string("No pad is set.") : "Pads that do something: " + joined(set) + "."));
    }
    return {page, slot};
}

std::string padText(const Desk& desk, int page, int slot) {
    const auto& pad = desk.app.getPerformanceModePanel()->getTriggerPages()[static_cast<std::size_t>(page)][static_cast<std::size_t>(slot)];
    return pad.label.empty() ? std::to_string(slot + 1) : std::to_string(slot + 1) + ", " + pad.label;
}

Outcome trigger(const Desk& desk, const json& args) {
    const auto [page, slot] = padAsked(desk, args);
    auto& panel = *desk.app.getPerformanceModePanel();
    panel.clickTrigger(page, slot);
    const auto& pad = panel.getTriggerPages()[static_cast<std::size_t>(page)][static_cast<std::size_t>(slot)];
    return Reply::done("Pressed pad " + padText(desk, page, slot) + " (" + (pad.action.empty() ? "a macro" : pad.action) + "): " + (PerformanceModePanel::launches(pad) ? "launched." : pad.active ? "it is now on; the same call turns it off." : "it is now off."),
                       trWith("pressed pad {}", padText(desk, page, slot)));
}

Told tellTrigger(const Desk& desk, const json& args) {
    const auto [page, slot] = padAsked(desk, args);
    return {trWith("Press pad {}", padText(desk, page, slot)), {}};
}

} // namespace

void addPlaying(Works& works) {
    works["transport"] = {transport, tellTransport};
    works["go_to_scene"] = {goToScene, tellScene};
    works["trigger"] = {trigger, tellTrigger};
}

} // namespace bbfx::assistant
