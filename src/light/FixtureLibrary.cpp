#include "FixtureLibrary.h"

#include "ZipBox.h"
#include "../core/AnyCaseFolder.h"
#include "../core/FolderOrder.h"
#include "../core/Language.h"
#include "../core/PlainText.h"
#include "../core/Preload.h"
#include "../core/UserPaths.h"

#include <OgreResourceGroupManager.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>

namespace fs = std::filesystem;

namespace bbfx::light {

namespace {

constexpr const char* kCatalogue = "catalogue.zip";
constexpr std::int64_t kLargestPart = 64LL << 20;

fs::path shippedFolder() {
    if (const auto source = UserPaths::sourceDir(); !source.empty())
        if (std::error_code ec; fs::is_directory(source / "resources" / "fixtures", ec)) return source / "resources" / "fixtures";
    return UserPaths::programDir() / "resources" / "fixtures";
}

std::string textOf(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    if (!in) throw std::runtime_error(tr("The file cannot be opened."));
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}

/// Sans majuscules ni accents, un espace entre les mots.
std::string plain(const std::string& text) {
    auto out = withoutAccents(text);
    for (char& c : out) c = std::isalnum(static_cast<unsigned char>(c)) ? static_cast<char>(std::tolower(static_cast<unsigned char>(c))) : ' ';
    return out;
}
std::vector<std::string> splitWords(const std::string& text) {
    std::istringstream split(plain(text));
    std::vector<std::string> words;
    for (std::string word; split >> word;) words.push_back(std::move(word));
    return words;
}
/// Une marque sans ce que chacun ajoute ou non à son nom : « Robe Lighting s.r.o. » et « Robe » sont la même.
std::string makerKey(const std::string& maker) {
    static const std::set<std::string> extra = {"professional", "lighting", "light", "dj", "spa", "srl", "sro", "gmbh", "ag", "inc", "ltd", "llc", "co", "corp", "company", "group", "international", "bv", "aps"};
    static const std::map<std::string, std::string> known = {{"adj", "american"}, {"germanlightproducts", "glp"}, {"glpgermanlightproducts", "glp"}};
    auto words = splitWords(maker);
    while (words.size() > 1 && (words.back().size() == 1 || extra.contains(words.back()))) words.pop_back();
    std::string out;
    for (const auto& word : words) out += word;
    for (const std::string end : {"professional", "lighting"}) if (out.size() > end.size() + 2 && out.ends_with(end)) out.resize(out.size() - end.size());
    const auto other = known.find(out);
    return other == known.end() ? out : other->second;
}
/// Un modèle sans ponctuation, sans sa marque devant. « PAR+ » n'est pas « PAR ».
std::string modelKey(const std::string& model, const std::string& maker) {
    std::string out;
    for (const char c : withoutAccents(model)) if (std::isalnum(static_cast<unsigned char>(c)) || c == '+') out += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    for (const auto& [from, to] : {std::pair{std::string("mk2"), "mkii"}, {std::string("mk3"), "mkiii"}}) if (const auto at = out.find(from); at != std::string::npos) out.replace(at, from.size(), to);
    if (!maker.empty() && out.size() > maker.size() + 2 && out.starts_with(maker)) out.erase(0, maker.size());
    return out;
}
/// Windows garde ces noms pour lui : un fichier ainsi nommé part vers le port série.
bool isReserved(const std::string& part) {
    static const std::set<std::string> names = {"aux", "con", "nul", "prn"};
    const auto name = part.substr(0, part.find('.'));
    return names.contains(name) || (name.size() == 4 && (name.starts_with("com") || name.starts_with("lpt")) && name[3] >= '0' && name[3] <= '9');
}
std::string wordsOf(const FixtureLibrary::Entry& e) { return " " + plain(e.maker) + " " + plain(e.model) + " " + plain(e.kind) + " " + plain(e.id); }

/// Les fiches d'un dossier : « modèle.json » et « marque/modèle.json ».
std::vector<std::pair<std::string, fs::path>> filesOf(const fs::path& folder) {
    std::vector<std::pair<std::string, fs::path>> files;
    const auto add = [&](const std::string& maker, const fs::directory_entry& entry) {
        std::error_code ec;
        const auto ending = entry.path().extension();
        if (!entry.is_regular_file(ec) || (ending != ".json" && ending != ".JSON" && ending != ".Json")) return;
        const auto id = maker + entry.path().stem().string();
        if (ending == ".json" && FixtureLibrary::isId(id)) files.emplace_back(id, entry.path());
        else std::cerr << "[fixtures] " << entry.path().string() << ": not listed, its folder and its name must be lowercase letters, digits, dots and dashes, ending in .json" << std::endl;
    };
    for (const auto& entry : entriesOf(folder)) {
        std::error_code ec;
        if (!entry.is_directory(ec)) { add("", entry); continue; }
        for (const auto& inside : entriesOf(entry.path())) add(entry.path().filename().string() + "/", inside);
    }
    return files;
}

} // namespace

FixtureLibrary& FixtureLibrary::instance() { static FixtureLibrary one; return one; }
FixtureLibrary::FixtureLibrary() = default;
FixtureLibrary::~FixtureLibrary() = default;

bool FixtureLibrary::isId(const std::string& id) {
    if (id.empty() || id.size() > 160 || std::count(id.begin(), id.end(), '/') > 1) return false;
    bool start = true;                                  // au début d'une partie du nom
    for (const char c : id) {
        const bool letter = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
        if (!letter && (start || (c != '-' && c != '_' && c != '.' && c != '/'))) return false;
        start = c == '/';
    }
    const auto slash = id.find('/');
    return !start && id.back() != '.' && id.find("./") == std::string::npos && !isReserved(id.substr(0, slash)) && (slash == std::string::npos || !isReserved(id.substr(slash + 1)));
}

std::string FixtureLibrary::idOf(const std::string& maker, const std::string& model) {
    const auto part = [](const std::string& text, const char* otherwise) {
        std::string out;
        for (const char c : plain(text)) {
            if (c != ' ') out += c;
            else if (!out.empty() && out.back() != '-') out += '-';
        }
        if (out.size() > 70) out.resize(70);
        while (!out.empty() && out.back() == '-') out.pop_back();
        if (isReserved(out)) out += "-fixture";
        return out.empty() ? std::string(otherwise) : out;
    };
    return part(maker, "unknown") + "/" + part(model, "fixture");
}

fs::path FixtureLibrary::ownFolder() { return UserPaths::documentsDir("fixtures"); }

// ── La liste ──────────────────────────────────────────────────────────────

FixtureLibrary::Listed FixtureLibrary::readList(fs::path shipped, fs::path own) {
    Listed listed;
    std::set<std::string> known;
    const auto addFolder = [&](const fs::path& folder, bool isOwn) {
        for (const auto& [id, file] : filesOf(folder)) {
            if (known.contains(id)) continue;
            try {
                const auto profile = profileFromJson(textOf(file));
                listed.entries.push_back({id, profile.maker, profile.model, profile.kind, isOwn});
                known.insert(id);
            } catch (const std::exception& e) {
                std::cerr << "[fixtures] " << file.string() << ": " << e.what() << std::endl;
            }
        }
    };
    addFolder(own, true);
    addFolder(shipped, false);
    const auto house = known;
    if (std::error_code ec; fs::exists(shipped / kCatalogue, ec)) {
        try {
            const ZipBox box(shipped / kCatalogue);
            const auto* index = box.find("index.json");
            if (!index) throw std::runtime_error("no index");
            const auto read = nlohmann::json::parse(box.read(*index, kLargestPart));
            for (const auto& one : read.at("fixtures")) {
                Entry entry{one.at(0), one.at(1), one.at(2), one.at(3), false};
                if (known.insert(entry.id).second) listed.entries.push_back(std::move(entry));
            }
        } catch (const std::exception& e) {
            std::cerr << "[fixtures] " << kCatalogue << ": " << e.what() << std::endl;
        }
    }
    struct Rank { bool shop; std::string maker, model; std::size_t at; };
    std::vector<Rank> order;
    order.reserve(listed.entries.size());
    for (std::size_t i = 0; i < listed.entries.size(); ++i) {
        const auto& e = listed.entries[i];
        order.push_back({!(house.contains(e.id) && !e.own), plain(e.maker), plain(e.model), i});     // la maison d'abord
    }
    std::sort(order.begin(), order.end(), [](const Rank& a, const Rank& b) { return std::tie(a.shop, a.maker, a.model, a.at) < std::tie(b.shop, b.maker, b.model, b.at); });
    std::vector<Entry> sorted;
    sorted.reserve(order.size());
    for (const auto& r : order) sorted.push_back(std::move(listed.entries[r.at]));
    listed.entries = std::move(sorted);
    for (const auto& e : listed.entries) {
        listed.words.push_back(wordsOf(e));
        const auto maker = makerKey(e.maker);
        listed.keys.emplace_back(maker, modelKey(e.model, maker));
    }
    return listed;
}

void FixtureLibrary::begin() {
    if (mListed || mComing.valid()) return;
    if (Preload::instance().isAtOnce()) { take(readList(shippedFolder(), ownFolder())); return; }
    mComing = std::async(std::launch::async, &FixtureLibrary::readList, shippedFolder(), ownFolder());
}
void FixtureLibrary::take(Listed listed) {
    mEntries = std::move(listed.entries);
    mWords = std::move(listed.words);
    mKeys = std::move(listed.keys);
    mListed = true;
}
bool FixtureLibrary::isReady() {
    begin();
    if (mComing.valid() && mComing.wait_for(std::chrono::seconds(0)) == std::future_status::ready) take(mComing.get());
    return mListed;
}
void FixtureLibrary::wait() {
    begin();
    if (mComing.valid()) take(mComing.get());
}
const std::vector<FixtureLibrary::Entry>& FixtureLibrary::entries() { isReady(); return mEntries; }

std::vector<FixtureLibrary::Entry> FixtureLibrary::search(const std::string& words) {
    if (!isReady()) return {};
    const auto wanted = splitWords(words);
    if (wanted.empty()) return mEntries;
    // D'abord celle dont on tape le nom même, puis celles dont un mot commence par ce qu'on tape, puis celles qui le contiennent.
    std::vector<std::pair<int, std::size_t>> found;
    for (std::size_t i = 0; i < mWords.size(); ++i) {
        int inside = 0;
        for (const auto& word : wanted) {
            const auto at = mWords[i].find(word);
            if (at == std::string::npos) { inside = -1; break; }
            if (mWords[i].find(" " + word) == std::string::npos) ++inside;
        }
        if (inside >= 0) found.emplace_back(inside == 0 && splitWords(mEntries[i].model) == wanted ? -1 : inside, i);
    }
    std::stable_sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    std::vector<Entry> out;
    out.reserve(found.size());
    for (const auto& one : found) out.push_back(mEntries[one.second]);
    return out;
}

// ── Une fiche ─────────────────────────────────────────────────────────────

FixtureLibrary::Got FixtureLibrary::read(const std::string& id) {
    if (!isId(id)) return {nullptr, trWith("There is no fixture named {}.", id)};
    static const fs::path own = ownFolder(), shipped = shippedFolder();                     // demander un dossier le crée : une fois suffit
    std::string fault;
    const auto from = [&](const std::string& text) {
        auto profile = std::make_shared<FixtureProfile>(profileFromJson(text));
        profile->id = id;
        takeBody(*profile);
        return profile;
    };
    // Une fiche illisible laisse la place à la suivante du même nom, comme dans la liste.
    for (const auto& folder : {own, shipped}) {
        const auto file = folder / (id + ".json");
        if (std::error_code ec; !fs::is_regular_file(file, ec)) continue;
        try {
            return {from(textOf(file)), {}};
        } catch (const std::exception& e) {
            if (fault.empty()) fault = e.what();
        }
    }
    try {
        std::string text;
        {
            const auto catalogue = shipped / kCatalogue;
            if (std::error_code ec; !mCatalogue && fs::exists(catalogue, ec)) mCatalogue = std::make_unique<ZipBox>(catalogue);
            // Une ligne par appareil, un fichier par marque.
            const auto name = id.substr(0, id.find('/')) + ".jsonl";
            const auto* part = mCatalogue ? mCatalogue->find(name) : nullptr;
            if (part) {
                if (mPartName != name) { mPart = mCatalogue->read(*part, kLargestPart); mPartName = name; }
                const std::string_view lines = mPart;
                const auto start = "{\"id\":\"" + id + "\"";
                auto at = lines.starts_with(start) ? 0 : lines.find("\n" + start);
                if (at != std::string::npos) {
                    if (at) ++at;
                    text = lines.substr(at, lines.find('\n', at) - at);
                }
            }
        }
        if (!text.empty()) return {from(text), {}};
    } catch (const std::exception& e) {
        if (fault.empty()) fault = e.what();
    }
    return {nullptr, fault.empty() ? trWith("There is no fixture named {}.", id) : trWith("The fixture {} cannot be read: {}", id, fault)};
}

std::shared_ptr<const FixtureProfile> FixtureLibrary::get(const std::string& id, std::string* error) {
    if (const auto kept = mKept.find(id); kept != mKept.end()) return kept->second;
    auto found = mRead.find(id);
    if (found == mRead.end()) found = mRead.emplace(id, read(id)).first;
    if (error && !found->second.profile) *error = found->second.error;
    return found->second.profile;
}

/// Une fiche du catalogue nomme une fiche de la maison : elle en prend le corps, à sa propre taille.
void FixtureLibrary::takeBody(FixtureProfile& profile) {
    const auto like = profile.body.like;
    if (!like.starts_with("bbfx/") || profile.id.starts_with("bbfx/")) return;              // jamais de fiche en fiche
    if (const auto& own = profile.body.head.empty() ? profile.body.base : profile.body.head; !own.empty()) {
        openPieces(false);
        if (Ogre::ResourceGroupManager::getSingleton().resourceExists(Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME, own)) return;
    }
    const auto house = get(like);
    if (!house || !house->body.like.empty()) return;
    const auto longest = [](const Ogre::Vector3& size) { return std::max({size.x, size.y, size.z}); };
    profile.body = house->body;
    profile.body.like = like;
    profile.body.scale = house->body.scale * std::clamp(longest(profile.size) / longest(house->size), 0.3f, 3.0f);
}

void FixtureLibrary::keep(const FixtureProfile& profile) {
    if (!isId(profile.id)) return;
    auto kept = std::make_shared<FixtureProfile>(profile);
    takeBody(*kept);
    mKept[profile.id] = std::move(kept);
    ++mVersion;
}
void FixtureLibrary::forgetKept() {
    if (mKept.empty()) return;
    mKept.clear();
    ++mVersion;
}
void FixtureLibrary::refresh() {
    if (mComing.valid()) mComing.wait();
    mComing = {};
    mRead.clear();
    mCatalogue.reset();
    mPart.clear();
    mPartName.clear();
    mListed = false;
    ++mVersion;
    begin();
}

// ── Importer ──────────────────────────────────────────────────────────────

fs::path FixtureLibrary::piecesFolder() { return UserPaths::documentsDir("fixtures") / "bodies"; }

void FixtureLibrary::openPieces(bool again) {
    std::error_code ec;
    const auto folder = piecesFolder();
    if ((mPiecesOpen && !again) || !fs::is_directory(folder, ec)) return;
    auto& groups = Ogre::ResourceGroupManager::getSingleton();
    const auto& group = Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME;
    // OGRE relève un dossier quand on le lui donne : un fichier ajouté ensuite n'y est pas vu.
    if (mPiecesOpen) groups.removeResourceLocation(folder.string(), group);
    groups.addResourceLocation(folder.string(), kResourceFolder, group);
    mPiecesOpen = true;
}

std::string FixtureLibrary::nameFor(const FixtureProfile& profile, std::map<std::string, std::string>* given) {
    // Le corps ne compte pas : la même fiche se lit avec ou sans ses modèles 3D.
    const auto content = [](FixtureProfile one) {
        one.id.clear();
        one.body = {};
        return profileToJson(one);
    };
    const auto wanted = content(profile);
    const auto id = isId(profile.id) ? profile.id : idOf(profile.maker, profile.model);
    for (int i = 1; i < 1000; ++i) {
        const auto name = i == 1 ? id : id + "-" + std::to_string(i);
        if (given) if (const auto other = given->find(name); other != given->end()) {       // une autre fiche du même fichier
            if (other->second == wanted) return name;
            continue;
        }
        std::error_code ec;
        const auto known = read(name).profile;
        const bool isFree = !known && !fs::exists(ownFolder() / (name + ".json"), ec);      // jamais par-dessus un fichier illisible
        if (!isFree && (!known || content(*known) != wanted)) continue;
        if (given) given->emplace(name, wanted);
        return name;
    }
    throw std::runtime_error(tr("Too many fixtures have this name."));
}

/// Une fiche nommée par un MVR sans y être (« Marque@Modèle@révision.gdtf ») : la même dans la bibliothèque, ou rien. Une
/// voisine n'a pas les mêmes canaux.
std::string FixtureLibrary::knownAs(const std::string& spec) {
    std::vector<std::string> parts;
    std::istringstream split(spec);
    for (std::string part; std::getline(split, part, '@');) parts.push_back(part);
    if (parts.empty()) return {};
    if (auto& last = parts.back(); last.size() > 5 && last.ends_with(".gdtf")) last.resize(last.size() - 5);
    wait();
    const auto maker = parts.size() > 1 ? makerKey(parts[0]) : std::string();
    const auto model = modelKey(parts.size() > 1 ? parts[1] : parts[0], maker);
    if (model.empty()) return {};
    // Sans marque, le modèle seul doit n'en désigner qu'une.
    std::size_t found = mKeys.size();
    for (std::size_t i = 0; i < mKeys.size(); ++i) {
        const auto& [its, name] = mKeys[i];
        if (!maker.empty() ? its != maker || name != model : name != model && its + name != model) continue;
        if (found == mKeys.size()) found = i;
        else if (its != mKeys[found].first) return {};
    }
    return found == mKeys.size() ? std::string() : mEntries[found].id;
}

void FixtureLibrary::name(Arrived& arrived) {
    std::map<std::string, std::string> given;
    for (auto& profile : arrived.profiles) profile.id = nameFor(profile, &given);
    namePlaced(arrived);
}

void FixtureLibrary::namePlaced(Arrived& arrived) {
    std::map<std::string, std::string> answers;
    std::vector<std::string> unknown;
    for (auto& one : arrived.placed) {
        if (one.profile.empty()) continue;
        auto [known, isNew] = answers.try_emplace(one.profile);
        if (isNew) {
            const auto& asked = known->first;
            const bool isRank = asked.front() == '#' && asked.size() > 1 && asked.size() < 7 && asked.find_first_not_of("0123456789", 1) == std::string::npos;
            const auto rank = isRank ? static_cast<std::size_t>(std::stoi(asked.substr(1))) : arrived.profiles.size();
            known->second = rank < arrived.profiles.size() ? arrived.profiles[rank].id : knownAs(asked);
            if (known->second.empty()) {
                auto name = asked.ends_with(".gdtf") ? asked.substr(0, asked.size() - 5) : asked;
                std::replace(name.begin(), name.end(), '@', ' ');
                unknown.push_back(std::move(name));
            }
        }
        one.profile = known->second;
    }
    if (unknown.empty()) return;
    std::string list;
    for (std::size_t i = 0; i < unknown.size() && i < 8; ++i) list += (i ? ", " : "") + unknown[i];
    if (unknown.size() > 8) list += "...";
    arrived.notes.push_back(trWith("The library has no lamp named {}. Import its file, or choose another model.", list));
}

/// Ce qui est arrivé, rangé morceau par morceau : une fiche ou un modèle 3D à la fois, pour ne pas arrêter l'image.
struct FixtureLibrary::Adding {
    Arrived arrived;
    Imported done;
    std::map<std::string, std::string> given;                                               // noms donnés dans ce fichier
    std::set<std::string> written;
    std::size_t piece = 0, profile = 0;
    int faults = 0;
    bool changed = false;

