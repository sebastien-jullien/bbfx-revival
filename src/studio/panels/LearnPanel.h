#pragma once
#include "../../input/GamepadManager.h"

#include "../LearnBindingManager.h"
#include <SDL3/SDL.h>
#include <imgui.h>
#include <nlohmann/json_fwd.hpp>
#include <functional>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace bbfx {

struct MidiMessage;

/// LearnPanel — unified MIDI / Gamepad / Keyboard "Learn" panel.
/// Une fois « Learn » cliqué, la première commande touchée est retenue : MIDI, manette ou clavier.
/// Les liaisons vivent dans LearnBindingManager.
///
/// UI: a searchable, filterable table of every DAG port. Each row exposes
///   - the current binding (or "—" if none)
///   - a `Learn` button (single-shot capture)
///   - inline scale / offset / invert editing
///   - a `Clear` button
/// A toolbar offers `Auto-map all` (sequential capture across visible ports)
/// and `Clear All` (with confirm modal).
class LearnPanel {
public:
    LearnPanel() = default;

    void render();

    /// Une fois par image, panneau ouvert ou non : apprend, puis pousse sur chaque entrée reliée
    /// la commande qui vient de bouger.
    void update(const std::vector<MidiMessage>& messages);

    /// Reçoit ce qui vise un fader (0 à 7) ou un pad (0 à 15) du mode Performance.
    std::function<void(int fader, float position)> onFader;
    std::function<void(int pad, bool pressed)> onPad;

    /// Persistence via LearnBindingManager (proxied here so StudioApp can
    /// integrate the panel into project save/load directly).
    nlohmann::json toJson() const;
    void fromJson(const nlohmann::json& j);

    bool isVisible() const { return mVisible; }
    /// Fermer le panneau arrête l'apprentissage en cours.
    void setVisible(bool v) { if (mVisible && !v) cancelLearn(); mVisible = v; }
    void toggle() { setVisible(!mVisible); }

    bool isLearning() const { return !mLearning.empty(); }
    void startLearn(const PortRef& target);
    void cancelLearn();
    /// Le nœud dont une entrée est attendue change de nom, ou disparaît.
    void renameNode(const std::string& from, const std::string& to);
    void forgetNode(const std::string& name);

private:
    bool mVisible = false;
    GamepadListener mGamepad;                 ///< commande de manette attendue

    // Capture state
    PortRef mLearning;                        ///< entrée en attente d'un geste ; vide : aucune
    bool mAutoMapAll = false;                 ///< sequential capture across filtered ports
    size_t mAutoMapIndex = 0;
    std::vector<PortRef> mAutoMapList;        ///< snapshot of ports to walk
    std::set<std::tuple<LearnBindingManager::SourceType, int, int, int>> mAutoMapUsed;   ///< commandes déjà données pendant ce parcours
    bool mPendingClearAll = false;            ///< triggers confirm modal

    // Filters
    char  mSearch[128] = {0};
    std::string mFilterNodeName;              ///< empty = all nodes
    bool  mFilterFloat   = true;
    bool  mFilterInt     = true;
    bool  mFilterBool    = true;
    bool  mFilterTrigger = true;

    // ── UI helpers ───────────────────────────────────────────────────────
    std::vector<PortRef> collectPorts() const;
    /// Les entrées qui passent les filtres, refaites quand le graphe ou les filtres changent.
    const std::vector<PortRef>& listPorts();
    std::vector<PortRef> mRows;
    std::string mRowsFor;
    bool passesFilters(const PortRef& p) const;
    /// Pousse une commande du mode Performance ; `before` est sa valeur précédente.
    void playPerformance(const std::string& command, float value, float before) const;
    /// Pousse la valeur d'une commande sur ce qu'elle vise. Seul un mouvement écrit : au repos, l'entrée reste réglable ailleurs.
    void push(LearnBindingManager::Binding& binding, float value) const;
    static const char* sourceTypeLabel(LearnBindingManager::SourceType t);
    static std::string bindingLabel(const LearnBindingManager::Binding& b);

    // ── Capture helpers ──────────────────────────────────────────────────
    void capture(const std::vector<MidiMessage>& messages);
    /// Lie cette commande à l'entrée attendue. Faux si le parcours l'a déjà donnée à une autre : un seul geste de
    /// fader envoie des dizaines de messages.
    bool completeLearn(LearnBindingManager::SourceType type, int sourceId, int channel = 0, int deviceId = -1);
    void advanceAutoMap();
};

} // namespace bbfx
