#pragma once

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace bbfx::assistant { class Documentation; }

namespace bbfx {

/// La documentation dans le Studio, lue sur le disque : elle s'ouvre sans Internet.
class DocumentationPanel {
public:
    /// Le dossier des pages : celui du dépôt s'il est là, sinon celui installé avec le programme.
    static std::filesystem::path folder();

    /// Donne de quoi chercher ; appelé la première fois qu'on en a besoin.
    std::function<const assistant::Documentation&()> library;

    /// Ouvre une page (« guide/midi »), et la fait défiler jusqu'à cette partie. Faux si elle n'existe pas.
    bool show(const std::string& page, const std::string& section = {});
    void render(bool* open);
    const std::string& getPage() const { return mPage; }

private:
    bool read(const std::string& page, const std::string& section);
    void follow(const std::string& link);

    struct Part { std::string title, text; };
    std::string mPage, mWanted;             // partie à montrer, une fois dessinée
    std::vector<Part> mParts;
    std::vector<std::string> mBefore;       // pages déjà lues, pour revenir
    char mSearch[128] = {};
    std::string mSearched, mFound;
    bool mTop = false;
};

} // namespace bbfx
