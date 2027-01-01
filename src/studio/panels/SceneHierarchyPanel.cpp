#include "SceneHierarchyPanel.h"
#include "../../core/Language.h"
#include "../../core/Animator.h"
#include "../../core/AnimationNode.h"
#include "../nodes/SceneObjectNode.h"
#include "../commands/CommandManager.h"
#include "../commands/NodeCommands.h"
#include "../commands/SceneCommands.h"
#include <imgui.h>
#include <algorithm>
#include <functional>
#include <map>
#include <vector>

namespace bbfx {

SceneHierarchyPanel::SceneHierarchyPanel(Animator* animator)
    : mAnimator(animator)
{
}

bool SceneHierarchyPanel::isSceneNode(AnimationNode* node) const {
    if (!node) return false;
    auto type = node->getTypeName();
    return type == "SceneObjectNode" || type == "LightNode" || type == "LightRigNode" || type == "FixtureNode" || type == "TrussNode" || type == "EnvironmentNode" ||
           type == "ParticleNode" || type == "CameraNode" || type == "ShotNode" ||
           type == "SkyboxNode" || type == "FogNode" || type == "SwarmNode" || type == "GpuParticleNode" ||
           type == "TextNode" || type == "RibbonNode" || type == "SculptNode" || type == "TunnelNode" || type == "WorldNode" || type == "GraphicNode" ||
           type == "CompositorNode" || type == "PostProcessNode";
}

const char* SceneHierarchyPanel::getIconForType(const std::string& typeName) const {
    if (typeName == "SceneObjectNode" || typeName == "SculptNode" || typeName == "SwarmNode" || typeName == "TunnelNode" || typeName == "WorldNode" || typeName == "TrussNode") return "[M]";
    if (typeName == "TextNode") return "[T]";
    if (typeName == "GraphicNode") return "[G]";
    if (typeName == "GpuParticleNode" || typeName == "RibbonNode") return "[P]";
    if (typeName == "LightNode" || typeName == "LightRigNode" || typeName == "FixtureNode") return "[L]";
    if (typeName == "EnvironmentNode") return "[E]";
    if (typeName == "ParticleNode")    return "[P]";
    if (typeName == "CameraNode" || typeName == "ShotNode") return "[C]";
    if (typeName == "SkyboxNode")      return "[S]";
    if (typeName == "FogNode")         return "[F]";
    if (typeName == "CompositorNode" || typeName == "PostProcessNode") return "[X]";
    return "[?]";
}

void SceneHierarchyPanel::selectNodeFromExternal(const std::string& name) {
    mUpdatingFromExternal = true;
    mSelectedNode = name;
    mUpdatingFromExternal = false;
}

void SceneHierarchyPanel::renderItem(AnimationNode* node, const std::string& name) {
    if (!node) return;

    auto type = node->getTypeName();
    const char* icon = getIconForType(type);

    ImGui::PushID(name.c_str());

    // Visibility toggle
    bool visible = node->isUserVisible();
    if (ImGui::SmallButton(visible ? "O" : "o")) toggleNodesVisible({name});
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(visible ? tr("Hide") : tr("Show"));
    ImGui::SameLine();

    // Lock toggle
    bool locked = node->isLocked();
    if (ImGui::SmallButton(locked ? "#" : ".")) toggleNodesLocked({name});
    if (ImGui::IsItemHovered()) ImGui::SetTooltip(locked ? tr("Unlock") : tr("Lock"));
    ImGui::SameLine();

    // Selectable item
    bool isSelected = (mSelectedNode == name);
    char label[256];
    snprintf(label, sizeof(label), "%s %s", icon, name.c_str());

    if (ImGui::Selectable(label, isSelected)) {
        mSelectedNode = name;
        if (!mUpdatingFromExternal && mSelectionCallback) {
            mSelectionCallback(name);
        }
    }

    // Drag source for reparenting
    if (type == "SceneObjectNode" && ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID)) {
        ImGui::SetDragDropPayload("HIERARCHY_NODE", name.c_str(), name.size() + 1);
        ImGui::Text(tr("Move %s"), name.c_str());
        ImGui::EndDragDropSource();
    }

