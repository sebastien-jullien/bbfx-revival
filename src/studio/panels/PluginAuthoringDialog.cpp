#include "PluginAuthoringDialog.h"
#include "PanelText.h"
#include "../../core/Language.h"

#include <algorithm>
#include <cfloat>
#include <cstdio>
#include <utility>

#include <imgui.h>

#include "../../plugin/PluginAuthoringBackend.h"
#include "../../plugin/PluginManifest.h"
#include "../OpenExternal.h"
#include "../ToastSystem.h"

namespace bbfx {

static constexpr const char* kPopup = trLater("Plugin Authoring##pauth");

void PluginAuthoringDialog::open(Mode mode, nlohmann::json content, std::string origin) {
    mMode = mode;
    mContent = std::move(content);
    mOrigin = std::move(origin);
    mWritten.clear();
    mLastError.clear();
    mOverwrite = mIdEdited = false;
    mOpenRequested = true;   // ouverte ici, elle appartiendrait au menu et se fermerait avec lui
}

std::string PluginAuthoringDialog::blocker() const {
    const bool graph = mMode != Mode::OutputTemplate;
    if (graph && (!mContent.contains("nodes") || mContent["nodes"].empty())) return tr("There is no node to export.");
    if (!graph && mContent.empty()) return tr("There is no output to export.");
    if (!mName[0]) return tr("Give the plugin a name.");
    if (!PluginAuthoringBackend::isValidId(mId))
        return tr("The id needs two words of lowercase letters, digits or '-', joined by one dot.");
    if (PluginAuthoringBackend::exists(mId) && !mOverwrite) return tr("A plugin with this id is already installed.");
    return {};
}

void PluginAuthoringDialog::render() {
    if (std::exchange(mOpenRequested, false)) ImGui::OpenPopup(kPopup);
    const float width = std::max(640.0f, 40.0f * ImGui::GetFontSize());
    ImGui::SetNextWindowSizeConstraints({width, 0.0f}, {width, FLT_MAX});      // la hauteur suit ce qui s'y écrit
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, {0.5f, 0.5f});
    bool keepOpen = true;
    if (!ImGui::BeginPopupModal(trLabel(kPopup), &keepOpen, ImGuiWindowFlags_AlwaysAutoResize)) return;

    static const char* const kTitles[] = {trLater("Export Subgraph as Plugin"), trLater("Export Scene Preset Plugin"), trLater("Export Output Template Plugin")};
    ImGui::TextColored({0.3f, 0.9f, 1.0f, 1.0f}, "%s", tr(kTitles[static_cast<int>(mMode)]));
    if (mMode == Mode::OutputTemplate) ImGui::TextUnformatted(trCounted(static_cast<long long>(mContent.size()), "%d output", "%d outputs").c_str());
    else ImGui::TextUnformatted(trWith("{}: {}, {}", mOrigin, trCounted(static_cast<long long>(mContent["nodes"].size()), "%d node", "%d nodes"),
                                       trCounted(static_cast<long long>(mContent["links"].size()), "%d link", "%d links")).c_str());
    ImGui::TextDisabled("%s", mMode == Mode::Scene ? tr("Enabling the plugin replaces the open scene with this one.")
                            : mMode == Mode::Subgraph ? tr("Enabling the plugin adds these nodes to the open scene.")
                            : tr("Enabling the plugin replaces the outputs with these ones."));
    ImGui::Separator();

    if (!mWritten.empty()) {
        ImGui::TextColored({0.4f, 1.0f, 0.4f, 1.0f}, tr("Plugin written:"));
        ImGui::TextWrapped("%s", mWritten.c_str());
        ImGui::TextWrapped(tr("It is now in the Plugin Manager."));
        if (ImGui::Button(trLabel("Open folder"))) openFolder(mWritten);
        ImGui::SameLine();
        if (ImGui::Button(trLabel("Close"))) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
        return;
    }

    ImGui::PushItemWidth(width * 0.65f);
    ImGui::InputText(trLabel("Name"), mName, sizeof(mName));
    ImGui::InputText(trLabel("Author"), mAuthor, sizeof(mAuthor));
    if (!mIdEdited)
        std::snprintf(mId, sizeof(mId), "%s", mName[0] ? PluginAuthoringBackend::suggestId(mAuthor, mName).c_str() : "");
    if (ImGui::InputText(trLabel("Id"), mId, sizeof(mId))) { mIdEdited = mId[0] != 0; mOverwrite = false; }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("author.plugin-name"));
    ImGui::InputText(trLabel("Version"), mVersion, sizeof(mVersion));
    ImGui::InputTextMultiline(trLabel("Description"), mDescription, sizeof(mDescription), {0, 60});
    const auto& licenses = PluginManifest::licenses();
    if (ImGui::BeginCombo(trLabel("License"), licenses[mLicense].c_str())) {
        for (int i = 0; i < static_cast<int>(licenses.size()); ++i)
            if (ImGui::Selectable(licenses[i].c_str(), i == mLicense)) mLicense = i;
        ImGui::EndCombo();
    }
    if (PluginAuthoringBackend::exists(mId))
        ImGui::Checkbox(trLabel("Replace the installed plugin (the current one is kept aside)"), &mOverwrite);

    ImGui::PopItemWidth();

    ImGui::Separator();
    const auto why = blocker();
    ImGui::BeginDisabled(!why.empty());
    if (ImGui::Button(trLabel("Generate"))) generate();
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button(trLabel("Cancel"))) ImGui::CloseCurrentPopup();
    if (!why.empty()) quietText(why.c_str());
    if (!mLastError.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.4f, 0.4f, 1.0f));
        ImGui::TextWrapped(tr("Failed: %s"), mLastError.c_str());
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
    ToastSystem::instance().toast(trWith("Plugin exported: {}", meta.id), ToastSeverity::Info, 5.0f);
}

} // namespace bbfx
