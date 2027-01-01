#pragma once

#include <compare>
#include <functional>
#include <map>
#include <string>

#include <nlohmann/json.hpp>

namespace bbfx {

class AnimationPort;

/// Désigne une entrée d'un nœud. Le nœud et le port restent séparés, en mémoire comme dans les
/// projets : les deux noms peuvent contenir des points (« Torus.001 », « position.x »).
struct PortRef {
    std::string node, port;

    auto operator<=>(const PortRef&) const = default;
    bool empty() const { return node.empty(); }
    /// Texte à afficher. Ne pas le redécouper : garder le PortRef.
    std::string label() const { return node + "." + port; }

    /// Dit si une entrée existe ; avec un port vide, si le nœud existe.
    using Exists = std::function<bool(const PortRef&)>;
    /// Sépare un ancien nom collé « nœud.port » : au point qui donne une entrée existante,
    /// sinon à celui qui donne un nœud existant, sinon au premier.
    static PortRef split(const std::string& joined, const Exists& exists);
    /// Même chose sur le graphe en cours.
    static PortRef split(const std::string& joined);
};

/// Entrée désignée dans le graphe en cours, nullptr si elle n'existe pas.
AnimationPort* findInput(const PortRef& ref);

/// Des valeurs d'entrées : cliché, accord.
using PortValues = std::map<PortRef, float>;

/// Une liste d'objets { node, port, value }.
nlohmann::json toJson(const PortValues& values);
/// Lit cette liste, ou l'objet { "nœud.port": valeur } écrit jusqu'à la 3.5.2.
PortValues portValuesFromJson(const nlohmann::json& j, const PortRef::Exists& exists);
PortValues portValuesFromJson(const nlohmann::json& j);

/// Un nœud change de nom : ses valeurs le suivent.
void renameNode(PortValues& values, const std::string& from, const std::string& to);

/// Un nœud change de nom dans une action de pad ou de timeline : « enable:nœud », « set_param:nœud.entrée=1 »…
void renameNodeInAction(std::string& action, const std::string& from, const std::string& to);

/// Vrai si cette entrée choisit dans une liste : elle ne se mélange pas, elle bascule.
bool isChoice(const PortRef& ref);

/// Écrit chaque valeur sur son entrée. Une entrée absente est ignorée.
void applyValues(const PortValues& values);

/// Mène des entrées de leurs valeurs du moment à celles d'un accord, en un nombre de temps.
class PortFade {
public:
    /// Remplace le fondu en cours. Durée nulle : les valeurs sont posées tout de suite.
    /// `late` : temps déjà écoulé depuis le vrai début, qui tombe entre deux images.
    void start(const PortValues& target, float beats, float late = 0.0f);
    /// Avance d'autant de temps et pose les valeurs intermédiaires.
    void advance(float beats);
    void stop() { mTarget.clear(); }
    /// Un nœud change de nom pendant le fondu.
    void renameNode(const std::string& from, const std::string& to) {
        bbfx::renameNode(mFrom, from, to);
        bbfx::renameNode(mTarget, from, to);
    }

private:
    PortValues mFrom, mTarget;
    float mBeats = 0.0f;
    float mDone = 0.0f;
};

} // namespace bbfx
