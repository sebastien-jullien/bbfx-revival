#pragma once
#include "Covering.h"

namespace bbfx {

/// Couvre les objets reliés d'une image, sous l'éclairage choisi.
class TextureNode : public Covering {
public:
    explicit TextureNode(const std::string& name);
    std::string getTypeName() const override { return "TextureNode"; }

private:
    void takeSettings() override;

    ParamSpec mSpec;
};

} // namespace bbfx