    Adding(const std::string& path, Arrived all) : arrived(std::move(all)) { done.path = path; }
    void fault(const std::string& text) {
        std::cerr << "[fixtures] " << done.path << ": " << text << std::endl;
        if (++faults <= 4) done.error += (done.error.empty() ? "" : "\n") + text;
    }
};

bool FixtureLibrary::addNext(Adding& now) {
    auto& pieces = now.arrived.pieces;
    auto& profiles = now.arrived.profiles;
    if (now.piece < pieces.size()) {
        const auto& [name, piece] = pieces[now.piece++];
        std::error_code ec;
        const auto file = piecesFolder() / name;
        fs::create_directories(piecesFolder(), ec);
        if (!fs::exists(file, ec)) try {                                                    // son nom tient au contenu
            auto draft = file;
            draft += ".new";
            piece.save(draft, name);
            UserPaths::putInPlace(draft, file);
            now.changed = true;
        } catch (const std::exception& e) {
            now.fault(trWith("{}: {}", name, e.what()));
        }
        if (now.piece == pieces.size() && now.changed) openPieces(true);
        return false;
    }
    if (now.profile < profiles.size()) {
        auto& profile = profiles[now.profile++];
        try {
            profile.id = nameFor(profile, &now.given);
            if (!now.written.insert(profile.id).second) return false;
            if (!read(profile.id).profile) {
                const auto file = ownFolder() / (profile.id + ".json");
                fs::create_directories(file.parent_path());
                auto draft = file;
                draft += ".new";
                {
                    std::ofstream out(draft, std::ios::binary);
                    out << profileToJson(profile);
                    if (!out.flush()) throw std::runtime_error(tr("The file cannot be written."));
                }
                UserPaths::putInPlace(draft, file);
                now.changed = true;
            }
            now.done.ids.push_back(profile.id);
        } catch (const std::exception& e) {
            now.fault(trWith("{}: {}", profile.id.empty() ? profile.model : profile.id, e.what()));
        }
        return false;
    }
    namePlaced(now.arrived);
    for (const auto& note : now.arrived.notes) now.fault(note);
    now.done.placed = std::move(now.arrived.placed);
    if (now.changed) refresh();
    return true;
}

std::vector<std::string> FixtureLibrary::import(const std::string& path, std::string* error) {
    Imported done;
    try {
        Adding adding(path, readFixtures(path));
        while (!addNext(adding)) {}
        done = std::move(adding.done);
    } catch (const std::exception& e) {
        done.error = e.what();
    }
    if (error) *error = done.error;
    return done.ids;
}

void FixtureLibrary::importSoon(const std::string& path) {
    mWaiting.push_back(path);
    if (!mArriving.valid() && !mAdding) readNext();
}
void FixtureLibrary::readNext() {
    if (mWaiting.empty()) return;
    mArrivingPath = std::move(mWaiting.front());
    mWaiting.pop_front();
    mArriving = std::async(std::launch::async, readFixtures, mArrivingPath);
}

std::optional<FixtureLibrary::Imported> FixtureLibrary::imported() {
    std::optional<Imported> done;
    try {
        if (!mAdding) {
            if (!mArriving.valid() || mArriving.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return std::nullopt;
            mAdding = std::make_unique<Adding>(mArrivingPath, mArriving.get());
        }
        const auto start = std::chrono::steady_clock::now();
        while (!done && isReady()) {
            if (addNext(*mAdding)) done = std::move(mAdding->done);
            else if (std::chrono::steady_clock::now() - start > std::chrono::milliseconds(2)) break;
        }
        if (!done) return std::nullopt;
    } catch (const std::exception& e) {
        done = Imported{mArrivingPath, {}, {}, e.what()};
    }
    mAdding.reset();
    readNext();
    return done;
}

} // namespace bbfx::light
