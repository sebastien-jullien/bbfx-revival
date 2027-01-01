#pragma once

#include <sol/forward.hpp>

#include <functional>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace bbfx {

/// Tous les presets, à glisser dans la scène : les effets par famille, les scènes, ceux de l'utilisateur, ceux des
/// plugins, et ceux d'avant la 3.6 rangés sous « Classics ».
class PresetBrowserPanel {
public:
    explicit PresetBrowserPanel(sol::state& lua) : mLua(lua) {}

    void render();
    /// Ce preset a été réécrit : il sera relu.
    void forget(const std::string& name) { mRead.erase(name); mSorted = false; }

    /// Tout est lu et rangé (les scripts se lisent quelques-uns par image).
    bool isSorted() const { return mSorted; }
    /// Un groupe, de haut en bas, et le nombre de ses presets.
    std::vector<std::pair<std::string, std::size_t>> groups() const;
    void search(const std::string& words) { mSearch = words; }

    using WheelToggleCb = std::function<void(const std::string& presetName, bool add)>;
    using WheelCheckCb = std::function<bool(const std::string& presetName)>;
    void setWheelCallbacks(WheelToggleCb toggle, WheelCheckCb check) {
        mWheelToggle = std::move(toggle);
        mWheelCheck = std::move(check);
    }

private:
    struct Preset {
        std::string key;            ///< nom de fichier, ou nom complet donné par un plugin
        std::string title, about;
        std::string words;          ///< ce que la recherche parcourt
    };
    enum class Group { Effects, Scenes, Mine, Plugins, Classics };
    /// Groupe, famille, presets.
    using Tree = std::map<Group, std::map<std::string, std::vector<Preset>>>;

    void sort();
    /// Relève les presets qui répondent à la recherche, quand elle, la langue ou l'arbre a changé.
    void find();
    /// Ce preset répond à la recherche, dans la langue affichée ou en anglais.
    bool matches(const std::string& family, const Preset& one) const;
    void renderFamily(const std::string& family, const std::vector<Preset>& presets);
    void renderPreset(const Preset& preset);
    void renderMenu(const std::string& key);
    static const char* titleOf(Group group);

    struct Read { Group group = Group::Classics; std::string family; Preset preset; };
    sol::state& mLua;
    std::map<std::string, Read> mRead;                  // ce que dit chaque script, lu une fois
    std::vector<std::string> mListed, mPlugged;         // les noms rangés dans l'arbre
    Tree mTree;
    bool mSorted = false;
    double mNextLook = 0.0;
    std::string mSelected, mSearch;
    std::string mFoundFor;                              // la recherche dont `mFound` est la réponse
    unsigned mFoundLanguage = 0;
    std::set<std::pair<std::string, std::string>> mFound;       // famille et preset qui répondent
    WheelToggleCb mWheelToggle;
    WheelCheckCb mWheelCheck;
};

} // namespace bbfx
