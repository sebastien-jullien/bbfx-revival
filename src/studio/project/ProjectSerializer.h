#pragma once

#include "../../core/AutomationData.h"
#include "../../core/PortRef.h"

#include <map>
#include <map>
#include <set>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>
#include <sol/forward.hpp>

namespace bbfx {

/// Écrit et relit les projets `.bbfx-project` (JSON indenté).
///
/// L'ouverture se fait en deux temps : read() lit et valide tout le fichier sans toucher à la
/// scène, build() crée ensuite les nœuds et les liens. Le document lu est gardé : ce que cette
/// version ne connaît pas est recopié à la prochaine sauvegarde.
class ProjectSerializer {
public:
    struct NodePosition { std::string name; float x, y; };
    struct ChordData {
        std::string name;
        float startBeat, endBeat, hue;
        PortValues snapshot;
        float transitionBeats = 1.0f;
    };
    struct FaderData {
        std::string nodeName, portName;
        float minVal = 0.0f, maxVal = 1.0f;
    };
    struct TriggerSlotData {
        std::string label;
        std::string action;
        bool momentary = false;
        float hue = 0.0f;
        std::vector<std::string> macroActions; // v3.3: multi-action sequence
    };

    /// Tout ce qu'un projet contient en dehors des nœuds et des liens.
    struct ProjectState {
        std::vector<NodePosition> nodePositions;
        std::vector<ChordData> chords;
        float bpm = 120.0f;
        std::string timeSignature = "4/4";
        FaderData faders[8];
        AutomationData automation;
        std::vector<std::string> compositorStack;
        std::vector<std::string> wheelPresets;
        nlohmann::json crossfadeJson;                               // nul tant que les deux côtés sont vides
        std::vector<std::vector<TriggerSlotData>> triggerPages;
        std::map<std::string, PortValues> chordSnapshots;
        nlohmann::json chordZoneSnapshotsJson;                      // nul s'il n'y en a pas
        nlohmann::json midiMappings = nlohmann::json::array();
        nlohmann::json outputsJson;                                 // nul si le projet n'en dit rien
        nlohmann::json musicJson, scoreJson;                        // nuls sans morceau, sans partition
        nlohmann::json renderJson;                                  // nul pour l'image classique de la 3.5
        nlohmann::json rigJson;                                     // nul sans rien à garder du parc de lumière (LightRig)
        nlohmann::json extraJson = nlohmann::json::object();        // surfaceMap, camera, effectRack…
    };

    /// Un projet lu et validé.
    struct Document {
        nlohmann::json root;
        std::string version;
        ProjectState state;
    };

    /// Lit et valide un fichier. Rend false, avec getLastError(), s'il n'est pas utilisable.
    bool read(const std::string& path, Document& document);
    /// Même chose pour un projet déjà en mémoire : un show écrit en Lua.
    bool read(nlohmann::json root, Document& document);

    /// Nœuds et liens du graphe, dans la forme des projets : {nodes, links}. `only` : ces nœuds
    /// seulement, avec les liens entre eux et ceux qui leur viennent de l'horloge ; `touching`
    /// garde aussi leurs liens avec le reste du graphe.
    static nlohmann::json captureGraph(const std::vector<NodePosition>& positions, const std::set<std::string>* only = nullptr,
                                       bool touching = false);
    /// Vérifie un graphe {nodes, links} et relève la place de ses nœuds. Lève une exception qui
    /// dit ce qui ne va pas.
    static void checkGraph(nlohmann::json& graph, std::vector<NodePosition>& positions);
    /// Crée les nœuds et les liens d'un graphe vérifié. Rend, pour chaque nom demandé, le nom
    /// obtenu. Ce qui manque est noté dans problems().
    std::map<std::string, std::string> buildGraph(const nlohmann::json& graph, sol::state& lua);

    /// Crée les nœuds et les liens du projet dans le graphe. Ce qui ne peut pas être rétabli est
    /// noté dans problems() et ne gêne pas le reste.
    void build(Document& document, sol::state& lua);

    enum class SaveKind { Project, Autosave };
    /// Écrit le graphe et `state`. Un fichier écrit par une autre version est d'abord copié à
    /// côté, sous `<projet>.<version>.bak` (sauf sauvegarde automatique).
    bool save(const std::string& path, const ProjectState& state, SaveKind kind = SaveKind::Project);

    /// Oublie le dernier document lu : nouvelle scène.
    void forgetDocument();

    /// Un nœud change de nom : ce que le fichier dit de lui et que BBFx ne connaît pas le suit.
    void renameNode(const std::string& from, const std::string& to);

    /// Tout ce qui est enregistré en dehors du graphe, dans la forme du fichier.
    static nlohmann::json stateToJson(const ProjectState& state);

    const std::string& getLastError() const { return mLastError; }
    /// Éléments que la dernière ouverture n'a pas pu rétablir.
    const std::vector<std::string>& problems() const { return mProblems; }
    void addProblem(std::string problem);
    /// Ce qui commence ainsi est réparé.
    void forgetProblems(const std::string& start) { std::erase_if(mProblems, [&](const std::string& one) { return one.starts_with(start); }); }

private:
    nlohmann::json buildDocument(const ProjectState& state) const;

    std::string mLastError;
    std::vector<std::string> mProblems;
    nlohmann::json mOriginal;   // dernier document lu ou écrit
};

} // namespace bbfx
