#pragma once

struct SDL_Window;

namespace bbfx {

/// À un arrêt brutal, garde l'état du programme dans `crashes\`, à côté des réglages : c'est ce qui permet
/// ensuite de savoir où il s'est arrêté. Les cinq derniers seulement. À appeler dès le lancement.
///
/// Les lampes s'éteignent avant toute fin que le programme ne choisit pas : faute, fenêtre de console fermée, terminal fermé.
void keepCrashDumps();

/// Fin de la session Windows ou arrêt du PC : la même chose. Seule une fenêtre l'apprend, celle-ci. Sans effet sous Linux, où
/// la fin de session ferme le programme par un signal.
void watchSessionEnd(SDL_Window* window);

} // namespace bbfx
