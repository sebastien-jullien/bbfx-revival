#include "ShowRoom.h"
#include "../../core/Language.h"

#include "../StudioApp.h"
#include "../Debugger.h"
#include "../SceneCode.h"
#include "../commands/CommandManager.h"
#include "../commands/LinkCommands.h"
#include "../nodes/SceneNode.h"
#include "../panels/PanelText.h"
#include "../panels/ScoreTrack.h"
#include "../PresetLoader.h"
#include "../ToastSystem.h"
#include "../../audio/Music.h"
#include "../../bindings/LuaJson.h"
#include "../../core/Animator.h"
#include "../../core/PrimitiveNodes.h"
#include "../../core/Score.h"
#include "../../core/Transport.h"
#include "../../core/UserPaths.h"

#include <imgui_internal.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <map>
#include <memory>
#include <set>

namespace bbfx {

namespace {

constexpr float kTitleFor = 5.0f, kFade = 0.8f;     // secondes pendant lesquelles le titre reste
constexpr float kMusicPatience = 12.0f;             // au-delà, le show commence sans son morceau
/// Le morceau d'un contenu essayé seul, quand le projet n'en a pas.
constexpr const char* kHouseTrack = "resources/pack/music/regie.ogg";

std::string stem(const std::string& path) { return std::filesystem::path(path).stem().string(); }

/// Le nom d'un projet livré, dans la barre de titre.
std::string heading(const Content& content) {
    return trWith(content.kind == Content::Kind::Show ? trLater("show: {}") : content.kind == Content::Kind::Template ? trLater("template: {}") : trLater("demo: {}"), content.title);
}

/// Liens qui partent d'une sortie de ce type de nœud.
int linksFrom(const std::string& type, const std::set<std::string>& ports, const std::string& target = "") {
    auto* animator = Animator::instance();
    int count = 0;
    for (const auto& link : animator->getLinks()) {
        const auto* node = animator->getRegisteredNode(link.fromNode);
        if (node && node->getTypeName() == type && ports.count(link.fromPort) && (target.empty() || link.toPort == target)) ++count;
    }
    return count;
}

/// Vrai dès qu'il y en a un de plus qu'au moment où la page s'est ouverte.
std::function<bool()> grows(std::function<int()> count) {
    return [count = std::move(count), before = std::make_shared<int>(-1)] {
        const int now = count();
        if (*before < 0) *before = now;
        return now > *before;
    };
}     // NOLINT(clang-analyzer-cplusplus.NewDeleteLeaks) : std::function libère sa copie

std::string firstNode(const std::string& type) {
    for (const auto& name : Animator::instance()->getRegisteredNodeNames())
        if (Animator::instance()->getRegisteredNode(name)->getTypeName() == type) return name;
    return {};
}

} // namespace

ShowRoom::ShowRoom(StudioApp& app, sol::state& lua) : mApp(app), mLua(lua), mGallery(lua) {
    auto& actions = mGallery.actions;
    actions.play = [this](const Content& content) { play(content); };
    actions.explain = [this](const Content& content) { explain(content); };
    actions.add = [this](const Content& content) { add(content); };
    actions.chooseTrack = [this] {
        mApp.later([this] {     // la fenêtre de choix bloque : jamais pendant le dessin
            if (const auto path = mApp.pickFile(AudioClip::kFileFilter, tr("Choose a track")); !path.empty()) compose(path);
        });
    };
    actions.listen = [this] { listen(); };
    actions.tour = [this] { tour(); };
    actions.showcase = [this] { showcase(); };
    actions.newProject = [this] { mApp.leaveProject([this] { mApp.setPerformanceMode(false); mApp.newProject(); mGallery.show(false); }); };
    actions.openProject = [this](const std::string& path) {
        mApp.leaveProject([this, path] {
            mApp.setPerformanceMode(false);
            if (mApp.loadProject(path)) mGallery.show(false);
        });
    };
    actions.openFile = [this] {
        mApp.later([this] { if (const auto path = mApp.chooseFile(false); !path.empty()) mGallery.actions.openProject(path); });
    };
    actions.close = [this] { mGallery.show(false); };
    mGallery.onOpenAtStart = [](bool on) {
        auto settings = SettingsManager::instance().get();
        settings.galleryAtStart = on;
        SettingsManager::instance().set(settings);
        SettingsManager::instance().save();
    };

    mGuide.onShowPanel = [this](const std::string& place) {
        const auto name = place.substr(0, place.find('/'));
        static const std::map<std::string, LightsPanel::Tab> kTabs = {{"Lights/Rig", LightsPanel::Tab::rig}, {"Lights/DMX map", LightsPanel::Tab::map}, {"Lights/Boxes", LightsPanel::Tab::boxes}};
        if (const auto tab = kTabs.find(place); tab != kTabs.end()) mApp.getLightsPanel().show(tab->second);
        const auto* window = ImGui::FindWindowByName(StudioApp::windowOf(name).c_str());
        const bool closed = !window || !window->WasActive;
        mApp.bringForward(name);
        return closed;
    };
    mGuide.onHidePanel = [this](const std::string& name) { mApp.showPanel(name, false); };
    mGuide.onShowNodes = [this](const std::vector<std::string>& nodes) {
        mApp.bringForward("Node Editor");
        mApp.getNodeEditorPanel()->showNodes({nodes.begin(), nodes.end()});
    };
}

std::vector<const Content*> ShowRoom::shows() const {
    auto list = mGallery.getContents().of(Content::Kind::Show);
    std::erase_if(list, [](const Content* one) { return !one->error.empty(); });
    return list;
}

// ── Ouvrir et jouer ──────────────────────────────────────────────────────────

void ShowRoom::play(const Content& content) {
    mApp.leaveProject([this, content] { mShowcase = false; prepare(content); });
}

void ShowRoom::prepare(Content content) {
    // Le projet que l'essai remplace, à rouvrir si l'on garde l'effet. D'un essai à l'autre, c'est toujours le même.
    if (!mTrial || !mApp.mProjectPath.empty()) mBefore = mApp.mProjectPath;
    mTrial = true;
    Transport::instance().setPaused(true);
    mGallery.show(false);
    mGuide.close();
    mTitle = content.title;
    mAbout = content.about;
    mError.clear();
    mFramesBefore = 3;
    mNext = std::move(content);
    mByEar = false;
    mStaged = true;
    mBare = true;
    mStill = 0.0f;
    mApp.setPerformanceMode(true);
    mApp.setFullScreen(true);
}

void ShowRoom::openNext() {
    const Content content = *std::exchange(mNext, std::nullopt);
    mStart = mEnd = 0.0;
    mRepeats = false;
    bool opened = false;
    mOpening = true;
    if (content.kind != Content::Kind::Scene && content.kind != Content::Kind::Effect) {
        // Sans personne aux commandes, un show joué en direct se donne une partition.
        mLua["bbfx"]["unattended"] = mShowcase;
        opened = mApp.openSceneScript(content.file, heading(content));
        mLua["bbfx"]["unattended"] = false;
        if (content.live && !mShowcase) mBare = false;      // celui-là se joue : ses commandes sont là d'emblée
        else if (const auto& sections = Score::instance().sections; !sections.empty()) mEnd = sections.back().start() + sections.back().length();
    } else {
        opened = openAlone(content);
        mRepeats = true;
    }
    mOpening = false;
    if (!opened) {
        mError = trWith("\"{}\" cannot be opened", content.title);
        // La vitrine ne s'arrête pas pour un show abîmé, sauf s'ils le sont tous.
        if (mShowcase && ++mFailures < static_cast<int>(shows().size())) skip(1);
        else leaveStage();
        return;
    }
    mFailures = 0;
    if (std::exchange(mByEar, false)) hear();
    Transport::instance().setPaused(true);
    mWaiting = true;
    mWaited = 0.0f;
}

/// Le micro prend la place du morceau livré : un morceau qui joue passerait avant lui.
void ShowRoom::hear() {
    auto& music = Music::instance();
    music.unload();
    music.setLive(true);
    const auto why = music.getLiveError();
    ToastSystem::instance().toast(why.empty() ? std::string(tr("BBFx listens to the microphone. Keys 1 to 8: the scenes.")) : trWith("No microphone: {}", why),
                                  why.empty() ? ToastSeverity::Info : ToastSeverity::Warning, 8.0f);
}

bool ShowRoom::openAlone(const Content& content) {
    auto& music = Music::instance();
    sol::table track = mLua.create_table();
    // Le morceau du projet ouvert s'il y en a un ; sinon celui de la maison, à son premier temps fort.
    const bool own = music.isReady() && music.isAnalyzed() && !music.getPath().empty();
    double drop = 24.0;
    if (own) {
        const auto& map = music.getMap();
        track["path"] = music.getPath();
        track["bpm"] = map.bpm;
        track["first"] = map.firstBeat;
        track["bars"] = static_cast<int>((map.duration - map.firstBeat) * map.bpm / 240.0);
        drop = 0.0;
        for (const auto& section : map.sections)
            if (section.kind == "drop") { drop = section.bar; break; }
    } else {
        track["path"] = kHouseTrack;
        track["bpm"] = 126.0;
        track["bars"] = 64;
    }
    const char* kind = content.kind == Content::Kind::Scene ? "scene" : "effect";
    const sol::protected_function alone = mLua.safe_script("return require('gallery').alone").get<sol::protected_function>();
    sol::object pack = sol::nil;
    if (content.written) {      // son code ne s'exécute qu'à part
        std::string why;
        const auto read = SceneCode::open(mLua, content.file, why);
        if (!read) {
            mApp.reportUnopened(content.title, why);
            return false;
        }
        pack = *read;
    }
    auto made = alone(kind, content.key, track, pack);
    if (!made.valid()) {
        mApp.reportUnopened(content.title, luaErrorText(made));
        return false;
    }
    if (!mApp.openSceneTable(made.get<sol::table>(), content.file, content.title)) return false;
    mStart = drop * Score::kBeatsPerBar;
    mEnd = Score::instance().sections.back().length();
    return true;
}

void ShowRoom::raise() {
    mWaiting = false;
    mStill = 0.0f;
    if (auto* time = RootTimeNode::instance()) mStart > 0.0 ? time->seekToBeat(static_cast<float>(mStart)) : Transport::instance().rewind();
    Transport::instance().setPaused(false);
}

void ShowRoom::leaveStage() {
    mNext.reset();
    mWaiting = mStaged = mShowcase = false;
    Transport::instance().setPaused(true);
    mApp.setPerformanceMode(false);
    mApp.setFullScreen(false);
    mGallery.show(true);
}

void ShowRoom::forget() {
    if (mOpening) return;
    mGuide.close();             // ses pages parlent du projet qui part
    mNext.reset();
    mTrial = false;
    if (!mStaged) return;
    mWaiting = mStaged = mShowcase = mRepeats = false;
    mStart = mEnd = 0.0;
    mTitle.clear();
    mAbout.clear();
    mApp.setPerformanceMode(false);
    mApp.setFullScreen(false);
}

void ShowRoom::finish() {
    if (mRepeats) raise();
    else if (mShowcase) skip(1);
    else leaveStage();
}

void ShowRoom::showcase() {
    mApp.leaveProject([this] {
        mShowcase = true;
        mRank = 0;
        mFailures = 0;
        const auto list = shows();
        if (list.empty()) mShowcase = false;
        else prepare(*list.front());
    });
}

void ShowRoom::skip(int by) {
    const auto list = shows();
    if (!mShowcase || list.empty()) return;
    const int count = static_cast<int>(list.size());
    mRank = static_cast<std::size_t>(((static_cast<int>(mRank) + by) % count + count) % count);
    prepare(*list[mRank]);
}

bool ShowRoom::escape() {
    if (mStaged) {
        leaveStage();
        return true;
    }
    if (!mGallery.isShown()) return false;
    mGallery.show(false);
    return true;
}

void ShowRoom::toggleControls() {
    mBare = !mBare;
    mStill = 0.0f;
}

void ShowRoom::add(const Content& content) {
    if (mTrial && mApp.mProjectPath.empty() && !mApp.isModified()) {       // rien n'a été fait dans l'essai
        mApp.later([this, content, before = mBefore] {
            if (before.empty() || !mApp.loadProject(before)) mApp.newProject();
            addHere(content);
        });
        return;
    }
    addHere(content);
}

void ShowRoom::addHere(const Content& content) {
    mAdded.emplace(Debugger::queuePreset(content.key), content.title);
    mGallery.show(false);
}

void ShowRoom::tellAdded() {
    std::erase_if(mAdded, [](const auto& one) {
        const auto* made = PresetLoader::find(one.first);
        if (made && made->state == PresetLoader::State::Pending) return false;
        if (made && made->state == PresetLoader::State::Loaded)
            ToastSystem::instance().toast(trWith("{} was added to the open project. Space: play.", one.second), ToastSeverity::Info, 6.0f);
        return true;
    });
}

void ShowRoom::listen() {
    mApp.leaveProject([this] {
        if (const auto* live = mGallery.getContents().find(Content::Kind::Show, "regie")) {
            mShowcase = false;
            prepare(*live);
            mByEar = true;
        }
    });
}

// ── Votre musique ────────────────────────────────────────────────────────────

void ShowRoom::compose(const std::string& track) {
    mApp.leaveProject([this, track] {
        mApp.newProject();
        mComposing = track;
        mAway = false;
        mError.clear();
        Music::instance().load(track);
        mGallery.show(GalleryPanel::Page::Music);
    });
}

void ShowRoom::followComposition() {
    if (mComposing.empty()) return;
    mAway |= !mGallery.isShown();
    auto& music = Music::instance();
    const std::string name = stem(mComposing);
    const auto stop = [this] { mComposing.clear(); mGallery.setProgress("", 0.0f); };
    if (music.getPath() != mComposing) return stop();       // un autre projet a été ouvert entre-temps
    if (!music.isLoading() && !music.isReady()) {
        mError = trWith("\"{}\" cannot be read", name) + (music.getError().empty() ? "" : ": " + music.getError());
        ToastSystem::instance().toast(mError, ToastSeverity::Error, 8.0f);
        return stop();
    }
    if (!music.isReady() || !music.isAnalyzed()) {
        mGallery.setProgress(trWith("Listening to {}...", name), music.isReady() ? music.getProgress() : 0.0f);
        return;
    }
    const auto& map = music.getMap();
    sol::table track = mLua.create_table(), sections = mLua.create_table();
    track["path"] = mComposing;
    track["title"] = name;
    track["bpm"] = map.bpm;
    track["first"] = map.firstBeat;
    track["bars"] = static_cast<int>((map.duration - map.firstBeat) * map.bpm / 240.0);
    for (const auto& section : map.sections) {
        sol::table one = mLua.create_table();
        one["bar"] = section.bar;
        one["bars"] = section.bars;
        one["kind"] = section.kind;
        one["energy"] = section.energy;
        sections.add(one);
    }
    track["sections"] = sections;
    const std::string file = mComposing;
    stop();
    const sol::protected_function write = mLua.safe_script("return require('gallery').compose").get<sol::protected_function>();
    auto made = write(track);
    if (!made.valid()) return mApp.reportUnopened(name, luaErrorText(made));
    const sol::table document = made.get<sol::table>();
    // La galerie a été quittée pendant l'écoute : on a pu travailler, la question se pose.
    if (mAway) mApp.leaveProject([this, document, file, name] { stageWritten(document, file, name); });
    else stageWritten(document, file, name);
}

void ShowRoom::stageWritten(const sol::table& document, const std::string& file, const std::string& name) {
    if (!mApp.openSceneTable(document, file, name)) return;
    mTitle = name;
    mAbout = trLater("Written by BBFx for this track.");
    mShowcase = mRepeats = false;
    mStart = 0.0;
    const auto& written = Score::instance().sections;
    mEnd = written.empty() ? 0.0 : written.back().start() + written.back().length();
    mGallery.show(false);
    mStaged = mBare = true;
    mWaiting = true;
    mWaited = 0.0f;
    mApp.setPerformanceMode(true);
    mApp.setFullScreen(true);
}

// ── Comprendre ───────────────────────────────────────────────────────────────

void ShowRoom::explain(const Content& content) {
    mApp.leaveProject([this, content] {
        mApp.setPerformanceMode(false);
        present(content);
    });
}

void ShowRoom::openTemplate(const std::string& name) { present(Contents::readTemplate(mLua, name)); }

void ShowRoom::present(const Content& content) {
    if (!mApp.openSceneScript(content.file, heading(content))) return;
    mGallery.show(false);
    if (!content.isExplained()) return;     // une démo technique s'explique dans sa description
    const bool show = content.kind == Content::Kind::Show;
    Transport::instance().rewind();
    Transport::instance().setPaused(show);  // un modèle joue tout de suite : ses lampes bougent
    for (const char* panel : {"Node Editor", "Timeline", "Viewport", "Inspector"}) mApp.showPanel(panel, true);
    std::vector<GuidePage> pages;
    pages.push_back({content.title, tr(content.about) + "\n\n" + tr(show ? "This is the real project, the one you have just seen: press Space to play it, stop it anywhere, change what you like. The original stays safe."
                                                                       : "It plays already: Space stops it, and starts it again. Change what you like, the original stays safe."), {}, ""});
    for (const auto& step : content.guide) {
        pages.push_back({tr(step.title), tr(step.text), step.nodes, step.panel});
        pages.back().atOnce = !step.panel.empty();
    }
    if (!Score::instance().sections.empty())
        pages.push_back({tr("The score"), tr("Each colored band at the top of the Timeline is a section: it names a scene, the way it comes in, and its camera shots. "
                         "The curves below move the settings from bar to bar. Double-click a section to jump there."), {}, "Timeline"});
    for (const auto& group : content.groups) pages.push_back({tr(group.title), tr(group.comment), group.nodes, ""});
    int number = 0;
    for (const auto& one : content.tries) pages.push_back({trWith("Try it, {}", ++number), tr(one.text), one.nodes, ""});
    mGuide.open(content.title, std::move(pages));
}

void ShowRoom::tour() {
    mApp.leaveProject([this] {
        mApp.setPerformanceMode(false);
        mApp.newProject();
        mGallery.show(false);
        for (const char* panel : {"Node Editor", "Timeline", "Viewport", "Inspector", "Preset Browser"}) mApp.showPanel(panel, true);
        const auto run = [](std::unique_ptr<Command> command) { CommandManager::instance().execute(std::move(command)); };

        std::vector<GuidePage> pages;
        pages.push_back({tr("Choose a track"), tr("Everything starts with the music. Drop a WAV, MP3, OGG or FLAC file on this window, or choose it in the Music panel.\n\n"
                         "BBFx finds its tempo, its drums and its parts."), {}, "Music",
                         [] { return Music::instance().isReady() && Music::instance().isAnalyzed(); },
                         tr("Use one of ours"), [this] { mApp.loadTrack("resources/pack/music/ignition.ogg"); }});
        pages.push_back({tr("Bring a scene in"), tr("A scene is a whole world: objects, lights and cameras that already know how to dance.\n\n"
                         "In the Presets panel, open Scenes and double-click one. Then press Space."), {}, "Preset Browser",
                         [] { return !firstNode("SceneNode").empty(); },
                         tr("Add Steel Ocean"), [] { Debugger::queuePreset("steel_ocean"); }});
        pages.push_back({tr("Wire the kick"), tr("In BBFx everything is a link. Every output of a node can drive any input of another one.\n\n"
                         "In the Node Editor, drag from the output 'kick' of the music node to an input: the 'shake' of the camera, for instance."), {}, "Node Editor",
                         grows([] { return linksFrom("MusicNode", {"kick"}); }),
                         tr("Shake the camera"), [run] {
                             const std::string music = firstNode("MusicNode"), camera = firstNode("ShotNode");
                             if (!music.empty() && !camera.empty()) run(std::make_unique<CreateLinkCommand>(music, "kick", camera, "shake"));
                             else ToastSystem::instance().toast(tr("Add a scene first: go back one step"), ToastSeverity::Info, 5.0f);
                         }});
        pages.push_back({tr("Put a video on an object"), tr("Any video can dress any object. Select an object, then drop a video file on the window: MP4, MOV and WebM are converted for you.\n\n"
                         "The link goes from 'material_ready' of the video to 'material_source' of the object."), {}, "Asset Browser",
                         grows([] { return linksFrom("TheoraClipNode", {"material_ready"}, "material_source"); }),
                         tr("Add a curved screen"), [this] {
                             mApp.addContent("SceneObjectNode", "curved_screen.mesh", "", [this](const std::string& name) {
                                 mApp.addContent("TheoraClipNode", "resources/pack/video/kaleido.ogg", name);
                             });
                         }});
        pages.push_back({tr("Write two sections"), tr("The score is the bar at the top of the Timeline. The + button adds a section, and so does a double-click in its empty part; drag the edges of a section to change its length.\n\n"
                         "Each section can call a scene, a transition and its camera shots."), {}, "Timeline",
                         [] { return Score::instance().sections.size() >= 2; },
                         tr("Write them for me"), [] {
                             ScoreTrack::append();
                             ScoreTrack::append();
                         }});
        pages.push_back({tr("Make a video of it"), tr("File, then Export: choose MP4, a size, and what to export. BBFx draws every frame, even if this PC is slow, and adds the music.\n\n"
                         "Two bars are enough for a first try."), {}, "",
                         grows([this] { return mExports; }),
                         tr("Open Export"), [this] { mApp.mExportDialog.open(); }});
        pages.push_back({tr("You know BBFx"), tr("A track, a scene, a link, a video, a score, a file: every show of the gallery is made of these six things.\n\n"
                         "Press Ctrl+S to keep this project. The gallery is always in the File menu."), {}, ""});
        mGuide.open(tr("Guided tour"), std::move(pages));
    });     // NOLINT(clang-analyzer-cplusplus.NewDeleteLeaks) : std::function libère sa copie
}

// ── À chaque image ───────────────────────────────────────────────────────────

void ShowRoom::update(float dt) {
    mGallery.update(dt);
    const bool exporting = mApp.getExporter().isExporting();
    if (const auto& exporter = mApp.getExporter(); mExporting && !exporting && exporter.getError().empty() && exporter.getFrameCount() == exporter.getTotal()) ++mExports;
    mExporting = exporting;
    followComposition();
    tellAdded();

    if (mNext) {            // jusque-là, le temps et la fin sont encore ceux du précédent
        if (--mFramesBefore <= 0) openNext();
        return;
    }
    if (!mStaged) return;
    if (mWaiting) {
        const auto& music = Music::instance();
        mWaited += dt;
        // Le premier dessin prépare les programmes graphiques : quelques images passent derrière le titre.
        const bool ready = music.getPath().empty() || (music.isReady() && music.isAnalyzed()) || (!music.isLoading() && !music.isReady()) || mWaited > kMusicPatience;
        if (ready && mWaited > 0.4f) raise();
        return;
    }
    const auto& io = ImGui::GetIO();
    mStill = io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f ? 0.0f : mStill + dt;
    const auto* time = RootTimeNode::instance();
    if (mBare && mEnd > 0.0 && time && time->getExactBeat() >= mEnd) finish();
}

bool ShowRoom::render(const std::vector<std::string>& recent) {
    if (mGallery.isShown()) {
        mGallery.render(recent);
        return true;
    }
    if (!isBare()) return false;
    drawPicture();
    return true;
}

void ShowRoom::drawPicture() {
    const auto* view = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(view->Pos);
    ImGui::SetNextWindowSize(view->Size);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0.0f, 0.0f});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32_BLACK);
    ImGui::Begin("##stage", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoDocking
                                         | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
    if (isOpening()) {
        drawTitle("", 1.0f);
    } else {
        // L'image a la taille de la fenêtre ; elle la remplit donc sans être coupée.
        if (const ImTextureID image = mApp.getEngine()->getRenderTextureID()) ImGui::Image(image, view->Size);
        const bool paused = Transport::instance().isPaused();
        const float alpha = paused ? 1.0f : std::clamp((kTitleFor - mStill) / kFade, 0.0f, 1.0f);
        if (alpha > 0.0f) drawTitle(paused ? tr("PAUSED") : "", alpha);
        else ImGui::SetMouseCursor(ImGuiMouseCursor_None);
    }
    ImGui::End();
}

