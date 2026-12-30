#include "Tools.h"
#include "Documentation.h"
#include "Pointer.h"
#include "../NodeTypeRegistry.h"
#include "../ResourceEnumerator.h"
#include "../StudioApp.h"
#include "../../core/Animator.h"
#include "../../core/Language.h"
#include "../../fx/Look.h"
#include "../../fx/PostProcessEffect.h"
#include "../render/Surroundings.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <filesystem>
#include <format>
#include <set>

namespace bbfx::assistant {

using nlohmann::json;
using Clock = std::chrono::steady_clock;

namespace {

// ── Contenus ──

struct Item { std::string kind, name, title, about, words; };

/// Un titre qui redit seulement le nom : « Analog Tape » pour analog_tape.
bool sameWords(const std::string& name, const std::string& title) {
    const auto plain = [](unsigned char c) { return c == '_' ? ' ' : static_cast<char>(std::tolower(c)); };
    return std::ranges::equal(name, title, {}, plain, plain);
}

/// Ce qu'on trouve sur le disque et dans les ressources, par sorte. Les contenus écrits en Lua sont à part.
std::vector<Item> plainItems(const std::string& kind) {
    std::vector<Item> items;
    const auto wanted = [&](const char* one) { return kind.empty() || kind == one; };
    const auto add = [&](const char* one, const std::vector<std::string>& names) {
        for (const auto& name : names) items.push_back({one, name, {}, {}, {}});
    };
    if (wanted("template")) add("template", ResourceEnumerator::listTemplates());
    if (wanted("shader")) add("shader", ResourceEnumerator::listShaders());
    if (wanted("model")) add("model", ResourceEnumerator::listMeshes());
    if (wanted("material")) add("material", ResourceEnumerator::listMaterials());
    if (wanted("texture")) add("texture", ResourceEnumerator::listTextures());
    if (wanted("environment")) add("environment", Surroundings::available());
    if (wanted("image_effect"))
        for (const auto& effect : getAvailableEffects()) items.push_back({"image_effect", effect.name, {}, {}, {}});
    if (wanted("mood"))
        for (const auto& mood : moods()) items.push_back({"mood", mood.id, mood.label, {}, {}});
    if (wanted("video")) {
        std::error_code ec;
        for (const char* folder : {"resources/pack/video", "resources/video"})
            for (const auto& entry : std::filesystem::directory_iterator(folder, ec)) {
                const auto name = entry.path().filename().string();
                // À côté des boucles livrées, le dépôt garde des copies de travail de l'une d'elles.
                if (entry.path().extension() == ".ogg" && (folder == std::string("resources/pack/video") || name == "bombe.ogg" || name == "bombe_reverse.ogg"))
                    items.push_back({"video", entry.path().generic_string(), {}, {}, {}});
            }
    }
    // Les presets d'avant la 3.6 : ils n'ont pas de fiche dans la galerie.
    if (wanted("effect")) add("effect", ResourceEnumerator::listPresets());
    return items;
}

Outcome findContent(const Desk& desk, const json& args) {
    const auto text = args.value("text", std::string()), kind = args.value("kind", std::string());
    auto& contents = desk.app.getShowRoom().getGallery().getContents();
    return Later([&contents, &lua = desk.lua, text, kind]() -> std::optional<Reply> {
        // Chaque fiche vient d'un script : quelques-uns par image, pour ne pas la retarder.
        for (const auto until = Clock::now() + std::chrono::milliseconds(4); !contents.isRead() && Clock::now() < until;) contents.readNext(lua);
        if (!contents.isRead()) return std::nullopt;
        std::vector<Item> items;
        std::set<std::string> known;
        for (const auto& [name, one] : {std::pair{"show", Content::Kind::Show}, {"scene", Content::Kind::Scene}, {"effect", Content::Kind::Effect}, {"example", Content::Kind::Example}})
            for (const auto* content : contents.of(one)) {
                known.insert(content->key);
                if ((kind.empty() || kind == name) && content->error.empty())
                    items.push_back({name, content->key, content->title, content->about, content->family + '\n' + content->tags + '\n' + content->facts()});
            }
        for (auto& item : plainItems(kind))
            if (item.kind != "effect" || !known.contains(item.name)) items.push_back(std::move(item));
        std::vector<std::pair<double, const Item*>> found;
        const auto& language = Language::instance();
        for (const auto& item : items) {
            const double score = matchOf(text, item.name + '\n' + item.title, language.searchableEverywhere({item.name, item.title, item.about, item.words}));
            if (score > 0.0) found.emplace_back(score, &item);
        }
        if (found.empty())
            return Reply::done("Nothing matches \"" + text + "\"" + (kind.empty() ? "" : " among the kind \"" + kind + "\"") + ". Try other words, or list a whole kind with an empty text.");
        std::stable_sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
        std::string out = std::format("{} found, the best first (kind, exact name, what it is):\n", found.size());
        const std::size_t most = text.empty() ? 200 : 40;
        std::size_t given = 0;
        for (; given < found.size() && given < most && out.size() < 7600; ++given) {
            const auto& item = *found[given].second;
            std::string line = "- " + item.kind + " \"" + item.name + '"';
            if (!item.title.empty() && !sameWords(item.name, item.title)) line += ", titled \"" + item.title + '"';
            if (!item.about.empty()) line += ": " + item.about;
            addLine(out, line);
        }
        if (found.size() > given) addLine(out, std::format("and {} more: add words to see them.", found.size() - given));
        return Reply::done(out);
    });
}

// ── Sortes de nœuds ──

/// La première phrase d'une aide.
std::string firstSentence(const std::string& help) {
    const auto end = help.find(". ");
    return end == std::string::npos ? help : help.substr(0, end + 1);
}

/// Ce que la référence dit d'une sorte de nœud : entrées, réglages, valeurs d'office, plages et sorties.
std::string referenceOf(const Desk& desk, const std::string& type) {
    std::string out;
    for (const auto& page : desk.tools.documentation().pages()) {
        if (!page.name.starts_with("reference/noeuds-")) continue;
        int inside = 0;
        for (const auto& section : page.sections) {
            if (inside && section.level <= inside) inside = 0;
            if (section.title.ends_with("(" + type + ")")) inside = section.level;     // « Lumière (LightNode) »
            if (inside) addLine(out, "\n" + std::string(static_cast<std::size_t>(section.level), '#') + ' ' + section.title + '\n' + section.text);
        }
    }
    return out;
}

Outcome findNodeType(const Desk& desk, const json& args) {
    const auto text = args.value("text", std::string());
    const auto& language = Language::instance();
    struct Found { double score; std::string category, line; };
    std::vector<Found> found;
    // D'abord les noms et les aides ; sans résultat, les entrées et sorties : « kick » est une sortie de MusicNode.
    for (const bool deep : {false, true}) {
        if (!found.empty()) break;
        for (const auto& [category, types] : NodeTypeRegistry::instance().getByCategory())
            for (const auto* type : types) {
                const auto help = language.nodeHelp(type->typeName, {});
                const double score = matchOf(text, type->typeName, deep ? referenceOf(desk, type->typeName) : language.searchableEverywhere({type->typeName, category, help}));
                if (score <= 0.0) continue;
                const auto shown = language.nodeName(type->typeName);
                found.push_back({score, category, "- " + type->typeName + (shown == type->typeName ? "" : " (\"" + shown + "\" on screen)") + ": " + (text.empty() ? firstSentence(help) : help)});
            }
    }
    if (found.empty()) return Reply::done("No node type matches \"" + text + "\". An empty text lists every type; find_content finds effects, scenes and other contents.");
    std::string out;
    if (text.empty()) {
        std::string category;
        for (const auto& one : found) {
            if (one.category != category) addLine(out, (category = one.category) + ":");
            addLine(out, one.line);
        }
        auto reply = Reply::done(shortened(out, 12000));
        return reply;
    }
    std::stable_sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.score > b.score; });
    for (std::size_t i = 0; i < found.size() && i < 15; ++i) addLine(out, found[i].line);
    addLine(out, "Read one with node_type before creating it.");
    return Reply::done(out);
}

