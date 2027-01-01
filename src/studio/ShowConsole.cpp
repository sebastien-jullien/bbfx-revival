#include "ShowConsole.h"

#include "StudioApp.h"
#include "commands/GraphCommands.h"
#include "nodes/SceneNode.h"
#include "nodes/ShotNode.h"
#include "panels/PerformanceModePanel.h"
#include "panels/TimelinePanel.h"
#include "gallery/ShowRoom.h"
#include "render/FirstStart.h"
#include "ResourceEnumerator.h"
#include "../audio/Music.h"
#include "../core/UserPaths.h"
#include "../audio/Sound.h"
#include "../record/VideoImport.h"
#include "../bindings/LuaJson.h"
#include "../bindings/ScoreScript.h"
#include "../core/Animator.h"
#include "../core/GraphicsMemory.h"
#include "../core/Meter.h"
#include "../core/ShaderCache.h"
#include "../core/PrimitiveNodes.h"
#include "../core/Stage.h"
#include "../core/Transport.h"
#include "../fx/MeshTexCoords.h"

#include <OgreMaterialManager.h>
#include <OgreMesh.h>
#include <OgreMeshManager.h>
#include <OgreMeshSerializer.h>
#include <OgreParticleSystem.h>
#include <OgreSceneManager.h>
#include <OgreSubMesh.h>

#include <sol/sol.hpp>

#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <utility>

