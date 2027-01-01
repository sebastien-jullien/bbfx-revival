#include "ConsolePanel.h"
#include "../../core/Language.h"
#include "../Debugger.h"
#include "../NodeTypeRegistry.h"
#include "../ResourceEnumerator.h"
#include "../../core/Animator.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <imgui.h>
#include <imgui_internal.h>
#include <regex>
#include <sstream>
#include "../../core/UserPaths.h"
#include "../../core/Version.h"

namespace bbfx {

ConsolePanel::ConsolePanel(sol::state& lua) : mLua(lua) {
    addLog(std::string("BBFx Studio Console v") + kVersionString + " - Lua REPL");
    addLog("Type Lua expressions. Tab=complete, Up/Down=history, [M]=multi-line block.");
    loadPersistentHistory();

    // Register global console commands in Lua
    mLua.set_function("graph", [this]() {
        auto* animator = Animator::instance();
        if (!animator) { addLog("Animator not initialized"); return; }
        addLog("--- DAG Graph ---");
        for (auto& name : animator->getRegisteredNodeNames()) {
            auto* node = animator->getRegisteredNode(name);
            if (!node) continue;
            std::string line = "  " + name + " (" + node->getTypeName() + ")";
            auto& ins = node->getInputs();
            auto& outs = node->getOutputs();
            if (!ins.empty()) {
                line += "  in:";
                for (auto& [pn, p] : ins) line += " " + pn + "=" + std::to_string(p->getValue());
            }
            if (!outs.empty()) {
                line += "  out:";
                for (auto& [pn, p] : outs) line += " " + pn + "=" + std::to_string(p->getValue());
            }
            addLog(line);
        }
        auto links = animator->getLinks();
        addLog("--- Links (" + std::to_string(links.size()) + ") ---");
        for (auto& lk : links) {
            addLog("  " + lk.fromNode + "." + lk.fromPort + " -> " + lk.toNode + "." + lk.toPort);
        }
    });

    mLua.set_function("ports", [this](const std::string& nodeName) {
        auto* animator = Animator::instance();
        if (!animator) return;
        auto* node = animator->getRegisteredNode(nodeName);
        if (!node) { addLog("Node '" + nodeName + "' not found"); return; }
        addLog("--- " + nodeName + " (" + node->getTypeName() + ") ---");
        addLog("Inputs:");
        for (auto& [name, port] : node->getInputs())
            addLog("  " + name + " = " + std::to_string(port->getValue()));
        addLog("Outputs:");
        for (auto& [name, port] : node->getOutputs())
            addLog("  " + name + " = " + std::to_string(port->getValue()));
    });

    mLua.set_function("set", [this](const std::string& nodeName, const std::string& portName, float value) {
        auto* animator = Animator::instance();
        if (!animator) return;
        auto* node = animator->getRegisteredNode(nodeName);
        if (!node) { addLog("Node '" + nodeName + "' not found"); return; }
        auto& inputs = node->getInputs();
        auto it = inputs.find(portName);
        if (it != inputs.end()) {
            it->second->setValue(value);
            addLog(nodeName + "." + portName + " = " + std::to_string(value));
        } else {
            addLog("Port '" + portName + "' not found on '" + nodeName + "'");
        }
    });

    mLua.set_function("help", [this]() {
        addLog("--- BBFx Studio Console ---");
        addLog("  graph()                    List all nodes and links");
        addLog("  ports(\"nodeName\")          Show ports of a node");
        addLog("  set(\"node\", \"port\", val)   Set a port value");
        addLog("  help()                     Show this help");
        addLog("  Any Lua expression         Evaluated and result shown");
    });
}

/// Maj+Entrée vient d'être frappé.
static bool isRunKey() { return ImGui::GetIO().KeyShift && (ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter)); }

