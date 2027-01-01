#pragma once

#include "MeshFxNode.h"

namespace bbfx {

/// Tord, fond, tranche, brise ou fait respirer l'objet relié. Les mesures sont en parts de l'objet : le même réglage
/// convient à un caillou et à une façade. Écoute la musique sans lien.
class DeformNode : public MeshFxNode {
public:
    explicit DeformNode(const std::string& name);
    void update() override;
    void restartAt(double) override { mBeat = 1e12; }       // la prochaine image se recale sur le battement
    std::string getTypeName() const override { return "DeformNode"; }

    /// Ce que la déformation reçoit à chaque image.
    struct Shape {
        int kind = 0;
        bool creased = false;           // le bruit d'avant la 3.9
        float amount = 0.0f, detail = 0.0f, time = 0.0f, jolt = 0.0f;
        std::array<float, 64> bands{};
    };

protected:
    std::unique_ptr<SoftwareVertexShader> makeShader(const std::string& mesh, const std::string& clone) override;

private:
    double mTime = 0.0, mBeat = 0.0;
};

} // namespace bbfx
