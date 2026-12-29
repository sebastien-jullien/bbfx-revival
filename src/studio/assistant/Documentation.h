#pragma once

#include <filesystem>
#include <string>
#include <vector>

/// La documentation de BBFx, cherchée et lue par l'assistant. Le pont s'en sert seul, même BBFx fermé.
namespace bbfx::assistant {

class Documentation {
public:
    /// `folder` : le dossier `docs/documentation`, celui des sources ou celui livré avec le programme.
    explicit Documentation(const std::filesystem::path& folder);

    struct Section { std::string title, text; int level = 1; };
    struct Page { std::string name, title; std::vector<Section> sections; };
    const std::vector<Page>& pages() const { return mPages; }
    bool empty() const { return mPages.empty(); }

    /// Les passages qui parlent de ces mots, les meilleurs d'abord.
    std::string search(const std::string& words) const;
    /// Les mêmes en Markdown, pour les lire à l'écran : chaque titre est un lien « page#partie ». Vide si rien n'est trouvé.
    std::string links(const std::string& words) const;
    /// Une page, ou une de ses parties. Lève une exception si elle n'existe pas, avec les noms proches.
    std::string read(const std::string& page, const std::string& section = {}) const;

private:
    struct Hit { const Page* page; const Section* section; double score; std::string extract; };
    std::vector<Hit> find(const std::string& words, std::size_t most, std::size_t* all = nullptr) const;
    std::vector<Page> mPages;
};

} // namespace bbfx::assistant
