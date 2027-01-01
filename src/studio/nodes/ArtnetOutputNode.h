#pragma once

#include "../../core/NodeSettings.h"

#include <string>
#include <vector>

namespace bbfx {

/// Sortie Art-Net : les entrées `ch1`, `ch2`… vers un boîtier nommé par son adresse. Sans adresse, vers un univers du projet.
/// Les paquets eux-mêmes sont l'affaire de `light::DmxSender` : deux nœuds sur le même univers le remplissent ensemble.
class ArtnetOutputNode : public AnimationNode {
public:
    explicit ArtnetOutputNode(const std::string& name = "");
    void update() override;
    void rebuildFromParams() override { makePorts(channelCount()); }
    std::string getTypeName() const override { return "ArtnetOutputNode"; }

    /// Relie graves, médiums et aigus du premier analyseur de son à ch1, ch2 et ch3.
    void quickAssignAudio();

private:
    int channelCount() const;
    void makePorts(int count);

    ParamSpec mSpec;
    std::vector<AnimationPort*> mChannels;
};

/// L'univers de `DmxUniverses` que désigne un réglage « adresse, univers » : celui du boîtier, ou celui du projet sans adresse.
/// 0 s'il n'existe pas ; `problem` dit alors pourquoi.
int universeAt(const std::string& address, int universe, std::string& problem);

} // namespace bbfx