Outcome nodeType(const Desk& desk, const json& args) {
    const std::string type = args.at("type");
    const auto& registry = NodeTypeRegistry::instance();
    const auto* info = registry.getType(type);
    if (!info) throw std::invalid_argument(unknownName("No node type is called", type, registry.getTypeNames()));
    const auto& language = Language::instance();
    std::string out = type + ", family " + info->category;
    if (const auto shown = language.nodeName(type); shown != type) out += ", \"" + shown + "\" on screen";
    addLine(out, info->pluginId.empty() ? "" : ", brought by the plugin " + info->pluginId);
    addLine(out, language.nodeHelp(type, {}));
    addLine(out, referenceOf(desk, type));
    const auto examples = [&] {
        std::vector<std::string> names;
        for (const auto& name : Animator::instance()->getVisibleNodeNames())
            if (Animator::instance()->getRegisteredNode(name)->getTypeName() == type) names.push_back(name);
        return names;
    }();
    if (!examples.empty()) addLine(out, "Already in the project: " + joined(examples));
    return Reply::done(out);
}

// ── Commandes ──

/// Les panneaux, sous le nom que prend `open`, avec leur nom à l'écran.
std::vector<std::string> panelNames(StudioApp& app) {
    std::vector<std::string> names{"Gallery"};
    for (const auto& [name, shown] : app.panelSwitches()) names.push_back(name);
    return names;
}

