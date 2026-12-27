#pragma once

namespace bbfx {

/// Panel showing the CommandManager undo/redo history.
class UndoHistoryPanel {
public:
    /// Une ligne cliquée est la dernière action faite. Rend le nombre d'actions à refaire (positif) ou à annuler
    /// (négatif) pour y arriver.
    int render();
};

} // namespace bbfx
