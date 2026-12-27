#pragma once

#include <string>

#include <nlohmann/json.hpp>

#include "../../core/AnimationNode.h"

namespace bbfx {

/// Tient la place d'un nœud qui n'a pas pu être construit : plugin absent ou désactivé,
/// shader introuvable. Il ne calcule rien, mais garde l'état et les liens du nœud d'origine,
/// que la prochaine sauvegarde récrit tels quels.
class MissingNode : public AnimationNode {
public:
    MissingNode(const std::string& name, nlohmann::json saved, const std::string& reason);

    std::string getTypeName() const override { return "MissingNode"; }
    /// Type du nœud d'origine.
    std::string getWantedType() const { return mSaved.value("type", std::string()); }
    /// État à enregistrer : celui d'origine, sous le nom actuel.
    nlohmann::json savedState() const;

private:
    nlohmann::json mSaved;
};

} // namespace bbfx