Outcome findCommand(const Desk& desk, const json& args) {
    const std::string text = args.at("text");
    const auto& language = Language::instance();
    struct Found { double score; std::string line; };
    std::vector<Found> found;
    const auto add = [&](double score, std::string line) { if (score > 0.0) found.push_back({score, std::move(line)}); };
    for (const auto& name : panelNames(desk.app)) {
        const auto shown = tr(name);
        add(matchOf(text, name + '\n' + shown, language.searchableEverywhere({name})) * 1.5,
            "- panel \"" + name + "\"" + (shown == name ? "" : ", \"" + shown + "\" on screen") + ": open it with open {panel}");
    }
    std::vector<CommandPalette::Command> commands;
    desk.app.listCommands(commands);
    for (const auto& command : commands) {
        // Les projets récents et les panneaux ont déjà leur ligne.
        if (command.label.starts_with("Toggle ") || command.label.starts_with("Open ") || command.label.starts_with("Play ") || command.label.starts_with("New from ")) continue;
        const auto shown = command.text();
        add(matchOf(text, command.label + '\n' + shown, language.searchableEverywhere({command.label, command.detail})),
            "- command \"" + command.label + "\"" + (shown == command.label ? "" : ", \"" + shown + "\" on screen") + (command.detail.empty() ? "" : ", " + std::string(trKeys(command.detail.c_str()))) +
                ": the user can run it from the command palette, Ctrl+Shift+P");
    }
    std::stable_sort(found.begin(), found.end(), [](const Found& a, const Found& b) { return a.score > b.score; });
    std::string out;
    for (std::size_t i = 0; i < found.size() && i < 12; ++i) addLine(out, found[i].line);
    // Menus, réglages et raccourcis : la documentation les décrit un par un.
    struct Line { double score; std::string text; };
    std::vector<Line> lines;
    for (const auto& page : desk.tools.documentation().pages()) {
        if (page.name != "reference/menus" && page.name != "reference/raccourcis" && page.name != "reference/reglages-fichiers") continue;
        for (const auto& section : page.sections)
            for (std::size_t begin = 0; begin < section.text.size();) {
                const auto end = std::min(section.text.find('\n', begin), section.text.size());
                const auto line = section.text.substr(begin, end - begin);
                begin = end + 1;
                if (line.size() < 4 || line.find_first_not_of("|-: ") == std::string::npos) continue;
                const double score = matchOf(text, section.title, line);
                if (score > 0.0) lines.push_back({score, "- " + section.title + " (" + page.name + "): " + line});
            }
    }
    std::stable_sort(lines.begin(), lines.end(), [](const Line& a, const Line& b) { return a.score > b.score; });
    if (!lines.empty()) addLine(out, "In the documentation of the menus, settings and shortcuts:");
    for (std::size_t i = 0; i < lines.size() && i < 12; ++i) addLine(out, lines[i].text);
    if (out.empty()) return Reply::done("No command, panel, setting or shortcut matches \"" + text + "\". Try doc_search, or other words. The panels are: " + joined(panelNames(desk.app)) + ".");
    return Reply::done(out);
}

// ── Montrer ──

/// Un nom de panneau, écrit en anglais ou comme à l'écran.
std::string panelNamed(StudioApp& app, const std::string& asked) {
    const auto names = panelNames(app);
    for (const auto& name : names)
        if (name == asked || tr(name) == asked || matchOf(asked, name, tr(name)) >= 3.0 * static_cast<double>(1 + std::count(name.begin(), name.end(), ' '))) return name;
    // Le menu et le titre de la fenêtre n'ont pas toujours le nom du panneau.
    static const std::map<std::string, std::string> kOthers = {{"Presets", "Preset Browser"}, {"Learn Bindings", "Learn Panel"}, {"Gamepad Panel", "Gamepad"}, {"Keyboard Shortcuts", "Shortcuts"}, {"About BBFx Studio", "About"}};
    for (const auto& [title, name] : kOthers)
        if (title == asked || tr(title) == asked) return name;
    throw std::invalid_argument(unknownName("No panel is called", asked, names));
}

