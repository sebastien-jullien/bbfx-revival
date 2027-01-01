#pragma once

#include <sol/forward.hpp>

#include <string>

union SDL_Event;

namespace bbfx {

class StudioApp;

/// Accès réservés aux tests, ajoutés à la table Lua `dbg` : avancer image par image,
/// lire l'état du graphe et de l'éditeur, rendre un code de sortie.
/// Lecture d'état seulement : aucun test n'agit par un chemin que l'interface n'a pas.
class TestHooks {
public:
    static void install(sol::state& lua, StudioApp* app);

    /// Avance le test en cours d'une image. Appelé par la boucle principale entre deux
    /// images, là où créer et détruire des nœuds est permis.
    static void runFrame(sol::state& lua);

    /// Compte une exception rattrapée par la boucle principale : elle ne ferme pas le
    /// Studio, mais elle fait échouer les tests.
    static void noteFrameError(const char* what);

    /// Marque des touches et des gestes qu'un essai envoie, dans `common.reserved`.
    static constexpr unsigned kFromTest = 0x42424678;
    /// Une touche ou un geste de souris venu du PC pendant un essai : il ne doit rien y changer.
    static bool isStray(const SDL_Event& event);

    /// Les entrées de l'image sont relevées, l'interface va les lire : la souris d'un essai passe après la vraie.
    static void beforeInterface();

    /// Relève tous les textes que l'interface dessine à l'image suivante ; `shownText` les rend une fois cette image finie.
    static void readText();
    static const std::string& shownText();
    /// Ce que voit un clic d'essai : taille de l'interface, état de la fenêtre, fenêtres dessinées. Écrit au journal quand un essai de clics échoue.
    static std::string screenState();

    /// L'interface vient d'être dessinée : prend l'image de la fenêtre si un test l'a demandée.
    static void frameDrawn(int width, int height);
};

} // namespace bbfx
