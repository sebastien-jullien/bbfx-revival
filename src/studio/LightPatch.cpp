#include "LightPatch.h"
#include "LightRig.h"
#include "commands/CommandManager.h"
#include "commands/EditCommands.h"
#include "nodes/FixtureNode.h"
#include "../core/Animator.h"
#include "../core/Language.h"
#include "../core/Stage.h"
#include "../light/LampLayout.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <format>
#include <set>
#include <tuple>

namespace bbfx {

using light::Address;

static constexpr std::array<const char*, 28> kDoes = {
    trLater("Fixed value"), trLater("Dimmer"), trLater("Strobe"), trLater("Red"), trLater("Green"), trLater("Blue"), trLater("White"),
    trLater("Warm white"), trLater("Amber"), trLater("UV"), trLater("Cyan"), trLater("Magenta"), trLater("Yellow"), trLater("White temperature"),
    trLater("Color wheel"), trLater("Gobo"), trLater("Gobo rotation"), trLater("Prism"), trLater("Prism rotation"), trLater("Pan"), trLater("Tilt"),
    trLater("Zoom"), trLater("Beam focus"), trLater("Iris"), trLater("Beam frost"), trLater("Motor speed"), trLater("Cell"), trLater("Effect")};

std::string LightPatch::sourceText(const std::string& source) {
    static const char* const kForms[] = {trLater("QLC+ (Apache 2.0), by {}; converted for BBFx"), trLater("Open Fixture Library (MIT), by {}"), trLater("QLC+ (Apache 2.0); converted for BBFx")};
    for (const std::string_view form : kForms) {
        const auto hole = form.find("{}");
        if (hole == std::string_view::npos) continue;           // sans auteur : une phrase entière
        const auto before = form.substr(0, hole), after = form.substr(hole + 2);
        if (source.size() > before.size() + after.size() && source.starts_with(before) && source.ends_with(after))
            return trWith(form.data(), source.substr(before.size(), source.size() - before.size() - after.size()));
    }
    return tr(source);
}

const char* LightPatch::kindName(const std::string& kind) {
    static const std::map<std::string, const char*> names = {
        {"beam", trLater("Moving beam")}, {"spot", trLater("Moving spot")}, {"wash", trLater("Moving wash")}, {"par", trLater("PAR")},
        {"profile", trLater("Profile spot")}, {"bar", trLater("LED bar")}, {"tube", trLater("Tube")}, {"matrix", trLater("LED panel")},
        {"strobe", trLater("Strobe light")}, {"blinder", trLater("Blinder")}, {"single", trLater("Single lamp")}, {"dimmer", trLater("Dimmer pack")}};
    const auto at = names.find(kind);
    return at == names.end() ? kind.c_str() : tr(at->second);
}

std::vector<std::string> LightPatch::channelNames(const light::Mode& mode) {
    std::vector<std::string> names(static_cast<std::size_t>(std::max(mode.footprint(), 0)));
    const auto places = mode.places();
    const auto put = [&](int at, const std::string& name) { if (at >= 0 && at < static_cast<int>(names.size())) names[static_cast<std::size_t>(at)] = name; };
    for (std::size_t i = 0; i < mode.channels.size(); ++i) {
        const auto& channel = mode.channels[i];
        const auto does = static_cast<std::size_t>(channel.does);
        std::string name = !channel.label.empty() ? channel.label : does < kDoes.size() ? tr(kDoes[does]) : "";
        if (channel.cell >= 0) name = trWith("Cell {}", channel.cell + 1) + (channel.does == light::Does::cell ? "" : ", " + name);
        put(places[i], name);
        if (channel.bytes > 1) put(channel.fineAt >= 0 ? channel.fineAt : places[i] + 1, trWith("{}, fine", name));
    }
    return names;
}

Address LightPatch::Line::last() const {
    Address end{0, 0};
    for (const auto& one : addresses) {
        const Address last{one.universe, one.channel + std::max(footprint, 1) - 1};
        if (std::tie(last.universe, last.channel) > std::tie(end.universe, end.channel)) end = last;
    }
    return end;
}

LightPatch LightPatch::read() {
    LightPatch patch;
    auto* animator = Animator::instance();
    if (!animator) return patch;
    FixtureNode::patchAll();
    int rank = 0;
    std::map<const Stage*, std::vector<int>> scenes;
    std::vector<const Stage*> stages;
    std::set<int> universes;
    for (auto* node : animator->nodesOf<FixtureNode>()) {
        const auto& profile = node->getProfile();
        Line line;
        line.name = node->getName();
        line.profile = node->getParamSpec()->getParam("profile")->stringVal;
        line.maker = profile.maker;
        line.model = node->isKnown() ? profile.model : line.profile;
        line.kind = profile.kind;
        line.mode = node->getMode().name;
        line.count = node->lampCount();
        line.footprint = node->getMode().footprint();
        line.known = node->isKnown();
        line.automatic = !node->isAddressed();
        line.network = node->getParamSpec()->getParam("source")->stringVal == "network";
        line.enabled = node->isEnabled();
        line.addresses = node->getAddresses();
        if (line.count > 0 && line.addresses.size() > static_cast<std::size_t>(line.count)) line.addresses.resize(static_cast<std::size_t>(line.count));
        line.watts = profile.watts * static_cast<float>(line.count);
        line.weight = profile.weight * static_cast<float>(line.count);
        line.rank = rank++;
        const auto* stage = node->getStage().get();
        if (stage) line.scene = stage->getName();
        patch.hasScenes |= stage != nullptr;
        patch.lamps += line.count;
        patch.watts += line.watts;
        patch.weight += line.weight;
        if (line.footprint > 0) for (const auto& one : line.addresses) universes.insert(one.universe);
        stages.push_back(stage);
        patch.lines.push_back(std::move(line));
    }
    patch.universes.assign(universes.begin(), universes.end());

    // Qui prend les canaux d'un autre. Deux scènes ne se gênent pas : elles ne jouent ensemble que le temps d'un passage.
    std::set<std::pair<std::size_t, std::size_t>> pairs;
    const auto claim = [&](std::map<int, std::array<int, 512>>& taken, std::size_t index) {
        const auto& line = patch.lines[index];
        for (const auto& one : line.addresses) {
            auto [page, isNew] = taken.try_emplace(one.universe);
            if (isNew) page->second.fill(-1);
            for (int c = 0; c < line.footprint; ++c) {
                const int at = one.channel - 1 + c;
                if (at < 0 || at >= 512) continue;
                int& owner = page->second[static_cast<std::size_t>(at)];
                if (owner >= 0 && owner != static_cast<int>(index)) pairs.emplace(static_cast<std::size_t>(owner), index);
                owner = static_cast<int>(index);
            }
        }
    };
    std::map<int, std::array<int, 512>> common;
    for (std::size_t i = 0; i < patch.lines.size(); ++i) if (!stages[i]) claim(common, i);
    for (const auto* stage : std::set<const Stage*>(stages.begin(), stages.end())) {
        if (!stage) continue;
        auto taken = common;
        for (std::size_t i = 0; i < patch.lines.size(); ++i) if (stages[i] == stage) claim(taken, i);
    }
    for (const auto& [a, b] : pairs) {
        patch.lines[a].rivals.push_back(patch.lines[b].name);
        patch.lines[b].rivals.push_back(patch.lines[a].name);
    }
    std::ranges::stable_sort(patch.lines, [](const Line& a, const Line& b) {
        const auto first = [](const Line& l) { return l.addresses.empty() ? Address{1 << 20, 0} : l.addresses.front(); };
        const auto x = first(a), y = first(b);
        return std::tie(a.scene, x.universe, x.channel, a.rank) < std::tie(b.scene, y.universe, y.channel, b.rank);
    });
    return patch;
}

const LightPatch& LightPatch::now() {
    using Clock = std::chrono::steady_clock;
    static LightPatch patch;
    static unsigned long changes = ~0ul;
    static Clock::time_point made;
    auto* animator = Animator::instance();
    const auto time = Clock::now();
    if (animator && (changes != animator->getChanges() || time - made > std::chrono::milliseconds(200))) {
        patch = read();
        changes = animator->getChanges();
        made = time;
    }
    return patch;
}

const LightPatch::Line* LightPatch::find(const std::string& name) const {
    const auto at = std::ranges::find(lines, name, &Line::name);
    return at == lines.end() ? nullptr : &*at;
}

std::array<LightPatch::Cell, 512> LightPatch::cellsOf(int universe) const {
    std::array<Cell, 512> cells;
    const auto& shown = Stages::instance().getMix().to;
    const std::string scene = shown ? shown->getName() : "";
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const auto& line = lines[i];
        if (!line.scene.empty() && line.scene != scene) continue;
        for (std::size_t lamp = 0; lamp < line.addresses.size(); ++lamp) {
            if (line.addresses[lamp].universe != universe) continue;
            for (int c = 0; c < line.footprint; ++c)
                if (const int at = line.addresses[lamp].channel - 1 + c; at >= 0 && at < 512)
                    if (auto& cell = cells[static_cast<std::size_t>(at)]; cell.line != static_cast<int>(i)) cell = {static_cast<int>(i), static_cast<int>(lamp), c, cell.line >= 0};
        }
    }
    return cells;
}

