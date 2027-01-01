#pragma once
#include "../../core/AnimationNode.h"
#include "../../core/ParamSpec.h"
#include "../../fx/PostProcessStack.h"
#include <map>
#include <optional>
#include <string>

namespace bbfx {

/// Ajoute un effet à l'image montrée au public. Les réglages de l'effet choisi sont des entrées du
/// nœud : ils se relient, s'automatisent et se confient à un fader comme les autres.
class PostProcessNode : public AnimationNode {
public:
    PostProcessNode(const std::string& name, PostProcessStack* stack);
    ~PostProcessNode() override;

    void update() override;
    void cleanup() override;
    void rebuildFromParams() override { chooseEffect(); }
    std::string getTypeName() const override { return "PostProcessNode"; }
    std::optional<std::pair<float, float>> knownRange(const std::string& port) const override;

    void setEnabled(bool en) override;

    /// Réglages de l'effet choisi, avec leur valeur d'office.
    const std::map<std::string, float>& getSettings() const { return mSettings; }

    /// Vrai si le calcul de cet effet a changé avec la 3.9 : un projet d'avant garde le sien.
    static bool changedIn39(const std::string& effect);

    /// Rang dans la chaîne, du premier appliqué au dernier.
    int getRank() const;

private:
    void chooseEffect();

    PostProcessStack* mStack;
    ParamSpec mSpec;
    std::string mEffectName;       ///< Nom dans la pile, propre à ce nœud
    std::string mMaterial;         ///< Matériau de l'effet choisi
    std::map<std::string, float> mSettings;
    std::map<std::string, std::map<std::string, float>> mKept;   ///< Réglages laissés, par matériau
};

/// Nom d'avant la 3.5.1 : les projets de l'époque retrouvent leur effet.
class CompositorNode : public PostProcessNode {
public:
    using PostProcessNode::PostProcessNode;
    std::string getTypeName() const override { return "CompositorNode"; }
};

} // namespace bbfx
