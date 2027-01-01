#pragma once

#include "../../core/Score.h"

#include <imgui.h>

#include <functional>
#include <optional>
#include <string>

namespace bbfx {

/// Le haut de la timeline : le morceau, et la partition du show en sections calées à la mesure
/// (OBJ-360-120, OBJ-360-121).
class ScoreTrack {
public:
    /// Place de la piste à l'écran, et échelle partagée avec le reste de la timeline.
    struct View {
        ImVec2 pos;
        float width = 0.0f, header = 0.0f;      ///< `header` : largeur de la colonne des noms, à gauche
        float pixelsPerBeat = 40.0f, scroll = 0.0f;
        float x(double beat) const { return pos.x + static_cast<float>(beat) * pixelsPerBeat - scroll; }
        double beat(float x) const { return (x - pos.x + scroll) / pixelsPerBeat; }
    };

    float height() const;
    void render(const View& view);
    void reset() { mSelected = -1; mDrag.reset(); }
    /// Fin d'image : une section glissée dont la piste n'est plus dessinée revient à sa place.
    void letGo();

    /// Modifie la partition d'un seul geste annulable.
    static void edit(const std::string& title, const std::function<void(Score&)>& change);
    /// Une section change de nom : pads, macros et actions de la timeline la suivent. Appelée aussi par l'annulation.
    static inline std::function<void(const std::string& from, const std::string& to)> onRename;
    /// Ajoute une section de huit mesures après la dernière.
    static void append();
    /// Va à cette section à la fin de la mesure en cours, et l'annule si on le redemande.
    static void jumpTo(const std::string& section);
    /// Boucle de la timeline sur cette section ; appelée par le menu.
    std::function<void(double from, double to)> onLoop;

    /// Point de l'écran d'une section, à cette part de sa longueur (tests).
    std::optional<ImVec2> pointOf(const std::string& section, float part = 0.5f) const;

private:
    void drawTrack(const View& view, float top) const;
    void drawSections(const View& view, float top);
    void menu();
    void lightMenu(int index);

    struct Drag {
        enum class Part { Whole, Left, Right } part;
        Score before;
        int index = 0;
        double grabbed = 0.0;       // battement saisi, depuis le début de la section
    };
    std::optional<Drag> mDrag;
    View mView;
    float mTop = 0.0f;
    int mSelected = -1;
    int mDrawnFrame = 0;            ///< dernière image d'ImGui où la piste a été dessinée
    char mName[96] = {};
};

} // namespace bbfx
