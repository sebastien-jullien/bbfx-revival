#pragma once

#include "MeshFxNode.h"
#include "PerlinVertexShader.h"

namespace bbfx {

class PerlinFxNode : public MeshFxNode {
public:
    PerlinFxNode(const string& defaultMesh, const string& clonePrefix, const std::string& nodeName = "PerlinFxNode");
    void update() override;
    std::string getTypeName() const override { return "PerlinFxNode"; }
    /// Usage par script, sans objet du graphe : déforme une copie du maillage sous le nom donné
    /// à la construction. Le script crée lui-même l'objet qui la montre.
    void deformOwnCopy();

protected:
    std::unique_ptr<SoftwareVertexShader> makeShader(const std::string& mesh, const std::string& clone) override;
};

} // namespace bbfx
