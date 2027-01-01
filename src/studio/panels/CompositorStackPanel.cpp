#include "CompositorStackPanel.h"
#include "PanelText.h"
#include "../../core/Language.h"

#include "../../core/Animator.h"
#include "../commands/CommandManager.h"
#include "../commands/EditCommands.h"
#include "../nodes/PostProcessNode.h"

#include <imgui.h>
#include <imgui_internal.h>

#include <algorithm>
#include <memory>
#include <utility>

namespace bbfx {

namespace {

PostProcessNode* effectNode(Animator* animator, const std::string& name) {
    return dynamic_cast<PostProcessNode*>(animator ? animator->getRegisteredNode(name) : nullptr);
}

int orderOf(PostProcessNode& node) { return node.getParamSpec()->getParam("order")->intVal; }

} // namespace

std::vector<std::string> CompositorStackPanel::getStackOrder() const {
    std::vector<std::string> names;
    if (!mAnimator) return names;
    for (const auto& name : mAnimator->getRegisteredNodeNames())
        if (effectNode(mAnimator, name)) names.push_back(name);
    std::stable_sort(names.begin(), names.end(), [this](const std::string& a, const std::string& b) {
        return effectNode(mAnimator, a)->getRank() < effectNode(mAnimator, b)->getRank();
    });
    return names;
}

void CompositorStackPanel::restoreOrder(const std::vector<std::string>& order) {
    for (const auto& name : getStackOrder())
        if (orderOf(*effectNode(mAnimator, name)) != 0) return;
    for (std::size_t i = 0; i < order.size(); ++i)
        if (auto* node = effectNode(mAnimator, order[i])) node->getParamSpec()->getParam("order")->intVal = static_cast<int>(i);
}

void CompositorStackPanel::move(const std::string& name, int rank) {
    auto names = getStackOrder();
    const auto from = std::find(names.begin(), names.end(), name);
    if (from == names.end()) return;
    names.erase(from);
    names.insert(names.begin() + std::clamp(rank, 0, static_cast<int>(names.size())), name);
    auto command = std::make_unique<CompoundCommand>(tr("Reorder effects"));
    for (std::size_t i = 0; i < names.size(); ++i) {
        ParamValueSnapshot before, after;
        before.type = after.type = ParamType::INT;
        before.i = orderOf(*effectNode(mAnimator, names[i]));
        after.i = static_cast<int>(i);
        if (before.i != after.i) command->add(std::make_unique<EditParamCommand>(names[i], "order", before, after));
    }
    CommandManager::instance().execute(std::move(command));
}

void CompositorStackPanel::solo(const std::string& name) {
    const auto names = getStackOrder();
    // Une annulation, un œil cliqué : le solo n'est encore en cours que si l'image le montre.
    const bool going = !mSolo.empty() && std::all_of(names.begin(), names.end(), [this](const std::string& other) {
        return effectNode(mAnimator, other)->isEnabled() == (other == mSolo);
    });
    std::vector<std::pair<std::string, bool>> wanted;
    if (going && mSolo == name) {
        wanted = std::exchange(mBeforeSolo, {});
        mSolo.clear();
    } else {
        if (!going) {
            mBeforeSolo.clear();
            for (const auto& other : names) mBeforeSolo.emplace_back(other, effectNode(mAnimator, other)->isEnabled());
        }
        mSolo = name;
        for (const auto& other : names) wanted.emplace_back(other, other == name);
    }
    auto command = std::make_unique<CompoundCommand>(trWith("Solo {}", name));
    for (const auto& [other, on] : wanted)
        if (auto* node = effectNode(mAnimator, other); node && node->isEnabled() != on)
            command->add(std::make_unique<SetEnabledCommand>(other, !on, on));
    if (!command->empty()) CommandManager::instance().execute(std::move(command));
}

void CompositorStackPanel::render() {
    ImGui::Begin(trLabel("Compositor Stack"));
    const auto names = getStackOrder();
    if (names.empty()) ImGui::TextDisabled(tr("No effect in the scene"));
    else ImGui::TextDisabled(tr("Effect Chain (%zu)"), names.size());

    for (int i = 0; i < static_cast<int>(names.size()); ++i) {
        const auto& name = names[static_cast<std::size_t>(i)];
        auto* node = effectNode(mAnimator, name);
        if (!node) continue;
        const std::string effect = node->getParamSpec()->getParam("compositor")->stringVal;
        const bool enabled = node->isEnabled();
        const auto& language = Language::instance();
        ImGui::PushID(name.c_str());

        ImGui::Button("::", {wideEnough("::", 20.0f), 0});
        if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_None)) {
            ImGui::SetDragDropPayload("COMP_REORDER", name.c_str(), name.size() + 1);
            ImGui::Text(tr("Move: %s"), language.choiceName("PostProcessNode", effect).c_str());
            ImGui::EndDragDropSource();
        }
        if (ImGui::BeginDragDropTarget()) {
            if (const auto* payload = ImGui::AcceptDragDropPayload("COMP_REORDER"))
                move(static_cast<const char*>(payload->Data), i);
            ImGui::EndDragDropTarget();
        }

        ImGui::SameLine();
        if (!enabled) ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        if (ImGui::SmallButton(enabled ? "O##eye" : "-##eye")) {
            if (ImGui::GetIO().KeyShift) solo(name);
            else CommandManager::instance().execute(std::make_unique<SetEnabledCommand>(name, enabled, !enabled));
        }
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Click: on or off\nShift+click: only this effect"));
        ImGui::SameLine();
        ImGui::Text("%s", language.choiceName("PostProcessNode", effect).c_str());
        if (!enabled) ImGui::PopStyleColor();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", name.c_str());

        ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - wideEnough("X", 0.0f));
        const bool removed = ImGui::SmallButton("X##del");

        // Un curseur laisse sa place au nom le plus long.
        float widest = 0.0f;
        for (const auto& [setting, value] : node->getSettings())
            widest = std::max(widest, ImGui::CalcTextSize(language.portName("PostProcessNode", setting).c_str()).x + ImGui::GetStyle().ItemInnerSpacing.x);
        if (enabled)
            for (const auto& [setting, value] : node->getSettings()) {
                auto* port = node->getInputs().at(setting);
                const float before = port->getValue();
                float now = before;
                const auto [low, high] = node->inputRange(setting);
                ImGui::SetNextItemWidth(std::max(0.3f * ImGui::GetContentRegionAvail().x, std::min(0.6f * ImGui::GetContentRegionAvail().x, ImGui::GetContentRegionAvail().x - widest)));
                if (ImGui::SliderFloat((language.portName("PostProcessNode", setting) + "###" + setting).c_str(), &now, low, high, "%.3g")) port->setValue(now);
                if (ImGui::IsItemActivated()) mEditedFrom = before;
                if (ImGui::IsItemDeactivatedAfterEdit() && now != mEditedFrom)
                    CommandManager::instance().execute(std::make_unique<EditPortValueCommand>(name, setting, mEditedFrom, now));
            }
        ImGui::PopID();
        ImGui::Separator();
        if (removed) {
            mDeleteFn(name);
            break;
        }
    }

    ImGui::TextDisabled(tr("Drop an effect here to add it"));
    if (ImGui::BeginDragDropTargetCustom(ImGui::GetCurrentWindow()->InnerRect, ImGui::GetID("##drop"))) {
        if (const auto* payload = ImGui::AcceptDragDropPayload("COMPOSITOR_NAME"))
            mCreateFn(static_cast<const char*>(payload->Data));
        ImGui::EndDragDropTarget();
    }
    ImGui::End();
}

} // namespace bbfx
