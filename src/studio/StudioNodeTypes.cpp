// StudioNodeTypes.cpp — les types de nœuds du Studio, inscrits au registre
#include "StudioApp.h"
#include "commands/NodeCommands.h"
#include "commands/SceneCommands.h"
#include "commands/TransformCommands.h"
#include "DagSnapshot.h"
#include "NetworkConsole.h"
#include "nodes/ArtnetInputNode.h"
#include "nodes/ArtnetOutputNode.h"
#include "nodes/ArtnetVideoMapperNode.h"
#include "nodes/BeatTriggerNode.h"
#include "nodes/BillboardLayerNode.h"
#include "nodes/BlendNode.h"
#include "nodes/CameraNode.h"
#include "nodes/ControlsNode.h"
#include "nodes/EnvironmentNode.h"
#include "nodes/FogNode.h"
#include "nodes/FullscreenOverlayNode.h"
#include "nodes/GpuParticleNode.h"
#include "nodes/JoystickRouterNode.h"
#include "nodes/LightNode.h"
#include "nodes/LightRigNode.h"
#include "nodes/FixtureNode.h"
#include "nodes/TrussNode.h"
#include "nodes/LightPatternNode.h"
#include "nodes/PictureLightsNode.h"
#include "nodes/LightGroupNode.h"
#include "nodes/DmxInputNode.h"
#include "nodes/DmxOutputNode.h"
#include "nodes/DmxTapeNode.h"
#include "nodes/MapperNode.h"
#include "nodes/MaterialAnimNode.h"
#include "nodes/MaterialBridgeNode.h"
#include "nodes/MaterialNode.h"
#include "nodes/MathNode.h"
#include "nodes/MidiInputNode.h"
#include "nodes/MidiOutputNode.h"
#include "nodes/MixerNode.h"
#include "nodes/MultiTextureBankNode.h"
#include "nodes/NdiOutputNode.h"
#include "nodes/OscInputNode.h"
#include "nodes/OscOutputNode.h"
#include "nodes/PaletteNode.h"
#include "nodes/ParticleNode.h"
#include "nodes/PostProcessNode.h"
#include "nodes/RibbonNode.h"
#include "nodes/SceneNode.h"
#include "nodes/SceneObjectNode.h"
#include "nodes/SculptNode.h"
#include "nodes/TunnelNode.h"
#include "nodes/WorldNode.h"
#include "nodes/GraphicNode.h"
#include "nodes/FacesNode.h"
#include "nodes/FluidNode.h"
#include "nodes/LiveCameraNode.h"
#include "nodes/SilhouetteNode.h"
#include "nodes/ShotNode.h"
#include "nodes/SkyboxNode.h"
#include "nodes/SplitterNode.h"
#include "nodes/StepSequencerNode.h"
#include "nodes/SwarmNode.h"
#include "nodes/TextNode.h"
#include "nodes/TextureCycleNode.h"
#include "nodes/TextureNode.h"
#include "nodes/TextureSetNode.h"
#include "nodes/TextureShareOutputNode.h"
#include "nodes/TriggerNode.h"
#include "nodes/VideoCrossfadeNode.h"
#include "nodes/VideoLibraryNode.h"
#include "nodes/VideoSlicerNode.h"
#include "nodes/WarpNode.h"
#include "project/NodeState.h"
#include "render/FirstStart.h"
#include "ShowConsole.h"
#include "TestHooks.h"
#include "UniqueName.h"
#include "../audio/AudioAnalyzer.h"
#include "../audio/AudioCapture.h"
#include "../audio/BeatDetector.h"
#include "../audio/Music.h"
#include "../audio/MusicNode.h"
#include "../core/Animator.h"
#include "../core/AssetManifest.h"
#include "../core/KnownCode.h"
#include "../core/Meter.h"
#include "../core/PrimitiveNodes.h"
#include "../core/Stage.h"
#include "../core/Transport.h"
#include "../fx/ColorShiftNode.h"
#include "../fx/DeformNode.h"
#include "../fx/GrayscaleNode.h"
#include "../fx/NoiseTextureNode.h"
#include "../fx/PerlinFxNode.h"
#include "../fx/ShaderFxNode.h"
#include "../fx/SpectrogramTextureNode.h"
#include "../fx/TextureBlendNode.h"
#include "../fx/TextureBlitterNode.h"
#include "../fx/TextureFeedbackNode.h"
#include "../fx/WaveVertexShader.h"
#include "../input/GamepadNode.h"
#include "../video/TheoraClipNode.h"
#include "../core/LuaAnimationNode.h"

