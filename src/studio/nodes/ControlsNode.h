#pragma once

#include "../../core/AnimationNode.h"
#include "../../core/ParamSpec.h"

#include <map>
#include <string>
#include <vector>

namespace bbfx {

/// Quelques boutons nommés, à relier où l'on veut : la poignée d'un effet ou d'une scène. Chacun est à la fois
/// un réglage, une entrée (faders, automation, MIDI) et une sortie du même nom.
class ControlsNode : public AnimationNode {
public:
    static constexpr std::size_t kMost = 8;

    /// `knobs` : « Energy=0.5; Speed=0.3 », de gauche à droite.
    ControlsNode(const std::string& name, const std::string& knobs);
    void update() override;
    void rebuildFromParams() override;
    std::string getTypeName() const override { return "ControlsNode"; }
    bool restsWhenStill() const override { return true; }

    struct Knob { std::string id, label; float value; };
    /// Lit la liste sans jamais lever : les boutons justes sont pris, `wrong` dit la première faute.
    static std::vector<Knob> read(const std::string& knobs, std::string& wrong);
    const std::vector<Knob>& getKnobs() const { return mKnobs; }

    /// Réouverture : valeur enregistrée d'un bouton qui n'est plus dans la liste, puis ce bouton, si un lien le tient encore.
    void remember(const std::string& id, float value) { mGone[id] = value; }
    void keep(const std::string& id);

private:
    void add(const Knob& knob);

    ParamSpec mSpec;
    std::string mBuilt;             // liste dont les boutons sont faits
    std::string mWrong;             // ce qui n'y est pas juste
    std::vector<Knob> mKnobs;
    std::map<std::string, float> mGone;
};

} // namespace bbfx
