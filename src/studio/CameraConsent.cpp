#include "CameraConsent.h"
#include "SettingsManager.h"
#include "ToastSystem.h"
#include "nodes/LiveCameraNode.h"
#include "../core/Animator.h"
#include "../core/Language.h"
#include "../core/Sha256.h"
#include "../video/Cameras.h"

#include <imgui.h>
#include <imgui_internal.h>

#include <algorithm>
#include <iostream>
#include <utility>

namespace bbfx {

static constexpr std::size_t kKept = 200;       // projets retenus, les plus récents

static bool isKnown(const std::string& path) {
    const auto& known = SettingsManager::instance().get().cameraProjects;
    return !path.empty() && !known.empty() && std::ranges::find(known, Sha256::hashFile(path)) != known.end();
}

static void remember(const std::string& path) {
    const auto mark = path.empty() ? std::string() : Sha256::hashFile(path);
    auto settings = SettingsManager::instance().get();
    auto& known = settings.cameraProjects;
    if (mark.empty() || std::ranges::find(known, mark) != known.end()) return;
    known.push_back(mark);
    if (known.size() > kKept) known.erase(known.begin(), known.end() - kKept);
    SettingsManager::instance().set(settings);
    SettingsManager::instance().save();
}

void CameraConsent::reset() {
    mAnswer = Answer::None;
    mShow = false;
    mPath.clear();
    Cameras::instance().allow(false);
}

void CameraConsent::opened(const std::string& path) {
    mPath = path;
    if (isKnown(path)) answer(true);
}

void CameraConsent::saved(const std::string& path) {
    mPath = path;
    if (mAnswer == Answer::Yes) remember(path);
}

void CameraConsent::answer(bool yes) {
    mAnswer = yes ? Answer::Yes : Answer::No;
    mShow = false;
    if (yes) remember(mPath);
    Cameras::instance().allow(yes);
    std::cout << "[Studio] Camera " << (yes ? "allowed" : "off") << " for this project" << std::endl;
}

void CameraConsent::leaveToCard() {
    if (mAnswer == Answer::None || mAnswer == Answer::Told) mAnswer = Answer::Asked;
}

bool CameraConsent::isSomeoneShown() {
    return Cameras::instance().isOn() || LiveCameraNode::isAnyLive();
}

void CameraConsent::follow(bool performing, bool exporting) {
    const auto& nodes = Animator::instance()->nodesOf<LiveCameraNode>();
    mWanted = std::ranges::any_of(nodes, [](const auto* node) { return node->isEnabled(); });
    if (!mWanted || exporting || (mAnswer != Answer::None && mAnswer != Answer::Told)) return;
    if (Cameras::instance().list().empty()) return;     // rien à allumer : le film joue, le nœud le dit
    if (!performing) {
        // Posée une fois : une fenêtre refermée sans réponse vaut un refus, et le témoin permet d'y revenir.
        mShow = true;
        mAnswer = Answer::Asked;
    } else if (std::exchange(mAnswer, Answer::Told) == Answer::None) {
        // Pendant un spectacle, une question cacherait l'image de commande : un message suffit.
        ToastSystem::instance().toast(tr("This project wants to use a camera: it stays off. Click \"Camera off\" to turn it on"), ToastSeverity::Warning, 8.0f);
    }
}

void CameraConsent::renderDialog() {
    static const char* const kTitle = trLater("Turn On the Camera?");
    if (mShow && !ImGui::GetTopMostPopupModal()) {       // une question à la fois : celle-ci attend
        mShow = false;
        ImGui::OpenPopup(kTitle);
    }
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, {0.5f, 0.5f});
    mOnScreen = ImGui::BeginPopupModal(trLabel(kTitle), nullptr, ImGuiWindowFlags_AlwaysAutoResize);
    if (!mOnScreen) return;
    // Autre projet ouvert entre-temps, ou réponse donnée ailleurs : une carte de l'assistant, le témoin.
    if (!mWanted || mAnswer != Answer::Asked) ImGui::CloseCurrentPopup();
    ImGui::TextColored({1.0f, 0.8f, 0.0f, 1.0f}, "%s", tr("This project shows the picture of a camera of this PC."));
    ImGui::Spacing();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextUnformatted(tr("What it films goes into the picture, and to the screens and programs that receive it. BBFx keeps nothing of it. "
                              "Until you turn it on, a film plays in its place."));
    ImGui::PopTextWrapPos();
    ImGui::Spacing();
    ImGui::TextDisabled("%s", tr("A yes is kept for this project on this PC."));
    ImGui::Separator();
    if (ImGui::Button(trLabel("Leave it off"))) {
        answer(false);
        ImGui::CloseCurrentPopup();
    }
    ImGui::SetItemDefaultFocus();
    ImGui::SameLine();
    if (ImGui::Button(trLabel("Turn it on"))) {
        answer(true);
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
}

void CameraConsent::press() { answer(!Cameras::instance().isAllowed()); }

void CameraConsent::renderLight(bool inBar) {
    auto& cameras = Cameras::instance();
    const bool on = isSomeoneShown();
    if (!on && (!mWanted || !cameras.isListed() || (cameras.list().empty() && !cameras.isAllowed()))) return;
    const bool allowed = cameras.isAllowed();
    const char* text = on ? tr("Camera on") : allowed ? tr("No camera answers") : tr("Camera off");
    const auto label = std::string(text) + "###CameraLight";
    if (!inBar) {
        const auto* screen = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos({screen->WorkPos.x + screen->WorkSize.x * 0.5f, screen->WorkPos.y + 4.0f}, ImGuiCond_Always, {0.5f, 0.0f});
        ImGui::SetNextWindowBgAlpha(0.75f);
        constexpr auto kPlain = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize
                              | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav;
        if (!ImGui::Begin("##CameraLight", nullptr, kPlain)) return ImGui::End();
        ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
    }
    const float size = ImGui::GetFontSize();
    const ImVec2 at = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddCircleFilled({at.x + size * 0.4f, at.y + ImGui::GetFrameHeight() * 0.5f}, size * 0.28f,
                                                on ? IM_COL32(255, 40, 40, 255) : IM_COL32(130, 130, 130, 255));
    ImGui::Dummy({size * 0.8f, ImGui::GetFrameHeight()});
    ImGui::SameLine(0.0f, 2.0f);
    if (inBar ? ImGui::MenuItem(label.c_str()) : ImGui::Button(label.c_str())) press();
    if (ImGui::IsItemHovered()) {
        if (on) ImGui::SetTooltip("%s", trWith("{} is filming. Click to turn it off", cameras.isOn() ? cameras.namesOn() : std::string(tr("The camera"))).c_str());
        else if (allowed) ImGui::SetTooltip("%s", tr("The camera is allowed for this project, but none answers. Click to leave it off"));
        else ImGui::SetTooltip("%s", tr("A film plays in place of the camera. Click to turn it on"));
    }
    if (!inBar) ImGui::End();
}

} // namespace bbfx
