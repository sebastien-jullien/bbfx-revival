#include "PluginAuthoringBackend.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <regex>

#include "PluginManager.h"
#include "PluginValidator.h"
#include "../bindings/LuaJson.h"

namespace bbfx {

namespace fs = std::filesystem;

/// Lettres accentuées du latin (U+00C0 à U+017F) ramenées à leur lettre simple.
static std::string withoutAccents(const std::string& text) {
    static const char* const kLatin1[] = {
        "a","a","a","a","a","a","ae","c","e","e","e","e","i","i","i","i","d","n","o","o","o","o","o","","o","u","u","u","u","y","th","ss",
        "a","a","a","a","a","a","ae","c","e","e","e","e","i","i","i","i","d","n","o","o","o","o","o","","o","u","u","u","u","y","th","y"};
    static const char kExtended[] = "aaaaaaccccccccddddeeeeeeeeeegggggggghhhhiiiiiiiiiijjjjkkkllllllllllnnnnnnnnnooooooo"
                                    "orrrrrrssssssssttttttuuuuuuuuuuuuwwyyyzzzzzzs";
    std::string out;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const auto c = static_cast<unsigned char>(text[i]);
        if (c < 0xC3 || c > 0xC5 || i + 1 >= text.size()) {
            out += text[i];
            continue;
        }
        const int letter = (c & 0x1F) << 6 | (static_cast<unsigned char>(text[++i]) & 0x3F);
        if (letter < 0x100) out += kLatin1[letter - 0xC0];
        else if (letter == 0x152 || letter == 0x153) out += "oe";
        else out += kExtended[letter - 0x100];
    }
    return out;
}

std::string PluginAuthoringBackend::slugify(const std::string& name) {
    std::string out;
    out.reserve(name.size());
    bool prevDash = false;
    for (char c : withoutAccents(name)) {
        if (std::isalnum(static_cast<unsigned char>(c))) {
            out += static_cast<char>(std::tolower(c));
            prevDash = false;
        } else if (c == '.' || c == '-') {
            if (!prevDash) { out += c; prevDash = true; }
        } else if (std::isspace(static_cast<unsigned char>(c)) || c == '_') {
            if (!prevDash && !out.empty()) { out += '-'; prevDash = true; }
        }
    }
    while (!out.empty() && (out.back() == '-' || out.back() == '.')) out.pop_back();
    return out;
}

std::string PluginAuthoringBackend::suggestId(const std::string& author, const std::string& name) {
    const auto part = [](const std::string& text, const char* fallback) {
        auto slug = slugify(text);
        std::replace(slug.begin(), slug.end(), '.', '-');
        return slug.empty() ? std::string(fallback) : slug;
    };
    return part(author, "me") + "." + part(name, "plugin");
}

bool PluginAuthoringBackend::exists(const std::string& id) {
    std::error_code ec;
    return isValidId(id) && fs::exists(PluginManager::instance().getUserPluginsDir() / id, ec);
}

bool PluginAuthoringBackend::isValidId(const std::string& id) {
    // Must match the JSON-schema pattern used by PluginValidator
    // (`^[a-z0-9-]+\.[a-z0-9-]+$`) — exactly one dot separating two
    // kebab-case segments.
    static const std::regex re("^[a-z0-9-]+\\.[a-z0-9-]+$");
    return std::regex_match(id, re);
}

std::vector<std::string> PluginAuthoringBackend::detectPermissions(
    const std::string& luaSource)
{
    static const std::pair<const char*, const char*> kMap[] = {
        {"bbfx.midi",         "midi"},
        {"bbfx.osc",          "osc"},
        {"bbfx.artnet",       "artnet"},
        {"bbfx.textureShare", "texture-share"},
        {"bbfx.gamepad",      "gamepad"},
        {"bbfx.joystick",     "gamepad"},
        {"bbfx.http",         "network"},
        {"bbfx.websocket",    "network"},
        {"bbfx.fs",           "fs"},
        {"bbfx.ui",           "ui"},
        {"bbfx.scene",        "scene"},
        {"bbfx.output",       "scene"},
        {"bbfx.renderTexture", "scene"},
        {"bbfx.assets",       "network"},
        {"frameBuffer.saveToFile", "fs"},
        {"bbfx.models",       "models"},
        {"bbfx.audio",        "audio"},
    };
    std::vector<std::string> out;
    for (auto& kv : kMap) {
        if (luaSource.find(kv.first) != std::string::npos) {
            // Avoid duplicates (e.g. gamepad + joystick both map to "gamepad").
            if (std::find(out.begin(), out.end(), kv.second) == out.end()) {
                out.emplace_back(kv.second);
            }
        }
    }
    return out;
}

namespace {

nlohmann::json buildManifest(const PluginAuthoringBackend::Metadata& meta) {
    using nlohmann::json;
    json j;
    j["id"]           = meta.id;
    j["name"]         = meta.name.empty() ? meta.id : meta.name;
    j["version"]      = meta.version;
    j["type"]         = (meta.category == "Scene" || meta.category == "OutputTemplate")
                          ? meta.category
                          : std::string("Node");
    j["bbfx_version"] = meta.bbfxVersion;
    j["description"]  = meta.description;
    j["category"]     = meta.category;
    j["license"]      = meta.license;
    j["entry"]        = "init.lua";
    json author;
    author["name"] = meta.author.empty() ? std::string("BBFx Studio user") : meta.author;
    j["author"]    = author;
    if (!meta.tags.empty())        j["tags"]        = meta.tags;
    if (!meta.permissions.empty()) j["permissions"] = meta.permissions;
    return j;
}

void writeText(const fs::path& p, const std::string& body) {
    std::ofstream f(p, std::ios::binary);
    f.write(body.data(), static_cast<std::streamsize>(body.size()));
    f.close();
    if (!f) throw std::runtime_error("cannot write " + p.string());
}

} // anonymous

