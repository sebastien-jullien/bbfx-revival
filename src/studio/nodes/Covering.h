#pragma once

#include "../../core/AnimationNode.h"
#include "../../core/ParamSpec.h"

#include <map>
#include <set>
#include <string>
#include <vector>

namespace bbfx {

/// Un nœud qui habille les objets 3D reliés à son entrée `entity` : une image, une matière, ou celle d'un autre nœud.
///
/// Personne ne retient ce que portait l'objet : c'est lui qui demande qui l'habille (`materialFor`), à chaque image.
/// Le dernier relié l'emporte, parmi ceux qui sont allumés et prêts. Sans aucun, l'objet remet ses propres matières.
/// Un objet recréé (autre maillage, annulation, projet rouvert) retrouve donc toujours ce qui le couvre.
class Covering : public AnimationNode {
public:
    /// La matière que cet objet doit porter, vide s'il porte les siennes.
    static std::string materialFor(const AnimationNode& object);

    const std::vector<std::string>& getCurrentTargets() const { return mTargets; }
    /// Rang de la liaison avec cet objet : le plus grand est le dernier relié. 0 : aucune.
    unsigned getApplySeq(const std::string& target) const;

    void update() override;
    void setEnabled(bool en) override;
    void onLinkChanged() override;
    void cleanup() override;

protected:
    explicit Covering(const std::string& name) : AnimationNode(name) {}

    /// Lit les réglages et appelle `cover` quand la matière voulue est prête à être montrée.
    virtual void takeSettings() = 0;
    /// La matière montrée à partir de maintenant ; vide : les objets reprennent les leurs.
    void cover(const std::string& material);
    const std::string& getCover() const { return mMaterial; }
    /// Rhabille un objet relié (`mine`), ou qui vient de perdre sa liaison.
    virtual void dress(AnimationNode& target, bool mine);
    /// Une matière qui montre cette image, faite une fois pour toutes. `lighting` : unlit, lit ou emissive.
    std::string wrapped(const char* prefix, const std::string& texture, const std::string& lighting);

private:
    void followLinks();
    void dressAll();

    std::string mMaterial;
    std::vector<std::string> mTargets;
    std::map<std::string, unsigned> mRank;
    std::set<std::string> mMade;        // matières faites par `wrapped`, retirées avec le nœud
};

} // namespace bbfx
