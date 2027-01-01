#include "SharedShow.h"
#include "LightConsent.h"
#include "LightRig.h"
#include "panels/PerformanceModePanel.h"
#include "../core/PrimitiveNodes.h"
#include "../core/Score.h"
#include "../core/Transport.h"
#include "../light/Desk.h"

#include <algorithm>

namespace bbfx {

/// Un export joue le show à son pas : ce qu'il montre n'est pas le spectacle, et le spectacle n'y entre pas.
static bool isExporting() {
    const auto* time = RootTimeNode::instance();
    return time && time->getFixedStep() > 0.0f;
}

SharedShow::SharedShow(PerformanceModePanel& stage) : mStage(stage) {
    mLink.onSection = [](const std::string& name) -> std::optional<double> {
        const auto& score = Score::instance();
        const int index = score.find(name);
        return index < 0 ? std::nullopt : std::optional(score.sections[index].start());
    };
    mLink.onOrder = [this](const nlohmann::json& order) {
        if (isExporting() && !order.contains("panic")) keep(order);
        else obey(order);
    };
    mLink.onWelcome = [this] {
        const auto now = StageState::look(mStage);
        std::vector<nlohmann::json> lines{{{"scene", now.scene}}, {{"chords", now.chords}}};
        for (int i = 0; i < 8; ++i)
            if (faders[i]) lines.push_back(faderLine(i, now.faders[i]));
        lines.push_back({{"light", LightRig::instance().getWholeState()}, {"dark", static_cast<int>(LightRig::instance().getLevels().dark)}});
        lines.push_back({{"lamps", light::Desk::instance().isSending()}});
        return lines;
    };
}

void SharedShow::tellClock() {
    const auto* time = RootTimeNode::instance();
    if (!time || mLink.getRole() != ShowLink::Role::Leader || time->getFixedStep() > 0.0f) return;
    ShowLink::Section section;
    const auto& score = Score::instance();
    if (const int index = score.sectionAt(time->getExactBeat()); index >= 0) section = {score.sections[index].name, score.sections[index].start()};
    mLink.tellClock(time->getExactBeat(), time->getBPM(), !Transport::instance().isPaused(), section);
}

void SharedShow::update() {
    mLink.reportError(Transport::instance().getError());
    mLink.poll();
    const bool exporting = isExporting();
    if (!exporting && !(mKept.empty() && mKeptFaders.empty())) {
        obey(std::exchange(mKept, nlohmann::json::object()));
        for (const auto& [index, value] : std::exchange(mKeptFaders, {})) obey({{"fader", nlohmann::json::array({index, value})}});
    }
    auto& rig = LightRig::instance();
    // Celui qui mène ne répond plus : ses lampes sont libres. Rien ne se rallume ici sans un clic, et s'il revient il les reprend.
    if (mLink.getRole() != ShowLink::Role::Follower || !mLink.isLinked()) LightConsent::instance().leaveTo({});
    if (mLink.getRole() != ShowLink::Role::Leader) {
        mToldLight = rig.getMark();
        mToldLamps = false;
        mToldShared = {};
        return;
    }
    if (exporting) return;      // ce qui a changé partira à la fin, d'un coup
    if (const auto gestures = rig.since(mToldLight); !gestures.empty()) mLink.tell({{"light", gestures}});
    if (const bool lamps = light::Desk::instance().isSending(); lamps != mToldLamps) mLink.tell({{"lamps", mToldLamps = lamps}});
    const auto now = StageState::look(mStage);
    if (now.scene != mTold.scene) mLink.tell({{"scene", now.scene}});
    if (now.chords != mTold.chords) mLink.tell({{"chords", now.chords}});
    for (int i = 0; i < 8; ++i)
        if (faders[i] && (!mToldShared[i] || now.faders[i] != mTold.faders[i])) mLink.tell(faderLine(i, now.faders[i]));
    mToldShared = faders;       // un fader qu'on vient de partager dit d'abord où il est
    mTold = now;
}

/// Garde un ordre pour la fin de l'export : le dernier de chaque sorte, et tous les gestes de lumière.
void SharedShow::keep(const nlohmann::json& order) {
    for (const auto& [name, what] : order.items()) {
        if (name == "fader" && what.is_array() && what.size() == 2 && what[0].is_number_integer()) mKeptFaders[what[0].get<int>()] = what[1];
        else if (name == "light" && what.is_array() && mKept.contains("light")) mKept["light"].insert(mKept["light"].end(), what.begin(), what.end());
        else mKept[name] = what;
    }
}

void SharedShow::obey(const nlohmann::json& order) {
    if (const auto scene = order.find("scene"); scene != order.end() && scene->is_string()) {
        StageState::showScene(scene->get<std::string>());
    }
    if (const auto chords = order.find("chords"); chords != order.end() && chords->is_array()) {
        for (const auto& chord : mStage.knownChords())
            StageState::setChord(mStage, chord, std::find(chords->begin(), chords->end(), chord) != chords->end());
    }
    if (const auto fader = order.find("fader"); fader != order.end() && fader->is_array() && fader->size() == 2 && (*fader)[0].is_number_integer() && (*fader)[1].is_number())
        mStage.moveFader((*fader)[0].get<int>(), std::clamp((*fader)[1].get<float>(), 0.0f, 1.0f));
    if (const auto light = order.find("light"); light != order.end() && light->is_array())
        for (const auto& gesture : *light)
            if (gesture.is_string() && LightRig::isAction(gesture.get<std::string>())) LightRig::instance().byHand(gesture.get<std::string>());
    // Un noir écrit dans la partition de celui qui mène se lève ici aussi avec la partition.
    if (const auto dark = order.find("dark"); dark != order.end() && dark->is_number_integer()) LightRig::instance().setDark(static_cast<LightRig::By>(std::clamp(dark->get<int>(), 0, 2)));
    if (const auto lamps = order.find("lamps"); lamps != order.end() && lamps->is_boolean())
        LightConsent::instance().leaveTo(lamps->get<bool>() ? mLink.getLeaderName() : std::string());
    if (const auto panic = order.find("panic"); panic != order.end() && panic->is_boolean() && onPanic) onPanic(panic->get<bool>());
}

nlohmann::json SharedShow::toJson() const {
    nlohmann::json shared = nlohmann::json::array();
    for (int i = 0; i < 8; ++i)
        if (faders[i]) shared.push_back(i + 1);
    return {{"sharedFaders", shared}};
}

void SharedShow::fromJson(const nlohmann::json& j) {
    faders = {};
    const auto shared = j.is_object() ? j.find("sharedFaders") : j.end();
    if (!j.is_object() || shared == j.end() || !shared->is_array()) return;
    for (const auto& one : *shared)
        if (one.is_number_integer() && one.get<int>() >= 1 && one.get<int>() <= 8) faders[static_cast<std::size_t>(one.get<int>() - 1)] = true;
}

} // namespace bbfx
