#include "studio/dialogs/PermissionPromptDialog.h"
#include "../../core/Language.h"
#include "../panels/PanelText.h"

#include <imgui.h>

#include <algorithm>
#include <utility>

namespace bbfx {

namespace {

const PermissionDescription& descTable(PluginPermission p) {
    // Icons are plain ASCII prefixes rather than emoji to avoid font
    // glyph availability issues on the default ImGui font.
    static const PermissionDescription kUnknown{
        "?", trLater("Unknown"), trLater("Unknown permission")};
    switch (p) {
        case PluginPermission::AUDIO: {
            static const PermissionDescription d{
                "[A]", trLater("Audio analysis"),
                trLater("Access FFT, BPM detection, beat/onset events")};
            return d;
        }
        case PluginPermission::MIDI: {
            static const PermissionDescription d{
                "[M]", trLater("MIDI in/out"),
                trLater("Read CCs & notes, send CC/notes, MIDI Learn")};
            return d;
        }
        case PluginPermission::OSC: {
            static const PermissionDescription d{
                "[O]", trLater("OSC in/out"),
                trLater("Send and receive OSC messages over UDP")};
            return d;
        }
        case PluginPermission::ARTNET: {
            static const PermissionDescription d{
                "[D]", trLater("DMX / Artnet"),
                trLater("Send and receive DMX over Art-Net (port 6454)")};
            return d;
        }
        case PluginPermission::TEXTURE_SHARE: {
            static const PermissionDescription d{
                "[T]", trLater("Texture share (Spout/NDI)"),
                trLater("Publish or receive GPU textures across applications")};
            return d;
        }
        case PluginPermission::NETWORK: {
            static const PermissionDescription d{
                "[N]", trLater("Network"),
                trLater("HTTP requests and WebSocket connections (outbound)")};
            return d;
        }
        case PluginPermission::FS: {
            static const PermissionDescription d{
                "[F]", trLater("Filesystem (scoped)"),
                trLater("Read/write files under this plugin's directory only")};
            return d;
        }
        case PluginPermission::UI: {
            static const PermissionDescription d{
                "[U]", trLater("Custom UI"),
                trLater("Register ImGui panels and custom Inspector widgets")};
            return d;
        }
        case PluginPermission::GAMEPAD: {
            static const PermissionDescription d{
                "[G]", trLater("Gamepad"),
                trLater("Read gamepad sticks, triggers, gyro, touchpad, rumble")};
            return d;
        }
        case PluginPermission::MODELS: {
            static const PermissionDescription d{
                "[3]", trLater("3D models"),
                trLater("Import 3D models at runtime (OBJ/FBX/glTF)")};
            return d;
        }
        case PluginPermission::SCENE: {
            static const PermissionDescription d{
                "[S]", trLater("Scene"),
                trLater("Control camera, lights, fog, skybox, render textures")};
            return d;
        }
    }
    return kUnknown;
}

} // anonymous

const PermissionDescription& describePermission(PluginPermission p) {
    return descTable(p);
}

PermissionPromptDialog& PermissionPromptDialog::instance() {
    static PermissionPromptDialog inst;
    return inst;
}

void PermissionPromptDialog::open(const PluginManifest& manifest,
                                   std::function<void()> onAccept,
                                   std::function<void()> onCancel) {
    mWaiting.push_back({manifest, std::move(onAccept), std::move(onCancel)});
}

void PermissionPromptDialog::draw() {
    if (mWaiting.empty()) return;
    static const char* kTitle = trLater("Install plugin##bbfx_perm_prompt");

    if (!openQuestion(kTitle)) return;
    const auto& manifest = mWaiting.front().manifest;

    ImGui::SetNextWindowSize({ImGui::GetFontSize() * 38.0f, 0}, ImGuiCond_Always);
    if (ImGui::BeginPopupModal(trLabel(kTitle), nullptr,
            ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings)) {
        ImGui::PushTextWrapPos(0.0f);           // une phrase longue passe à la ligne, elle n'est jamais coupée
        ImGui::Text(tr("Install \"%s\" %s by %s?"),
                    manifest.name.c_str(),
                    manifest.version.c_str(),
                    manifest.author.name.c_str());
        if (!manifest.description.empty()) {
            ImGui::TextWrapped("%s", manifest.description.c_str());
        }
        ImGui::Separator();

        if (manifest.permissions.empty()) {
            ImGui::TextDisabled(tr("No special permissions requested."));
        } else {
            ImGui::TextDisabled(tr("Requested permissions:"));
            for (auto p : manifest.permissions) {
                const auto& d = describePermission(p);
                ImGui::BulletText("%s  %s", d.icon, tr(d.label));
                ImGui::Indent();
                ImGui::TextDisabled("%s", tr(d.description));
                ImGui::Unindent();
            }
        }
        ImGui::Separator();
        ImGui::TextDisabled("%s", tr("The plugin will run inside a sandbox: it cannot access system files or execute programs, regardless of your choice."));
        ImGui::PopTextWrapPos();
        ImGui::Separator();

        const float buttons = wideEnough(trLabel("Cancel"), 120.0f) + wideEnough(trLabel("Install"), 120.0f) + 2.0f * ImGui::GetStyle().ItemSpacing.x;
        ImGui::Dummy({std::max(ImGui::GetContentRegionAvail().x - buttons, 0.0f), 4.0f});
        ImGui::SameLine();
        const bool cancel = wideButton(trLabel("Cancel"), 120.0f) || ImGui::IsKeyPressed(ImGuiKey_Escape);
        ImGui::SameLine();
        const bool accept = wideButton(trLabel("Install"), 120.0f);
        Request answered;
        if (cancel || accept) {
            answered = std::move(mWaiting.front());
            mWaiting.pop_front();
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
        if (const auto& then = cancel ? answered.onCancel : answered.onAccept; then) then();
    }
}

} // namespace bbfx
