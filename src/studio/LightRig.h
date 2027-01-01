#pragma once

#include "LightLooks.h"

#include <nlohmann/json.hpp>

#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

/// Le parc de lumière du projet, hors des nœuds : gestes de conduite, noms des univers, fiches emportées.
namespace bbfx {

class LightRig {
public:
    static LightRig& instance();

    // ── Gestes, écrits en texte ──
    // look:Nom  look:Nom@8            rappelle un look, en `fade` battements ou en 8
    // blackout  blackout:on  :off     noir ; sans suite : l'inverse de maintenant
    // freeze    freeze:on    :off     le câble garde sa dernière valeur
    // flash     flash:2  flash:on  :off   éclat d'un battement, de deux, ou tenu jusqu'à ce qu'on le lâche
    // master:0.8                      niveau général, de 0 à 1
    /// Qui agit. Un noir ne se lève que par celui qui l'a fait, ou plus haut que lui : ni un top de la partition ni une lecture
    /// relancée ne rallument des lampes qu'une personne a éteintes.
    enum class By { score, take, person };
    By getBy() const { return mBy; }
    /// Tant qu'il existe, ce qui se joue vient de la partition ou d'une prise, pas d'une personne, même par un pad.
    class Acting {
    public:
        explicit Acting(By by) : mBefore(std::exchange(instance().mBy, by)) {}
        ~Acting() { instance().mBy = mBefore; }
        Acting(const Acting&) = delete;
        Acting& operator=(const Acting&) = delete;
    private:
        By mBefore;
    };
    /// Ce texte est un geste de lumière.
    static bool isAction(const std::string& action);
    /// L'exécute, `late` battements après son moment exact. Faux si ce n'est pas un geste ou si le look n'existe pas.
    /// `travels` faux : le fondu d'un look ne parcourt pas la scène (voir LightLooks::recall).
    bool play(const std::string& action, double late = 0.0, bool travels = true);
    /// Le même geste, fait par quelqu'un : une prise l'enregistre, les PC qui suivent le reçoivent. Pendant un export, il ne
    /// touche pas au film et prend effet à la fin.
    bool byHand(const std::string& action);

    /// Les gestes faits à la main depuis ce repère, qui avance.
    std::vector<std::string> since(std::uint64_t& mark) const;
    std::uint64_t getMark() const { return mMade; }
    /// L'état du pupitre, en gestes : de quoi le remettre ailleurs.
    std::vector<std::string> getState() const;
    /// Le même, précédé du dernier look rappelé, sans fondu : pour une prise ou un PC qui rejoint le spectacle.
    std::vector<std::string> getWholeState() const;
    /// Ce que le pupitre a en main, à rendre plus tard. Un éclat n'y est jamais : la touche qui le tenait est lâchée depuis.
    /// Pendant un export, c'est le pupitre qu'il rendra, pas celui du film.
    struct Levels { float master = 1.0f; bool blackout = false, frozen = false; By dark = By::score; };
    Levels getLevels() const { return isOutside() ? mOutside.levels : shown(); }
    void putBack(const Levels& levels);
    /// Qui a fait le noir qui est là : un PC qui rejoint le spectacle l'apprend de celui qui mène.
    void setDark(By by) { mDark = by; }
    /// PANIC ALL : le noir, sans gel ni éclat.
    void goDark() { putBack({getLevels().master, true, false, mBy}); }
    /// L'état que ce geste demande est déjà là : un pad de lumière s'allume d'après lui.
    bool isOn(const std::string& action) const;
    /// Une image : éclats comptés et fondus des looks.
    void advance(double beats);
    /// Met le pupitre dans l'état exact de ce battement : les gestes de la partition, rangés, et leur battement.
    void place(const std::vector<std::pair<double, std::string>>& cues, double beat);
    /// Un export part d'un pupitre neutre, sans appareil repéré, puis rend celui d'avant, avec les gestes faits entre-temps, et les
    /// appareils tels qu'ils étaient : l'export suivant est identique.
    void setAside(bool on);
    /// Plus aucun appareil repéré, y compris celui qu'un export garde de côté.
    void stopLocating();
    const std::string& getLook() const { return mLook; }    ///< le dernier rappelé

