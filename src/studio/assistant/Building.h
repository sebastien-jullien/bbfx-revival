#pragma once

#include "Tools.h"
#include "../../core/PortRef.h"

#include <nlohmann/json.hpp>

#include <memory>
#include <string>
#include <vector>

/// Ce que partagent les outils qui changent le projet : des valeurs contrôlées, et un geste entier ou rien.
namespace bbfx::assistant {

/// La scène de ce nœud ; vide : le décor commun.
std::string sceneOf(const AnimationNode& node);
/// La scène à l'image ; vide : le décor commun.
std::string shownScene();
/// La valeur demandée, telle qu'on la lit sur une carte.
std::string readable(const nlohmann::json& value);
/// La réponse d'un changement, une fois le graphe calculé : une erreur d'un de ces nœuds se dit tout de suite.
Outcome checked(std::vector<std::string> names, Reply reply);
/// Change ces réglages d'un nœud, d'un seul geste ; tout est contrôlé d'abord.
Outcome applyValues(const Desk& desk, AnimationNode& node, const nlohmann::json& values, const std::string& title, Reply reply);

/// Crée des nœuds et des liens d'un seul geste, ou rien : détruit sans `keep`, il défait tout.
class Builder {
public:
    Builder(sol::state& lua, const std::string& title);
    ~Builder();
    Builder(const Builder&) = delete;
    Builder& operator=(const Builder&) = delete;

    /// `scene` vide : décor commun. Rend le nom reçu.
    std::string node(const std::string& type, const std::string& name, const nlohmann::json& values, const std::string& scene);
    void link(const PortRef& from, const PortRef& to);
    void run(std::unique_ptr<Command> command);
    /// Garde le tout dans l'historique.
    void keep();
    const std::vector<std::string>& names() const { return mNames; }
    const std::vector<std::string>& notes() const { return mNotes; }

private:
    void check(AnimationNode& node, const std::string& setting, const nlohmann::json& value, const nlohmann::json& all);

    sol::state& mLua;
    std::unique_ptr<CompoundCommand> mSteps;
    std::vector<std::string> mNames, mNotes;
};

} // namespace bbfx::assistant