#include <cassert>
#include <cstring>
#include <iostream>

namespace bbfx {

void StudioApp::initNodeTypeRegistry() {
    assert(Engine::instance() && "Engine singleton must exist before node registration");
    assert(Engine::instance()->getSceneManager() && "SceneManager must exist before node registration");

    auto& reg = NodeTypeRegistry::instance();

    // Core
    reg.registerType({"RootTimeNode", "Core", {0.4f, 0.8f, 0.4f, 1.0f},
        [](const std::string& /*name*/, sol::state& /*lua*/) -> AnimationNode* {
            return RootTimeNode::instance();
        }});

    // Logic
    reg.registerType({"LuaAnimationNode", "Logic", {0.3f, 0.6f, 1.0f, 1.0f},
        [](const std::string& name, sol::state& lua) -> AnimationNode* {
            // Ports et code viennent du projet quand le nœud en sort, sinon une entrée et
            // une sortie à programmer.
            const auto& saved = NodeTypeRegistry::instance().creationState();
            const auto names = [&saved](const char* key, const char* fallback) {
                if (!saved.is_object() || !saved.contains(key)) return std::vector<std::string>{fallback};
                std::vector<std::string> out;
                for (const auto& n : saved[key]) if (n.is_string()) out.push_back(n.get<std::string>());
                return out;
            };
            auto* node = new LuaAnimationNode(name, sol::main_function());
            for (const auto& port : names("inputNames", "in")) if (!node->getInputs().count(port)) node->addInput(port);
            for (const auto& port : names("outputNames", "out")) if (!node->getOutputs().count(port)) node->addOutput(port);
            if (saved.is_object() && saved.contains("source") && saved["source"].is_string()) {
                const auto source = saved["source"].get<std::string>();
                if (KnownCode::instance().knows(source)) node->setSource(lua, source);
                else node->holdSource(source);
            }
            if (auto* animator = Animator::instance()) {
                for (auto& [pname, port] : node->getInputs()) animator->add(port);
                for (auto& [pname, port] : node->getOutputs()) animator->add(port);
                node->setListener(animator);
                animator->registerNode(node);
            }
            return node;
        }});

    reg.registerType({"AccumulatorNode", "Logic", {0.3f, 0.6f, 1.0f, 1.0f},
        [](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new AccumulatorNode(name);
            if (auto* animator = Animator::instance()) {
                for (auto& [pname, port] : node->getInputs()) animator->add(port);
                for (auto& [pname, port] : node->getOutputs()) animator->add(port);
                node->setListener(animator);
                animator->registerNode(node);
            }
            return node;
        }});

    // FX nodes — use the SAME factory as LuaAnimationNode (proven safe)
    reg.registerType({"PerlinFxNode", "FX", {1.0f, 0.5f, 0.2f, 1.0f},
        [](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            std::string clonePrefix = uniqueName("studio_perlin");
            auto* node = new PerlinFxNode("ogrehead.mesh", clonePrefix, name);
            // Clones are created dynamically in resolveTargets() when entity links are made
            auto* animator = Animator::instance();
            if (animator) {
                for (auto& [pname, port] : node->getInputs()) animator->add(port);
                for (auto& [pname, port] : node->getOutputs()) animator->add(port);
                node->setListener(animator);
                animator->registerNode(node);
                if (!name.empty() && name != node->getName())
                    animator->renameNode(node->getName(), name);
                auto* rootTime = RootTimeNode::instance();
                if (rootTime && node->getInputs().count("dt"))
                    animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
            }
            std::cout << "[Studio] PerlinFxNode: " << name << " (multi-target)" << std::endl;
            return node;
        }});

    reg.registerType({"ShaderFxNode", "FX", {1.0f, 0.5f, 0.2f, 1.0f},
        [](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* sceneMgr = Engine::instance()->getSceneManager();
            if (!sceneMgr) return nullptr;
            const auto& registry = NodeTypeRegistry::instance();
            auto* node = new ShaderFxNode(name,
                registry.creationText("vert_shader", "perlin_deform.glsl"),
                registry.creationText("frag_shader", "passthrough.frag"),
                sceneMgr);
            auto* animator = Animator::instance();
            if (animator) {
                for (auto& [pname, port] : node->getInputs()) animator->add(port);
                for (auto& [pname, port] : node->getOutputs()) animator->add(port);
                node->setListener(animator);
                animator->registerNode(node);
                auto* rootTime = RootTimeNode::instance();
                if (rootTime && node->getInputs().count("dt")) {
                    animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
                }
            }
            return node;
        }});

    reg.registerType({"TextureBlitterNode", "FX", {1.0f, 0.5f, 0.2f, 1.0f},
        [](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            std::string texName = uniqueName("studio_blittex");
            auto* node = new TextureBlitterNode(texName, name);
            auto* animator = Animator::instance();
            if (animator) {
                for (auto& [pname, port] : node->getInputs()) animator->add(port);
                for (auto& [pname, port] : node->getOutputs()) animator->add(port);
                node->setListener(animator);
                animator->registerNode(node);
            }
            return node;
        }});

    reg.registerType({"WaveVertexShader", "FX", {1.0f, 0.5f, 0.2f, 1.0f},
        [](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* sceneMgr = Engine::instance()->getSceneManager();
            if (!sceneMgr) return nullptr;
            std::string cloneName = uniqueName("studio_wave");
            auto* node = new WaveVertexShader("ogrehead.mesh", cloneName, name);
            auto* animator = Animator::instance();
            if (animator) {
                for (auto& [pname, port] : node->getInputs()) animator->add(port);
                for (auto& [pname, port] : node->getOutputs()) animator->add(port);
                node->setListener(animator);
                animator->registerNode(node);
                if (!name.empty() && name != node->getName())
                    animator->renameNode(node->getName(), name);
                // Link dt from RootTimeNode so waves animate
                auto* rootTime = RootTimeNode::instance();
                if (rootTime && node->getInputs().count("dt"))
                    animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
            }
            return node;
        }});

    reg.registerType({"ColorShiftNode", "FX", {1.0f, 0.5f, 0.2f, 1.0f},
        [](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new ColorShiftNode(name);
            auto* animator = Animator::instance();
            if (animator) {
                for (auto& [pname, port] : node->getInputs()) animator->add(port);
                for (auto& [pname, port] : node->getOutputs()) animator->add(port);
                node->setListener(animator);
                animator->registerNode(node);
            }
            return node;
        }});

    // Audio — les nœuds se retrouvent par leurs liens `audio` dans le graphe. Un nœud
    // créé seul se relie à la chaîne en place, ou crée ce qui lui manque.
    auto addToAnimator = [](AnimationNode* node) {
        auto* animator = Animator::instance();
        if (!animator) return;
        for (auto& [pname, port] : node->getInputs()) animator->add(port);
        for (auto& [pname, port] : node->getOutputs()) animator->add(port);
        node->setListener(animator);
        animator->registerNode(node);
        auto* rootTime = RootTimeNode::instance();
        if (rootTime && node->getInputs().count("dt"))
            animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
    };
    // Relie l'entrée `audio` du nœud à un nœud du type demandé, créé au besoin.
    // Une scène se suffit à elle-même : ses nœuds n'écoutent que les siens, ou ceux du décor commun.
    static const auto canHear = [](const AnimationNode& node, const AnimationNode& source) {
        return !source.getStage() || source.getStage() == node.getStage();
    };
    auto feedAudio = [](AnimationNode& node, const std::string& sourceType, const std::string& suffix, sol::state& lua) {
        auto* animator = Animator::instance();
        if (!animator) return;
        for (auto* source : animator->getSourceNodes(node.getInputs().at("audio")))
            if (source->getTypeName() == sourceType) return;
        AnimationNode* source = nullptr;
        for (const auto& name : animator->getRegisteredNodeNames()) {
            auto* candidate = animator->getRegisteredNode(name);
            if (candidate && candidate->getTypeName() == sourceType && canHear(node, *candidate)) { source = candidate; break; }
        }
        if (!source) source = NodeTypeRegistry::instance().create(sourceType, node.getName() + suffix, lua);
        if (source) animator->link(source->getOutputs().at("audio"), node.getInputs().at("audio"));
    };

    reg.registerType({"AudioCaptureNode", "Audio", {0.8f, 0.3f, 0.8f, 1.0f},
        [addToAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new AudioCaptureNode(name);
            addToAnimator(node);
            return node;
        }});

    reg.registerType({"AudioAnalyzerNode", "Audio", {0.8f, 0.3f, 0.8f, 1.0f},
        [addToAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new AudioAnalyzerNode(name);
            addToAnimator(node);
            return node;
        },
        [feedAudio](AnimationNode& node, sol::state& lua) {
            feedAudio(node, "AudioCaptureNode", "_capture", lua);
        }});

    reg.registerType({"BeatDetectorNode", "Audio", {0.8f, 0.3f, 0.8f, 1.0f},
        [addToAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new BeatDetectorNode(name);
            addToAnimator(node);
            return node;
        },
        [feedAudio](AnimationNode& node, sol::state& lua) {
            feedAudio(node, "AudioAnalyzerNode", "_analyzer", lua);
        }});

    // Video
    reg.registerType({"TheoraClipNode", "Video", {0.9f, 0.8f, 0.2f, 1.0f},
        [](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            // `video_path` est l'ancien nom du réglage.
            const auto& registry = NodeTypeRegistry::instance();
            auto* node = new TheoraClipNode(name, registry.creationText("filename",
                registry.creationText("video_path", "resources/video/bombe.ogg")));
            auto* animator = Animator::instance();
            if (animator) {
                for (auto& [pname, port] : node->getInputs()) animator->add(port);
                for (auto& [pname, port] : node->getOutputs()) animator->add(port);
                node->setListener(animator);
                animator->registerNode(node);
                auto* rootTime = RootTimeNode::instance();
                if (rootTime && node->getInputs().count("dt")) {
                    animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
                }
            }
            return node;
        }});

    // Animation — AnimationStateNode est enregistré plus bas (après la lambda
    // `registerInAnimator`, près des nodes Scene). v3.5.2 Lot AZ.

    // Nœuds écrits en Lua : `lua/studio_nodes.lua` rend, pour chaque type, une fonction qui
    // crée le nœud. L'horloge les alimente comme les autres.
    const auto luaNodeFactory = [](const std::string& type) {
        return [type](const std::string& name, sol::state& lua) -> AnimationNode* {
            auto module = lua.safe_script("return require 'studio_nodes'", sol::script_pass_on_error);
            sol::optional<sol::protected_function> make;
            if (module.valid() && module.get_type() == sol::type::table) make = module.get<sol::table>()[type];
            if (!make) throw std::runtime_error("lua/studio_nodes.lua does not provide " + type
                                                + (module.valid() ? "" : ": " + luaErrorText(module)));
            auto made = (*make)(name);
            if (!made.valid()) throw std::runtime_error(luaErrorText(made));
            auto* node = made.get<AnimationNode*>();
            auto* time = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (time && animator)
                for (const char* port : {"dt", "beatFrac"})
                    if (const auto in = node->getInputs().find(port); in != node->getInputs().end())
                        animator->link(time->getOutputs().at(port), in->second);
            return node;
        };
    };
    const ImVec4 signalColor{0.0f, 0.5f, 1.0f, 1.0f};
    for (const char* type : {"LFONode", "RampNode", "DelayNode", "EnvelopeFollowerNode"})
        reg.registerType({type, "Signal", signalColor, luaNodeFactory(type)});
    reg.registerType({"SubgraphNode", "Logic", {0.5f, 0.5f, 0.5f, 1.0f}, luaNodeFactory("SubgraphNode")});
    reg.registerType({"BandSplitNode", "Audio", {0.8f, 0.3f, 0.8f, 1.0f}, luaNodeFactory("BandSplitNode"),
        // Sans aucune bande reliée, il se branche sur l'analyseur en place, ou en crée un.
        [](AnimationNode& node, sol::state& lua) {
            auto* animator = Animator::instance();
            if (!animator) return;
            const auto band = [](int i) { return "band_" + std::to_string(i); };
            for (int i = 0; i < AudioAnalyzerNode::NUM_BANDS; ++i)
                if (!animator->getSourceNodes(node.getInputs().at(band(i))).empty()) return;
            AnimationNode* analyzer = nullptr;
            for (const auto& name : animator->getRegisteredNodeNames()) {
                auto* candidate = animator->getRegisteredNode(name);
                if (candidate && candidate->getTypeName() == "AudioAnalyzerNode" && canHear(node, *candidate)) { analyzer = candidate; break; }
            }
            if (!analyzer) analyzer = NodeTypeRegistry::instance().create("AudioAnalyzerNode", node.getName() + "_analyzer", lua);
            if (!analyzer) return;
            for (int i = 0; i < AudioAnalyzerNode::NUM_BANDS; ++i)
                animator->link(analyzer->getOutputs().at(band(i)), node.getInputs().at(band(i)));
        }});

    // ── v3.2 New Node Types ─────────────────────────────────────────────────

    // Helper lambda to register a node in the Animator
    auto registerInAnimator = [](AnimationNode* node) {
        auto* animator = Animator::instance();
        if (animator && node) {
            for (auto& [pname, port] : node->getInputs()) animator->add(port);
            for (auto& [pname, port] : node->getOutputs()) animator->add(port);
            node->setListener(animator);
            animator->registerNode(node);
        }
    };

    // Scene nodes
    reg.registerType({"SceneObjectNode", "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& lua) -> AnimationNode* {
            auto* scene = Engine::instance()->getSceneManager();
            if (!scene) return nullptr;
            auto* node = new SceneObjectNode(name, scene);
            registerInAnimator(node);
            // Export SceneNode reference to Lua so scripts (e.g. rotate_head) can access it
            if (node->getSceneNode()) {
                if (!lua["_sceneNodes"].valid()) lua["_sceneNodes"] = lua.create_table();
                lua["_sceneNodes"][name] = node->getSceneNode();
            }
            return node;
        }});

