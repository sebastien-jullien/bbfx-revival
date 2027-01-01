#pragma once

#include "FixtureImport.h"
#include "FixtureProfile.h"

#include <deque>
#include <filesystem>
#include <future>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace bbfx::light {

class ZipBox;

/// Les fiches livrées (resources/fixtures) et celles de l'utilisateur (Documents/BBFx/fixtures), par leur nom.
///
/// Livrées : les seize de la maison, une par fichier, et le catalogue libre, dans une archive. À nom égal, la fiche du
/// projet passe avant celle de l'utilisateur, qui passe avant la livrée. À n'appeler que depuis le fil de l'image.
class FixtureLibrary {
public:
    static FixtureLibrary& instance();

    struct Entry { std::string id, maker, model, kind; bool own = false; };
    /// Rangées par marque puis modèle, celles de la maison d'abord. La liste se lit dans un autre fil : vide tant que
    /// `isReady` est faux.
    const std::vector<Entry>& entries();
    std::vector<Entry> search(const std::string& words);
    /// Nulle si elle n'existe pas ou ne se lit pas ; `error` dit alors pourquoi.
    std::shared_ptr<const FixtureProfile> get(const std::string& id, std::string* error = nullptr);
    /// Une fiche portée par un projet : elle l'emporte sur celle du même nom tant que ce projet est ouvert.
    void keep(const FixtureProfile& profile);
    void forgetKept();
    void refresh();                                     ///< relit les dossiers
    /// Importe un fichier (.json d'Open Fixture Library, .qxf, .gdtf, .mvr) dans le dossier de l'utilisateur. Rend les noms ajoutés.
    std::vector<std::string> import(const std::string& path, std::string* error);

    bool isReady();                                     ///< la liste est lue ; la demander la fait lire
    void wait();                                        ///< finit de la lire sur place (Lua, essais, export)
    /// Change quand une fiche a pu changer : un nœud redemande alors la sienne.
    unsigned version() const { return mVersion; }

    /// Vrai pour « marque/modèle » en minuscules, chiffres, points et tirets : un nom de fiche n'est jamais un chemin.
    static bool isId(const std::string& id);
    /// Le nom qui convient à cette marque et à ce modèle.
    static std::string idOf(const std::string& maker, const std::string& model);
    /// Le dossier des fiches de l'utilisateur, créé au besoin.
    static std::filesystem::path ownFolder();

    /// Pour ne jamais arrêter l'image : lit le fichier dans un autre fil. Demander `imported` à chaque image. Un fichier demandé
    /// pendant qu'un autre se lit attend son tour.
    void importSoon(const std::string& path);
    bool isImporting() const { return mArriving.valid() || mAdding || !mWaiting.empty(); }
    struct Imported {
        std::string path;
        std::vector<std::string> ids;                   ///< les fiches lues, déjà là ou ajoutées
        std::vector<PlacedFixture> placed;              ///< les appareils d'un .mvr, à leur place
        std::string error;                              ///< ce qui n'a pas pu se lire
    };
    /// Ce qu'a donné `importSoon`, une seule fois ; rien tant que ce n'est pas fini. Un résultat par fichier, dans l'ordre demandé.
    std::optional<Imported> imported();
    /// Donne à chaque fiche reçue son nom dans la bibliothèque, et le reporte sur les appareils placés.
    void name(Arrived& arrived);
    /// Le nom sous lequel ranger cette fiche : celui de la même déjà là, sinon un nom libre (« -2 », « -3 »…).
    /// `given` : les noms déjà donnés aux fiches du même fichier, et ce qu'elles contiennent.
    std::string nameFor(const FixtureProfile& profile, std::map<std::string, std::string>* given = nullptr);

private:
    FixtureLibrary();
    ~FixtureLibrary();
    using Keys = std::vector<std::pair<std::string, std::string>>;
    struct Listed { std::vector<Entry> entries; std::vector<std::string> words; Keys keys; };
    struct Adding;
    struct Got { std::shared_ptr<const FixtureProfile> profile; std::string error; };
    static Listed readList(std::filesystem::path shipped, std::filesystem::path own);
    void take(Listed listed);
    void begin();
    Got read(const std::string& id);
    void takeBody(FixtureProfile& profile);
    bool addNext(Adding& now);
    void readNext();
    void namePlaced(Arrived& arrived);
    std::string knownAs(const std::string& spec);
    static std::filesystem::path piecesFolder();        // les maillages des fiches reçues
    void openPieces(bool again);

    std::vector<Entry> mEntries;
    std::vector<std::string> mWords;                    // ce qu'on cherche dans chacune, sans majuscules ni accents
    Keys mKeys;                                         // marque et modèle sans ponctuation, pour reconnaître le même appareil
    std::future<Listed> mComing;
    bool mListed = false;
    std::map<std::string, Got> mRead;
    std::map<std::string, std::shared_ptr<const FixtureProfile>> mKept;
    std::unique_ptr<ZipBox> mCatalogue;
    std::string mPartName, mPart;                       // la dernière marque lue dans le catalogue
    std::future<Arrived> mArriving;
    std::string mArrivingPath;
    std::deque<std::string> mWaiting;                   // les fichiers demandés ensuite
    std::unique_ptr<Adding> mAdding;                    // ce qui est lu et se range
    bool mPiecesOpen = false;
    unsigned mVersion = 1;
};

} // namespace bbfx::light