void ConsolePanel::render() {
    ImGui::SetNextWindowSizeConstraints({300, 200}, {2000, 1000});
    if (!ImGui::Begin(trLabel("Console"))) {
        ImGui::End();
        return;
    }

    // Mode toggle (single-line / multi-line)
    ImGui::Checkbox(trLabel("Multi-line"), &mMultiMode);
    ImGui::SameLine();

    // Copy button + Clear button in toolbar
    if (ImGui::SmallButton(trLabel("Copy All"))) {
        std::string all;
        for (auto& line : mOutput) { all += line + "\n"; }
        ImGui::SetClipboardText(all.c_str());
    }
    ImGui::SameLine();
    if (ImGui::SmallButton(trLabel("Clear"))) {
        mOutput.clear();
    }
    ImGui::Separator();

    // Output area
    constexpr float kBlockHeight = 100.0f;  // saisie de plusieurs lignes
    const float spacing = ImGui::GetStyle().ItemSpacing.y;
    float footerHeight = ImGui::GetStyle().SeparatorSize + 2.0f * spacing + ImGui::GetFrameHeight();
    if (mMultiMode) footerHeight += kBlockHeight + spacing;
    ImGui::BeginChild("##console_output", ImVec2(0, -footerHeight), true);
    for (auto& line : mOutput) {
        bool isError = line.find("error") != std::string::npos ||
                       line.find("Error") != std::string::npos;
        if (isError) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 0.3f, 0.3f, 1));
        ImGui::TextWrapped("%s", line.c_str());
        if (isError) ImGui::PopStyleColor();
    }
    if (mScrollToBottom) {
        ImGui::SetScrollHereY(1.0f);
        mScrollToBottom = false;
    }
    ImGui::EndChild();

    // ── Input area ───────────────────────────────────────────────────────
    ImGui::Separator();
    bool reclaim = false;

    if (mMultiMode) {
        // Multi-line REPL (do...end blocks etc.)
        // Maj+Entrée lance le bloc, depuis ce champ seulement, sans y ajouter de ligne.
        const auto filter = [](ImGuiInputTextCallbackData* data) { return data->EventChar == '\n' && isRunKey() ? 1 : 0; };
        ImGui::InputTextMultiline("##console_input_multi", mMultiBuf, sizeof(mMultiBuf), ImVec2(-1, kBlockHeight),
                                  ImGuiInputTextFlags_CallbackCharFilter, filter);
        const bool asked = ImGui::IsItemActive() && isRunKey();
        if (ImGui::Button(trLabel("Execute")) || asked) {
            std::string cmd(mMultiBuf);
            // Trim trailing whitespace
            while (!cmd.empty() && (cmd.back() == '\n' || cmd.back() == ' ' || cmd.back() == '\t')) {
                cmd.pop_back();
            }
            if (!cmd.empty()) {
                addLog("bbfx> " + cmd);
                executeCommand(cmd);
                mInputHistory.push_back(cmd);
                if (mInputHistory.size() > kMaxHistory) mInputHistory.pop_front();
                mHistoryPos = -1;
                if (!containsSecret(cmd)) appendPersistentHistory(cmd);
            }
            mMultiBuf[0] = '\0';
            // Un champ qui a le clavier garde son propre texte : il doit relire celui-ci, vidé.
            if (auto* field = ImGui::GetInputTextState(ImGui::GetID("##console_input_multi"))) field->ReloadUserBufAndMoveToEnd();
        }
        ImGui::SameLine();
        ImGui::TextDisabled(tr("(Shift+Enter to execute)"));
        ImGui::End();
        return;
    }

    ImGuiInputTextFlags flags = ImGuiInputTextFlags_EnterReturnsTrue |
                                ImGuiInputTextFlags_EscapeClearsAll |
                                ImGuiInputTextFlags_CallbackHistory |
                                ImGuiInputTextFlags_CallbackCompletion;

    auto historyCallback = [](ImGuiInputTextCallbackData* data) -> int {
        auto* panel = static_cast<ConsolePanel*>(data->UserData);
        if (data->EventFlag == ImGuiInputTextFlags_CallbackCompletion) {
            const auto found = panel->complete(std::string(data->Buf, data->CursorPos));
            if (found.choices.empty()) return 0;
            data->DeleteChars(static_cast<int>(found.start), data->CursorPos - static_cast<int>(found.start));
            data->InsertChars(data->CursorPos, found.text.c_str());
            if (found.choices.size() > 1) {
                std::string list;
                for (const auto& choice : found.choices) list += choice + "  ";
                panel->addLog(list);
            }
            return 0;
        }
        if (panel->mInputHistory.empty()) return 0;

        if (data->EventKey == ImGuiKey_UpArrow) {
            if (panel->mHistoryPos == -1)
                panel->mHistoryPos = static_cast<int>(panel->mInputHistory.size()) - 1;
            else if (panel->mHistoryPos > 0)
                panel->mHistoryPos--;
        } else if (data->EventKey == ImGuiKey_DownArrow) {
            if (panel->mHistoryPos != -1) {
                panel->mHistoryPos++;
                if (panel->mHistoryPos >= static_cast<int>(panel->mInputHistory.size()))
                    panel->mHistoryPos = -1;
            }
        }

        const char* text = (panel->mHistoryPos >= 0)
            ? panel->mInputHistory[panel->mHistoryPos].c_str()
            : "";
        data->DeleteChars(0, data->BufTextLen);
        data->InsertChars(0, text);
        return 0;
    };

    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::InputText("##console_input", mInputBuf, sizeof(mInputBuf), flags,
                         historyCallback, this)) {
        std::string cmd(mInputBuf);
        if (!cmd.empty()) {
            addLog("bbfx> " + cmd);
            executeCommand(cmd);
            mInputHistory.push_back(cmd);
            if (mInputHistory.size() > kMaxHistory) mInputHistory.pop_front();
            mHistoryPos = -1;
            if (!containsSecret(cmd)) appendPersistentHistory(cmd);
        }
        mInputBuf[0] = '\0';
        reclaim = true;
    }

    // Keep focus on input
    if (reclaim) ImGui::SetKeyboardFocusHere(-1);

    ImGui::End();
}

