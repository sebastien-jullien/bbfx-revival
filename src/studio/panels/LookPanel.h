#pragma once

#include "../../fx/Look.h"

#include <functional>

namespace bbfx {

class StudioEngine;

/// Fenêtre « Look » : le rendu final du projet, sa lumière et ses couleurs. Chaque réglage s'annule.
class LookPanel {
public:
    void render(StudioEngine& engine);

private:
    /// Garde `before` et ce que vaut maintenant le rendu comme une étape annulable.
    void record(StudioEngine& engine, const char* title, bool hdr, const Look& look);
    void change(StudioEngine& engine, const char* title, const std::function<void(StudioEngine&)>& edit);

    Look mBefore;               // au début du geste en cours
    std::string mTable;
    std::string mChecked, mProblem;     // table de couleurs déjà lue, et pourquoi elle ne sert pas
    bool mTyping = false;
};

} // namespace bbfx