    reg.registerType({"LightNode", "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* scene = Engine::instance()->getSceneManager();
            if (!scene) return nullptr;
            auto* node = new LightNode(name, scene);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"DeformNode", "FX", {1.0f, 0.5f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new DeformNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"ShotNode", "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* scene = Engine::instance()->getSceneManager();
            if (!scene) return nullptr;
            auto* node = new ShotNode(name, scene);
            registerInAnimator(node);
            return node;
        }});

    // Nœuds faits d'un nom et d'un décor.
    const auto registerInScene = [&]<class Node>(std::type_identity<Node>, const char* type) {
        reg.registerType({type, "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
            [registerInAnimator](const std::string& name, sol::state&) -> AnimationNode* {
                auto* scene = Engine::instance()->getSceneManager();
                if (!scene) return nullptr;
                auto* node = new Node(name, scene);
                registerInAnimator(node);
                return node;
            }});
    };
    registerInScene(std::type_identity<SwarmNode>{}, "SwarmNode");
    registerInScene(std::type_identity<FixtureNode>{}, "FixtureNode");
    registerInScene(std::type_identity<TrussNode>{}, "TrussNode");

    // Lumière de scène : nœuds sans corps dans le décor.
    const auto registerLight = [&]<class Node>(std::type_identity<Node>, const char* type) {
        reg.registerType({type, "Light", {0.98f, 0.72f, 0.25f, 1.0f},
            [registerInAnimator](const std::string& name, sol::state&) -> AnimationNode* {
                auto* node = new Node(name);
                registerInAnimator(node);
                return node;
            }});
    };
    registerLight(std::type_identity<LightPatternNode>{}, "LightPatternNode");
    registerLight(std::type_identity<PictureLightsNode>{}, "PictureLightsNode");
    registerLight(std::type_identity<LightGroupNode>{}, "LightGroupNode");
    registerLight(std::type_identity<DmxInputNode>{}, "DmxInputNode");
    registerLight(std::type_identity<DmxOutputNode>{}, "DmxOutputNode");
    registerLight(std::type_identity<DmxTapeNode>{}, "DmxTapeNode");
    registerInScene(std::type_identity<GpuParticleNode>{}, "GpuParticleNode");
    registerInScene(std::type_identity<TextNode>{}, "TextNode");
    registerInScene(std::type_identity<RibbonNode>{}, "RibbonNode");
    registerInScene(std::type_identity<SculptNode>{}, "SculptNode");
    registerInScene(std::type_identity<TunnelNode>{}, "TunnelNode");
    registerInScene(std::type_identity<WorldNode>{}, "WorldNode");
    registerInScene(std::type_identity<GraphicNode>{}, "GraphicNode");

