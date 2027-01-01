#pragma once

#include "../core/AnimationNode.h"

namespace bbfx {

/// Le morceau du projet dans le graphe : sa lecture se commande par les entrées, et tout ce que
/// BBFx en sait sort en valeurs (OBJ-360-115). Une entrée n'agit que lorsqu'elle change : la
/// timeline, Lua et l'OSC gardent la main le reste du temps.
class MusicNode : public AnimationNode {
public:
    explicit MusicNode(const std::string& name);
    void update() override;
    std::string getTypeName() const override { return "MusicNode"; }

private:
    ParamSpec mSpec;
    std::map<std::string, float> mSeen;      // dernière valeur de chaque commande
    bool mFirst = true;                      // aucune image n'est encore passée
    bool changed(const char* input, float& value);
};

} // namespace bbfx
