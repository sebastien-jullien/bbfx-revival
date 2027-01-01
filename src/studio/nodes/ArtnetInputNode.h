#pragma once

#include "DmxInputNode.h"

namespace bbfx {

/// Entrée Art-Net : un univers reçu, depuis son premier canal.
class ArtnetInputNode : public DmxListener {
public:
    explicit ArtnetInputNode(const std::string& name = "");
    std::string getTypeName() const override { return "ArtnetInputNode"; }

private:
    Wanted wanted() const override;
};

} // namespace bbfx