    reg.registerType({"LightRigNode", "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* scene = Engine::instance()->getSceneManager();
            if (!scene) return nullptr;
            auto* node = new LightRigNode(name, scene);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"EnvironmentNode", "Environment", {0.2f, 0.7f, 0.3f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* scene = Engine::instance()->getSceneManager();
            if (!scene) return nullptr;
            auto* node = new EnvironmentNode(name, scene);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"FullscreenOverlayNode", "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* scene = Engine::instance()->getSceneManager();
            if (!scene) return nullptr;
            auto* node = new FullscreenOverlayNode(name, scene);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"TextureCycleNode", "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new TextureCycleNode(name);
            registerInAnimator(node);
            // Wire dt port from RootTimeNode for transition + bpm_synced timing.
            auto* root = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (root && animator && node->getInputs().count("dt"))
                animator->link(root->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    // Lot AV — TextureSetNode (repro 2006 du couple {gray, color, factor}).
    reg.registerType({"TextureSetNode", "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new TextureSetNode(name);
            registerInAnimator(node);
            auto* root = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (root && animator && node->getInputs().count("dt"))
                animator->link(root->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    reg.registerType({"TextureBlendNode", "FX", {1.0f, 0.5f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new TextureBlendNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"TextureFeedbackNode", "FX", {1.0f, 0.5f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new TextureFeedbackNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"VideoCrossfadeNode", "Video", {0.9f, 0.8f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new VideoCrossfadeNode(name);
            registerInAnimator(node);
            // Wire dt port from RootTimeNode for auto_crossfade_bpm timing.
            auto* root = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (root && animator && node->getInputs().count("dt"))
                animator->link(root->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    reg.registerType({"MaterialAnimNode", "Scene", {0.2f, 0.8f, 0.6f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new MaterialAnimNode(name);
            registerInAnimator(node);
            auto* root = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (root && animator && node->getInputs().count("dt"))
                animator->link(root->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    reg.registerType({"VideoLibraryNode", "Video", {0.9f, 0.8f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new VideoLibraryNode(name);
            registerInAnimator(node);
            auto* root = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (root && animator && node->getInputs().count("dt"))
                animator->link(root->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    reg.registerType({"BillboardLayerNode", "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* scene = Engine::instance()->getSceneManager();
            if (!scene) return nullptr;
            auto* node = new BillboardLayerNode(name, scene);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"JoystickRouterNode", "Input", {0.35f, 0.65f, 0.95f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new JoystickRouterNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"VideoSlicerNode", "Video", {0.9f, 0.8f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new VideoSlicerNode(name);
            registerInAnimator(node);
            auto* root = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (root && animator && node->getInputs().count("dt"))
                animator->link(root->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    reg.registerType({"MultiTextureBankNode", "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new MultiTextureBankNode(name);
            registerInAnimator(node);
            auto* root = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (root && animator && node->getInputs().count("dt"))
                animator->link(root->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    reg.registerType({"NoiseTextureNode", "FX", {1.0f, 0.5f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new NoiseTextureNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"SpectrogramTextureNode", "FX", {1.0f, 0.5f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new SpectrogramTextureNode(name);
            registerInAnimator(node);
            return node;
        }});

    // v3.5.2 Lot U — GrayscaleNode (BT.709 runtime desat)
    reg.registerType({"GrayscaleNode", "FX", {1.0f, 0.5f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new GrayscaleNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"LiveCameraNode", "Video", {0.9f, 0.8f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new LiveCameraNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"SilhouetteNode", "Video", {0.9f, 0.8f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new SilhouetteNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"FluidNode", "FX", {1.0f, 0.5f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new FluidNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"ArtnetVideoMapperNode", "Output", {0.9f, 0.5f, 0.9f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new ArtnetVideoMapperNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"ParticleNode", "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* scene = Engine::instance()->getSceneManager();
            if (!scene) return nullptr;
            auto* node = new ParticleNode(name, scene);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"CameraNode", "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* scene = Engine::instance()->getSceneManager();
            if (!scene) return nullptr;
            auto* node = new CameraNode(name, scene);
            registerInAnimator(node);
            auto* rootTime = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (rootTime && animator && node->getInputs().count("dt"))
                animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    // Animation — v3.5.2 Lot AZ : pipeline mesh animé. Le node lit l'AnimationState
    // de l'entité d'un SceneObjectNode amont (mesh riggé : ninja/robot/fish) via le
    // port entity-link, et la pilote par `time` (scrub) ou auto-advance `dt`*`speed`.
    // (L'ancien crash venait de SceneManager::getAnimation ; on utilise désormais
    //  entity->getAnimationState, l'API correcte pour les anims squelettiques.)
    reg.registerType({"AnimationStateNode", "Animation", {0.9f, 0.6f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* scene = Engine::instance()->getSceneManager();
            if (!scene) return nullptr;
            auto* node = new AnimationStateNode(name, scene);
            registerInAnimator(node);
            // Auto-link RootTime.dt → node.dt pour l'auto-advance « out of the box ».
            auto* rootTime = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (rootTime && animator && node->getInputs().count("dt"))
                animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    // Environment nodes
    reg.registerType({"SkyboxNode", "Environment", {0.2f, 0.7f, 0.3f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* scene = Engine::instance()->getSceneManager();
            if (!scene) return nullptr;
            auto* node = new SkyboxNode(name, scene);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"FogNode", "Environment", {0.2f, 0.7f, 0.3f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* scene = Engine::instance()->getSceneManager();
            if (!scene) return nullptr;
            auto* node = new FogNode(name, scene);
            registerInAnimator(node);
            return node;
        }});

    // PostProcess
    reg.registerType({"CompositorNode", "PostProcess", {0.7f, 0.2f, 0.7f, 1.0f},
        [this, registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new CompositorNode(name, mEngine ? mEngine->getPostProcessStack() : nullptr);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"PostProcessNode", "PostProcess", {0.7f, 0.2f, 0.7f, 1.0f},
        [this, registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            PostProcessStack* stack = mEngine ? mEngine->getPostProcessStack() : nullptr;
            auto* node = new PostProcessNode(name, stack);
            registerInAnimator(node);
            return node;
        }});

    // ── TextureNode ──────────────────────────────────────────────────────
    reg.registerType({"TextureNode", "Scene", {0.2f, 0.8f, 0.6f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new TextureNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"FacesNode", "Scene", {0.3f, 0.75f, 0.55f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new FacesNode(name);
            registerInAnimator(node);
            return node;
        }});

    // ── MaterialNode ─────────────────────────────────────────────────────
    reg.registerType({"MaterialNode", "Scene", {0.6f, 0.2f, 0.8f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new MaterialNode(name);
            registerInAnimator(node);
            return node;
        }});

    // v3.5.2 Lot T — MaterialBridgeNode (universal mat → mesh router)
    reg.registerType({"MaterialBridgeNode", "Scene", {0.0f, 0.7f, 0.7f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new MaterialBridgeNode(name);
            registerInAnimator(node);
            return node;
        }});

    // Signal extensions
    reg.registerType({"BeatTriggerNode", "Signal", {0.0f, 0.5f, 1.0f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new BeatTriggerNode(name);
            registerInAnimator(node);
            auto* rootTime = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (rootTime && animator) {
                if (node->getInputs().count("beat"))
                    animator->link(rootTime->getOutputs().at("beat"), node->getInputs().at("beat"));
                if (node->getInputs().count("beatFrac"))
                    animator->link(rootTime->getOutputs().at("beatFrac"), node->getInputs().at("beatFrac"));
                if (node->getInputs().count("dt"))
                    animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
            }
            return node;
        }});

    // Math nodes
    reg.registerType({"MathNode", "Math", {0.6f, 0.6f, 0.6f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new MathNode(name);
            registerInAnimator(node);
            return node;
        }});

    // v3.5 Lot K: GamepadNode exposes the full state of a connected gamepad
    // as DAG output ports (sticks/triggers/buttons/gyro/accel/touchpad/battery).
    reg.registerType({"GamepadNode", "Input", {0.35f, 0.65f, 0.95f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new GamepadNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"MixerNode", "Math", {0.6f, 0.6f, 0.6f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new MixerNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"MusicNode", "Audio", {0.8f, 0.3f, 0.8f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new MusicNode(name);
            registerInAnimator(node);
            return node;
        }});
    reg.registerType({"ControlsNode", "Signal", {0.0f, 0.5f, 1.0f, 1.0f},
        [registerInAnimator, &reg](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new ControlsNode(name, reg.creationText("knobs", "Amount=0.5; Speed=0.5"));
            registerInAnimator(node);
            return node;
        }});
    reg.registerType({"PaletteNode", "Color", {1.0f, 0.5f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new PaletteNode(name);
            registerInAnimator(node);
            return node;
        }});
    reg.registerType({"StepSequencerNode", "Signal", {0.0f, 0.5f, 1.0f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new StepSequencerNode(name);
            registerInAnimator(node);
            return node;
        }});
    reg.registerType({"SceneNode", "Scene", {0.2f, 0.8f, 0.4f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new SceneNode(name);
            registerInAnimator(node);
            return node;
        }});
    reg.registerType({"MapperNode", "Math", {0.6f, 0.6f, 0.6f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new MapperNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"TriggerNode", "Signal", {0.0f, 0.5f, 1.0f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new TriggerNode(name);
            registerInAnimator(node);
            auto* rootTime = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (rootTime && animator && node->getInputs().count("dt"))
                animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    reg.registerType({"SplitterNode", "Signal", {0.0f, 0.5f, 1.0f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new SplitterNode(name);
            registerInAnimator(node);
            return node;
        }});

    // MIDI nodes (v3.3)
    reg.registerType({"MidiInputNode", "Input", {0.9f, 0.2f, 0.6f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new MidiInputNode(name);
            registerInAnimator(node);
            auto* rootTime = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (rootTime && animator && node->getInputs().count("dt"))
                animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    reg.registerType({"OscInputNode", "Input", {0.2f, 0.8f, 0.5f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new OscInputNode(name);
            registerInAnimator(node);
            auto* rootTime = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (rootTime && animator && node->getInputs().count("dt"))
                animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    reg.registerType({"OscOutputNode", "Output", {0.5f, 0.8f, 0.2f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new OscOutputNode(name);
            registerInAnimator(node);
            auto* rootTime = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (rootTime && animator && node->getInputs().count("dt"))
                animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    reg.registerType({"MidiOutputNode", "Output", {0.6f, 0.2f, 0.9f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new MidiOutputNode(name);
            registerInAnimator(node);
            auto* rootTime = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (rootTime && animator && node->getInputs().count("dt"))
                animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    reg.registerType({"NdiOutputNode", "Output", {0.2f, 0.7f, 0.9f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new NdiOutputNode(name);
            registerInAnimator(node);
            auto* rootTime = RootTimeNode::instance();
            auto* animator = Animator::instance();
            if (rootTime && animator && node->getInputs().count("dt"))
                animator->link(rootTime->getOutputs().at("dt"), node->getInputs().at("dt"));
            return node;
        }});

    // Stage nodes (v3.4)
    reg.registerType({"WarpNode", "Stage", {0.9f, 0.5f, 0.1f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new WarpNode(name);
            registerInAnimator(node);
            return node;
        }});

    reg.registerType({"BlendNode", "Stage", {0.9f, 0.5f, 0.1f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new BlendNode(name);
            registerInAnimator(node);
            return node;
        }});

    // TextureShareOutputNode (v3.4 Lot H + Lot N cross-platform)
    reg.registerType({"TextureShareOutputNode", "Output", {0.3f, 0.9f, 0.6f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new TextureShareOutputNode(name);
            registerInAnimator(node);
            return node;
        }});

    // Legacy alias for v3.4.0 project compatibility (SpoutOutputNode → TextureShareOutputNode).
    reg.registerType({"SpoutOutputNode", "Output", {0.3f, 0.9f, 0.6f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new TextureShareOutputNode(name);
            registerInAnimator(node);
            return node;
        }});

    // ArtnetOutputNode (v3.4 Lot J) — DMX over Artnet UDP
    reg.registerType({"ArtnetOutputNode", "Output", {0.9f, 0.5f, 0.9f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new ArtnetOutputNode(name);
            registerInAnimator(node);
            return node;
        }});

    // v3.5 Lot M — ArtnetInputNode : symmetric counterpart on UDP 6454.
    reg.registerType({"ArtnetInputNode", "Input", {0.5f, 0.9f, 0.9f, 1.0f},
        [registerInAnimator](const std::string& name, sol::state& /*lua*/) -> AnimationNode* {
            auto* node = new ArtnetInputNode(name);
            registerInAnimator(node);
            return node;
        }});
}

} // namespace bbfx
