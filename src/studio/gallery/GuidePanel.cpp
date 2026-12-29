#include "GuidePanel.h"
#include "../../core/Language.h"

#include <imgui.h>

#include <algorithm>

namespace bbfx {

namespace {
constexpr float kTurnAfter = 1.6f;      // le temps de lire « Done »
const ImVec4 kAccent{0.0f, 0.9f, 0.9f, 1.0f}, kGood{0.35f, 0.9f, 0.5f, 1.0f};
} // namespace

void GuidePanel::open(std::string title, std::vector<GuidePage> pages) {
    mTitle = std::move(title);
    mPages = std::move(pages);
    mPage = 0;
    mDone = false;
    mDoneFor = 0.0f;
}

void GuidePanel::turn(int pages) {
    const int wanted = mPage + pages;
    if (wanted >= getPageCount()) {
        close();
        if (onFinished) onFinished();
        return;
    }
    mPage = std::max(0, wanted);
    mDone = false;
    mDoneFor = 0.0f;
}

void GuidePanel::render() {
    if (!isOpen()) return;
    const auto* view = ImGui::GetMainViewport();
    const float width = ImGui::GetFontSize() * 27.0f;
    ImGui::SetNextWindowPos({view->WorkPos.x + view->WorkSize.x - 24.0f, view->WorkPos.y + view->WorkSize.y - 48.0f}, ImGuiCond_Appearing, {1.0f, 1.0f});
    ImGui::SetNextWindowSize({width, 0.0f}, ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {16.0f, 14.0f});
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.0f, 0.6f, 0.62f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.08f, 0.09f, 0.11f, 0.98f));
    bool open = true;
    const bool drawn = ImGui::Begin(trLabel("Guide"), &open, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(2);
    if (drawn) {
        const GuidePage& page = mPages[mPage];
        if (!mDone && page.done && page.done()) mDone = true;
        ImGui::TextDisabled(tr("%s  -  %d of %d"), mTitle.c_str(), mPage + 1, getPageCount());
        ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 1.4f);
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextColored(kAccent, "%s", page.title.c_str());
        ImGui::PopFont();
        ImGui::TextUnformatted(page.text.c_str());
        ImGui::PopTextWrapPos();
        ImGui::Dummy({0.0f, 4.0f});

        bool any = false;
        if (!page.nodes.empty() || !page.panel.empty()) {
            if (ImGui::Button(trLabel("Show me"))) {
                if (!page.panel.empty()) onShowPanel(page.panel);
                if (!page.nodes.empty()) onShowNodes(page.nodes);
            }
            any = true;
        }
        if (page.doIt && !mDone) {
            if (any) ImGui::SameLine();
            if (ImGui::Button(page.help.c_str())) page.doIt();
            any = true;
        }
        if (mDone) {
            if (any) ImGui::SameLine();
            ImGui::AlignTextToFramePadding();
            ImGui::TextColored(kGood, tr("Done"));
        }
        ImGui::Separator();
        ImGui::BeginDisabled(mPage == 0);
        const bool back = ImGui::Button(trLabel("Back"));
        ImGui::EndDisabled();
        const char* next = mPage + 1 == getPageCount() ? trLater("Finish") : page.done && !mDone ? trLater("Skip") : trLater("Next");
        const float size = ImGui::CalcTextSize(tr(next)).x + ImGui::GetStyle().FramePadding.x * 2.0f;
        ImGui::SameLine(ImGui::GetWindowWidth() - ImGui::GetStyle().WindowPadding.x - size - 8.0f);
        const bool forth = ImGui::Button(trLabel(next));
        // Une étape réussie passe d'elle-même à la suivante ; la dernière attend qu'on la ferme.
        if (mDone && mPage + 1 < getPageCount()) mDoneFor += std::min(ImGui::GetIO().DeltaTime, 0.1f);   // une image très longue ne se lit pas
        if (back) turn(-1);
        else if (forth || mDoneFor > kTurnAfter) turn(1);
    }
    ImGui::End();
    if (!open) close();
}

} // namespace bbfx
