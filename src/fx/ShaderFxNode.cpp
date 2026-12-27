#include "ShaderFxNode.h"
#include "../core/Animator.h"
#include "../core/PrimitiveNodes.h"
#include "../core/DebugLog.h"
#include "../studio/nodes/SceneObjectNode.h"
#include <OgreHighLevelGpuProgramManager.h>
#include <OgreMaterialManager.h>
#include <OgreTechnique.h>
#include <OgrePass.h>
#include <OgreEntity.h>
#include <OgreSubEntity.h>
#include <OgreTextureUnitState.h>
#include <OgreSceneManager.h>
#include <OgreResourceGroupManager.h>
#include <OgreVector.h>
#include <fstream>
#include <sstream>
#include <regex>
#include <cmath>
#include <iostream>

namespace bbfx {

ShaderFxNode::ShaderFxNode(const std::string& name,
                           const std::string& vertPath,
                           const std::string& fragPath,
                           Ogre::SceneManager* scene)
    : AnimationNode(name), mScene(scene)
{
    // dt input for time accumulation
    addInput(new AnimationPort("dt", 0.016f));
    // entity input — visual anchor for linking from SceneObjectNode
    addInput(new AnimationPort("entity", 0.0f, true));

    // ParamSpec for target_entity (STRING type, filled by auto-link)
    ParamDef targetDef;
    targetDef.name = "target_entity";
    targetDef.type = ParamType::STRING;
    targetDef.readOnly = true; // N1 — mirror read-only (cible via le port entity-link)
    targetDef.tooltip = "Object linked to the entity input.";
    mSpec.addParam(targetDef);
    // Les deux programmes, choisis à la création, suivent le nœud dans le projet.
    const auto addProgram = [this](const char* id, const char* label, const std::string& file) {
        ParamDef d;
        d.name = id;
        d.label = label;
        d.type = ParamType::SHADER;
        d.stringVal = file;
        d.readOnly = d.creationOnly = true;
        d.tooltip = "Shader file, chosen when the node is created.";
        mSpec.addParam(d);
    };
    addProgram("vert_shader", "Vertex shader", vertPath);
    addProgram("frag_shader", "Fragment shader", fragPath);
    setParamSpec(&mSpec);

    loadShader(vertPath, fragPath.empty() ? "passthrough.frag" : fragPath);
}

std::vector<std::pair<std::string, float>> ShaderFxNode::floatUniforms(const std::string& source) {
    static const std::regex declaration(R"(uniform\s+float\s+(\w+)\s*;(?:[^\n]*?\bdef\s+(-?\d+(?:\.\d+)?))?)");
    std::vector<std::pair<std::string, float>> found;
    for (std::sregex_iterator it(source.begin(), source.end(), declaration), end; it != end; ++it)
        found.emplace_back((*it)[1].str(), (*it)[2].matched ? std::stof((*it)[2].str()) : 0.0f);
    return found;
}

void ShaderFxNode::parseUniforms(const std::string& source) {
    static const std::set<std::string> ogreAutoParams = {
        "worldViewProj", "world", "worldView", "view", "projection",
        "lightDiffuse", "ambientLight", "materialDiffuse",
        "lightPosition", "lightDirection", "cameraPosition"
    };
    static const std::set<std::string> autoSamplers = {
        "tex0", "rt0", "prevFrame"
    };

    for (const auto& [uname, value] : floatUniforms(source)) {
        if (ogreAutoParams.count(uname) == 0) {
            mUniforms.push_back({uname, value});
            addInput(new AnimationPort(uname, value));
            if (uname == "bass" || uname == "mid" || uname == "high")
                mHasAudioUniforms = true;
        }
    }

    // Match uniform vec2/vec3/vec4 → expand to component ports
    std::regex vecRx(R"(uniform\s+(vec[234])\s+(\w+)\s*;)");
    for (std::sregex_iterator vit(source.begin(), source.end(), vecRx), end; vit != end; ++vit) {
        std::string type = (*vit)[1].str();
        std::string uname = (*vit)[2].str();
        if (ogreAutoParams.count(uname) != 0 || autoSamplers.count(uname) != 0) continue;

        int components = type[3] - '0'; // vec2→2, vec3→3, vec4→4
        static const char* suffixes[] = {"x", "y", "z", "w"};
        for (int c = 0; c < components; ++c) {
            std::string portName = uname + "." + suffixes[c];
            mUniforms.push_back({portName, 0.0f});
            addInput(new AnimationPort(portName, 0.0f));
        }
    }
}

void ShaderFxNode::loadShader(const std::string& vertPath, const std::string& fragPath) {
    auto& gpuMgr = Ogre::HighLevelGpuProgramManager::getSingleton();
    auto& matMgr = Ogre::MaterialManager::getSingleton();
    std::string grp = Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME;

    // Un plugin range ses shaders dans son propre groupe.
    const auto open = [&](const std::string& path) {
        auto& groups = Ogre::ResourceGroupManager::getSingleton();
        const bool elsewhere = !groups.resourceExists(grp, path) && groups.resourceExistsInAnyGroup(path);
        return groups.openResource(path, elsewhere ? groups.findGroupContainingResource(path) : grp);
    };

    // Read vertex shader source to parse uniforms
    auto vertDataStream = open(vertPath);
    std::string vertSource = vertDataStream->getAsString();
    parseUniforms(vertSource);

    // Create vertex program with unique name
    static int sShaderCounter = 0;
    std::string uid = std::to_string(++sShaderCounter);
    std::string vpName = getName() + "_vp_" + uid;
    mVpName = vpName;
    auto vp = gpuMgr.createProgram(vpName, grp, "glsl", Ogre::GPT_VERTEX_PROGRAM);
    vp->setSource(vertSource);
    vp->setParameter("input_operation_type", "triangle_list");

    // Read fragment shader and parse its uniforms too
    auto fragDataStream = open(fragPath);
    std::string fragSource = fragDataStream->getAsString();
    parseUniforms(fragSource);

    std::string fpName = getName() + "_fp_" + uid;
    mFpName = fpName;
    auto fp = gpuMgr.createProgram(fpName, grp, "glsl", Ogre::GPT_FRAGMENT_PROGRAM);
    fp->setSource(fragSource);

    // Create material (but do NOT apply to any entity yet)
    std::string matName = getName() + "_mat_" + uid;
    mMatName = matName;
    mMaterial = matMgr.create(matName, grp);
    auto* pass = mMaterial->getTechnique(0)->getPass(0);

    pass->setVertexProgram(vpName);
    pass->setFragmentProgram(fpName);

    // If fragment shader uses sampler2D tex0, add a TextureUnitState
    // so post-process shaders can read the mesh's original texture
    if (fragSource.find("sampler2D tex0") != std::string::npos ||
        fragSource.find("sampler2D rt0") != std::string::npos) {
        auto* tus = pass->createTextureUnitState();
        tus->setTextureAddressingMode(Ogre::TextureUnitState::TAM_CLAMP);
        // The texture will be inherited from the entity's original material
        // when applyToEntity() is called
        mNeedsTex0 = true;
    }

    mVertParams = pass->getVertexProgramParameters();
    mFragParams = pass->getFragmentProgramParameters();
    // Un réglage peut n'exister que dans un des deux programmes.
    mVertParams->setIgnoreMissingParams(true);
    mFragParams->setIgnoreMissingParams(true);
    using Params = Ogre::GpuProgramParameters;
    const auto bind = [](const Ogre::GpuProgramParametersSharedPtr& params, const char* name, Params::AutoConstantType type) {
        if (params->_findNamedConstantDefinition(name, false)) params->setNamedAutoConstant(name, type, 0);
    };
    bind(mVertParams, "worldViewProj", Params::ACT_WORLDVIEWPROJ_MATRIX);
    bind(mVertParams, "world", Params::ACT_WORLD_MATRIX);
    bind(mFragParams, "lightDiffuse", Params::ACT_LIGHT_DIFFUSE_COLOUR);
    bind(mFragParams, "ambientLight", Params::ACT_AMBIENT_LIGHT_COLOUR);
    bind(mFragParams, "materialDiffuse", Params::ACT_SURFACE_DIFFUSE_COLOUR);

    BBFX_DLOG("[ShaderFxNode] Loaded: " << vertPath << " + " << fragPath
              << " (" << mUniforms.size() << " uniforms"
              << (mNeedsTex0 ? ", needs tex0" : "") << ")");
}

void ShaderFxNode::setEnabled(bool en) {
    AnimationNode::setEnabled(en);
    if (!en) {
        detachFromEntity();
    }
    // On re-enable, resolveTarget() in next update() will re-attach
}

void ShaderFxNode::onLinkChanged() {
    resolveTarget();
}

void ShaderFxNode::resolveTarget() {
    // Read first target from the DAG graph (source of truth)
    std::string targetName;
    auto* animator = Animator::instance();
    if (animator) {
        auto& inputs = getInputs();
        auto it = inputs.find("entity");
        if (it != inputs.end()) {
            auto sources = animator->getSourceNodes(it->second);
            if (!sources.empty() && sources[0])
                targetName = sources[0]->getName();
        }
    }

    showTargets({targetName});

    // Diagnostic log (once per target change)
    static std::string sLastDiag;
    std::string diag = getName() + "→" + targetName;
    if (diag != sLastDiag) {
        sLastDiag = diag;
        if (targetName.empty()) {
            BBFX_DLOG("[ShaderFx DIAG] " << getName() << ": no entity source found in DAG");
        } else {
            auto* targetNode = animator ? animator->getRegisteredNode(targetName) : nullptr;
            auto* sceneObj = targetNode ? dynamic_cast<SceneObjectNode*>(targetNode) : nullptr;
            BBFX_DLOG("[ShaderFx DIAG] " << getName() << ": target='" << targetName
                      << "' node=" << (targetNode ? "found" : "NULL")
                      << " isSceneObj=" << (sceneObj ? "yes" : "no")
                      << " entity=" << (sceneObj && sceneObj->getEntity() ? "present" : "NULL")
                      << " enabled=" << (sceneObj ? (sceneObj->isEnabled() ? "yes" : "no") : "N/A")
                      << " material=" << (mMaterial ? mMaterial->getName() : "NULL"));
        }
    }

    // No target configured — detach if we were attached
    if (targetName.empty()) {
        if (mEntity) detachFromEntity();
        mTargetNodeName.clear();
        return;
    }

    // Look up the SceneObjectNode by name
    if (!animator) return;
    auto* targetNode = animator->getRegisteredNode(targetName);
    if (!targetNode) {
        if (mEntity) detachFromEntity();
        mTargetNodeName.clear();
        return;
    }

    auto* sceneObj = dynamic_cast<SceneObjectNode*>(targetNode);
    if (!sceneObj || !sceneObj->getEntity()) {
        if (mEntity) detachFromEntity();
        mTargetNodeName.clear();
        return;
    }

    // If target mesh is disabled, detach shader
    if (!sceneObj->isEnabled()) {
        if (mEntity) detachFromEntity();
        return;
    }

    // Target changed — detach from old, attach to new
    if (targetName != mTargetNodeName) {
        if (mEntity) detachFromEntity();
        mTargetNodeName = targetName;
        mEntityVersion = -1;
    }

    // Entity recreated (mesh change during project load) — detach so we reattach
    int curVersion = sceneObj->getEntityVersion();
    if (mEntity && curVersion != mEntityVersion) {
        detachFromEntity();
    }

    // Apply if not yet applied
    if (!mEntity) {
        BBFX_DLOG("[ShaderFx] Applying material '" << mMaterial->getName()
                  << "' to entity of '" << targetName << "'");
        applyToEntity(sceneObj->getEntity());
        mEntityVersion = curVersion;
    }
}

void ShaderFxNode::applyToEntity(Ogre::Entity* entity) {
    if (!entity || !mMaterial) return;
    if (mEntity.get() == entity) return; // already applied

    mEntity.reset(entity);
    mOriginalMaterials.clear();

    // If shader needs tex0, copy the original diffuse texture to our material
    if (mNeedsTex0) {
        auto* pass = mMaterial->getTechnique(0)->getPass(0);
        if (pass->getNumTextureUnitStates() > 0 && entity->getNumSubEntities() > 0) {
            auto origMat = entity->getSubEntity(0)->getMaterial();
            if (origMat && origMat->getNumTechniques() > 0) {
                auto* origPass = origMat->getTechnique(0)->getPass(0);
                if (origPass && origPass->getNumTextureUnitStates() > 0) {
                    auto* origTus = origPass->getTextureUnitState(0);
                    pass->getTextureUnitState(0)->setTextureName(origTus->getTextureName());
                }
            }
        }
    }

    for (unsigned i = 0; i < entity->getNumSubEntities(); ++i) {
        mOriginalMaterials.push_back(entity->getSubEntity(i)->getMaterialName());
        entity->getSubEntity(i)->setMaterial(mMaterial);
    }
}

void ShaderFxNode::detachFromEntity() {
    // Si l'objet a été recréé ou supprimé, il n'y a plus rien à lui rendre.
    if (auto* entity = mEntity.get()) {
        try {
            for (unsigned i = 0; i < entity->getNumSubEntities() && i < mOriginalMaterials.size(); ++i) {
                auto origMat = Ogre::MaterialManager::getSingleton().getByName(mOriginalMaterials[i]);
                if (origMat) entity->getSubEntity(i)->setMaterial(origMat);
            }
        } catch (...) {}
    }
    mEntity.reset();
    mOriginalMaterials.clear();
}

float ShaderFxNode::beatPulse(const std::string& uniformName, float beat) const {
    // Multiplier: bass=quarter notes (1x), mid=eighth notes (2x), high=sixteenth notes (4x)
    float mult = 1.0f;
    if (uniformName == "mid")  mult = 2.0f;
    if (uniformName == "high") mult = 4.0f;

    float phase = beat * mult;
    float frac = phase - std::floor(phase); // 0..1 sawtooth

    // Exponential decay envelope: sharp attack, smooth decay
    // e^(-4*frac) gives a punchy pulse that decays to ~0.02 by end of beat
    return std::exp(-4.0f * frac);
}

void ShaderFxNode::update() {
    if (!mVertParams) return;

    // Resolve target entity each frame (handles deletion/reconnection)
    resolveTarget();

    // Accumulate time
    float dt = mInputs.count("dt") ? mInputs["dt"]->getValue() : 0.016f;
    mTime += dt;

    // BPM fallback: check which audio ports are unconnected (only if shader has audio uniforms)
    bool bpmFallbackBass = false, bpmFallbackMid = false, bpmFallbackHigh = false;
    float beat = 0.0f;
    if (mHasAudioUniforms) {
        auto* animator = Animator::instance();
        auto* timeNode = RootTimeNode::instance();
        if (animator && timeNode) {
            beat = timeNode->getBeat();
            auto& ins = getInputs();
            auto checkPort = [&](const std::string& name) -> bool {
                auto it = ins.find(name);
                if (it == ins.end()) return false;
                return animator->getSourceNodes(it->second).empty();
            };
            bpmFallbackBass = checkPort("bass");
            bpmFallbackMid  = checkPort("mid");
            bpmFallbackHigh = checkPort("high");
        }
    }

    // Push custom uniforms to GPU
    // Collect vec components: "offset.x" → vec uniform "offset"
    std::map<std::string, std::vector<float>> vecAccum;

    for (auto& u : mUniforms) {
        // Check if this is a vec component (has .x/.y/.z/.w suffix)
        auto dotPos = u.name.rfind('.');
        if (dotPos != std::string::npos) {
            std::string base = u.name.substr(0, dotPos);
            float val = mInputs.count(u.name) ? mInputs[u.name]->getValue() : u.defaultValue;
            auto& vec = vecAccum[base];
            if (vec.empty()) vec.resize(4, 0.0f);
            char comp = u.name[dotPos + 1];
            int idx = (comp == 'x') ? 0 : (comp == 'y') ? 1 : (comp == 'z') ? 2 : 3;
            vec[idx] = val;
            continue;
        }

        float val = 0.0f;
        if (u.name == "time") {
            val = mTime;
        } else if (mInputs.count(u.name)) {
            val = mInputs[u.name]->getValue();
        }

        // BPM fallback for unconnected audio uniforms
        if ((u.name == "bass" && bpmFallbackBass) ||
            (u.name == "mid"  && bpmFallbackMid)  ||
            (u.name == "high" && bpmFallbackHigh)) {
            val = beatPulse(u.name, beat);
        }

        mVertParams->setNamedConstant(u.name, val);
        mFragParams->setNamedConstant(u.name, val);
    }

    // Set vec uniforms
    for (auto& [name, comps] : vecAccum) {
        // Determine vec size by counting registered components
        int size = 0;
        for (const auto& u : mUniforms) {
            if (u.name.substr(0, name.size() + 1) == name + ".") size++;
        }
        if (size == 2) {
            Ogre::Vector2 v(comps[0], comps[1]);
            mVertParams->setNamedConstant(name, v);
            mFragParams->setNamedConstant(name, v);
        } else if (size == 3) {
            Ogre::Vector3 v(comps[0], comps[1], comps[2]);
            mVertParams->setNamedConstant(name, v);
            mFragParams->setNamedConstant(name, v);
        } else if (size == 4) {
            Ogre::Vector4 v(comps[0], comps[1], comps[2], comps[3]);
            mVertParams->setNamedConstant(name, v);
            mFragParams->setNamedConstant(name, v);
        }
    }
}

void ShaderFxNode::cleanup() {
    detachFromEntity();
    mVertParams.reset();
    mFragParams.reset();
    mMaterial.reset();
    // Libère le matériau + les programmes GLSL runtime (sinon fuite à chaque create/delete).
    std::string grp = Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME;
    auto& matMgr = Ogre::MaterialManager::getSingleton();
    if (!mMatName.empty() && matMgr.getByName(mMatName, grp)) { matMgr.remove(mMatName, grp); mMatName.clear(); }
    auto& gpuMgr = Ogre::HighLevelGpuProgramManager::getSingleton();
    if (!mVpName.empty() && gpuMgr.getByName(mVpName, grp)) { gpuMgr.remove(mVpName, grp); mVpName.clear(); }
    if (!mFpName.empty() && gpuMgr.getByName(mFpName, grp)) { gpuMgr.remove(mFpName, grp); mFpName.clear(); }
}

} // namespace bbfx
