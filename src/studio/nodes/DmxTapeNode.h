#pragma once

#include "../../core/NodeSettings.h"
#include "../../light/DmxTape.h"

#include <future>
#include <memory>
#include <optional>
#include <string>

namespace bbfx {

/// Un show de console enregistré, rejoué à la place du réseau : les appareils en source « network » et les nœuds d'entrée DMX
/// l'entendent comme si la console était là. De lui-même, il n'envoie rien aux vraies lampes.
///
/// Sa place ne dépend que du morceau, ou du temps du projet sans morceau : après un saut, dans une boucle ou à l'export, elle
/// est juste sans rien recaler.
class DmxTapeNode : public AnimationNode {
public:
    explicit DmxTapeNode(const std::string& name);
    ~DmxTapeNode() override;
    void update() override;
    void setEnabled(bool on) override;
    std::string getTypeName() const override { return "DmxTapeNode"; }

    /// Au début de chaque image, avant que les nœuds se calculent : ce que donnent les enregistrements.
    static void begin();
    /// Durée du dernier `begin`, en millisecondes.
    static double getCost();
    /// Secondes du morceau, ou du projet sans morceau : ce qui conduit la lecture, et ce qu'un enregistrement garde de son départ.
    static double clock();

private:
    void follow();                                      // le fichier choisi, lu dans un autre fil
    std::optional<double> place() const;                // vide : pas encore commencé, ou fini

    ParamSpec mSpec;
    std::string mFile;                                  // demandé
    std::future<std::shared_ptr<const light::DmxTape>> mReading;
    std::shared_ptr<light::DmxTape::Head> mHead;
    std::optional<double> mPlace;
};

} // namespace bbfx