void ShowRoom::drawTitle(const char* above, float alpha) {
    const auto* view = ImGui::GetMainViewport();
    auto* draw = ImGui::GetWindowDrawList();
    const float left = view->Pos.x + view->Size.x * 0.045f, bottom = view->Pos.y + view->Size.y * 0.94f;
    const auto shade = [alpha](int value, float strength) { return IM_COL32(value, value, value, static_cast<int>(255.0f * alpha * strength)); };
    const auto text = [&](float x, float y, ImU32 color, const char* what) {
        draw->AddText({x + 1.5f, y + 1.5f}, IM_COL32(0, 0, 0, static_cast<int>(200.0f * alpha)), what);
        draw->AddText({x, y}, color, what);
    };
    const float base = ImGui::GetStyle().FontSizeBase;
    float y = bottom - ImGui::GetTextLineHeight();
    text(left, y, shade(190, 0.8f), mShowcase ? tr("Esc  stop      Left, Right  other show      Space  pause") : tr("Esc  back to the gallery      F5  controls      Space  pause"));
    y -= ImGui::GetTextLineHeight() * 1.6f;
    const float room = view->Size.x * 0.91f;
    if (!mAbout.empty()) text(left, y, shade(225, 0.95f), fitText(tr(mAbout.c_str()), room).c_str());
    // Un titre long se dessine plus petit, jusqu'à la moitié ; au-delà, il est coupé.
    float size = base * 3.6f;
    ImGui::PushFont(nullptr, size);
    const float wide = ImGui::CalcTextSize(mTitle.c_str()).x;
    ImGui::PopFont();
    if (wide > room) size = std::max(base * 1.8f, size * room / wide);
    ImGui::PushFont(nullptr, size);
    y -= ImGui::GetTextLineHeight() * 1.12f;
    text(left, y, shade(255, 1.0f), fitText(mTitle, room).c_str());
    ImGui::PopFont();
    if (*above) text(left, y - ImGui::GetTextLineHeight() * 1.2f, IM_COL32(0, 229, 229, static_cast<int>(255.0f * alpha)), above);
}

} // namespace bbfx
