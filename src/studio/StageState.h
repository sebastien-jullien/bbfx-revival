#pragma once

#include <array>
#include <string>
#include <utility>
#include <vector>

namespace bbfx {

class PerformanceModePanel;
class TimelinePanel;

/// Ce que les commandes du spectacle montrent à un instant : scène, accords, pads, faders et fondu A/B.
/// Sert à ce qui les transmet à un autre PC et à ce qui les enregistre.
struct StageState {
    std::string scene;                          ///< vide : décor commun
    std::vector<std::string> chords;
    std::vector<std::pair<int, int>> pads;      ///< page et case des pads allumés
    std::array<float, 8> faders{};              ///< de 0 à 1
    bool crossfading = false;
    float crossfader = 0.0f;

    static StageState look(const PerformanceModePanel& stage, const TimelinePanel& timeline);

    // Ce que le projet ne connaît pas est ignoré, ce qui est déjà ainsi n'est pas touché.
    static void showScene(const std::string& name, double late = 0.0);
    static void setChord(PerformanceModePanel& stage, const std::string& name, bool on);
    static void setPad(PerformanceModePanel& stage, int page, int slot, bool on);
};

} // namespace bbfx
