#pragma once

#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace bbfx {
class Animator;

/// Chaîne des effets d'image, dans l'ordre où ils s'appliquent : ordre, extinction, solo, réglages.
class CompositorStackPanel {
public:
    /// Supprime un nœud, de façon annulable.
    void setDeleteCallback(std::function<void(const std::string&)> fn) { mDeleteFn = std::move(fn); }
    /// Crée un nœud pour l'effet de ce nom.
    void setCreateCallback(std::function<void(const std::string&)> fn) { mCreateFn = std::move(fn); }
    void setAnimator(Animator* anim) { mAnimator = anim; }
    void render();

    /// Nœuds d'effet, du premier appliqué au dernier.
    std::vector<std::string> getStackOrder() const;
    /// Ordre d'un projet d'avant la 3.5.3, où les nœuds ne portaient pas encore le leur.
    void restoreOrder(const std::vector<std::string>& order);
    /// Place un effet au rang d'un autre (annulable).
    void move(const std::string& name, int rank);
    /// N'allume que cet effet ; un second appel rend l'état d'avant (annulable).
    void solo(const std::string& name);
    /// Un autre projet : plus de solo en cours.
    void reset() { mSolo.clear(); mBeforeSolo.clear(); }

    void renameNode(const std::string& from, const std::string& to) {
        if (mSolo == from) mSolo = to;
        for (auto& [name, on] : mBeforeSolo) if (name == from) name = to;
    }

private:
    Animator* mAnimator = nullptr;
    std::string mSolo;                                       // l'effet resté seul ; vide : pas de solo en cours
    std::vector<std::pair<std::string, bool>> mBeforeSolo;   // ce qui était allumé avant lui
    std::function<void(const std::string&)> mDeleteFn, mCreateFn;
    float mEditedFrom = 0.0f;
};

} // namespace bbfx
