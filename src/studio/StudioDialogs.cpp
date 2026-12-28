// StudioDialogs.cpp — barre d'état, À propos, raccourcis, réglages
#include "StudioApp.h"
#include "commands/NodeCommands.h"
#include "commands/TransformCommands.h"
#include "NetworkConsole.h"
#include "nodes/SculptNode.h"
#include "nodes/ShotNode.h"
#include "PresetLoader.h"
#include "render/FirstStart.h"
#include "ShowConsole.h"
#include "TestHooks.h"
#include "ToastSystem.h"
#include "../audio/Music.h"
#include "../core/AssetManifest.h"
#include "../core/Stage.h"
#include "../core/UserPaths.h"
#include "../core/Version.h"
#include "../plugin/DeepLinkRegistry.h"
#include "../plugin/PluginManager.h"

#include <cstring>
#include <imgui.h>
#include <SDL3/SDL.h>
#include <utility>

namespace bbfx {

// ── Status bar ──────────────────────────────────────────────────────────────

// ── About dialog ────────────────────────────────────────────────────────────

void StudioApp::renderAboutDialog() {
    if (mShowAbout) {
        ImGui::OpenPopup("About BBFx Studio");
        mShowAbout = false;
    }

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, {0.5f, 0.5f});
    if (ImGui::BeginPopupModal("About BBFx Studio", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        // v3.5.2 Sprint S8 Lot AU — pull from BBFX_VERSION_STRING constant.
        ImGui::Text("BBFx Studio v%s - %s", BBFX_VERSION_STRING, BBFX_VERSION_NAME);
        ImGui::Separator();
        ImGui::Text("Real-time 3D animation and effects engine");
        ImGui::Spacing();
        ImGui::Text("Authors: Sebastien Jullien, Thomas Lefort");
        ImGui::Spacing();
        ImGui::Separator();
        if (ImGui::Button("OK", {120, 0})) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

// ── Shortcuts dialog ────────────────────────────────────────────────────────

void StudioApp::renderShortcutsDialog() {
    if (mShowShortcuts) {
        ImGui::OpenPopup("Keyboard Shortcuts");
        mShowShortcuts = false;
    }

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, {0.5f, 0.5f});
    if (ImGui::BeginPopupModal("Keyboard Shortcuts", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        const auto open = [] {
            if (!ImGui::BeginTable("shortcuts", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) return false;
            ImGui::TableSetupColumn("Shortcut", ImGuiTableColumnFlags_WidthFixed, 150.0f);
            ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthFixed, 420.0f);
            return true;
        };
        // Un titre tient sur toute la largeur : une table par partie, aux mêmes colonnes.
        const auto part = [&](const char* title) {
            ImGui::EndTable();
            ImGui::PushStyleColor(ImGuiCol_Text, {0.0f, 1.0f, 1.0f, 1.0f});
            ImGui::SeparatorText(title);
            ImGui::PopStyleColor();
            return open();
        };
        if (open()) {
            ImGui::TableHeadersRow();

            auto row = [](const char* key, const char* action) {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::Text("%s", key);
                ImGui::TableSetColumnIndex(1);
                ImGui::Text("%s", action);
            };

            row("Ctrl+Shift+H", "Gallery");
            row("Ctrl+N",  "New project");
            row("Ctrl+O",  "Open project");
            row("Ctrl+S",  "Save project");
            row("Ctrl+E",  "Export a video or images");
            row("Ctrl+,",  "Settings");
            row("Ctrl+Z",  "Undo");
            row("Ctrl+Y",  "Redo");
            row("Space",   "Play / Pause");
            row("+ / -",   "Tempo +1 / -1 BPM (Ctrl: 5)");
            row("F1",      "About");
            row("F2",      "Toggle Console");
            row("F3",      "Toggle Inspector");
            row("F4",      "Toggle Timeline");
            row("F5",      "Toggle Performance Mode");
            row("F6",      "Toggle Preset Browser");
            row("F7",      "Toggle Node Editor");
            row("F8",      "Toggle Scene Hierarchy");
            row("F9",      "Toggle Effect Rack");
            row("Escape",  "Close popup / leave current mode / deselect");
            row("Ctrl+Q",  "Quit (Timeline focused: quantize keyframes)");
            row("F11",     "Toggle output fullscreen");

            part("Selection and 3D view");
            row("Delete",       "Delete the selected nodes, links, keyframes or cue");
            row("Ctrl+D",       "Duplicate the selected nodes");
            row("Ctrl+C / V",   "Copy / paste nodes, or keyframes in the Timeline");
            row("Ctrl+G",       "Group the selected nodes");
            row("Ctrl+L",       "Smart wire between two selected nodes");
            row("Ctrl+Space",   "Quick add a node");
            row("Ctrl+1-9",     "Save a Node Editor view");
            row("1-9",          "Restore a Node Editor view");
            row("H",            "Show / hide the selected nodes");
            row("F",            "Focus the selected object");
            row("Home",         "Reset the camera");
            row("Numpad 1/3/7", "Front / right / top view (Ctrl: opposite)");
            row("A / E / T",    "Move / rotate / scale tool");
            row("G / R / S",    "Move / rotate / scale with the mouse (X, Y, Z: axis)");

            part("Timeline");
            row("M",                 "Add a cue at the playhead");
            row("L",                 "Toggle the loop region");
            row("Ctrl+Left / Right", "Previous / next cue");

            part("Stage");
            row("Ctrl+Shift+O", "Output Manager - manage projector outputs");
            row("Ctrl+Shift+S", "Surface Editor - map zones to outputs");
            row("Ctrl+Shift+N", "Network - several PCs, one show");
            row("Ctrl+Shift+M", "Master View - unified dashboard (outputs + scene)");
            row("Ctrl+Shift+1", "PANIC ALL - scene, outputs and DMX back to rest");
            row("Ctrl+Shift+P", "Command Palette");

            part("Connect");

            row("Ctrl+Shift+G", "Gamepad Panel");
            row("Ctrl+Shift+A", "Asset Browser");
            row("Ctrl+Shift+L", "Learn Panel");
            row("M (fader)", "MIDI Learn for fader");
            row("Right-click trig", "MIDI Learn for trigger");
            row("Right-click port", "MIDI Learn for DAG port");
            // La rangée sous les chiffres, telle que ce clavier la nomme.
            std::string pads = "1-9 / ";
            for (const auto code : {SDL_SCANCODE_Q, SDL_SCANCODE_W, SDL_SCANCODE_E, SDL_SCANCODE_R, SDL_SCANCODE_T})
                pads += std::string(pads.back() == ' ' ? "" : "-") + SDL_GetKeyName(SDL_GetKeyFromScancode(code, SDL_KMOD_NONE, false));
            row(pads.c_str(), "Trigger shortcuts (F5 mode)");
            row("Tab",      "Cycle trigger pages (F5 mode)");

            part("Plugins");
            row("Ctrl+Shift+X", "Plugin Manager");
            row("Ctrl+Shift+E", "Plugin Errors");
            row("Ctrl+Shift+C", "Community Browser");

            ImGui::EndTable();
        }
        ImGui::Spacing();
        if (ImGui::Button("OK", {120, 0})) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

// ── Settings dialog ─────────────────────────────────────────────────────────

void StudioApp::renderRecoveryDialog() {
    if (mShowRecoveryDialog) {
        ImGui::OpenPopup("Recover Autosave");
        mShowRecoveryDialog = false;
    }

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, {0.5f, 0.5f});
    if (ImGui::BeginPopupModal("Recover Autosave", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        if (mRecovery.autosave.empty()) ImGui::CloseCurrentPopup();   // repris autrement : plus rien à demander
        ImGui::TextColored({1.0f, 0.8f, 0.0f, 1.0f}, "The previous session did not close properly.");
        ImGui::Spacing();
        ImGui::Text("Work saved automatically can be recovered:");
        ImGui::Text("%s", mRecovery.project.empty() ? "project never saved" : mRecovery.project.c_str());
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        if (ImGui::Button("Recover", {180, 0})) {
            mBetweenFrames.push_back([this] { recover(); });
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Ignore", {100, 0})) {
            mRecovery = {};
            writeSession();
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

void StudioApp::runFromLink(const std::string& id, const std::string& type) {
    const auto refuse = [](const std::string& why) { ToastSystem::instance().toast(why, ToastSeverity::Error, 6.0f); };
    auto& plugins = PluginManager::instance();
    if (!plugins.enable(id)) {
        const auto* plugin = plugins.getPlugin(id);
        return refuse(id + ": " + (plugin ? plugin->lastError : "this plugin is not installed"));
    }
    // Un plugin range ses nœuds sous son nom : « auteur.plugin.nœud ».
    const std::string full = type.starts_with(id + ".") ? type : id + "." + type;
    if (!NodeTypeRegistry::instance().getType(full)) return refuse(id + " has no node named " + type);
    auto command = std::make_unique<CreateNodeCommand>(full, full.substr(id.size() + 1), mLua);
    const auto* done = command.get();
    CommandManager::instance().execute(std::move(command));
    if (done->created()) ToastSystem::instance().toast("Added '" + done->nodeName() + "' from " + id, ToastSeverity::Info, 4.0f);
}

void StudioApp::renderDeepLinkConfirmDialog() {
    if (mShowDeepLinkConfirm) {
        ImGui::OpenPopup("Deep-link Confirmation");
        mShowDeepLinkConfirm = false;
    }

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, {0.5f, 0.5f});
    if (ImGui::BeginPopupModal("Deep-link Confirmation", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextColored({1.0f, 0.8f, 0.0f, 1.0f},
            "An external link is requesting to %s a plugin.",
            mDeepLinkAction == "run" ? "RUN" : "ENABLE");
        ImGui::Spacing();
        ImGui::Text("Plugin: %s", mDeepLinkPluginId.c_str());
        if (mDeepLinkAction == "run" && !mDeepLinkNodeType.empty())
            ImGui::Text("Node type: %s", mDeepLinkNodeType.c_str());
        ImGui::Spacing();
        ImGui::TextWrapped("Enabling a plugin executes its code. Only proceed if you trust the source of this link.");
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::Button(mDeepLinkAction == "run" ? "Run" : "Enable", {120, 0})) {
            const std::string id = mDeepLinkPluginId;
            const std::string type = mDeepLinkNodeType;
            if (mDeepLinkAction == "run") {
                mBetweenFrames.push_back([this, id, type] { runFromLink(id, type); });
            } else {
                if (!PluginManager::instance().enable(id)) {
                    ToastSystem::instance().toast(
                        "Enable failed for " + id, ToastSeverity::Error, 5.0f);
                } else {
                    ToastSystem::instance().toast(
                        "Enabled " + id, ToastSeverity::Info, 3.0f);
                }
            }
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", {120, 0})) {
            ToastSystem::instance().toast(
                "Deep-link declined for " + mDeepLinkPluginId, ToastSeverity::Info, 3.0f);
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}

void StudioApp::renderSettingsDialog() {
    if (mShowSettings) {
        ImGui::OpenPopup("Settings");
        mShowSettings = false;
    }

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, {0.5f, 0.5f});
    // Settings must persist across frames while the popup is open.
    // Loading from mgr.get() every frame discards user changes (combo, sliders).
    static Settings sSettingsEdit;
    static bool sSettingsLoaded = false;
    if (ImGui::BeginPopupModal("Settings", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        if (!sSettingsLoaded) {
            sSettingsEdit = SettingsManager::instance().get();
            sSettingsLoaded = true;
        }

        ImGui::Text("General");
        ImGui::Separator();
        ImGui::SliderInt("Auto-save interval (sec)", &sSettingsEdit.autoSaveInterval, 30, 600);
        ImGui::SliderInt("Font size", &sSettingsEdit.fontSize, 10, 24);
        ImGui::Spacing();

        ImGui::Text("Rendering");
        ImGui::Separator();
        ImGui::SliderFloat("Render scale", &sSettingsEdit.viewportScale, 0.25f, 2.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Below 1: faster, softer image. Above 1: sharper, slower.\nWithout effect on a picture size chosen in the Output Manager.");
        ImGui::Checkbox("Lower it when the graphics card falls behind", &sSettingsEdit.adaptiveScale);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Keeps 60 images per second on a heavy scene. Exports always use their full size.");
        {
            const char* lightModes[] = {"unlit", "lit", "emissive"};
            int current = 1; // default to "lit"
            for (int i = 0; i < 3; i++) {
                if (sSettingsEdit.defaultLightingMode == lightModes[i]) { current = i; break; }
            }
            if (ImGui::Combo("Default texture lighting", &current, lightModes, 3)) {
                sSettingsEdit.defaultLightingMode = lightModes[current];
            }
        }
        ImGui::Spacing();

        ImGui::Text("Tempo");
        ImGui::Separator();
        ImGui::SliderFloat("Default BPM", &sSettingsEdit.defaultBPM, 60.0f, 240.0f, "%.1f");
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Tempo of a new project");
        ImGui::Spacing();

        ImGui::Text("Music");
        ImGui::Separator();
        static std::vector<std::string> outputs;
#ifdef _WIN32
        constexpr const char* kUsual = "Windows default";
#else
        constexpr const char* kUsual = "System default";
#endif
        if (ImGui::BeginCombo("Output", sSettingsEdit.musicDevice.empty() ? kUsual : sSettingsEdit.musicDevice.c_str())) {
            if (ImGui::IsWindowAppearing()) outputs = MusicPlayer::devices();
            if (ImGui::Selectable(kUsual, sSettingsEdit.musicDevice.empty())) sSettingsEdit.musicDevice.clear();
            for (const auto& output : outputs)
                if (ImGui::Selectable(output.c_str(), output == sSettingsEdit.musicDevice)) sSettingsEdit.musicDevice = output;
            ImGui::EndCombo();
        }
        ImGui::Checkbox("Muted on this PC", &sSettingsEdit.musicMuted);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("The show keeps following the track, without any sound");
        ImGui::Spacing();

        ImGui::Text("Remote control");
        ImGui::Separator();
        ImGui::Checkbox("Local command port (33195)", &sSettingsEdit.commandPortEnabled);
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Lets tools running on this PC send Lua commands to BBFx.");
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("Other PCs...")) {
            mShowNetworkPanel = true;
            ImGui::CloseCurrentPopup();
        }
        ImGui::Spacing();

        ImGui::Text("Plugins and links");
        ImGui::Separator();
        int cacheMinutes = sSettingsEdit.communityCacheTTL / 60;
        if (ImGui::SliderInt("Community list cache (min)", &cacheMinutes, 0, 1440)) sSettingsEdit.communityCacheTTL = cacheMinutes * 60;
        const std::string opener = DeepLinkRegistry::associatedProgram(), self = UserPaths::programFile().string();
        ImGui::TextDisabled("Projects and bbfx:// links open with: %s", opener.empty() ? "nothing" : opener == self ? "this BBFx" : opener.c_str());
        if (opener != self && ImGui::Button("Open them with this BBFx")) DeepLinkRegistry::associate(self);
        ImGui::Spacing();

        ImGui::Separator();
        if (ImGui::Button("Save", {100, 0})) {
            SettingsManager::instance().set(sSettingsEdit);
            SettingsManager::instance().save();
            applySettings();
            sSettingsLoaded = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", {100, 0})) {
            sSettingsLoaded = false;
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    } else {
        sSettingsLoaded = false; // reset if popup closed externally
    }
}

void StudioApp::applySettings() {
    ImGui::GetStyle()._NextFrameFontSizeBase = static_cast<float>(SettingsManager::instance().get().fontSize);
    applyCommandPort();
    applyMusicOutput();
    // Sauvegarde automatique, échelle du rendu, tempo d'un nouveau projet et cache sont relus à chaque emploi.
}

void StudioApp::applyMusicOutput() {
    const auto& settings = SettingsManager::instance().get();
    auto& player = Music::instance().getPlayer();
    player.setDevice(settings.musicDevice);
    player.setMuted(settings.musicMuted);
    if (!player.getError().empty()) ToastSystem::instance().toast("Music output: " + player.getError(), ToastSeverity::Warning, 6.0f);
}

void StudioApp::applyCommandPort() {
    const auto& settings = SettingsManager::instance().get();
    if (!mCommandPort.apply({settings.commandPortEnabled, settings.remoteCommands, settings.remoteFullAccess, DoorLock::fromText(settings.remoteKey)}))
        ToastSystem::instance().toast("Command port 33195 is used by another program", ToastSeverity::Warning, 5.0f);
}

std::string StudioApp::runCommand(const std::string& text, bool limited) {
    sol::protected_function run = mLua.safe_script("require 'errorhandler' return require('shell.remote').run");
    // Une commande sans fin venue d'un autre PC arrêterait le spectacle.
    static constexpr int kSteps = 20000000;
    if (limited) lua_sethook(mLua, [](lua_State* L, lua_Debug*) { luaL_error(L, "this command takes too long"); }, LUA_MASKCOUNT, kSteps);
    const auto result = run(text, limited);
    if (limited) lua_sethook(mLua, nullptr, 0, 0);
    return result.valid() ? result.get<std::string>() : "error: " + luaErrorText(result);
}

} // namespace bbfx
