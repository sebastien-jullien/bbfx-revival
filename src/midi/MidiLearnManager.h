#pragma once
#include "MidiMessage.h"
#include <string>
#include <functional>
#include <vector>
#include <map>
#include <nlohmann/json_fwd.hpp>

namespace bbfx {

/// Ce que commande une liaison MIDI.
struct MidiLearnTarget {
    std::string type;     // "fader", "trigger" (pad), "port", "rack_toggle"
    int index = -1;       // numéro du fader, ou place du pad sur la page affichée
    std::string nodeName;
    std::string portName;

    bool operator==(const MidiLearnTarget&) const = default;
};

/// Un contrôle ou une note relié à une cible.
struct MidiBinding {
    int deviceId = -1;     // -1 = n'importe lequel
    int channel = 0;       // 0 = n'importe lequel
    std::string midiType;  // "cc" ou "note"
    int number = -1;
    MidiLearnTarget target;
    float min = 0.0f, max = 1.0f;
    bool pressed = false;  // enfoncé au dernier message (non enregistré)

    bool matches(const MidiMessage& message) const;
};

/// Liaisons MIDI, et apprentissage : le prochain contrôle touché devient celui de la cible.
class MidiLearnManager {
public:
    static MidiLearnManager& instance();

    /// Reçoit le message appris à la place d'une liaison.
    using Captured = std::function<void(const MidiMessage&)>;
    /// Rend le numéro de cet apprentissage.
    unsigned startLearn(const MidiLearnTarget& target, Captured captured = nullptr);
    void cancelLearn();
    /// N'arrête que cet apprentissage-là, s'il est encore le présent.
    void cancelLearn(unsigned one) { if (one == mLearnNumber) cancelLearn(); }
    bool isLearning() const { return mLearning; }
    bool isLearning(const MidiLearnTarget& target) const { return mLearning && mLearnTarget == target; }
    const MidiLearnTarget& getLearnTarget() const { return mLearnTarget; }

    /// Agit sur la cible d'une liaison : valeur de 0 à 1, et vrai si le contrôle est enfoncé
    /// (`binding.pressed` dit s'il l'était déjà).
    using Apply = std::function<void(const MidiBinding&, float value, bool pressed)>;
    /// Une fois par image, avec les messages de l'image.
    void process(const std::vector<MidiMessage>& messages, const Apply& apply);

    void addBinding(const MidiBinding& binding);
    void removeBinding(int index);
    void removeBindings(const MidiLearnTarget& target);
    /// Oublie toutes les liaisons et l'apprentissage en cours.
    void clearBindings();
    const std::vector<MidiBinding>& getBindings() const { return mBindings; }
    std::vector<MidiBinding>& getBindings() { return mBindings; }
    /// Liaison d'une cible, nullptr si elle n'en a pas.
    const MidiBinding* find(const MidiLearnTarget& target) const;

    nlohmann::json toJson() const;
    /// Remplace les liaisons ; lève une erreur sans rien changer si la liste est mal faite.
    void fromJson(const nlohmann::json& j) { mBindings = read(j); }
    static std::vector<MidiBinding> read(const nlohmann::json& j);

private:
    MidiLearnManager() = default;
    /// Vrai si le message termine l'apprentissage.
    bool capture(const MidiMessage& message);

    bool mLearning = false;
    unsigned mLearnNumber = 0;
    MidiLearnTarget mLearnTarget;
    Captured mCaptured;
    std::vector<MidiBinding> mBindings;
};

} // namespace bbfx
