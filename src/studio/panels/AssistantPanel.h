#pragma once

#include "../assistant/Assistant.h"

#include <imgui.h>

#include <chrono>
#include <functional>
#include <set>
#include <string>
#include <vector>

namespace bbfx {

/// La conversation avec l'assistant : ce qu'on lui demande, ce qu'il répond, ce qu'il fait, et les accords qu'il attend.
class AssistantPanel {
public:
    /// Ce que le panneau demande au reste du Studio.
    struct Host {
        std::function<void(const std::string& name)> showPanel, showNode;
        std::function<void(const std::string& page, const std::string& section)> showPage;
        std::function<void()> settings;                         ///< ouvre ses réglages
        std::function<void(std::function<void()>)> later;       ///< fait ceci entre deux images
    };
    AssistantPanel(assistant::Assistant& assistant, assistant::Tools& tools, Host host);

    void render(bool* open);
    /// En mode Performance : dans une bande à droite, à côté de l'image.
    void renderBeside(bool* open, float width);
    static float widthBeside();
    /// Les accords demandés par un autre programme, ou par une conversation qu'on ne voit pas.
    void renderCards();
    /// Le curseur va dans le champ de saisie à la prochaine image.
    void focus() { mFocus = true; }
    /// La liste des conversations, à la place de celle qu'on lit.
    void showList(bool on) { mListed = on; }
    void openSettings() { mHost.settings(); }
    /// Écrit dans le champ de saisie, sans rien envoyer.
    void write(const std::string& text);

private:
    void renderInside();
    void renderHead();
    void renderList();
    void renderTalk();
    void renderStart();
    void renderFoot();
    void renderSetUp();
    void drawMine(const assistant::Message& message) const;
    void drawAnswer(const assistant::Message& message, bool last);
    void drawPiece(const assistant::Piece& piece, int index);
    void drawCard(const assistant::Card& card);
    void askAll(const char* id, const std::string& name);
    void send(const std::string& text);
    void follow(const std::string& link);

    assistant::Assistant& mAssistant;
    assistant::Tools& mTools;
    Host mHost;

    std::vector<char> mInput = std::vector<char>(16384, 0);
    std::string mWritten;                                       // la question en cours, telle qu'à la dernière image de saisie
    bool mFocus = false, mListed = false, mAtEnd = true;
    float mFoot = 90.0f;                                        // place prise par le bas du panneau, à l'image d'avant
    std::set<int> mDrawn;                                       // cartes montrées dans la conversation à cette image

    // Hauteur de chaque message déjà dessiné : ce qui est hors de la vue n'est pas refait.
    std::vector<float> mHeights;
    std::string mMeasured;
    float mWidth = 0.0f, mSize = 0.0f;

    std::vector<assistant::Conversations::Line> mLines;
    unsigned mListVersion = 0;
    char mSearch[128] = {}, mTitle[128] = {};
    std::string mSearched, mChosen;

    std::vector<std::string> mStarters;
    std::chrono::steady_clock::time_point mStartersAt{};
};

} // namespace bbfx
