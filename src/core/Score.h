#pragma once

#include <nlohmann/json_fwd.hpp>

#include <string>
#include <vector>

namespace bbfx {

/// Un plan de caméra lancé dans une section, compté en battements depuis son début.
struct ScoreShot {
    std::string node;
    double beat = 0.0;
    bool operator==(const ScoreShot&) const = default;
};

/// Le motif qu'un séquenceur joue pendant une section.
struct ScorePattern {
    std::string node, pattern;
    bool operator==(const ScorePattern&) const = default;
};

/// Une partie du show, en mesures : elle reste juste si le morceau ou son tempo change.
struct ScoreSection {
    std::string name;
    int bar = 0, bars = 8;
    float hue = 0.0f;
    std::string scene;                  ///< nom d'une scène ; vide : celle d'avant continue
    std::string transition = "cut";
    double transitionBeats = 0.0;       ///< de 0 à 32 : huit mesures
    std::vector<ScoreShot> shots;       ///< par ordre d'entrée
    std::vector<ScorePattern> patterns;

    double start() const;               ///< en battements
    double length() const;
    bool operator==(const ScoreSection&) const = default;
};

/// Un top : une action lancée à un moment du show.
struct ScoreCue {
    std::string action;
    std::string on = "beat";            ///< `beat`, `section`, ou un coup détecté : `kick`, `snare`, `hat`
    double beat = 0.0;                  ///< depuis le début du morceau, ou de la section si elle est nommée
    std::string section;
    bool every = false;                 ///< à chaque coup détecté, au lieu du premier
    bool operator==(const ScoreCue&) const = default;
};

/// La partition d'un projet : sections et tops.
class Score {
public:
    static constexpr int kBeatsPerBar = 4;

    std::vector<ScoreSection> sections;     ///< par ordre de mesure, sans chevauchement
    std::vector<ScoreCue> cues;

    /// La partition du projet ouvert.
    static Score& instance();

    bool empty() const { return sections.empty() && cues.empty(); }
    void clear() { *this = {}; }
    /// Section jouée à ce battement, ou -1.
    int sectionAt(double beat) const;
    int find(const std::string& name) const;
    /// Battements où ce top se lance, d'après la carte du morceau pour les coups détectés.
    std::vector<double> instants(const ScoreCue& cue) const;

    // Édition. Chacune garde l'ordre et l'absence de chevauchement.
    /// Ajoute une section ; celles qui la gênent sont repoussées. Rend son rang.
    int insert(ScoreSection section);
    /// Copie une section juste après elle, ou à cette mesure, avec cette longueur.
    int duplicate(int index, int bar = -1, int bars = 0);
    /// Place et longueur possibles entre les voisines, au plus près de ce qui est demandé.
    void place(int index, int bar, int bars);
    /// Remet une section à cette mesure ; celles qui la gênent sont repoussées. Ses tops la suivent. Rend son rang.
    int move(int index, int bar, int bars);
    void rename(int index, const std::string& name);
    void erase(int index);
    /// Nom libre dérivé de celui-ci.
    std::string freeName(const std::string& wanted, int except = -1) const;
    /// Un nœud ou une scène change de nom : la partition le suit.
    void renameNode(const std::string& from, const std::string& to);

    nlohmann::json toJson() const;
    /// Lève une exception si le document n'est pas une partition.
    static Score fromJson(const nlohmann::json& j);
    bool operator==(const Score&) const = default;
};

/// Passages d'une scène à l'autre.
const std::vector<std::string>& transitionNames();

} // namespace bbfx
