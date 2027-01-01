#pragma once

#include <functional>
#include <string>
#include <vector>

namespace bbfx {

/// Dessine un texte Markdown dans la région ImGui en cours : titres, gras, italique, code, liens, listes à plusieurs
/// niveaux, citations, tableaux, blocs de code et traits. Le reste s'affiche tel quel, coupé à la largeur disponible.
class MarkdownRenderer {
public:
    /// Suit un lien. Sans elle, les adresses http et https s'ouvrent dans le navigateur, et rien d'autre.
    using OnLink = std::function<void(const std::string& url)>;
    /// Ce texte sans les caractères que la police n'a pas : le plus proche les remplace, ou rien.
    static std::string printable(const std::string& text);
    /// Pour les essais : les bouts d'une ligne tels qu'ils seront dessinés, et les cases d'une ligne de tableau.
    struct Piece { std::string text, url; bool italic; };
    static std::vector<Piece> pieces(const std::string& line);
    static std::vector<std::string> cellsOf(const std::string& line);
    static void draw(const std::string& markdown, const OnLink& onLink = {});
};

} // namespace bbfx
