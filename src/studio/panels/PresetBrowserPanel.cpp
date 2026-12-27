#include "PresetBrowserPanel.h"

#include "PanelText.h"
#include "../Debugger.h"
#include "../ResourceEnumerator.h"
#include "../../core/UserPaths.h"
#include "../../plugin/PluginManager.h"
#include "../../plugin/PluginRegistry.h"

#include <imgui.h>
#include <imgui_stdlib.h>
#include <sol/sol.hpp>

#include <algorithm>

namespace bbfx {

static constexpr int kReadPerFrame = 4;         // un script prend une fraction de milliseconde

const char* PresetBrowserPanel::titleOf(Group group) {
    static constexpr const char* titles[] = {"Effects", "Scenes", "My Presets", "Plugins", "Classics"};
    return titles[static_cast<int>(group)];
}

std::vector<std::pair<std::string, std::size_t>> PresetBrowserPanel::groups() const {
    std::vector<std::pair<std::string, std::size_t>> all;
    for (const auto& [group, families] : mTree) {
        std::size_t count = 0;
        for (const auto& [family, presets] : families) count += presets.size();
        all.emplace_back(titleOf(group), count);
    }
    return all;
}

void PresetBrowserPanel::sort() {
    const auto& names = ResourceEnumerator::listPresets();
    std::vector<std::string> plugged;
    for (const auto& id : PluginManager::instance().listPlugins()) {
        const auto* plugin = PluginManager::instance().getPlugin(id);
        if (!plugin || plugin->state != PluginState::ENABLED) continue;
        for (const auto& name : PluginRegistry::instance().presetsOf(id)) plugged.push_back(name);
    }
    if (mSorted && names == mListed && plugged == mPlugged) return;

    int left = kReadPerFrame;
    const auto saved = UserPaths::documentsDir("presets").string();
    for (const auto& name : names) {
        if (mRead.contains(name)) continue;
        if (left-- == 0) break;
        const auto file = ResourceEnumerator::presetFile(name);
        Read read{Group::Classics, "Other", {name, name, "", ""}};
        std::string words;
        if (auto result = mLua.safe_script_file(file, sol::script_pass_on_error); result.valid() && result.get_type() == sol::type::table) {
            const sol::table found = result.get<sol::table>();
            read.family = found.get_or<std::string>("category", read.family);
            read.preset.about = found.get_or<std::string>("description", "");
            // Les presets de la 3.6 sont faits de nœuds écrits un à un ; ceux d'avant, d'une fonction.
            if (found["nodes"].get_type() == sol::type::table) {
                read.group = file.starts_with("lua/scenes/") ? Group::Scenes : Group::Effects;
                read.preset.title = found.get_or<std::string>("name", name);
            }
            if (found["tags"].get_type() == sol::type::table)
                for (const auto& [index, tag] : found.get<sol::table>("tags"))
                    if (tag.get_type() == sol::type::string) words += ' ' + tag.as<std::string>();
        }
        if (file.starts_with(saved)) read.group = Group::Mine;
        read.preset.words = name + ' ' + read.preset.title + ' ' + read.family + ' ' + read.preset.about + words;
        mRead.emplace(name, std::move(read));
    }

    mListed = names;
    mPlugged = plugged;
    mTree.clear();
    mSorted = true;
    for (const auto& name : names) {
        const auto known = mRead.find(name);
        if (known == mRead.end()) mSorted = false;
        else mTree[known->second.group][known->second.group == Group::Scenes ? std::string() : known->second.family].push_back(known->second.preset);
    }
    for (const auto& id : PluginManager::instance().listPlugins()) {
        const auto* plugin = PluginManager::instance().getPlugin(id);
        if (!plugin || plugin->state != PluginState::ENABLED) continue;
        for (const auto& name : PluginRegistry::instance().presetsOf(id)) {
            const auto title = name.starts_with(id + ".") ? name.substr(id.size() + 1) : name;
            mTree[Group::Plugins][plugin->manifest.name].push_back({name, title, "", name + ' ' + plugin->manifest.name});
        }
    }
    for (auto& [group, families] : mTree)
        for (auto& [family, presets] : families)
            std::sort(presets.begin(), presets.end(), [](const Preset& a, const Preset& b) { return a.title < b.title; });
}

void PresetBrowserPanel::render() {
    if (ImGui::Begin("Presets")) {
        // Les dossiers ne sont relus que deux fois par seconde une fois tout rangé.
        if (!mSorted || ImGui::GetTime() >= mNextLook) {
            sort();
            mNextLook = ImGui::GetTime() + 0.5;
        }
        ImGui::SetNextItemWidth(-1);
        ImGui::InputTextWithHint("##search", "Search presets...", &mSearch);
        ImGui::BeginChild("list");
        bool any = false;
        for (const auto& [group, families] : mTree) {
            std::size_t count = 0;
            for (const auto& [family, presets] : families)
                count += static_cast<std::size_t>(std::count_if(presets.begin(), presets.end(), [this](const Preset& one) { return containsText(one.words, mSearch); }));
            if (count == 0) continue;
            any = true;
            const char* title = titleOf(group);
            // Une recherche ouvre tout ce qui répond.
            if (!mSearch.empty()) ImGui::SetNextItemOpen(true);
            const auto flags = group == Group::Classics ? ImGuiTreeNodeFlags_None : ImGuiTreeNodeFlags_DefaultOpen;
            if (!ImGui::CollapsingHeader((std::string(title) + " (" + std::to_string(count) + ")###" + title).c_str(), flags)) continue;
            if (group == Group::Classics) ImGui::TextDisabled("From before version 3.6.0");
            ImGui::PushID(title);
            for (const auto& [family, presets] : families) renderFamily(family, presets);
            ImGui::PopID();
        }
        if (!any) ImGui::TextDisabled(mSorted ? "No preset matches." : "Reading...");
        ImGui::EndChild();
    }
    ImGui::End();
}

void PresetBrowserPanel::renderFamily(const std::string& family, const std::vector<Preset>& presets) {
    if (std::none_of(presets.begin(), presets.end(), [this](const Preset& one) { return containsText(one.words, mSearch); })) return;
    if (!family.empty()) {
        if (!mSearch.empty()) ImGui::SetNextItemOpen(true);
        if (!ImGui::TreeNodeEx(family.c_str(), ImGuiTreeNodeFlags_SpanAvailWidth)) return;
    }
    for (const auto& preset : presets)
        if (containsText(preset.words, mSearch)) renderPreset(preset);
    if (!family.empty()) ImGui::TreePop();
}

void PresetBrowserPanel::renderPreset(const Preset& preset) {
    ImGui::PushID(preset.key.c_str());
    if (ImGui::Selectable(preset.title.c_str(), mSelected == preset.key, ImGuiSelectableFlags_AllowDoubleClick)) {
        mSelected = preset.key;
        if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) Debugger::queuePresetForSelection(preset.key);
    }
    if (!preset.about.empty()) ImGui::SetItemTooltip("%s", preset.about.c_str());
    if (ImGui::BeginDragDropSource()) {
        ImGui::SetDragDropPayload("PRESET_NAME", preset.key.c_str(), preset.key.size() + 1);
        ImGui::Text("Add: %s", preset.title.c_str());
        ImGui::EndDragDropSource();
    }
    if (ImGui::BeginPopupContextItem("menu")) {
        mSelected = preset.key;
        renderMenu(preset.key);
        ImGui::EndPopup();
    }
    ImGui::PopID();
}

void PresetBrowserPanel::renderMenu(const std::string& key) {
    if (ImGui::MenuItem("Add to Scene")) Debugger::queuePresetForSelection(key);
    if (!mWheelCheck || !mWheelToggle) return;
    const bool there = mWheelCheck(key);
    if (ImGui::MenuItem(there ? "Remove from Wheel" : "Add to Wheel")) mWheelToggle(key, !there);
}

} // namespace bbfx