    // ── Looks : fichés dans LightLooks, annulables ici ──
    void storeLook(const std::string& name);
    void removeLook(const std::string& name);
    /// Refusé, avec un message, si le nom est pris ou se lirait comme une durée : « Drop@2 ».
    void renameLook(const std::string& from, const std::string& to);
    /// Où ce nom est écrit ailleurs : pads, partition, timeline. Appelé quand un look change de nom, et quand c'est annulé.
    std::function<void(const std::string& from, const std::string& to)> onRenamed;
    /// Le geste, avec le nouveau nom s'il rappelle ce look.
    static void renameInAction(std::string& action, const std::string& from, const std::string& to);
    /// Le look que ce geste rappelle, sans sa durée ; vide si c'en est un autre.
    static std::string lookOf(const std::string& action);
    void setTravel(const std::string& look, const std::string& travel);     ///< dans quel sens son fondu parcourt la scène
    /// Un nom libre : « Look 1 », « Look 2 »…
    static std::string freeLookName();
    /// La vignette d'un look : les lampes vues de face, à leur place et dans leur couleur au moment où il a été gardé.
    struct Dot { int x, y; unsigned rgb; bool operator==(const Dot&) const = default; };    ///< `x`, `y` de 0 à 100
    const std::vector<Dot>& pictureOf(const std::string& name) const;

    /// Change la limite d'éclats du projet. Annulable.
    static void setFlashLimit(float perSecond);

    // ── Projet ──
    double fade = 2.0;                                      ///< fondu d'un look, en battements, quand le geste n'en dit pas
    struct Note { std::string name, protocol = "artnet"; int remote = -1; };
    std::map<int, Note> universes;                          ///< nom d'un univers, et où il part d'habitude, sans adresse
    void clear();
    /// La clé `rig` du projet ; rien (null) quand il n'y a rien à garder.
    nlohmann::json save() const;
    /// Les fiches emportées, avant de construire les nœuds.
    static void loadProfiles(const nlohmann::json& rig);
    /// Le reste. `trusted` : ce projet a déjà l'accord d'envoi sur ce PC, sa limite d'éclats est donc connue de l'utilisateur.
    void load(const nlohmann::json& rig, bool trusted);

private:
    /// Un geste lu. `value` : fondu d'un look en battements, 1 ou 0 pour le noir et le gel, niveau du maître, durée d'un éclat (kHeld : tenu).
    struct Gesture { std::string kind, look; double value = 0.0; };
    std::optional<Gesture> read(const std::string& action, const Levels& now) const;
    static std::string write(const Gesture& gesture);
    void apply(const Gesture& gesture, double late, By by, bool travels = true);
    void flash(double beats);
    bool isOutside() const { return mAside && mBy == By::person; }      // une personne agit pendant un export
    Levels shown() const;
    void show(const Levels& levels);
    static std::pair<std::string, std::string> split(const std::string& action);
    using Pictures = std::map<std::string, std::vector<Dot>>;
    static std::vector<Dot> takePicture();
    void changeLooks(const std::string& title, const std::function<void()>& change);
    static nlohmann::json written(const Pictures& pictures);

    std::string mLook, mLookBefore;
    Pictures mPictures;
    double mFlashLeft = 0.0;                                // battements qui restent à l'éclat : 0 éteint, kHeld tenu
    By mBy = By::person, mDark = By::score;                 // qui agit ; qui a fait le noir
    std::deque<std::string> mGestures;                      // les derniers faits à la main
    std::uint64_t mMade = 0;
    bool mAside = false;
    /// Le pupitre pendant l'export : celui d'avant, puis ce que des personnes y font. Il prend sa place à la fin.
    struct Outside { Levels levels; bool flash = false; std::optional<Gesture> look; std::string located; int lamp = -1; } mOutside;
    LightLooks mHeld;                                       // tout ce qu'un look peut changer, avant l'export
};

} // namespace bbfx
