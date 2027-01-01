#pragma once

#include "../commands/CommandManager.h"

#include <functional>
#include <optional>
#include <utility>
#include <vector>

namespace bbfx {

/// Fenêtre du morceau : le choisir, l'entendre, vérifier et corriger sa grille, en tirer des
/// sections (OBJ-360-102, 104, 113 et 114).
class MusicPanel {
public:
    void render();
    /// Ouvre le choix d'un fichier.
    std::function<void()> onChoose;

    /// Un coup frappé en mesure, le premier sur un premier temps. À partir de quatre, la grille suit.
    void tap(double seconds);
    /// Fait des sections du show avec les parties entendues par l'analyse.
    static void useProposedSections();

private:
    static void renderMicrophone();
    static void correct(const char* title, double bpm, double firstBeat);
    std::vector<double> mTaps;
    std::optional<std::pair<CommandManager::Revision, CommandManager::Revision>> mTapped;   // avant et après la correction de cette série
};

} // namespace bbfx
