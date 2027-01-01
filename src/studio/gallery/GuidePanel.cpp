#include "GuidePanel.h"
#include "../../core/Language.h"

#include <imgui_internal.h>

#include <algorithm>
#include <utility>

namespace bbfx {

namespace {
constexpr float kTurnAfter = 1.6f;      // le temps de lire « Done »
constexpr int kInFront = 5;             // images : un panneau qui s'ouvre se met devant une ou deux images plus tard
const ImVec4 kAccent{0.0f, 0.9f, 0.9f, 1.0f}, kGood{0.35f, 0.9f, 0.5f, 1.0f};
} // namespace

void GuidePanel::open(std::string title, std::vector<GuidePage> pages) {
    if (!isOpen()) mMoved = false;
    mOpened.clear();
    mTitle = std::move(title);
    mPages = std::move(pages);
    arrive(0);
}

void GuidePanel::arrive(int page) {
    mPage = page;
    mDone = mStays = false;
    mDoneFor = 0.0f;
    if (!isOpen()) return;
    const std::string& panel = getShown().panel;
    const std::string name = panel.substr(0, panel.find('/'));
    if (!mOpened.empty() && mOpened != name) onHidePanel(std::exchange(mOpened, {}));       // il couvrirait la vue et le graphe
    if (getShown().atOnce && showPanel(panel)) mOpened = name;
}

bool GuidePanel::showPanel(const std::string& panel) {
    mFront = kInFront;
    return onShowPanel(panel);
}

void GuidePanel::turn(int pages) {
    const int wanted = mPage + pages;
    if (wanted >= getPageCount()) {
        close();
        if (onFinished) onFinished();
        return;
    }
    arrive(std::max(0, wanted));
    mDone = mStays = pages < 0 && getShown().done && getShown().done();
}

void GuidePanel::render() {
    if (!isOpen()) return;
    const auto* view = ImGui::GetMainViewport();
    const float width = ImGui::GetFontSize() * 27.0f, bottom = view->WorkPos.y + view->WorkSize.y - 48.0f;
    const auto* before = ImGui::FindWindowByName(trLabel("Guide"));
    if (before && ImGui::GetCurrentContext()->MovingWindow == before) mMoved = true;
    // Il tient au coin du bas : une page plus longue monte, et ses boutons ne bougent pas.
    if (!mMoved) ImGui::SetNextWindowPos({view->WorkPos.x + view->WorkSize.x - 24.0f, bottom}, ImGuiCond_Always, {1.0f, 1.0f});
    ImGui::SetNextWindowSizeConstraints({width, 0.0f}, {width, std::max(bottom - view->WorkPos.y, 1.0f)});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {16.0f, 14.0f});
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.0f, 0.6f, 0.62f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.08f, 0.09f, 0.11f, 0.98f));
    bool open = true;
    const bool drawn = ImGui::Begin(trLabel("Guide"), &open, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(2);
    if (mFront > 0 && mFront--) ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
    // Déplacé, il garde sa place, sauf si la page plus longue le fait sortir par le bas.
    const float height = ImGui::GetWindowHeight();
    if (mMoved && height > mHeight && ImGui::GetWindowViewport() == view && ImGui::GetWindowPos().y + height > view->WorkPos.y + view->WorkSize.y)
        ImGui::SetWindowPos({ImGui::GetWindowPos().x, std::max(view->WorkPos.y, view->WorkPos.y + view->WorkSize.y - height)});
    mHeight = height;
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
                if (!page.panel.empty()) showPanel(page.panel);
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
        if (mDone && !mStays && mPage + 1 < getPageCount()) mDoneFor += std::min(ImGui::GetIO().DeltaTime, 0.1f);   // une image très longue ne se lit pas
        if (back) turn(-1);
        else if (forth || mDoneFor > kTurnAfter) turn(1);
    }
    ImGui::End();
    if (!open) close();
}

} // namespace bbfx
