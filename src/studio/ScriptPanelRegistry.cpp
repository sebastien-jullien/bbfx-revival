#include "ScriptPanelRegistry.h"
#include "../core/Language.h"

#include <algorithm>
#include <iostream>

#include <imgui.h>

#include "../plugin/PluginErrorLog.h"

namespace bbfx {

ScriptPanelRegistry& ScriptPanelRegistry::instance() {
    static ScriptPanelRegistry inst;
    return inst;
}

void ScriptPanelRegistry::registerPanel(const std::string& pluginId,
                                              const std::string& title,
                                              sol::main_function drawFn) {
    if (title.empty() || !drawFn.valid()) return;
    std::lock_guard<std::mutex> lock(mMutex);
    // Upsert: if a panel with that title already exists, replace the
    // callback but keep the visible flag (so hot-reload doesn't flicker).
    for (auto& e : mPanels) {
        if (e.pluginId == pluginId && e.title == title) {
            e.drawFn = std::move(drawFn);
            return;
        }
    }
    mPanels.push_back(Entry{ pluginId, title, std::move(drawFn), true });
}

void ScriptPanelRegistry::unregisterPanel(const std::string& title, const std::string& pluginId) {
    std::lock_guard<std::mutex> lock(mMutex);
    mPanels.erase(std::remove_if(mPanels.begin(), mPanels.end(),
        [&](const Entry& e) { return e.title == title && (pluginId.empty() || e.pluginId == pluginId); }),
        mPanels.end());
}

void ScriptPanelRegistry::unregisterByPlugin(const std::string& pluginId) {
    std::lock_guard<std::mutex> lock(mMutex);
    mPanels.erase(std::remove_if(mPanels.begin(), mPanels.end(),
        [&pluginId](const Entry& e) { return e.pluginId == pluginId; }),
        mPanels.end());
}

void ScriptPanelRegistry::drawAll() {
    std::vector<Entry> snapshot;
    {
        std::lock_guard<std::mutex> lock(mMutex);
        snapshot = mPanels;
    }
    for (auto& e : snapshot) {
        if (!e.visible || !e.drawFn.valid()) continue;
        bool open = true;
        // Le titre seul ne suffit pas : deux plugins peuvent avoir pris le même.
        if (ImGui::Begin((e.title + "###plugin/" + e.pluginId + "/" + e.title).c_str(), &open)) {
            const auto result = e.drawFn();
            std::string error;
            if (!result.valid()) error = result.get<sol::error>().what();
            if (!error.empty()) {
                ImGui::TextColored({1.0f, 0.3f, 0.3f, 1.0f}, tr("Panel callback error:"));
                ImGui::TextWrapped("%s", error.c_str());
            }
            if (error != e.lastError) {
                if (!error.empty()) {
                    std::cerr << "[ScriptPanel] " << e.title << ": " << error << std::endl;
                    PluginErrorLog::instance().push(e.pluginId, PluginErrorLog::Severity::Error, e.title + ": " + error, "panel");
                }
                std::lock_guard<std::mutex> lock(mMutex);
                for (auto& live : mPanels) if (live.pluginId == e.pluginId && live.title == e.title) live.lastError = error;
            }
        }
        ImGui::End();
        if (!open) {
            // User clicked X on the window — propagate into the entry.
            std::lock_guard<std::mutex> lock(mMutex);
            for (auto& live : mPanels) {
                if (live.pluginId == e.pluginId && live.title == e.title) { live.visible = false; break; }
            }
        }
    }
}

std::vector<ScriptPanelRegistry::Panel> ScriptPanelRegistry::panels() const {
    std::lock_guard<std::mutex> lock(mMutex);
    std::vector<Panel> out;
    for (const auto& e : mPanels) out.push_back({e.pluginId, e.title, e.visible});
    return out;
}

void ScriptPanelRegistry::setVisible(const std::string& pluginId, const std::string& title, bool on) {
    std::lock_guard<std::mutex> lock(mMutex);
    for (auto& e : mPanels)
        if (e.pluginId == pluginId && e.title == title) e.visible = on;
}

} // namespace bbfx
