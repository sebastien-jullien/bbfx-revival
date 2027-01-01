#pragma once

#include <deque>
#include <functional>
#include <string>

#include "../../plugin/PluginManifest.h"

namespace bbfx {

/// v3.5 Lot F — Permission prompt modal.
///
/// Used by the install pipeline right before a plugin is activated the
/// first time. Displays the plugin's name, author, description and its
/// requested permissions (with a human-readable icon + description), then
/// blocks on an Accept/Cancel decision.
///
/// Usage (from StudioApp::renderFrame, after ImGui NewFrame):
///   PermissionPromptDialog::instance().draw();
///
/// And from the install pipeline:
///   PermissionPromptDialog::instance().open(manifest,
///       [id]() { ... on accept ... },
///       []   () { ... on cancel ... });
class PermissionPromptDialog {
public:
    static PermissionPromptDialog& instance();

    /// Pose la question pour ce plugin, après celles qui attendent déjà. Les réponses sont appelées dans le
    /// fil qui dessine.
    void open(const PluginManifest& manifest,
              std::function<void()> onAccept,
              std::function<void()> onCancel);

    /// Call from ImGui frame. Noop when no prompt is pending.
    void draw();

    bool isOpen() const { return !mWaiting.empty(); }
    /// Le plugin dont on parle ; vide sans question.
    std::string asked() const { return mWaiting.empty() ? std::string() : mWaiting.front().manifest.name; }

private:
    PermissionPromptDialog() = default;

    struct Request {
        PluginManifest manifest;
        std::function<void()> onAccept, onCancel;
    };
    std::deque<Request> mWaiting;               // une question par plugin, l'une après l'autre
};

/// Human-friendly mapping for a PluginPermission.
struct PermissionDescription {
    const char* icon;        // single unicode glyph, UTF-8
    const char* label;       // e.g. "Audio analysis"
    const char* description; // e.g. "Access FFT, BPM, beat detection"
};
const PermissionDescription& describePermission(PluginPermission p);

} // namespace bbfx
