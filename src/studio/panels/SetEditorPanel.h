#pragma once

#include <nlohmann/json_fwd.hpp>

#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace bbfx {

/// Set Editor : liste ordonnée de projets joués l'un après l'autre, chacun avec sa durée, son
/// tempo et sa façon de passer au suivant. La liste est gardée d'un lancement à l'autre et
/// s'enregistre dans un fichier à elle.
class SetEditorPanel {
public:
    struct Segment {
        std::string name = "Untitled";
        std::string source;              // projet à ouvrir ; vide : la scène en place continue
        int durationBars = 32;
        float bpm = 120.0f;
        std::string transition = "cut";  // cut, crossfade, fade_in, fade_out : passage au suivant
        int transitionBeats = 4;
        std::string notes;
        int key = 0;                     // identité de la ligne à l'écran, jamais enregistrée
    };

    /// Ce que le panneau demande au Studio.
    struct Host {
        std::function<void(std::function<void()>)> leave; // propose d'enregistrer le projet en place, puis continue
        std::function<void(const Segment&)> open;         // ouvre le projet, puis pose le tempo
        std::function<void()> hold;                       // garde l'image montrée
        std::function<void(float, float)> veil;           // part de l'image gardée, part de noir
        std::function<std::string(bool)> chooseSet;       // fichier à ouvrir, ou à écrire (vrai)
        std::function<std::string()> chooseProject;
    };
    void setHost(Host host) { mHost = std::move(host); }

    void render();
    /// Fait avancer la lecture. `beats` : battements passés depuis l'image précédente.
    void update(double beats);

    void play(int from = 0);
    void stop();
    /// Termine tout de suite le passage en cours : l'image revient, la lecture continue.
    void skipFade();
    bool isPlaying() const { return mPlaying; }
    /// Pendant la lecture, passe au segment suivant ou précédent, avec sa transition. À l'arrêt,
    /// choisit celui d'où la lecture partira.
    void step(int direction);

    int getCurrentSegment() const { return mCurrent; }
    double getElapsedBeats() const { return mElapsed; }

    nlohmann::json toJson() const;
    void fromJson(const nlohmann::json& set);
    bool saveSet(const std::string& path) const;
    bool loadSet(const std::string& path);
    /// Fichier où la liste est gardée d'un lancement à l'autre ; relu tout de suite s'il existe, mis de côté s'il est illisible.
    void keepIn(const std::string& path);

private:
    /// Le bouton Play Set : un set qui ouvre des projets demande d'abord ce que devient celui en place.
    void start();
    void go(int index);
    void enter(int index, const std::string& transition, int beats);
    void renderSegment(int index);
    void keep();
    /// Remplace la liste par celle d'un fichier, ou dit pourquoi non.
    void openList(const std::string& path);
    std::string textOf(int indent = -1) const;

    Host mHost;
    std::vector<Segment> mSegments;
    std::string mKeptPath, mKept;
    std::string mOnDisk, mAsked;        ///< la liste telle qu'un fichier choisi la garde ; celui qu'on demande à ouvrir
    int mCurrent = 0;
    bool mPlaying = false;
    double mElapsed = 0.0;      // battements passés dans le segment
    int mLeavingTo = -1;        // fondu au noir en cours vers ce segment ; la taille de la liste : la fin
    double mLeft = 0.0;
    double mArrival = 0.0, mArrived = 0.0;   // longueur de l'arrivée en fondu, et ce qui en est passé
    bool mArriveFromBlack = false;
    int mWait = 0;              // images laissées à la nouvelle scène pour se poser
    int mLastKey = 0;
    int mDragged = 0;           // ligne déplacée par l'appui en cours : la lâcher ne l'ouvre pas
    std::pair<int, int> mSwap{-1, -1};      // deux lignes à échanger, une fois la liste dessinée
};

} // namespace bbfx
