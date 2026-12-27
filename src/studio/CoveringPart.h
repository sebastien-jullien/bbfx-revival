#pragma once

#include <imgui.h>

namespace bbfx {

/// Partie d'une image à montrer pour qu'elle remplisse une surface sans être déformée, bords coupés au
/// besoin. Une seule règle pour la vue 3D, le mode Performance et les sorties vers les projecteurs.
struct CoveringPart {
    ImVec2 from{0.0f, 0.0f}, to{1.0f, 1.0f};   ///< coins opposés, de 0 à 1

    CoveringPart(float imageWidth, float imageHeight, float width, float height) {
        if (imageWidth <= 0.0f || imageHeight <= 0.0f || width <= 0.0f || height <= 0.0f) return;
        const float shape = (width / height) / (imageWidth / imageHeight);
        if (shape < 1.0f) {   // surface plus étroite : la gauche et la droite dépassent
            from.x = (1.0f - shape) * 0.5f;
            to.x = 1.0f - from.x;
        } else {
            from.y = (1.0f - 1.0f / shape) * 0.5f;
            to.y = 1.0f - from.y;
        }
    }
};

} // namespace bbfx