fs::path PluginAuthoringBackend::writePlugin(
    const fs::path& destRoot,
    const Metadata& meta,
    const std::string& initLuaBody,
    const std::vector<std::pair<std::string, std::string>>& extraFiles,
    std::string* error)
{
    std::error_code ignored;
    fs::path draft;
    try {
        if (!isValidId(meta.id))
            throw std::runtime_error("invalid id '" + meta.id + "': two words of lowercase letters, digits or '-', joined by one dot");
        const fs::path pluginDir = destRoot / meta.id;
        const bool taken = fs::exists(pluginDir);
        if (taken && !meta.overwrite) throw std::runtime_error("a plugin named '" + meta.id + "' already exists");

        // Le plugin s'écrit à côté et ne prend sa place qu'une fois complet et valide.
        const fs::path next = destRoot / ("." + meta.id + ".new");
        fs::remove_all(next);
        fs::create_directories(next);
        draft = next;
        writeText(draft / "manifest.json", buildManifest(meta).dump(2) + "\n");
        writeText(draft / "init.lua", initLuaBody.empty() ? std::string("return {}\n") : initLuaBody);
        writeText(draft / "README.md", "# " + (meta.name.empty() ? meta.id : meta.name) + "\n\n" + meta.description + "\n\n"
            + "**Author:** " + meta.author + "\n\n"
            + "**License:** " + meta.license + "\n\n"
            + "Generated by BBFx Studio Plugin Authoring.\n");
        for (const auto& [rel, src] : extraFiles) {
            if (rel.empty() || src.empty()) continue;
            fs::create_directories((draft / rel).parent_path());
            fs::copy_file(src, draft / rel, fs::copy_options::overwrite_existing);
        }
        if (const auto check = PluginValidator::validatePath(draft); !check.ok) {
            std::string why;
            for (const auto& e : check.errors) why += (why.empty() ? "" : "; ") + e;
            throw std::runtime_error(why);
        }

        const fs::path previous = destRoot / ("." + meta.id + ".previous");
        if (taken) {
            fs::remove_all(previous);
            fs::rename(pluginDir, previous);
        }
        try {
            fs::rename(draft, pluginDir);
        } catch (...) {
            if (taken) fs::rename(previous, pluginDir, ignored);
            throw;
        }
        return pluginDir;
    } catch (const std::exception& e) {
        if (!draft.empty()) fs::remove_all(draft, ignored);
        std::cerr << "[PluginAuthoringBackend] " << meta.id << ": " << e.what() << std::endl;
        if (error) *error = e.what();
        return {};
    }
}

fs::path PluginAuthoringBackend::writeForUser(const Metadata& meta, const std::string& init,
                                              const std::vector<std::pair<std::string, std::string>>& extraFiles,
                                              std::string* error) {
    auto& manager = PluginManager::instance();
    const auto dir = writePlugin(manager.getUserPluginsDir(), meta, init, extraFiles, error);
    if (dir.empty()) return dir;
    const auto* known = manager.getPlugin(meta.id);
    if (known && known->state == PluginState::ENABLED) manager.reload(meta.id);
    manager.scanDirectories();
    return dir;
}

namespace {

fs::path install(PluginAuthoringBackend::Metadata meta, const std::string& init, std::string* error) {
    if (std::find(meta.permissions.begin(), meta.permissions.end(), "scene") == meta.permissions.end())
        meta.permissions.emplace_back("scene");   // l'activation change la scène ou ses sorties
    return PluginAuthoringBackend::writeForUser(meta, init, {}, error);
}

std::string restoring(const char* what, const char* name, const nlohmann::json& content, const std::string& call) {
    return std::string("-- ") + what + ", exported by BBFx Studio.\n"
        "local " + name + " = " + luaLiteral(content) + "\n"
        "\n"
        "return {\n"
        "    onEnable = function(ctx)\n"
        "        -- Brought back at launch, on reload or by an undo: the open project stays as it is.\n"
        "        if ctx.restored then return end\n"
        "        " + call + "\n"
        "    end,\n"
        "    capture = " + name + ",\n"
        "}\n";
}

} // namespace

fs::path PluginAuthoringBackend::exportScenePreset(const Metadata& inMeta, const nlohmann::json& scene, std::string* error) {
    Metadata meta = inMeta;
    meta.category = "Scene";
    return install(meta, restoring("Scene preset", "scene", scene, "bbfx.scene.applyPreset(scene)"), error);
}

fs::path PluginAuthoringBackend::exportOutputTemplate(const Metadata& inMeta, const nlohmann::json& outputs, std::string* error) {
    Metadata meta = inMeta;
    meta.category = "OutputTemplate";
    return install(meta, restoring("Output template", "outputs", outputs, "bbfx.output.applyTemplate(outputs)"), error);
}

fs::path PluginAuthoringBackend::exportSubgraph(const Metadata& inMeta, const nlohmann::json& subgraph, std::string* error) {
    Metadata meta = inMeta;
    if (meta.category.empty() || meta.category == "Node") meta.category = "Custom";
    return install(meta, restoring("Node subgraph", "graph", subgraph, "bbfx.scene.applyPreset(graph, { add = true })"), error);
}

} // namespace bbfx
