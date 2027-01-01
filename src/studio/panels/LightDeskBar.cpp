#include "LightDeskBar.h"
#include "PanelText.h"
#include "../LightConsent.h"
#include "../LightLooks.h"
#include "../LightRig.h"
#include "../ToastSystem.h"
#include "../commands/CommandManager.h"
#include "../nodes/FixtureNode.h"
#include "../../core/Animator.h"
#include "../../core/Language.h"
#include "../../light/Desk.h"
#include "../../light/DmxUniverses.h"

#include <imgui.h>
#include <imgui_stdlib.h>

#include <algorithm>
#include <cmath>
#include <format>
#include <utility>

namespace bbfx {

using light::Desk;

static constexpr ImVec4 kGood{0.45f, 0.9f, 0.55f, 1.0f}, kBad{1.0f, 0.55f, 0.35f, 1.0f};
static constexpr float kSafeLimit = 4.0f;               // au-delà, un avertissement

/// Un bouton qui garde sa couleur tant que ce qu'il commande est actif.
static bool lampButton(const char* label, bool on, ImVec4 color, float width = 0.0f) {
    if (on) {
        ImGui::PushStyleColor(ImGuiCol_Button, color);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, {color.x * 1.15f, color.y * 1.15f, color.z * 1.15f, 1.0f});
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, color);
        ImGui::PushStyleColor(ImGuiCol_Text, {1.0f, 1.0f, 1.0f, 1.0f});
    }
    const bool pressed = wideButton(label, width);
    if (on) ImGui::PopStyleColor(4);
    return pressed;
}

static int sFlashHeld = -1;             // dernière image d'ImGui où un bouton Flash était tenu ; -1 : aucun

void LightDeskBar::letGo() {
    if (sFlashHeld < 0 || sFlashHeld == ImGui::GetFrameCount()) return;
    sFlashHeld = -1;
    LightRig::instance().byHand("flash:off");
}

bool LightDeskBar::isNeeded() {
    return Desk::instance().isSending() || !Animator::instance()->nodesOf<FixtureNode>().empty() || !light::DmxUniverses::instance().direct().empty();
}

void LightDeskBar::render() {
    ImGui::PushID("desk");
    renderSending();
    renderLevels();
    renderFlashLimit();
    renderLooks();
    ImGui::PopID();
}

void LightDeskBar::renderSending() {
    auto& consent = LightConsent::instance();
    const bool on = Desk::instance().isSending();
    const auto why = consent.whyNot();
    if (lampButton(trLabel(on ? "Stop sending" : "Send to the lamps"), on, why.empty() ? ImVec4{0.12f, 0.5f, 0.24f, 1.0f} : ImVec4{0.6f, 0.36f, 0.08f, 1.0f})) consent.press();
    note("lamps");
    ImGui::SetItemTooltip("%s", on ? tr("The lamps go dark, then nothing more is sent") : tr("Drives the real lamps through the boxes. BBFx asks first"));
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::PushTextWrapPos(0.0f);
    if (on && why.empty()) ImGui::TextColored(kGood, "%s", tr("The lamps follow the show"));
    else if (on) ImGui::TextColored(kBad, "%s", why.c_str());
    else ImGui::TextDisabled("%s", why.c_str());
    ImGui::PopTextWrapPos();
}

