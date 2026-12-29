#pragma once

// Langue de l'interface. Le code garde ses textes en anglais ; ils servent de clé dans
// resources/lang/<code>.json. Un texte sans traduction s'affiche en anglais.
//
//   ImGui::TextUnformatted(tr("Nothing selected"));
//   ImGui::Button(trLabel("Save"));            // « Enregistrer###Save » : même identité dans toutes les langues
//   static const char* kModes[] = {trLater("Loop"), trLater("Once")};   // traduit plus tard, par tr(kModes[i])
//
// Ce que lisent les projets et Lua (noms de nœuds, d'entrées, de réglages) n'est jamais remplacé :
// nodeName et portName ne servent qu'à l'affichage.

#include "PlainText.h"

#include <atomic>
#include <filesystem>
#include <initializer_list>
#include <map>
#include <format>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#if defined(__GNUC__)
#define BBFX_KEEPS_FORMAT __attribute__((format_arg(1)))   // g++ contrôle encore les « %s » du texte anglais
#else
#define BBFX_KEEPS_FORMAT
#endif

namespace bbfx {

class Language {
public:
    struct Choice {
        std::string code;      // « fr »
        std::string name;      // « Français », dans sa propre langue
    };

    static Language& instance();
    ~Language();

    /// Lit les langues présentes dans un dossier. L'anglais est toujours là.
    void find(const std::filesystem::path& folder);
    const std::vector<Choice>& choices() const { return mChoices; }

    /// Première langue présente parmi celles que le système demande (« fr-CA » prend « fr »), sinon l'anglais.
    std::string pick(const std::vector<std::string>& wanted) const;

    /// Passe à une langue tout de suite. Rend faux si son fichier est absent ou illisible : l'anglais reste.
    bool use(const std::string& code);
    const std::string& code() const;
    /// Change à chaque appel de use : un panneau qui garde un texte le refait alors.
    unsigned version() const { return mVersion; }

    const char* text(std::string_view english) const;          // nul sans traduction
    const char* label(std::string_view english) const;         // nul sans traduction
    const char* key(std::string_view english) const;           // touche du clavier ; nul sans traduction
    const char* plural(long long n, const char* one, const char* many) const;
    /// Nom affiché d'une sorte de nœud, et d'une entrée, d'une sortie ou d'un réglage de ce nœud.
    std::string nodeName(const std::string& type) const;
    std::string portName(const std::string& type, const std::string& port) const;
    /// Aide dans la langue choisie ; `english` est celle du programme.
    std::string nodeHelp(const std::string& type, const std::string& english) const;
    std::string portHelp(const std::string& type, const std::string& port, const std::string& english) const;
    /// Bulle d'une entrée : son aide, puis son nom technique quand l'interface en montre un autre.
    std::string portTip(const std::string& type, const std::string& port, const std::string& english) const;
    /// Bulle d'un nœud : à quoi il sert, puis sa sorte quand l'interface en montre un autre nom.
    std::string nodeTip(const std::string& type) const;
    /// Nom d'une sorte de nœud, pour un libellé : la sorte reste son identité.
    std::string nodeLabel(const std::string& type) const;
    /// Valeur d'un réglage à choix (« sine », « bounce »), telle qu'on la lit.
    std::string choiceName(const std::string& type, const std::string& value) const;
    std::string choiceLabel(const std::string& type, const std::string& value) const { return choiceName(type, value) + "###" + value; }
    /// Nom d'une commande de scène ; `label` est celui que la scène lui donne.
    std::string knobName(const std::string& id, const std::string& label) const;
    /// Partie d'un morceau : « Verse 2 » se lit « Couplet 2 ». Un nom donné par l'utilisateur reste tel quel.
    std::string partName(const std::string& name) const;
    std::string partLabel(const std::string& name) const { return partName(name) + "###" + name; }
    /// L'inverse, pour un nom écrit à la main : « Couplet 2 » est « Verse 2 ». Ce qui n'est pas une partie connue reste tel quel.
    std::string partCalled(const std::string& shown) const;
    /// Une autre langue qui complète celle-ci : les traductions d'un plugin.
    void add(const std::string& owner, const std::filesystem::path& folder);
    void remove(const std::string& owner);

    /// Où chercher un mot, dans les deux langues : chaque texte, sa traduction, et ce que veulent dire ses mots.
    /// « feu » trouve ainsi « Fire Bull », et « lumière » trouve `LightRigNode`.
    std::string searchable(std::initializer_list<std::string_view> texts) const;
    /// La même chose dans toutes les langues livrées, quelle que soit celle de l'interface : l'assistant cherche avec les mots de l'utilisateur.
    std::string searchableEverywhere(std::initializer_list<std::string_view> texts) const;

    /// La traduction d'un texte, sans noter qu'elle manque ; nul s'il n'y en a pas.
    const char* known(std::string_view english) const;
    /// Tous les textes anglais qu'une langue livrée traduit.
    std::vector<std::string> englishTexts() const;
    /// Pendant un essai : garde chaque texte demandé qui n'a pas de traduction.
    void watchMissing(bool on);
    std::vector<std::string> missing() const;

private:
    struct Table;
    struct Added { std::string owner; std::filesystem::path folder; };

    Language();
    void rebuild();

    std::filesystem::path mFolder;
    std::vector<Choice> mChoices;
    std::vector<Added> mAdded;
    std::string mCode = "en";
    // Un texte rendu reste valable jusqu'à l'arrêt : les tables d'avant sont gardées.
    std::vector<std::unique_ptr<Table>> mTables;
    const Table* mTable = nullptr;
    std::unique_ptr<Table> mEnglish;                                    // aide des nœuds, écrite en anglais
    mutable std::map<std::string, std::unique_ptr<Table>> mOthers;      // les autres langues, lues à la demande
    const Table& other(const std::string& code) const;
    static void gather(const Table& table, std::string_view text, std::string& all);
    unsigned mVersion = 1;
    std::atomic<bool> mWatching = false;
    mutable std::mutex mMissingLock;
    mutable std::set<std::string, std::less<>> mMissing;
};

/// Texte affiché, dans la langue choisie.
BBFX_KEEPS_FORMAT const char* tr(const char* english);
std::string tr(const std::string& english);

/// Libellé d'un bouton, d'une fenêtre, d'un réglage : le texte change, l'identité reste.
const char* trLabel(const char* english);
std::string trLabel(const std::string& english);

std::string trFilled(const char* english, std::format_args parts);

/// Raccourci tel qu'il est écrit sur les touches : « Ctrl+Shift+H » se lit « Ctrl+Maj+H ».
const char* trKeys(const char* keys);

/// Texte à trous : trWith("Converting {}... You can go on working.", name).
template <class... Parts>
std::string trWith(const char* english, const Parts&... parts) { return trFilled(english, std::make_format_args(parts...)); }

/// Marque un texte traduit plus tard, pour que le contrôle des langues le trouve.
constexpr const char* trLater(const char* english) { return english; }

/// Singulier ou pluriel, selon le nombre : trCount(n, "%d node", "%d nodes").
const char* trCount(long long n, const char* one, const char* many);
/// Le même, le nombre écrit dedans.
std::string trCounted(long long n, const char* one, const char* many);

} // namespace bbfx
