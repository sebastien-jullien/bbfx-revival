#pragma once

#include "../../input/GamepadManager.h"
#include <imgui.h>
#include <SDL3/SDL.h>
#include <string>
#include <map>
#include <nlohmann/json_fwd.hpp>

namespace bbfx {

/// Standalone Effect Rack panel — lists all DAG nodes with enable/disable
/// toggles (LED feedback), MIDI learn, Gamepad learn, and Keyboard learn.
/// Extracted from PresetBrowserPanel (v3.5.1 I-1700).
class EffectRackPanel {
public:
    EffectRackPanel() = default;

    void render();

    /// Process an SDL key event for keyboard learn capture.
    /// Returns true if the event was consumed (learn was active and captured).
    bool handleKeyEvent(const SDL_Event& evt);

    /// Apply keyboard bindings each frame (call from StudioApp main loop).
    /// Bascule les nœuds liés à cette touche ; false s'il n'y en a pas.
    bool pressKey(SDL_Keycode key);

    /// Une fois par image, panneau ouvert ou non : un bouton de manette relié bascule son effet.
    void updateGamepad();

    /// Le prochain bouton de manette enfoncé allumera et éteindra ce nœud.
    void learnGamepad(const std::string& node);

    /// La prochaine touche enfoncée allumera et éteindra ce nœud.
    void learnKey(const std::string& node) { mKeyLearnNodeName = node; }
    bool isLearning() const { return !mKeyLearnNodeName.empty() || !mGamepadLearnNodeName.empty(); }

    /// Abandonne un apprentissage de touche ou de manette. Rend false s'il n'y en avait pas.
    bool cancelLearn();

    /// Un nœud change de nom : sa touche et son bouton de manette le suivent.
    void renameNode(const std::string& from, const std::string& to);

    /// Un nœud disparaît : on n'attend plus de touche pour lui. Sa liaison reste, pour une suppression annulée.
    void forgetNode(const std::string& name);

    /// JSON serialisation for project save/load.
    nlohmann::json toJson() const;
    void fromJson(const nlohmann::json& j);

private:
    // ── Gamepad learn ────────────────────────────────────────────────────
    GamepadListener mGamepad;           ///< bouton attendu
    std::string mGamepadLearnNodeName;  ///< Node awaiting gamepad binding (empty = not learning)
    std::map<std::string, std::string> mGamepadBindings;  ///< nodeName → sourceToken
    std::map<std::string, bool> mGamepadPrevButtonState;  ///< For edge detection

    // ── Keyboard learn ───────────────────────────────────────────────────
    std::string mKeyLearnNodeName;  ///< Node awaiting key binding (empty = not learning)
    std::map<std::string, SDL_Keycode> mKeyBindings;  ///< nodeName → key

    // ── Helpers ──────────────────────────────────────────────────────────
    static const char* sdlKeyName(SDL_Keycode key);
    /// Cette touche sert avant d'arriver au Rack : une liaison n'y marcherait jamais.
    static bool isTaken(const SDL_KeyboardEvent& key);
    /// Le Rack prend cette touche à un autre raccourci.
    static bool isConflictingKey(SDL_Keycode key);
};

} // namespace bbfx
