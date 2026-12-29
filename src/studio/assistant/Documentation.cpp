#include "Documentation.h"
#include "../../core/PlainText.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <stdexcept>

namespace bbfx::assistant {

namespace fs = std::filesystem;

namespace {

/// Mots d'un texte, sans accents ni majuscules, réduits à ce qui se cherche.
std::vector<std::string> wordsOf(const std::string& text) {
    static const std::set<std::string, std::less<>> kEmpty = {
        "le", "la", "les", "un", "une", "des", "de", "du", "et", "ou", "en", "au", "aux", "ce", "ces", "sur", "par", "pour", "dans", "avec", "est",
        "que", "qui", "se", "sa", "son", "ses", "ne", "pas", "plus", "comment", "quoi", "the", "of", "to", "in", "on", "and", "or", "is", "how", "do", "it", "for", "with"};
    std::vector<std::string> out;
    std::string word;
    const auto flush = [&] {
        // Le pluriel et le singulier se cherchent l'un pour l'autre.
        if (word.size() > 3 && (word.back() == 's' || word.back() == 'x')) word.pop_back();
        if (word.size() > 1 && !kEmpty.contains(word)) out.push_back(word);
        word.clear();
    };
    for (const char c : withoutAccents(text)) {
        if (std::isalnum(static_cast<unsigned char>(c))) word += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        else flush();
    }
    flush();
    return out;
}

/// Le texte sans ses marques d'image et de lien, qui ne servent qu'à la page affichée.
std::string plain(const std::string& line) {
    std::string out;
    for (std::size_t i = 0; i < line.size();) {
        const bool image = line.compare(i, 2, "![") == 0;
        if (image || line[i] == '[') {
            const auto close = line.find("](", i), end = close == std::string::npos ? close : line.find(')', close);
            if (end != std::string::npos && line.find('[', i + (image ? 2 : 1)) > close) {
                if (!image) out += line.substr(i + 1, close - i - 1);
                i = end + 1;
                continue;
            }
        }
        out += line[i++];
    }
    return out;
}

int headingLevel(const std::string& line) {
    const auto marks = line.find_first_not_of('#');
    return marks != std::string::npos && marks > 0 && marks < 7 && line[marks] == ' ' ? static_cast<int>(marks) : 0;
}

} // namespace

Documentation::Documentation(const fs::path& folder) {
    std::error_code ec;
    std::vector<fs::path> files;
    for (fs::recursive_directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec)) {
        const auto name = it->path().filename().string();
        if (it->is_directory() && (name == "site" || name == "outils" || name == "images" || name == "donnees")) it.disable_recursion_pending();
        else if (it->path().extension() == ".md" && name.front() != '_') files.push_back(it->path());
    }
    std::sort(files.begin(), files.end());
    for (const auto& file : files) {
        Page page;
        page.name = file.lexically_relative(folder).replace_extension().generic_string();
        std::ifstream in(file, std::ios::binary);
        bool code = false;
        for (std::string line; std::getline(in, line);) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.rfind("```", 0) == 0) code = !code;
            const int level = code ? 0 : headingLevel(line);
            if (level > 0) {
                page.sections.push_back({plain(line.substr(static_cast<std::size_t>(level) + 1)), {}, level});
                if (page.title.empty()) page.title = page.sections.back().title;
            } else {
                if (page.sections.empty()) page.sections.push_back({page.name, {}, 1});
                page.sections.back().text += (code ? line : plain(line)) + '\n';
            }
        }
        if (!page.sections.empty()) mPages.push_back(std::move(page));
    }
}

