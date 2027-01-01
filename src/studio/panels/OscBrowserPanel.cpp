#include "OscBrowserPanel.h"
#include "PanelText.h"
#include "../../core/Language.h"
#include "../../osc/OscReceiver.h"
#include <imgui.h>
#include <sstream>

namespace bbfx {

void OscBrowserPanel::read() {
    const auto addresses = OscReceiver::allAddresses();
    mCount = addresses.size();
    mRoot = {};
    for (const auto& address : addresses) {
        std::istringstream parts(address);
        Branch* current = &mRoot;
        std::string path;
        for (std::string part; std::getline(parts, part, '/');) {
            if (part.empty()) continue;
            path += "/" + part;
            current = &current->children[part];
            current->fullPath = path;
        }
        if (current != &mRoot) current->address = true;
    }
}

void OscBrowserPanel::show(const std::string& name, const Branch& branch) {
    const auto line = [&branch] {
        if (ImGui::Selectable(branch.fullPath.c_str())) ImGui::SetClipboardText(branch.fullPath.c_str());
        if (ImGui::IsItemHovered()) ImGui::SetTooltip(tr("Click to copy: %s"), branch.fullPath.c_str());
    };
    if (branch.children.empty()) {
        line();
    } else if (ImGui::TreeNode(name.c_str())) {
        if (branch.address) line();     // aussi reçue seule : première ligne de sa branche
        for (const auto& [part, child] : branch.children) show(part, child);
        ImGui::TreePop();
    }
}

void OscBrowserPanel::render() {
    ImGui::Begin(trLabel("OSC Browser"));
    if (ImGui::GetTime() >= mNextRead) {
        mNextRead = ImGui::GetTime() + 0.5;
        read();
    }
    ImGui::Text(tr("Discovered addresses: %d"), static_cast<int>(mCount));
    ImGui::Separator();
    if (mCount == 0) {
        ImGui::TextDisabled(tr("No OSC messages received yet"));
        quietText(tr("Ports are opened by OscInputNode and bbfx.osc.listen()."));
    }
    for (const auto& [name, branch] : mRoot.children) show(name, branch);
    ImGui::End();
}

} // namespace bbfx
