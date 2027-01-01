#include "Catalogue.h"
#include "../../core/PlainText.h"

#include <algorithm>
#include <cmath>

namespace bbfx::assistant {

using nlohmann::json;

namespace {

// ── Écriture courte des arguments ──

struct Arg {
    const char* name;
    json type;
    bool required = false;
};

json typed(const char* type, const char* about) { return {{"type", type}, {"description", about}}; }
json text(const char* about) { return typed("string", about); }
json flag(const char* about) { return typed("boolean", about); }
json number(const char* about) { return typed("number", about); }
json number(const char* about, double low, double high) {
    json out = typed("number", about);
    out["minimum"] = low, out["maximum"] = high;
    return out;
}
json whole(const char* about, int low, int high) {
    json out = typed("integer", about);
    out["minimum"] = low, out["maximum"] = high;
    return out;
}
json choice(std::vector<std::string> values, const char* about) {
    json out = typed("string", about);
    out["enum"] = std::move(values);
    return out;
}
json list(json item, const char* about, int least = 1, int most = 200) {
    return {{"type", "array"}, {"description", about}, {"items", std::move(item)}, {"minItems", least}, {"maxItems", most}};
}
json object(std::vector<Arg> args) {
    json properties = json::object(), required = json::array();
    for (auto& arg : args) {
        properties[arg.name] = std::move(arg.type);
        if (arg.required) required.push_back(arg.name);
    }
    json out = {{"type", "object"}, {"properties", std::move(properties)}, {"additionalProperties", false}};
    if (!required.empty()) out["required"] = std::move(required);
    return out;
}
/// Des réglages par leur nom : la liste dépend du nœud, elle se lit avec `node` ou `node_type`.
json values(const char* about) {
    return {{"type", "object"}, {"description", about}, {"additionalProperties", {{"type", {"number", "string", "boolean", "array"}}}}};
}

constexpr bool must = true;

json links(const char* about) {
    return list(object({{"from", text("\"node.output\", for example \"music.kick\""), must}, {"to", text("\"node.input\", for example \"crystal.scale\""), must}}), about);
}

/// Ce qu'une commande d'un contrôleur peut conduire.
json target() {
    json out = object({{"input", text("\"node.input\", for example \"crystal.scale\"")},
                       {"fader", whole("fader of the Performance mode", 1, 8)},
                       {"pad", whole("pad of the Performance mode, on the page shown", 1, 16)}});
    out["description"] = "what the control moves: give exactly one of input, fader, pad";
    return out;
}

std::vector<Tool> written() {
    using enum Nature;
    std::vector<Tool> all;
    const auto add = [&](const char* name, Nature nature, const char* description, std::vector<Arg> args = {}) -> Tool& {
        return all.emplace_back(Tool{name, nature, description, object(std::move(args))});
    };

    // ── Voir ──
    add("state", Read, "What BBFx is doing now: project, music, tempo and position, scene on screen, selection, open panels, mode, frame rate, problems. Start here when the question depends on the current situation.");
    add("nodes", Read, "List the nodes of the project: name, type, scene, on or off, and what drives them.",
        {{"scene", text("only the nodes of this scene")}, {"text", text("only the nodes whose name or type contains this")}, {"links", flag("also list the links between these nodes")}});
    add("node", Read, "Everything about one node: each input and setting with its value, range and meaning, its outputs, its links, its error. Read it before changing a node.",
        {{"node", text("exact name of the node"), must}}).most = 12000;
    add("picture", Read, "Take a photo of what BBFx shows and look at it. Use it after every change that touches the picture.",
        {{"of", choice({"show", "window"}, "show: the picture sent to the audience (default); window: the whole BBFx window with its panels")}});
    add("measure", Read, "Measure the picture over a short time: brightness, share of the picture that is lit, movement, number of colours; says when it is black, burnt out or still.",
        {{"seconds", number("how long to watch, 1 by default", 0.2, 5.0)}});
    add("problems", Read, "Look for what is wrong: nodes in error, missing files, stopped plugins, black picture, outputs closed, sound not received. Each problem comes with what to do.");
    add("performance", Read, "Frame rate, time spent per frame, and what costs the most.");

    // ── Chercher ──
    add("find_content", Read, "Search what BBFx ships with, in English or French: effects, scenes, shows, templates, technical examples, shaders, 3D models, materials, textures, videos, environments, picture effects, moods. Use the exact names it returns.",
        {{"text", text("words to look for, for example \"laser\", \"fire\", \"pluie d'or\"; empty lists everything of a kind")},
         {"kind", choice({"effect", "scene", "show", "template", "example", "shader", "model", "material", "texture", "video", "environment", "image_effect", "mood"}, "only this kind")}}).most = 8000;
    add("find_node_type", Read, "Search the node types by what they do, in English or French.", {{"text", text("words to look for; empty lists every type by family")}}).most = 12000;
    add("node_type", Read, "A node type in detail: what it does, its inputs, settings, choices and outputs. Read it before creating a node you have not used yet.", {{"type", text("exact type, for example \"SwarmNode\""), must}}).most = 12000;
    add("find_command", Read, "Search the commands, panels, settings and shortcuts of BBFx, to say where something is done.", {{"text", text("words to look for"), must}});
    add("doc_search", Read, "Search the BBFx documentation. Returns pages and sections to read with doc_read.", {{"text", text("words to look for"), must}}).documentation = true;
    auto& reading = add("doc_read", Read, "Read a page of the BBFx documentation, or one of its sections.",
                        {{"page", text("page given by doc_search, for example \"guide/midi\"; \"index\" lists the pages"), must}, {"section", text("title of a section, to read only this one")}});
    reading.documentation = true;
    reading.most = 24000;

    // ── Musique ──
    add("music", Read, "The track: name, length, tempo, bars, parts found in it, where it is now, what BBFx hears.");
    add("score", Read, "The score: sections with their bars, scenes, transitions and camera shots, and the automation lanes of the Timeline.");

    // ── Matériel ──
    add("controllers", Read, "What is plugged in: MIDI controllers and gamepads, the last control that was moved, and the controls already bound.");
    add("outputs", Read, "The screens of this PC, the outputs and their state, the projection zones, the size of the picture.");

    // ── Construire ──
    add("build", Build, "Create several nodes, set them and link them in one go. All or nothing: if a link is impossible nothing is created. The nodes are laid out in the graph by themselves.",
        {{"nodes", list(object({{"name", text("new name, short and in lowercase, for example \"crystal\""), must}, {"type", text("exact node type"), must},
                                {"values", values("inputs and settings by name; colours and places are \"color.r\", \"position.x\"…")}}),
                        "nodes to create", 0, 60), must},
         {"links", links("links to make, between new nodes or with the existing ones")},
         {"scene", text("scene that receives the nodes; the one on screen by default; \"\" for the common stage, drawn in every scene")}});
    add("set", Build, "Change inputs and settings of a node.", {{"node", text("exact name"), must}, {"values", values("inputs and settings by name, with their new value; \"enabled\": 0 switches the node off"), must}});
    add("link", Build, "Link outputs to inputs. An input follows what is linked to it and no longer keeps its own value.", {{"links", links("links to make"), must}});
    add("unlink", Build, "Remove links between nodes. The nodes stay, and the inputs keep their last value.", {{"links", links("links to remove"), must}});
    add("remove", Build, "Remove nodes from the project, with their links.", {{"nodes", list(text("exact name"), "nodes to remove"), must}});
    add("rename", Build, "Rename a node; its links follow.", {{"node", text("exact name"), must}, {"name", text("new name"), must}});
    add("add_content", Build, "Add an effect, a scene, a 3D model or a video to the open project, or dress an object with a shader, material or texture. Search the exact name with find_content.",
        {{"kind", choice({"effect", "scene", "model", "shader", "material", "texture", "video"}, "what it is"), must}, {"name", text("exact name given by find_content"), must},
         {"object", text("object node that receives it: needed by shader, material and texture, optional for an effect")}});
    add("react", Build, "Make an input follow the music or a movement. Adds what is needed between the two and keeps the present value as the resting point.",
        {{"input", text("\"node.input\", for example \"lamp.power\"; \"crystal.scale\" moves its three axes together"), must},
         {"to", choice({"kick", "snare", "hat", "beat", "bar", "bass", "mid", "treble", "level", "sine", "triangle", "ramp", "chance"}, "kick, snare, hat, beat: a hit that falls back; bar: a ramp over each bar; bass to level: how loud; sine to chance: a movement of its own"), must},
         {"amount", number("what the input gains when the signal is full, in the unit of the input; negative to lower it"), must},
         {"fall", number("for a hit: seconds to fall back, 0.2 by default", 0.02, 5.0)},
         {"beats", number("for sine, triangle, ramp and chance: length of a cycle, in beats, 4 by default", 0.125, 256.0)}});
    add("look", Build, "The finish of the whole picture: mood, exposure, glow, contrast, haze, grain, colours. Without values, returns the present ones.",
        {{"mood", text("a mood given by find_content")}, {"values", values("settings of the Look panel by name")}});
    add("image_effects", Build, "The chain of effects applied to the whole picture: list, add, set, move or remove one.",
        {{"action", choice({"list", "add", "set", "move", "remove"}, "what to do"), must}, {"effect", text("name in the list, or for add an image_effect given by find_content")},
         {"values", values("settings of the effect by name")}, {"rank", whole("place in the chain, 1 is the first applied", 1, 32)}});
    add("camera", Build, "The camera of the scene on screen: how it moves and what it looks at. Without values, returns the present ones.",
        {{"movement", choice({"orbit", "travel", "crane", "push", "handheld", "still"}, "how it moves")}, {"values", values("settings of the camera node by name, for example radius, height, lens, beats")}});
    add("edit_score", Build, "Change the score: sections, their scenes and transitions.",
        {{"action", choice({"add", "change", "move", "duplicate", "remove"}, "what to do"), must}, {"section", text("name of the section; for add, the new name"), must},
         {"bar", whole("bar where it starts, from 1", 1, 100000)}, {"bars", whole("length in bars", 1, 10000)}, {"scene", text("scene it calls")},
         {"transition", text("way in, given by score")}, {"transition_bars", number("length of the way in, in bars", 0.0, 8.0)}, {"name", text("for change: new name")}});
    add("undo_answer", Build, "Undo everything done since the user's last message.");

    // ── Lumière de scène ── Aucun argument n'allume l'envoi, ne choisit un boîtier ni ne lève la limite d'éclats.
    add("light_library", Read, "Stage lights: search the library of real lamps (moving heads, washes, LED panels, tubes, blinders, strobes…) by maker, model or kind, in English or French, or read one lamp in detail: size, beam, channel modes.",
        {{"text", text("maker, model or words, for example \"elidy\", \"robe pointe\", \"lyre\"; empty lists a whole kind")},
         {"kind", choice({"beam", "spot", "wash", "par", "profile", "bar", "tube", "matrix", "strobe", "blinder", "single", "dimmer"}, "only this kind; matrix: LED panel")},
         {"lamp", text("exact id found by a search, for example \"bbfx/beam-head\": everything about this lamp")}}).most = 8000;
    add("light_rig", Read, "The lamps of the project: groups, models, DMX addresses, conflicts, universes, what lights them, looks kept, the light desk, and whether the real lamps follow. Read it before any change to the lights.",
        {{"universe", whole("read the channels of this universe and their values right now", 1, 63999)}}).most = 8000;
    add("light_place", Build, "Add a group of identical lamps to the scene. They light the picture at once, and get DMX addresses. What you leave out is chosen for this kind of lamp.",
        {{"name", text("new name, short, for example \"front wash\""), must}, {"lamp", text("exact id given by light_library"), must}, {"count", whole("how many", 1, 128), must},
         {"mode", text("channel mode, as on the menu of the real lamp; the first one by default")},
         {"layout", choice({"line", "circle", "grid", "arch", "column", "fan", "wall"}, "how they are arranged")},
         {"facing", choice({"down", "front", "up", "inward", "outward"}, "where they look at rest; front: towards the audience")},
         {"position", list(number("units"), "[x, y, z] of the middle of the group; 20 units are one metre, y = 0 is the floor", 3, 3)},
         {"spacing", number("metres from one to the next; 0: edge to edge", 0.0, 10.0)}, {"target", text("3D object they aim at and follow")},
         {"universe", whole("DMX universe", 1, 63999)}, {"channel", whole("first channel of the first lamp; 0 or left out: right after the other lamps", 0, 512)},
         {"values", values("other settings of a FixtureNode by name: dimmer, color, pan, tilt, fan, figure, zoom, gobo…")}, {"scene", text("scene that receives them; the one on screen by default; \"\" for the common stage")}});
    add("light_address", Build, "The DMX addresses of the lamps. It changes the project only: nothing is sent.",
        {{"action", choice({"set", "in_a_row", "keep", "automatic"}, "set: one group; in_a_row: number every group again, one after the other; keep: the present addresses no longer move; automatic: each group follows the one before"), must},
         {"lamps", text("for set: name of the group")}, {"universe", whole("for set and in_a_row", 1, 63999)}, {"channel", whole("for set: first channel of its first lamp", 1, 512)}});
    add("light_layer", Build, "Put a layer on lamps: a moving pattern, a picture or video that falls on them, or a group master with its own color. Layers stack in the order they are added.",
        {{"kind", choice({"pattern", "picture", "group"}, "what the layer is"), must}, {"lamps", list(text("name of a group of lamps"), "the lamps it lights, as one surface", 1, 64), must}, {"name", text("name of the layer")},
         {"pattern", choice({"run", "wave", "sparkle", "spectrum", "meter", "river", "drops", "fill", "lighthouse", "bounce", "clouds", "fire", "checks", "discs", "bars", "morse", "drawing"}, "for pattern")},
         {"picture", text("for picture: a node that gives one, \"node.output\", or a video given by find_content")}, {"color", list(number("0 to 1"), "[red, green, blue], for pattern and group", 3, 3)},
         {"blend", choice({"multiply", "replace", "add", "brightest", "darkest", "cut"}, "how it covers the layers before it; multiply by default")}, {"values", values("other settings of the layer by name; node_type describes LightPatternNode, PictureLightsNode and LightGroupNode")}});
    add("light_look", Build, "The looks of the lights: the state of every lamp, kept under a name and called back later. Call one with light_desk.",
        {{"action", choice({"keep", "rename", "fade", "remove"}, "keep: what the lamps do now; fade: which way its fade goes"), must}, {"name", text("name of the look; for keep, a free one is found")}, {"new_name", text("for rename")},
         {"fade_way", choice({"together", "right", "left", "center", "edges", "up", "down"}, "the way its fade crosses the stage")}});

    // ── Relier un contrôleur ──
    add("bind_control", Build, "Bind a knob, key, pad or gamepad button that you know the number of.",
        {{"control", object({{"kind", choice({"midi_cc", "midi_note", "gamepad"}, "what it is"), must}, {"number", whole("CC or note number", 0, 127)},
                             {"channel", whole("MIDI channel, 1 to 16; 0 for any", 0, 16)}, {"button", text("for a gamepad: control name, for example buttonA, leftStickX")}}), must},
         {"to", target(), must}, {"low", number("value at the bottom of the control")}, {"high", number("value at the top of the control")}});
    add("learn_control", Build, "Ask the user to move a control of their controller and bind it. Waits up to 30 seconds.",
        {{"to", target(), must}, {"low", number("value at the bottom of the control")}, {"high", number("value at the top of the control")}});

    // ── Jouer ──
    add("transport", Play, "Play, pause, stop, move in time, set the tempo.",
        {{"action", choice({"play", "pause", "stop", "go"}, "go: move to bar, section or seconds")}, {"bar", number("for go: bar, from 1", 1.0, 1000000.0)}, {"section", text("for go: name of a section")},
         {"seconds", number("for go: time in the track", 0.0, 360000.0)}, {"bpm", number("new tempo, when no track leads", 20.0, 300.0)}});
    add("go_to_scene", Play, "Show a scene of the project now or on the next bar.", {{"scene", text("exact name"), must}, {"when", choice({"now", "beat", "bar"}, "now by default")}});
    add("light_desk", Play, "The light desk, now: call a look with a fade, blackout, master level, a flash, freeze. Lamps of the picture obey, and the real ones if the user has turned them on: no tool can do that.",
        {{"look", text("name of a look kept")}, {"beats", number("length of its fade, in beats", 0.0, 256.0)}, {"blackout", flag("true: every lamp dark; false: back")}, {"master", number("level of all the lamps, 0 to 1", 0.0, 1.0)},
         {"flash", number("every lamp at full for this many beats", 0.125, 16.0)}, {"freeze", flag("true: the real lamps hold what they do while the picture goes on; false: they follow again")}});
    add("trigger", Play, "Press a pad of the Performance mode.", {{"pad", whole("pad number", 1, 16), must}, {"page", whole("page of pads, the one shown by default", 1, 64)}});

    // ── Montrer ──
    add("open", Read, "Open something for the user: a panel, a page of the documentation, or a node in the graph.",
        {{"panel", text("name of a panel, given by find_command")}, {"page", text("page of the documentation")}, {"node", text("node to select and show in the graph")}});
    add("show_me", Read, "Show the user where a button or a setting is: opens its panel and draws a frame around it.",
        {{"panel", text("name of the panel, given by find_command"), must}, {"label", text("text of the button or setting, as shown on screen"), must}});

    // ── Sorties ──
    add("set_output", Ask, "Open, close, move or resize an output. The user approves each change.",
        {{"action", choice({"open", "close", "change"}, "what to do"), must}, {"output", whole("number given by outputs; not needed to open one", 0, 64)},
         {"screen", whole("number of the screen, given by outputs", 1, 16)}, {"fullscreen", flag("fill the screen")},
         {"picture_size", choice({"auto", "window", "720p", "1080p", "1440p", "4K"}, "size of the picture BBFx computes")}});
    add("live_camera", Ask, "Turn a live camera of this PC on or off for this project. It films real people: the user approves before it turns on. While it is off, a film plays in its place.",
        {{"on", flag("true: ask the user to turn it on; false: turn it off at once"), must}});
    add("set_zone", Ask, "Give an output a part of the picture. The user approves each change.",
        {{"output", whole("number given by outputs", 0, 64), must}, {"x", number("left edge, 0 to 1", 0.0, 1.0), must}, {"y", number("top edge, 0 to 1", 0.0, 1.0), must},
         {"width", number("0 to 1", 0.01, 1.0), must}, {"height", number("0 to 1", 0.01, 1.0), must}, {"name", text("name of the zone")}});

    // ── Fichiers ──
    add("open_project", Ask, "Open a project, or start one. The user approves it, and is asked about unsaved changes.",
        {{"kind", choice({"new", "recent", "show", "scene", "template", "example"}, "new: empty; recent: a project of the user, by its name; the others: given by find_content"), must}, {"name", text("exact name; not needed for new")}});
    add("save_project", Ask, "Save the project. The user approves it.", {{"name", text("file name for a new file in the user's BBFx folder; without it, saves in the present file")}});
    add("export_film", Ask, "Export the show as a video. The user approves it.",
        {{"name", text("file name, without extension")}, {"from_bar", number("first bar, 1 by default", 1.0, 1000000.0)}, {"to_bar", number("bar where it ends; the end of the track by default", 1.0, 1000000.0)},
         {"section", text("export only this section")}, {"size", choice({"720p", "1080p", "1440p", "4K"}, "1080p by default")}, {"fps", whole("60 by default", 24, 60)}});

    // ── Code ──
    add("write_script", Ask, "Write the Lua code of a LuaAnimationNode, for what no node does. The user reads the code and approves it. Read doc_read \"developpeurs/ecrire-noeud\" first.",
        {{"node", text("name of the node; created if it does not exist"), must}, {"code", text("the whole Lua code"), must}, {"about", text("one sentence for the user: what it does"), must}});
    add("write_scene", Ask, "Write a playable scene with lua/show.lua, kept in the user's folder and added to the gallery. The user reads the code and approves it. Read doc_read \"developpeurs/ecrire-preset\" first.",
        {{"name", text("title of the scene"), must}, {"code", text("the whole Lua code; it ends with return show:pack(\"Scenes\", { words })"), must}, {"about", text("one sentence for the user"), must}});
    return all;
}

/// Le type d'une valeur, dit comme dans le schéma.
const char* kindOf(const json& value) {
    if (value.is_string()) return "string";
    if (value.is_boolean()) return "boolean";
    if (value.is_number_integer()) return "integer";
    if (value.is_number()) return "number";
    if (value.is_array()) return "array";
    return value.is_object() ? "object" : "null";
}

bool fits(const std::string& wanted, const json& value) {
    const std::string kind = kindOf(value);
    if (wanted == kind) return true;
    if (wanted == "number") return kind == "integer";
    return wanted == "integer" && kind == "number" && std::floor(value.get<double>()) == value.get<double>();      // 3.0 vaut 3
}

std::string wrong(const json& schema, const json& value, const std::string& place) {
    const std::string where = place.empty() ? "arguments" : place;
    const auto& type = schema.at("type");
    bool good = false;
    std::string expected;
    for (const auto& one : type.is_array() ? type : json::array({type})) {
        good = good || fits(one, value);
        expected += (expected.empty() ? "" : " or ") + one.get<std::string>();
    }
    if (!good) return where + ": " + expected + " is expected, not " + kindOf(value);
    if (const auto allowed = schema.find("enum"); allowed != schema.end() && std::find(allowed->begin(), allowed->end(), value) == allowed->end()) {
        std::string names;
        for (const auto& one : *allowed) names += (names.empty() ? "" : ", ") + one.get<std::string>();
        return where + ": \"" + value.get<std::string>() + "\" is not one of " + names;
    }
    if (value.is_number() && schema.contains("minimum")) {
        const double low = schema["minimum"], high = schema["maximum"], given = value;
        if (given < low || given > high) return where + ": " + value.dump() + " is out of range, " + schema["minimum"].dump() + " to " + schema["maximum"].dump();
    }
    if (value.is_array() && schema.contains("items")) {
        if (value.size() < schema["minItems"].get<std::size_t>()) return where + ": at least " + schema["minItems"].dump() + " expected";
        if (value.size() > schema["maxItems"].get<std::size_t>()) return where + ": at most " + schema["maxItems"].dump() + " expected";
        for (std::size_t i = 0; i < value.size(); ++i)
            if (auto why = wrong(schema["items"], value[i], where + "[" + std::to_string(i) + "]"); !why.empty()) return why;
    }
    if (value.is_object()) {
        const auto properties = schema.find("properties");
        for (const auto& name : schema.value("required", json::array()))
            if (!value.contains(name)) return where + ": \"" + name.get<std::string>() + "\" is missing";
        for (const auto& [name, one] : value.items()) {
            const std::string inside = place.empty() ? name : place + "." + name;
            const bool known = properties != schema.end() && properties->contains(name);
            const auto& more = schema.at("additionalProperties");
            if (!known && more.is_boolean()) {
                std::string names;
                for (const auto& [other, ignored] : properties->items()) names += (names.empty() ? "" : ", ") + other;
                return where + ": \"" + name + "\" does not exist" + (names.empty() ? ", no argument is expected" : "; expected: " + names);
            }
            if (auto why = wrong(known ? (*properties)[name] : more, one, inside); !why.empty()) return why;
        }
    }
    return {};
}

} // namespace

const std::vector<Tool>& tools() {
    static const auto all = written();
    return all;
}

const Tool* findTool(std::string_view name) {
    const auto& all = tools();
    const auto it = std::find_if(all.begin(), all.end(), [&](const Tool& tool) { return tool.name == name; });
    return it == all.end() ? nullptr : &*it;
}

std::string wrongArgument(const Tool& tool, const json& args) { return wrong(tool.schema, args, {}); }

json declaration(const Tool& tool) {
    return {{"name", tool.name}, {"description", tool.description}, {"inputSchema", tool.schema},
            {"annotations", {{"readOnlyHint", tool.nature == Nature::Read}, {"destructiveHint", false}, {"openWorldHint", false}}}};
}

std::string shortened(const std::string& text, std::size_t most) {
    if (text.size() <= most) return text;
    static const std::string kNote = "\n… (cut here: the answer was {} characters long; ask for something narrower)";
    const auto room = most - kNote.size(), line = text.rfind('\n', room);
    const auto kept = line == std::string::npos || line < most / 2 ? beginningOf(text, room) : text.substr(0, line);
    std::string note = kNote;
    note.replace(note.find("{}"), 2, std::to_string(text.size()));
    return kept + note;
}

} // namespace bbfx::assistant
