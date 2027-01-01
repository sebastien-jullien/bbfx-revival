#pragma once

#include "../../core/NodeSettings.h"

#include <string>
#include <vector>

namespace bbfx {

/// Canaux DMX : des valeurs brutes, de 0 à 1, pour ce qui n'a pas de fiche.
class DmxOutputNode : public AnimationNode {
public:
    explicit DmxOutputNode(const std::string& name);
    void update() override;
    void rebuildFromParams() override { makePorts(); }
    std::string getTypeName() const override { return "DmxOutputNode"; }

private:
    int whole(const char* name, int low, int high) const;
    void makePorts();

    ParamSpec mSpec;
    std::vector<AnimationPort*> mChannels;
};

} // namespace bbfx
