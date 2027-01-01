#include "Language.h"
#include "DebugLog.h"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <mutex>
#include <set>
#include <unordered_map>

namespace bbfx {

using json = nlohmann::json;

namespace {

/// Ce qui se remplit dans un texte : « %d », « %.2f », « %s », dans l'ordre. « %% » n'en est pas un.
std::string holes(std::string_view text) {
    std::string out;
    for (size_t i = 0; i + 1 < text.size(); ++i) {
        if (text[i] != '%') continue;
        if (text[i + 1] == '%') { ++i; continue; }
        size_t j = i + 1;
        while (j < text.size() && std::string_view("-+ #0123456789.*").find(text[j]) != std::string_view::npos) ++j;
        while (j < text.size() && std::string_view("hljztL").find(text[j]) != std::string_view::npos) out += text[j++];
        if (j < text.size() && std::string_view("diouxXeEfFgGaAcspn").find(text[j]) != std::string_view::npos) {
            const char kind = text[j];
            out += std::string_view("eEfFgG").find(kind) != std::string_view::npos ? 'f' : kind;
            out += ' ';
        }
        i = j;
    }
    out += std::string(std::count(text.begin(), text.end(), '{'), '{');
    return out;
}

std::string lower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

struct ViewHash {
    using is_transparent = void;
    size_t operator()(std::string_view v) const { return std::hash<std::string_view>{}(v); }
};
using Words = std::unordered_map<std::string, std::string, ViewHash, std::equal_to<>>;

json readFile(const std::filesystem::path& file) {
    std::ifstream in(file, std::ios::binary);
    if (!in) throw std::runtime_error("cannot read " + file.string());
    return json::parse(in);
}

/// Le fichier de BBFx pour la langue en cours, gardé lu : un plugin qui arrive ou repart ne le fait pas relire.
std::pair<std::filesystem::path, json> sBase;
const json& baseOf(const std::filesystem::path& file) {
    if (sBase.first != file) sBase = {file, readFile(file)};
    return sBase.second;
}

std::set<std::string> sSpeaking;        // plugins dont les textes sont dans la table

} // namespace

struct Language::Table {
    Words texts;
    Words keys;                      // touches du clavier : « Shift » se lit « Maj »
    bool zeroIsOne = false;          // « 0 nœud » : le français compte zéro au singulier
    mutable Words labels;            // « Enregistrer###Save », faits à la demande
    mutable std::mutex making;
    Words types, typeHelp;           // par sorte de nœud
    Words ports;                     // nom commun d'une entrée
    Words portNames, portHelps;      // « Type.entrée »
    Words choices, ownChoices;       // valeur, et « Type.valeur »
    Words parts;                     // parties d'un morceau
    Words words;                     // mots d'une recherche

