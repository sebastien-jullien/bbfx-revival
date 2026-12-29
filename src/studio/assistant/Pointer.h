#pragma once

#include <chrono>
#include <initializer_list>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

struct ImGuiTestEngine;
struct ImGuiTestItemList;

namespace bbfx::assistant {

/// À appeler juste avant une liste sans texte à côté (« ##clock ») : ce qu'on y lit lui sert de nom.
/// Des textes anglais, montrés dans la langue de l'interface. Ne coûte rien tant que rien n'est cherché.
void nameItem(const char* id, std::initializer_list<const char*> texts);

/// Retrouve un bouton ou un réglage dans un panneau, le fait venir à l'écran et l'entoure quelques secondes.
/// Les éléments d'une fenêtre sont ceux que relève ImGui Test Engine, avec leur texte et leur place.
class Pointer {
public:
    Pointer();
    ~Pointer();

    enum class State { Idle, Searching, Found, Missing };

    /// `window` : titre anglais de la fenêtre ; `label` : ce qu'on lit à l'écran, ou l'anglais ;
    /// `ids` : fins possibles d'un identifiant sans texte (« _position.x »), pour un réglage de l'Inspecteur.
    void show(std::string window, std::string label, std::vector<std::string> ids = {});
    State state() const { return mState; }
    /// Les textes vus dans la fenêtre pendant la recherche.
    const std::set<std::string>& seen() const { return mSeen; }
    /// Pendant le dessin de l'interface, une fois les panneaux dessinés.
    void draw(ImGuiTestEngine* engine);

private:
    void stop(ImGuiTestEngine& engine);
    int fit(const char* label) const;           // 0 : rien à voir ; plus c'est haut, mieux c'est

    const std::string& nameOf(unsigned id, unsigned parent);

    using Clock = std::chrono::steady_clock;
    State mState = State::Idle;
    std::string mWindow, mLabel;
    std::vector<std::string> mIds;
    std::set<std::string> mSeen;
    std::vector<std::string> mTexts;            // nos textes anglais, pour nommer les listes déroulantes
    std::map<unsigned, std::string> mNames;     // les noms trouvés, par identité
    std::unique_ptr<ImGuiTestItemList> mItems;
    int mFrames = 0;
    bool mBrought = false;
    bool mAnew = false;                         // une autre recherche commence : oublier les éléments de la précédente
    Clock::time_point mUntil;
};

} // namespace bbfx::assistant
