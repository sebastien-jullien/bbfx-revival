#pragma once

#include <set>
#include <string>
#include <vector>

namespace bbfx {

/// Code Lua que l'utilisateur a écrit ou accepté sur ce PC.
///
/// Un nœud Lua peut lire, écrire et effacer des fichiers. Un nœud qui sort d'un fichier n'exécute donc son
/// code que s'il figure ici ; sinon il l'affiche, sans rien faire, jusqu'à un accord (constat 4 de l'audit).
/// Seules des empreintes sont gardées, une par ligne, dans `known_code.txt` à côté des réglages.
class KnownCode {
public:
    static KnownCode& instance();

    bool knows(const std::string& source);
    /// Pour cette séance : ce qui a été tapé, copié ou annulé reste utilisable avant tout enregistrement.
    void learn(const std::string& source);
    /// Pour les suivantes : à l'enregistrement d'un projet, et après un accord.
    void keep();

private:
    std::set<std::string> mPrints;
    std::vector<std::string> mNew;
    bool mRead = false;

    void read();
};

} // namespace bbfx
