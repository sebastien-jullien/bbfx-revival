#pragma once

#include "../core/Score.h"
#include "../core/Transport.h"

#include <functional>
#include <map>
#include <optional>
#include <set>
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

    struct Top { double beat; std::string action; };
    /// Tous les tops du morceau, dans l'ordre.
    const std::vector<Top>& getTops() const { return mTops; }

private:
    struct Shot { double beat; std::string node; };
    void refresh();                                         // relit la partition si elle a changé
    /// Comment on arrive à un battement : en jouant, par un saut pendant la lecture, ou parce qu'on l'a choisi.
    enum class Way { Flowing, Jumped, Exact };
    void enter(int section, double beat, Way way);
    void showScene(int last, int index, double beat, Way way);
    void setPatterns(int last, int index, Way way);
    void placeShots(double beat, Way way);

    Score mScore;                       // celle dont viennent les listes
    bool mKnown = false;
    unsigned mMusic = 0;
    std::vector<Shot> mShots;           // battements comptés depuis le début du morceau
    std::vector<Top> mTops;
    int mSection = -1;
    std::vector<std::string> mPulsed;   // entrées `activate` à relâcher à l'image suivante
    /// Ce que la partition a mis, et ce qu'il y avait avant elle : y revenir le rend. Un choix fait à la main depuis
    /// n'est plus à elle.
    struct Given { std::string before, given; };
    std::optional<Given> mStage;
    std::map<std::string, Given> mPatterns;     // par séquenceur
    std::set<std::string> mAired;               // plans qu'elle a lancés
};

} // namespace bbfx
