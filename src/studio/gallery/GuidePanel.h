#pragma once

#include <functional>
#include <string>
#include <vector>

namespace bbfx {

/// Une page du guide : quoi faire, où, et comment on sait que c'est fait.
struct GuidePage {
    std::string title, text;
    std::vector<std::string> nodes;         ///< nœuds montrés par « Show me »
    std::string panel;                      ///< panneau ouvert et mis devant par « Show me » ; `Lights/Boxes` : à cet onglet
    std::function<bool()> done;             ///< vide : une page à lire
    std::string help;                       ///< bouton qui le fait à la place de l'utilisateur
    std::function<void()> doIt;
    bool atOnce = false;                    ///< le panneau s'ouvre dès que la page se montre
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
    const GuidePage& getShown() const { return mPages.at(static_cast<std::size_t>(mPage)); }
    /// La page en cours est réussie.
    bool isDone() const { return mDone; }
    void turn(int pages);
    void render();
    void doIt() { if (isOpen() && mPages[mPage].doIt) mPages[mPage].doIt(); }

    /// Montre ces nœuds dans l'éditeur, ou ce panneau ; vrai si le panneau était fermé.
    std::function<void(const std::vector<std::string>&)> onShowNodes;
    std::function<bool(const std::string&)> onShowPanel;
    std::function<void(const std::string&)> onHidePanel;
    std::function<void()> onFinished;

private:
    void arrive(int page);
    bool showPanel(const std::string& panel);

    std::string mTitle;
    std::vector<GuidePage> mPages;
    int mPage = 0;
    bool mDone = false;
    bool mStays = false;            // étape déjà faite, rouverte par « Back » : on y vient pour relire
    float mDoneFor = 0.0f;          // secondes depuis la réussite
    std::string mOpened;            // panneau que le guide a ouvert de lui-même : la première page qui n'en parle pas le referme
    int mFront = 0;                 // images pendant lesquelles il se remet devant le panneau qu'il vient d'ouvrir
    bool mMoved = false;            // l'utilisateur l'a déplacé : il reste où il l'a mis
    float mHeight = 0.0f;           // sa hauteur à l'image d'avant : elle change d'une page à l'autre
};

} // namespace bbfx
