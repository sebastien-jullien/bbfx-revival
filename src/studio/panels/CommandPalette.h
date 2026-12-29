#pragma once

#include <functional>
#include <string>
#include <vector>

namespace bbfx {

/// Ctrl+Maj+P : toute action du Studio en tapant quelques lettres. Les commandes viennent des
/// actions enregistrées, du Studio (menus, panneaux, presets, démos, nœuds) et des plugins.
class CommandPalette {
public:
    struct Command {
        std::string label;                  // en anglais : son identité, quelle que soit la langue
        std::string detail;                 // grayed sub-text (optional)
        std::function<void()> action;
        std::string shown;                  // ce qu'on lit ; vide : le libellé, traduit

        std::string text() const;
    };

    static CommandPalette& instance();

    void open();
    void close();
    bool isOpen() const { return mOpen; }

    void registerCommand(Command cmd);
    /// Commandes du Studio, demandées à chaque ouverture.
    void setProvider(std::function<void(std::vector<Command>&)> provider) { mProvider = std::move(provider); }
    /// Commandes trouvées pour ce texte : chacun de ses mots doit être présent, dans la langue affichée ou en anglais.
    std::vector<const Command*> find(const std::string& text) const;

    void draw();

    /// Lot AW — accès aux commandes statiques (testabilité : vérifier qu'aucune
    /// entrée morte « Open … » ne subsiste après le nettoyage D22).
    const std::vector<Command>& getStaticCommands() const { return mStaticCommands; }

private:
    CommandPalette();
    void rebuildDynamicCommands();

    bool mOpen = false;
    char mSearch[128] = {};
    int  mSelected = 0;
    std::function<void(std::vector<Command>&)> mProvider;
    std::vector<Command> mStaticCommands;
    std::vector<Command> mDynamicCommands;   // rebuilt each open
};

} // namespace bbfx
