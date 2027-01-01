#include "ShaderFxNode.h"
#include "../core/Animator.h"
#include "../core/ContentPlace.h"
#include "../core/PrimitiveNodes.h"
#include "../core/DebugLog.h"
#include "../core/Language.h"
#include "../studio/nodes/SceneObjectNode.h"
#include "../studio/render/Matter.h"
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
#include <algorithm>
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

void ShaderFxNode::expose(const std::string& name, float value) {
    // Les deux programmes peuvent partager un réglage : la valeur d'office écrite par l'un l'emporte sur l'absence de valeur chez l'autre.
    if (const auto known = std::find_if(mUniforms.begin(), mUniforms.end(), [&](const auto& one) { return one.name == name; }); known != mUniforms.end()) {
        if (value != 0.0f) mInputs.at(name)->setValue(known->defaultValue = value);
        return;
    }
    if (name == "enabled" || name == "dt" || name == "entity") {
        std::cerr << "[ShaderFxNode] " << getName() << ": the setting '" << name << "' has the name of an input of the node, rename it" << std::endl;
        setErrorText(trWith("The shader has a setting called {}: this name belongs to the node", name));
        return;
    }
    mUniforms.push_back({name, value});
    addInput(new AnimationPort(name, value));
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
        if (uname == "time_speed") { mPhased = true; continue; }     // donné par le nœud
        if (ogreAutoParams.count(uname) == 0) {
            expose(uname, value);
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
            expose(portName, 0.0f);
        }
    }
}

void ShaderFxNode::loadShader(const std::string& vertPath, const std::string& fragPath) {
    auto& gpuMgr = Ogre::HighLevelGpuProgramManager::getSingleton();
    auto& matMgr = Ogre::MaterialManager::getSingleton();
    std::string grp = Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME;

    // Un plugin range ses shaders dans son propre groupe.
    const auto open = [](const std::string& path) {
        const auto [group, file] = contentPlace(path);
        return Ogre::ResourceGroupManager::getSingleton().openResource(file, group);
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
        tus->setTextureName(matter::kNoPicture);        // l'objet donne la sienne quand il porte ce shader
        mNeedsTex0 = true;
    }

    mVertParams = pass->getVertexProgramParameters();
    mFragParams = pass->getFragmentProgramParameters();
    for (const auto& [program, path] : {std::pair{vp, vertPath}, std::pair{fp, fragPath}})
        if (program->hasCompileError()) setErrorText(trWith("The shader {} does not compile: the log says why", path));
    // Un réglage peut n'exister que dans un des deux programmes.
    mVertParams->setIgnoreMissingParams(true);
    mFragParams->setIgnoreMissingParams(true);
    using Params = Ogre::GpuProgramParameters;
    const auto bind = [](const Ogre::GpuProgramParametersSharedPtr& params, const char* name, Params::AutoConstantType type) {
        if (params->_findNamedConstantDefinition(name, false)) params->setNamedAutoConstant(name, type, 0);
    };
    const std::pair<const char*, Params::AutoConstantType> given[] = {
        {"worldViewProj", Params::ACT_WORLDVIEWPROJ_MATRIX}, {"world", Params::ACT_WORLD_MATRIX}, {"worldView", Params::ACT_WORLDVIEW_MATRIX},
        {"view", Params::ACT_VIEW_MATRIX}, {"projection", Params::ACT_PROJECTION_MATRIX}, {"cameraPosition", Params::ACT_CAMERA_POSITION},
        {"lightPosition", Params::ACT_LIGHT_POSITION}, {"lightDirection", Params::ACT_LIGHT_DIRECTION}, {"lightDiffuse", Params::ACT_LIGHT_DIFFUSE_COLOUR},
        {"ambientLight", Params::ACT_AMBIENT_LIGHT_COLOUR}, {"materialDiffuse", Params::ACT_SURFACE_DIFFUSE_COLOUR}};
    for (const auto& [name, type] : given)          // un nom peut être lu par l'un ou l'autre programme
        for (const auto& params : {mVertParams, mFragParams}) bind(params, name, type);

    BBFX_DLOG("[ShaderFxNode] Loaded: " << vertPath << " + " << fragPath
              << " (" << mUniforms.size() << " uniforms"
              << (mNeedsTex0 ? ", needs tex0" : "") << ")");
}

