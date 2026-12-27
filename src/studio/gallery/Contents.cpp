#include "Contents.h"

#include "../ResourceEnumerator.h"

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

void Contents::list() {
    using Kind = Content::Kind;
    const auto add = [this](Kind kind, const std::string& key, const std::string& file) {
        Content one;
        one.kind = kind;
        one.key = one.title = key;
        one.file = file;
        mAll.push_back(std::move(one));
    };
    auto shows = scripts("lua/shows");
    std::stable_sort(shows.begin(), shows.end(), [](const std::string& a, const std::string& b) {
        const auto rank = [](const std::string& name) { return std::find(kShows.begin(), kShows.end(), name) - kShows.begin(); };
        return rank(a) < rank(b);
    });
    for (const auto& name : shows) add(Kind::Show, name, "lua/shows/" + name + ".lua");
    for (const auto& name : scripts("lua/scenes")) add(Kind::Scene, name, "lua/scenes/" + name + ".lua");
    for (const auto& name : scripts("lua/presets")) add(Kind::Effect, name, "lua/presets/" + name + ".lua");
    for (const auto& name : ResourceEnumerator::listDemos()) add(Kind::Example, name, "lua/demos/projects/" + name + "_builder.lua");
}

void Contents::read(sol::state& lua, Content& content) {
    auto result = lua.safe_script_file(content.file, sol::script_pass_on_error);
    if (!result.valid() || result.get_type() != sol::type::table) {
        content.error = "the file does not return a table";
        if (!result.valid()) {
            const sol::error error = result;
            content.error = error.what();
        }
        return;
    }
    const sol::table found = result.get<sol::table>();
    if (content.kind != Content::Kind::Show) {
        content.title = found.get_or<std::string>("name", content.key);
        content.about = found.get_or<std::string>("description", "");
        content.family = found.get_or<std::string>("category", "");
        // Les presets d'avant la 3.6 restent dans le navigateur de presets.
        if (content.kind == Content::Kind::Effect && found["nodes"].get_type() != sol::type::table) content.key.clear();
        if (content.kind == Content::Kind::Example) content.facts = std::to_string(static_cast<int>(found.get_or("bpm", 120.0))) + " BPM";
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
    char facts[64];
    std::snprintf(facts, sizeof facts, "%.0f BPM, %s%s", bpm, clock(bars * 240.0 / bpm).c_str(), content.live ? ", you play it" : "");
    content.facts = facts;

    const sol::table extra = under(lua, found, "extra"), editor = under(lua, extra, "nodeEditor");
    const sol::table groups = under(lua, editor, "groups"), comments = under(lua, editor, "comments"), tries = under(lua, found, "tries");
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
