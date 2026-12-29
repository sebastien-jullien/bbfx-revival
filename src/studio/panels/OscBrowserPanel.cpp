#include "OscBrowserPanel.h"
#include "PanelText.h"
#include "../../core/Language.h"
#include "../../osc/OscReceiver.h"
#include <imgui.h>
#include <algorithm>
#include <functional>
#include <map>
#include <sstream>

namespace bbfx {

void OscBrowserPanel::render() {
    ImGui::Begin(trLabel("OSC Browser"));

    const auto addresses = OscReceiver::allAddresses();
    ImGui::Text(tr("Discovered addresses: %d"), static_cast<int>(addresses.size()));

    ImGui::Separator();

    if (addresses.empty()) {
        ImGui::TextDisabled(tr("No OSC messages received yet"));
        quietText(tr("Ports are opened by OscInputNode and bbfx.osc.listen()."));
        ImGui::End();
        return;
    }

    // Build tree from addresses
    // Each address like "/foo/bar/baz" becomes a tree node
    struct TreeNode {
        std::map<std::string, TreeNode> children;
        std::string fullPath;
    };
    TreeNode root;
    for (const auto& addr : addresses) {
        std::istringstream ss(addr);
        std::string segment;
        TreeNode* current = &root;
        std::string path;
        while (std::getline(ss, segment, '/')) {
            if (segment.empty()) continue;
            path += "/" + segment;
            current = &current->children[segment];
            current->fullPath = path;
        }
    }

    // Render tree recursively
    std::function<void(const std::string&, const TreeNode&)> renderTree;
    renderTree = [&](const std::string& name, const TreeNode& node) {
        if (node.children.empty()) {
            // Leaf node
            if (ImGui::Selectable(node.fullPath.c_str())) {
                ImGui::SetClipboardText(node.fullPath.c_str());
            }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Click to copy: %s"), node.fullPath.c_str());
        } else {
            bool open = ImGui::TreeNode(name.c_str());
            if (open) {
                for (auto& [childName, childNode] : node.children) {
                    renderTree(childName, childNode);
                }
                ImGui::TreePop();
            }
        }
    };

    for (auto& [childName, childNode] : root.children) {
        renderTree(childName, childNode);
    }

    ImGui::End();
}

} // namespace bbfx
