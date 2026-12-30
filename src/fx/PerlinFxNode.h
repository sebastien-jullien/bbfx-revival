#pragma once

#include "MeshFxNode.h"
#include "PerlinVertexShader.h"

namespace bbfx {

class PerlinFxNode : public MeshFxNode {
public:
    PerlinFxNode(const string& defaultMesh, const string& clonePrefix, const std::string& nodeName = "PerlinFxNode");
    void update() override;
    void restartAt(double seconds) override;
    std::string getTypeName() const override { return "PerlinFxNode"; }

protected:
    std::unique_ptr<SoftwareVertexShader> makeShader(const std::string& mesh, const std::string& clone) override;
};

} // namespace bbfx