void LightDeskBar::renderLevels() {
    auto& rig = LightRig::instance();
    const auto& desk = Desk::instance();
    float master = desk.master * 100.0f;
    const bool dark = desk.blackout || desk.master <= 0.0f;     // la première raison d'un « rien ne s'allume »
    if (dark) ImGui::PushStyleColor(ImGuiCol_FrameBg, {0.45f, 0.08f, 0.08f, 1.0f});
    ImGui::SetNextItemWidth(std::max(ImGui::GetFontSize() * 9.0f, ImGui::GetContentRegionAvail().x * 0.3f));
    if (ImGui::SliderFloat(trLabel("Master"), &master, 0.0f, 100.0f, "%.0f %%", ImGuiSliderFlags_AlwaysClamp)) rig.byHand(std::format("master:{:g}", master / 100.0f));
    if (dark) ImGui::PopStyleColor();
    note("master");
    ImGui::SetItemTooltip("%s", tr("Every lamp at once, on the picture and for real. Right-click: back to full"));
    if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) rig.byHand("master:1");

    sameLineIfFits(trLabel("Blackout"));
    if (lampButton(trLabel("Blackout"), desk.blackout, {0.75f, 0.1f, 0.1f, 1.0f})) rig.byHand("blackout");
    note("blackout");
    ImGui::SetItemTooltip("%s (%s)", tr("Every light off, the motors stay where they are"), trKeys("Ctrl+Shift+B"));
    sameLineIfFits(trLabel("Freeze"));
    if (lampButton(trLabel("Freeze"), desk.frozen, {0.12f, 0.36f, 0.66f, 1.0f})) rig.byHand("freeze");
    note("freeze");
    ImGui::SetItemTooltip("%s", tr("The real lamps hold what they do now, while the picture goes on"));
    sameLineIfFits(trLabel("Flash"));
    lampButton(trLabel("Flash"), desk.flash, {0.75f, 0.7f, 0.55f, 1.0f});
    note("flash");
    if (ImGui::IsItemActivated()) rig.byHand("flash:on");
    if (ImGui::IsItemActive()) sFlashHeld = ImGui::GetFrameCount();
    ImGui::SetItemTooltip("%s", tr("Every lamp at full while the button is held"));
}

