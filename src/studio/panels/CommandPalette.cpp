#include "CommandPalette.h"
#include "../../core/Language.h"
#include "PanelText.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <sstream>

#include <imgui.h>

#include "../../plugin/CommunityIndex.h"
#include "../../plugin/PluginManager.h"
#include "../ToastSystem.h"
#include "../dialogs/PluginInstall.h"

namespace bbfx {

CommandPalette::CommandPalette() {
    // D22 — les anciennes entrées statiques "Open Plugin Manager / Community
    // Browser / Plugin Errors" avaient des lambdas vides (« wired by StudioApp »
    // qui ne les surchargeait jamais) → 3 commandes mortes, doublons des
    // "Toggle Plugin Manager / Community Browser / Plugin Errors" enregistrées
    // par StudioApp::registerCommand. Supprimées : la fonctionnalité existe via
    // les commandes Toggle. On ne garde ici que les commandes réellement câblées.
    mStaticCommands.push_back({trLater("Refresh Community Index"),
                               trLater("Re-fetch the GitHub index.json"),
                               []() {
        CommunityIndex::instance().refresh([](bool ok) {
            if (!ok) ToastSystem::instance().toast(trWith("Community index load failed: {}", CommunityIndex::instance().lastError()), ToastSeverity::Error, 6.0f);
        });
        ToastSystem::instance().toast(tr("Refreshing community index..."),
                                        ToastSeverity::Info, 2.0f);
    }});
}

CommandPalette& CommandPalette::instance() {
    static CommandPalette inst;
    return inst;
}

void CommandPalette::open() {
    mSearch[0] = 0;
    mSelected = 0;
    rebuildDynamicCommands();
    mOpen = true;
}

void CommandPalette::close() { mOpen = false; }

void CommandPalette::registerCommand(Command cmd) {
    mStaticCommands.push_back(std::move(cmd));
}

std::vector<const CommandPalette::Command*> CommandPalette::find(const std::string& text) const {
    std::vector<std::string> words;
    std::istringstream reader(text);
    for (std::string word; reader >> word;) words.push_back(word);
    std::vector<const Command*> found;
    for (const auto* list : {&mStaticCommands, &mDynamicCommands})
        for (const auto& command : *list)
            if (std::all_of(words.begin(), words.end(), [&](const auto& word) {
                    return containsText(command.label, word) || containsText(command.text(), word) || containsText(command.detail, word) || containsText(tr(command.detail), word); }))
                found.push_back(&command);
    if (words.empty()) return found;
    // D'abord ce dont le nom contient ce qui est tapé, puis le nom le plus court : « light » donne LightNode avant LightGroupNode.
    const auto far = [&](const Command* command) {
        const auto inName = [&](const auto& word) { return containsText(command->label, word) || containsText(command->text(), word); };
        return std::pair{!std::all_of(words.begin(), words.end(), inName), command->label.size()};
    };
    std::stable_sort(found.begin(), found.end(), [&](const auto* one, const auto* two) { return far(one) < far(two); });
    return found;
}

std::string CommandPalette::Command::text() const { return shown.empty() ? tr(label) : shown; }

void CommandPalette::rebuildDynamicCommands() {
    mDynamicCommands.clear();
    if (mProvider) mProvider(mDynamicCommands);

    // Installed plugins: Enable / Disable / Uninstall
    for (const auto& id : PluginManager::instance().listPlugins()) {
        const auto* p = PluginManager::instance().getPlugin(id);
        if (!p) continue;
        std::string name = p->manifest.name.empty() ? id : (p->manifest.name + "  (" + id + ")");

        if (p->state != PluginState::ENABLED) {
            mDynamicCommands.push_back({
                "Enable " + name,
                std::string(tr(toString(p->state))) + " -> " + tr("ENABLED"),
                [id] { PluginInstall::later([id] { PluginManager::instance().enable(id); }); },
                trWith("Enable {}", name)
            });
        } else {
            mDynamicCommands.push_back({
                "Disable " + name,
                std::string(tr("ENABLED")) + " -> " + tr("DISABLED"),
                [id] { PluginInstall::later([id] { PluginManager::instance().disable(id); }); },
                trWith("Disable {}", name)
            });
        }

        if (!p->isBuiltin) {
            mDynamicCommands.push_back({
                "Uninstall " + name + "...",
                tr("Remove plugin from disk"),
                [id] { PluginInstall::askRemoval(id); },
                trWith("Uninstall {}...", name)
            });
        }
    }

    // Community plugins: Install from index
    for (const auto& e : CommunityIndex::instance().entries()) {
        mDynamicCommands.push_back({
            "Install " + e.name + "  (" + e.id + ")",
            e.description,
            [e] { PluginInstall::fromCatalog(e); },
            trWith("Install {}  ({})", e.name, e.id)
        });
    }
}

void CommandPalette::draw() {
    if (!mOpen) return;
    static const char* kTitle = trLater("Command Palette##bbfx_palette");
    if (!openQuestion(kTitle)) return;

    // Big central modal.
    auto* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos({vp->WorkPos.x + vp->WorkSize.x * 0.5f,
                              vp->WorkPos.y + vp->WorkSize.y * 0.35f},
                             ImGuiCond_Always, {0.5f, 0.5f});
    ImGui::SetNextWindowSize({ 640, 400 }, ImGuiCond_Always);
    if (ImGui::BeginPopupModal(trLabel(kTitle), &mOpen,
            ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoTitleBar)) {

        const auto visible = find(mSearch);

        // La saisie a le clavier, sauf pendant un clic : une ligne ne répond qu'au relâchement.
        if (!ImGui::IsAnyItemActive() && !ImGui::IsMouseDown(ImGuiMouseButton_Left)) ImGui::SetKeyboardFocusHere();
        ImGui::SetNextItemWidth(-1);
        ImGui::InputTextWithHint("##cp_search", tr("> Type a command"),
                                 mSearch, sizeof(mSearch));
        const int before = mSelected;
        if (ImGui::IsItemEdited()) mSelected = 0;
        if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) mSelected++;
        if (ImGui::IsKeyPressed(ImGuiKey_UpArrow))   mSelected--;
        if (visible.empty()) mSelected = 0;
        else mSelected = std::clamp(mSelected, 0, int(visible.size()) - 1);

        ImGui::Separator();
        if (ImGui::BeginChild("##cp_list", { 0, -40 })) {
            for (int i = 0; i < int(visible.size()); ++i) {
                const auto* c = visible[i];
                bool sel = (i == mSelected);
                if (sel && mSelected != before) ImGui::SetScrollHereY();
                if (ImGui::Selectable((c->text() + "###" + c->label + "##" + std::to_string(i)).c_str(), sel,
                                       ImGuiSelectableFlags_AllowDoubleClick)) {
                    mSelected = i;
                    if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                        if (c->action) c->action();
                        mOpen = false;
                        ImGui::CloseCurrentPopup();
                    }
                }
                if (!c->detail.empty()) {
                    sameLineAt(360.0f);
                    ImGui::TextDisabled("%s", trKeys(tr(c->detail).c_str()));
                }
            }
        }
        ImGui::EndChild();

        // Status row
        ImGui::Separator();
        ImGui::TextDisabled(tr("%zu / %zu commands visible - Enter to run, Esc to close"),
                             visible.size(),
                             mStaticCommands.size() + mDynamicCommands.size());

        if (ImGui::IsKeyPressed(ImGuiKey_Enter) ||
            ImGui::IsKeyPressed(ImGuiKey_KeypadEnter)) {
            if (!visible.empty() && visible[mSelected]->action) {
                visible[mSelected]->action();
            }
            mOpen = false;
            ImGui::CloseCurrentPopup();
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            mOpen = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

} // namespace bbfx
