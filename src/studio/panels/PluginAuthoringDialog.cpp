#include "PluginAuthoringDialog.h"

#include <cstdio>

#include <imgui.h>

#include "../../plugin/PluginAuthoringBackend.h"
#include "../../plugin/PluginManifest.h"
#include "../OpenExternal.h"
#include "../ToastSystem.h"

namespace bbfx {

static constexpr const char* kPopup = "Plugin Authoring##pauth";

void PluginAuthoringDialog::open(Mode mode, nlohmann::json content, std::string origin) {
    mMode = mode;
    mContent = std::move(content);
    mOrigin = std::move(origin);
    mWritten.clear();
    mLastError.clear();
    mOverwrite = false;
    mOpenRequested = true;   // ouverte ici, elle appartiendrait au menu et se fermerait avec lui
}

std::string PluginAuthoringDialog::blocker() const {
    const bool graph = mMode != Mode::OutputTemplate;
    if (graph && (!mContent.contains("nodes") || mContent["nodes"].empty())) return "There is no node to export.";
    if (!graph && mContent.empty()) return "There is no output to export.";
    if (!mName[0]) return "Give the plugin a name.";
    if (!PluginAuthoringBackend::isValidId(mId))
        return "The id needs two words of lowercase letters, digits or '-', joined by one dot.";
    if (PluginAuthoringBackend::exists(mId) && !mOverwrite) return "A plugin with this id is already installed.";
    return {};
}

void PluginAuthoringDialog::render() {
    if (std::exchange(mOpenRequested, false)) ImGui::OpenPopup(kPopup);
    ImGui::SetNextWindowSize({640, 0}, ImGuiCond_Appearing);
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, {0.5f, 0.5f});
    bool keepOpen = true;
    if (!ImGui::BeginPopupModal(kPopup, &keepOpen)) return;

    static const char* const kTitles[] = {"Export Subgraph as Plugin", "Export Scene Preset Plugin", "Export Output Template Plugin"};
    ImGui::TextColored({0.3f, 0.9f, 1.0f, 1.0f}, "%s", kTitles[static_cast<int>(mMode)]);
    if (mMode == Mode::OutputTemplate) ImGui::Text("%zu output(s)", mContent.size());
    else ImGui::Text("%s: %zu node(s), %zu link(s)", mOrigin.c_str(), mContent["nodes"].size(), mContent["links"].size());
    ImGui::TextDisabled("%s", mMode == Mode::Scene ? "Enabling the plugin replaces the open scene with this one."
                            : mMode == Mode::Subgraph ? "Enabling the plugin adds these nodes to the open scene."
                            : "Enabling the plugin replaces the outputs with these ones.");
    ImGui::Separator();

    if (!mWritten.empty()) {
        ImGui::TextColored({0.4f, 1.0f, 0.4f, 1.0f}, "Plugin written:");
        ImGui::TextWrapped("%s", mWritten.c_str());
        ImGui::TextWrapped("It is now in the Plugin Manager.");
        if (ImGui::Button("Open folder")) openFolder(mWritten);
        ImGui::SameLine();
        if (ImGui::Button("Close")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
        return;
    }

    ImGui::InputText("Name", mName, sizeof(mName));
    ImGui::InputText("Author", mAuthor, sizeof(mAuthor));
    if (!mIdEdited)
        std::snprintf(mId, sizeof(mId), "%s", mName[0] ? PluginAuthoringBackend::suggestId(mAuthor, mName).c_str() : "");
    if (ImGui::InputText("Id", mId, sizeof(mId))) { mIdEdited = mId[0] != 0; mOverwrite = false; }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("author.plugin-name");
    ImGui::InputText("Version", mVersion, sizeof(mVersion));
    ImGui::InputTextMultiline("Description", mDescription, sizeof(mDescription), {0, 60});
    const auto& licenses = PluginManifest::licenses();
    if (ImGui::BeginCombo("License", licenses[mLicense].c_str())) {
        for (int i = 0; i < static_cast<int>(licenses.size()); ++i)
            if (ImGui::Selectable(licenses[i].c_str(), i == mLicense)) mLicense = i;
        ImGui::EndCombo();
    }
    if (PluginAuthoringBackend::exists(mId))
        ImGui::Checkbox("Replace the installed plugin (the current one is kept aside)", &mOverwrite);

    ImGui::Separator();
    const auto why = blocker();
    ImGui::BeginDisabled(!why.empty());
    if (ImGui::Button("Generate")) generate();
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();
    if (!why.empty()) {
        ImGui::SameLine();
        ImGui::TextDisabled("%s", why.c_str());
    }
    if (!mLastError.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.4f, 0.4f, 1.0f));
        ImGui::TextWrapped("Failed: %s", mLastError.c_str());
        ImGui::PopStyleColor();
    }
    ImGui::EndPopup();
}

void PluginAuthoringDialog::generate() {
    mLastError.clear();
    PluginAuthoringBackend::Metadata meta;
    meta.id          = mId;
    meta.name        = mName;
    meta.version     = mVersion;
    meta.author      = mAuthor;
    meta.description = mDescription;
    meta.license     = PluginManifest::licenses()[mLicense];
    meta.overwrite   = mOverwrite;

    const auto write = mMode == Mode::Subgraph ? &PluginAuthoringBackend::exportSubgraph
                     : mMode == Mode::Scene    ? &PluginAuthoringBackend::exportScenePreset
                                               : &PluginAuthoringBackend::exportOutputTemplate;
    const auto dir = write(meta, mContent, &mLastError);
    if (dir.empty()) return;
    mWritten = dir.string();
    mIdEdited = false;
    ToastSystem::instance().toast("Plugin exported: " + meta.id, ToastSeverity::Info, 5.0f);
}

} // namespace bbfx
