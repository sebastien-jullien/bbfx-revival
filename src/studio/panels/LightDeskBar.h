#pragma once

#include <functional>
#include <string>
#include <vector>

struct ImDrawList;
struct ImVec2;

namespace bbfx {

/// La tête du pupitre : envoi, maître, noir, gel, éclat, limite d'éclats, looks. La même dans le panneau Lights et en mode Performance.
class LightDeskBar {
public:
    void render();
    /// Faux tant que le projet n'a rien à éclairer et que rien ne part : le mode Performance ne la montre pas.
    static bool isNeeded();
    /// Fin d'image, barre dessinée ou non : l'éclat s'éteint dès que le bouton Flash n'est plus tenu.
    static void letGo();

    /// Pose ces gestes sur des pads libres ; rend la page où ils sont.
    std::function<int(const std::vector<std::string>& actions)> toPads;
    std::function<bool(const std::string& action)> isOnPad;
    /// Prévenu de la place de chaque élément dessiné.
    std::function<void(const char* name)> noted;

    /// La vignette d'un look, à cette place.
    static void drawLook(ImDrawList& list, ImVec2 from, ImVec2 to, const std::string& look);

private:
    void renderSending();
    void renderLevels();
    void renderFlashLimit();
    void renderLooks();
    void putOnPads(const std::vector<std::string>& looks) const;
    void note(const char* name) const { if (noted) noted(name); }

    double mFadeBefore = 0.0;
    float mWantedLimit = 0.0f;          // limite demandée, le temps de la question
    bool mAskLimit = false;             // la question est à ouvrir
    std::string mRenamed, mNewName;     // look dont on change le nom
};

} // namespace bbfx