// ── Destinations ─────────────────────────────────────────────────────────────

bool LightPatch::leaves(const light::Route& route) { return route.enabled && (!route.address.empty() || route.protocol == "sacn"); }

std::vector<int> LightPatch::unrouted() const {
    std::set<int> left;
    for (const int one : light::DmxUniverses::instance().used()) if (light::DmxUniverses::instance().isFed(one)) left.insert(one);
    for (const auto& line : lines)
        if (!line.network && line.footprint > 0) for (const auto& one : line.addresses) left.insert(one.universe);
    for (const auto& route : light::DmxUniverses::instance().routes()) if (leaves(route)) left.erase(route.universe);
    return {left.begin(), left.end()};
}

std::string LightPatch::rangesOf(const std::vector<int>& universes) {
    std::string said;
    for (std::size_t i = 0, end = 0; i < universes.size(); i = end) {
        for (end = i + 1; end < universes.size() && universes[end] == universes[end - 1] + 1;) ++end;
        said += (said.empty() ? "" : ", ") + std::to_string(universes[i]) + (end - i > 1 ? " - " + std::to_string(universes[end - 1]) : "");
    }
    return said;
}

// ── Feuille de patch ─────────────────────────────────────────────────────────

std::string LightPatch::sheet(char separator, char decimal) const {
    const auto cell = [&](std::string text) {
        // Un tableur lirait un nom qui commence ainsi comme une formule.
        if (!text.empty() && std::string_view("=+-@\t\r").find(text.front()) != std::string_view::npos) text.insert(0, "'");
        if (text.find_first_of(std::string("\"\r\n") + separator) == std::string::npos) return text;
        std::string quoted = "\"";
        for (const char c : text) {
            if (c == '"') quoted += '"';
            quoted += c;
        }
        return quoted + '"';
    };
    const auto number = [&](float value) {
        auto text = std::format("{:.2f}", value);
        std::ranges::replace(text, '.', decimal);
        return text;
    };
    std::string out = "\xEF\xBB\xBF";                       // les tableurs reconnaissent ainsi les accents
    const auto row = [&](const std::vector<std::string>& cells) {
        for (std::size_t i = 0; i < cells.size(); ++i) out += (i ? std::string(1, separator) : "") + cell(cells[i]);
        out += "\r\n";
    };
    const auto routes = light::DmxUniverses::instance().routes();
    std::vector<std::string> titles = {tr("Universe"), tr("Universe name"), tr("First channel"), tr("Last channel"), tr("Maker"), tr("Model"), tr("Mode"),
                                       tr("Channels"), tr("Group"), tr("Lamp"), tr("Box"), tr("Box universe"), tr("Watts"), tr("Kilograms")};
    if (hasScenes) titles.push_back(tr("Scene"));
    row(titles);
    struct Row { Address at; std::string scene; int rank; std::size_t lamp; const Line* line; };
    std::vector<Row> rows;
    for (const auto& line : lines)
        for (std::size_t lamp = 0; lamp < line.addresses.size(); ++lamp) rows.push_back({line.addresses[lamp], line.scene, line.rank, lamp, &line});
    std::ranges::sort(rows, [](const Row& a, const Row& b) {
        return std::tie(a.scene, a.at.universe, a.at.channel, a.rank, a.lamp) < std::tie(b.scene, b.at.universe, b.at.channel, b.rank, b.lamp);
    });
    const auto& notes = LightRig::instance().universes;
    for (const auto& [at, scene, rank, lamp, line] : rows) {
        const auto note = notes.find(at.universe);
        const auto route = std::ranges::find_if(routes, [&](const light::Route& r) { return r.universe == at.universe && leaves(r); });
        const bool routed = route != routes.end();
        const auto count = static_cast<float>(std::max(line->count, 1));
        std::vector<std::string> cells = {
            std::to_string(at.universe), note == notes.end() ? "" : note->second.name, std::to_string(at.channel), std::to_string(at.channel + std::max(line->footprint, 1) - 1),
            line->maker, line->model, line->mode, std::to_string(line->footprint), line->name, std::to_string(lamp + 1),
            routed ? (route->address.empty() ? "sACN" : route->address) : "", routed ? std::to_string(route->remote) : "",      // sans adresse : l'envoi groupé
            line->watts > 0.0f ? number(line->watts / count) : "", line->weight > 0.0f ? number(line->weight / count) : ""};
        if (hasScenes) cells.push_back(scene);
        row(cells);
    }
    return out;
}

