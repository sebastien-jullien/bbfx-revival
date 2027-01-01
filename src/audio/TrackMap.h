#pragma once

#include <nlohmann/json_fwd.hpp>

#include <array>
#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

namespace bbfx {

/// Un coup entendu dans un morceau : instant en secondes, force de 0 à 1.
struct TrackHit {
    float time = 0.0f;
    float strength = 0.0f;
};

/// Une partie du morceau, proposée par l'analyse, en mesures.
struct TrackSection {
    int bar = 0;
    int bars = 0;
    std::string kind;       ///< `intro`, `build`, `drop`, `verse`, `break` ou `outro`
    float energy = 0.0f;    ///< moyenne, de 0 à 1
};

/// Ce que BBFx sait d'un morceau (OBJ-360-110 à 114). Le premier temps et le tempo décrivent
/// toute la grille ; ils se corrigent à la main sans refaire l'analyse.
struct TrackMap {
    double bpm = 120.0;
    double firstBeat = 0.0;              ///< premier temps de la première mesure, en secondes
    double duration = 0.0;               ///< secondes
    std::vector<TrackHit> kicks, snares, hats;
    std::vector<float> energy;           ///< une valeur par battement de la grille, de 0 à 1
    std::vector<TrackSection> sections;
    /// Niveaux grave, médium et aigu, `kLevelRate` valeurs par seconde, de 0 à 255.
    std::array<std::vector<std::uint8_t>, 3> levels;
    static constexpr int kLevelRate = 100;
    bool corrected = false;              ///< la grille a été corrigée à la main
    int analysis = 1;                    ///< version de l'analyse qui l'a faite ; 1 se trompait au-dessus de 44,1 kHz

    static constexpr int kBeatsPerBar = 4;

    double beatAt(double seconds) const { return (seconds - firstBeat) * bpm / 60.0; }
    double secondsAt(double beat) const { return firstBeat + beat * 60.0 / bpm; }
    /// Dernière force d'un coup de cette famille à cet instant, qui retombe en `decay` secondes.
    static float pulse(const std::vector<TrackHit>& hits, double seconds, double decay);
    /// Énergie à cet instant, lissée entre deux battements.
    float energyAt(double seconds) const;
    /// Niveau d'une bande (0 grave, 1 médium, 2 aigu) à cet instant, de 0 à 1.
    float levelAt(int band, double seconds) const;

    // Corrections à la main (OBJ-360-114). Les parties proposées gardent leur rang de mesure.
    void shift(double beats) { firstBeat += beats * 60.0 / bpm; corrected = true; }
    /// Double (2) ou divise (0,5) le tempo.
    void scaleTempo(double factor);
    void setTempo(double value);

    nlohmann::json toJson() const;
    /// Lève une exception si le document n'est pas une carte de morceau.
    static TrackMap fromJson(const nlohmann::json& j);
};

/// Analyse un morceau. `samples` : mono, valeurs de -1 à 1. `progress` avance de 0 à 1 ; mettre
/// `cancel` à vrai interrompt l'analyse, qui rend alors une carte vide.
TrackMap analyzeTrack(const std::vector<float>& samples, int sampleRate,
                      std::atomic<float>* progress = nullptr, const std::atomic<bool>* cancel = nullptr);

} // namespace bbfx
