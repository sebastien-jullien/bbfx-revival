#include "AssistantHooks.h"
#include "MarkdownRenderer.h"
#include "SettingsManager.h"
#include "StudioApp.h"
#include "assistant/Assistant.h"
#include "assistant/Programs.h"
#include "commands/CommandManager.h"
#include "../bindings/LuaJson.h"
#include "../core/UserPaths.h"
#include "../network/HttpStream.h"
#include "../network/Secret.h"

#include <sol/sol.hpp>

namespace bbfx {

using namespace assistant;

static const char* placeName(const std::string& group) {
    switch (CommandManager::instance().placeOf(group)) {
        case CommandManager::Place::Top: return "top";
        case CommandManager::Place::Below: return "below";
        case CommandManager::Place::Nowhere: break;
    }
    return "nowhere";
}

static sol::table shown(sol::state_view lua, const Assistant& from) {
    static constexpr const char* kKinds[] = {"text", "tool", "card", "note"};
    static constexpr const char* kStates[] = {"good", "bad", "running"};
    const auto& conversation = from.conversation();
    auto messages = lua.create_table();
    for (const auto& one : conversation.messages) {
        auto pieces = lua.create_table();
        for (const auto& piece : one.pieces)
            pieces.add(lua.create_table_with("kind", kKinds[static_cast<int>(piece.kind)], "text", piece.text, "tool", piece.name, "detail", piece.detail, "state", kStates[static_cast<int>(piece.state)]));
        messages.add(lua.create_table_with("mine", one.mine, "text", one.text(), "trouble", one.trouble, "quota", one.quota, "provider", one.provider, "group", one.group, "undo", placeName(one.group),
                                           "sent", one.sent, "received", one.received, "pieces", pieces));
    }
    auto out = lua.create_table_with("ready", from.isReady(), "answering", from.isAnswering(), "elapsed", from.elapsed(), "id", conversation.id, "title", conversation.title, "messages", messages,
                                     "asked", from.lastSent(), "other", from.otherProvider(), "situation", static_cast<int>(from.situation()));
    out["waiting"] = sol::as_table(std::vector<std::string>(from.waiting().begin(), from.waiting().end()));
    out["heard"] = sol::as_table(from.trialHeard);
    out["starters"] = sol::as_table(from.starters());
    if (const auto& check = from.checking()) {
        auto steps = lua.create_table();
        for (const auto& step : check->steps)
            steps.add(lua.create_table_with("state", step.state == Check::State::Good ? "good" : step.state == Check::State::Warning ? "warning" : "bad", "text", step.text));
        out["checking"] = lua.create_table_with("over", check->over, "passed", check->passed, "steps", steps, "provider", check->provider);
    }
    return out;
}

void installAssistantHooks(sol::table& dbg, StudioApp* app) {
    sol::state_view lua(dbg.lua_state());
    auto to = dbg.create_named("assistant");
    to["state"] = [app](sol::this_state state) { return shown(state, app->getAssistant()); };
    // Une réponse écrite d'avance : { { say = "…" }, { tool = "state", args = {} }, { wait = 10 }, { fail = "…" } }.
    to["play"] = [app](const sol::table& steps) {
        std::deque<TrialStep> all;
        for (std::size_t i = 1; i <= steps.size(); ++i) {
            const sol::table one = steps[i];
            TrialStep step;
            if (const auto text = one.get<sol::optional<std::string>>("say")) step = {TrialStep::Kind::Say, *text, {}, 0};
            else if (const auto name = one.get<sol::optional<std::string>>("tool")) {
                step = {TrialStep::Kind::Tool, *name, nlohmann::json::object(), 0};
                if (const sol::object args = one["args"]; args.get_type() == sol::type::table)
                    if (auto read = luaToJson(args); !read.empty()) step.args = std::move(read);
            } else if (const auto why = one.get<sol::optional<std::string>>("fail")) step = {TrialStep::Kind::Fail, *why, {}, 0};
            else step = {TrialStep::Kind::Wait, {}, {}, one.get_or("wait", 1)};
            all.push_back(std::move(step));
        }
        app->getAssistant().trial.push_back(std::move(all));
    };
    to["ask"] = [app](const std::string& text) { app->getAssistant().ask(text); };
    to["stop"] = [app] { app->getAssistant().stop(); };
    to["new"] = [app] { app->getAssistant().startNew(); };
    to["open"] = [app](const std::string& id) { return app->getAssistant().open(id); };
    to["rename"] = [app](const std::string& id, const std::string& title) { app->getAssistant().rename(id, title); };
    to["pin"] = [app](const std::string& id, bool on) { app->getAssistant().pin(id, on); };
    to["remove"] = [app](const std::string& id) { app->getAssistant().remove(id); };
    to["save"] = [app](const std::string& id) { return app->getAssistant().save(id).string(); };
    to["undo"] = [app](const std::string& group) { app->getAssistant().undo(group); };
    to["continue_with"] = [app](const std::string& provider) { app->getAssistant().continueWith(provider); };
    to["list"] = [app](sol::optional<std::string> asked, sol::this_state state) {
        auto out = sol::state_view(state).create_table();
        for (const auto& line : app->getAssistant().conversations().list(asked.value_or("")))
            out.add(sol::state_view(state).create_table_with("id", line.id, "title", line.title, "changed", line.changed, "pinned", line.pinned));
        return out;
    };
    to["check"] = [app](const std::string& provider, sol::optional<sol::table> with) {
        AssistantChoice choice;
        std::string address;
        std::optional<std::string> key;
        if (with) {
            if (const auto given = with->get<sol::optional<std::string>>("key")) key = *given;
            choice.program = with->get_or("program", std::string());
            choice.model = with->get_or("model", std::string());
            choice.effort = with->get_or("effort", std::string());
            address = with->get_or("address", std::string());
        }
        app->getAssistant().check(provider, choice, address, key);
    };
    to["find"] = [](const std::string& provider) { return assistant::findProgram(provider, {}).string(); };      // cherche, ne lance rien
    to["forget_check"] = [app] { app->getAssistant().forgetCheck(); };
    // Ce que la mise en forme fait d'une ligne : « texte », « texte<adresse> » ou « _texte_ » pour chaque bout ; puis les cases d'un tableau.
    to["pieces"] = [](const std::string& line) {
        std::vector<std::string> out;
        for (const auto& one : MarkdownRenderer::pieces(line)) {
            const std::string text = one.italic ? "_" + one.text + "_" : one.text;
            out.push_back(one.url.empty() ? text : text + "<" + one.url + ">");
        }
        return sol::as_table(out);
    };
    to["cells"] = [](const std::string& line) { return sol::as_table(MarkdownRenderer::cellsOf(line)); };
    to["show"] = [app](bool on) { app->showAssistant(on); };
    to["is_shown"] = [app] { return app->isAssistantShown(); };
    to["show_list"] = [app](bool on) { app->getAssistantPanel().showList(on); };
    to["show_settings"] = [app] { app->getAssistantPanel().openSettings(); };
    to["write"] = [app](const std::string& text) { app->getAssistantPanel().write(text); };
    to["configuration"] = [app] { return app->getAssistantSetUp().configuration(); };
    to["catalogue"] = [] {
        std::vector<std::string> names;
        for (const auto& tool : tools()) names.push_back(tool.name);
        return sol::as_table(names);
    };
    to["has_page"] = [app](const std::string& page) { return app->getDocumentationPanel().show(page); };
    to["decode"] = [](const std::string& text, sol::this_state state) { return jsonToLua(state, nlohmann::json::parse(text, nullptr, false)); };
    to["encode"] = [](const sol::object& value) { return luaToJson(value).dump(); };
    to["settings_file"] = [] { return UserPaths::settingsFile("settings.json").string(); };
    to["safe_address"] = [](const std::string& url) { return isSafeAddress(url); };
    // Les modèles qu'un fournisseur propose sur ce PC, tels que les réglages les montrent.
    to["models"] = [](const std::string& provider, sol::this_state state) {
        auto out = sol::state_view(state).create_table();
        for (const auto& one : modelsOf(provider).all) out.add(sol::state_view(state).create_table_with("id", one.id, "name", one.name, "current", one.current, "efforts", sol::as_table(one.efforts)));
        return out;
    };
    // Attente la plus longue d'une réponse courte de Claude Code ou de Codex ; sans nombre, une minute.
    to["patience"] = [](sol::optional<double> seconds) { assistant::waitForPrograms(std::chrono::milliseconds(static_cast<int>(seconds.value_or(60.0) * 1000.0))); };
    // Les réglages, comme les enregistre la fenêtre Settings. `program`, `model`… valent pour le fournisseur nommé.
    to["settings"] = [app](const sol::table& wanted) {
        auto all = SettingsManager::instance().get();
        auto& mine = all.assistant;
        mine.enabled = wanted.get_or("enabled", mine.enabled);
        mine.otherPrograms = wanted.get_or("other_programs", mine.otherPrograms);
        mine.asksWhilePlaying = wanted.get_or("asks_while_playing", mine.asksWhilePlaying);
        mine.warned = wanted.get_or("warned", mine.warned);
        mine.minutes = wanted.get_or("minutes", mine.minutes);
        mine.calls = wanted.get_or("calls", mine.calls);
        mine.provider = wanted.get_or("provider", mine.provider);
        mine.address = wanted.get_or("address", mine.address);
        if (const auto key = wanted.get<sol::optional<std::string>>("key")) {
            mine.key = key->empty() ? std::string() : secret::lock(*key);
            app->getAssistant().serviceKey = *key;
        }
        if (const auto name = wanted.get<sol::optional<std::string>>("choice")) {
            auto& choice = mine.choices[*name];
            choice.program = wanted.get_or("program", choice.program);
            choice.model = wanted.get_or("model", choice.model);
            choice.effort = wanted.get_or("effort", choice.effort);
            choice.checked = wanted.get_or("checked", choice.checked);
        }
        SettingsManager::instance().set(all);
        SettingsManager::instance().save();
        app->applySettings();
    };
}

} // namespace bbfx
