#pragma once

#include "../../core/GraphicsMemory.h"

#include <functional>
#include <string>

namespace bbfx {

/// Fenêtre de mesure : ce que coûte l'image, et ce qui la coûte (OBJ-360-401).
class MeterPanel {
public:
    ~MeterPanel() { show(false); }
    /// Le détail n'est mesuré que fenêtre ouverte.
    void show(bool on);
    void render();
    /// Choisit un nœud dans le graphe.
    std::function<void(const std::string&)> onChoose;

private:
    bool mShown = false;
    bool mFrozen = false;
    std::optional<GraphicsMemory> mMemory;      // relevée deux fois par seconde
    unsigned mMemoryAge = 0;
};

} // namespace bbfx
