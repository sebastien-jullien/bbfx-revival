#pragma once

#include "../../core/AnimationNode.h"
#include "../../core/ParamSpec.h"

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
    /// Lit la liste ; lève std::runtime_error si un nom revient ou si elle est trop longue.
    static std::vector<Knob> read(const std::string& knobs);
    const std::vector<Knob>& getKnobs() const { return mKnobs; }

private:
    ParamSpec mSpec;
    std::string mBuilt;             // liste dont les boutons sont faits
    std::vector<Knob> mKnobs;
};

} // namespace bbfx
