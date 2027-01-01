#include "ToastSystem.h"

#include <imgui_internal.h>

#include <algorithm>
#include <iterator>

namespace bbfx {

ToastSystem& ToastSystem::instance() {
    static ToastSystem s;
    return s;
}

void ToastSystem::toast(const std::string& message, ToastSeverity severity, float durationSec) {
    mToasts.push_back({message, severity, durationSec, durationSec});
    // Trop de messages : une simple nouvelle part d'abord, la plus ancienne ; une erreur reste lisible.
    while (static_cast<int>(mToasts.size()) > kMaxToasts) {
        const auto last = std::prev(mToasts.end());
        const auto plain = std::find_if(mToasts.begin(), last, [](const Toast& t) { return t.severity == ToastSeverity::Info; });
        mToasts.erase(plain != last ? plain : mToasts.begin());
    }
}

void ToastSystem::render(ImVec2 corner) {
    if (mToasts.empty()) return;

    float dt = ImGui::GetIO().DeltaTime;
    float yOffset = corner.y;

    // Iterate in reverse (newest at bottom)
    for (int i = static_cast<int>(mToasts.size()) - 1; i >= 0; --i) {
        auto& t = mToasts[i];
        t.remaining -= dt;
        if (t.remaining <= 0) {
            mToasts.erase(mToasts.begin() + i);
            continue;
        }

        // Fade out in last 0.5s
        float alpha = (t.remaining < 0.5f) ? t.remaining / 0.5f : 1.0f;

        ImVec4 col;
        switch (t.severity) {
            case ToastSeverity::Info:    col = {0.2f, 0.5f, 0.8f, alpha}; break;
            case ToastSeverity::Warning: col = {0.8f, 0.7f, 0.2f, alpha}; break;
            case ToastSeverity::Error:   col = {0.9f, 0.2f, 0.2f, alpha}; break;
        }

        // Un message long passe à la ligne : jamais plus large que les deux tiers de la place.
        const float left = ImGui::GetMainViewport()->WorkPos.x;
        const float widest = std::max(200.0f, (corner.x - left) * 0.66f);
        const ImVec2 textSize = ImGui::CalcTextSize(t.message.c_str(), nullptr, false, widest);
        const float boxW = textSize.x + 20;
        const float boxH = textSize.y + 10;
        const float boxX = std::max(left, corner.x - boxW);
        float boxY = yOffset - boxH;

        ImGui::SetNextWindowPos({boxX, boxY});
        ImGui::SetNextWindowSize({boxW, boxH});
        ImGui::SetNextWindowBgAlpha(alpha * 0.85f);

        char winName[64];
        snprintf(winName, sizeof(winName), "##toast_%d", i);
        ImGui::Begin(winName, nullptr,
            ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
            ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoFocusOnAppearing |
            ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings);

        ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());      // devant la galerie et les panneaux flottants
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + widest);
        ImGui::TextColored(col, "%s", t.message.c_str());
        ImGui::PopTextWrapPos();
        ImGui::End();

        yOffset -= boxH + 5;
    }
}

} // namespace bbfx
