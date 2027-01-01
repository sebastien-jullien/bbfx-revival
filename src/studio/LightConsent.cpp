#include "LightConsent.h"
#include "LightPatch.h"
#include "SettingsManager.h"
#include "ToastSystem.h"
#include "nodes/ArtnetOutputNode.h"
#include "nodes/ArtnetVideoMapperNode.h"
#include "nodes/FixtureNode.h"
#include "../core/Animator.h"
#include "../core/Language.h"
#include "../core/PrimitiveNodes.h"
#include "../core/Sha256.h"
#include "../core/UserPaths.h"
#include "../light/Desk.h"
#include "../light/DmxSender.h"
#include "../light/DmxUniverses.h"

#include <imgui.h>
#include <imgui_internal.h>

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <utility>

namespace bbfx {

using light::Desk;
using light::DmxUniverses;

static constexpr std::size_t kKept = 200;       // projets retenus, les plus récents

LightConsent& LightConsent::instance() { static LightConsent one; return one; }

LightConsent::LightConsent() {
    DmxUniverses::instance().mayLeave = [this](const std::string& address) {
        const auto at = light::readEndpoint(address, 0);
        return !mSending || (at && mBoxes.contains(*at));
    };
}

/// Un modèle ou une démonstration du programme : l'accord donné sur lui vaudrait pour tous les projets qu'on en fait.
static bool isDelivered(const std::string& path) {
    std::error_code ec;
    const auto file = std::filesystem::weakly_canonical(path, ec);
    for (const auto& home : {UserPaths::programDir(), UserPaths::sourceDir()}) {
        if (home.empty()) continue;
        for (const char* folder : {"lua", "data", "resources"})
            if (const auto from = file.lexically_relative(std::filesystem::weakly_canonical(home / folder, ec)); !from.empty() && *from.begin() != "..") return true;
    }
    return false;
}

void LightConsent::remember(const std::string& path) {
    const auto mark = path.empty() ? std::string() : Sha256::hashFile(path);
    if (mark.empty()) return;
    auto settings = SettingsManager::instance().get();
    auto& known = settings.lightProjects;
    const auto before = known;
    std::erase(known, mark);
    if (path == mPath) std::erase(known, mMark);        // un projet n'a qu'une place : cent enregistrements n'effacent pas les autres
    known.push_back(mMark = mark);
    if (known.size() > kKept) known.erase(known.begin(), known.end() - kKept);
    if (known == before) return;
    SettingsManager::instance().set(settings);
    SettingsManager::instance().save();
}

// ── Boîtiers nommés par un nœud ──────────────────────────────────────────────

ParamDef* LightConsent::boxSetting(AnimationNode& node) {
    const char* setting = dynamic_cast<ArtnetOutputNode*>(&node) ? "dest_ip" : dynamic_cast<ArtnetVideoMapperNode*>(&node) ? "target_ip" : nullptr;
    return setting ? node.getParamSpec()->getParam(setting) : nullptr;
}

std::vector<LightConsent::Box> LightConsent::named() {
    std::vector<Box> all;
    const auto add = [&](AnimationNode& node, const char* universe) {
        const auto& address = boxSetting(node)->stringVal;
        if (const auto at = light::readEndpoint(address, 0); at && at->ip) all.push_back({address, node.getParamSpec()->getParam(universe)->intVal, *at});
    };
    for (auto* node : Animator::instance()->nodesOf<ArtnetOutputNode>()) add(*node, "universe");
    for (auto* node : Animator::instance()->nodesOf<ArtnetVideoMapperNode>()) add(*node, "start_universe");
    return all;
}

std::vector<LightConsent::Box> LightConsent::boxes() {
    std::vector<Box> all;
    for (const auto& one : DmxUniverses::instance().direct())
        if (const auto at = light::readEndpoint(one.address, 0)) all.push_back({one.address, one.remote, *at});
    for (auto& one : named())
        if (std::ranges::none_of(all, [&](const Box& other) { return other.at == one.at; })) all.push_back(std::move(one));
    return all;
}

std::vector<LightConsent::Box> LightConsent::unseen() const {
    auto all = boxes();
    std::erase_if(all, [&](const Box& one) { return mBoxes.contains(one.at); });
    return all;
}

bool LightConsent::hasRoute() {
    const auto routes = DmxUniverses::instance().routes();
    return std::ranges::any_of(routes, &LightPatch::leaves) || !boxes().empty();
}

/// Un boîtier du tableau « Boxes » y est écrit par une personne : un nœud qui le nomme aussi n'apporte rien de neuf.
void LightConsent::seeRoutes() {
    for (const auto& route : DmxUniverses::instance().routes())
        if (const auto at = light::readEndpoint(route.address, 0); at && route.enabled) mBoxes.insert(*at);
}

void LightConsent::follow() {
    if (!Desk::instance().isSending()) mSending = false;
    if (!mSending || isAsking() || !Desk::instance().mayReach()) return;
    seeRoutes();
    const auto asked = unseen();
    mShow = std::ranges::any_of(asked, [&](const Box& one) { return !mRefused.contains(one.at); });
}

// ── Accord ───────────────────────────────────────────────────────────────────

void LightConsent::send(bool on) {
    auto& desk = Desk::instance();
    mSending = on;
    if (on == desk.isSending()) return;
    desk.setSending(on);
    std::cout << "[Studio] Sending to the lamps: " << (on ? "on" : "off") << std::endl;
}

void LightConsent::reset() {
    send(false);
    DmxUniverses::instance().forget();      // même sans envoi : une machine laissée en marche par ce projet ne l'est pas dans le suivant
    mAgreed = mShow = false;
    mClose = mOnScreen;
    mBoxes.clear();
    mRefused.clear();
    mPath.clear();
    mMark.clear();
}

void LightConsent::opened(const std::string& path) {
    mPath = path.empty() || isDelivered(path) ? std::string() : path;
    const auto& known = SettingsManager::instance().get().lightProjects;
    const auto mark = mPath.empty() || known.empty() ? std::string() : Sha256::hashFile(mPath);
    mAgreed = !mark.empty() && std::ranges::find(known, mark) != known.end();
    mMark = mAgreed ? mark : std::string();
}

void LightConsent::built() {
    if (!mAgreed) return;
    for (const auto& one : named()) mBoxes.insert(one.at);
}

void LightConsent::saved(const std::string& path) {
    if (mAgreed && unseen().empty()) remember(path);
    mPath = path;
}

void LightConsent::press() {
    if (Desk::instance().isSending()) return send(false);
    if (!mHolder.empty()) {
        ToastSystem::instance().toast(trWith("{} leads the show and drives the lamps", mHolder), ToastSeverity::Warning, 6.0f);
        return;
    }
    if (!hasRoute()) {
        ToastSystem::instance().toast(tr("Say first where each universe goes: add a box"), ToastSeverity::Warning, 6.0f);
        if (onBoxes) onBoxes();
        return;
    }
    seeRoutes();
    if (mAgreed && unseen().empty()) {
        LightPatch::keepAddresses();        // les vraies lampes sont réglées : un groupe ajouté ou renommé ne les déplace plus
        send(true);
    } else mShow = true;
}

void LightConsent::answer(bool yes) {
    mShow = false;
    mClose = mOnScreen;
    mAgreed = yes;
    if (yes) {
        seeRoutes();
        for (const auto& one : boxes()) mBoxes.insert(one.at);
        mRefused.clear();
        remember(mPath);
    }
    send(yes && mHolder.empty());
}

void LightConsent::decline() {
    if (!mSending) return answer(false);
    mShow = false;
    mClose = mOnScreen;
    for (const auto& one : unseen()) mRefused.insert(one.at);
}

void LightConsent::leaveTo(const std::string& leader) {
    if (leader == mHolder) return;
    mHolder = leader;
    if (leader.empty() || !Desk::instance().isSending()) return;
    send(false);
    ToastSystem::instance().toast(trWith("{} now drives the lamps: this PC stops sending", leader), ToastSeverity::Warning, 8.0f);
}

// ── Ce qui arrive vraiment ───────────────────────────────────────────────────

/// Le boîtier que nomme un nœud, comme une ligne : pour lire son état.
static light::Route routeTo(const std::string& address, int universe) {
    light::Route route;
    route.address = address;
    route.remote = universe;
    return route;
}

bool LightConsent::isReaching() const {
    const auto& desk = Desk::instance();
    if (!desk.isSending() || !desk.mayReach()) return false;
    const auto fine = [](const light::Route& route) { return LightPatch::leaves(route) && light::DmxSender::instance().stateOf(route).error.empty(); };
    if (std::ranges::any_of(DmxUniverses::instance().routes(), fine)) return true;
    // Un script a pu nommer un boîtier sans rien lui donner depuis : il n'est atteint qu'une fois un paquet parti.
    return std::ranges::any_of(boxes(), [&](const Box& one) {
        const auto route = routeTo(one.address, one.universe);
        return (!mSending || mBoxes.contains(one.at)) && fine(route) && light::DmxSender::instance().stateOf(route).age >= 0.0;
    });
}

std::string LightConsent::whyNot() const {
    const auto& desk = Desk::instance();
    if (!mHolder.empty()) return trWith("{} drives the lamps", mHolder);
    if (!desk.isSending()) return tr("Nothing goes to the lamps");
    if (!desk.mayReach()) {
        const auto* time = RootTimeNode::instance();
        return time && time->getFixedStep() > 0.0f ? tr("Paused during the export") : tr("The network of the lamps is off on this PC");
    }
    auto routes = DmxUniverses::instance().routes();
    std::erase_if(routes, [](const light::Route& route) { return !LightPatch::leaves(route); });
    const auto named = boxes();
    for (const auto& one : named) if (mBoxes.contains(one.at)) routes.push_back(routeTo(one.address, one.universe));
    for (const auto& route : routes) if (auto error = light::DmxSender::instance().stateOf(route).error; !error.empty()) return error;
    // Le système confie un paquet à la passerelle sans rien dire : seule l'adresse montre qu'il se perd. L'envoi continue, car un
    // lieu peut avoir un vrai routeur.
    for (const auto& route : routes) {
        const auto to = light::readEndpoint(route.address, 0);
        if (!to || to->isHere() || to->isGroup()) continue;
        const auto cards = light::networkCards();
        if (cards.empty()) return tr("This PC is on no network: plug the cable of the box");
        if (light::isNear(to->ip, cards)) continue;
        std::string mine;
        for (const auto& card : cards) mine += (mine.empty() ? "" : ", ") + light::Endpoint{card.ip, 0}.address();
        return trWith("The box {} is not on the network of this PC, {}: give one of them an address that starts like the other", route.address, mine);
    }
    if (const auto left = LightPatch::now().unrouted(); !left.empty()) return trWith("Universes that go to no box: {}", LightPatch::rangesOf(left));
    for (const auto& one : named)
        if (mSending && !mBoxes.contains(one.at)) return trWith("Nothing goes to the box {} without your yes: stop sending, then send again", one.address);
    return {};
}

const char* LightConsent::lightText() {
    const auto& desk = Desk::instance();
    return desk.blackout ? tr("Blackout") : desk.isSending() && desk.mayReach() ? tr("Lamps on") : tr("Lamps off");
}

void LightConsent::renderDialog() {
    static const char* const kTitle = trLater("Send to the Real Lamps?");
    if (!mClose && mShow && !ImGui::GetTopMostPopupModal()) {       // une question à la fois : celle-ci attend
        mShow = false;
        ImGui::OpenPopup(kTitle);
    }
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, {0.5f, 0.5f});
    const bool was = std::exchange(mOnScreen, ImGui::BeginPopupModal(trLabel(kTitle), nullptr, ImGuiWindowFlags_AlwaysAutoResize));
    const bool gone = std::exchange(mClose, false);     // la question d'un autre projet : sa réponse n'aurait plus de sens
    if (!mOnScreen) {
        if (was && !gone && mSending) decline();        // refermée par Échap
        return;
    }
    if (gone) {
        ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
        mOnScreen = false;
        return;
    }
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextColored({1.0f, 0.8f, 0.0f, 1.0f}, "%s", tr("The lamps will light up and the moving heads will move, for real."));
    if (mSending) ImGui::TextUnformatted(tr("A node names a box you have not seen here yet. Nothing goes to it before your yes, and the other boxes go on."));
    ImGui::Spacing();
    int shown = 0;
    const auto tell = [&](const std::string& line) { if (++shown <= 8) ImGui::BulletText("%s", line.c_str()); };
    if (!mSending) for (const auto& route : DmxUniverses::instance().routes()) {
        if (!LightPatch::leaves(route)) continue;
        const auto where = route.address.empty() ? std::string(tr("the whole network")) : route.address;
        tell(trWith("Universe {}: {} {}, universe {}", route.universe, route.protocol == "sacn" ? "sACN" : "Art-Net", where, route.remote));
    }
    for (const auto& one : mSending ? unseen() : boxes()) tell(trWith("Art-Net node: {}, universe {}", one.address, one.universe));
    if (shown > 8) ImGui::TextDisabled(tr("and %d more"), shown - 8);
    ImGui::Spacing();
    if (std::ranges::any_of(LightPatch::now().lines, &LightPatch::Line::automatic))
        ImGui::TextUnformatted(tr("The addresses stay as they are now: a group added later will not move the others."));
    ImGui::TextUnformatted(tr("Check first that nobody stands near a moving head, looks into a beam or works on the cables."));
    if (const float limit = Desk::instance().flashLimit; limit > 0.0f)
        ImGui::TextUnformatted(trWith("The whole light flashes at most {} times per second.", static_cast<int>(limit + 0.5f)).c_str());
    else ImGui::TextColored({1.0f, 0.55f, 0.35f, 1.0f}, "%s", tr("The flash limit is off: fast flashes can trigger epileptic seizures."));
    ImGui::Spacing();
    ImGui::TextDisabled("%s", tr("A yes is kept for this project on this PC. When it opens again, sending waits for your click."));
    ImGui::PopTextWrapPos();
    ImGui::Separator();
    if (ImGui::Button(trLabel("Not now"))) {
        decline();
        ImGui::CloseCurrentPopup();
    }
    ImGui::SetItemDefaultFocus();
    ImGui::SameLine();
    if (ImGui::Button(trLabel("Send to the lamps"))) {
        LightPatch::keepAddresses();
        answer(true);
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
}

void LightConsent::renderLight() {
    const auto& desk = Desk::instance();
    const bool on = desk.isSending();
    if (!on && Animator::instance()->nodesOf<FixtureNode>().empty() && DmxUniverses::instance().direct().empty()) return;
    const auto why = whyNot();
    const float size = ImGui::GetFontSize();
    const ImVec2 at = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddCircleFilled({at.x + size * 0.4f, at.y + ImGui::GetFrameHeight() * 0.5f}, size * 0.28f,
        desk.blackout ? IM_COL32(255, 40, 40, 255) : !on ? IM_COL32(130, 130, 130, 255) : why.empty() ? IM_COL32(110, 230, 140, 255) : IM_COL32(255, 160, 60, 255));
    ImGui::Dummy({size * 0.8f, ImGui::GetFrameHeight()});
    ImGui::SameLine(0.0f, 2.0f);
    if (ImGui::MenuItem((std::string(lightText()) + "###LampsLight").c_str()) && onPanel) onPanel();
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", why.empty() ? tr("BBFx drives the real lamps. Click to open the light desk") : (why + ". " + tr("Click to open the light desk")).c_str());
}

} // namespace bbfx