// ── Adresses ─────────────────────────────────────────────────────────────────

/// Pose univers et canal de plusieurs nœuds, d'un seul geste annulable.
static void readdress(const std::string& title, const std::map<std::string, Address>& wanted) {
    auto all = std::make_unique<CompoundCommand>(title);
    for (const auto& [name, address] : wanted) {
        auto* node = Animator::instance()->getRegisteredNode(name);
        if (!node || !node->getParamSpec()) continue;
        const auto put = [&](const char* setting, int value) {
            const auto* param = node->getParamSpec()->getParam(setting);
            if (!param || param->intVal == value) return;
            const auto before = ParamValueSnapshot::of(*param);
            auto after = before;
            after.i = value;
            all->add(std::make_unique<EditParamCommand>(name, setting, before, after));
        };
        put("universe", address.universe);
        put("channel", address.channel);
    }
    if (!all->empty()) CommandManager::instance().execute(std::move(all));
}

void LightPatch::numberFrom(int universe) {
    const auto patch = read();
    std::vector<const Line*> order;
    for (const auto& line : patch.lines) order.push_back(&line);
    std::map<std::string, Address> wanted, next;            // la suite, scène par scène
    // Le décor commun d'abord : ses appareils jouent dans toutes les scènes.
    Address start{std::max(universe, 1), 1};
    for (const auto* line : order) {
        const auto* node = dynamic_cast<FixtureNode*>(Animator::instance()->getRegisteredNode(line->name));
        if (!node || line->footprint < 1) continue;
        auto [at, isNew] = next.try_emplace(line->scene, line->scene.empty() ? start : next.contains("") ? next.at("") : start);
        const auto first = light::addressOf(node->getMode(), 0, at->second);
        wanted[line->name] = first;
        at->second = light::addressAfter(node->getMode(), line->count, first);
    }
    readdress(tr("Number the lamps in a row"), wanted);
}