ShaderFxNode* ShaderFxNode::wornBy(const AnimationNode& object) {
    ShaderFxNode* last = nullptr;
    if (const auto* animator = Animator::instance())
        for (auto* one : animator->nodesOf<ShaderFxNode>())
            if (one->isEnabled() && one->mMaterial && one->mTargetNodeName == object.getName() && one->mRank > (last ? last->mRank : 0)) last = one;
    return last;
}

std::string ShaderFxNode::pictureOf(const Ogre::MaterialPtr& material) {
    if (material && material->getNumTechniques() > 0 && material->getTechnique(0)->getNumPasses() > 0) {
        const auto* pass = material->getTechnique(0)->getPass(0);
        if (pass->getNumTextureUnitStates() > 0)
            if (const auto* first = pass->getTextureUnitState(0); first->getTextureType() == Ogre::TEX_TYPE_2D && !first->getTextureName().empty())
                return first->getTextureName();
    }
    return matter::kNoPicture;
}

void ShaderFxNode::show(const std::string& picture) {
    if (!mNeedsTex0) return;
    auto* unit = mMaterial->getTechnique(0)->getPass(0)->getTextureUnitState(0);
    if (unit->getTextureName() != picture) unit->setTextureName(picture);
}

void ShaderFxNode::dressTarget(const std::string& name) {
    if (name.empty()) return;
    if (auto* object = dynamic_cast<SceneObjectNode*>(Animator::instance()->getRegisteredNode(name))) object->dress();
}

void ShaderFxNode::setEnabled(bool en) {
    AnimationNode::setEnabled(en);
    if (Animator::instance()) dressTarget(mTargetNodeName);
}

void ShaderFxNode::onLinkChanged() {
    followLink();
}

/// Un shader habille un objet : le premier relié à son entrée `entity`.
void ShaderFxNode::followLink() {
    auto* animator = Animator::instance();
    if (!animator) return;
    const auto sources = animator->getSourceNodes(getInputs().at("entity"));
    const std::string now = sources.empty() ? std::string() : sources.front()->getName();
    if (now == mTargetNodeName) return;
    const auto before = std::exchange(mTargetNodeName, now);
    mRank = now.empty() ? 0 : nextCascadeApplySeq();
    showTargets({now});
    dressTarget(before);
    dressTarget(now);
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

    followLink();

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
    float shownTime = mTime;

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
            // Reliée, l'entrée conduit le temps ; sinon elle s'ajoute à celui du nœud, qui avance seul.
            const auto given = mInputs.find("time");
            const bool linked = given != mInputs.end() && !Animator::instance()->getSourcePorts(given->second).empty();
            val = shownTime = (linked ? 0.0f : mTime) + (given == mInputs.end() ? 0.0f : given->second->getValue());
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

    if (mPhased) {
        static constexpr const char* kSpeeds[] = {"speed", "color_speed", "rotation_speed", "drift", "distortionRoll"};
        const auto pace = std::find_if(std::begin(kSpeeds), std::end(kSpeeds), [this](const char* name) { return mInputs.count(name) != 0; });
        const float phase = static_cast<float>(mPace.at(shownTime, pace == std::end(kSpeeds) ? 1.0 : mInputs[*pace]->getValue()));
        mVertParams->setNamedConstant("time_speed", phase);
        mFragParams->setNamedConstant("time_speed", phase);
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
    mVertParams.reset();
    mFragParams.reset();
    mMaterial.reset();
    if (Animator::instance()) dressTarget(mTargetNodeName);     // d'abord : une matière portée ne se retire pas
    mTargetNodeName.clear();
    // Libère le matériau + les programmes GLSL runtime (sinon fuite à chaque create/delete).
    std::string grp = Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME;
    auto& matMgr = Ogre::MaterialManager::getSingleton();
    if (!mMatName.empty() && matMgr.getByName(mMatName, grp)) { matMgr.remove(mMatName, grp); mMatName.clear(); }
    auto& gpuMgr = Ogre::HighLevelGpuProgramManager::getSingleton();
    if (!mVpName.empty() && gpuMgr.getByName(mVpName, grp)) { gpuMgr.remove(mVpName, grp); mVpName.clear(); }
    if (!mFpName.empty() && gpuMgr.getByName(mFpName, grp)) { gpuMgr.remove(mFpName, grp); mFpName.clear(); }
}

} // namespace bbfx
