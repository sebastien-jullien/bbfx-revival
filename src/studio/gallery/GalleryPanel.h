#pragma once

#include "Contents.h"
#include "Previews.h"

#include <functional>
#include <string>
#include <vector>

namespace bbfx {

/// La galerie d'accueil : les shows, les scènes, les effets, les exemples techniques et les modèles expliqués, chacun avec un
/// aperçu animé. Elle couvre l'espace de travail et le laisse intact dessous.
class GalleryPanel {
public:
    enum class Page { Shows, Scenes, Effects, Examples, Music };

    /// Ce que ses boutons demandent au Studio.
    struct Actions {
        std::function<void(const Content&)> play;       ///< plein écran, musique comprise
        std::function<void(const Content&)> explain;    ///< « How it's made »
        std::function<void(const Content&)> add;        ///< ajoute au projet ouvert
        std::function<void()> chooseTrack, listen, tour, showcase, newProject, openFile, close;
        std::function<void(const std::string&)> openProject;
    };

    explicit GalleryPanel(sol::state& lua) : mLua(lua) {}

    void show(bool on);
    void show(Page page) { mPage = page; show(true); }
    bool isShown() const { return mShown; }
    Page getPage() const { return mPage; }
    /// Lit les contenus un à un, même galerie fermée : elle s'ouvre alors complète.
    void update(float dt);
    void render(const std::vector<std::string>& recent);
    /// Texte de la page « Your music » pendant qu'un morceau est écouté ; vide : rien en cours.
    void setProgress(std::string what, float part) { mProgress = std::move(what); mPart = part; }

    const Contents& getContents() const { return mContents; }
    Contents& getContents() { return mContents; }
    const Previews& getPreviews() const { return mPreviews; }
    Actions actions;
    bool openAtStart = true;            ///< réglage montré en bas de la colonne
    std::function<void(bool)> onOpenAtStart;

private:
    void renderColumn(const std::vector<std::string>& recent);
    /// Les fiches d'une page qui répondent à la recherche, dans l'ordre d'affichage.
    std::vector<const Content*> cardsOf(Page page) const;
    void renderCards();
    void renderFamilies();
    void renderGrid(const std::vector<const Content*>& list, float wanted);
    void renderCard(const Content& content, float width);
    void renderMusic();

    sol::state& mLua;
    Contents mContents;
    Previews mPreviews;
    Page mPage = Page::Shows;
    bool mShown = false;
    int mAboutLines = 2;                // lignes de description d'une fiche
    std::string mFamily;                // famille d'effets montrée ; vide : toutes
    std::string mSearch;
    std::string mProgress;
    float mPart = 0.0f;
    double mClock = 0.0;
};

} // namespace bbfx
