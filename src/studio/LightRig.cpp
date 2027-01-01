#include "LightRig.h"
#include "LightLooks.h"
#include "ToastSystem.h"
#include "commands/CommandManager.h"
#include "nodes/FixtureNode.h"
#include "../core/Animator.h"
#include "../core/Language.h"
#include "../core/ParamSpec.h"
#include "../core/Stage.h"
#include "../light/Desk.h"
#include "../light/FixtureLibrary.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <iostream>
#include <limits>
#include <memory>
#include <ranges>
#include <set>

namespace bbfx {

using light::Desk;

static constexpr double kFade = 2.0;
static constexpr float kFlashLimit = 4.0f;
static constexpr double kHeld = std::numeric_limits<double>::infinity();
static constexpr std::size_t kGestures = 256;
static std::set<std::string> sKept;                 // fiches venues avec le projet ouvert

LightRig& LightRig::instance() { static LightRig one; return one; }

// ── Gestes ───────────────────────────────────────────────────────────────────

std::pair<std::string, std::string> LightRig::split(const std::string& action) {
    const auto colon = action.find(':');
    return {action.substr(0, colon), colon == std::string::npos ? std::string() : action.substr(colon + 1)};
}

bool LightRig::isAction(const std::string& action) {
    const auto kind = split(action).first;
    return kind == "look" || kind == "blackout" || kind == "freeze" || kind == "flash" || kind == "master";
}

/// Un nombre entier du texte, sans rien derrière.
static std::optional<double> numberIn(const std::string& text) {
    char* end = nullptr;
    const double value = std::strtod(text.c_str(), &end);
    return text.empty() || *end != '\0' || !std::isfinite(value) ? std::nullopt : std::optional(value);
}

static bool isLook(const std::string& name) {
    const auto names = LightLooks::instance().names();
    return std::ranges::find(names, name) != names.end();
}

/// Le nom et la durée de « Nom@8 ». Un « @ » sans nombre derrière est dans le nom, et un look qui s'appelle vraiment « Nom@8 » l'emporte.
static std::pair<std::string, double> lookAndFade(const std::string& text, double fade) {
    const auto at = text.rfind('@');
    const auto beats = at == std::string::npos ? std::nullopt : numberIn(text.substr(at + 1));
    if (!beats || isLook(text)) return {text, fade};
    return {text.substr(0, at), std::clamp(*beats, 0.0, 256.0)};
}

std::string LightRig::lookOf(const std::string& action) {
    const auto [kind, how] = split(action);
    return kind == "look" ? lookAndFade(how, 0.0).first : std::string();
}

/// Ce que ce geste demande, en absolu : « blackout » devient le noir ou la lumière d'après l'état de maintenant.
std::optional<LightRig::Gesture> LightRig::read(const std::string& action, const Levels& now) const {
    const auto [kind, how] = split(action);
    if (kind == "look") {
        const auto [name, beats] = lookAndFade(how, fade);
        return isLook(name) ? std::optional(Gesture{kind, name, beats}) : std::nullopt;
    }
    const bool on = how == "on";
    if (kind == "blackout" || kind == "freeze") {
        if (!how.empty() && !on && how != "off") return std::nullopt;
        const bool wanted = how.empty() ? !(kind == "freeze" ? now.frozen : now.blackout) : on;
        return Gesture{kind, {}, wanted ? 1.0 : 0.0};
    }
    if (kind == "flash" && (on || how == "off")) return Gesture{kind, {}, on ? kHeld : 0.0};
    const auto value = kind == "flash" && how.empty() ? std::optional(1.0) : numberIn(how);
    if (!value || (kind != "flash" && kind != "master")) return std::nullopt;
    return Gesture{kind, {}, std::clamp(*value, 0.0, kind == "flash" ? 64.0 : 1.0)};
}

/// Écrit en absolu : rejoué ou transmis, il donne le même état.
std::string LightRig::write(const Gesture& gesture) {
    if (gesture.kind == "look") return std::format("look:{}@{:g}", gesture.look, gesture.value);
    if (gesture.kind == "master" || (gesture.value > 0.0 && gesture.value < kHeld && gesture.kind == "flash")) return std::format("{}:{:g}", gesture.kind, gesture.value);
    return gesture.kind + (gesture.value > 0.0 ? ":on" : ":off");
}

void LightRig::flash(double beats) {
    mFlashLeft = std::max(beats, 0.0);
    Desk::instance().flash = mFlashLeft > 0.0;
}

void LightRig::apply(const Gesture& gesture, double late, By by, bool travels) {
    auto& desk = Desk::instance();
    const bool on = gesture.value > 0.0;
    if (gesture.kind == "look") {
        LightLooks::instance().recall(gesture.look, gesture.value, travels);
        if (late > 0.0) LightLooks::instance().advance(late);
        mLook = gesture.look;
    } else if (gesture.kind == "blackout") {
        if (!desk.blackout) mDark = By::score;
        if (!on && by < mDark) return;
        mDark = on ? std::max(mDark, by) : By::score;
        desk.blackout = on;
    } else if (gesture.kind == "freeze") desk.frozen = on;
    else if (gesture.kind == "master") desk.master = static_cast<float>(gesture.value);
    else if (gesture.kind == "flash") flash(gesture.value - late);
}

bool LightRig::play(const std::string& action, double late, bool travels) {
    const auto gesture = read(action, shown());
    if (gesture) apply(*gesture, late, mBy == By::person ? By::score : mBy, travels);
    return gesture.has_value();
}

bool LightRig::byHand(const std::string& action) {
    const auto gesture = read(action, getLevels());
    if (!gesture) return false;
    if (!isOutside()) apply(*gesture, 0.0, mBy);
    else if (gesture->kind == "look") mOutside.look = *gesture;
    else if (gesture->kind == "master") mOutside.levels.master = static_cast<float>(gesture->value);
    else if (gesture->kind == "flash") mOutside.flash = gesture->value == kHeld;        // un éclat à durée sera fini
    else if (gesture->kind == "freeze") mOutside.levels.frozen = gesture->value > 0.0;
    else {
        mOutside.levels.blackout = gesture->value > 0.0;
        mOutside.levels.dark = By::person;
    }
    mGestures.push_back(write(*gesture));
    ++mMade;
    if (mGestures.size() > kGestures) mGestures.pop_front();
    return true;
}

std::vector<std::string> LightRig::since(std::uint64_t& mark) const {
    const auto count = std::min<std::uint64_t>(mMade - std::min(mark, mMade), mGestures.size());
    mark = mMade;
    return {mGestures.end() - static_cast<std::ptrdiff_t>(count), mGestures.end()};
}

std::vector<std::string> LightRig::getState() const {
    const auto& desk = Desk::instance();
    return {std::format("master:{:g}", desk.master), desk.blackout ? "blackout:on" : "blackout:off", desk.frozen ? "freeze:on" : "freeze:off",
            mFlashLeft == kHeld ? "flash:on" : "flash:off"};
}


LightRig::Levels LightRig::shown() const {
    const auto& desk = Desk::instance();
    return {desk.master, desk.blackout, desk.frozen, desk.blackout ? mDark : By::score};
}

void LightRig::putBack(const Levels& levels) {
    if (!isOutside()) return show(levels);
    mOutside.levels = levels;
    mOutside.flash = false;
}

void LightRig::show(const Levels& levels) {
    auto& desk = Desk::instance();
    desk.master = levels.master;
    desk.blackout = levels.blackout;
    desk.frozen = levels.frozen;
    mDark = levels.dark;
    flash(0.0);
}

std::vector<std::string> LightRig::getWholeState() const {
    auto state = getState();
    if (!mLook.empty()) state.insert(state.begin(), "look:" + mLook + "@0");
    return state;
}

bool LightRig::isOn(const std::string& action) const {
    const auto [kind, how] = split(action);
    const auto& desk = Desk::instance();
    if (kind == "look") return !mLook.empty() && lookAndFade(how, fade).first == mLook;
    const bool on = kind == "blackout" ? desk.blackout : kind == "freeze" ? desk.frozen : kind == "flash" && desk.flash;
    return how == "off" ? !on : on;
}

void LightRig::advance(double beats) {
    LightLooks::instance().advance(beats);
    if (mFlashLeft > 0.0) flash(mFlashLeft - beats);
}

void LightRig::place(const std::vector<std::pair<double, std::string>>& cues, double beat) {
    auto& desk = Desk::instance();
    // Seulement ce que la partition conduit.
    const auto uses = [&](std::string_view kind) { return std::ranges::any_of(cues, [&](const auto& cue) { return split(cue.second).first == kind; }); };
    if (uses("blackout")) play("blackout:off");
    if (uses("freeze")) desk.frozen = false;
    if (uses("master")) desk.master = 1.0f;
    if (uses("flash")) flash(0.0);
    const std::pair<double, std::string>* last = nullptr;
    const std::pair<double, std::string>* before = nullptr;
    for (const auto& cue : cues) {
        if (cue.first > beat) break;
        const auto kind = split(cue.second).first;
        if (kind == "look") { before = last; last = &cue; }
        else play(cue.second, beat - cue.first);
    }
    // Ce qui est à l'image vient d'un autre moment du morceau : un fondu ne peut pas en partir.
    if (before) {
        play(before->second, 0.0, false);
        LightLooks::instance().advance(1e6);        // il était fini quand le suivant a commencé
    }
    if (last) play(last->second, beat - last->first, false);
}

void LightRig::setAside(bool on) {
    if (on == mAside) return;
    mAside = on;
    auto& desk = Desk::instance();
    if (on) {
        mOutside = {shown(), false, std::nullopt, std::exchange(desk.located, {}), std::exchange(desk.locatedLamp, -1)};
        show({});
        LightLooks::instance().advance(1e6);
        mHeld.store("before");
        mLookBefore = mLook;
        return;
    }
    const auto before = std::exchange(mOutside, {});
    show(before.levels);
    flash(before.flash ? kHeld : 0.0);
    desk.located = before.located;
    desk.locatedLamp = before.lamp;
    LightLooks::instance().advance(1e6);                    // un fondu lancé par la partition ne continue pas après elle
    mHeld.recall("before", 0.0);
    mHeld.clear();
    mLook = mLookBefore;
    if (before.look) apply(*before.look, 0.0, By::person);
}

void LightRig::stopLocating() {
    auto& desk = Desk::instance();
    desk.located.clear();
    mOutside.located.clear();
    desk.locatedLamp = mOutside.lamp = -1;
}

// ── Looks ────────────────────────────────────────────────────────────────────

/// Un changement de la liste des looks, annulable d'un bloc.
void LightRig::changeLooks(const std::string& title, const std::function<void()>& change) {
    auto& looks = LightLooks::instance();
    const auto before = looks.save();
    const auto shownBefore = mPictures;
    change();
    const auto after = looks.save();
    if (after == before && mPictures == shownBefore) return;
    const auto put = [this](const nlohmann::json& saved, const Pictures& shown) {
        return [this, saved, shown] {
            LightLooks::instance().load(saved);
            mPictures = shown;
            if (const auto names = LightLooks::instance().names(); std::ranges::find(names, mLook) == names.end()) mLook.clear();
        };
    };
    CommandManager::instance().keep(std::make_unique<LambdaCommand>(title, put(after, mPictures), put(before, shownBefore)));
}

/// Les lampes à l'image, vues de face : leur place et leur couleur, du plus loin au plus près.
std::vector<LightRig::Dot> LightRig::takePicture() {
    struct Lamp { Ogre::Vector3 place, light; };
    std::vector<Lamp> lamps;
    const auto& stage = Stages::instance().getMix().to;
    for (const auto* node : Animator::instance()->nodesOf<FixtureNode>()) {
        if (node->getStage() && node->getStage() != stage) continue;
        const auto& out = node->getOutput();
        const auto mean = [&](int first, int count) {
            Ogre::Vector3 sum = Ogre::Vector3::ZERO;
            for (int i = first; i < first + count && i < static_cast<int>(out.cells.size()); ++i) sum += out.cells[static_cast<std::size_t>(i)];
            return sum / static_cast<float>(std::max(count, 1));
        };
        for (const auto& beam : out.beams) lamps.push_back({beam.place, beam.color});
        for (const auto& panel : out.panels) lamps.push_back({panel.place, mean(panel.first, panel.columns * panel.rows) * panel.power});
        for (const auto& tube : out.tubes) lamps.push_back({(tube.from + tube.to) * 0.5f, mean(tube.first, tube.cells) * tube.power});
    }
    if (lamps.empty()) return {};
    static constexpr std::size_t kMost = 64;
    if (lamps.size() > kMost) {
        std::vector<Lamp> few;
        for (std::size_t i = 0; i < kMost; ++i) few.push_back(lamps[i * lamps.size() / kMost]);
        lamps = std::move(few);
    }
    Ogre::Vector3 low = lamps.front().place, high = low;
    for (const auto& lamp : lamps) {
        low.makeFloor(lamp.place);
        high.makeCeil(lamp.place);
    }
    const float wide = std::max({high.x - low.x, (high.y - low.y) * 1.6f, 40.0f});        // même échelle dans les deux sens
    const Ogre::Vector3 middle = (low + high) * 0.5f;
    std::ranges::stable_sort(lamps, {}, [](const Lamp& lamp) { return lamp.place.z; });
    std::vector<Dot> dots;
    for (const auto& lamp : lamps) {
        const float most = std::max({lamp.light.x, lamp.light.y, lamp.light.z, 1.0f});
        const auto part = [&](float value) { return static_cast<unsigned>(std::pow(std::clamp(value / most, 0.0f, 1.0f), 1.0f / 2.2f) * 255.0f + 0.5f); };
        const auto along = [&](float value, float center, float whole) { return static_cast<int>(std::clamp(50.0f + (value - center) / whole * 84.0f, 0.0f, 100.0f) + 0.5f); };
        dots.push_back({along(lamp.place.x, middle.x, wide), 100 - along(lamp.place.y, middle.y, wide / 1.6f), part(lamp.light.x) << 16 | part(lamp.light.y) << 8 | part(lamp.light.z)});
    }
    return dots;
}

const std::vector<LightRig::Dot>& LightRig::pictureOf(const std::string& name) const {
    static const std::vector<Dot> none;
    const auto at = mPictures.find(name);
    return at == mPictures.end() ? none : at->second;
}

nlohmann::json LightRig::written(const Pictures& pictures) {
    nlohmann::json all = nlohmann::json::object();
    for (const auto& [name, dots] : pictures) {
        auto& one = all[name] = nlohmann::json::array();
        for (const auto& dot : dots) one.push_back({dot.x, dot.y, dot.rgb});
    }
    return all;
}

void LightRig::setFlashLimit(float perSecond) {
    const float before = Desk::instance().flashLimit;
    if (perSecond == before) return;
    CommandManager::instance().execute(std::make_unique<LambdaCommand>(tr("Flash limit"), [perSecond] { Desk::instance().flashLimit = perSecond; },
                                                                       [before] { Desk::instance().flashLimit = before; }));
}

std::string LightRig::freeLookName() {
    const auto names = LightLooks::instance().names();
    for (int i = 1;; ++i)
        if (auto name = trWith("Look {}", i); std::ranges::find(names, name) == names.end()) return name;
}

void LightRig::storeLook(const std::string& name) {
    changeLooks(trWith("Keep the look {}", name), [&] {
        LightLooks::instance().store(name);
        mPictures[name] = takePicture();
    });
    mLook = name;
}

void LightRig::removeLook(const std::string& name) {
    changeLooks(trWith("Delete the look {}", name), [&] {
        LightLooks::instance().remove(name);
        mPictures.erase(name);
    });
    if (mLook == name) mLook.clear();
}

void LightRig::renameLook(const std::string& from, const std::string& to) {
    if (to.empty() || to == from) return;
    if (const auto at = to.rfind('@'); isLook(to) || (at != std::string::npos && numberIn(to.substr(at + 1)))) {
        ToastSystem::instance().toast(isLook(to) ? trWith("Another look is already called {}", to) : trWith("A look cannot be called {}: the number after @ is the length of a fade", to), ToastSeverity::Warning, 6.0f);
        return;
    }
    const auto move = [this](std::string a, std::string b) {
        return [this, a, b] {
            LightLooks::instance().rename(a, b);
            if (auto one = mPictures.extract(a)) {
                one.key() = b;
                mPictures.insert(std::move(one));
            }
            if (mLook == a) mLook = b;
            if (onRenamed) onRenamed(a, b);
        };
    };
    CommandManager::instance().execute(std::make_unique<LambdaCommand>(trWith("Rename the look {}", from), move(from, to), move(to, from)));
}

void LightRig::renameInAction(std::string& action, const std::string& from, const std::string& to) {
    // Le look peut déjà porter son nouveau nom : c'est celui d'avant qu'on cherche, seul ou suivi d'une durée.
    const auto [kind, how] = split(action);
    if (kind != "look" || !how.starts_with(from) || (how != from && isLook(how))) return;
    const auto rest = how.substr(from.size());
    if (rest.empty() || (rest.front() == '@' && numberIn(rest.substr(1)))) action = "look:" + to + rest;
}

void LightRig::setTravel(const std::string& look, const std::string& travel) {
    changeLooks(trWith("Fade of the look {}", look), [&] { LightLooks::instance().setTravel(look, travel); });
}

// ── Projet ───────────────────────────────────────────────────────────────────

void LightRig::clear() {
    mLook.clear();
    mAside = false;
    mOutside = {};
    mHeld.clear();
    fade = kFade;
    universes.clear();
    mPictures.clear();
    LightLooks::instance().clear();
    sKept.clear();
    light::FixtureLibrary::instance().forgetKept();
    show({});
    stopLocating();
    Desk::instance().flashLimit = kFlashLimit;
}

/// La fiche en JSON, relue seulement quand la bibliothèque en donne une autre.
static const nlohmann::json& writtenProfile(const std::string& id, const std::shared_ptr<const light::FixtureProfile>& profile) {
    static std::map<std::string, std::pair<std::shared_ptr<const light::FixtureProfile>, nlohmann::json>> known;
    auto& [last, json] = known[id];
    if (last != profile) {
        json = nlohmann::json::parse(light::profileToJson(*profile), nullptr, false);
        last = profile;
    }
    return json;
}

/// Une fiche de l'utilisateur, ou venue avec le projet : il l'emporte. Une fiche livrée se retrouve partout.
static bool travels(const std::string& id) {
    static std::map<std::string, bool> known;
    static unsigned version = 0;
    auto& library = light::FixtureLibrary::instance();
    if (version != library.version()) {
        version = library.version();
        known.clear();
    }
    const auto [at, isNew] = known.try_emplace(id, false);
    if (isNew) {
        std::error_code ec;
        at->second = sKept.contains(id) || (light::FixtureLibrary::isId(id) && std::filesystem::exists(light::FixtureLibrary::ownFolder() / (id + ".json"), ec));
    }
    return at->second;
}

nlohmann::json LightRig::save() const {
    nlohmann::json rig = nlohmann::json::object();
    auto& library = light::FixtureLibrary::instance();
    std::set<std::string> used;
    for (auto* node : Animator::instance()->nodesOf<FixtureNode>())
        if (const auto* id = node->getParamSpec()->getParam("profile"); id && travels(id->stringVal)) used.insert(id->stringVal);
    nlohmann::json profiles = nlohmann::json::array();
    for (const auto& id : used)
        if (const auto profile = library.get(id)) {
            const auto& one = writtenProfile(id, profile);
            if (!one.is_object()) continue;
            profiles.push_back(one);
            profiles.back()["id"] = id;
        }
    if (!profiles.empty()) rig["profiles"] = std::move(profiles);
    if (auto looks = LightLooks::instance().save(); !looks.empty()) rig["looks"] = std::move(looks);
    if (!mPictures.empty()) rig["lookPictures"] = written(mPictures);
    nlohmann::json notes = nlohmann::json::array();
    for (const auto& [number, note] : universes) {
        if (note.name.empty() && note.remote < 0) continue;
        notes.push_back({{"universe", number}, {"name", note.name}, {"protocol", note.protocol}, {"remote", note.remote}});
    }
    if (!notes.empty()) rig["universes"] = std::move(notes);
    if (fade != kFade) rig["fade"] = fade;
    if (const float limit = Desk::instance().flashLimit; limit != kFlashLimit) rig["flashLimit"] = limit;
    return rig.empty() ? nlohmann::json() : rig;
}

void LightRig::loadProfiles(const nlohmann::json& rig) {
    const auto profiles = rig.find("profiles");
    if (profiles == rig.end() || !profiles->is_array()) return;
    for (const auto& one : *profiles) {
        // Une fiche abîmée n'empêche pas d'ouvrir le projet : un appareil simple la remplace.
        try {
            auto profile = light::profileFromJson(one.dump());
            profile.id = one.value("id", profile.id);
            if (!light::FixtureLibrary::isId(profile.id)) continue;
            sKept.insert(profile.id);
            light::FixtureLibrary::instance().keep(profile);
        } catch (const std::exception& e) {
            std::cerr << "[Studio] Fixture kept in the project: " << e.what() << std::endl;
        }
    }
}

void LightRig::load(const nlohmann::json& rig, bool trusted) {
    // Une partie abîmée ne fait perdre qu'elle : les autres seraient effacées du fichier à l'enregistrement suivant.
    const auto part = [&](const char* key, const std::function<void(const nlohmann::json&)>& read) {
        const auto at = rig.find(key);
        if (at == rig.end()) return;
        try { read(*at); }
        catch (const std::exception& e) { std::cerr << "[Studio] Lights of the project, " << key << ": " << e.what() << std::endl; }
    };
    float limit = kFlashLimit;
    part("fade", [&](const auto& is) { fade = std::clamp(is.template get<double>(), 0.0, 256.0); });
    part("universes", [&](const auto& notes) {
        for (const auto& one : notes) {
            const auto number = one.is_object() ? one.find("universe") : one.end();
            if (number == one.end() || !number->is_number_integer() || *number < 1 || *number > 63999) continue;
            const auto text = [&](const char* key, const char* otherwise) { const auto at = one.find(key); return at != one.end() && at->is_string() ? at->template get<std::string>() : otherwise; };
            const auto remote = one.find("remote");
            universes[number->template get<int>()] = {text("name", ""), text("protocol", "artnet"), remote != one.end() && remote->is_number_integer() ? remote->template get<int>() : -1};
        }
    });
    part("looks", [](const auto& looks) { LightLooks::instance().load(looks); });
    part("lookPictures", [&](const auto& pictures) {
        if (!pictures.is_object()) return;
        for (const auto& [name, dots] : pictures.items())
            for (const auto& dot : dots)
                if (dot.is_array() && dot.size() == 3 && dot[0].is_number() && dot[1].is_number() && dot[2].is_number())
                    mPictures[name].push_back({std::clamp(dot[0].template get<int>(), 0, 100), std::clamp(dot[1].template get<int>(), 0, 100), dot[2].template get<unsigned>() & 0xFFFFFFu});
    });
    part("flashLimit", [&](const auto& is) { limit = std::clamp(is.template get<float>(), 0.0f, 50.0f); });
    auto& desk = Desk::instance();
    if (trusted || (limit > 0.0f && limit <= kFlashLimit)) desk.flashLimit = limit;
    else {
        desk.flashLimit = kFlashLimit;
        ToastSystem::instance().toast(tr("This project asked for faster flashes: the limit stays at 4 per second. Change it in Lights"), ToastSeverity::Warning, 8.0f);
    }
}

} // namespace bbfx