    void read(const json& from, const std::string& where) {
        const auto copy = [](const json& j, const char* name, Words& into) {
            const auto found = j.find(name);
            if (found == j.end() || !found->is_object()) return;
            for (const auto& [key, value] : found->items())
                if (value.is_string() && !value.get_ref<const std::string&>().empty()) into.insert_or_assign(key, value.get<std::string>());
        };
        Words read;
        copy(from, "texts", read);
        for (auto& [english, text] : read) {
            // Un texte dont les emplacements diffèrent ferait lire n'importe quoi à ImGui : il reste en anglais.
            if (holes(english) != holes(text)) {
                std::cerr << "[Language] " << where << ": \"" << english << "\" is ignored, its % marks differ" << std::endl;
                continue;
            }
            texts.insert_or_assign(english, std::move(text));
        }
        copy(from, "keys", keys);
        copy(from, "names", ports);
        copy(from, "choices", choices);
        copy(from, "parts", parts);
        copy(from, "words", words);
        zeroIsOne = zeroIsOne || from.value("zeroIsOne", false);
        const auto nodes = from.find("nodes");
        if (nodes == from.end() || !nodes->is_object()) return;
        for (const auto& [type, node] : nodes->items()) {
            if (!node.is_object()) continue;
            if (const auto n = node.value("name", std::string()); !n.empty()) types.insert_or_assign(type, n);
            if (const auto h = node.value("help", std::string()); !h.empty()) typeHelp.insert_or_assign(type, h);
            Words own, help, chosen;
            copy(node, "names", own);
            copy(node, "helps", help);
            copy(node, "choices", chosen);
            for (auto& [value, name] : chosen) ownChoices.insert_or_assign(type + '.' + value, std::move(name));
            for (auto& [port, name] : own) portNames.insert_or_assign(type + '.' + port, std::move(name));
            for (auto& [port, text] : help) portHelps.insert_or_assign(type + '.' + port, std::move(text));
        }
    }
};

Language::Language() : mChoices{{"en", "English"}} {}
Language::~Language() = default;

Language& Language::instance() {
    static Language language;
    return language;
}

void Language::find(const std::filesystem::path& folder) {
    mFolder = folder;
    sBase = {};
    mEnglish.reset();
    mOthers.clear();
    mChoices = {{"en", "English"}};
    std::error_code ec;
    for (const auto& entry : std::filesystem::directory_iterator(folder, ec)) {
        if (entry.path().extension() != ".json") continue;
        try {
            const auto j = readFile(entry.path());
            const auto code = entry.path().stem().string();
            if (code == "en") {
                // L'anglais est dans le programme ; ce fichier n'apporte que l'aide des nœuds.
                mEnglish = std::make_unique<Table>();
                mEnglish->read(j, "en.json");
            } else mChoices.push_back({code, j.value("language", code)});
        } catch (const std::exception& e) {
            std::cerr << "[Language] " << entry.path().filename().string() << ": " << e.what() << std::endl;
        }
    }
    std::sort(mChoices.begin(), mChoices.end(), [](const Choice& a, const Choice& b) { return a.name < b.name; });
}

std::string Language::pick(const std::vector<std::string>& wanted) const {
    for (const auto& want : wanted) {
        const auto asked = lower(want);
        const auto main = asked.substr(0, asked.find_first_of("-_"));
        for (const auto* form : {&asked, &main})
            for (const auto& c : mChoices)
                if (lower(c.code) == *form) return c.code;
    }
    return "en";
}

const std::string& Language::code() const { return mCode; }

bool Language::use(const std::string& code) {
    const bool known = std::any_of(mChoices.begin(), mChoices.end(), [&](const Choice& c) { return c.code == code; });
    mCode = known ? code : "en";
    rebuild();
    return known && (mCode == "en" || mTable);
}

void Language::rebuild() {
    ++mVersion;
    mTable = nullptr;
    sSpeaking.clear();
    if (mCode == "en") return;
    auto table = std::make_unique<Table>();
    try {
        const auto file = mFolder / (mCode + ".json");
        table->read(baseOf(file), file.filename().string());
    } catch (const std::exception& e) {
        std::cerr << "[Language] " << mCode << ": " << e.what() << std::endl;
        mCode = "en";
        return;
    }
    // Les plugins complètent, sans remplacer un texte de BBFx.
    for (const auto& added : mAdded) {
        const auto file = added.folder / (mCode + ".json");
        std::error_code ec;
        if (!std::filesystem::exists(file, ec)) continue;
        sSpeaking.insert(added.owner);
        try {
            Table own;
            own.read(readFile(file), added.owner);
            // Un nœud de plugin s'appelle « auteur.plugin.Type » ; le fichier de langue peut n'écrire que « Type ».
            const auto prefix = added.owner.substr(added.owner.find(' ') + 1) + '.';
            for (auto* names : {&own.types, &own.typeHelp, &own.portNames, &own.portHelps, &own.ownChoices}) {
                const Words given = *names;
                for (const auto& [key, text] : given)
                    if (!key.starts_with(prefix)) names->try_emplace(prefix + key, text);
            }
            table->texts.merge(own.texts);
            table->types.merge(own.types);
            table->typeHelp.merge(own.typeHelp);
            table->ports.merge(own.ports);
            table->portNames.merge(own.portNames);
            table->portHelps.merge(own.portHelps);
            table->choices.merge(own.choices);
            table->ownChoices.merge(own.ownChoices);
        } catch (const std::exception& e) {
            std::cerr << "[Language] plugin " << added.owner << ": " << e.what() << std::endl;
        }
    }
    mTable = table.get();
    mTables.push_back(std::move(table));
}

void Language::add(const std::string& owner, const std::filesystem::path& folder) {
    std::error_code ec;
    if (!std::filesystem::is_directory(folder, ec)) return;
    remove(owner);
    mAdded.push_back({owner, folder});
    if (std::filesystem::exists(folder / (mCode + ".json"), ec)) rebuild();
}

void Language::remove(const std::string& owner) {
    std::erase_if(mAdded, [&](const Added& a) { return a.owner == owner; });
    if (sSpeaking.contains(owner)) rebuild();
}

const char* Language::text(std::string_view english) const {
    const char* own = known(english);
    if (!own && mTable && mWatching && !english.empty()) {
        std::lock_guard lock(mMissingLock);
        mMissing.emplace(english);
    }
    return own;
}

void Language::watchMissing(bool on) {
    std::lock_guard lock(mMissingLock);
    if (on) mMissing.clear();
    mWatching = on;
}

std::vector<std::string> Language::missing() const {
    std::lock_guard lock(mMissingLock);
    return {mMissing.begin(), mMissing.end()};
}

const char* Language::known(std::string_view english) const {
    if (!mTable) return nullptr;
    const auto found = mTable->texts.find(english);
    return found == mTable->texts.end() ? nullptr : found->second.c_str();
}

const char* Language::key(std::string_view english) const {
    if (!mTable) return nullptr;
    const auto found = mTable->keys.find(english);
    return found == mTable->keys.end() ? nullptr : found->second.c_str();
}

const char* Language::plural(long long n, const char* one, const char* many) const {
    return n == 1 || n == -1 || (n == 0 && mTable && mTable->zeroIsOne) ? one : many;
}

const char* Language::label(std::string_view english) const {
    if (!mTable) return nullptr;
    std::lock_guard lock(mTable->making);
    if (const auto known = mTable->labels.find(english); known != mTable->labels.end())
        return known->second.empty() ? nullptr : known->second.c_str();
    // « Add##node » : la partie lue est traduite, le libellé entier reste l'identité.
    const auto* read = text(english.substr(0, english.find("##")));
    const auto id = english.find("###");
    std::string made;
    if (read) made = read + ("###" + std::string(id == std::string_view::npos ? english : english.substr(id + 3)));
    const auto& kept = mTable->labels.emplace(std::string(english), std::move(made)).first->second;
    return kept.empty() ? nullptr : kept.c_str();
}

std::string Language::nodeName(const std::string& type) const {
    if (mTable)
        if (const auto found = mTable->types.find(type); found != mTable->types.end()) return found->second;
    return type;
}

std::string Language::portName(const std::string& type, const std::string& port) const {
    if (!mTable) return port;
    const auto named = [&](const std::string& name) -> const std::string* {
        if (const auto own = mTable->portNames.find(type + '.' + name); own != mTable->portNames.end()) return &own->second;
        const auto common = mTable->ports.find(name);
        return common == mTable->ports.end() ? nullptr : &common->second;
    };
    if (const auto* own = named(port)) return *own;
    // Une suite d'entrées se nomme comme la première : « ch12 » suit « ch1 », « Canal 1 ».
    const auto digits = port.find_last_not_of("0123456789") + 1;
    if (digits > 0 && digits < port.size())
        if (const auto* first = named(port.substr(0, digits) + '1'); first && first->ends_with(" 1")) return first->substr(0, first->size() - 1) + port.substr(digits);
    return port;
}

std::string Language::nodeHelp(const std::string& type, const std::string& english) const {
    if (mTable)
        if (const auto found = mTable->typeHelp.find(type); found != mTable->typeHelp.end()) return found->second;
    if (english.empty() && mEnglish)
        if (const auto found = mEnglish->typeHelp.find(type); found != mEnglish->typeHelp.end()) return found->second;
    return english;
}

std::string Language::portHelp(const std::string& type, const std::string& port, const std::string& english) const {
    if (mTable) {
        for (const auto& key : {type + '.' + port, "*." + port})
            if (const auto found = mTable->portHelps.find(key); found != mTable->portHelps.end()) return found->second;
        if (const auto* own = text(english)) return own;
    }
    return english;
}

std::string Language::portTip(const std::string& type, const std::string& port, const std::string& english) const {
    auto tip = portHelp(type, port, english);
    if (portName(type, port) != port) tip += (tip.empty() ? "" : "\n") + port;
    return tip;
}

std::string Language::nodeTip(const std::string& type) const {
    const auto help = nodeHelp(type, {});
    return nodeName(type) == type ? help : help.empty() ? type : help + "\n" + type;
}

std::string Language::nodeLabel(const std::string& type) const { return nodeName(type) + "###" + type; }

std::string Language::choiceName(const std::string& type, const std::string& value) const {
    if (!mTable) return value;
    if (const auto own = mTable->ownChoices.find(type + '.' + value); own != mTable->ownChoices.end()) return own->second;
    if (const auto common = mTable->choices.find(value); common != mTable->choices.end()) return common->second;
    return value;
}

std::string Language::knobName(const std::string& id, const std::string& label) const {
    if (mTable)
        if (const auto own = mTable->portNames.find("ControlsNode." + id); own != mTable->portNames.end()) return own->second;
    return tr(label);
}

namespace {
std::string startingWith(std::string word, int (*letter)(int)) {
    if (!word.empty()) word[0] = static_cast<char>(letter(static_cast<unsigned char>(word[0])));
    return word;
}
} // namespace

std::string Language::partName(const std::string& name) const {
    if (!mTable) return name;
    // Un numéro à la fin suit le nom : « Drop 2 ».
    const auto word = name.substr(0, name.find_last_not_of(" 0123456789") + 1);
    if (const auto found = mTable->parts.find(word); found != mTable->parts.end()) return found->second + name.substr(word.size());
    // « verse » suit « Verse », sans majuscule.
    const auto small = mTable->parts.find(startingWith(word, std::toupper));
    return small == mTable->parts.end() ? name : startingWith(small->second, std::tolower) + name.substr(word.size());
}

std::string Language::partCalled(const std::string& shown) const {
    if (!mTable) return shown;
    const auto word = shown.substr(0, shown.find_last_not_of(" 0123456789") + 1);
    for (const auto& [name, own] : mTable->parts) if (own == word) return name + shown.substr(word.size());
    for (const auto& [name, own] : mTable->parts) if (startingWith(own, std::tolower) == word) return startingWith(name, std::tolower) + shown.substr(word.size());
    return shown;
}

void Language::gather(const Table& table, std::string_view text, std::string& all) {
    if (const auto own = table.texts.find(text); own != table.texts.end()) all.append(own->second).push_back('\n');
    if (const auto type = table.types.find(text); type != table.types.end()) all.append(type->second).push_back('\n');
    // Mot par mot ; « LightNode » en compte deux.
    std::string word;
    const auto end = [&] {
        if (const auto known = table.words.find(word); known != table.words.end()) all.append(known->second).push_back('\n');
        word.clear();
    };
    for (const char c : text) {
        const auto letter = static_cast<unsigned char>(c);
        if (!std::isalnum(letter) || (std::isupper(letter) && !word.empty())) end();
        if (std::isalnum(letter)) word.push_back(static_cast<char>(std::tolower(letter)));
    }
    end();
}

std::string Language::searchable(std::initializer_list<std::string_view> texts) const {
    std::string all;
    for (const auto one : texts) {
        all.append(one).push_back('\n');
        if (mTable && !one.empty()) gather(*mTable, one, all);
    }
    return all;
}

const Language::Table& Language::other(const std::string& code) const {
    auto& table = mOthers[code];
    if (!table) {
        table = std::make_unique<Table>();
        try {
            table->read(readFile(mFolder / (code + ".json")), code);
        } catch (const std::exception& e) {
            std::cerr << "[Language] " << code << ": " << e.what() << std::endl;
        }
    }
    return *table;
}

std::string Language::searchableEverywhere(std::initializer_list<std::string_view> texts) const {
    auto all = searchable(texts);
    for (const auto& choice : mChoices)
        if (choice.code != "en" && choice.code != mCode)
            for (const auto one : texts)
                if (!one.empty()) gather(other(choice.code), one, all);
    return all;
}

std::vector<std::string> Language::englishTexts() const {
    std::set<std::string> all;
    for (const auto& choice : mChoices)
        if (choice.code != "en")
            for (const auto& [english, own] : other(choice.code).texts) all.insert(english);
    return {all.begin(), all.end()};
}

const char* tr(const char* english) {
    const auto* own = Language::instance().text(english);
    return own ? own : english;
}

std::string tr(const std::string& english) {
    const auto* own = Language::instance().text(english);
    return own ? std::string(own) : english;
}

const char* trLabel(const char* english) {
    const auto* own = Language::instance().label(english);
    return own ? own : english;
}

std::string trLabel(const std::string& english) {
    const auto* read = Language::instance().text(std::string_view(english).substr(0, english.find("##")));
    if (!read) return english;
    const auto id = english.find("###");
    return read + ("###" + (id == std::string::npos ? english : english.substr(id + 3)));
}

std::string trFilled(const char* english, std::format_args parts) {
    if (const auto* own = Language::instance().text(english))
        try {
            return std::vformat(own, parts);
        } catch (const std::format_error& e) {   // traduction fautive : l'anglais, plutôt que rien
            std::cerr << "[Language] \"" << own << "\": " << e.what() << std::endl;
        }
    return std::vformat(english, parts);
}

const char* trKeys(const char* keys) {
    // Une touche à la fois : « Ctrl+Shift+H » n'a pas à figurer entier dans le fichier de langue.
    static std::unordered_map<std::string, std::string> sMade;
    static unsigned sVersion = 0;
    static std::mutex sMaking;
    auto& language = Language::instance();
    if (language.code() == "en") return keys;
    std::lock_guard lock(sMaking);
    if (sVersion != language.version()) sVersion = language.version(), sMade.clear();
    if (const auto known = sMade.find(keys); known != sMade.end()) return known->second.c_str();
    // Un geste écrit en toutes lettres (« Right-click trig ») est un texte comme un autre.
    if (const char* whole = language.known(keys)) return sMade.emplace(keys, whole).first->second.c_str();
    std::string out, key;
    const auto flush = [&] {
        const auto* own = key.empty() ? nullptr : language.key(key);
        out += own ? std::string(own) : key;
        key.clear();
    };
    for (const char* c = keys; *c; ++c) {
        if (std::isalnum(static_cast<unsigned char>(*c))) key += *c;
        else flush(), out += *c;
    }
    flush();
    return sMade.emplace(keys, std::move(out)).first->second.c_str();
}

const char* trCount(long long n, const char* one, const char* many) {
    return tr(Language::instance().plural(n, one, many));
}

std::string trCounted(long long n, const char* one, const char* many) {
    std::string text = trCount(n, one, many);
    if (const auto hole = text.find("%d"); hole != std::string::npos) text.replace(hole, 2, std::to_string(n));
    return text;
}

} // namespace bbfx
