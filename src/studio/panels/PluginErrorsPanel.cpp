#include "PluginErrorsPanel.h"
#include "PanelText.h"
#include "../../core/Language.h"

#include <chrono>
#include <cstring>
#include <ctime>
#include <memory>
#include <string>

#include <imgui.h>

#include "../../plugin/PluginErrorLog.h"
#include "../../plugin/PluginManager.h"
#include "../ToastSystem.h"
#include "../commands/CommandManager.h"
#include "../commands/PluginCommands.h"

namespace bbfx {

namespace {

std::string formatTime(std::chrono::system_clock::time_point tp) {
    std::time_t t = std::chrono::system_clock::to_time_t(tp);
    char buf[32];
    std::strftime(buf, sizeof(buf), "%H:%M:%S", std::localtime(&t));
    return buf;
}

ImVec4 severityColor(PluginErrorLog::Severity s) {
    switch (s) {
        case PluginErrorLog::Severity::Info:    return {0.60f, 0.80f, 1.0f, 1.0f};
        case PluginErrorLog::Severity::Warning: return {1.00f, 0.85f, 0.30f, 1.0f};
        case PluginErrorLog::Severity::Error:   return {1.00f, 0.45f, 0.45f, 1.0f};
    }
    return {1.0f, 1.0f, 1.0f, 1.0f};
}

} // anonymous

void PluginErrorsPanel::render(bool* open) {
    if (!open || !*open) return;

    ImGui::SetNextWindowSize({ 680, 400 }, ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(trLabel("Plugin Errors##pmgr_err"), open)) {
        ImGui::End();
        return;
    }
    if (ImGui::IsWindowAppearing()) PluginErrorLog::instance().acknowledgeAll();       // montrées, donc vues

    // Toolbar
    const char* kSeverityLabels[] = { trLabel("All"), trLabel("Warning+"), trLabel("Error only") };
    ImGui::SetNextItemWidth(140.0f);
    ImGui::Combo(trLabel("Severity"), &mSeverityFilter, kSeverityLabels,
                  IM_ARRAYSIZE(kSeverityLabels));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(220.0f);
    ImGui::InputTextWithHint("##pluginFilter", tr("Plugin id filter"),
                              mPluginIdFilter, sizeof(mPluginIdFilter));
    sameLineIfFits(trLabel("Acknowledge all"));
    if (ImGui::SmallButton(trLabel("Acknowledge all"))) {
        PluginErrorLog::instance().acknowledgeAll();
    }
    sameLineIfFits(trLabel("Clear"));
    if (ImGui::SmallButton(trLabel("Clear"))) {
        PluginErrorLog::instance().clear();
    }

    ImGui::Separator();

    PluginErrorLog::Severity minSev = PluginErrorLog::Severity::Info;
    if (mSeverityFilter == 1) minSev = PluginErrorLog::Severity::Warning;
    if (mSeverityFilter == 2) minSev = PluginErrorLog::Severity::Error;

    auto entries = PluginErrorLog::instance().snapshot({}, PluginErrorLog::Severity::Info);
    const bool none = entries.empty();
    std::erase_if(entries, [&](const auto& e) { return static_cast<int>(e.severity) < static_cast<int>(minSev) || !containsText(e.pluginId, mPluginIdFilter); });
    if (entries.empty()) ImGui::TextDisabled("%s", none ? tr("(no plugin errors logged)") : tr("(no error matches this filter)"));

    // Render newest first
    for (auto it = entries.rbegin(); it != entries.rend(); ++it) {
        ImGui::PushID(static_cast<int>(std::distance(entries.rbegin(), it)));
        ImGui::TextColored(severityColor(it->severity), "[%s]",
                            tr(PluginErrorLog::severityName(it->severity)));
        ImGui::SameLine();
        ImGui::TextDisabled("%s", formatTime(it->timestamp).c_str());
        ImGui::SameLine();
        ImGui::Text("%s", it->pluginId.c_str());
        if (!it->context.empty()) {
            ImGui::SameLine();
            ImGui::TextDisabled("(%s)", it->context.c_str());
        }

        // Action: if the plugin is currently FAILED, offer a re-enable button.
        const auto* pinfo = PluginManager::instance().getPlugin(it->pluginId);
        if (pinfo && pinfo->state == PluginState::FAILED) {
            ImGui::SameLine();
            if (ImGui::SmallButton(trLabel("Re-enable"))) {
                // La même chose que la case du gestionnaire : un plugin en erreur est relu depuis son dossier, et Ctrl+Z l'éteint.
                CommandManager::instance().execute(std::make_unique<PluginEnableCommand>(it->pluginId));
                const auto* now = PluginManager::instance().getPlugin(it->pluginId);
                if (now && now->state == PluginState::ENABLED)
                    ToastSystem::instance().toast(trWith("Re-enabled {}", it->pluginId), ToastSeverity::Info, 3.0f);
                else
                    ToastSystem::instance().toast(trWith("Re-enable failed for {}", it->pluginId) + (now ? ": " + now->lastError : std::string()), ToastSeverity::Error, 6.0f);
            }
        }

        ImGui::Indent();
        ImGui::TextWrapped("%s", it->message.c_str());
        ImGui::Unindent();
        ImGui::Spacing();
        ImGui::PopID();
    }

    ImGui::End();
}

} // namespace bbfx
