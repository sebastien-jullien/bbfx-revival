#pragma once

#include <functional>
#include <string>
#include <vector>

namespace bbfx {

/// Une page du guide : quoi faire, où, et comment on sait que c'est fait.
struct GuidePage {
    std::string title, text;
    std::vector<std::string> nodes;         ///< nœuds montrés par « Show me »
    std::string panel;                      ///< panneau ouvert et mis devant par « Show me »
    std::function<bool()> done;             ///< vide : une page à lire
    std::string help;                       ///< bouton qui le fait à la place de l'utilisateur
    std::function<void()> doIt;
};

/// Fenêtre d'accompagnement : la visite guidée, et « How it's made » d'un show. Elle reste devant l'espace de
/// travail et n'empêche rien.
class GuidePanel {
public:
    void open(std::string title, std::vector<GuidePage> pages);
    void close() { mPages.clear(); }
    bool isOpen() const { return !mPages.empty(); }
    int getPage() const { return mPage; }
    int getPageCount() const { return static_cast<int>(mPages.size()); }
    /// La page en cours est réussie.
    bool isDone() const { return mDone; }
    void turn(int pages);
    void render();
    void doIt() { if (isOpen() && mPages[mPage].doIt) mPages[mPage].doIt(); }

    /// Montre ces nœuds dans l'éditeur, ou ce panneau.
    std::function<void(const std::vector<std::string>&)> onShowNodes;
    std::function<void(const std::string&)> onShowPanel;
    std::function<void()> onFinished;

private:
    std::string mTitle;
    std::vector<GuidePage> mPages;
    int mPage = 0;
    bool mDone = false;
    float mDoneFor = 0.0f;          // secondes depuis la réussite
};

} // namespace bbfx
