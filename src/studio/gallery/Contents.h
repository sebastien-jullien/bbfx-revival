#pragma once

#include <sol/sol.hpp>

#include <filesystem>
#include <string>
#include <utility>
#include <vector>

namespace bbfx {

/// Un contenu livré, tel que la galerie le présente. Tout vient de son script.
struct Content {
    enum class Kind { Show, Scene, Effect, Example, Template };
    /// Une chose à essayer dans ce show, et les nœuds qu'elle montre.
    struct Try { std::string text; std::vector<std::string> nodes; };
    /// Un groupe de nœuds titré et commenté.
    struct Group { std::string title, comment; std::vector<std::string> nodes; };
    /// Une consigne à suivre pas à pas, et ce qu'elle montre : des nœuds, ou un panneau et son onglet (`Lights/Boxes`).
    struct Step { std::string title, text; std::vector<std::string> nodes; std::string panel; };

    Kind kind = Kind::Show;
    std::string key;            ///< nom du script, sans extension : `ignition`
    std::string file;           ///< chemin du script
    std::string title, about;
    std::string family;         ///< famille d'un effet
    std::string tags;           ///< ses mots-clés, pour la recherche
    double bpm = 0.0;
    std::string length;         ///< « 2:00 », pour un show
    std::string facts() const;  ///< « 128 BPM, 2:00 »
    bool live = false;          ///< un show sans partition : il attend quelqu'un aux commandes
    bool written = false;       ///< une scène de l'utilisateur (SceneCode)
    std::vector<Group> groups;
    std::vector<Try> tries;
    std::vector<Step> guide;    ///< ce qu'il faut régler pour s'en servir, avant le reste
    std::string error;          ///< pourquoi son script ne se lit pas
    /// Répond à cette recherche, dans l'une ou l'autre langue.
    bool matches(const std::string& search) const;
    /// Il a de quoi remplir le guide.
    bool isExplained() const { return !(groups.empty() && tries.empty() && guide.empty()); }
};

/// Les contenus livrés et les scènes de l'utilisateur, lus un à un pour ne jamais retarder une image.
class Contents {
public:
    /// Lit encore un script ; faux quand tout est lu.
    bool readNext(sol::state& lua);
    bool isRead() const { return mRead && mNext == mAll.size(); }
    /// Relit les scènes de l'utilisateur si leur dossier a changé.
    void refresh();
    /// Ceux qui sont déjà lus, dans l'ordre d'affichage.
    std::vector<const Content*> of(Content::Kind kind) const;
    const Content* find(Content::Kind kind, const std::string& key) const;
    /// Un modèle de projet, lu tout de suite : son tour n'est peut-être pas encore venu.
    static Content readTemplate(sol::state& lua, const std::string& name);

private:
    static Content named(Content::Kind kind, const std::string& key, const std::string& file);
    void list();
    void listWritten();
    static void read(sol::state& lua, Content& content);
    static void readGuide(sol::state& lua, const sol::table& found, Content& content);

    using Written = std::vector<std::pair<std::string, std::filesystem::file_time_type>>;
    static Written written();

    std::vector<Content> mAll;
    Written mWritten;           // scènes de l'utilisateur, et leur date
    std::size_t mNext = 0;
    bool mRead = false;         // les dossiers ont été parcourus
};

} // namespace bbfx