void ConsolePanel::addLog(const std::string& text) {
    mOutput.push_back(text);
    if (mOutput.size() > kMaxOutput) {
        mOutput.erase(mOutput.begin());
    }
    mScrollToBottom = true;
}

void ConsolePanel::executeCommand(const std::string& cmd) {
    Debugger::typed = true;
    // Comme l'interpréteur Lua : une expression d'abord, pour en montrer la valeur, sinon des instructions.
    const std::string value = "return " + cmd;
    const bool isValue = mLua.load(value).valid();          // à part : en s'effaçant, cette lecture décalerait le résultat sur la pile
    auto result = mLua.safe_script(isValue ? value : cmd, sol::script_pass_on_error);
    Debugger::typed = false;
    if (result.valid()) {
        if (result.get_type() != sol::type::none &&
            result.get_type() != sol::type::lua_nil) {
            std::ostringstream oss;
            sol::object obj = result;
            if (obj.is<std::string>()) {
                oss << obj.as<std::string>();
            } else if (obj.is<double>()) {
                oss << obj.as<double>();
            } else if (obj.is<bool>()) {
                oss << (obj.as<bool>() ? "true" : "false");
            } else {
                oss << "[" << sol::type_name(mLua, result.get_type()) << "]";
            }
            addLog("--> " + oss.str());
        }
    } else {
        sol::error err = result;
        addLog("error: " + std::string(err.what()));
    }
}

ConsolePanel::Completion ConsolePanel::complete(const std::string& line) const {
    Completion out;
    out.start = line.size();
    std::vector<std::string> known;
    // Un guillemet encore ouvert : on écrit un nom.
    char quote = 0;
    size_t opened = 0;
    for (size_t i = 0; i < line.size(); ++i) {
        if (quote ? line[i] == quote : line[i] == '"' || line[i] == '\'') {
            quote = quote ? 0 : line[i];
            opened = i;
        }
    }
    const auto* animator = Animator::instance();
    if (quote) {
        out.start = opened + 1;
        const std::string call = line.substr(0, opened);
        if (call.ends_with("create(")) known = NodeTypeRegistry::instance().getTypeNames();
        else if (call.ends_with("preset(")) known = ResourceEnumerator::listPresets();
        else if (animator) known = animator->getVisibleNodeNames();
    } else {
        const auto partOfPath = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '.' || c == ':'; };
        size_t path = line.size();
        while (path > 0 && partOfPath(line[path - 1])) --path;
        sol::table table = mLua.globals();
        out.start = path;
        for (size_t dot; (dot = line.find_first_of(".:", out.start)) != std::string::npos; out.start = dot + 1) {
            const sol::object next = table[line.substr(out.start, dot - out.start)];
            if (next.get_type() != sol::type::table) return out;
            table = next.as<sol::table>();
        }
        if (out.start == line.size() && path == line.size()) return out;   // rien n'est commencé
        for (const auto& [key, value] : table)
            if (key.get_type() == sol::type::string) known.push_back(key.as<std::string>());
    }
    const std::string word = line.substr(out.start);
    for (const auto& name : known)
        if (name.starts_with(word) && !(word.empty() && name.starts_with("_"))) out.choices.push_back(name);
    std::sort(out.choices.begin(), out.choices.end());
    if (out.choices.empty()) return out;
    // Deux noms triés qui encadrent les autres donnent le début commun à tous.
    const auto& first = out.choices.front();
    const auto& last = out.choices.back();
    out.text = first.substr(0, std::mismatch(first.begin(), first.end(), last.begin(), last.end()).first - first.begin());
    return out;
}

// ── v3.5.2: persistent REPL history (~/.bbfx/repl_history.lua) ──────────
std::string ConsolePanel::getHistoryPath() {
    return (UserPaths::cacheDir() / "repl_history.lua").string();
}

bool ConsolePanel::containsSecret(const std::string& cmd) {
    static const std::regex re(
        "password|secret|token|api_key|api-key|apikey",
        std::regex_constants::icase);
    return std::regex_search(cmd, re);
}

/// Un bloc tient sur une ligne du fichier : ses fins de ligne y deviennent ce caractère, qu'aucun code Lua n'écrit.
static constexpr char kLineBreak = '\x1e';

void ConsolePanel::loadPersistentHistory() {
    std::ifstream f(getHistoryPath());
    if (!f.is_open()) return;
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty()) continue;
        std::replace(line.begin(), line.end(), kLineBreak, '\n');
        mInputHistory.push_back(line);
        if (mInputHistory.size() > kMaxHistory) mInputHistory.pop_front();
    }
}

void ConsolePanel::appendPersistentHistory(const std::string& cmd) {
    std::ofstream f(getHistoryPath(), std::ios::app);
    if (!f.is_open()) return;
    std::string flat = cmd;
    std::erase(flat, '\r');
    std::replace(flat.begin(), flat.end(), '\n', kLineBreak);
    f << flat << '\n';
}

ConsolePanel::~ConsolePanel() = default;

} // namespace bbfx
