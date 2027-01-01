#pragma once
#include <imgui.h>
#include <OgrePrerequisites.h>
#include <map>
#include <memory>
#include <string>

namespace Ogre { class RenderTexture; }

namespace bbfx {

class StageLight;

/// Renders animated shader/material previews to off-screen RTTs for ImGui display.
/// Uses a dedicated Ogre::SceneManager to avoid polluting the main scene.
class ShaderPreviewRenderer {
public:
    ShaderPreviewRenderer();
    ~ShaderPreviewRenderer();

    /// Initialize with OGRE root. Creates dedicated SceneManager + camera + light.
    void initialize(Ogre::Root* root);

    /// Get preview ImTextureID for a BBFx shader. Builds a GLSL material on the fly
    /// from the given fragment (+ vertex) shader file and renders it on a plane.
    /// Creates the RTT + material on first access; subsequent calls are cached.
    ImTextureID getShaderPreview(const std::string& fragFile,
                                 const std::string& vertFile = "passthrough.vert");

    /// Get preview ImTextureID for an OGRE material (sphere mesh).
    ImTextureID getMaterialPreview(const std::string& materialName);

    /// Redessine les aperçus montrés à l'écran, quinze fois par seconde.
    void update(float deltaTime);

    /// Clear all cached previews.
    void invalidate();

    bool isInitialized() const { return mSceneMgr != nullptr; }

private:
    struct PreviewEntry {
        Ogre::RenderTexture* renderTarget = nullptr;
        ImTextureID imguiId = 0;
        Ogre::Entity* entity = nullptr;
        int asked = 0;             // dernière image d'interface qui a montré cet aperçu
        std::string materialName;  // material applied to the preview mesh
    };

    void createPreviewRTT(const std::string& name, const std::string& materialName, bool isSphere);
    ImTextureID show(const std::string& name);

    /// Build (or fetch from cache) an Ogre material wrapping the given GLSL shader pair.
    /// Returns the material name, or "" if compilation/loading failed.
    std::string buildShaderMaterial(const std::string& fragFile, const std::string& vertFile);
    std::map<std::string, std::string> mShaderMaterials;  // fragFile -> built material name ("" = failed)
    std::map<std::string, float> mSpeeds;       // vitesse d'office d'un shader, par matière d'aperçu

    Ogre::Root* mRoot = nullptr;
    Ogre::SceneManager* mSceneMgr = nullptr;
    Ogre::Camera* mCamera = nullptr;
    Ogre::Camera* mBallCamera = nullptr;
    std::unique_ptr<StageLight> mStage;            // lumière des matières physiques
    Ogre::Light* mLight = nullptr;

    std::map<std::string, PreviewEntry> mPreviews;
    float mTime = 0.0f;
    float mUpdateTimer = 0.0f;
    static constexpr float kUpdateInterval = 1.0f / 15.0f; // 15fps
    static constexpr int kPreviewSize = 128;
    static constexpr float kBallScale = 20.0f;     ///< une matière se montre sur une boule de la taille d'un objet de la scène

    ImTextureID mPlaceholder = 0;
    void createPlaceholder();
};

} // namespace bbfx
