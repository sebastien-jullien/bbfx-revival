#pragma once

#include "GalleryPanel.h"
#include "GuidePanel.h"

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace bbfx {

class StudioApp;

/// L'accueil du Studio : la galerie, la lecture plein écran d'un contenu, la vitrine sans fin, le spectacle écrit
/// pour un morceau, « How it's made » et la visite guidée.
class ShowRoom {
public:
    ShowRoom(StudioApp& app, sol::state& lua);

    GalleryPanel& getGallery() { return mGallery; }
    const GalleryPanel& getGallery() const { return mGallery; }
    GuidePanel& getGuide() { return mGuide; }

    /// Un contenu de la galerie est à l'écran : Échap y revient.
    bool isStaged() const { return mStaged; }
    /// L'image seule : ni panneau, ni commande.
    bool isBare() const { return mStaged && mBare; }
    bool isShowcase() const { return mShowcase; }
    /// Un contenu va s'ouvrir, ou attend son morceau.
    bool isOpening() const { return mNext.has_value() || mWaiting; }
    const std::string& getTitle() const { return mTitle; }
    const std::string& getError() const { return mError; }

    // Tout ce qui remplace le projet ouvert demande d'abord quoi faire des modifications.
    void play(const Content& content);
    /// Ouvre un show dans l'espace de travail, en pause, avec ses explications ; un modèle, en lecture, avec ses consignes.
    void explain(const Content& content);
    /// Ouvre un modèle tout de suite : la question des modifications est déjà posée.
    void openTemplate(const std::string& name);
    /// Ajoute une scène ou un effet au projet ouvert ; après un simple essai, à celui que l'essai avait remplacé.
    void add(const Content& content);
    /// Un autre projet prend la place de ce qui jouait : l'écran, ses commandes et son guide le quittent.
    void forget();
    /// Écoute ce morceau, lui écrit un spectacle et le joue.
    void compose(const std::string& track);
    /// Un spectacle à jouer en direct, au micro.
    void listen();
    /// Tous les shows, l'un après l'autre, jusqu'à Échap.
    void showcase();
    void tour();

    void update(float dt);
    /// Dessine ce qui couvre l'espace de travail ; faux s'il n'y a rien à couvrir.
    bool render(const std::vector<std::string>& recent);
    /// Échap : arrête ce qui joue et revient à la galerie, ou ferme la galerie. Vrai si elle a servi.
    bool escape();
    /// F5 pendant un contenu : montre ou cache les commandes du mode Performance.
    void toggleControls();
    /// Flèches pendant la vitrine : show suivant ou précédent.
    void skip(int shows);

private:
    void present(const Content& content);       // l'ouvre dans l'espace de travail, et son guide s'il en a un
    void addHere(const Content& content);
    void tellAdded();                           // dit ce qui vient d'arriver dans le projet
    void stageWritten(const sol::table& document, const std::string& file, const std::string& name);      // joue le spectacle écrit pour un morceau
    void prepare(Content content);              // écran noir d'abord : lire un show prend un instant
    void openNext();
    void hear();                                // écoute le micro, sans morceau
    bool openAlone(const Content& content);     // une scène ou un effet, seul avec un morceau
    void raise();                               // le morceau est là : la lumière s'éteint
    void leaveStage();
    void finish();                              // fin d'un show
    void followComposition();
    void drawPicture();
    void drawTitle(const char* above, float alpha);
    std::vector<const Content*> shows() const;

    StudioApp& mApp;
    sol::state& mLua;
    GalleryPanel mGallery;
    GuidePanel mGuide;

    std::string mTitle, mAbout, mError;
    std::optional<Content> mNext;       // contenu à ouvrir
    int mFramesBefore = 0;              // images noires avant de l'ouvrir
    bool mByEar = false;                // il se jouera au micro
    bool mWaiting = false;              // ouvert, son morceau se charge
    float mWaited = 0.0f;
    bool mStaged = false, mBare = true;
    bool mShowcase = false;
    std::size_t mRank = 0;              // place dans la vitrine
    int mFailures = 0;                  // shows de suite qui ne s'ouvrent pas
    double mStart = 0.0, mEnd = 0.0;    // battements ; `mEnd` nul : jusqu'à Échap
    bool mRepeats = false;              // un contenu seul recommence au lieu de finir
    float mStill = 0.0f;                // secondes sans geste
    std::string mComposing;             // morceau dont l'analyse est attendue
    bool mAway = false;                 // la galerie a été quittée pendant l'écoute
    bool mOpening = false;              // c'est la salle elle-même qui ouvre un projet
    bool mTrial = false;                // le projet ouvert n'est que l'essai d'un contenu
    std::string mBefore;                // le projet que l'essai a remplacé, vide s'il n'avait pas de fichier
    std::map<int, std::string> mAdded;  // ajouts demandés, pas encore arrivés : numéro de la copie, titre
    int mExports = 0;                   // exports terminés, pour la visite guidée
    bool mExporting = false;
};

} // namespace bbfx
