#pragma once

#include "../core/AnimationNode.h"
#include "../core/Pace.h"
#include "../core/ParamSpec.h"
#include <OgreMaterial.h>
#include <OgreGpuProgramParams.h>
#include <string>
#include <vector>

namespace Ogre {
    class SceneManager;
    class Entity;
}

namespace bbfx {

/// GPU shader effect node.
/// Loads a GLSL vertex shader, creates an OGRE material,
/// and exposes each float uniform as a DAG input port.
/// Each frame, update() pushes port values to GPU uniforms.
/// The linked SceneObjectNode wears it over its own material.
class ShaderFxNode : public AnimationNode {
public:
    /// Uniformes décimaux d'un shader, avec leur valeur d'office (`uniform float scale; // def 10.0`).
    static std::vector<std::pair<std::string, float>> floatUniforms(const std::string& source);

    /// @param name        Node name for the DAG
    /// @param vertPath    Path to the vertex shader .glsl (relative to resources)
    /// @param fragPath    Path to the fragment shader .frag (relative to resources, can be empty for default)
    /// @param scene       OGRE SceneManager
    ShaderFxNode(const std::string& name,
                 const std::string& vertPath,
                 const std::string& fragPath,
                 Ogre::SceneManager* scene);

    ~ShaderFxNode() override = default;
    void update() override;
    void restartAt(double seconds) override { mTime = static_cast<float>(seconds); mPace.restart(); }
    void setEnabled(bool en) override;
    void cleanup() override;
    void onLinkChanged() override;
    std::string getTypeName() const override { return "ShaderFxNode"; }

    Ogre::MaterialPtr getMaterial() const { return mMaterial; }

    /// Le shader que porte cet objet : le dernier relié, s'il est allumé. Il passe par-dessus la matière et les images
    /// de l'objet, qui le pose lui-même (`SceneObjectNode::dress`) : changer ce qu'il y a dessous ne le retire pas.
    static ShaderFxNode* wornBy(const AnimationNode& object);
    /// L'image qu'un shader peut lire sur cette matière : sa première, ou un point blanc.
    static std::string pictureOf(const Ogre::MaterialPtr& material);
    /// L'image de l'objet, lue par le shader sous le nom `tex0`.
    void show(const std::string& picture);

private:
    void loadShader(const std::string& vertPath, const std::string& fragPath);
    void parseUniforms(const std::string& shaderSource);
    /// Un réglage du shader devient une entrée du nœud, une seule fois, même s'il est écrit dans les deux programmes.
    void expose(const std::string& name, float value);
    void followLink();
    static void dressTarget(const std::string& name);

    Ogre::SceneManager* mScene;
    std::string mTargetNodeName;
    unsigned mRank = 0;             // rang de la liaison : le plus grand est le dernier relié
    Ogre::MaterialPtr mMaterial;
    std::string mMatName;   // noms runtime pour libération (cleanup) — sinon fuite GPU/material
    std::string mVpName;
    std::string mFpName;
    Ogre::GpuProgramParametersSharedPtr mVertParams;
    Ogre::GpuProgramParametersSharedPtr mFragParams;
    ParamSpec mSpec;

    struct UniformInfo {
        std::string name;
        float defaultValue;
    };
    std::vector<UniformInfo> mUniforms;

    float mTime = 0.0f;
    bool mPhased = false;           // le shader lit `time_speed` : temps × vitesse, sans saut quand la vitesse change
    Pace mPace;
    bool mNeedsTex0 = false; // true if frag shader uses sampler2D tex0

    // BPM-based fallback for audio uniforms (bass, mid, high)
    // When these ports exist but have no incoming link, generate
    // synthetic values pulsed to the BPM from RootTimeNode.
    bool mHasAudioUniforms = false;  // true if shader declares bass/mid/high
    /// Impulsion calée sur le battement, pour un shader audio sans son relié.
    float beatPulse(const std::string& uniformName, float beat) const;
};

} // namespace bbfx
