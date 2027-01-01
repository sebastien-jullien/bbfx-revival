#include "Programs.h"
#include "../../core/Language.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <map>
#include <mutex>
#include <sstream>
#include <stdexcept>

namespace bbfx::assistant {

namespace fs = std::filesystem;
using namespace std::chrono_literals;
using nlohmann::json;

// Une clé d'API dans l'environnement ferait payer à l'usage ce que l'abonnement couvre.
static const std::vector<std::string> kKeys = {"OPENAI_API_KEY", "ANTHROPIC_API_KEY", "CODEX_API_KEY", "ANTHROPIC_AUTH_TOKEN"};

#ifdef _WIN32
static constexpr const char* kSuffix = ".exe";
static constexpr const char* kHome = "USERPROFILE";
static constexpr const char* kNpmPackage = "codex-win32-x64";
static constexpr const char* kNpmTarget = "x86_64-pc-windows-msvc";
static constexpr const char* kExtensionTarget = "windows-x86_64";
#else
static constexpr const char* kSuffix = "";
static constexpr const char* kHome = "HOME";
static constexpr const char* kNpmPackage = "codex-linux-x64";
static constexpr const char* kNpmTarget = "x86_64-unknown-linux-musl";
static constexpr const char* kExtensionTarget = "linux-x86_64";
#endif

static fs::path folderFrom(const char* variable) {
    const char* value = std::getenv(variable);
    return value && *value ? fs::path(value) : fs::path();
}

static std::string lowered(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

static json readJson(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    return in ? json::parse(in, nullptr, false) : json(json::value_t::discarded);
}

/// Un texte de cet objet, ou rien.
static std::string word(const json& from, const char* name) {
    const auto at = from.is_object() ? from.find(name) : from.end();
    return from.is_object() && at != from.end() && at->is_string() ? at->get<std::string>() : std::string();
}

// ── Où ils sont ──

/// La racine du paquet npm de Codex, que son lanceur transmet au vrai programme.
static fs::path npmRootOf(const fs::path& program) {
    for (auto one = program; one.has_relative_path(); one = one.parent_path())
        if (one.filename() == "codex" && one.parent_path().filename() == "@openai") return one;
    return {};
}

static ChildProgram::Launch plainLaunch(const fs::path& program, std::vector<std::string> args) {
    ChildProgram::Launch launch;
    launch.program = program;
    launch.args = std::move(args);
    launch.without = kKeys;
    if (const auto root = npmRootOf(program); !root.empty()) launch.set = {{"CODEX_MANAGED_BY_NPM", "1"}, {"CODEX_MANAGED_PACKAGE_ROOT", root.string()}};
    return launch;
}

/// Reconnu par `explained`, qui le dit dans la langue de l'interface.
static constexpr const char* kSilent = "the program gave no answer in time";

static std::atomic<int> sPatience{60000};       // en millisecondes : un PC surchargé met parfois vingt secondes à le lancer
void waitForPrograms(std::chrono::milliseconds patience) { sPatience = static_cast<int>(patience.count()); }

/// Tout ce qu'il écrit en réponse à une question courte. Un silence n'est pas une réponse : il se dit à part.
static std::string said(const fs::path& program, std::vector<std::string> args) {
    const auto result = ChildProgram::run(plainLaunch(program, std::move(args)), std::chrono::milliseconds(sPatience));
    if (result.late) throw std::runtime_error(kSilent);
    return result.out + result.messages;
}

std::string versionOf(const fs::path& program) {
    // Gardée tant que le fichier ne change pas : la poser à chaque question coûterait une demi-seconde.
    static std::mutex sLock;
    static std::map<fs::path, std::pair<fs::file_time_type, std::string>> sKnown;
    std::error_code ec;
    const auto written = fs::last_write_time(program, ec);
    if (ec) return {};
    {
        std::lock_guard lock(sLock);
        if (const auto known = sKnown.find(program); known != sKnown.end() && known->second.first == written) return known->second.second;
    }
    std::string version, answer;
    try { answer = said(program, {"--version"}); }
    catch (const std::exception&) { return {}; }
    std::istringstream words(answer);
    for (std::string one; version.empty() && words >> one;) {
        while (!one.empty() && (one.back() == ',' || one.back() == ')')) one.pop_back();
        if (!one.empty() && one.front() == '(') one.erase(0, 1);
        if (!one.empty() && std::isdigit(static_cast<unsigned char>(one.front())) && std::count(one.begin(), one.end(), '.') >= 2) version = one;
    }
    std::lock_guard lock(sLock);
    if (!version.empty()) sKnown[program] = {written, version};
    return version;
}

int compareVersions(const std::string& a, const std::string& b) {
    if (a.empty() || b.empty()) return a.empty() == b.empty() ? 0 : a.empty() ? -1 : 1;
    const auto parts = [](const std::string& text) {
        std::vector<std::string> out;
        std::istringstream in(text);
        for (std::string one; std::getline(in, one, '.');) out.push_back(one);
        return out;
    };
    const auto number = [](const std::string& text) { return !text.empty() && std::all_of(text.begin(), text.end(), [](unsigned char c) { return std::isdigit(c); }); };
    const auto compare = [&](const std::string& x, const std::string& y) {
        if (number(x) && number(y)) { const auto p = std::stoll(x), q = std::stoll(y); return p < q ? -1 : p > q ? 1 : 0; }
        if (number(x) != number(y)) return number(x) ? -1 : 1;
        return x < y ? -1 : x > y ? 1 : 0;
    };
    const auto cut = [](const std::string& text) { const auto dash = text.find('-'); return std::pair{text.substr(0, dash), dash == std::string::npos ? std::string() : text.substr(dash + 1)}; };
    const auto [coreA, trialA] = cut(a);
    const auto [coreB, trialB] = cut(b);
    auto x = parts(coreA), y = parts(coreB);
    x.resize(std::max(x.size(), y.size()), "0");
    y.resize(x.size(), "0");
    for (std::size_t i = 0; i < x.size(); ++i)
        if (const int c = compare(x[i], y[i])) return c;
    if (trialA.empty() || trialB.empty()) return trialA.empty() == trialB.empty() ? 0 : trialA.empty() ? 1 : -1;
    x = parts(trialA), y = parts(trialB);
    for (std::size_t i = 0; i < std::min(x.size(), y.size()); ++i)
        if (const int c = compare(x[i], y[i])) return c;
    return x.size() < y.size() ? -1 : x.size() > y.size() ? 1 : 0;
}

/// Les programmes Codex de ce PC : celui du système, celui que lance npm, ceux de l'application et de VS Code.
static std::vector<fs::path> codexPrograms() {
    std::vector<fs::path> found;
    std::error_code ec;
    const std::string name = std::string("codex") + kSuffix;
    const auto add = [&](const fs::path& one) {
        if (!one.empty() && fs::is_regular_file(one, ec) && std::find(found.begin(), found.end(), one) == found.end()) found.push_back(one);
    };
    add(ChildProgram::find(name));
#ifdef _WIN32
    if (const auto launcher = ChildProgram::find("codex.cmd"); !launcher.empty()) {
        const auto package = launcher.parent_path() / "node_modules" / "@openai" / "codex";
        for (const auto& base : {package / "node_modules" / "@openai" / kNpmPackage, package.parent_path() / kNpmPackage, package}) add(base / "vendor" / kNpmTarget / "bin" / name);
    }
    if (const auto local = folderFrom("LOCALAPPDATA"); !local.empty())
        for (const auto& entry : fs::directory_iterator(local / "OpenAI" / "Codex" / "bin", ec)) add(entry.path() / name);
#endif
    if (const auto home = folderFrom(kHome); !home.empty())
        for (const auto& entry : fs::directory_iterator(home / ".vscode" / "extensions", ec))
            if (entry.path().filename().string().starts_with("openai.chatgpt-")) add(entry.path() / "bin" / kExtensionTarget / name);
    return found;
}

fs::path findProgram(const std::string& provider, const std::string& chosen) {
    if (!chosen.empty()) return fs::path(chosen);
    std::error_code ec;
    if (provider == kClaude) {
        if (const auto one = ChildProgram::find(std::string("claude") + kSuffix); !one.empty()) return one;
#ifdef _WIN32
        // Installé par npm, le PATH ne donne que des lanceurs : le programme est dans son paquet.
        if (const auto launcher = ChildProgram::find("claude.cmd"); !launcher.empty())
            if (const auto packed = launcher.parent_path() / "node_modules" / "@anthropic-ai" / "claude-code" / "bin" / "claude.exe"; fs::is_regular_file(packed, ec)) return packed;
#endif
        const auto own = folderFrom(kHome) / ".local" / "bin" / (std::string("claude") + kSuffix);
        return fs::is_regular_file(own, ec) ? own : fs::path();
    }
    if (provider != kCodex) return {};
    // Ses derniers modèles demandent une version récente, et chacune de ces copies se met à jour à son rythme.
    fs::path best;
    std::string version;
    for (const auto& one : codexPrograms())
        if (const auto own = versionOf(one); best.empty() || compareVersions(own, version) > 0) best = one, version = own;
    return best;
}

// ── Les lancer ──

// Celles qui lui donneraient d'autres outils que les nôtres. Une fonction qu'il ne connaît pas le ferait échouer :
// on ne coupe que celles de sa liste.
static constexpr std::array kFeatures = {
    "shell_tool", "unified_exec", "unified_exec_tty", "apps", "plugins", "remote_plugin", "browser_use", "browser_use_external", "browser_use_full_cdp_access",
    "computer_use", "image_generation", "multi_agent", "multi_agent_v2", "view_image", "tool_suggest", "skill_search", "skill_mcp_dependency_install",
    "in_app_browser", "memories", "goals", "sleep_tool", "hooks", "web_search_request", "web_search_cached", "realtime_conversation", "workspace_dependencies"};

/// Reconnu par `explained`, qui le dit dans la langue de l'interface.
static constexpr const char* kUnsafe = "BBFx did not start Codex: its own tools cannot be switched off";

std::vector<std::string> featuresToCut(const std::string& list) {
    std::set<std::string> known;
    std::istringstream lines(list);
    for (std::string line; std::getline(lines, line);) {
        std::istringstream in(line);
        const std::vector<std::string> words{std::istream_iterator<std::string>(in), {}};
        const auto has = [&](const char* one) { return std::find(words.begin(), words.end(), one) != words.end(); };
        // Une fonction retirée ne se coupe plus ; une fonction en fin de vie ne se coupe que si elle sert encore.
        if (!words.empty() && !has("removed") && !(has("deprecated") && words.back() != "true")) known.insert(words.front());
    }
    if (!known.contains("shell_tool")) throw std::runtime_error(kUnsafe);
    std::vector<std::string> cut;
    for (const char* one : kFeatures)
        if (known.contains(one)) cut.push_back(one);
    return cut;
}

/// Un texte écrit dans un réglage de Codex (TOML).
static std::string toml(const std::string& text) {
    if (text.find('\'') == std::string::npos) return "'" + text + "'";
    std::string out = "\"";
    for (const char c : text) {
        if (c == '\\' || c == '"') out += '\\';
        out += c;
    }
    return out + '"';
}

static void write(const fs::path& file, const std::string& text) {
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    if (!(out << text)) throw std::runtime_error(trWith("This file cannot be written: {}", file.string()));
}

ChildProgram::Launch commandFor(const std::string& provider, const fs::path& program, const Question& question) {
    fs::create_directories(question.workspace);
    auto launch = plainLaunch(program, {});
    launch.folder = question.workspace;
    launch.input = question.text;
    const std::vector<std::string> bridge = {"--channel", question.channel.string(), "--docs", question.docs.string(), "--conversation", question.conversation};
    auto& args = launch.args;
    if (provider == kClaude) {
        const auto guide = question.workspace / "guide.md", servers = question.workspace / "mcp.json";
        write(guide, question.guide);
        write(servers, json{{"mcpServers", {{"bbfx", {{"type", "stdio"}, {"command", question.bridge.string()}, {"args", bridge}}}}}}.dump(2));
        args = {"-p", "--output-format", "stream-json", "--verbose", "--include-partial-messages", "--mcp-config", servers.string(), "--strict-mcp-config",
                "--tools", "", "--allowedTools", "mcp__bbfx", "--setting-sources", "", "--disable-slash-commands", "--system-prompt-file", guide.string()};
        if (!question.model.empty()) args.insert(args.end(), {"--model", question.model});
        if (!question.effort.empty()) args.insert(args.end(), {"--effort", question.effort});
        if (!question.session.empty()) args.insert(args.end(), {"--resume", question.session});
        // Une carte attend l'utilisateur jusqu'à dix minutes : l'outil doit patienter.
        launch.set.insert(launch.set.end(), {{"MCP_TOOL_TIMEOUT", "900000"}, {"MCP_TIMEOUT", "60000"}});
        return launch;
    }
    // Codex lit ses consignes dans ce fichier, à la racine de son dossier de travail.
    write(question.workspace / "AGENTS.md", question.guide);
    args = {"exec", "--json", "--skip-git-repo-check", "--ignore-user-config", "-s", "read-only", "-C", question.workspace.string()};
    for (const auto& one : featuresToCut(said(program, {"features", "list"}))) args.insert(args.end(), {"--disable", one});
    const auto set = [&args](const std::string& name, const std::string& value) { args.insert(args.end(), {"-c", name + "=" + value}); };
    set("approval_policy", toml("never"));
    set("web_search", toml("disabled"));
    set("agents.enabled", "false");
    std::string list;
    for (const auto& one : bridge) list += (list.empty() ? "" : ",") + toml(one);
    set("mcp_servers.bbfx.command", toml(question.bridge.string()));
    set("mcp_servers.bbfx.args", "[" + list + "]");
    set("mcp_servers.bbfx.tool_timeout_sec", "900");
    set("mcp_servers.bbfx.startup_timeout_sec", "60");
    set("mcp_servers.bbfx.default_tools_approval_mode", toml("approve"));
    if (!question.model.empty()) args.insert(args.end(), {"-m", question.model});
    if (!question.effort.empty()) set("model_reasoning_effort", toml(question.effort));
    if (!question.session.empty()) args.insert(args.end(), {"resume", question.session});
    args.push_back("-");
    return launch;
}

// ── Les modèles qu'ils proposent ──

static constexpr std::array kEfforts = {"minimal", "low", "medium", "high", "xhigh", "max"};

static bool isEffort(const std::string& text) { return std::find(kEfforts.begin(), kEfforts.end(), text) != kEfforts.end(); }

std::string effortName(const std::string& effort) {
    return effort == "minimal" ? tr("minimal") : effort == "low" ? tr("low") : effort == "medium" ? tr("medium") : effort == "high" ? tr("high")
         : effort == "xhigh" ? tr("very high") : effort == "max" ? tr("highest") : effort.c_str();
}

const Model* Models::find(const std::string& id) const {
    const auto at = std::find_if(all.begin(), all.end(), [&](const Model& one) { return one.id == id; });
    return at == all.end() ? nullptr : &*at;
}

static Models codexModels() {
    Models models;
    auto folder = folderFrom("CODEX_HOME");
    if (folder.empty()) folder = folderFrom(kHome) / ".codex";
    std::ifstream config(folder / "config.toml");
    for (std::string line; std::getline(config, line) && !line.starts_with('[');) {
        const auto equal = line.find('=');
        if (equal == std::string::npos) continue;
        const auto trimmed = [](std::string text) {
            const auto edge = [](unsigned char c) { return std::isspace(c) || c == '"' || c == '\''; };
            while (!text.empty() && edge(static_cast<unsigned char>(text.back()))) text.pop_back();
            while (!text.empty() && edge(static_cast<unsigned char>(text.front()))) text.erase(0, 1);
            return text;
        };
        const auto name = trimmed(line.substr(0, equal)), value = trimmed(line.substr(equal + 1));
        if (name == "model") models.chosenModel = value;
        else if (name == "model_reasoning_effort") models.chosenEffort = value;
    }
    const auto known = readJson(folder / "models_cache.json");
    if (!known.is_object() || !known.contains("models")) return models;
    std::vector<std::pair<int, Model>> ranked;
    for (const auto& one : known["models"]) {
        const auto shown = word(one, "visibility");
        if ((!shown.empty() && shown != "list") || word(one, "slug").empty()) continue;
        Model model{word(one, "slug"), word(one, "display_name"), true, {}, word(one, "default_reasoning_level")};
        if (model.name.empty()) model.name = model.id;
        const auto about = lowered(word(one, "description"));
        model.current = !about.starts_with("older") && !about.starts_with("previous");
        for (const auto& level : one.value("supported_reasoning_levels", json::array()))
            if (const auto effort = word(level, "effort"); isEffort(effort)) model.efforts.push_back(effort);
        ranked.emplace_back(one.value("priority", 99), std::move(model));
    }
    std::stable_sort(ranked.begin(), ranked.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (auto& [rank, model] : ranked) models.all.push_back(std::move(model));
    return models;
}

static Models claudeModels() {
    Models models;
    auto folder = folderFrom("CLAUDE_CONFIG_DIR");
    if (folder.empty()) folder = folderFrom(kHome) / ".claude";
    // Le dernier catalogue écrit par l'outil en ligne de commande.
    json latest;
    long long when = -1;
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator(folder / "cache" / "model-catalog", ec))
        if (entry.path().filename().string().ends_with("-cc.json"))
            if (auto one = readJson(entry.path()); one.is_object())
                if (const auto at = one.value("fetchedAt", 0ll); at > when) when = at, latest = std::move(one);
    if (when < 0) return models;
    const json config = latest.value("/catalog/config"_json_pointer, json::object());
    for (const auto& one : config.value("models", json::array())) {
        if (word(one, "id").empty()) continue;
        Model model{word(one, "id"), word(one, "name"), word(one, "section") == "main", {}, one.value("/runtime/default_effort"_json_pointer, "")};
        if (model.name.empty()) model.name = model.id;
        for (const auto& level : one.value("/thinking/effort_options"_json_pointer, json::array()))
            if (const auto effort = word(level, "id"); isEffort(effort)) model.efforts.push_back(effort);
        models.all.push_back(std::move(model));
    }
    // Sa configuration garde un surnom (« opus ») : le catalogue dit quel modèle il désigne.
    const auto own = word(readJson(folder / "settings.json"), "model");
    const auto alias = own.substr(0, own.find('['));
    if (!alias.empty()) {
        const auto& targets = config.value("provider_alias_targets", json::object());
        const auto real = targets.contains(alias) ? word(targets[alias], "default") : std::string();
        models.chosenModel = real.empty() ? alias : real;
    }
    return models;
}

Models modelsOf(const std::string& provider) {
    try { return provider == kCodex ? codexModels() : provider == kClaude ? claudeModels() : Models(); }
    catch (const json::exception&) { return {}; }       // un catalogue d'une forme nouvelle : le programme choisit seul
}

std::pair<std::string, std::string> wantedModel(const std::string& provider, const Models& models, const std::string& model, const std::string& effort) {
    const auto wanted = model.empty() ? models.chosenModel : model;
    // L'effort de sa configuration va avec le modèle de sa configuration.
    auto how = !effort.empty() ? effort : provider == kCodex && model.empty() ? models.chosenEffort : std::string();
    const auto* known = models.find(wanted);
    if (!isEffort(how) || (known && std::find(known->efforts.begin(), known->efforts.end(), how) == known->efforts.end())) how.clear();
    return {wanted, how};
}

// ── Vérifier ──

/// À quel compte il est connecté, et si Codex se laisse retirer ses outils. Lève une erreur s'il ne répond pas.
static void checkAccount(const std::string& provider, const fs::path& program, std::vector<Check>& steps) {
    using State = Check::State;
    if (provider == kCodex) {
        const auto status = said(program, {"login", "status"});
        if (status.find("ChatGPT") != std::string::npos) steps.push_back({State::Good, tr("Signed in with your ChatGPT subscription")});
        else if (lowered(status).find("api key") != std::string::npos) steps.push_back({State::Warning, tr("Signed in with an API key: each answer is billed. For the subscription, run \"codex login\" in a terminal.")});
        else steps.push_back({State::Bad, tr("Not signed in: run \"codex login\" in a terminal.")});
        featuresToCut(said(program, {"features", "list"}));
        return;
    }
    const auto status = said(program, {"auth", "status"});
    const auto from = status.find('{');
    const auto state = from == std::string::npos ? json() : json::parse(status.substr(from, status.rfind('}') - from + 1), nullptr, false);
    if (!state.is_object() || !state.value("loggedIn", false)) steps.push_back({State::Bad, tr("Not signed in: run \"claude\" in a terminal, then type /login.")});
    else if (word(state, "authMethod") == "claude.ai") steps.push_back({State::Good, tr("Signed in with your claude.ai subscription")});
    else steps.push_back({State::Warning, tr("Signed in without a subscription: each answer may be billed.")});
}

std::vector<Check> checkProgram(const std::string& provider, const std::string& chosen) {
    using State = Check::State;
    std::vector<Check> steps;
    if (provider == kService) return steps;                 // rien à lancer : la question d'essai dit tout
    const auto name = providerName(provider);
    const auto program = findProgram(provider, chosen);
    std::error_code ec;
    if (program.empty() || !fs::is_regular_file(program, ec)) {
        steps.push_back({State::Bad, program.empty() ? trWith("{} is not installed on this PC.", name) : trWith("There is no program here: {}", program.string())});
        return steps;
    }
    const auto version = versionOf(program);
    if (version.empty()) {
        steps.push_back({State::Bad, trWith("{} does not answer: {}", name, program.string())});
        return steps;
    }
    steps.push_back({State::Good, name + " " + version + "\n" + program.string()});
    try { checkAccount(provider, program, steps); }
    catch (const std::exception& e) { steps.push_back({State::Bad, explained(provider, e.what()).text}); }
    return steps;
}

} // namespace bbfx::assistant
