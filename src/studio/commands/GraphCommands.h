#pragma once

#include <functional>
#include <set>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>
#include <sol/forward.hpp>

#include "../project/ProjectSerializer.h"
#include "CommandManager.h"

namespace bbfx {

class OutputManager;

/// Lit un graphe donné par un script : {nodes, links} dans la forme des projets, ou avec les
/// noms courts (`name` pour `id`, from/fromPort/to/toPort). Lève une exception qui dit ce qui
/// ne va pas.
nlohmann::json graphFromScript(nlohmann::json graph);

/// Graphe de la scène à mettre dans un plugin : sans l'horloge ni les nœuds du programme, mais
/// avec les liens qui viennent de l'horloge. `only` : ces nœuds seulement.
nlohmann::json captureScene(const std::set<std::string>* only = nullptr);

/// Pose un graphe dans la scène, à la place des nœuds présents ou en plus d'eux. À exécuter
/// entre deux images : des nœuds partent.
class ApplyGraphCommand : public Command {
public:
    ApplyGraphCommand(std::string title, nlohmann::json graph, bool add, sol::state& lua);
    void execute() override;
    void undo() override;
    std::string description() const override { return mTitle; }
    /// Éléments qui n'ont pas pu être mis en place.
    const std::vector<std::string>& problems() const { return mProblems; }
    /// Nœuds créés, sous le nom qu'ils ont reçu.
    const std::vector<std::string>& created() const { return mCreated; }
private:
    std::string mTitle;
    nlohmann::json mGraph, mBefore;
    bool mAdd;
    sol::state& mLua;
    std::vector<std::string> mCreated, mProblems;
    std::string mScene;                         // à l'image quand le geste a été fait ; vide : décor commun
    std::string mShownBefore, mShownAfter;      // scènes à remettre à l'image
};

/// Refait des nœuds à partir de leur état modifié, sous leur nom et avec tous leurs liens. Sert à
/// ce qu'un nœud garde de sa création : le faire passer d'une scène à l'autre. À exécuter entre
/// deux images.
class RebuildNodesCommand : public Command {
public:
    /// `edit` reçoit le graphe {nodes, links} de ces nœuds et le modifie ; il peut en ajouter.
    using Edit = std::function<void(nlohmann::json&)>;
    RebuildNodesCommand(std::string title, std::set<std::string> names, Edit edit, sol::state& lua)
        : mTitle(std::move(title)), mNames(std::move(names)), mEdit(std::move(edit)), mLua(lua) {}
    void execute() override;
    void undo() override;
    std::string description() const override { return mTitle; }
private:
    std::string mTitle;
    std::set<std::string> mNames, mBuilt;
    /// Montre ce qui n'a pas pu être refait.
    static void tell(const std::vector<std::string>& problems);
    Edit mEdit;
    sol::state& mLua;
    nlohmann::json mBefore;
    std::string mShownBefore, mShownAfter;      // scènes à remettre à l'image
};

// ── Scènes (voir SceneNode) ── Toutes annulables, à appeler entre deux images.

/// Met ces nœuds dans une nouvelle scène, avec les objets, matières et effets qui s'y rattachent
/// par un lien d'objet 3D. Rend le nom de la scène, vide s'il n'y a rien à y mettre.
std::string makeScene(const std::vector<std::string>& nodes, const std::string& name, sol::state& lua);
/// Fait passer ces nœuds, et ce qui s'y rattache, dans une scène ; dans le décor commun si `scene`
/// est vide.
void moveToScene(const std::vector<std::string>& nodes, const std::string& scene, sol::state& lua);
/// Retire une scène en gardant ses nœuds, dans le décor commun.
void dissolveScene(const std::string& scene, sol::state& lua);

/// Montre une scène qu'un geste vient d'ajouter, et rend celle d'avant quand il s'annule. `before` se range en premier
/// dans le groupe, `after` en dernier : l'annulation se joue à rebours.
struct SceneShown { std::unique_ptr<Command> before, after; };
SceneShown showAddedScene(std::function<std::string()> name);

/// Une scène comme fichier réutilisable (`.bbfx-scene`) : ses nœuds, ses liens et ses réglages.
nlohmann::json captureSceneFile(const std::string& scene);
/// Ajoute une scène lue dans un fichier. Rend le nom qu'elle a reçu ; `problems` reçoit ce qui
/// manque, `made` tous les nœuds créés. Lève une exception si le document n'est pas une scène. Elle passe à l'image.
std::string addSceneFile(const nlohmann::json& document, sol::state& lua, std::vector<std::string>* problems = nullptr, std::vector<std::string>* made = nullptr);

/// Remplace les sorties.
class ApplyOutputsCommand : public Command {
public:
    using Apply = std::function<void(const nlohmann::json&)>;
    ApplyOutputsCommand(std::string title, nlohmann::json before, nlohmann::json after, Apply apply)
        : mTitle(std::move(title)), mBefore(std::move(before)), mAfter(std::move(after)), mApply(std::move(apply)) {}
    void execute() override { mApply(mAfter); }
    void undo() override { mApply(mBefore); }
    std::string description() const override { return mTitle; }
private:
    std::string mTitle;
    nlohmann::json mBefore, mAfter;
    Apply mApply;
};

/// Redonne vie aux nœuds en attente d'un type qui existe de nouveau, avec leurs valeurs et
/// leurs liens. Rend leur nombre. À appeler entre deux images.
int reviveMissingNodes(sol::state& lua);

} // namespace bbfx
