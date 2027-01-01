#pragma once

#include <filesystem>
#include <string>

namespace bbfx {

/// Emplacements personnels de l'utilisateur, tous décidés ici.
///
/// La variable d'environnement `BBFX_USER_DIR` les remplace tous par un seul dossier :
/// les tests ne touchent ni aux réglages, ni aux projets, ni au cache de l'utilisateur
/// (OBJ-353-204). Elle empêche aussi d'enregistrer l'association `bbfx://`.
class UserPaths {
public:
    /// Vrai si `BBFX_USER_DIR` est définie.
    static bool isOverridden();

    /// Réglages : `%APPDATA%\BBFx`, ou `<BBFX_USER_DIR>\settings`.
    static std::filesystem::path settingsDir();

    /// Documents : `Documents\BBFx`, ou `<BBFX_USER_DIR>\documents`.
    static std::filesystem::path documentsDir();

    /// Fichier de réglage `name`. La première fois, reprend celui que les versions d'avant
    /// laissaient à côté du programme.
    static std::filesystem::path settingsFile(const std::string& name);

    /// Sous-dossier de `documentsDir`, créé au besoin : `recordings`, `exports`, `presets`…
    static std::filesystem::path documentsDir(const std::string& folder);

    /// Nom de fichier daté qui n'existe pas encore dans `folder` : rien n'est jamais écrasé.
    static std::filesystem::path datedFile(const std::filesystem::path& folder, const std::string& extension);

    /// Met en place un fichier écrit à côté : il est d'abord posé sur le disque, puis il prend la place de
    /// l'autre. Une coupure de courant laisse l'ancien ou le nouveau, jamais un fichier vide.
    static void putInPlace(const std::filesystem::path& draft, const std::filesystem::path& file);
    /// Écrit un fichier entier à côté, puis le met en place. Faux si le disque l'a refusé : l'ancien reste alors intact.
    static bool writeWhole(const std::filesystem::path& file, const std::string& content);

    /// Dossier du programme, où se trouvent `lua`, `resources` et `data`. On n'y écrit jamais.
    static std::filesystem::path programDir();

    /// Dossier des sources quand le programme y a été compilé, sinon vide : les contenus se lisent alors là.
    static std::filesystem::path sourceDir();

    /// Le programme lui-même.
    static std::filesystem::path programFile();

    /// Pendant les essais, une erreur fatale s'écrit au journal au lieu d'ouvrir une fenêtre qui attend un clic.
    static void keepErrorsInLog();

    /// Se place dans le dossier du programme, quel que soit l'endroit d'où il est lancé.
    static void enterProgramDir();

    /// Chemin reçu en ligne de commande : relatif au dossier de lancement s'il y existe,
    /// sinon au dossier du programme.
    static std::string fromCommandLine(const std::string& argument);
    /// Chemin d'une adresse `file://`, telle que la donnent certains bureaux de Linux.
    static std::string fromFileUrl(const std::string& url);
    /// Fichier à écrire, demandé en ligne de commande : relatif au dossier de lancement.
    static std::string outputFromCommandLine(const std::string& argument);

    /// Cache et historique de console : `~\.bbfx`, ou `<BBFX_USER_DIR>\cache`.
    static std::filesystem::path cacheDir();
};

} // namespace bbfx