void LightPatch::keepAddresses() {
    std::map<std::string, Address> wanted;
    for (const auto& line : read().lines) if (line.automatic && !line.addresses.empty()) wanted[line.name] = line.addresses.front();
    readdress(tr("Keep the addresses"), wanted);
}

void LightPatch::setAutomatic() {
    std::map<std::string, Address> wanted;
    for (const auto& line : read().lines)
        if (auto* node = Animator::instance()->getRegisteredNode(line.name)) wanted[line.name] = {node->getParamSpec()->getParam("universe")->intVal, 0};
    readdress(tr("Automatic addresses"), wanted);
}

void LightPatch::setAddress(const std::string& name, Address at) { readdress(trWith("Set {}", name), {{name, at}}); }

// ── Poser des lampes neuves ──

static constexpr float kFloorRoom = 6.0f;              // entre le sol et le bas des lampes les plus basses

/// Le bas de la lampe la plus basse, compté depuis la place du groupe.
static float lowestOf(const light::FixtureProfile& lamp, const light::Arrangement& how) {
    float low = 0.0f;
    for (const auto& one : light::hang(lamp, how)) low = std::min(low, one.place.y - 0.5f * light::kMetre * lamp.size.y);
    return low;
}

static int rankOf(const std::vector<std::string>& names, const std::string& name) {
    const auto at = std::find(names.begin(), names.end(), name);
    return at == names.end() ? 0 : static_cast<int>(at - names.begin());
}

