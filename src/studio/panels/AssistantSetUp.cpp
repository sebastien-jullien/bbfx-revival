#include "AssistantSetUp.h"
#include "PanelText.h"
#include "../ToastSystem.h"
#include "../assistant/Assistant.h"
#include "../assistant/Channel.h"
#include "../../core/Language.h"
#include "../../core/LeftRunning.h"
#include "../../network/Secret.h"

#include <imgui.h>

#include <algorithm>
#include <cstring>

namespace bbfx {

using namespace assistant;

AssistantSetUp::~AssistantSetUp() { leaveRunning(mLooking); }

void AssistantSetUp::closed(bool saved) {
    if (mAssistant.checking()) mAssistant.forgetCheck();
    if (mKeyBefore && !saved) mAssistant.serviceKey = *mKeyBefore;
    mKeyBefore.reset();
    std::memset(mKey, 0, sizeof mKey);
    mModelsOf.clear();
}

/// Un champ de texte relié à une chaîne. Rend vrai quand elle change.
static bool textField(const char* label, const char* hint, std::string& value, ImGuiInputTextFlags flags = 0) {
    char text[512] = {};
    std::memcpy(text, value.data(), std::min(value.size(), sizeof(text) - 1));
    if (!ImGui::InputTextWithHint(label, hint, text, sizeof text, flags)) return false;
    value = text;
    return true;
}

void AssistantSetUp::render(AssistantSettings& edit) {
    // La première fois : Codex s'il est là, sinon Claude Code. Le chercher prend un moment.
    if (edit.provider.empty()) {
        if (mFound.empty() && !mLooking.valid())
            mLooking = std::async(std::launch::async, [] {
                for (const char* one : {kCodex, kClaude})
                    if (!findProgram(one, {}).empty()) return std::string(one);
                return std::string("none");
            });
        if (mLooking.valid() && isOver(mLooking)) mFound = mLooking.get();
        if (mFound.empty()) return quietText(tr("Looking for Claude Code and Codex on this PC..."));
        edit.provider = mFound == "none" ? kClaude : mFound;
    }
    auto& choice = edit.choices[edit.provider];
    const float wide = ImGui::GetFontSize() * 22.0f;
    ImGui::PushItemWidth(wide);

    ImGui::BeginDisabled(!choice.checked && !edit.enabled);
    ImGui::Checkbox(trLabel("Use the assistant"), &edit.enabled);
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled) && !choice.checked) ImGui::SetTooltip(tr("Press Check first: BBFx makes sure that it answers."));
    ImGui::Spacing();

    if (ImGui::BeginCombo(trLabel("Who answers"), providerName(edit.provider).c_str())) {
        for (const char* one : {kCodex, kClaude, kService})
            if (ImGui::Selectable(providerName(one).c_str(), edit.provider == one)) {
                edit.provider = one;
                if (!edit.choices[one].checked) edit.enabled = false;
                mAssistant.forgetCheck();
            }
        ImGui::EndCombo();
    }
    auto& now = edit.choices[edit.provider];
    if (edit.provider == kService) renderService(edit, now);
    else renderProgram(edit, now);
    renderCheck(edit, now);
    ImGui::Spacing();

    ImGui::Text(tr("Limits"));
    ImGui::Separator();
    ImGui::SliderInt(trLabel("Longest answer (min)"), &edit.minutes, 1, 60, "%d", ImGuiSliderFlags_AlwaysClamp);
    ImGui::SliderInt(trLabel("Tools in one answer"), &edit.calls, 5, 200, "%d", ImGuiSliderFlags_AlwaysClamp);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("How many times it may look, search or change something before it has to conclude"));
    ImGui::Checkbox(trLabel("In Performance Mode, ask me before it changes the image"), &edit.asksWhilePlaying);
    ImGui::Spacing();

    ImGui::Text(tr("Other AI programs"));
    ImGui::Separator();
    ImGui::Checkbox(trLabel("Let the AI programs of this PC use BBFx"), &edit.otherPrograms);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("They get the same tools as the assistant, and ask you for the same permissions. No other PC can come in."));
    if (edit.otherPrograms && ImGui::Button(trLabel("Copy the MCP configuration"))) {
        ImGui::SetClipboardText(configuration().c_str());
        ToastSystem::instance().toast(tr("Copied: paste it in the settings of the other program"));
    }
    ImGui::PopItemWidth();
}

