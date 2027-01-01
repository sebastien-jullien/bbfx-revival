#pragma once

#include "../../core/NodeSettings.h"

#include <string>
#include <utility>
#include <vector>

namespace bbfx {

/// Un nœud dont les sorties `ch1`, `ch2`… sont les canaux d'un univers reçu, de 0 à 1.
class DmxListener : public AnimationNode {
public:
    void update() override;
    void rebuildFromParams() override { makePorts(); }

protected:
    struct Wanted { std::string protocol; int universe, channel, count; };
    explicit DmxListener(const std::string& name) : AnimationNode(name) {}
    virtual Wanted wanted() const = 0;
    void makePorts();
    /// Le réglage et les sorties communs aux deux nœuds ; les canaux se font par `makePorts`.
    void declareLoss();

    ParamSpec mSpec;

private:
    std::vector<AnimationPort*> mChannels;
    std::pair<std::string, int> mHeard;                 // l'univers dont viennent les valeurs montrées
};

/// Entrée DMX : les canaux reçus par Art-Net ou sACN.
class DmxInputNode : public DmxListener {
public:
    explicit DmxInputNode(const std::string& name);
    std::string getTypeName() const override { return "DmxInputNode"; }

private:
    Wanted wanted() const override;
};

} // namespace bbfx
