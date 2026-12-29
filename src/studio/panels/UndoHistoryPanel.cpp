#include "UndoHistoryPanel.h"
#include "../../core/Language.h"
#include "../commands/CommandManager.h"
#include <imgui.h>

namespace bbfx {

int UndoHistoryPanel::render() {
    ImGui::Begin(trLabel("Undo History"));
    int moves = 0;

    auto& cm = CommandManager::instance();
    auto& undoStack = cm.getUndoStack();
    auto& redoStack = cm.getRedoStack();

    int undoSize = static_cast<int>(undoStack.size());
    int redoSize = static_cast<int>(redoStack.size());

    if (undoSize == 0 && redoSize == 0) {
        ImGui::TextDisabled(tr("No history"));
        ImGui::End();
        return 0;
    }

    ImGui::TextDisabled(tr("Undo stack: %d | Redo stack: %d"), undoSize, redoSize);
    ImGui::Separator();

    // Ce qui est annulé, en gris : la prochaine action à refaire, la dernière de la pile, touche la ligne du présent.
    for (int i = 0; i < redoSize; ++i) {
        ImGui::PushID(i);
        ImGui::PushStyleColor(ImGuiCol_Text, {0.5f, 0.5f, 0.5f, 0.6f});
        if (ImGui::Selectable(redoStack[i]->description().c_str())) moves = redoSize - i;
        ImGui::PopStyleColor();
        ImGui::PopID();
    }

    // Current position marker
    ImGui::TextColored({0.0f, 1.0f, 0.5f, 1.0f}, tr(">>> Current <<<"));

    // Show undo items (most recent first)
    for (int i = undoSize - 1; i >= 0; --i) {
        bool isMostRecent = (i == undoSize - 1);
        ImGui::PushID(redoSize + i);
        if (isMostRecent) ImGui::PushStyleColor(ImGuiCol_Header, {0.2f, 0.4f, 0.6f, 0.6f});
        if (ImGui::Selectable(undoStack[i]->description().c_str(), isMostRecent)) moves = i + 1 - undoSize;
        if (isMostRecent) ImGui::PopStyleColor();
        ImGui::PopID();
    }

    ImGui::End();
    return moves;
}

} // namespace bbfx
