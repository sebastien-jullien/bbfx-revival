#include "Contents.h"
#include "../panels/PanelText.h"

#include "../ResourceEnumerator.h"
#include "../SceneCode.h"
#include "../../core/Language.h"

#include <algorithm>
#include <cmath>
#include <array>
#include <cstdio>
#include <filesystem>

namespace bbfx {

namespace {

/// L'ordre du programme ; un show ajouté depuis vient après.
constexpr std::array kShows = {"ignition", "cathedrale", "neon", "xray", "nuee", "organique", "regie", "facade"};

std::vector<std::string> scripts(const char* folder) {
    std::vector<std::string> names;
    std::error_code ec;
    for (const auto& entry : std::filesystem::directory_iterator(folder, ec))
        if (entry.path().extension() == ".lua") names.push_back(entry.path().stem().string());
    std::sort(names.begin(), names.end());
    return names;
}

std::string clock(double seconds) {
    char text[16];
    const int whole = static_cast<int>(std::lround(seconds));
    std::snprintf(text, sizeof text, "%d:%02d", whole / 60, whole % 60);
    return text;
}

std::vector<std::string> strings(const sol::object& list) {
    std::vector<std::string> out;
    if (list.get_type() != sol::type::table) return out;
    const sol::table table = list.as<sol::table>();
    for (std::size_t i = 1; i <= table.size(); ++i)
        if (const sol::object one = table[i]; one.is<std::string>()) out.push_back(one.as<std::string>());
    return out;
}

/// La table à cette clé, ou une table vide.
sol::table under(sol::state& lua, const sol::table& parent, const char* key) {
    const sol::object found = parent[key];
    return found.get_type() == sol::type::table ? found.as<sol::table>() : lua.create_table();
}

} // namespace

Content Contents::named(Content::Kind kind, const std::string& key, const std::string& file) {
    Content one;
    one.kind = kind;
    one.key = one.title = key;
    one.file = file;
    return one;
}

static std::string templateFile(const std::string& name) { return "lua/templates/" + name + ".lua"; }

Content Contents::readTemplate(sol::state& lua, const std::string& name) {
    Content one = named(Content::Kind::Template, name, templateFile(name));
    read(lua, one);
    return one;
}

void Contents::list() {
    using Kind = Content::Kind;
    const auto add = [this](Kind kind, const std::string& key, const std::string& file) { mAll.push_back(named(kind, key, file)); };
    auto shows = scripts("lua/shows");
    std::stable_sort(shows.begin(), shows.end(), [](const std::string& a, const std::string& b) {
        const auto rank = [](const std::string& name) { return std::find(kShows.begin(), kShows.end(), name) - kShows.begin(); };
        return rank(a) < rank(b);
    });
    for (const auto& name : shows) add(Kind::Show, name, "lua/shows/" + name + ".lua");
    for (const auto& name : ResourceEnumerator::listTemplates()) add(Kind::Template, name, templateFile(name));      // tôt : le menu montre leurs titres
    for (const auto& name : scripts("lua/scenes")) add(Kind::Scene, name, "lua/scenes/" + name + ".lua");
    for (const auto& name : scripts("lua/presets")) add(Kind::Effect, name, "lua/presets/" + name + ".lua");
    for (const auto& name : ResourceEnumerator::listDemos()) add(Kind::Example, name, "lua/demos/projects/" + name + "_builder.lua");
    listWritten();
}

Contents::Written Contents::written() {
    Written found;
    std::error_code ec;
    for (const auto& name : SceneCode::list()) found.emplace_back(name, std::filesystem::last_write_time(SceneCode::file(name), ec));
    return found;
}

void Contents::listWritten() {
    mWritten = written();
    for (const auto& [name, date] : mWritten) {
        Content one;
        one.kind = Content::Kind::Scene;
        one.written = true;
        one.file = SceneCode::file(name).string();
        one.title = name;
        one.key = ResourceEnumerator::nameOfPreset(one.file);
        mAll.push_back(std::move(one));
    }
}

void Contents::refresh() {
    if (!mRead || written() == mWritten) return;
    const auto isWritten = [](const Content& one) { return one.written; };
    mNext -= static_cast<std::size_t>(std::count_if(mAll.begin(), mAll.begin() + static_cast<std::ptrdiff_t>(mNext), isWritten));
    std::erase_if(mAll, isWritten);
    listWritten();
}

std::string Content::facts() const {
    if (bpm <= 0.0) return {};
    const long tempo = std::lround(bpm);
    return length.empty() ? trWith("{} BPM", tempo) : live ? trWith("{} BPM, {}, you play it", tempo, length) : trWith("{} BPM, {}", tempo, length);
}

bool Content::matches(const std::string& search) const {
    return search.empty() || containsText(Language::instance().searchable({title, about, family, tags}), search);
}

void Contents::read(sol::state& lua, Content& content) {
    const auto read = SceneCode::open(lua, content.file, content.error);
    if (!read) return;
    const sol::table& found = *read;
    if (content.kind != Content::Kind::Show) {
        const bool written = found["graph"].get_type() == sol::type::table;     // un projet entier, comme un show
        content.title = found.get_or<std::string>(written ? "title" : "name", content.key);
        content.about = found.get_or<std::string>(written ? "about" : "description", "");
        content.family = found.get_or<std::string>("category", "");
        for (const auto& tag : strings(found["tags"])) content.tags += tag + ' ';
        // Les presets d'avant la 3.6 restent dans le navigateur de presets.
        if (content.kind == Content::Kind::Effect && found["nodes"].get_type() != sol::type::table) content.key.clear();
        if (content.kind == Content::Kind::Example || content.kind == Content::Kind::Template)
            content.bpm = std::floor((written ? under(lua, found, "timeline") : found).get_or("bpm", 120.0));
        if (written) readGuide(lua, found, content);
        return;
    }
    content.title = found.get_or<std::string>("title", content.key);
    content.about = found.get_or<std::string>("about", "");
    const double bpm = under(lua, found, "timeline").get_or("bpm", 120.0);
    double bars = 0.0;
    const sol::table sections = under(lua, under(lua, found, "score"), "sections");
    content.live = true;
    for (std::size_t i = 1; i <= sections.size(); ++i) {
        const sol::object one = sections[i];
        if (one.get_type() != sol::type::table) continue;
        const sol::table section = one.as<sol::table>();
        bars += section.get_or("bars", 0.0);
        if (i > 1 && !section.get_or<std::string>("scene", "").empty()) content.live = false;
    }
    content.bpm = bpm;
    content.length = clock(bars * 240.0 / bpm);
    readGuide(lua, found, content);
}

void Contents::readGuide(sol::state& lua, const sol::table& found, Content& content) {
    const sol::table extra = under(lua, found, "extra"), editor = under(lua, extra, "nodeEditor");
    const sol::table groups = under(lua, editor, "groups"), comments = under(lua, editor, "comments"), tries = under(lua, found, "tries"), guide = under(lua, found, "guide");
    for (std::size_t i = 1; i <= groups.size(); ++i) {
        const sol::table group = groups[i];
        Content::Group one{group.get_or<std::string>("name", ""), "", strings(group["nodes"])};
        if (!one.nodes.empty()) one.comment = comments.get_or<std::string>(one.nodes.front(), "");
        content.groups.push_back(std::move(one));
    }
    for (std::size_t i = 1; i <= tries.size(); ++i) {
        const sol::table one = tries[i];
        content.tries.push_back({one.get_or<std::string>("text", ""), strings(one["nodes"])});
    }
    for (std::size_t i = 1; i <= guide.size(); ++i) {
        const sol::table one = guide[i];
        content.guide.push_back({one.get_or<std::string>("title", ""), one.get_or<std::string>("text", ""), strings(one["nodes"]), one.get_or<std::string>("panel", "")});
    }
}

bool Contents::readNext(sol::state& lua) {
    if (!mRead) {
        list();
        mRead = true;
    }
    if (mNext == mAll.size()) return false;
    read(lua, mAll[mNext++]);
    return mNext < mAll.size();
}

std::vector<const Content*> Contents::of(Content::Kind kind) const {
    std::vector<const Content*> found;
    for (std::size_t i = 0; i < mNext; ++i)
        if (mAll[i].kind == kind && !mAll[i].key.empty()) found.push_back(&mAll[i]);
    return found;
}

const Content* Contents::find(Content::Kind kind, const std::string& key) const {
    for (std::size_t i = 0; i < mNext; ++i)
        if (mAll[i].kind == kind && mAll[i].key == key) return &mAll[i];
    return nullptr;
}

} // namespace bbfx
