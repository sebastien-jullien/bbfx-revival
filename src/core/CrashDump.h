#pragma once

namespace bbfx {

/// À un arrêt brutal, garde l'état du programme dans `crashes\`, à côté des réglages : c'est ce qui permet
/// ensuite de savoir où il s'est arrêté. Les cinq derniers seulement. À appeler dès le lancement.
void keepCrashDumps();

} // namespace bbfx
