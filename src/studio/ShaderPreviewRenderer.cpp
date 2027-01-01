#include "ShaderPreviewRenderer.h"
#include "../core/Engine.h"
#include "../fx/ShaderFxNode.h"
#include "render/Matter.h"
#include "render/StageLight.h"
#include <Ogre.h>
#include <OgreHardwarePixelBuffer.h>
#include <OgreHighLevelGpuProgramManager.h>
#include <OgreMaterialManager.h>
#include <OgreTechnique.h>
#include <OgrePass.h>
#include <OgreTextureUnitState.h>
#include <OgreResourceGroupManager.h>
#include <iostream>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#  include <GL/gl.h>
#else
#  include <GL/gl.h>
#endif

namespace bbfx {

ShaderPreviewRenderer::ShaderPreviewRenderer() {}

ShaderPreviewRenderer::~ShaderPreviewRenderer() {
    invalidate();
    mStage.reset();
    if (mPlaceholder) {
        GLuint id = static_cast<GLuint>(mPlaceholder);
        glDeleteTextures(1, &id);
        mPlaceholder = 0;
    }
    if (mSceneMgr && mRoot) {
        mRoot->destroySceneManager(mSceneMgr);
        mSceneMgr = nullptr;
    }
}

void ShaderPreviewRenderer::createPlaceholder() {
    const int sz = kPreviewSize;
    std::vector<unsigned char> pixels(sz * sz * 4, 60);
    for (int i = 0; i < sz * sz; ++i) {
        pixels[i * 4 + 3] = 255;
    }
    GLuint glId;
    glGenTextures(1, &glId);
    glBindTexture(GL_TEXTURE_2D, glId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, sz, sz, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    glBindTexture(GL_TEXTURE_2D, 0);
    mPlaceholder = static_cast<ImTextureID>(glId);
}

void ShaderPreviewRenderer::initialize(Ogre::Root* root) {
    if (mSceneMgr) return; // already initialized
    mRoot = root;

    createPlaceholder();

    try {
        mSceneMgr = root->createSceneManager("DefaultSceneManager", "ShaderPreviewScene");
        Engine::watchDrawing(*mSceneMgr);
        mSceneMgr->setAmbientLight(Ogre::ColourValue(0.3f, 0.3f, 0.3f));

        mCamera = mSceneMgr->createCamera("PreviewCamera");
        mCamera->setNearClipDistance(0.1f);
        mCamera->setFarClipDistance(100.0f);
        mCamera->setAutoAspectRatio(false);
        mCamera->setAspectRatio(1.0f); // square previews

        Ogre::SceneNode* camNode = mSceneMgr->getRootSceneNode()->createChildSceneNode("PreviewCameraNode");
        camNode->attachObject(mCamera);
        camNode->setPosition(0, 0, 3);
        camNode->lookAt(Ogre::Vector3(0, 0, 0), Ogre::Node::TS_WORLD);

        mBallCamera = mSceneMgr->createCamera("PreviewBallCamera");
        mBallCamera->setNearClipDistance(1.0f);
        mBallCamera->setFarClipDistance(500.0f);
        mBallCamera->setAutoAspectRatio(false);
        mBallCamera->setAspectRatio(1.0f);
        auto* ballNode = mSceneMgr->getRootSceneNode()->createChildSceneNode(Ogre::Vector3(0, 0, 3 * kBallScale));
        ballNode->attachObject(mBallCamera);
        ballNode->lookAt(Ogre::Vector3(0, 0, 0), Ogre::Node::TS_WORLD);

        mLight = mSceneMgr->createLight("PreviewLight");
        mLight->setType(Ogre::Light::LT_DIRECTIONAL);
        mLight->setDiffuseColour(1.0f, 1.0f, 1.0f);

        Ogre::SceneNode* lightNode = mSceneMgr->getRootSceneNode()->createChildSceneNode("PreviewLightNode");
        lightNode->attachObject(mLight);
        lightNode->setDirection(Ogre::Vector3(1, -1, -1).normalisedCopy());

        std::cout << "[ShaderPreviewRenderer] Initialized with dedicated SceneManager" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "[ShaderPreviewRenderer] Init failed: " << e.what() << std::endl;
        mSceneMgr = nullptr;
    }
}

void ShaderPreviewRenderer::createPreviewRTT(const std::string& name, const std::string& materialName, bool isSphere) {
    if (!mSceneMgr || !mRoot) return;

    try {
        std::string texName = "ShaderPreview_" + name;

        // Create RTT
        Ogre::TexturePtr tex = Ogre::TextureManager::getSingleton().createManual(
            texName,
            Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME,
            Ogre::TEX_TYPE_2D,
            kPreviewSize, kPreviewSize, 0,
            Ogre::PF_R8G8B8A8,
            Ogre::TU_RENDERTARGET
        );

        Ogre::RenderTexture* rt = tex->getBuffer()->getRenderTarget();
        rt->setAutoUpdated(false);

        Ogre::Viewport* vp = rt->addViewport(isSphere ? mBallCamera : mCamera);
        vp->setBackgroundColour(Ogre::ColourValue(0.1f, 0.1f, 0.1f));
        vp->setOverlaysEnabled(false);

        // Create a mesh entity in the preview scene
        std::string entityName = "PreviewEntity_" + name;
        std::string meshName = isSphere ? "sphere.mesh" : "bbfx_plane.mesh";

        Ogre::Entity* entity = nullptr;
        try {
            entity = mSceneMgr->createEntity(entityName, meshName);
            if (!materialName.empty()) {
                entity->setMaterialName(materialName);
            }
        } catch (...) {
            // Mesh not found — skip
            std::cerr << "[ShaderPreviewRenderer] Mesh not found for preview: " << meshName << std::endl;
        }

        if (entity) {
            entity->setVisible(false);
            auto* node = mSceneMgr->getRootSceneNode()->createChildSceneNode(entityName + "_node");
            node->attachObject(entity);
            const float half = std::tan(mCamera->getFOVy().valueRadians() / 2.0f) * 3.0f;
            if (isSphere) {
                const float radius = entity->getMesh()->getBounds().getHalfSize().x;
                if (radius > 0.0f) node->setScale(Ogre::Vector3(half * kBallScale * 0.85f / radius));
            } else {
                node->pitch(Ogre::Degree(90));  // le plan livré est couché : il fait face à la caméra
                node->setScale(Ogre::Vector3(half * 2.0f));
            }
        }

        // Get GL texture ID
        unsigned int glId = 0;
        tex->getCustomAttribute("GLID", &glId);

        PreviewEntry entry;
        entry.renderTarget = rt;
        entry.imguiId = (glId != 0) ? static_cast<ImTextureID>(glId) : mPlaceholder;
        entry.materialName = materialName;
        entry.entity = entity;
        mPreviews[name] = entry;

    } catch (const std::exception& e) {
        std::cerr << "[ShaderPreviewRenderer] Failed to create RTT for " << name << ": " << e.what() << std::endl;
    }
}

std::string ShaderPreviewRenderer::buildShaderMaterial(const std::string& fragFile,
                                                      const std::string& vertFile) {
    auto cached = mShaderMaterials.find(fragFile);
    if (cached != mShaderMaterials.end()) return cached->second;

    const std::string grp = Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME;
    auto& gpuMgr = Ogre::HighLevelGpuProgramManager::getSingleton();
    auto& matMgr = Ogre::MaterialManager::getSingleton();

    // The "resources/shaders" folder is a resource location, so shader files are
    // referenced by bare name ("plasma.frag"). Fall back to a "shaders/" prefix in
    // case a caller passes an already-qualified path.
    auto openShader = [&grp](const std::string& f) -> std::string {
        auto& rgm = Ogre::ResourceGroupManager::getSingleton();
        try {
            return rgm.openResource(f, grp)->getAsString();
        } catch (const Ogre::Exception&) {
            return rgm.openResource("shaders/" + f, grp)->getAsString();
        }
    };

    try {
        std::string vertPath = vertFile.empty() ? "passthrough.vert" : vertFile;

        std::string vertSource = openShader(vertPath);
        std::string fragSource = openShader(fragFile);

        static int sCounter = 0;
        std::string uid = std::to_string(++sCounter);
        std::string vpName  = "PreviewVP_" + uid;
        std::string fpName  = "PreviewFP_" + uid;
        std::string matName = "PreviewShaderMat_" + uid;

        auto vp = gpuMgr.createProgram(vpName, grp, "glsl", Ogre::GPT_VERTEX_PROGRAM);
        vp->setSource(vertSource);
        auto fp = gpuMgr.createProgram(fpName, grp, "glsl", Ogre::GPT_FRAGMENT_PROGRAM);
        fp->setSource(fragSource);

        Ogre::MaterialPtr mat = matMgr.create(matName, grp);
        auto* pass = mat->getTechnique(0)->getPass(0);
        pass->setLightingEnabled(false);
        pass->setCullingMode(Ogre::CULL_NONE);
        pass->setVertexProgram(vpName);
        pass->setFragmentProgram(fpName);

        // Post-process style fragments may sample tex0/rt0/prevFrame — give them a TUS.
        if (fragSource.find("sampler2D tex0") != std::string::npos ||
            fragSource.find("sampler2D rt0") != std::string::npos ||
            fragSource.find("sampler2D prevFrame") != std::string::npos) {
            auto* tus = pass->createTextureUnitState();
            tus->setTextureAddressingMode(Ogre::TextureUnitState::TAM_CLAMP);
        }

        auto vparams = pass->getVertexProgramParameters();
        try { vparams->setNamedAutoConstant("worldViewProj",
                  Ogre::GpuProgramParameters::ACT_WORLDVIEWPROJ_MATRIX); } catch (...) {}
        try { vparams->setNamedAutoConstant("world",
                  Ogre::GpuProgramParameters::ACT_WORLD_MATRIX); } catch (...) {}

        // Les mêmes valeurs d'office que le nœud de shader ; `time` avance dans update().
        for (const std::string* src : {&vertSource, &fragSource})
            for (const auto& [uniform, value] : ShaderFxNode::floatUniforms(*src)) {
                if (uniform == "time" || uniform == "time_speed") continue;
                if (uniform == "speed" || uniform == "color_speed" || uniform == "rotation_speed" || uniform == "drift" || uniform == "distortionRoll") mSpeeds[matName] = value;
                for (const auto& params : {vparams, pass->getFragmentProgramParameters()})
                    if (params->_findNamedConstantDefinition(uniform, false)) params->setNamedConstant(uniform, value);
            }

        std::cout << "[ShaderPreviewRenderer] Built preview material '" << matName
                  << "' from " << vertPath << " + " << fragFile << std::endl;
        mShaderMaterials[fragFile] = matName;
        return matName;
    } catch (const std::exception& e) {
        std::cerr << "[ShaderPreviewRenderer] Failed to build material for " << fragFile
                  << ": " << e.what() << std::endl;
        mShaderMaterials[fragFile] = "";
        return "";
    }
}

ImTextureID ShaderPreviewRenderer::show(const std::string& name) {
    const auto it = mPreviews.find(name);
    if (it == mPreviews.end()) return mPlaceholder;
    it->second.asked = ImGui::GetFrameCount();
    return it->second.imguiId;
}

ImTextureID ShaderPreviewRenderer::getShaderPreview(const std::string& fragFile,
                                                    const std::string& vertFile) {
    const std::string name = "shader_" + fragFile;
    if (!mPreviews.count(name)) createPreviewRTT(name, buildShaderMaterial(fragFile, vertFile), false);
    return show(name);
}

ImTextureID ShaderPreviewRenderer::getMaterialPreview(const std::string& materialName) {
    const std::string name = "mat_" + materialName;
    if (!mPreviews.count(name)) createPreviewRTT(name, materialName, true);
    return show(name);
}

void ShaderPreviewRenderer::update(float deltaTime) {
    if (!mSceneMgr) return;

    mTime += deltaTime;
    mUpdateTimer += deltaTime;
    if (mUpdateTimer < kUpdateInterval) return;
    mUpdateTimer = 0.0f;

    bool lit = false;
    for (auto& [name, entry] : mPreviews) {
        if (!entry.renderTarget || !entry.entity || entry.asked < ImGui::GetFrameCount() - 1) continue;

        // Une matière physique lit sa lumière dans le décor : celui de l'aperçu a son propre studio.
        if (!lit && matter::is(entry.materialName)) {
            lit = true;
            if (!mStage) mStage = std::make_unique<StageLight>();
            static const Look look;
            Atmosphere air;
            air.given = true;
            air.around = "studio_softbox";
            mStage->prepare({*mSceneMgr, *mBallCamera, Ogre::ColourValue(0.1f, 0.1f, 0.1f), look, air, {}, mTime, kUpdateInterval}, kPreviewSize, kPreviewSize, false);
        }

        // Update time uniform on the material if it has gpu params
        try {
            Ogre::MaterialPtr matPtr = Ogre::MaterialManager::getSingleton().getByName(entry.materialName,
                Ogre::ResourceGroupManager::AUTODETECT_RESOURCE_GROUP_NAME);
            if (matPtr && matPtr->isLoaded()) {
                const auto known = mSpeeds.find(entry.materialName);
                const float speed = known == mSpeeds.end() ? 1.0f : known->second;
                Ogre::Technique* tech = matPtr->getBestTechnique();
                if (tech && tech->getNumPasses() > 0) {
                    Ogre::Pass* pass = tech->getPass(0);
                    if (pass->hasVertexProgram()) {
                        Ogre::GpuProgramParametersSharedPtr params = pass->getVertexProgramParameters();
                        params->setIgnoreMissingParams(true);
                        params->setNamedConstant("time", mTime);
                        params->setNamedConstant("time_speed", mTime * speed);
                    }
                    if (pass->hasFragmentProgram()) {
                        Ogre::GpuProgramParametersSharedPtr params = pass->getFragmentProgramParameters();
                        params->setIgnoreMissingParams(true);
                        params->setNamedConstant("time", mTime);
                        params->setNamedConstant("time_speed", mTime * speed);
                    }
                }
            }
        } catch (...) {}

        // Tous les aperçus partagent un même décor : un seul objet s'y montre à la fois.
        entry.entity->setVisible(true);
        entry.renderTarget->update();
        entry.entity->setVisible(false);
    }
}

void ShaderPreviewRenderer::invalidate() {
    for (auto& [name, entry] : mPreviews) {
        std::string texName = "ShaderPreview_" + name;
        try {
            // Destroy the scene entity
            std::string entityName = "PreviewEntity_" + name;
            if (mSceneMgr && mSceneMgr->hasEntity(entityName)) {
                auto* entity = mSceneMgr->getEntity(entityName);
                if (entity->isAttached()) {
                    entity->getParentSceneNode()->detachObject(entity);
                }
                mSceneMgr->destroyEntity(entity);
                mSceneMgr->destroySceneNode(entityName + "_node");
            }
            // Destroy RTT
            Ogre::TextureManager::getSingleton().remove(texName,
                Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME);
        } catch (...) {}
    }
    mPreviews.clear();
}

} // namespace bbfx