std::vector<Documentation::Hit> Documentation::find(const std::string& text, std::size_t most, std::size_t* count) const {
    const auto asked = wordsOf(text);
    struct Read { const Page* page; const Section* section; std::map<std::string, int> body; std::vector<std::string> heading; };
    std::vector<Read> all;
    std::map<std::string, int> seen;
    for (const auto& page : mPages)
        for (const auto& section : page.sections) {
            Read one{&page, &section, {}, wordsOf(page.title + ' ' + section.title)};
            for (const auto& word : wordsOf(section.text)) ++one.body[word];
            for (const auto& word : asked) {
                const auto same = [&](const std::string& other) { return other.rfind(word, 0) == 0; };
                const auto near = one.body.lower_bound(word);
                if (std::any_of(one.heading.begin(), one.heading.end(), same) || (near != one.body.end() && same(near->first))) ++seen[word];
            }
            all.push_back(std::move(one));
        }
    std::vector<Hit> found;
    for (const auto& one : all) {
        double score = 0.0;
        int known = 0;
        for (const auto& word : asked) {
            if (!seen[word]) continue;
            const double rare = std::log(1.0 + static_cast<double>(all.size()) / seen[word]);
            int times = 0;
            for (auto it = one.body.lower_bound(word); it != one.body.end() && it->first.rfind(word, 0) == 0; ++it) times += it->first == word ? it->second * 2 : it->second;
            const bool titled = std::any_of(one.heading.begin(), one.heading.end(), [&](const std::string& other) { return other.rfind(word, 0) == 0; });
            if (times || titled) ++known;
            score += rare * (std::log(1.0 + times) + (titled ? 3.0 : 0.0));
        }
        // Un passage qui a tous les mots passe devant celui qui répète le même.
        if (known) found.push_back({one.page, one.section, score * known / static_cast<double>(asked.size()), {}});
    }
    if (count) *count = found.size();
    std::stable_sort(found.begin(), found.end(), [](const Hit& a, const Hit& b) { return a.score > b.score; });
    if (found.size() > most) found.resize(most);
    for (auto& hit : found) {
        // L'extrait commence à la première ligne qui a l'un des mots.
        const auto& body = hit.section->text;
        int lines = 0;
        for (std::size_t begin = 0; begin < body.size() && lines < 3;) {
            const auto end = std::min(body.find('\n', begin), body.size());
            const auto line = body.substr(begin, end - begin);
            begin = end + 1;
            if (line.empty()) continue;
            const auto has = wordsOf(line);
            const bool good = std::any_of(has.begin(), has.end(), [&](const std::string& word) {
                return std::any_of(asked.begin(), asked.end(), [&](const std::string& other) { return word.rfind(other, 0) == 0; });
            });
            if (!good && hit.extract.empty()) continue;
            hit.extract += "  " + beginningOf(line, 240) + '\n';
            ++lines;
        }
    }
    return found;
}

std::string Documentation::search(const std::string& text) const {
    if (wordsOf(text).empty()) return "Give words to look for. doc_read \"index\" lists the pages.";
    std::size_t all = 0;
    const auto found = find(text, 8, &all);
    if (found.empty()) return "Nothing about \"" + text + "\". The documentation is written in French: try French words, or doc_read \"index\".";
    std::string out = std::to_string(all) + " passages, the best first (the documentation is in French):\n";
    for (const auto& hit : found) out += "\npage \"" + hit.page->name + "\", section \"" + hit.section->title + "\"\n" + hit.extract;
    return out;
}

std::string Documentation::links(const std::string& text) const {
    std::string out;
    for (const auto& hit : find(text, 20)) {
        const bool whole = hit.section->title == hit.page->title;
        out += "### [" + (whole ? hit.page->title : hit.page->title + " : " + hit.section->title) + "](" + hit.page->name + (whole ? "" : "#" + hit.section->title) + ")\n\n";
        for (std::size_t begin = 0; begin < hit.extract.size();) {
            const auto end = std::min(hit.extract.find('\n', begin), hit.extract.size());
            auto line = hit.extract.substr(begin, end - begin);
            begin = end + 1;
            if (const auto first = line.find_first_not_of(' '); first != std::string::npos && line[first] != '|' && line.compare(first, 3, "```")) out += line.substr(first) + "\n\n";
        }
    }
    return out;
}

std::string Documentation::read(const std::string& asked, const std::string& section) const {
    std::string name = asked;
    if (const auto anchor = name.find('#'); anchor != std::string::npos) name.resize(anchor);
    if (name.ends_with(".md")) name.resize(name.size() - 3);
    if (name == "index" || name.empty()) {
        std::string out = "Pages of the documentation, in French:\n";
        for (const auto& page : mPages) out += page.name + " — " + page.title + '\n';
        return out;
    }
    const auto page = std::find_if(mPages.begin(), mPages.end(), [&](const Page& one) { return one.name == name; });
    if (page == mPages.end()) {
        std::string close;
        for (const auto& one : mPages)
            if (one.name.ends_with('/' + name) || withoutAccents(one.title) == withoutAccents(asked)) close += "\n" + one.name;
        throw std::invalid_argument("No page is called \"" + asked + "\"." + (close.empty() ? " doc_read \"index\" lists the pages." : " Did you mean:" + close));
    }
    std::string out;
    int inside = 0;
    for (const auto& one : page->sections) {
        // Une partie se lit avec ses sous-parties.
        if (!section.empty()) {
            if (inside && one.level <= inside) inside = 0;
            if (!inside && withoutAccents(one.title) == withoutAccents(section)) inside = one.level;
            if (!inside) continue;
        }
        out += std::string(static_cast<std::size_t>(one.level), '#') + ' ' + one.title + '\n' + one.text + '\n';
    }
    if (!out.empty()) return out;
    std::string names;
    for (const auto& one : page->sections) names += "\n" + one.title;
    throw std::invalid_argument("The page \"" + page->name + "\" has no section \"" + section + "\". Its sections:" + names);
}

} // namespace bbfx::assistant
