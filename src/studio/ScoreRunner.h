#pragma once

#include "../core/Score.h"
#include "../core/Transport.h"

#include <functional>
#include <string>
#include <vector>

namespace bbfx {

/// Joue la partition : la scène, les motifs et les plans de chaque section, puis les tops
/// (OBJ-360-121, OBJ-360-123).
class ScoreRunner {
public:
    /// Lance une action de top, `late` battements après son moment exact.
    using Action = std::function<void(const std::string& action, double late)>;

    /// Joue ce que l'image vient de parcourir. À appeler après `Stages::advance`.
    void play(const Transport::Step& step, const Action& run);
    /// Une position vient d'être choisie : met en place l'état exact du show à ce battement,
    /// sans lancer les tops passés.
    void place(double beat);
    /// Autre projet ou autre partition : tout se remet en place à la prochaine image.
    void reset();
    /// Lance un plan ou une animation, `late` battements après le moment prévu.
    void launch(const std::string& node, double late);

private:
    struct Shot { double beat; std::string node; };
    struct Top { double beat; std::string action; };
    void refresh();                                         // relit la partition si elle a changé
    void enter(int section, double beat, bool exact);

    Score mScore;                       // celle dont viennent les listes
    bool mKnown = false;
    unsigned mMusic = 0;
    std::vector<Shot> mShots;           // battements comptés depuis le début du morceau
    std::vector<Top> mTops;
    int mSection = -1;
    std::vector<std::string> mPulsed;   // entrées `activate` à relâcher à l'image suivante
};

} // namespace bbfx
