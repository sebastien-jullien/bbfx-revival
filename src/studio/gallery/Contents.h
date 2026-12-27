#pragma once

#include <sol/sol.hpp>

#include <string>
#include <vector>

namespace bbfx {

/// Un contenu livré, tel que la galerie le présente. Tout vient de son script.
struct Content {
    enum class Kind { Show, Scene, Effect, Example };
    /// Une chose à essayer dans ce show, et les nœuds qu'elle montre.
    struct Try { std::string text; std::vector<std::string> nodes; };
    /// Un groupe de nœuds titré et commenté.
    struct Group { std::string title, comment; std::vector<std::string> nodes; };

    Kind kind = Kind::Show;
    std::string key;            ///< nom du script, sans extension : `ignition`
    std::string file;           ///< chemin du script
    std::string title, about;
    std::string family;         ///< famille d'un effet
    std::string facts;          ///< « 128 BPM · 2:00 »
    bool live = false;          ///< un show sans partition : il attend quelqu'un aux commandes
    std::vector<Group> groups;
    std::vector<Try> tries;
    std::string error;          ///< pourquoi son script ne se lit pas
};

/// Les contenus livrés, lus un à un pour ne jamais retarder une image.
class Contents {
public:
    /// Lit encore un script ; faux quand tout est lu.
    bool readNext(sol::state& lua);
    bool isRead() const { return mRead && mNext == mAll.size(); }
    /// Ceux qui sont déjà lus, dans l'ordre d'affichage.
    std::vector<const Content*> of(Content::Kind kind) const;
    const Content* find(Content::Kind kind, const std::string& key) const;

private:
    void list();
    static void read(sol::state& lua, Content& content);

    std::vector<Content> mAll;
    std::size_t mNext = 0;
    bool mRead = false;         // les dossiers ont été parcourus
};

} // namespace bbfx