namespace bbfx {

/// Écrit un maillage chargé dans un fichier, centré et ramené à `size` unités dans sa plus grande
/// dimension. `materials` donne une matière à chaque partie, d'après son nom dans le modèle.
static void saveMesh(const std::string& name, const std::string& file, float size, const std::map<std::string, std::string>& materials) {
    const auto mesh = Ogre::MeshManager::getSingleton().getByName(name);
    if (!mesh) throw std::runtime_error("no mesh is called \"" + name + "\"");
    std::vector<Ogre::VertexData*> parts;
    if (mesh->sharedVertexData) parts.push_back(mesh->sharedVertexData);
    for (auto* part : mesh->getSubMeshes())
        if (part->vertexData) parts.push_back(part->vertexData);
    const auto eachPlace = [&](auto&& change) {
        for (auto* data : parts) {
            const auto* place = data->vertexDeclaration->findElementBySemantic(Ogre::VES_POSITION);
            const auto buffer = data->vertexBufferBinding->getBuffer(place->getSource());
            auto bytes = readBuffer(buffer);
            for (std::size_t i = 0; i < data->vertexCount; ++i)
                change(*reinterpret_cast<Ogre::Vector3f*>(bytes.data() + (data->vertexStart + i) * buffer->getVertexSize() + place->getOffset()));
            buffer->writeData(0, bytes.size(), bytes.data(), true);
        }
    };
    Ogre::AxisAlignedBox box;
    eachPlace([&](Ogre::Vector3f& p) { box.merge(Ogre::Vector3(p[0], p[1], p[2])); });
    const auto span = box.getSize();
    const float scale = size / std::max({span.x, span.y, span.z, 1e-6f});
    const auto middle = box.getCenter();
    box.setNull();
    eachPlace([&](Ogre::Vector3f& p) {
        p = Ogre::Vector3f((p[0] - middle.x) * scale, (p[1] - middle.y) * scale, (p[2] - middle.z) * scale);
        box.merge(Ogre::Vector3(p[0], p[1], p[2]));
    });
    mesh->_setBounds(box, false);
    mesh->_setBoundingSphereRadius(box.getHalfSize().length());
    for (const auto& [part, material] : materials) {
        const auto& known = mesh->getSubMeshNameMap();
        const auto place = known.find(part);
        if (place == known.end()) throw std::runtime_error(name + " has no part called \"" + part + "\"");
        mesh->getSubMesh(place->second)->setMaterialName(material);
    }
    Ogre::MeshSerializer().exportMesh(mesh.get(), file);
}

static std::vector<std::string> names(const sol::table& table) {
    std::vector<std::string> out;
    for (std::size_t i = 1; i <= table.size(); ++i) out.push_back(table.get<std::string>(i));
    return out;
}

void ShowConsole::install(sol::state& lua, StudioApp& app) {
    sol::table dbg = lua["dbg"];
    // ── Prises (REC) ──
    dbg["take_record"] = [&app](const std::string& file) { return app.getTakes().record(file); };
    dbg["take_finish"] = [&app] { app.getTakes().finishRecording(); };
    dbg["take_break"] = [&app] { app.getTakes().refuseWriting(); };
    dbg["take_play"] = [&app](const std::string& file) { app.playTake(file); };
    dbg["take_stop"] = [&app] { app.getTakes().stop(); };
    dbg["take_tracks"] = [&app](const std::string& file) { app.takeToTracks(file); };
    /// Pistes de la timeline : nœud, entrée, nombre d'images clés.
    dbg["lanes"] = [&lua, &app] {
        sol::table out = lua.create_table();
        for (const auto& lane : app.getTimelinePanel()->getAutomation().lanes)
            out.add(lua.create_table_with("node", lane.nodeName, "port", lane.portName, "keys", lane.keyframes.size()));
        return out;
    };
    dbg["take_state"] = [&lua, &app] {
        auto& takes = app.getTakes();
        const auto& missing = takes.getMissing();
        return lua.create_table_with("recording", takes.isRecording(), "playing", takes.isPlaying(), "time", takes.getTime(),
                                     "seconds", takes.getTake().seconds(), "missing", sol::as_table(std::vector<std::string>(missing.begin(), missing.end())));
    };

    // ── Accueil ──
    dbg["gallery_open"] = [&app](bool on) { app.getShowRoom().getGallery().show(on); };
    dbg["gallery_page"] = [&app](int page) { app.getShowRoom().getGallery().show(static_cast<GalleryPanel::Page>(std::clamp(page, 1, 5) - 1)); };
    dbg["gallery_spoiled"] = [&app] { return sol::as_table(app.getShowRoom().getGallery().getPreviews().spoiled()); };
    // { shown, page, read, shows, scenes, effects, examples, templates, broken = { … }, staged, bare, showcase, opening, title, error, previews, guide }
    dbg["gallery_state"] = [&lua, &app] {
        auto& room = app.getShowRoom();
        const auto& gallery = room.getGallery();
        const auto& contents = gallery.getContents();
        sol::table out = lua.create_table();
        out["shown"] = gallery.isShown();
        out["page"] = static_cast<int>(gallery.getPage()) + 1;
        out["read"] = contents.isRead();
        std::vector<std::string> broken;
        const auto list = [&](Content::Kind kind) {
            std::vector<std::string> keys;
            for (const auto* one : contents.of(kind)) {
                keys.push_back(one->key);
                if (!one->error.empty()) broken.push_back(one->key + ": " + one->error);
            }
            return sol::as_table(keys);
        };
        out["shows"] = list(Content::Kind::Show);
        out["scenes"] = list(Content::Kind::Scene);
        out["effects"] = list(Content::Kind::Effect);
        out["examples"] = list(Content::Kind::Example);
        out["templates"] = list(Content::Kind::Template);
        out["broken"] = sol::as_table(broken);
        out["staged"] = room.isStaged();
        out["bare"] = room.isBare();
        out["showcase"] = room.isShowcase();
        out["opening"] = room.isOpening();
        out["title"] = room.getTitle();
        out["error"] = room.getError();
        out["previews"] = gallery.getPreviews().loadedCount();
        const auto& guide = room.getGuide();
        if (guide.isOpen()) {
            sol::table g = lua.create_table();
            g["page"] = guide.getPage() + 1;
            g["pages"] = guide.getPageCount();
            g["done"] = guide.isDone();
            g["title"] = guide.getShown().title;
            g["text"] = guide.getShown().text;
            g["panel"] = guide.getShown().panel;
            out["guide"] = g;
        }
        return out;
    };
    // Ce que font les boutons d'une carte : `kind` = "show", "scene", "effect", "example" ou "template".
    const auto content = [&app](const std::string& kind, const std::string& key) {
        static const std::map<std::string, Content::Kind> kinds = {
            {"show", Content::Kind::Show}, {"scene", Content::Kind::Scene}, {"effect", Content::Kind::Effect}, {"example", Content::Kind::Example}, {"template", Content::Kind::Template}};
        const auto* one = app.getShowRoom().getGallery().getContents().find(kinds.at(kind), key);
        if (!one) throw std::runtime_error("no " + kind + " is called \"" + key + "\"");
        return *one;
    };
    dbg["gallery_play"] = [&app, content](const std::string& kind, const std::string& key) { app.getShowRoom().play(content(kind, key)); };
    dbg["gallery_describe"] = [&lua, content](const std::string& kind, const std::string& key) {
        const auto one = content(kind, key);
        return lua.create_table_with("title", one.title, "about", one.about, "family", one.family, "facts", one.facts());
    };
    dbg["gallery_explain"] = [&app, content](const std::string& kind, const std::string& key) { app.getShowRoom().explain(content(kind, key)); };
    dbg["gallery_add"] = [&app, content](const std::string& kind, const std::string& key) { app.getShowRoom().add(content(kind, key)); };
    dbg["gallery_compose"] = [&app](const std::string& track) { app.getShowRoom().compose(track); };
    dbg["gallery_showcase"] = [&app] { app.getShowRoom().showcase(); };
    dbg["gallery_listen"] = [&app] { app.getShowRoom().listen(); };
    dbg["gallery_tour"] = [&app](sol::optional<bool> open) {
        if (open.value_or(true)) app.getShowRoom().tour();
        else app.getShowRoom().getGuide().close();
    };
    // Titres des contenus qui répondent à une recherche, dans l'une ou l'autre langue.
    dbg["gallery_find"] = [&app](const std::string& text) {
        std::vector<std::string> titles;
        const auto& contents = app.getShowRoom().getGallery().getContents();
        for (const auto kind : {Content::Kind::Show, Content::Kind::Scene, Content::Kind::Effect, Content::Kind::Example, Content::Kind::Template})
            for (const auto* one : contents.of(kind)) if (one->matches(text)) titles.push_back(one->title);
        return sol::as_table(titles);
    };
    dbg["gallery_escape"] = [&app] { return app.getShowRoom().escape(); };
    dbg["gallery_controls"] = [&app] { app.getShowRoom().toggleControls(); };
    dbg["guide_turn"] = [&app](int pages) { app.getShowRoom().getGuide().turn(pages); };
    dbg["guide_do"] = [&app] { app.later([&app] { app.getShowRoom().getGuide().doIt(); }); };

    // ── Fabrication du pack ──
    dbg["mesh_save"] = [](const std::string& mesh, const std::string& file, float size, const sol::table& materials) {
        std::map<std::string, std::string> wanted;
        for (const auto& [part, material] : materials) wanted[part.as<std::string>()] = material.as<std::string>();
        saveMesh(mesh, file, size, wanted);
    };

    // ── Image ──
    dbg["hdr"] = [&app](bool on) { app.later([&app, on] { app.getEngine()->setHdr(on); }); };
    dbg["is_hdr"] = [&app] { return app.getEngine()->isHdr(); };
    dbg["look"] = [&app](const std::string& setting, float value) {
        if (!findLookSetting(setting)) throw std::runtime_error("no look setting is called \"" + setting + "\"");
        app.getEngine()->getLook().values[setting] = value;
    };
    dbg["get_look"] = [&app](const std::string& setting) { return app.getEngine()->getLook().get(setting); };
    dbg["mood"] = [&app](const std::string& id) { app.getEngine()->getLook().values["mood"] = static_cast<float>(moodNumber(id)); };
    dbg["moods"] = [&lua] {
        sol::table out = lua.create_table();
        for (const auto& mood : moods()) out.add(std::string(mood.id));
        return out;
    };
    dbg["look_table"] = [&app](const std::string& file) { app.getEngine()->getLook().table = file; };
    dbg["reset_look"] = [&app] { app.getEngine()->getLook() = Look{}; };

    // ── Vidéos et son ──
    dbg["videos"] = [] { return sol::as_table(VideoImport::list()); };
    dbg["video_import"] = [&app](const std::string& path) { app.addVideo(path); };
    dbg["video_busy"] = [] { return VideoImport::instance().isBusy(); };
    dbg["listen"] = [](bool on) { Music::instance().setLive(on); };
    /// Ce que BBFx entend : bandes, coups, niveaux.
    dbg["heard"] = [&lua] {
        const auto& sound = Sound::instance();
        sol::table out = lua.create_table();
        out["heard"] = sound.isHeard();
        out["live"] = sound.isLive();
        out["low"] = sound.low(); out["mid"] = sound.mid(); out["high"] = sound.high();
        out["energy"] = sound.energy();
        out["kick_age"] = sound.kick().age; out["snare_age"] = sound.snare().age; out["hat_age"] = sound.hat().age;
        out["bands"] = sol::as_table(std::vector<float>(sound.getBands().begin(), sound.getBands().end()));
        return out;
    };
    /// Fait entendre un son fabriqué : fréquence et force ; force nulle : reprend l'écoute.
    dbg["hear"] = [](float frequency, float strength) {
        std::vector<float> samples;
        if (strength > 0.0f) for (int i = 0; i < 2048; ++i) samples.push_back(strength * std::sin(6.2831853f * frequency * i / 48000.0f));
        Sound::instance().imitate(std::move(samples), 48000);
    };

    // ── Presets ──
    dbg["preset_groups"] = [&lua, &app]() -> std::optional<sol::table> {       // rien tant que tout n'est pas lu
        auto& browser = *app.getPresetBrowserPanel();
        if (!browser.isSorted()) return std::nullopt;
        sol::table out = lua.create_table();
        for (const auto& [title, count] : browser.groups()) out[title] = count;
        return out;
    };
    dbg["preset_search"] = [&app](const std::string& words) { app.getPresetBrowserPanel()->search(words); };

    // ── Matières ──
    dbg["material_open"] = [&app](const std::string& name) { app.getMaterialEditorPanel()->setMaterial(name); };

    // ── Caméra ──
    dbg["shot_play"] = [](const std::string& name, const sol::optional<double>& late) {
        auto* shot = dynamic_cast<ShotNode*>(Animator::instance()->getRegisteredNode(name));
        if (!shot) throw std::runtime_error("no shot is called \"" + name + "\"");
        shot->cue(late.value_or(0.0));
    };
    dbg["shot_take"] = [&app](const std::string& name, const sol::optional<std::string>& which) {
        auto* shot = dynamic_cast<ShotNode*>(Animator::instance()->getRegisteredNode(name));
        if (!shot) throw std::runtime_error("no shot is called \"" + name + "\"");
        const auto* camera = app.getEngine()->getShownCamera();
        const std::string take = which.value_or("start");
        shot->takeView(camera->getDerivedPosition(), camera->getDerivedDirection(), camera->getFOVy().valueDegrees(),
                       take == "end" ? ShotNode::Take::End : take == "point" ? ShotNode::Take::Point : ShotNode::Take::Start);
    };
    dbg["free_camera"] = [](bool on) { ShowCamera::instance().setFree(on); };
    // Le cadrage à l'image : place, direction, focale, plan qui le conduit.
    dbg["view_now"] = [&lua, &app] {
        const auto* camera = app.getEngine()->getShownCamera();
        const auto place = camera->getDerivedPosition(), ahead = camera->getDerivedDirection(), up = camera->getDerivedUp(), side = camera->getDerivedRight();
        const auto* shot = ShowCamera::instance().getShot(camera->getSceneManager());
        const auto& lens = app.getEngine()->settingOf(camera->getSceneManager()).lens;
        return lua.create_table_with("x", place.x, "y", place.y, "z", place.z, "dx", ahead.x, "dy", ahead.y, "dz", ahead.z, "up", up.y, "side_x", side.x, "side_z", side.z,
                                     "lens", camera->getFOVy().valueDegrees(), "shot", shot ? shot->getName() : std::string(),
                                     "free", ShowCamera::instance().isFree(), "focus", lens.focus, "aperture", lens.aperture, "shutter", lens.motionBlur);
    };

    // ── Shows ──
    dbg["show_open"] = [&app](const std::string& name, const sol::optional<bool>& play) { app.openShow(name, play.value_or(false)); };

    // ── Mesure ── Détail demandé ou non ; tout oublier ; relevé des dernières images, en millisecondes.
    dbg["perf_detail"] = [on = false](bool wanted) mutable {
        if (wanted == std::exchange(on, wanted)) return;
        wanted ? Meter::instance().look() : Meter::instance().rest();
    };
    /// Mémoire graphique occupée par BBFx, en mégaoctets.
    dbg["graphics_memory"] = [] {
        const auto memory = graphicsMemory();
        return memory ? memory->used : 0.0f;
    };
    /// Refait la préparation du premier démarrage, entre deux images ; rend dans `first_start` ce qu'elle a donné.
    dbg["prepare_graphics"] = [&app, &lua] {
        app.later([&app, &lua] {
            int steps = 0;
            const int failed = FirstStart::prepare(*app.getEngine(), lua, [&steps](int, int all) { steps = all; return true; });
            lua["dbg"]["first_start"] = lua.create_table_with("steps", steps, "failed", failed, "done", FirstStart::isDone());
        });
    };
    /// Programmes graphiques gardés du lancement d'avant, et repris par celui-ci ; rien si le pilote ne sait pas les garder.
    dbg["programs_recalled"] = [] { return ShaderCache::isSupported() ? std::optional(ShaderCache::recalled()) : std::nullopt; };
    dbg["perf_clear"] = [] { Meter::instance().clear(); };
    dbg["perf_report"] = [&lua] {
        const auto& meter = Meter::instance();
        const auto summary = [&lua](const std::array<float, Meter::kKept>& history) {
            std::vector<float> known;
            for (const float v : history) if (v > 0.0f) known.push_back(v);
            std::sort(known.begin(), known.end());
            const auto at = [&](double part) { return known.empty() ? 0.0f : known[static_cast<std::size_t>(part * (known.size() - 1))]; };
            return lua.create_table_with("median", at(0.5), "p99", at(0.99), "top", at(1.0), "frames", known.size(),
                                         "late", std::count_if(known.begin(), known.end(), [](float v) { return v > 18.0f; }));
        };
        sol::table lines = lua.create_table();
        static const char* const tracks[] = {"node", "node", "effect", "step", "output", "panel"};
        for (const auto& line : meter.getLines())
            if (!line.name.empty())
                lines.add(lua.create_table_with("name", line.name, "kind", tracks[line.track], "cpu", line.cpu, "gpu", line.gpu, "cpu_top", line.cpuTop, "gpu_top", line.gpuTop));
        return lua.create_table_with("cpu", summary(meter.getCpuHistory()), "gpu", summary(meter.getGpuHistory()),
                                     "interval", summary(meter.getIntervals()), "lines", lines);
    };

    // ── Morceau ──
    dbg["music_load"] = [&app](const std::string& path) { app.later([&app, path] { app.loadTrack(path); }); };
    dbg["music_wait"] = [] { Music::instance().waitReady(); };
    dbg["music_play"] = [] { Transport::instance().setPaused(false); };
    dbg["music_pause"] = [] { Transport::instance().setPaused(true); };
    dbg["music_grid"] = [](double bpm, double firstBeat) { Music::instance().setGrid(bpm, firstBeat); };
    dbg["music_info"] = [&lua] {
        auto& music = Music::instance();
        auto& player = music.getPlayer();
        const auto& map = music.getMap();
        sol::table out = lua.create_table();
        out["path"] = music.getPath();
        out["error"] = music.getError();
        out["sound_error"] = player.getError();
        out["loading"] = music.isLoading();
        out["ready"] = music.isReady();
        out["analyzed"] = music.isAnalyzed();
        out["progress"] = music.getProgress();
        out["bpm"] = map.bpm;
        out["first_beat"] = map.firstBeat;
        out["duration"] = map.duration;
        out["kicks"] = map.kicks.size();
        out["snares"] = map.snares.size();
        out["hats"] = map.hats.size();
        out["seconds"] = music.getSeconds();
        out["sounding"] = music.isSounding();
        out["playing"] = player.isPlaying();
        out["sent"] = player.getSent();
        out["volume"] = player.getVolume();
        out["latency"] = player.getLatency();
        out["output_latency"] = player.getOutputLatency();
        return out;
    };
    // La carte exacte d'un morceau du pack : l'analyse du morceau ouvert, dont les coups, le tempo et les parties
    // viennent de la partition écrite par le compositeur. S'écrit à côté du morceau (`nom.map.json`).
    dbg["music_map_write"] = [](const std::string& partition, const std::string& out) {
        std::ifstream file(partition);
        if (!file) throw std::runtime_error("cannot read " + partition);
        const auto exact = nlohmann::json::parse(file);
        if (!Music::instance().isAnalyzed()) throw std::runtime_error("the track is not analyzed yet");
        auto map = Music::instance().getMap();
        map.setTempo(exact.at("bpm").get<double>());
        map.firstBeat = exact.at("first_beat_s").get<double>();
        map.corrected = false;
        const auto hits = [&](const char* family) {
            std::vector<TrackHit> list;
            for (const auto& hit : exact.at("events").value(family, nlohmann::json::array()))
                list.push_back({static_cast<float>(map.secondsAt(hit.at(0).get<double>())), hit.at(1).get<float>()});
            return list;
        };
        map.kicks = hits("kick");
        map.snares = hits("snare");
        map.hats = hits("hat");
        map.sections.clear();
        for (const auto& s : exact.at("sections")) {
            TrackSection part{s.at("bar").get<int>(), s.at("bars").get<int>(), s.at("kind").get<std::string>()};
            for (int beat = 0; beat < part.bars * TrackMap::kBeatsPerBar; ++beat)
                part.energy += map.energyAt(map.secondsAt(part.bar * TrackMap::kBeatsPerBar + beat + 0.5)) / static_cast<float>(part.bars * TrackMap::kBeatsPerBar);
            map.sections.push_back(part);
        }
        std::ofstream(out, std::ios::binary) << map.toJson().dump();
    };
    dbg["music_position"] = [] { return Music::instance().getPlayer().getPosition(); };

    // ── Partition ──
    dbg["score_text"] = [] { return scoreToScript(Score::instance()); };
    dbg["score_json"] = [&lua] { return jsonToLua(lua, Score::instance().toJson()); };
    dbg["score_list"] = [] {
        for (const auto& s : Score::instance().sections)
            std::cout << "[dbg] bars " << s.bar + 1 << "-" << s.bar + s.bars << "  " << s.name << (s.scene.empty() ? "" : "  -> " + s.scene) << std::endl;
        return Score::instance().sections.size();
    };
    dbg["score_section"] = [] {
        const auto& score = Score::instance();
        const int index = score.sectionAt(RootTimeNode::instance()->getExactBeat());
        return index < 0 ? std::string() : score.sections[index].name;
    };
    // Les gestes de la piste de sections, annulables ; rangs comptés à partir de 1, mesures à partir de 0.
    dbg["score_edit"] = [](const std::string& gesture, int rank, const sol::optional<int>& bar, const sol::optional<int>& bars, const sol::optional<std::string>& name) {
        ScoreTrack::edit(gesture, [&](Score& score) {
            const int index = rank - 1;
            if (gesture != "insert" && (index < 0 || index >= static_cast<int>(score.sections.size()))) throw std::runtime_error("no such section");
            if (gesture == "insert") {
                ScoreSection section;
                section.name = name.value_or("Section");
                section.bar = bar.value_or(0);
                section.bars = bars.value_or(8);
                score.insert(std::move(section));
            } else if (gesture == "duplicate") score.duplicate(index);
            else if (gesture == "place") score.place(index, bar.value_or(0), bars.value_or(8));
            else if (gesture == "rename") score.rename(index, name.value_or(""));
            else if (gesture == "erase") score.erase(index);
            else throw std::runtime_error("unknown gesture");
        });
    };
    // Point de l'écran d'une section de la timeline, à cette part de sa longueur ; rien si elle est cachée.
    dbg["section_point"] = [&app](const std::string& section, const sol::optional<float>& part) -> sol::optional<std::tuple<float, float>> {
        const auto point = app.getTimelinePanel()->getScoreTrack().pointOf(section, part.value_or(0.5f));
        if (!point) return sol::nullopt;
        return std::tuple{point->x, point->y};
    };
    dbg["timeline_view"] = [&app](float beat, float pixelsPerBeat) { app.getTimelinePanel()->setView(beat, pixelsPerBeat); };
    dbg["scene_grid"] = [&app](int beats) { app.getPerformanceModePanel()->setSceneGrid(beats); };
    dbg["score_pending"] = [] { return Transport::instance().getPendingJump(); };

    // ── Scènes ──
    dbg["scene_make"] = [&lua, &app](const std::string& name, const sol::table& nodes) {
        app.later([&lua, name, list = names(nodes)] { makeScene(list, name, lua); });
    };
    dbg["scene_move"] = [&lua, &app](const std::string& scene, const sol::table& nodes) {
        app.later([&lua, scene, list = names(nodes)] { moveToScene(list, scene, lua); });
    };
    dbg["scene_dissolve"] = [&lua, &app](const std::string& scene) { app.later([&lua, scene] { dissolveScene(scene, lua); }); };
    // Matières que les modèles livrés demandent et qui n'existent pas.
    dbg["meshes_missing"] = [] {
        std::vector<std::string> missing;
        for (const auto& name : ResourceEnumerator::listMeshes()) {
            const auto mesh = Ogre::MeshManager::getSingleton().load(name, Ogre::RGN_AUTODETECT);
            for (const auto* part : mesh->getSubMeshes())
                if (const auto& wanted = part->getMaterialName(); !wanted.empty() && !Ogre::MaterialManager::getSingleton().getByName(wanted, mesh->getGroup())) missing.push_back(name + ": " + wanted);
        }
        return sol::as_table(missing);
    };
    dbg["material_names"] = [] { ResourceEnumerator::invalidateCache(); return sol::as_table(ResourceEnumerator::listMaterials()); };   // ce que propose l'Inspecteur
    dbg["scene_save"] = [](const std::string& scene, const std::string& path) {
        if (!SceneNode::find(scene)) throw std::runtime_error("no such scene");
        return UserPaths::writeWhole(path, captureSceneFile(scene).dump(2));
    };
    dbg["scene_add"] = [&app](const std::string& path) { app.addScene(path); };
    dbg["scene_show"] = [](const std::string& name, const sol::optional<int>& grid) {
        if (const auto* scene = SceneNode::find(name)) scene->show(grid.value_or(0));
        else Stages::instance().ask({}, {}, grid.value_or(0));
    };
    // Scènes du projet : { nom = { shown, awake, particles, nodes = { … } } }.
    dbg["scene_list"] = [&lua] {
        sol::table out = lua.create_table();
        for (const auto& name : Animator::instance()->getRegisteredNodeNames())
            if (const auto* scene = SceneNode::find(name)) {
                sol::table one = lua.create_table();
                one["shown"] = scene->isShown();
                one["awake"] = scene->getScenery()->isAwake();
                std::size_t particles = 0;
                for (const auto& [id, system] : scene->getScenery()->getScene()->getMovableObjects("ParticleSystem"))
                    particles += static_cast<Ogre::ParticleSystem*>(system)->getNumParticles();
                one["particles"] = particles;
                one["nodes"] = sol::as_table(SceneNode::members(name));
                out[name] = one;
            }
        return out;
    };
    // Ce qui est à l'image : { from, to, kind, part } ; un nom vide pour le décor commun.
    dbg["scene_mix"] = [&lua] {
        const auto& mix = Stages::instance().getMix();
        sol::table out = lua.create_table();
        out["from"] = mix.from ? mix.from->getName() : std::string();
        out["to"] = mix.to ? mix.to->getName() : std::string();
        out["kind"] = mix.how.kind;
        out["part"] = mix.part();
        out["elapsed"] = mix.elapsed;
        return out;
    };
}

} // namespace bbfx
