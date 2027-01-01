#pragma once

#include "HeldField.h"
#include "LightDeskBar.h"
#include "../LightPatch.h"
#include "../../light/DmxSocket.h"
#include "../../light/DmxUniverses.h"
#include "../../light/FixtureImport.h"
#include "../../light/FixtureLibrary.h"

#include <sol/forward.hpp>

#include <array>
#include <functional>
#include <map>
#include <string>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

struct ImDrawList;
struct ImVec2;

namespace bbfx {

/// Le panneau Lights : la tête du pupitre, puis le parc, la carte DMX et les boîtiers.
///
/// Rien n'y relit le graphe à chaque image : le parc vient de LightPatch, refait quand il change.
class LightsPanel {
public:
    /// Ce que le panneau demande au Studio.
    struct Host {
        sol::state* lua = nullptr;
        std::function<void(std::function<void()>)> later;                           ///< entre deux images
        std::function<std::string(const char* filter, const char* title)> openFile;
        std::function<std::string(const char* filter, const char* title, const char* name)> saveFile;
        std::function<void(const std::string& node)> select;                        ///< le montre partout
        std::function<std::string()> selected;
    };
    enum class Tab { rig, map, boxes };

    void setHost(Host host) { mHost = std::move(host); }
    void render(bool* open);
    void show(Tab tab) { mAsked = static_cast<int>(tab); }      ///< à la prochaine image
    LightDeskBar& getDesk() { return mDesk; }

    /// Silhouette d'un appareil, tracée d'après son genre et sa grille de cellules.
    static void drawLamp(ImDrawList& list, ImVec2 from, float size, const std::string& kind, const light::FixtureProfile* profile, unsigned light);
    /// Ouvre la bibliothèque : pour ajouter, ou pour changer le modèle d'un nœud.
    void openLibrary(const std::string& replaced);
    /// Lit un fichier de fiche ou une installation, dans un autre fil ; la bibliothèque ou l'installation s'ouvre ensuite.
    void importSoon(const std::string& path);
    /// Le même, en attendant la fin (essais). Rend une phrase d'erreur, vide si tout va bien.
    std::string importNow(const std::string& path);
    /// Pose les appareils de l'installation lue, en regroupant ceux d'une même ligne. Rend le nombre de nœuds.
    int placeRig();
    std::size_t getPlacedCount() const { return mPlaced.size(); }
    /// Choisit les routes et les garde sur ce PC.
    static void setRoutes(std::vector<light::Route> routes);

private:
    void renderRig();
    void renderRigButtons(const LightPatch& patch);
    void renderLine(const LightPatch::Line& line);
    void renderLocated();
    void renderLibrary();
    void renderPlaced();
    void renderMap();
    void renderBoxes();
    using Goals = std::map<std::tuple<std::string, std::string, int>, int>;         ///< combien de lignes vont au même endroit
    void renderRoute(light::Route& route, int row, const light::DmxUniverses::Sent& state, const Goals& goals, bool& changed);
    void askSeveral(const std::vector<light::Route>& routes, const std::vector<int>& alone);
    void renderSeveral(std::vector<light::Route>& routes, bool& changed);
    void renderFound(std::vector<light::Route>& routes, bool& changed);
    void renderHeard();
    void addLamps();
    void askImport();
    std::string take(light::FixtureLibrary::Imported done);
    void saveSheet();
    using Wanted = std::vector<std::pair<std::string, std::variant<int, std::string>>>;
    void change(const std::string& node, Wanted wanted);                            ///< un seul geste annulable
    int countOf(const light::FixtureProfile& profile) const;
    std::string layoutOf(const light::FixtureProfile& profile) const;
    /// Où mène une adresse, vue de ce PC : illisible, tout le réseau, un autre réseau, ou un boîtier qu'il peut joindre.
    enum class Place { none, wrong, everyone, elsewhere, reached };
    Place placeOf(const std::string& address);
    void lookAround();

    Host mHost;
    LightDeskBar mDesk;
    int mAsked = -1;                        // onglet à montrer
    HeldField mField;                       // le champ en cours de saisie, dans le parc ou les boîtiers
    light::Route mSeveral;                  // « Add several universes » : le premier
    int mSeveralCount = 1;
    bool mOpenSeveral = false;
    double mAskedAt = -1.0;                 // « Look for boxes », à cette heure d'ImGui
    // Ce que le panneau sait du réseau, relu toutes les deux secondes : des centaines de lignes le demandent à chaque image.
    double mLookedAt = -1.0;
    std::vector<light::NetworkCard> mCards;
    std::string mCardNames, mAllCards;      // les adresses de ce PC, les premières et toutes ; vide : aucun réseau
    std::map<std::string, Place> mPlaces;

    // Bibliothèque
    bool mOpenLibrary = false;
    std::string mReplaced;                  // nœud dont on change le modèle ; vide : on en ajoute
    std::string mWords, mKind, mChosen, mMode, mLayout;     // `mLayout` vide et `mCount` 0 : selon le genre d'appareil
    int mCount = 0;
    std::vector<light::FixtureLibrary::Entry> mFound;
    std::string mFoundFor = "?";

    // Installation lue dans un fichier
    std::vector<light::PlacedFixture> mPlaced;
    bool mOpenPlaced = false;
    std::string mPlacedFile;

    // Carte
    int mUniverse = 1, mSource = 0;         // envoyé, reçu en Art-Net, reçu en sACN
    int mHeard = 1;                         // univers écouté
    bool mListening = false;
};

} // namespace bbfx
