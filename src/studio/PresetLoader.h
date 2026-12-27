#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>
#include <sol/forward.hpp>

namespace bbfx {

class Command;

/// Chargement des presets `lua/presets/<nom>.lua` dans le graphe (OBJ-353-110 à 114).
///
/// Chaque chargement donne une copie indépendante : ses nœuds portent des noms
/// uniques (`perlin_pulse_mesh`, puis `perlin_pulse_2_mesh`), liens et paramètres
/// compris. Le chargement et le retrait passent par CommandManager : ils
/// s'annulent et se rétablissent comme n'importe quel geste.
class PresetLoader {
public:
    enum class State { Pending, Loaded, Failed };

    /// Une copie d'un preset présente (ou attendue) dans le graphe.
    struct Instance {
        int id = 0;
        std::string presetName;
        std::string object;               ///< objet 3D à habiller, choisi ou visé au moment du geste
        std::string prefix;               ///< nom réellement utilisé (`perlin_pulse_2`)
        std::string primary;              ///< nœud principal
        std::vector<std::string> nodes;   ///< noms réels des nœuds créés
        std::vector<std::string> problems; ///< réglages et liens qui n'ont pas trouvé leur place
        State state = State::Pending;
    };

    /// Réserve un identifiant pour un chargement à venir. Un preset sans objet 3D habille `object`.
    static int reserve(const std::string& presetName, const std::string& object = "");

    /// Charge le preset dans le graphe. Rend false, sans rien créer, si le fichier
    /// manque ou n'est pas un preset. À appeler hors du dessin et du calcul du graphe.
    static bool load(int id, sol::state& lua);

    /// Reprend dans une copie les nœuds d'un preset déjà dans le graphe (projet rouvert) : elle se retire comme les autres.
    static int adopt(const std::string& presetName, const std::vector<std::string>& nodes);

    /// Retrouve une copie par son identifiant (nullptr si inconnue).
    static const Instance* find(int id);

    /// Copie à laquelle appartient un nœud présent dans le graphe (nullptr si aucune).
    static const Instance* ownerOf(const std::string& nodeName);

    /// Un nœud change de nom : il reste dans sa copie.
    static void renameNode(const std::string& from, const std::string& to);

    /// Retire du graphe, en un seul geste annulable, les nœuds encore présents d'une
    /// copie. Rend le nombre de nœuds retirés.
    static int unload(int id, sol::state& lua);
    /// Le même retrait, prêt à être glissé dans un geste plus large (nullptr s'il n'y a rien à retirer).
    static std::unique_ptr<Command> unloadCommand(int id, sol::state& lua);

    /// Abandonne un chargement réservé mais pas encore exécuté.
    static void cancel(int id);

    /// Oublie l'appartenance des nœuds (scène vidée).
    static void clear();
};

} // namespace bbfx
