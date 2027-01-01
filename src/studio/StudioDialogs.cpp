// StudioDialogs.cpp — barre d'état, À propos, raccourcis, réglages
#include "StudioApp.h"
#include "panels/PanelText.h"
#include "../core/Language.h"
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
#include "assistant/Channel.h"
#include "assistant/Tools.h"
#include "../audio/Music.h"
#include "../core/AssetManifest.h"
#include "../core/Stage.h"
#include "../core/UserPaths.h"
#include "../core/Version.h"
#include "../plugin/DeepLinkRegistry.h"
#include "../plugin/PluginManager.h"

#include <cstring>
#include <imgui.h>
#include <imgui_internal.h>
#include <SDL3/SDL.h>
#include <utility>

namespace bbfx {

// ── Status bar ──────────────────────────────────────────────────────────────

// ── About dialog ────────────────────────────────────────────────────────────

void StudioApp::renderAboutDialog() {
    if (mShowAbout && openQuestion("About BBFx Studio")) mShowAbout = false;

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, {0.5f, 0.5f});
    if (ImGui::BeginPopupModal(trLabel("About BBFx Studio"), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        // v3.5.2 Sprint S8 Lot AU — pull from BBFX_VERSION_STRING constant.
        std::string title = std::string("BBFx Studio v") + BBFX_VERSION_STRING;
        if (*BBFX_VERSION_NAME) title += std::string(" - ") + BBFX_VERSION_NAME;
        ImGui::TextUnformatted(title.c_str());
        ImGui::Separator();
        ImGui::Text(tr("Real-time 3D animation and effects engine"));
        ImGui::Spacing();
        ImGui::Text(tr("Authors: Sebastien Jullien, Thomas Lefort"));
        ImGui::Spacing();
        ImGui::Separator();
        if (wideButton(trLabel("OK"), 120.0f)) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

// ── Shortcuts dialog ────────────────────────────────────────────────────────

void StudioApp::renderShortcutsDialog() {
    if (mShowShortcuts && openQuestion("Keyboard Shortcuts")) mShowShortcuts = false;

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, {0.5f, 0.5f});
    if (ImGui::BeginPopupModal(trLabel("Keyboard Shortcuts"), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        const auto open = [] {
            if (!ImGui::BeginTable("shortcuts", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) return false;
            fixedColumn(trLabel("Shortcut"), ImGui::CalcTextSize(trKeys("Ctrl+Left / Right")).x + ImGui::GetFontSize());
            fixedColumn(trLabel("Action"), 420.0f);
            return true;
        };
        // Un titre tient sur toute la largeur : une table par partie, aux mêmes colonnes.
        const auto part = [&](const char* title) {
            ImGui::EndTable();
            ImGui::PushStyleColor(ImGuiCol_Text, {0.0f, 1.0f, 1.0f, 1.0f});
            ImGui::SeparatorText(tr(title));
            ImGui::PopStyleColor();
            return open();
        };
        if (open()) {
            ImGui::TableHeadersRow();

            auto row = [](const char* key, const char* action) {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::TextUnformatted(trKeys(key));
                ImGui::TableSetColumnIndex(1);
                ImGui::PushTextWrapPos(0.0f);
                ImGui::TextUnformatted(tr(action));
                ImGui::PopTextWrapPos();
            };

            row("Ctrl+Shift+H", "Gallery");
            row("Ctrl+N",  "New project");
            row("Ctrl+O",  "Open project");
            row("Ctrl+S",  "Save project");
            row("Ctrl+E",  "Export a video or images");
            row("Ctrl+,",  "Settings");
            row("Ctrl+I",  "Assistant");
            row("Ctrl+Z",  "Undo");
            row("Ctrl+Y",  "Redo");
            row("Space",   "Play / Pause");
            row("+ / -",   "Tempo +1 / -1 BPM (Ctrl: 5)");
            row("F1",      "Documentation");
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
            row("F11",     "Full screen: the output, or BBFx when no output is open");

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
            row(trLater("Numpad 1/3/7"), "Front / right / top view (Ctrl: opposite)");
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
            row("Ctrl+Shift+B", "Blackout - every lamp off, for real too");
            row("Ctrl+Shift+D", "Lights - lamps, DMX map and boxes");
            row("Ctrl+Shift+P", "Command Palette");

            part("Connect");

            row("Ctrl+Shift+G", "Gamepad Panel");
            row("Ctrl+Shift+A", "Asset Browser");
            row("Ctrl+Shift+L", "Learn Panel");
            row(trLater("M (fader)"), "MIDI Learn for fader");
            row(trLater("Right-click trig"), "MIDI Learn for trigger");
            row(trLater("Right-click port"), "MIDI Learn for DAG port");
            // La rangée sous les chiffres, telle que ce clavier la nomme.
            std::string pads = "1-9 / ";
            for (const auto code : {SDL_SCANCODE_Q, SDL_SCANCODE_W, SDL_SCANCODE_E, SDL_SCANCODE_R, SDL_SCANCODE_T})
                pads += std::string(pads.back() == ' ' ? "" : "-") + SDL_GetKeyName(SDL_GetKeyFromScancode(code, SDL_KMOD_NONE, false));
            row(pads.c_str(), "Trigger shortcuts (F5 mode)");
            row("Tab",      "Cycle trigger pages (F5 mode)");
            row(trLater("Left / Right"), "Choose a fader (F5 mode)");
            row(trLater("Up / Down"),    "Move the chosen fader (F5 mode)");

            part("Plugins");
            row("Ctrl+Shift+X", "Plugin Manager");
            row("Ctrl+Shift+E", "Plugin Errors");
            row("Ctrl+Shift+C", "Community Browser");

            ImGui::EndTable();
        }
        ImGui::Spacing();
        if (wideButton(trLabel("OK"), 120.0f)) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

// ── Settings dialog ─────────────────────────────────────────────────────────

void StudioApp::renderRecoveryDialog() {
    if (mShowRecoveryDialog && !ImGui::GetTopMostPopupModal()) {     // une question à la fois : la suivante attend
        ImGui::OpenPopup("Recover Autosave");
        mShowRecoveryDialog = false;
    }

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, {0.5f, 0.5f});
    if (ImGui::BeginPopupModal(trLabel("Recover Autosave"), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        if (mRecovery.autosave.empty()) ImGui::CloseCurrentPopup();   // repris autrement : plus rien à demander
        ImGui::TextColored({1.0f, 0.8f, 0.0f, 1.0f}, tr("The previous session did not close properly."));
        ImGui::Spacing();
        ImGui::Text(tr("Work saved automatically can be recovered:"));
        ImGui::Text("%s", mRecovery.project.empty() ? tr("project never saved") : mRecovery.project.c_str());
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        if (wideButton(trLabel("Recover"), 180.0f)) {
            leaveProject([this] { recover(); });
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (wideButton(trLabel("Ignore"), 100.0f)) {
            ignoreRecovery();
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
        return refuse(id + ": " + (plugin ? plugin->lastError : tr("this plugin is not installed")));
    }
    // Un plugin range ses nœuds sous son nom : « auteur.plugin.nœud ».
    const std::string full = type.starts_with(id + ".") ? type : id + "." + type;
    if (!NodeTypeRegistry::instance().getType(full)) return refuse(trWith("{} has no node named {}", id, type));
    auto command = std::make_unique<CreateNodeCommand>(full, full.substr(id.size() + 1), mLua);
    const auto* done = command.get();
    CommandManager::instance().execute(std::move(command));
    if (done->created()) ToastSystem::instance().toast(trWith("Added '{}' from {}", done->nodeName(), id), ToastSeverity::Info, 4.0f);
}

void StudioApp::renderDeepLinkConfirmDialog() {
    if (mShowDeepLinkConfirm && !ImGui::GetTopMostPopupModal()) {
        ImGui::OpenPopup("Deep-link Confirmation");
        mShowDeepLinkConfirm = false;
    }

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, {0.5f, 0.5f});
    if (ImGui::BeginPopupModal(trLabel("Deep-link Confirmation"), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextColored({1.0f, 0.8f, 0.0f, 1.0f},
            tr("An external link is requesting to %s a plugin."),
            mDeepLinkAction == "run" ? tr("RUN") : tr("ENABLE"));
        ImGui::Spacing();
        ImGui::Text(tr("Plugin: %s"), mDeepLinkPluginId.c_str());
        if (mDeepLinkAction == "run" && !mDeepLinkNodeType.empty())
            ImGui::Text(tr("Node type: %s"), mDeepLinkNodeType.c_str());
        ImGui::Spacing();
        ImGui::TextWrapped(tr("Enabling a plugin executes its code. Only proceed if you trust the source of this link."));
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::Button(mDeepLinkAction == "run" ? trLabel("Run") : trLabel("Enable"), {120, 0})) {
            const std::string id = mDeepLinkPluginId;
            const std::string type = mDeepLinkNodeType;
            if (mDeepLinkAction == "run") {
                mBetweenFrames.push_back([this, id, type] { runFromLink(id, type); });
            } else {
                later([id] {
                    if (PluginManager::instance().enable(id)) ToastSystem::instance().toast(trWith("Enabled {}", id), ToastSeverity::Info, 3.0f);
                    else ToastSystem::instance().toast(trWith("Enable failed for {}", id), ToastSeverity::Error, 5.0f);
                });
            }
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (wideButton(trLabel("Cancel"), 120.0f)) {
            ToastSystem::instance().toast(
                trWith("Deep-link declined for {}", mDeepLinkPluginId), ToastSeverity::Info, 3.0f);
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}

/// Enregistre ce que montre la fenêtre des réglages, et rien d'autre : ce qui a changé ailleurs entre-temps reste.
static void keepShownSettings(const Settings& shown) {
    auto now = SettingsManager::instance().get();
    now.language = shown.language;
    now.autoSaveInterval = shown.autoSaveInterval;
    now.fontSize = shown.fontSize;
    now.viewportScale = shown.viewportScale;
    now.adaptiveScale = shown.adaptiveScale;
    now.defaultLightingMode = shown.defaultLightingMode;
    now.defaultBPM = shown.defaultBPM;
    now.musicDevice = shown.musicDevice;
    now.musicMuted = shown.musicMuted;
    now.commandPortEnabled = shown.commandPortEnabled;
    now.communityCacheTTL = shown.communityCacheTTL;
    now.assistant = shown.assistant;
    SettingsManager::instance().set(now);
    SettingsManager::instance().save();
}

void StudioApp::renderSettingsDialog() {
    if (mShowSettings && openQuestion("Settings")) mShowSettings = false;

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, {0.5f, 0.5f});
    // Settings must persist across frames while the popup is open.
    // Loading from mgr.get() every frame discards user changes (combo, sliders).
    static Settings sSettingsEdit;
    static bool sSettingsLoaded = false;
    if (ImGui::BeginPopupModal(trLabel("Settings"), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        if (!sSettingsLoaded) {
            sSettingsEdit = SettingsManager::instance().get();
            sSettingsLoaded = true;
        }

        bool leaves = false;
        const bool tabs = ImGui::BeginTabBar("##tabs");
        if (tabs && ImGui::BeginTabItem(trLabel("General"))) {
        ImGui::Separator();
        {
            auto& language = Language::instance();
            const auto nameOf = [&](const std::string& code) {
                for (const auto& c : language.choices()) if (c.code == code) return c.name;
                return std::string(tr("Same as this PC"));
            };
            if (ImGui::BeginCombo(trLabel("Language"), nameOf(sSettingsEdit.language).c_str())) {
                if (ImGui::Selectable(trLabel("Same as this PC"), sSettingsEdit.language == "system")) sSettingsEdit.language = "system";
                for (const auto& c : language.choices())
                    if (ImGui::Selectable(c.name.c_str(), c.code == sSettingsEdit.language)) sSettingsEdit.language = c.code;
                ImGui::EndCombo();
            }
        }
        ImGui::SliderInt(trLabel("Auto-save interval (sec)"), &sSettingsEdit.autoSaveInterval, 30, 600, "%d", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SliderInt(trLabel("Font size"), &sSettingsEdit.fontSize, 10, 24, "%d", ImGuiSliderFlags_AlwaysClamp);
        ImGui::Spacing();

        ImGui::Text(tr("Rendering"));
        ImGui::Separator();
        ImGui::SliderFloat(trLabel("Render scale"), &sSettingsEdit.viewportScale, 0.25f, 2.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Below 1: faster, softer image. Above 1: sharper, slower.\nWithout effect on a picture size chosen in the Output Manager."));
        ImGui::Checkbox(trLabel("Lower it when the graphics card falls behind"), &sSettingsEdit.adaptiveScale);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Keeps 60 images per second on a heavy scene. Exports always use their full size."));
        {
            const auto& language = Language::instance();
            if (ImGui::BeginCombo(trLabel("Default texture lighting"), language.choiceName("TextureNode", sSettingsEdit.defaultLightingMode).c_str())) {
                for (const char* mode : {"unlit", "lit", "emissive"})
                    if (ImGui::Selectable(language.choiceLabel("TextureNode", mode).c_str(), sSettingsEdit.defaultLightingMode == mode)) sSettingsEdit.defaultLightingMode = mode;
                ImGui::EndCombo();
            }
        }
        ImGui::Spacing();

        ImGui::Text(tr("Tempo"));
        ImGui::Separator();
        ImGui::SliderFloat(trLabel("Default BPM"), &sSettingsEdit.defaultBPM, 60.0f, 240.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Tempo of a new project"));
        ImGui::Spacing();

        ImGui::Text(tr("Music"));
        ImGui::Separator();
        static std::vector<std::string> outputs;
#ifdef _WIN32
        const char* const kUsual = tr("Windows default");
#else
        const char* const kUsual = tr("System default");
#endif
        if (ImGui::BeginCombo(trLabel("Output"), sSettingsEdit.musicDevice.empty() ? kUsual : sSettingsEdit.musicDevice.c_str())) {
            if (ImGui::IsWindowAppearing()) outputs = MusicPlayer::devices();
            if (ImGui::Selectable(kUsual, sSettingsEdit.musicDevice.empty())) sSettingsEdit.musicDevice.clear();
            for (const auto& output : outputs)
                if (ImGui::Selectable(output.c_str(), output == sSettingsEdit.musicDevice)) sSettingsEdit.musicDevice = output;
            ImGui::EndCombo();
        }
        ImGui::Checkbox(trLabel("Muted on this PC"), &sSettingsEdit.musicMuted);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("The show keeps following the track, without any sound"));
        ImGui::Spacing();

        ImGui::Text(tr("Remote control"));
        ImGui::Separator();
        ImGui::Checkbox(trLabel("Local command port (33195)"), &sSettingsEdit.commandPortEnabled);
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip(tr("Lets tools running on this PC send Lua commands to BBFx."));
        }
        ImGui::SameLine();
        const bool toNetwork = ImGui::SmallButton(trLabel("Other PCs..."));      // ce qui vient d'être changé est gardé
        if (toNetwork) mShowNetworkPanel = leaves = true;
        ImGui::Spacing();

        ImGui::Text(tr("Plugins and links"));
        ImGui::Separator();
        int cacheMinutes = sSettingsEdit.communityCacheTTL / 60;
        if (ImGui::SliderInt(trLabel("Community list cache (min)"), &cacheMinutes, 0, 1440, "%d", ImGuiSliderFlags_AlwaysClamp)) sSettingsEdit.communityCacheTTL = cacheMinutes * 60;
        const std::string opener = DeepLinkRegistry::associatedProgram(), self = UserPaths::programFile().string();
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 34.0f);      // un emplacement long passe à la ligne
        ImGui::TextDisabled(tr("Projects and bbfx:// links open with: %s"), opener.empty() ? tr("nothing") : opener == self ? tr("this BBFx") : opener.c_str());
        ImGui::PopTextWrapPos();
        if (opener != self && ImGui::Button(trLabel("Open them with this BBFx"))) DeepLinkRegistry::associate(self);
        ImGui::EndTabItem();
        }
        const auto chosen = std::exchange(mSettingsAtAssistant, false) ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None;
        if (tabs && ImGui::BeginTabItem(trLabel("Assistant"), nullptr, chosen)) {
            mAssistantSetUp->render(sSettingsEdit.assistant);
            ImGui::EndTabItem();
        }
        if (tabs) ImGui::EndTabBar();
        ImGui::Spacing();

        ImGui::Separator();
        if (wideButton(trLabel("Save"), 100.0f) || leaves) {
            keepShownSettings(sSettingsEdit);
            applySettings();
            sSettingsLoaded = false;
            mAssistantSetUp->closed(true);
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (wideButton(trLabel("Cancel"), 100.0f)) {
            sSettingsLoaded = false;
            mAssistantSetUp->closed(false);
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    } else if (std::exchange(sSettingsLoaded, false)) {         // fermée autrement que par un bouton
        mAssistantSetUp->closed(false);
    }
}

void StudioApp::applySettings() {
    ImGui::GetStyle()._NextFrameFontSizeBase = static_cast<float>(SettingsManager::instance().get().fontSize);
    applyLanguage();
    applyCommandPort();
    applyChannel();
    applyMusicOutput();
    // Sauvegarde automatique, échelle du rendu, tempo d'un nouveau projet et cache sont relus à chaque emploi.
}

void StudioApp::applyLanguage() {
    auto& language = Language::instance();
    // Un essai demande sa langue sans toucher aux réglages.
    if (const char* asked = std::getenv("BBFX_LANGUAGE"); asked && *asked) {
        language.use(language.pick({asked}));
        return;
    }
    const auto& wanted = SettingsManager::instance().get().language;
    if (wanted != "system") {
        if (wanted != language.code() || language.version() == 1) language.use(wanted);
        return;
    }
    std::vector<std::string> system;
    int count = 0;
    if (SDL_Locale** locales = SDL_GetPreferredLocales(&count)) {
        for (int i = 0; i < count; ++i)
            system.push_back(locales[i]->country ? std::string(locales[i]->language) + '-' + locales[i]->country : locales[i]->language);
        SDL_free(locales);
    }
    if (const auto code = language.pick(system); code != language.code() || language.version() == 1) language.use(code);
}

void StudioApp::applyMusicOutput() {
    const auto& settings = SettingsManager::instance().get();
    auto& player = Music::instance().getPlayer();
    player.setDevice(settings.musicDevice);
    player.setMuted(settings.musicMuted);
    if (!player.getError().empty()) ToastSystem::instance().toast(trWith("Music output: {}", player.getError()), ToastSeverity::Warning, 6.0f);
}

void StudioApp::applyCommandPort() {
    const auto& settings = SettingsManager::instance().get();
    if (!mCommandPort.apply({settings.commandPortEnabled, settings.remoteCommands, settings.remoteFullAccess, DoorLock::fromText(settings.remoteKey)}))
        ToastSystem::instance().toast(tr("Command port 33195 is used by another program"), ToastSeverity::Warning, 5.0f);
}

void StudioApp::applyChannel() {
    const auto& wanted = SettingsManager::instance().get().assistant;
    mTools->asksWhilePlaying = wanted.asksWhilePlaying;
    if (!wanted.enabled && !wanted.otherPrograms) mChannel->close();
    else if (!mChannel->open()) ToastSystem::instance().toast(tr("BBFx could not open its link with the assistant"), ToastSeverity::Error, 6.0f);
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