void fillPlace(nlohmann::json& values, const light::FixtureProfile& lamp, int count, const std::string& scene) {
    const auto& kind = lamp.kind;
    const bool seen = kind == "matrix" || kind == "bar" || kind == "tube" || kind == "blinder" || kind == "strobe";
    if (!values.contains("layout")) values["layout"] = kind == "matrix" && count > 1 ? "wall" : "line";
    if (!values.contains("facing")) values["facing"] = seen ? "front" : "down";
    const std::string layout = values["layout"].is_string() ? values["layout"].get<std::string>() : "line";
    if (!values.contains("spacing")) {
        const bool edge = kind == "matrix" && (layout == "wall" || layout == "grid"), standing = layout == "column";
        // Une longue rangée se resserre : la scène en montre une douzaine de mètres, et cinq en hauteur.
        const float own = standing ? lamp.size.y : lamp.size.x, least = own + 0.05f, easy = std::max(standing ? 0.5f : 1.0f, std::ceil(own * 10.0f + 1.0f) / 10.0f);
        values["spacing"] = edge ? 0.0f : std::round(std::clamp((standing ? 5.0f : 12.0f) / static_cast<float>(std::max(count - 1, 1)), least, std::max(easy, least)) * 100.0f) / 100.0f;
    }
    if (values.contains("position") || values.contains("position.x") || values.contains("position.y") || values.contains("position.z")) return;
    light::Arrangement how;
    how.layout = rankOf(light::layoutNames(), layout);
    how.facing = rankOf(light::facingNames(), values["facing"].is_string() ? values["facing"].get<std::string>() : "down");
    how.count = count;
    how.columns = values.contains("columns") && values["columns"].is_number() ? values["columns"].get<int>() : 0;
    how.spacing = values["spacing"].is_number() ? values["spacing"].get<float>() : 1.0f;
    how.rows = values.contains("row_spacing") && values["row_spacing"].is_number() ? values["row_spacing"].get<float>() : 0.0f;
    Ogre::Vector3 place = seen ? Ogre::Vector3(0.0f, 45.0f, -60.0f) : Ogre::Vector3(0.0f, 95.0f, -20.0f);
    if (values["facing"] == "up" && layout == "line") place.y = 0.0f;                       // une rangée tournée vers le haut est posée au sol
    else place.y = std::max(layout == "arch" ? 0.0f : place.y, kFloorRoom - lowestOf(lamp, how));
    for (bool moved = true; moved;) {
        moved = false;
        for (const auto* node : Animator::instance()->nodesOf<FixtureNode>()) {
            const auto& inputs = node->getInputs();
            if (const auto stage = node->getStage(); stage && stage->getName() != scene) continue;
            const Ogre::Vector3 other(inputs.at("position.x")->getValue(), inputs.at("position.y")->getValue(), inputs.at("position.z")->getValue());
            if (other.squaredDistance(place) >= 100.0f) continue;
            place.z -= 25.0f;
            moved = true;
        }
    }
    values["position"] = {place.x, place.y, place.z};
}

} // namespace bbfx