void AssistantSetUp::renderProgram(AssistantSettings& edit, AssistantChoice& choice) {
    if (mModelsOf != edit.provider) {
        mModelsOf = edit.provider;
        mModels = modelsOf(edit.provider);
    }
    const auto* model = mModels.find(choice.model);
    const auto usual = mModels.chosenModel.empty() ? std::string(tr("The usual one")) : trWith("The usual one ({})", mModels.find(mModels.chosenModel) ? mModels.find(mModels.chosenModel)->name : mModels.chosenModel);
    if (ImGui::BeginCombo(trLabel("Model"), choice.model.empty() ? usual.c_str() : model ? model->name.c_str() : choice.model.c_str())) {
        if (ImGui::Selectable((usual + "###usual").c_str(), choice.model.empty())) choice.model.clear();
        for (const bool current : {true, false})
            for (const auto& one : mModels.all) {
                if (one.current != current) continue;
                if (ImGui::Selectable((one.name + "###" + one.id).c_str(), choice.model == one.id)) {
                    choice.model = one.id;
                    if (std::find(one.efforts.begin(), one.efforts.end(), choice.effort) == one.efforts.end()) choice.effort.clear();
                }
            }
        ImGui::EndCombo();
    }
    if (const auto* asked = mModels.find(choice.model.empty() ? mModels.chosenModel : choice.model); asked && !asked->efforts.empty())
        if (ImGui::BeginCombo(trLabel("Thinking effort"), choice.effort.empty() ? tr("The usual one") : effortName(choice.effort).c_str())) {
            if (ImGui::Selectable((std::string(tr("The usual one")) + "###usual").c_str(), choice.effort.empty())) choice.effort.clear();
            for (const auto& one : asked->efforts)
                if (ImGui::Selectable((effortName(one) + "###" + one).c_str(), choice.effort == one)) choice.effort = one;
            ImGui::EndCombo();
        }
    // Changer de programme demande une nouvelle vérification.
    const auto changed = [&] {
        choice.checked = false;
        edit.enabled = false;
        mAssistant.forgetCheck();
    };
    if (textField(trLabel("Program"), tr("found on this PC"), choice.program)) changed();
    if (chooseProgram) {
        ImGui::SameLine();
        if (ImGui::Button("...##program"))
            if (const auto file = chooseProgram(); !file.empty()) {
                choice.program = file;
                changed();
            }
    }
}

void AssistantSetUp::renderService(AssistantSettings& edit, AssistantChoice& choice) {
    if (!mKeyBefore) mKeyBefore = mAssistant.serviceKey;
    const auto changed = [&] {
        choice.checked = false;
        edit.enabled = false;
        mAssistant.forgetCheck();
    };
    if (textField(trLabel("Address"), "https://api.openai.com/v1", edit.address)) changed();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Any service that speaks like the OpenAI API: OpenAI, OpenRouter, or a program of this PC such as LM Studio or Ollama"));
    const bool kept = !edit.key.empty() || !mAssistant.serviceKey.empty();
    if (ImGui::InputTextWithHint(trLabel("API key"), kept ? tr("kept, not shown") : tr("no key"), mKey, sizeof mKey, ImGuiInputTextFlags_Password)) {
        edit.key = mKey[0] ? secret::lock(mKey) : std::string();
        mAssistant.serviceKey = mKey;
        changed();
    }
    if (kept) {
        ImGui::SameLine();
        if (ImGui::Button(trLabel("Forget the key"))) {
            edit.key.clear();
            mAssistant.serviceKey.clear();
            std::memset(mKey, 0, sizeof mKey);
            changed();
        }
    }
    if (!mAssistant.serviceKey.empty() && edit.key.empty()) quietText(tr("This PC has no safe place to keep it: BBFx will forget this key when it closes."));
    if (textField(trLabel("Model"), tr("its name, as the service writes it"), choice.model)) changed();
}

void AssistantSetUp::renderCheck(AssistantSettings& edit, AssistantChoice& choice) {
    const auto& checking = mAssistant.checking();
    const bool mine = checking && checking->provider == edit.provider, running = mine && !checking->over;
    ImGui::BeginDisabled(running || mAssistant.isAnswering());
    if (wideButton(trLabel("Check"), 100.0f)) mAssistant.check(edit.provider, choice, edit.address, mAssistant.serviceKey.empty() ? secret::unlock(edit.key) : mAssistant.serviceKey);
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip(tr("Looks for the program, its connection, then asks it one real question"));
    if (!mine) {
        if (choice.checked) {
            ImGui::SameLine();
            ImGui::TextDisabled(tr("Already checked"));
        }
        return;
    }
    ImGui::SameLine();
    ImGui::TextDisabled("%s", running ? tr("Checking, this takes a few seconds...") : checking->passed ? tr("Everything works") : tr("Something is missing"));
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + ImGui::GetFontSize() * 34.0f);
    for (const auto& step : checking->steps) {
        ImGui::PushStyleColor(ImGuiCol_Text, step.state == Check::State::Good ? ImVec4(0.55f, 0.85f, 0.55f, 1.0f) : ImVec4(1.0f, 0.72f, 0.35f, 1.0f));
        ImGui::Bullet();
        ImGui::TextUnformatted(step.text.c_str());
        ImGui::PopStyleColor();
    }
    ImGui::PopTextWrapPos();
    if (checking->passed && !choice.checked) choice.checked = edit.enabled = true;
}

std::string AssistantSetUp::configuration() const {
    const auto [program, args] = Assistant::bridgeFor(mChannel);
    return nlohmann::json{{"mcpServers", {{"bbfx", {{"command", program}, {"args", args}}}}}}.dump(2);
}

} // namespace bbfx
