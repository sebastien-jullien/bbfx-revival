#pragma once

#include "../core/PortRef.h"
#include <nlohmann/json.hpp>
#include <functional>
#include <string>
#include <vector>

namespace bbfx {

struct MidiMessage;

/// Centralised store + applicator for "Learn" bindings (MIDI / Gamepad /
/// Keyboard) targeting any DAG port. Designed to live above the per-input
/// learn helpers (MidiLearnManager, GamepadPanel learn, EffectRack key learn)
/// and unify their persistence.
///
/// The full ImGui LearnPanel UI uses this manager as its model; for
/// headless test purposes the manager exposes a stand-alone API.
class LearnBindingManager {
public:
    enum class SourceType {
        MidiCC = 0,
        MidiNote = 1,
        GamepadButton = 2,
        GamepadAxis = 3,
        KeyboardKey = 4
    };

    struct Binding {
        PortRef     target;
        SourceType  sourceType = SourceType::MidiCC;
        int         sourceId   = 0;
        float       scale      = 1.0f;
        float       offset     = 0.0f;
        bool        invert     = false;
        float       lastValue  = 0.0f;      ///< dernière position connue de la commande (non enregistrée)
        int         channel    = 0;         ///< 1 à 16 ; 0 : n'importe lequel (liaisons d'avant la 3.9)
        int         deviceId   = -1;        ///< -1 : n'importe lequel
        bool        released   = false;     ///< relâchée dans l'image de l'appui : le retour attend la suivante (non enregistré)

        /// Cette commande MIDI est la sienne.
        bool hears(const MidiMessage& message) const;
    };

    static LearnBindingManager& instance();

    /// Nom de nœud qui désigne le mode Performance : ses entrées sont « fader1 » à « fader8 » et « pad1 » à « pad16 ».
    static constexpr const char* kPerformance = "performance";

    // CRUD
    void addBinding(const Binding& b);
    bool removeBindingAt(size_t index);
    void clearAll();
    /// Fait ce geste sur les liaisons, en une étape que Ctrl+Z défait.
    void change(const std::string& title, const std::function<void()>& gesture);
    size_t bindingCount() const { return mBindings.size(); }
    const Binding& getBinding(size_t i) const { return mBindings.at(i); }
    Binding& getBindingMut(size_t i) { return mBindings.at(i); }
    const std::vector<Binding>& getBindings() const { return mBindings; }
    std::vector<Binding>& getBindings() { return mBindings; }

    // Apply a raw input value to the matching binding, computing the final
    // remapped value (scale + offset + invert) ready to be pushed onto a port.
    static float applyTransform(const Binding& b, float rawValue);

    // Find the first binding for a given (sourceType, sourceId). Returns -1
    // if not found.
    int findBindingIndex(SourceType type, int sourceId) const;

    // Enregistré dans le projet, sous extra.learnBindings.
    nlohmann::json toJson() const;
    void fromJson(const nlohmann::json& j, std::vector<std::string>* problems = nullptr);

private:
    std::vector<Binding> mBindings;
};

} // namespace bbfx