/// Le titre de la fenêtre d'un panneau, qui en est l'identité.
std::string windowOf(const std::string& panel) {
    static const std::map<std::string, std::string> kTitles = {{"Preset Browser", "Presets"}, {"Learn Panel", "Learn Bindings"}, {"Gamepad", "Gamepad##gp_panel"}, {"Plugin Errors", "Plugin Errors##pmgr_err"},
        {"Plugin Manager", "Plugin Manager##v35"}, {"Community Browser", "Community Browser##v35"}, {"About", "About BBFx Studio"}, {"Shortcuts", "Keyboard Shortcuts"}};
    const auto it = kTitles.find(panel);
    return it == kTitles.end() ? panel : it->second;
}

/// Un panneau ne se voit pas en mode Performance, qui prend toute la fenêtre.
void needsDesign(const StudioApp& app) {
    if (app.isPerformanceMode()) throw std::invalid_argument("BBFx is in Performance mode, where panels are hidden: ask the user to press F5 first.");
}

Outcome open(const Desk& desk, const json& args) {
    if (args.size() != 1) throw std::invalid_argument("give exactly one of panel, page, node");
    if (args.contains("page")) {
        std::string page = args["page"], section;
        if (const auto mark = page.find('#'); mark != std::string::npos) section = page.substr(mark + 1), page.resize(mark);
        needsDesign(desk.app);
        if (!desk.app.getDocumentationPanel().show(page, section)) throw std::invalid_argument("No page is called \"" + page + "\": doc_read \"index\" lists them.");
        desk.app.showPanel("Documentation", true);
        return Reply::done("The page \"" + page + "\" is open on screen.", trWith("opened the page {}", page));
    }
    needsDesign(desk.app);
    if (args.contains("node")) {
        const auto& node = nodeNamed(args["node"]);
        desk.app.showPanel("Node Editor", true);
        desk.app.showSelection(node.getName(), nullptr);
        desk.app.getNodeEditorPanel()->showNodes({node.getName()});
        return Reply::done("\"" + node.getName() + "\" is selected and shown in the graph; its settings are in the Inspector.", trWith("showed {}", shownNode(node)));
    }
    const auto panel = panelNamed(desk.app, args["panel"]);
    desk.app.showPanel(panel, true);
    if (panel != "Gallery") desk.tools.pointer().show(windowOf(panel), "");
    return Reply::done("The panel \"" + panel + "\"" + (panel == tr(panel) ? "" : std::string(", \"") + tr(panel) + "\" on screen,") + " is open.", trWith("opened the panel {}", tr(panel)));
}

Outcome showMe(const Desk& desk, const json& args) {
    needsDesign(desk.app);
    const auto panel = panelNamed(desk.app, args.at("panel"));
    if (panel == "Gallery") throw std::invalid_argument("The gallery covers the whole window: open it with open, the user will see it.");
    const std::string label = args.at("label");
    desk.app.showPanel(panel, true);
    std::vector<std::string> ids;
    // Dans l'Inspecteur, un réglage a souvent son texte à côté de sa case, et son nom technique dans son identité.
    if (panel == "Inspector")
        for (const char* start : {"##ps_", "##in_", "##n_", "##enum_"}) ids.push_back(start + label);
    auto& pointer = desk.tools.pointer();
    pointer.show(windowOf(panel), label, std::move(ids));
    return Later([&pointer, panel, label]() -> std::optional<Reply> {
        if (pointer.state() == Pointer::State::Searching) return std::nullopt;
        if (pointer.state() == Pointer::State::Found)
            return Reply::done("The panel \"" + panel + "\" is open and \"" + label + "\" is framed for a few seconds.", trWith("showed {} in {}", label, tr(panel)));
        const std::vector<std::string> seen(pointer.seen().begin(), pointer.seen().end());
        return Reply::refused("invalid", seen.empty() ? "The panel \"" + panel + "\" is open, but nothing could be read in it."
                                                      : unknownName("The panel \"" + panel + "\" is open, but nothing in it is called", label, seen));
    });
}

} // namespace

void addFinding(Works& works) {
    works["find_content"] = {findContent, {}};
    works["find_node_type"] = {findNodeType, {}};
    works["node_type"] = {nodeType, {}};
    works["find_command"] = {findCommand, {}};
    works["doc_search"] = {[](const Desk& desk, const json& args) -> Outcome { return Reply::done(desk.tools.documentation().search(args.at("text"))); }, {}};
    works["doc_read"] = {[](const Desk& desk, const json& args) -> Outcome { return Reply::done(desk.tools.documentation().read(args.at("page"), args.value("section", std::string()))); }, {}};
    works["open"] = {open, {}};
    works["show_me"] = {showMe, {}};
}

} // namespace bbfx::assistant
