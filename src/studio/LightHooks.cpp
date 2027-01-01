#include "LightHooks.h"
#include "LightConsent.h"
#include "LightLooks.h"
#include "LightPatch.h"
#include "LightRig.h"
#include "SettingsManager.h"
#include "StudioApp.h"
#include "nodes/FixtureNode.h"
#include "../bindings/LuaJson.h"
#include "../core/Animator.h"
#include "../core/ParamSpec.h"
#include "../light/Desk.h"
#include "../light/DmxReceiver.h"
#include "../light/DmxUniverses.h"
#include "../light/FixtureLibrary.h"
#include "../light/LightLayer.h"

#include <sol/sol.hpp>

#include <algorithm>
#include <stdexcept>

namespace bbfx {

using light::Desk;
using light::DmxUniverses;

/// Un script ne donne pas l'accord : seule une personne le peut. Un essai le donne pour ce PC, d'où l'envoi refuse alors de sortir,
/// quel que soit celui qui nomme le boîtier : une ligne, un nœud ou du Lua.
static void mustStayHere() {
    if (Desk::reach() == Desk::Reach::all) throw std::runtime_error("a script cannot send to the lamps; a test can, to this PC only: BBFX_DMX=local");
}

template <class T> static T setting(AnimationNode& node, const char* name, T ParamDef::* field, T fallback) {
    const auto* spec = node.getParamSpec();
    const auto* param = spec ? spec->getParam(name) : nullptr;
    return param ? param->*field : fallback;
}

void addLightHooks(sol::state& lua, sol::table& dbg, StudioApp& app) {
    auto light = dbg.create_named("light");

    // La commande de la console et des scripts : un geste de lumière, comme bbfx.light("look:Nom@8") ou bbfx.light("blackout").
    lua["bbfx"]["light"] = [](const std::string& action) { return LightRig::instance().byHand(action); };

    // ── Univers ──
    light["universes"] = [] { return sol::as_table(DmxUniverses::instance().used()); };
    // Les 512 valeurs du dernier univers composé, de 0 à 255.
    light["shown"] = [](int universe) {
        const auto page = DmxUniverses::instance().shown(universe);
        return sol::as_table(std::vector<int>(page.begin(), page.end()));
    };
    light["value"] = [](int universe, int channel) { return static_cast<int>(DmxUniverses::instance().shown(universe).at(static_cast<std::size_t>(channel - 1))); };
    light["owner"] = [](int universe, int channel) { return DmxUniverses::instance().ownerOf(universe, channel); };
    light["clashes"] = [&lua] {
        auto out = lua.create_table();
        for (const auto& one : DmxUniverses::instance().clashes())
            out.add(lua.create_table_with("universe", one.universe, "channel", one.channel, "first", one.first, "second", one.second));
        return out;
    };

    // ── Pupitre ── Avec une table : règle ce qu'elle nomme. Rend l'état.
    light["desk"] = [&lua](sol::optional<sol::table> wanted) {
        auto& desk = Desk::instance();
        if (wanted) {
            desk.master = wanted->get_or("master", desk.master);
            desk.blackout = wanted->get_or("blackout", desk.blackout);
            desk.frozen = wanted->get_or("frozen", desk.frozen);
            desk.flash = wanted->get_or("flash", desk.flash);
            desk.flashLimit = wanted->get_or("limit", desk.flashLimit);
            desk.located = wanted->get_or("located", desk.located);
            desk.locatedLamp = wanted->get_or("lamp", desk.locatedLamp);
        }
        return lua.create_table_with("master", desk.master, "blackout", desk.blackout, "frozen", desk.frozen, "flash", desk.flash, "limit", desk.flashLimit,
                                     "level", desk.level(), "located", desk.located, "lamp", desk.locatedLamp, "sending", desk.isSending(), "reach", desk.mayReach());
    };
    // Un geste de lumière, comme l'écrivent un pad et la partition ; `hand` : fait par quelqu'un.
    light["play"] = [](const std::string& action, sol::optional<bool> hand) { return hand.value_or(false) ? LightRig::instance().byHand(action) : LightRig::instance().play(action); };
    light["looks"] = [] { return sol::as_table(LightLooks::instance().names()); };
    light["look"] = [] { return LightRig::instance().getLook(); };
    light["store_look"] = [](const std::string& name) { LightRig::instance().storeLook(name); };
    light["remove_look"] = [](const std::string& name) { LightRig::instance().removeLook(name); };
    light["rename_look"] = [](const std::string& from, const std::string& to) { LightRig::instance().renameLook(from, to); };
    // La clé `rig` du projet, telle qu'elle serait enregistrée ; rien si elle est vide.
    light["rig"] = [&lua]() -> sol::object {
        const auto rig = LightRig::instance().save();
        return rig.is_null() ? sol::object(sol::lua_nil) : jsonToLua(lua, rig);
    };

    // ── Accord et routes ── Vers 127.0.0.1 seulement.
    light["routes"] = [&lua](sol::optional<sol::table> wanted) {
        if (wanted) {
            std::vector<light::Route> routes;
            for (std::size_t i = 1; i <= wanted->size(); ++i) {
                const auto one = wanted->get<sol::table>(i);
                light::Route route;
                route.universe = one.get_or("universe", route.universe);
                route.protocol = one.get_or("protocol", route.protocol);
                route.address = one.get_or("address", std::string("127.0.0.1"));
                route.remote = one.get_or("remote", route.remote);
                route.priority = one.get_or("priority", route.priority);
                route.enabled = one.get_or("enabled", route.enabled);
                routes.push_back(std::move(route));
            }
            // Une ligne vers le réseau ne se pose pas non plus d'ici ; en Art-Net, sans adresse, elle ne va nulle part.
            if (!std::ranges::all_of(routes, [](const light::Route& r) { return !r.enabled || (r.address.empty() && r.protocol != "sacn") || r.address.rfind("127.", 0) == 0; }))
                throw std::runtime_error("a test sends only to 127.0.0.1");
            DmxUniverses::instance().setRoutes(std::move(routes));
        }
        auto out = lua.create_table();
        const auto sent = DmxUniverses::instance().sent();
        std::size_t at = 0;
        for (const auto& r : DmxUniverses::instance().routes()) {
            const auto state = at < sent.size() ? sent[at] : DmxUniverses::Sent{};
            ++at;
            out.add(lua.create_table_with("universe", r.universe, "protocol", r.protocol, "address", r.address, "remote", r.remote, "priority", r.priority, "enabled", r.enabled,
                                          "age", state.age, "per_second", state.perSecond, "error", state.error));
        }
        return out;
    };
    // Donne ou retire l'accord d'envoi, sans fenêtre.
    light["allow"] = [](bool on) {
        if (on) mustStayHere();
        LightConsent::instance().answer(on);
    };
    // « Not now » dans la fenêtre.
    light["decline"] = [] { LightConsent::instance().decline(); };
    light["consent"] = [&lua] {
        const auto& consent = LightConsent::instance();
        return lua.create_table_with("agreed", consent.isAgreed(), "asking", consent.isAsking(), "holder", consent.getHolder(), "why", consent.whyNot(),
                                     "reaching", consent.isReaching(), "text", std::string(LightConsent::lightText()));
    };
    light["press_send"] = [] {      // le bouton d'envoi
        mustStayHere();
        LightConsent::instance().press();
    };
    // Cette adresse est sur le réseau d'une de ces cartes : { { ip, masque }, … }.
    light["near"] = [](const std::string& address, const sol::table& cards) {
        std::vector<light::NetworkCard> all;
        for (std::size_t i = 1; i <= cards.size(); ++i) {
            const auto one = cards.get<sol::table>(i);
            light::NetworkCard card;
            card.ip = light::readEndpoint(one.get<std::string>(1), 0).value_or(light::Endpoint{}).ip;
            card.mask = light::readEndpoint(one.get<std::string>(2), 0).value_or(light::Endpoint{}).ip;
            all.push_back(std::move(card));
        }
        return light::isNear(light::readEndpoint(address, 0).value_or(light::Endpoint{}).ip, all);
    };

    // ── Réception ──
    light["received"] = [](const std::string& protocol, int universe) -> sol::optional<sol::as_table_t<std::vector<int>>> {
        auto& receiver = light::DmxReceiver::instance();
        receiver.listen(protocol, universe);
        const auto page = receiver.get(protocol, universe);
        if (!page) return sol::nullopt;
        return sol::as_table(std::vector<int>(page->begin(), page->end()));
    };
    light["sources"] = [&lua] {
        auto out = lua.create_table();
        for (const auto& s : light::DmxReceiver::instance().sources())
            out.add(lua.create_table_with("protocol", s.protocol, "name", s.name, "address", s.address, "universe", s.universe, "priority", s.priority, "age", s.age));
        return out;
    };
    light["boxes"] = [&lua] {
        auto out = lua.create_table();
        for (const auto& box : light::DmxReceiver::instance().nodes())
            out.add(lua.create_table_with("name", box.name, "address", box.address, "outputs", sol::as_table(box.outputs)));
        return out;
    };

    // ── Appareils ── { name, profile, mode, count, universe, channel, footprint, cells, lamps, source, error }
    light["fixtures"] = [&lua] {
        auto out = lua.create_table();
        for (auto* node : Animator::instance()->nodesOf<FixtureNode>()) {
            const auto id = setting(*node, "profile", &ParamDef::stringVal, std::string()), mode = setting(*node, "mode", &ParamDef::stringVal, std::string());
            auto row = lua.create_table_with("name", node->getName(), "profile", id, "mode", mode, "count", setting(*node, "count", &ParamDef::intVal, 1),
                                             "universe", setting(*node, "universe", &ParamDef::intVal, 1), "channel", setting(*node, "channel", &ParamDef::intVal, 0),
                                             "source", setting(*node, "source", &ParamDef::stringVal, std::string()));
            if (const auto profile = light::FixtureLibrary::instance().get(id)) {
                row["cells"] = profile->cells.count();
                for (const auto& one : profile->modes) if (one.name == mode || (mode.empty() && &one == &profile->modes.front())) row["footprint"] = one.footprint();
            }
            if (const auto* target = dynamic_cast<const light::LightTarget*>(static_cast<const AnimationNode*>(node))) row["lamps"] = target->lampCount();
            row["error"] = node->getErrorText();
            out.add(row);
        }
        return out;
    };
    // Le parc tel que le panneau le montre : adresses effectives et conflits.
    light["patch"] = [&lua] {
        const auto patch = LightPatch::read();
        auto lines = lua.create_table();
        for (const auto& line : patch.lines) {
            const auto first = line.addresses.empty() ? light::Address{0, 0} : line.addresses.front(), last = line.last();
            lines.add(lua.create_table_with("name", line.name, "model", line.model, "mode", line.mode, "scene", line.scene, "count", line.count, "footprint", line.footprint,
                                            "known", line.known, "automatic", line.automatic, "universe", first.universe, "channel", first.channel,
                                            "last_universe", last.universe, "last_channel", last.channel, "rivals", sol::as_table(line.rivals)));
        }
        return lua.create_table_with("lines", lines, "lamps", patch.lamps, "universes", sol::as_table(patch.universes), "watts", patch.watts, "weight", patch.weight);
    };
    // Les canaux de cet univers que deux groupes prennent : ceux que la grille encadre.
    light["taken_twice"] = [](int universe) {
        std::vector<int> out;
        const auto patch = LightPatch::read();
        const auto cells = patch.cellsOf(universe);
        for (int i = 0; i < 512; ++i) if (cells[static_cast<std::size_t>(i)].twice) out.push_back(i + 1);
        return sol::as_table(out);
    };
    light["sheet"] = [](sol::optional<std::string> separator) { return LightPatch::read().sheet(separator && !separator->empty() ? separator->front() : ',', separator && *separator == ";" ? ',' : '.'); };
    light["number"] = [](int universe) { LightPatch::numberFrom(universe); };
    light["keep_addresses"] = [] { LightPatch::keepAddresses(); };
    light["automatic"] = [] { LightPatch::setAutomatic(); };
    // Un fichier de fiche ou une installation, comme le bouton Import. Rend l'erreur, vide si tout va bien ; `place_rig` pose l'installation lue.
    light["import"] = [&app](const std::string& path) { return app.getLightsPanel().importNow(path); };
    light["place_rig"] = [&app] { return app.getLightsPanel().placeRig(); };
    light["show_tab"] = [&app](const std::string& tab) {
        app.showPanel("Lights", true);
        if (tab == "library") app.getLightsPanel().openLibrary({});
        app.getLightsPanel().show(tab == "map" ? LightsPanel::Tab::map : tab == "boxes" ? LightsPanel::Tab::boxes : LightsPanel::Tab::rig);
    };

    // Les cellules d'un nœud d'appareils, à leur place dans la scène.
    light["cells"] = [&lua](const std::string& name) -> sol::optional<sol::table> {
        const auto* target = dynamic_cast<const light::LightTarget*>(static_cast<const AnimationNode*>(Animator::instance()->getRegisteredNode(name)));
        if (!target) return sol::nullopt;
        auto out = lua.create_table();
        for (const auto& s : target->sites())
            out.add(lua.create_table_with("x", s.place.x, "y", s.place.y, "z", s.place.z, "along", s.along, "lamp", s.lamp, "lamps", s.lamps, "cell", s.cell, "columns", s.columns, "rows", s.rows));
        return out;
    };
    light["library"] = [&lua](sol::optional<std::string> words) {
        auto out = lua.create_table();
        auto& library = light::FixtureLibrary::instance();
        library.wait();
        for (const auto& e : words ? library.search(*words) : library.entries())
            out.add(lua.create_table_with("id", e.id, "maker", e.maker, "model", e.model, "kind", e.kind, "own", e.own));
        return out;
    };
    light["source_text"] = [](const std::string& source) { return LightPatch::sourceText(source); };
    // Une fiche entière, ou rien et la raison.
    light["profile"] = [&lua](const std::string& id) -> std::tuple<sol::object, std::string> {
        std::string error;
        const auto profile = light::FixtureLibrary::instance().get(id, &error);
        if (!profile) return {sol::lua_nil, error};
        return {jsonToLua(lua, nlohmann::json::parse(light::profileToJson(*profile), nullptr, false)), ""};
    };
}

} // namespace bbfx