    // Drop target for reparenting
    if (type == "SceneObjectNode" && ImGui::BeginDragDropTarget()) {
        if (auto* payload = ImGui::AcceptDragDropPayload("HIERARCHY_NODE")) {
            std::string childName(static_cast<const char*>(payload->Data));
            if (ReparentNodeCommand::isPossible(childName, name))
                CommandManager::instance().execute(std::make_unique<ReparentNodeCommand>(childName, name));
        }
        ImGui::EndDragDropTarget();
    }

    // Context menu
    if (ImGui::BeginPopupContextItem()) {
        if (ImGui::MenuItem(trLabel("Focus"))) {
            mSelectedNode = name;
            if (mSelectionCallback) mSelectionCallback(name);
            if (mFocusCallback) mFocusCallback(name);
        }
        if (ImGui::MenuItem(visible ? trLabel("Hide") : trLabel("Show"))) toggleNodesVisible({name});
        if (ImGui::MenuItem(locked ? trLabel("Unlock") : trLabel("Lock"))) toggleNodesLocked({name});
        ImGui::Separator();
        if (ImGui::MenuItem(trLabel("Delete"))) {
            mSelectedNode = name;
            if (mSelectionCallback) mSelectionCallback(name);
            mDeleteFn(name);
        }
        ImGui::EndPopup();
    }

    ImGui::PopID();
}

void SceneHierarchyPanel::render() {
    ImGui::Begin(trLabel("Scene Hierarchy"));

    if (!mAnimator) {
        ImGui::TextDisabled(tr("No animator"));
        ImGui::End();
        return;
    }

    auto names = mAnimator->getRegisteredNodeNames();
    std::sort(names.begin(), names.end());

    // Chaque objet sous celui qui le porte, à toute profondeur.
    std::map<std::string, std::vector<std::string>> carried;        // sous le nom vide : ceux que rien ne porte
    for (const auto& name : names) {
        auto* node = mAnimator->getRegisteredNode(name);
        if (!node || !isSceneNode(node)) continue;
        const auto* object = dynamic_cast<const SceneObjectNode*>(node);
        const auto* carrier = object ? object->getCarrier() : nullptr;
        carried[carrier ? carrier->getName() : std::string()].push_back(name);
    }
    const bool hasAny = !carried.empty();
    const std::function<void(const std::string&)> branch = [&](const std::string& carrier) {
        const auto found = carried.find(carrier);
        if (found == carried.end()) return;
        for (const auto& name : found->second) {
            renderItem(mAnimator->getRegisteredNode(name), name);
            ImGui::Indent(20.0f);
            branch(name);
            ImGui::Unindent(20.0f);
        }
    };
    branch({});

    if (!hasAny) {
        ImGui::TextDisabled(tr("No scene objects"));
    }

    // Le vide sous la liste : y lâcher un objet le détache.
    ImGui::Dummy({std::max(ImGui::GetContentRegionAvail().x, 1.0f), std::max(ImGui::GetContentRegionAvail().y, 24.0f)});
    if (ImGui::BeginDragDropTarget()) {
        if (auto* payload = ImGui::AcceptDragDropPayload("HIERARCHY_NODE")) {
            const std::string name(static_cast<const char*>(payload->Data));
            const auto* object = dynamic_cast<const SceneObjectNode*>(mAnimator->getRegisteredNode(name));
            if (object && !object->getHold().carrier.empty())
                CommandManager::instance().execute(std::make_unique<ReparentNodeCommand>(name, ""));
        }
        ImGui::EndDragDropTarget();
    }

    ImGui::End();
}

} // namespace bbfx