void LightDeskBar::renderFlashLimit() {
    static constexpr float kSteps[] = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 8.0f, 10.0f, 15.0f, 25.0f, 0.0f};
    const float limit = Desk::instance().flashLimit;
    const auto said = [](float value) { return value > 0.0f ? trWith("{} per second", std::format("{:g}", value)) : std::string(tr("No limit")); };
    const bool risky = limit <= 0.0f || limit > kSafeLimit;
    if (risky) ImGui::PushStyleColor(ImGuiCol_Text, kBad);
    ImGui::SetNextItemWidth(ImGui::CalcTextSize(tr("No limit")).x + ImGui::CalcTextSize("25").x + ImGui::GetFontSize() * 4.0f);
    if (ImGui::BeginCombo(trLabel("Flash limit"), said(limit).c_str())) {
        for (const float step : kSteps) {
            const auto label = said(step) + (step > 0.0f ? std::format("###limit{:g}", step) : "###limit0");
            if (!ImGui::Selectable(label.c_str(), step == limit) || step == limit) continue;
            if (step > 0.0f && step <= kSafeLimit) LightRig::setFlashLimit(step);
            else {
                mWantedLimit = step > 0.0f ? step : -1.0f;
                mAskLimit = true;
            }
        }
        ImGui::EndCombo();
    }
    if (risky) ImGui::PopStyleColor();
    note("flash_limit");
    if (!ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId))
        ImGui::SetItemTooltip("%s", tr("How many times per second the whole light may flash, on the real lamps"));

    static const char* const kTitle = trLater("Allow Faster Flashes?");
    if (std::exchange(mAskLimit, false)) ImGui::OpenPopup(kTitle);
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, {0.5f, 0.5f});
    if (!ImGui::BeginPopupModal(trLabel(kTitle), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) return;
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextColored({1.0f, 0.8f, 0.0f, 1.0f}, "%s", tr("Fast flashes can trigger epileptic seizures, even in people who never had one."));
    ImGui::Spacing();
    ImGui::TextUnformatted(tr("Four flashes per second is the usual limit in front of an audience. Above it, warn the public at the entrance and on the posters."));
    ImGui::PopTextWrapPos();
    ImGui::Separator();
    if (ImGui::Button(trLabel("Keep the limit"))) ImGui::CloseCurrentPopup();
    ImGui::SetItemDefaultFocus();
    ImGui::SameLine();
    const auto allow = (mWantedLimit < 0.0f ? std::string(tr("Remove the limit")) : trWith("Allow {} per second", std::format("{:g}", mWantedLimit))) + "###allow";
    if (ImGui::Button(allow.c_str())) {
        LightRig::setFlashLimit(std::max(mWantedLimit, 0.0f));
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
}

// ── Looks ────────────────────────────────────────────────────────────────────

void LightDeskBar::drawLook(ImDrawList& list, ImVec2 from, ImVec2 to, const std::string& look) {
    const float wide = to.x - from.x, high = to.y - from.y;
    list.AddRectFilled(from, to, IM_COL32(12, 13, 18, 255), 3.0f);
    const auto& dots = LightRig::instance().pictureOf(look);
    const float radius = std::clamp(high * (dots.size() > 24 ? 0.055f : 0.085f), 1.5f, 6.0f);
    for (const auto& dot : dots) {
        const ImVec2 at{from.x + wide * static_cast<float>(dot.x) * 0.01f, from.y + high * static_cast<float>(dot.y) * 0.01f};
        const int red = static_cast<int>(dot.rgb >> 16 & 0xFF), green = static_cast<int>(dot.rgb >> 8 & 0xFF), blue = static_cast<int>(dot.rgb & 0xFF);
        if (std::max({red, green, blue}) < 16) list.AddCircle(at, radius * 0.8f, IM_COL32(70, 72, 80, 255));
        else {
            list.AddCircleFilled(at, radius * 2.0f, IM_COL32(red, green, blue, 50));
            list.AddCircleFilled(at, radius, IM_COL32(red, green, blue, 255));
        }
    }
}

void LightDeskBar::putOnPads(const std::vector<std::string>& looks) const {
    std::vector<std::string> actions;
    for (const auto& look : looks) actions.push_back("look:" + look);
    const int page = toPads(actions);
    ToastSystem::instance().toast(looks.size() == 1 ? trWith("{} is on a pad of the Performance mode, page {}", Language::instance().partName(looks.front()), page)
                                                    : trWith("The looks are on pads of the Performance mode, page {}", page), ToastSeverity::Info, 4.0f);
}

void LightDeskBar::renderLooks() {
    auto& rig = LightRig::instance();
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(tr("Looks"));
    ImGui::SetItemTooltip("%s", tr("What every lamp does right now, kept under a name and called back in one click"));
    sameLineIfFits(trLabel("Keep this look"));
    if (ImGui::Button(trLabel("Keep this look"))) rig.storeLook(LightRig::freeLookName());
    note("keep_look");
    const auto names = LightLooks::instance().names();
    std::vector<std::string> padless;
    if (toPads && isOnPad) for (const auto& name : names) if (!isOnPad("look:" + name)) padless.push_back(name);
    if (!padless.empty()) {
        sameLineIfFits(trLabel("All on pads"));
        if (ImGui::Button(trLabel("All on pads"))) putOnPads(padless);
        note("looks_to_pads");
        ImGui::SetItemTooltip("%s", tr("Each look that has no pad yet takes a free one, in the Performance mode"));
    }
    const float room = ImGui::GetFontSize() * 6.0f;
    sameLineIfFits(room + ImGui::CalcTextSize(tr("Fade time")).x + ImGui::GetStyle().ItemInnerSpacing.x);
    auto fade = static_cast<float>(rig.fade);
    ImGui::SetNextItemWidth(room);
    if (ImGui::DragFloat(trLabel("Fade time"), &fade, 0.05f, 0.0f, 64.0f, tr("%.1f beats"), ImGuiSliderFlags_AlwaysClamp)) rig.fade = std::round(fade * 10.0f) / 10.0f;      // le pas montré
    if (ImGui::IsItemActivated()) mFadeBefore = rig.fade;
    if (ImGui::IsItemDeactivatedAfterEdit() && mFadeBefore != rig.fade)
        CommandManager::instance().keep(std::make_unique<LambdaCommand>(tr("Fade of the looks"), [now = rig.fade] { LightRig::instance().fade = now; },
                                                                        [before = mFadeBefore] { LightRig::instance().fade = before; }));
    note("look_fade");
    ImGui::SetItemTooltip("%s", tr("How long the lamps take from one look to the next"));

    if (names.empty()) return;
    // Sur une seule rangée tant que les noms se lisent : une rangée de plus prendrait la place des pads.
    const float em = ImGui::GetFontSize(), count = static_cast<float>(names.size()), apart = ImGui::GetStyle().ItemSpacing.x * (count - 1.0f);
    const float width = std::clamp(std::floor((ImGui::GetContentRegionAvail().x - apart) / count) - 1.0f, em * 3.6f, em * 5.6f), high = width * 0.56f, line = ImGui::GetTextLineHeight();
    auto& list = *ImGui::GetWindowDrawList();
    for (std::size_t i = 0; i < names.size(); ++i) {
        const auto& name = names[i];
        const auto shown = Language::instance().partName(name);     // un modèle livré appelle ses états « Verse », « Chorus »
        if (i) sameLineIfFits(width);
        ImGui::PushID(name.c_str());
        const ImVec2 at = ImGui::GetCursorScreenPos();
        if (ImGui::InvisibleButton("##look", {width, high + line + 4.0f})) rig.byHand("look:" + name);
        note("look");
        const bool on = rig.getLook() == name, hovered = ImGui::IsItemHovered();
        drawLook(list, at, {at.x + width, at.y + high}, name);
        list.AddRect(at, {at.x + width, at.y + high}, on ? IM_COL32(255, 205, 90, 255) : hovered ? IM_COL32(200, 200, 210, 255) : IM_COL32(80, 82, 92, 255), 3.0f, 0, on ? 2.0f : 1.0f);
        list.AddText({at.x + 1.0f, at.y + high + 2.0f}, ImGui::GetColorU32(ImGuiCol_Text), fitText(shown, width - 2.0f).c_str());
        ImGui::SetItemTooltip("%s\n%s", shown.c_str(), tr("Click: call it. Right-click: more"));
        if (ImGui::BeginPopupContextItem("##more")) {
            if (ImGui::MenuItem(trLabel("Keep what is lit now under this name"))) rig.storeLook(name);
            if (toPads && ImGui::MenuItem(trLabel("Put it on a free pad"))) putOnPads({name});
            if (ImGui::BeginMenu(trLabel("Way of its fade"))) {
                static const char* const kWays[] = {trLater("Everywhere at once"), trLater("From left to right"), trLater("From right to left"), trLater("From the center outwards"),
                                                    trLater("From the edges inwards"), trLater("From bottom to top"), trLater("From top to bottom")};
                const auto& ways = LightLooks::travelNames();
                const auto way = LightLooks::instance().getTravel(name);
                for (std::size_t w = 0; w < ways.size() && w < std::size(kWays); ++w)
                    if (ImGui::MenuItem(trLabel(kWays[w]), nullptr, ways[w] == way)) rig.setTravel(name, ways[w]);
                ImGui::EndMenu();
            }
            if (mRenamed != name) {
                mRenamed = name;
                mNewName = shown;
            }
            ImGui::SetNextItemWidth(ImGui::GetFontSize() * 11.0f);
            if (ImGui::InputText(trLabel("Name"), &mNewName, ImGuiInputTextFlags_EnterReturnsTrue)) {
                if (mNewName != shown) rig.renameLook(name, Language::instance().partCalled(mNewName));         // elle dit elle-même pourquoi un nom est refusé
                mRenamed.clear();
                ImGui::CloseCurrentPopup();
            }
            ImGui::Separator();
            if (ImGui::MenuItem(trLabel("Delete this look"))) rig.removeLook(name);
            ImGui::EndPopup();
        } else if (mRenamed == name) mRenamed.clear();
        ImGui::PopID();
    }
}

} // namespace bbfx
