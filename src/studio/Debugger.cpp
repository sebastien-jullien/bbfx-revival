#include "Debugger.h"
#include "Autotest.h"
#include "commands/CommandManager.h"
#include "commands/NodeCommands.h"
#include "commands/SceneCommands.h"
#include "DagSnapshot.h"
#include "GridWarpProfile.h"
#include "MaterialEdits.h"
#include "nodes/ArtnetOutputNode.h"
#include "../network/ArtnetInput.h"
#include "nodes/BillboardLayerNode.h"
#include "nodes/CameraNode.h"
#include "nodes/FullscreenOverlayNode.h"
#include "nodes/JoystickRouterNode.h"
#include "nodes/MaterialAnimNode.h"
#include "nodes/MaterialBridgeNode.h"
#include "nodes/MidiOutputNode.h"
#include "nodes/MultiTextureBankNode.h"
#include "nodes/SceneObjectNode.h"
#include "nodes/TextureCycleNode.h"
#include "nodes/VideoCrossfadeNode.h"
#include "nodes/VideoLibraryNode.h"
#include "nodes/VideoSlicerNode.h"
#include "NodeTypeRegistry.h"
#include "OutputManager.h"
#include "panels/CompositorStackPanel.h"
#include "panels/LearnPanel.h"
#include "panels/NodeEditorPanel.h"
#include "panels/SurfaceEditorPanel.h"
#include "PresetLoader.h"
#include "render/Matter.h"
#include "ResourceEnumerator.h"
#include "StudioApp.h"
#include "SurfaceMap.h"
#include "ZoneSnapshot.h"
#include "../core/AnimationNode.h"
#include "../core/Animator.h"
#include "../core/AssetManifest.h"
#include "../core/Engine.h"
#include "../core/PrimitiveNodes.h"
#include "../fx/GrayscaleNode.h"
#include "../fx/NoiseTextureNode.h"
#include "../fx/SpectrogramTextureNode.h"
#include "../fx/TextureBlendNode.h"
#include "../fx/TextureFeedbackNode.h"
#include "../midi/MidiDeviceManager.h"
#include "../midi/MidiLearnManager.h"
#include "../midi/MidiMessage.h"
#include "../network/HttpClient.h"
#include "../plugin/CommunityIndex.h"
#include "../plugin/PluginHotReloader.h"
#include "../plugin/PluginManager.h"
#include "../plugin/PluginManifest.h"
#include "../plugin/PluginValidator.h"
#include "../video/TheoraClip.h"
#include "../video/TheoraClipNode.h"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <OgreCamera.h>
#include <OgreSceneNode.h>
#include <sstream>
#include <thread>
#include <utility>

namespace bbfx {

static StudioApp* sApp = nullptr;

// ── File des opérations différées ────────────────────────────────────────────
// Créer un nœud depuis un appel Lua (console réseau, script) ré-entrerait dans Lua :
// l'opération est mise en file et exécutée au début de l'image suivante.
struct PendingOp {
    std::string action, arg1, arg2;
    std::string paramName, paramValue;        // réglage posé après la création
    std::string preParamName, preParamValue;  // réglage donné à la fabrique
    int presetId = 0;                         // copie de preset à charger ou retirer
    /// Commande en attente du nœud qu'elle vise. `actual` traduit le nom demandé en nom obtenu.
    using Names = std::function<std::string(const std::string&)>;
    std::function<void(const Names& actual)> call;
};
static std::vector<PendingOp> sPending;

/// Vrai si la création de ce nœud est demandée mais pas encore faite : ce qui le vise doit
/// alors attendre son tour dans la file, au lieu d'échouer.
static bool isAwaited(const std::string& name) {
    return std::any_of(sPending.begin(), sPending.end(), [&](const PendingOp& op) {
        return op.action == "create" && op.arg2 == name;
    });
}

static bool queueCall(std::function<void(const PendingOp::Names&)> call) {
    PendingOp op;
    op.action = "call";
    op.call = std::move(call);
    sPending.push_back(std::move(op));
    return true;
}

static PendingOp presetOp(const char* action, int id) {
    PendingOp op;
    op.action = action;
    op.presetId = id;
    return op;
}

int Debugger::queuePreset(const std::string& presetName, const std::string& object) {
    const int id = PresetLoader::reserve(presetName, object);
    sPending.push_back(presetOp("preset", id));
    return id;
}

int Debugger::queuePresetForSelection(const std::string& presetName) {
    return queuePreset(presetName, sApp ? sApp->chosenObject() : "");
}

void Debugger::queuePresetUnload(int instanceId) {
    sPending.push_back(presetOp("unload_preset", instanceId));
}

// v3.5.2 Sprint S6 Lot X — preset-load callbacks (fired after CompoundCommand executes).
// v3.5.2 Sprint S7 Lot AA — keyed by stable id for explicit unregister (no leak in tests).
/// Créations demandées et ratées depuis le début du dernier autotest.
std::vector<std::string> sFailedCreations;
std::map<int, Debugger::PresetLoadCallback> sPresetLoadCallbacks;
static int sNextPresetCallbackId = 1;

int Debugger::registerPresetLoadCallback(PresetLoadCallback cb) {
    if (!cb) return 0;
    int id = sNextPresetCallbackId++;
    sPresetLoadCallbacks[id] = std::move(cb);
    return id;
}

void Debugger::unregisterPresetLoadCallback(int id) {
    sPresetLoadCallbacks.erase(id);
}

void Debugger::install(sol::state& lua, StudioApp* app) {
    sApp = app;
    sol::table dbg = lua.create_named_table("dbg");

    lua.set_function("_dbg_process_pending", [&lua]() {
        if (sPending.empty()) return;
        auto ops = std::move(sPending);
        sPending.clear();
        // Nom demandé → nom obtenu, pour les réglages qui suivent une création dont le
        // nom était déjà pris.
        std::map<std::string, std::string> renamed;
        for (auto& op : ops) {
            // Un nœud en attente de suppression libère son nom avant toute création.
            if (op.action == "create" || op.action == "preset") flushPendingDeletes();
            if (op.action == "create") {
                {
                    const std::string wanted = op.arg2;
                    if (Animator::instance()) op.arg2 = Animator::instance()->uniqueNodeName(wanted);
                    if (op.arg2 != wanted) {
                        std::cerr << "[dbg] The name '" << wanted << "' is already used: the node is called '"
                                  << op.arg2 << "'" << std::endl;
                        renamed[wanted] = op.arg2;
                    } else {
                        renamed.erase(wanted);
                    }
                }
                // Le réglage est donné à la fabrique : certains nœuds s'en servent pour se
                // construire (fichier vidéo, shaders). Les autres le reçoivent ensuite.
                nlohmann::json params = nlohmann::json::object();
                if (!op.preParamName.empty()) params[op.preParamName] = op.preParamValue;
                if (!op.paramName.empty()) params[op.paramName] = op.paramValue;
                CommandManager::instance().execute(std::make_unique<CreateNodeCommand>(
                    op.arg1, op.arg2, lua, nlohmann::json{{"params", params}}));
                // L'horloge est celle du programme : elle garde son nom.
                auto* node = !Animator::instance() ? nullptr
                    : op.arg1 == "RootTimeNode" ? RootTimeNode::instance() : Animator::instance()->getRegisteredNode(op.arg2);
                // Post-create param injection (v3.2.4)
                if (node && !op.paramName.empty() && node->getParamSpec()) {
                    auto* p = node->getParamSpec()->getParam(op.paramName);
                    if (p) p->stringVal = op.paramValue;
                    // Force an update so the node picks up the new param immediately
                    // (isolated nodes don't receive graph-driven updates)
                    node->tick();
                }
                std::cout << "[dbg] Created " << op.arg1 << " '" << op.arg2 << "': "
                          << (node ? "OK" : "FAILED") << std::endl;
                if (!node) sFailedCreations.push_back(op.arg1 + " '" + op.arg2 + "'");
            } else if (op.action == "preset") {
                if (PresetLoader::load(op.presetId, lua)) {
                    // Copie locale : un rappel peut en inscrire ou en retirer un autre.
                    const auto nodes = PresetLoader::find(op.presetId)->nodes;
                    const auto snapshot = sPresetLoadCallbacks;
                    for (const auto& [cbId, cb] : snapshot) {
                        if (cb) cb(nodes);
                    }
                }
            } else if (op.action == "unload_preset") {
                const int count = PresetLoader::unload(op.presetId, lua);
                std::cout << "[dbg] Preset removed (" << count << " nodes)" << std::endl;
            } else if (op.action == "delete") {
                auto* animator = Animator::instance();
                if (animator) {
                    // Un nœud de preset emporte sa copie entière, et elle seule.
                    if (const auto* inst = PresetLoader::ownerOf(op.arg1)) {
                        const int count = PresetLoader::unload(inst->id, lua);
                        std::cout << "[dbg] Deleted preset group (" << count << " nodes)" << std::endl;
                    } else {
                        CommandManager::instance().execute(
                            std::make_unique<DeleteNodeCommand>(op.arg1, lua));
                        std::cout << "[dbg] Deleted '" << op.arg1 << "'" << std::endl;
                    }
                }
            } else if (op.action == "call") {
                op.call([&](const std::string& name) {
                    const auto it = renamed.find(name);
                    return it == renamed.end() ? name : it->second;
                });
            } else if (op.action == "set_param") {
                // v3.5.2: deferred set_param chained after a deferred create.
                // arg1=nodeName, arg2=paramName, paramValue=value (string).
                // For numeric/bool params, the string is parsed.
                auto* animator = Animator::instance();
                if (animator) {
                    if (auto rn = renamed.find(op.arg1); rn != renamed.end()) op.arg1 = rn->second;
                    auto* node = animator->getRegisteredNode(op.arg1);
                    if (node && node->getParamSpec()) {
                        auto* p = node->getParamSpec()->getParam(op.arg2);
                        if (p) {
                            p->stringVal = op.paramValue;
                            // Best-effort parse for numeric/bool param types.
                            try {
                                if (p->type == ParamType::INT)
                                    p->intVal = std::stoi(op.paramValue);
                                else if (p->type == ParamType::FLOAT)
                                    p->floatVal = std::stof(op.paramValue);
                                else if (p->type == ParamType::BOOL)
                                    p->boolVal = (op.paramValue == "true" || op.paramValue == "1");
                            } catch (...) { /* keep stringVal as-is */ }
                            node->update();
                            std::cout << "[dbg] set_param (deferred) " << op.arg1 << "."
                                      << op.arg2 << " = '" << op.paramValue << "'" << std::endl;
                        } else {
                            std::cerr << "[dbg] set_param (deferred): param '" << op.arg2
                                      << "' not found on '" << op.arg1 << "'" << std::endl;
                        }
                    } else {
                        std::cerr << "[dbg] set_param (deferred): node '" << op.arg1
                                  << "' not found or no ParamSpec" << std::endl;
                    }
                }
            }
        }
    });

    // ── Node creation (deferred) ───────────────────────────────────────
    dbg["create"] = [](const std::string& typeName, const std::string& nodeName) -> bool {
        sPending.push_back({"create", typeName, nodeName, "", "", "", ""});
        std::cout << "[dbg] Queued: create " << typeName << " '" << nodeName << "'" << std::endl;
        return true;
    };

    // ── Node creation with post-create param injection (v3.2.4) ──
    dbg["create_with_param"] = [](const std::string& typeName, const std::string& nodeName,
                                   const std::string& paramName, const std::string& paramValue) -> bool {
        sPending.push_back({"create", typeName, nodeName, paramName, paramValue, "", ""});
        std::cout << "[dbg] Queued: create " << typeName << " '" << nodeName
                  << "' + set " << paramName << "=" << paramValue << std::endl;
        return true;
    };

    // ── Node creation with its two shader programs (v3.2.4) ──
    dbg["create_with_shader"] = [](const std::string& nodeName,
                                    const std::string& vertShader, const std::string& fragShader) -> bool {
        sPending.push_back({"create", "ShaderFxNode", nodeName,
                            "", "",
                            "vert_shader", vertShader});
        // Store frag_shader in paramName/paramValue (will be consumed pre-create)
        auto& op = sPending.back();
        op.paramName = "frag_shader";
        op.paramValue = fragShader;
        std::cout << "[dbg] Queued: create ShaderFxNode '" << nodeName
                  << "' vert=" << vertShader << " frag=" << fragShader << std::endl;
        return true;
    };

    // ── v3.5.2 Lot S — REPL Lua eval helper ──
    // Lightweight live-coding shim: run a Lua snippet inside the live state.
    // Returns true on success, false on parse/runtime error. Output goes to
    // standard stdout (the ConsolePanel UI extension is followed up in a
    // dedicated iteration; the language-level surface is exposed here so
    // tests + scripts can validate the behavior right now).
    dbg["lua_eval"] = [&lua](const std::string& code) -> bool {
        sol::protected_function_result r = lua.safe_script(code, sol::script_pass_on_error);
        if (!r.valid()) {
            sol::error err = r;
            std::cerr << "[dbg] lua_eval error: " << err.what() << std::endl;
            return false;
        }
        return true;
    };

    // ── v3.5.2 Lot O — SpectrogramTextureNode helper ──
    dbg["spectrogram"] = [](const std::string& nodeName,
                             sol::optional<std::string> colormapOpt) -> bool {
        sPending.push_back({"create", "SpectrogramTextureNode", nodeName, "", "", "", ""});
        if (colormapOpt && !colormapOpt->empty()) {
            sPending.push_back({"set_param", nodeName, "colormap", "", *colormapOpt, "", ""});
        }
        std::cout << "[dbg] Queued: spectrogram '" << nodeName << "'" << std::endl;
        return true;
    };

    // ── v3.5.2 Lot M — MultiTextureBankNode + NoiseTextureNode helpers ──
    dbg["multi_texture_bank"] = [](const std::string& nodeName,
                                    sol::table presets,
                                    sol::optional<int> slotCountOpt) -> bool {
        // Encode: rows separated by ';', columns by '|'.
        std::ostringstream oss;
        bool firstRow = true;
        for (auto& kv : presets) {
            if (!kv.second.is<sol::table>()) continue;
            sol::table row = kv.second;
            if (!firstRow) oss << ';';
            firstRow = false;
            bool firstCol = true;
            for (auto& ck : row) {
                if (!ck.second.is<std::string>()) continue;
                if (!firstCol) oss << '|';
                firstCol = false;
                oss << ck.second.as<std::string>();
            }
        }
        sPending.push_back({"create", "MultiTextureBankNode", nodeName,
                            "presets", oss.str(), "", ""});
        if (slotCountOpt) {
            sPending.push_back({"set_param", nodeName, "slot_count", "",
                                std::to_string(*slotCountOpt), "", ""});
        }
        std::cout << "[dbg] Queued: multi_texture_bank '" << nodeName
                  << "' presets='" << oss.str() << "'" << std::endl;
        return true;
    };

    dbg["noise_texture"] = [](const std::string& nodeName,
                               sol::optional<std::string> typeOpt) -> bool {
        sPending.push_back({"create", "NoiseTextureNode", nodeName, "", "", "", ""});
        if (typeOpt && !typeOpt->empty()) {
            sPending.push_back({"set_param", nodeName, "noise_type", "", *typeOpt, "", ""});
        }
        std::cout << "[dbg] Queued: noise_texture '" << nodeName << "'" << std::endl;
        return true;
    };

    // ── v3.5.2 Lot L — VideoSlicerNode helper ──
    dbg["video_slicer"] = [](const std::string& nodeName,
                              sol::optional<std::string> clipNodeNameOpt) -> bool {
        sPending.push_back({"create", "VideoSlicerNode", nodeName, "", "", "", ""});
        std::cout << "[dbg] Queued: video_slicer '" << nodeName << "'";
        if (clipNodeNameOpt) std::cout << " clip=" << *clipNodeNameOpt;
        std::cout << std::endl;
        return true;
    };

    // ── v3.5.2 Lot K — TextureFeedbackNode helper ──
    dbg["texture_feedback"] = [](const std::string& nodeName,
                                  sol::optional<std::string> blendOpt) -> bool {
        sPending.push_back({"create", "TextureFeedbackNode", nodeName, "", "", "", ""});
        if (blendOpt && !blendOpt->empty()) {
            sPending.push_back({"set_param", nodeName, "blend_mode", "", *blendOpt, "", ""});
        }
        std::cout << "[dbg] Queued: texture_feedback '" << nodeName << "'" << std::endl;
        return true;
    };

    // ── v3.5.2 Lot I — BillboardLayerNode + JoystickRouterNode helpers ──
    dbg["billboard_layer"] = [](const std::string& nodeName,
                                 const std::string& materialName,
                                 sol::optional<float> wOpt,
                                 sol::optional<float> hOpt) -> bool {
        sPending.push_back({"create", "BillboardLayerNode", nodeName,
                            "material", materialName, "", ""});
        if (wOpt) sPending.push_back({"set_param", nodeName, "width",  "",
                                      std::to_string(*wOpt), "", ""});
        if (hOpt) sPending.push_back({"set_param", nodeName, "height", "",
                                      std::to_string(*hOpt), "", ""});
        std::cout << "[dbg] Queued: billboard_layer '" << nodeName
                  << "' material=" << materialName << std::endl;
        return true;
    };

    dbg["joystick_router"] = [](const std::string& nodeName,
                                 sol::optional<int> btnOpt,
                                 sol::optional<int> axOpt,
                                 sol::optional<std::string> modeOpt) -> bool {
        sPending.push_back({"create", "JoystickRouterNode", nodeName, "", "", "", ""});
        if (btnOpt) sPending.push_back({"set_param", nodeName, "button_index", "",
                                        std::to_string(*btnOpt), "", ""});
        if (axOpt)  sPending.push_back({"set_param", nodeName, "axis_index", "",
                                        std::to_string(*axOpt), "", ""});
        if (modeOpt && !modeOpt->empty())
            sPending.push_back({"set_param", nodeName, "mode", "", *modeOpt, "", ""});
        std::cout << "[dbg] Queued: joystick_router '" << nodeName << "'" << std::endl;
        return true;
    };

    // ── v3.5.2 Lot H — VideoLibraryNode helper ──
    dbg["video_library"] = [](const std::string& nodeName,
                              sol::table clips) -> bool {
        std::ostringstream oss;
        bool first = true;
        for (auto& kv : clips) {
            if (kv.second.is<std::string>()) {
                if (!first) oss << ';';
                first = false;
                oss << kv.second.as<std::string>();
            }
        }
        sPending.push_back({"create", "VideoLibraryNode", nodeName,
                            "clips", oss.str(), "", ""});
        std::cout << "[dbg] Queued: video_library '" << nodeName
                  << "' clips=" << oss.str() << std::endl;
        return true;
    };

    // ── Lot AV.5 round 29 (I-2056) — diagnostic helpers TheoraClipNode ──
    // Expose le frame-index forward de la dernière frame BLITTÉE par le clip
    // (utilisé par les POC de validation mirror reverse). Retourne -1 si le
    // node n'existe pas / n'est pas un TheoraClipNode / clip dormant.
    auto getClipPtr = [](const std::string& nodeName) -> TheoraClip* {
        auto* animator = Animator::instance();
        if (!animator) return nullptr;
        auto* node = dynamic_cast<TheoraClipNode*>(animator->getRegisteredNode(nodeName));
        return node ? node->getClip() : nullptr;
    };
    dbg["video_blitted_index"] = [getClipPtr](const std::string& nodeName) -> int {
        auto* c = getClipPtr(nodeName);
        return c ? c->getShownFrame() : -1;
    };
    dbg["video_current_index"] = [getClipPtr](const std::string& nodeName) -> int {
        auto* c = getClipPtr(nodeName);
        return c ? c->getCurrentFrame() : -1;
    };
    dbg["video_total_frames"] = [getClipPtr](const std::string& nodeName) -> int {
        auto* c = getClipPtr(nodeName);
        return c ? c->getTotalFrameCount() : -1;
    };
    dbg["video_time"] = [getClipPtr](const std::string& nodeName) -> float {
        auto* c = getClipPtr(nodeName);
        return c ? c->getTime() : -1.0f;
    };
    dbg["video_duration"] = [getClipPtr](const std::string& nodeName) -> float {
        auto* c = getClipPtr(nodeName);
        return c ? c->getDuration() : -1.0f;
    };
    dbg["video_decoded"] = [getClipPtr](const std::string& nodeName) -> int {
        auto* c = getClipPtr(nodeName);
        return c ? c->getDecodedCount() : -1;
    };
    /// La prochaine image vidéo met `seconds` de plus à venir, comme sur un PC surchargé.
    dbg["video_slow"] = [](double seconds) { TheoraClip::slowNext(static_cast<int>(seconds * 1000.0)); };
    dbg["video_is_reversed"] = [getClipPtr](const std::string& nodeName) -> bool {
        auto* c = getClipPtr(nodeName);
        return c ? c->isReversed() : false;
    };
    dbg["video_set_reverse"] = [getClipPtr](const std::string& nodeName, bool rev) -> bool {
        auto* c = getClipPtr(nodeName);
        if (!c) return false;
        c->setReverse(rev);
        return true;
    };

    // ── Lot AV.5 round 31 (I-2056) — asset mirror verification ──
    // Vérifie pixel-par-pixel que `forward_stream[X]` et `reverse_stream[totalFwd-1-X]`
    // représentent la MÊME SOURCE FRAME. Décode chaque frame indépendamment via
    // un TheoraReader frais (= pas via le clip actif, pour ne pas perturber son
    // état). Compare les buffers Y (intensité). Retourne :
    //   { fwd_idx, rev_idx, mean_abs_diff, max_abs_diff, identical }
    //
    // Si mean_abs_diff << 10 → mapping correct (juste compression noise).
    // Si mean_abs_diff > 30 → mapping potentiellement off (off-by-one ?).
    //
    // Usage Lua : local r = dbg.video_verify_mirror("resources/video/bombe.ogg",
    //                                                "resources/video/bombe_reverse.ogg", 100)
    //             print(r.mean_abs_diff, r.max_abs_diff)
    // ── Lot AV.5 round 31 — sequential vs seek decode comparison ──
    // Décode une frame d'un stream Theora via 2 méthodes : (1) seek to idx +
    // get + (2) sequential read jusqu'à idx + get. Compare pixel-par-pixel.
    // Si différent → seekToFrameIndex est bugué.
    // Retourne { method_a_idx, method_b_idx, mean_diff, max_diff, identical }.
    dbg["video_verify_seek"] = [&lua](const std::string& file, int targetIdx) -> sol::table {
        sol::table result = lua.create_table();
        result["file"] = file;
        result["target_idx"] = targetIdx;
        result["ok"] = false;
        try {
            // Method A : seek + getCurrentFrame
            auto rA = std::make_unique<TheoraReader>(file);
            rA->readHeaders();
            int total = rA->getTotalFrameCount();
            if (targetIdx < 0 || targetIdx >= total) {
                result["error"] = "idx out of range";
                return result;
            }
            rA->seekToFrameIndex(targetIdx);
            th_ycbcr_buffer bufA;
            if (!rA->getCurrentFrame(bufA)) {
                result["error"] = "seek/getCurrentFrame failed";
                return result;
            }
            // Sauve une copie locale du plan Y (puisque bufB va réutiliser le même
            // pointeur quand on initialise rB sur le même fichier — les TheoraReader
            // n'ont pas leur propre buffer, ils écrivent dans le buffer passé. En
            // fait, getCurrentFrame copie th_decode_ycbcr_out qui rend des pointeurs
            // INTO le decoder. Si on alloue rB et fait getCurrentFrame, on récupère
            // un buffer du decoder de rB qui est différent. Mais ce buffer pointe
            // vers la mémoire interne du decoder. Quand rB est destroyed, le buffer
            // est invalide. Donc on copie bufA out maintenant.
            int wA = bufA[0].width, hA = bufA[0].height, sA = bufA[0].stride;
            std::vector<unsigned char> copyA(wA * hA);
            for (int y = 0; y < hA; ++y) {
                memcpy(copyA.data() + y * wA, bufA[0].data + y * sA, wA);
            }

            // Method B : sequential read from start to targetIdx
            auto rB = std::make_unique<TheoraReader>(file);
            rB->readHeaders();
            th_ycbcr_buffer bufB;
            int currentIdx = -1;
            while (currentIdx < targetIdx) {
                if (!rB->readFrame(bufB)) {
                    result["error"] = "sequential read EOF before targetIdx";
                    return result;
                }
                currentIdx++;
            }

            int wB = bufB[0].width, hB = bufB[0].height, sB = bufB[0].stride;
            if (wA != wB || hA != hB) {
                result["error"] = "dimension mismatch";
                return result;
            }

            int64_t sumDiff = 0;
            int maxDiff = 0;
            for (int y = 0; y < hA; ++y) {
                unsigned char* rowA = copyA.data() + y * wA;
                unsigned char* rowB = bufB[0].data + y * sB;
                for (int x = 0; x < wA; ++x) {
                    int d = (int)rowA[x] - (int)rowB[x];
                    if (d < 0) d = -d;
                    sumDiff += d;
                    if (d > maxDiff) maxDiff = d;
                }
            }
            int64_t nPixels = wA * hA;
            double meanDiff = static_cast<double>(sumDiff) / static_cast<double>(nPixels);
            result["mean_diff"] = meanDiff;
            result["max_diff"]  = maxDiff;
            result["w"] = wA;
            result["h"] = hA;
            result["n_pixels"] = static_cast<int64_t>(nPixels);
            result["identical"] = (maxDiff == 0);
            result["close"]     = (meanDiff < 1.0);
            result["ok"] = true;
        } catch (const std::exception& e) {
            result["error"] = std::string(e.what());
        }
        return result;
    };

    dbg["video_verify_mirror"] = [&lua](const std::string& fwdFile,
                                         const std::string& revFile,
                                         int fwdIdx) -> sol::table {
        sol::table result = lua.create_table();
        result["fwd_file"]  = fwdFile;
        result["rev_file"]  = revFile;
        result["fwd_idx"]   = fwdIdx;
        result["ok"]        = false;
        try {
            auto fwdReader = std::make_unique<TheoraReader>(fwdFile);
            fwdReader->readHeaders();
            int totalFwd = fwdReader->getTotalFrameCount();
            if (totalFwd <= 0) {
                result["error"] = "fwd seekmap empty";
                return result;
            }
            int revIdx = totalFwd - 1 - fwdIdx;
            result["rev_idx"]    = revIdx;
            result["total_fwd"]  = totalFwd;
            if (fwdIdx < 0 || fwdIdx >= totalFwd) {
                result["error"] = "fwd_idx out of range";
                return result;
            }

            auto revReader = std::make_unique<TheoraReader>(revFile);
            revReader->readHeaders();
            int totalRev = revReader->getTotalFrameCount();
            result["total_rev"]  = totalRev;
            if (revIdx < 0 || revIdx >= totalRev) {
                result["error"] = "rev_idx out of range (totals don't match?)";
                return result;
            }

            // Décode forward[fwdIdx] dans bufFwd.
            th_ycbcr_buffer bufFwd, bufRev;
            fwdReader->seekToFrameIndex(fwdIdx);
            if (!fwdReader->getCurrentFrame(bufFwd)) {
                result["error"] = "fwd getCurrentFrame failed";
                return result;
            }
            revReader->seekToFrameIndex(revIdx);
            if (!revReader->getCurrentFrame(bufRev)) {
                result["error"] = "rev getCurrentFrame failed";
                return result;
            }

            // Compare plan Y (intensité) pixel par pixel.
            int w = bufFwd[0].width;
            int h = bufFwd[0].height;
            int strideFwd = bufFwd[0].stride;
            int strideRev = bufRev[0].stride;
            unsigned char* dataFwd = bufFwd[0].data;
            unsigned char* dataRev = bufRev[0].data;
            if (!dataFwd || !dataRev || w <= 0 || h <= 0) {
                result["error"] = "ycbcr data null or empty";
                return result;
            }
            // round 31 : ignorer les 4 dernières lignes Y (= zone où le stamp
            // anti-dup du round 28 ajoute ±32 sur 32 pixels, ce qui crée une
            // diff systématique non-significative).
            int hCompare = (h > 8) ? (h - 8) : h;
            int64_t sumAbsDiff = 0;
            int     maxAbsDiff = 0;
            int64_t nPixels = 0;
            for (int y = 0; y < hCompare; ++y) {
                unsigned char* rowFwd = dataFwd + y * strideFwd;
                unsigned char* rowRev = dataRev + y * strideRev;
                for (int x = 0; x < w; ++x) {
                    int d = (int)rowFwd[x] - (int)rowRev[x];
                    if (d < 0) d = -d;
                    sumAbsDiff += d;
                    if (d > maxAbsDiff) maxAbsDiff = d;
                    nPixels++;
                }
            }
            double meanAbsDiff = (nPixels > 0)
                ? static_cast<double>(sumAbsDiff) / static_cast<double>(nPixels)
                : 0.0;
            result["mean_abs_diff"] = meanAbsDiff;
            result["max_abs_diff"]  = maxAbsDiff;
            result["n_pixels"]      = static_cast<int64_t>(nPixels);
            result["w"] = w;
            result["h"] = h;
            result["h_compared"] = hCompare;
            result["identical"]  = (maxAbsDiff == 0);
            result["close"]      = (meanAbsDiff < 5.0);
            result["ok"]         = true;
        } catch (const std::exception& e) {
            result["error"] = std::string(e.what());
        }
        return result;
    };

    // ── v3.5.2 Lot G — MaterialAnimNode helper ──
    // ── v3.5.2 Lot U — GrayscaleNode helper ──
    dbg["grayscale"] = [](const std::string& nodeName,
                          sol::optional<std::string> sourceTexOpt,
                          sol::optional<float> mixOpt) -> bool {
        sPending.push_back({"create", "GrayscaleNode", nodeName, "", "", "", ""});
        if (sourceTexOpt) {
            sPending.push_back({"set_param", nodeName, "source_texture", "",
                                *sourceTexOpt, "", ""});
        }
        if (mixOpt) {
            sPending.push_back({"set_param", nodeName, "mix", "",
                                std::to_string(*mixOpt), "", ""});
        }
        std::cout << "[dbg] Queued: grayscale '" << nodeName << "'"
                  << (sourceTexOpt ? std::string(" src=") + *sourceTexOpt : std::string())
                  << (mixOpt       ? std::string(" mix=") + std::to_string(*mixOpt) : std::string())
                  << std::endl;
        return true;
    };

    // ── v3.5.2 Lot T — MaterialBridgeNode helper ──
    dbg["material_bridge"] = [](const std::string& nodeName,
                                  sol::optional<std::string> matInOpt,
                                  sol::optional<std::string> lightingOpt) -> bool {
        sPending.push_back({"create", "MaterialBridgeNode", nodeName, "", "", "", ""});
        if (matInOpt) {
            sPending.push_back({"set_param", nodeName, "material_in", "",
                                *matInOpt, "", ""});
        }
        if (lightingOpt) {
            sPending.push_back({"set_param", nodeName, "lighting_mode", "",
                                *lightingOpt, "", ""});
        }
        std::cout << "[dbg] Queued: material_bridge '" << nodeName << "'"
                  << (matInOpt   ? std::string(" mat=")   + *matInOpt   : std::string())
                  << (lightingOpt? std::string(" light=") + *lightingOpt: std::string())
                  << std::endl;
        return true;
    };

    dbg["material_anim"] = [](const std::string& nodeName,
                              const std::string& targetMaterial,
                              sol::optional<int> layerIdxOpt) -> bool {
        sPending.push_back({"create", "MaterialAnimNode", nodeName,
                            "target_material", targetMaterial, "", ""});
        if (layerIdxOpt) {
            sPending.push_back({"set_param", nodeName, "layer_index", "",
                                std::to_string(*layerIdxOpt), "", ""});
        }
        std::cout << "[dbg] Queued: material_anim '" << nodeName
                  << "' target=" << targetMaterial
                  << (layerIdxOpt ? std::string(" layer=") + std::to_string(*layerIdxOpt)
                                  : std::string())
                  << std::endl;
        return true;
    };

    // ── v3.5.2 Lot D — VideoCrossfadeNode helper ──
    dbg["video_crossfade"] = [](const std::string& nodeName,
                                 sol::optional<std::string> clipANodeName,
                                 sol::optional<std::string> clipBNodeName) -> bool {
        sPending.push_back({"create", "VideoCrossfadeNode", nodeName, "", "", "", ""});
        std::cout << "[dbg] Queued: video_crossfade '" << nodeName << "'";
        if (clipANodeName) std::cout << " a=" << *clipANodeName;
        if (clipBNodeName) std::cout << " b=" << *clipBNodeName;
        std::cout << std::endl;
        // Note: linking the clip_a / clip_b ports is left to the caller via dbg.link()
        // (deferred is fine — sol::table input could be added later if needed).
        return true;
    };

    // ── v3.5.2 Lot C — TextureBlendNode helper ──
    dbg["texture_blend"] = [](const std::string& nodeName,
                              const std::string& texA,
                              const std::string& texB,
                              sol::optional<std::string> maskOpt) -> bool {
        // Deferred create + post-inject tex_a, then chained set_param for tex_b/mask.
        sPending.push_back({"create", "TextureBlendNode", nodeName,
                            "tex_a", texA, "", ""});
        sPending.push_back({"set_param", nodeName, "tex_b", "", texB, "", ""});
        if (maskOpt && !maskOpt->empty()) {
            sPending.push_back({"set_param", nodeName, "mask", "", *maskOpt, "", ""});
        }
        std::cout << "[dbg] Queued: texture_blend '" << nodeName
                  << "' a=" << texA << " b=" << texB
                  << (maskOpt ? std::string(" mask=") + *maskOpt : std::string())
                  << std::endl;
        return true;
    };

    // ── v3.5.2 Lot B — TextureCycleNode helper ──
    dbg["texture_cycle"] = [](const std::string& nodeName,
                              sol::table textures) -> bool {
        // Build semicolon-separated list, deferred-create the node, post-inject "textures".
        std::ostringstream oss;
        bool first = true;
        for (auto& kv : textures) {
            if (kv.second.is<std::string>()) {
                if (!first) oss << ';';
                first = false;
                oss << kv.second.as<std::string>();
            }
        }
        sPending.push_back({"create", "TextureCycleNode", nodeName,
                            "textures", oss.str(), "", ""});
        std::cout << "[dbg] Queued: texture_cycle '" << nodeName
                  << "' textures=" << oss.str() << std::endl;
        return true;
    };

    // ── v3.5.2 Lot A — FullscreenOverlayNode helper (deferred create + material/mode) ──
    dbg["fullscreen_overlay"] = [](const std::string& nodeName,
                                    const std::string& materialName,
                                    sol::optional<std::string> modeOpt) -> bool {
        // Deferred: create node, then inject 'material', then optional 'mode'.
        sPending.push_back({"create", "FullscreenOverlayNode", nodeName,
                            "material", materialName, "", ""});
        if (modeOpt && !modeOpt->empty()) {
            // arg1=nodeName, arg2=paramName, paramValue=value
            sPending.push_back({"set_param", nodeName, "mode", "", *modeOpt, "", ""});
        }
        std::cout << "[dbg] Queued: fullscreen_overlay '" << nodeName
                  << "' material=" << materialName
                  << (modeOpt ? std::string(" mode=") + *modeOpt : std::string())
                  << std::endl;
        return true;
    };

    // ── Node deletion (deferred — same as create) ──
    const auto isClock = [](const std::string& name) {
        const auto* node = Animator::instance() ? Animator::instance()->getRegisteredNode(name) : nullptr;
        if (!node || node->getTypeName() != "RootTimeNode") return false;
        std::cerr << "[dbg] '" << name << "' is the clock of the project: it cannot be deleted" << std::endl;
        return true;
    };
    dbg["delete"] = [isClock](const std::string& nodeName) -> bool {
        if (isClock(nodeName)) return false;
        sPending.push_back({"delete", nodeName, "", "", "", "", ""});
        std::cout << "[dbg] Queued: delete '" << nodeName << "'" << std::endl;
        return true;
    };

    // ── Node deletion via UI path (CommandManager — same as Inspector Delete button) ──
    dbg["ui_delete"] = [&lua, isClock](const std::string& nodeName) -> bool {
        if (isClock(nodeName)) return false;
        auto* animator = Animator::instance();
        if (!animator) return false;
        auto* node = animator->getRegisteredNode(nodeName);
        if (!node) {
            std::cerr << "[dbg] ui_delete: Node '" << nodeName << "' not found" << std::endl;
            return false;
        }
        std::cout << "[dbg] ui_delete: Executing DeleteNodeCommand for '" << nodeName << "'..." << std::endl;
        CommandManager::instance().execute(
            std::make_unique<DeleteNodeCommand>(nodeName, lua));
        std::cout << "[dbg] ui_delete: Done." << std::endl;
        return true;
    };

    // ── Undo / Redo ──────────────────────────────────────────────────
    dbg["undo"] = []() {
        CommandManager::instance().undo();
        std::cout << "[dbg] undo" << std::endl;
    };
    dbg["redo"] = []() {
        CommandManager::instance().redo();
        std::cout << "[dbg] redo" << std::endl;
    };

    // ── Enable / Disable ──────────────────────────────────────────────
    static const auto applySetEnabled = [](const std::string& nodeName, bool en) {
        auto* animator = Animator::instance();
        if (!animator) return;
        auto* node = animator->getRegisteredNode(nodeName);
        if (node) {
            node->setEnabled(en);
            std::cout << "[dbg] " << nodeName << " enabled=" << (en ? "true" : "false") << std::endl;
        }
    };
    dbg["set_enabled"] = [](const std::string& nodeName, bool en) {
        if (isAwaited(nodeName)) {
            queueCall([=](const PendingOp::Names& actual) { applySetEnabled(actual(nodeName), en); }); return;
        }
        applySetEnabled(nodeName, en);
    };
    dbg["is_enabled"] = [](const std::string& nodeName) -> bool {
        auto* animator = Animator::instance();
        if (!animator) return false;
        auto* node = animator->getRegisteredNode(nodeName);
        return node ? node->isEnabled() : false;
    };

    // ── Preset instantiation (deferred) ──────────────────────────────
    dbg["preset"] = [](const std::string& presetName, sol::optional<std::string> object) -> bool {
        queuePreset(presetName, object.value_or("")); // différé au début de la prochaine image
        std::cout << "[dbg] Queued: preset '" << presetName << "'" << std::endl;
        return true;
    };

    // ── Link creation ──────────────────────────────────────────────────
    static const auto applyLink = [](const std::string& fromNode, const std::string& fromPort,
                     const std::string& toNode, const std::string& toPort) -> bool {
        auto* animator = Animator::instance();
        if (!animator) return false;
        auto* fn = animator->getRegisteredNode(fromNode);
        auto* tn = animator->getRegisteredNode(toNode);
        if (!fn || !tn) {
            std::cerr << "[dbg] Link failed: node not found" << std::endl;
            return false;
        }
        auto& outs = fn->getOutputs();
        auto& ins = tn->getInputs();
        auto oit = outs.find(fromPort);
        auto iit = ins.find(toPort);
        if (oit == outs.end() || iit == ins.end()) {
            std::cerr << "[dbg] Link failed: port not found" << std::endl;
            return false;
        }
        animator->link(oit->second, iit->second);
        // Notify target node to rebuild targets from DAG
        if (fromPort == "entity" && toPort == "entity") {
            tn->onLinkChanged();
        }
        // Auto-create entity→entity link when connecting data ports between
        // a SceneObjectNode (entity output) and a node with entity input
        // (pas pour un port de référence comme `mesh_source`, qui dit déjà ce qu'il lit).
        if (fromPort != "entity" && toPort != "entity" && !iit->second->isMultiLink()) {
            std::string sceneNode, targetNode;
            if (tn->getOutputs().count("entity") && fn->getInputs().count("entity"))
                { sceneNode = toNode; targetNode = fromNode; }
            else if (fn->getOutputs().count("entity") && tn->getInputs().count("entity"))
                { sceneNode = fromNode; targetNode = toNode; }
            if (!sceneNode.empty()) {
                bool exists = false;
                for (auto& lk : animator->getLinks()) {
                    if (lk.fromNode == sceneNode && lk.fromPort == "entity" &&
                        lk.toNode == targetNode && lk.toPort == "entity")
                        { exists = true; break; }
                }
                if (!exists) {
                    auto* sn = animator->getRegisteredNode(sceneNode);
                    auto* tg = animator->getRegisteredNode(targetNode);
                    if (sn && tg) {
                        auto sIt = sn->getOutputs().find("entity");
                        auto tIt = tg->getInputs().find("entity");
                        if (sIt != sn->getOutputs().end() && tIt != tg->getInputs().end()) {
                            animator->link(sIt->second, tIt->second);
                            tg->onLinkChanged();
                            std::cout << "[dbg] Auto-linked " << sceneNode
                                      << ".entity -> " << targetNode << ".entity" << std::endl;
                        }
                    }
                }
            }
        }
        std::cout << "[dbg] Linked " << fromNode << "." << fromPort
                  << " -> " << toNode << "." << toPort << std::endl;
        return true;
    };
    dbg["link"] = [](const std::string& fromNode, const std::string& fromPort,
                     const std::string& toNode, const std::string& toPort) -> bool {
        if (isAwaited(fromNode) || isAwaited(toNode))
            return queueCall([=](const PendingOp::Names& actual) { applyLink(actual(fromNode), fromPort, actual(toNode), toPort); });
        return applyLink(fromNode, fromPort, toNode, toPort);
    };

    // ── Link removal ───────────────────────────────────────────────────
    static const auto applyUnlink = [](const std::string& fromNode, const std::string& fromPort,
                       const std::string& toNode, const std::string& toPort) -> bool {
        auto* animator = Animator::instance();
        if (!animator) { std::cerr << "[dbg] unlink: no Animator" << std::endl; return false; }
        auto* fn = animator->getRegisteredNode(fromNode);
        auto* tn = animator->getRegisteredNode(toNode);
        if (!fn) { std::cerr << "[dbg] unlink: node '" << fromNode << "' not found" << std::endl; return false; }
        if (!tn) { std::cerr << "[dbg] unlink: node '" << toNode   << "' not found" << std::endl; return false; }
        auto& outs = fn->getOutputs();
        auto& ins = tn->getInputs();
        auto oit = outs.find(fromPort);
        auto iit = ins.find(toPort);
        if (oit == outs.end()) { std::cerr << "[dbg] unlink: port '" << fromNode << "." << fromPort << "' not found" << std::endl; return false; }
        if (iit == ins.end())  { std::cerr << "[dbg] unlink: port '" << toNode   << "." << toPort   << "' not found" << std::endl; return false; }
        animator->unlink(oit->second, iit->second);
        // Notify target node to rebuild targets from DAG
        if (fromPort == "entity" && toPort == "entity") {
            tn->onLinkChanged();
        }
        std::cout << "[dbg] Unlinked " << fromNode << "." << fromPort
                  << " -> " << toNode << "." << toPort << std::endl;
        return true;
    };
    dbg["unlink"] = [](const std::string& fromNode, const std::string& fromPort,
                       const std::string& toNode, const std::string& toPort) -> bool {
        if (isAwaited(fromNode) || isAwaited(toNode))
            return queueCall([=](const PendingOp::Names& actual) { applyUnlink(actual(fromNode), fromPort, actual(toNode), toPort); });
        return applyUnlink(fromNode, fromPort, toNode, toPort);
    };

    // ── Set port value ─────────────────────────────────────────────────
    static const auto applySet = [](const std::string& nodeName, const std::string& portName, float value) -> bool {
        auto* animator = Animator::instance();
        if (!animator) { std::cerr << "[dbg] set: no Animator" << std::endl; return false; }
        auto* node = animator->getRegisteredNode(nodeName);
        if (!node) { std::cerr << "[dbg] set: node '" << nodeName << "' not found" << std::endl; return false; }
        // Search inputs first, then outputs
        auto& ins = node->getInputs();
        auto it = ins.find(portName);
        if (it != ins.end()) {
            it->second->setValue(value);
            std::cout << "[dbg] " << nodeName << "." << portName << " = " << value << std::endl;
            return true;
        }
        auto& outs = node->getOutputs();
        auto oit = outs.find(portName);
        if (oit != outs.end()) {
            oit->second->setValue(value);
            std::cout << "[dbg] " << nodeName << "." << portName << " = " << value << " (output)" << std::endl;
            return true;
        }
        std::cerr << "[dbg] set: port '" << nodeName << "." << portName << "' not found" << std::endl;
        return false;
    };
    dbg["set"] = [](const std::string& nodeName, const std::string& portName, float value) -> bool {
        if (isAwaited(nodeName))
            return queueCall([=](const PendingOp::Names& actual) { applySet(actual(nodeName), portName, value); });
        CommandManager::instance().touch();
        return applySet(nodeName, portName, value);
    };

    // ── Get port value ─────────────────────────────────────────────────
    dbg["get"] = [](const std::string& nodeName, const std::string& portName) -> float {
        auto* animator = Animator::instance();
        if (!animator) { std::cerr << "[dbg] get: no Animator" << std::endl; return 0.0f; }
        auto* node = animator->getRegisteredNode(nodeName);
        if (!node) { std::cerr << "[dbg] get: node '" << nodeName << "' not found" << std::endl; return 0.0f; }
        auto& ins = node->getInputs();
        auto it = ins.find(portName);
        if (it != ins.end()) return it->second->getValue();
        auto& outs = node->getOutputs();
        auto oit = outs.find(portName);
        if (oit != outs.end()) return oit->second->getValue();
        std::cerr << "[dbg] get: port '" << nodeName << "." << portName << "' not found" << std::endl;
        return 0.0f;
    };

    // ── List all nodes ─────────────────────────────────────────────────
    dbg["list"] = []() -> sol::as_table_t<std::vector<std::string>> {
        auto* animator = Animator::instance();
        std::vector<std::string> result;
        if (animator) {
            for (auto& name : animator->getRegisteredNodeNames()) {
                result.push_back(name);  // return raw names (not formatted)
                auto* node = animator->getRegisteredNode(name);
                std::string info = name;
                if (node) info += " (" + node->getTypeName() + ")";
                std::cout << "  " << info << std::endl;
            }
        }
        std::cout << "[dbg] " << result.size() << " nodes" << std::endl;
        return sol::as_table(result);
    };

    // ── List all links ─────────────────────────────────────────────────
    dbg["links"] = []() -> sol::as_table_t<std::vector<std::string>> {
        auto* animator = Animator::instance();
        std::vector<std::string> result;
        if (animator) {
            for (auto& lk : animator->getLinks()) {
                std::string info = lk.fromNode + "." + lk.fromPort +
                                   " -> " + lk.toNode + "." + lk.toPort;
                result.push_back(info);
                std::cout << "  " << info << std::endl;
            }
        }
        std::cout << "[dbg] " << result.size() << " links" << std::endl;
        return sol::as_table(result);
    };

    // ── Inspect a node ─────────────────────────────────────────────────
    dbg["inspect"] = [](const std::string& nodeName) -> bool {
        auto* animator = Animator::instance();
        if (!animator) return false;
        auto* node = animator->getRegisteredNode(nodeName);
        if (!node) {
            std::cout << "[dbg] Node '" << nodeName << "' not found" << std::endl;
            return false;
        }
        std::cout << "--- " << nodeName << " (" << node->getTypeName() << ") ---" << std::endl;
        std::cout << "Inputs:" << std::endl;
        for (auto& [name, port] : node->getInputs())
            std::cout << "  " << name << " = " << port->getValue() << std::endl;
        std::cout << "Outputs:" << std::endl;
        for (auto& [name, port] : node->getOutputs())
            std::cout << "  " << name << " = " << port->getValue() << std::endl;
        if (node->getParamSpec() && !node->getParamSpec()->empty()) {
            std::cout << "ParamSpec:" << std::endl;
            for (auto& p : node->getParamSpec()->getParams())
                std::cout << "  " << p.name << " (" << p.displayLabel() << ")" << std::endl;
        }
        return true;
    };

    // ── Select a node (updates Inspector) ──────────────────────────────
    dbg["select"] = [app](const std::string& nodeName) {
        if (app) app->showSelection(nodeName, nullptr);
        std::cout << "[dbg] Selected '" << nodeName << "'" << std::endl;
    };

    // ── List available node types ──────────────────────────────────────
    dbg["types"] = []() -> sol::as_table_t<std::vector<std::string>> {
        std::vector<std::string> result;
        auto categories = NodeTypeRegistry::instance().getByCategory();
        for (auto& [cat, types] : categories) {
            for (auto* info : types) {
                result.push_back(info->typeName);
                std::cout << "  " << cat << " / " << info->typeName << std::endl;
            }
        }
        std::cout << "[dbg] " << result.size() << " types" << std::endl;
        return sol::as_table(result);
    };

    // ── List presets ───────────────────────────────────────────────────
    dbg["presets"] = []() -> sol::as_table_t<std::vector<std::string>> {
        const auto result = ResourceEnumerator::listPresets();
        for (auto& p : result) std::cout << "  " << p << std::endl;
        std::cout << "[dbg] " << result.size() << " presets" << std::endl;
        return sol::as_table(result);
    };

    // ── Screenshot ─────────────────────────────────────────────────────
    dbg["screenshot"] = [](const std::string& filename) -> bool {
        if (!sApp || !sApp->getEngine()) return false;
        std::filesystem::create_directories(std::filesystem::path(filename).parent_path());
        bool ok = sApp->getEngine()->captureFrame(filename);
        std::cout << "[dbg] Screenshot " << (ok ? "saved" : "FAILED") << ": " << filename << std::endl;
        return ok;
    };

    // ── Camera attach (Lot AV) — reparente la SceneNode d'un SceneObjectNode
    //    à la SceneNode de la caméra principale. Reproduit le pattern
    //    `camera.node:attachObject(...)` du 2006 (cf. textureset.lua:202). Le
    //    mesh devient camera-locked dans le scenegraph 3D → toujours plein cadre
    //    sans dépendre des Rectangle2D screen-space ou BillboardSet camera-node
    //    (cassés respectivement par I-2050 et I-2051).
    dbg["attach_to_camera"] = [](const std::string& nodeName) -> bool {
        auto* animator = Animator::instance();
        if (!animator) return false;
        auto* node = dynamic_cast<SceneObjectNode*>(animator->getRegisteredNode(nodeName));
        if (!node) {
            std::cerr << "[dbg] attach_to_camera: '" << nodeName
                      << "' n'est pas un SceneObjectNode" << std::endl;
            return false;
        }
        auto* sn = node->getSceneNode();
        if (!sn) {
            std::cerr << "[dbg] attach_to_camera: no scene node on '"
                      << nodeName << "'" << std::endl;
            return false;
        }
        auto* scene = Engine::instance() ? Engine::instance()->getSceneManager() : nullptr;
        if (!scene) return false;
        Ogre::Camera* cam = scene->hasCamera("MainCamera") ? scene->getCamera("MainCamera") : nullptr;
        if (!cam) {
            const auto& cameras = scene->getMovableObjects("Camera");
            if (!cameras.empty()) cam = dynamic_cast<Ogre::Camera*>(cameras.begin()->second);
        }
        if (!cam || !cam->getParentSceneNode()) {
            std::cerr << "[dbg] attach_to_camera: caméra non résolue" << std::endl;
            return false;
        }
        Ogre::SceneNode* camNode = cam->getParentSceneNode();
        Ogre::SceneNode* parent  = sn->getParentSceneNode();
        if (parent && parent != camNode) parent->removeChild(sn);
        if (sn->getParentSceneNode() != camNode) camNode->addChild(sn);
        std::cout << "[dbg] attached '" << nodeName << "' to camera SceneNode '"
                  << camNode->getName() << "'" << std::endl;
        return true;
    };

    // ── PostProcessStack (v3.5.1) ──────────────────────────────────────
    dbg["postprocess_list"] = []() {
        auto* engine = sApp ? sApp->getEngine() : nullptr;
        if (!engine) return;
        auto* stack = engine->getPostProcessStack();
        if (!stack) { std::cout << "[dbg] PostProcessStack not available" << std::endl; return; }
        auto effects = stack->getEffects();
        std::cout << "[dbg] PostProcessStack: " << effects.size() << " effect(s)" << std::endl;
        for (auto& e : effects) {
            std::cout << "  [" << e.order << "] " << e.name
                      << " (" << e.materialName << ")"
                      << (e.enabled ? " ON" : " OFF") << std::endl;
            for (auto& [k, v] : e.params) {
                std::cout << "      " << k << " = " << v << std::endl;
            }
        }
    };
    dbg["postprocess_add"] = [](const std::string& name, const std::string& materialName) -> bool {
        auto* engine = sApp ? sApp->getEngine() : nullptr;
        if (!engine) return false;
        auto* stack = engine->getPostProcessStack();
        if (!stack) return false;
        bool ok = stack->addEffect(name, materialName);
        std::cout << "[dbg] postprocess_add " << name << " -> " << (ok ? "OK" : "FAIL") << std::endl;
        return ok;
    };
    dbg["postprocess_remove"] = [](const std::string& name) -> bool {
        auto* engine = sApp ? sApp->getEngine() : nullptr;
        if (!engine) return false;
        auto* stack = engine->getPostProcessStack();
        if (!stack) return false;
        bool ok = stack->removeEffect(name);
        std::cout << "[dbg] postprocess_remove " << name << " -> " << (ok ? "OK" : "FAIL") << std::endl;
        return ok;
    };
    dbg["postprocess_order"] = [](const std::string& name, int pos) -> bool {
        auto* engine = sApp ? sApp->getEngine() : nullptr;
        if (!engine) return false;
        auto* stack = engine->getPostProcessStack();
        if (!stack) return false;
        return stack->reorder(name, pos);
    };
    dbg["postprocess_param"] = [](const std::string& effectName, const std::string& param, float value) -> bool {
        auto* engine = sApp ? sApp->getEngine() : nullptr;
        if (!engine) return false;
        auto* stack = engine->getPostProcessStack();
        if (!stack) return false;
        return stack->setParam(effectName, param, value);
    };
    dbg["postprocess_enable"] = [](const std::string& name, bool enabled) -> bool {
        auto* engine = sApp ? sApp->getEngine() : nullptr;
        if (!engine) return false;
        auto* stack = engine->getPostProcessStack();
        if (!stack) return false;
        return stack->setEnabled(name, enabled);
    };
    dbg["postprocess_clear"] = []() {
        auto* engine = sApp ? sApp->getEngine() : nullptr;
        if (!engine) return;
        auto* stack = engine->getPostProcessStack();
        if (stack) stack->clear();
        std::cout << "[dbg] PostProcessStack cleared" << std::endl;
    };

    // ── Camera commands (v3.5.1 Lot D) ──────────────────────────────────
    dbg["camera_mode"] = [](const std::string& mode) {
        auto* animator = Animator::instance();
        if (!animator) return;
        auto names = animator->getRegisteredNodeNames();
        for (auto& name : names) {
            auto* node = animator->getRegisteredNode(name);
            if (node && node->getTypeName() == "CameraNode") {
                auto* spec = node->getParamSpec();
                if (spec) {
                    auto* p = spec->getParam("mode");
                    if (p) p->stringVal = mode;
                }
                std::cout << "[dbg] Camera mode -> " << mode << std::endl;
                return;
            }
        }
        std::cout << "[dbg] No CameraNode found" << std::endl;
    };

    // ── FPS ────────────────────────────────────────────────────────────
    dbg["fps"] = []() -> float {
        // ImGui tracks FPS
        float fps = ImGui::GetIO().Framerate;
        std::cout << "[dbg] " << fps << " FPS" << std::endl;
        return fps;
    };

    // ── Clear DAG (new project) ────────────────────────────────────────
    dbg["clear"] = []() {
        auto* animator = Animator::instance();
        if (!animator) return;
        // Collect names to delete (don't modify during iteration)
        std::vector<std::string> toDelete;
        auto names = animator->getRegisteredNodeNames();
        for (auto& n : names) {
            if (n == "time") continue;
            if (n.rfind("shell/", 0) == 0) continue;
            if (n.rfind("_test_", 0) == 0 || n.rfind("_dbg_", 0) == 0) continue;
            toDelete.push_back(n);
        }
        // Defer deletion via gPendingDeletes (same mechanism as UI delete)
        // This avoids modifying the DAG during Animator evaluation
        for (auto& n : toDelete) {
            gPendingDeletes.push_back(n);
        }
        PresetLoader::clear();
        std::cout << "[dbg] DAG cleared (" << toDelete.size() << " nodes queued for deletion)" << std::endl;
    };

    // ── Set ParamSpec string value (v3.2.4) ──────────────────────────────
    static const auto applySetParam = [](const std::string& nodeName, const std::string& paramName,
                          const std::string& value) -> bool {
        auto* animator = Animator::instance();
        if (!animator) return false;
        auto* node = animator->getRegisteredNode(nodeName);
        if (!node || !node->getParamSpec()) {
            std::cerr << "[dbg] set_param: node '" << nodeName << "' not found or no ParamSpec" << std::endl;
            return false;
        }
        auto* p = node->getParamSpec()->getParam(paramName);
        if (!p) {
            std::cerr << "[dbg] set_param: param '" << paramName << "' not found on '" << nodeName << "'" << std::endl;
            return false;
        }
        if (p->creationOnly) {
            std::cerr << "[dbg] set_param: '" << paramName << "' of '" << nodeName
                      << "' is chosen when the node is created" << std::endl;
            return false;
        }
        // Always update stringVal — round-trip serialization preserves the original
        // string form (covers ENUM/STRING/TEXTURE/MATERIAL/etc.).
        p->stringVal = value;
        // Also sync the type-specific field so consumer code reading floatVal/intVal/
        // boolVal/colorVal/vec3Val sees the new value. Without this sync, all the
        // existing dbg.set_param("node","mix","0.5") calls were no-ops on FLOAT params
        // (the C++ side reads floatVal, not stringVal).
        try {
            switch (p->type) {
                case ParamType::FLOAT:
                    p->floatVal = std::stof(value);
                    break;
                case ParamType::INT:
                    p->intVal = std::stoi(value);
                    break;
                case ParamType::BOOL:
                    p->boolVal = (value == "true" || value == "1"
                                  || value == "True" || value == "TRUE");
                    break;
                case ParamType::COLOR: {
                    // Accept "r,g,b" or "r,g,b,a" with values in 0..1
                    std::stringstream ss(value); std::string tok;
                    int idx = 0;
                    while (std::getline(ss, tok, ',') && idx < 4) {
                        p->colorVal[idx++] = std::stof(tok);
                    }
                    break;
                }
                case ParamType::VEC3: {
                    std::stringstream ss(value); std::string tok;
                    int idx = 0;
                    while (std::getline(ss, tok, ',') && idx < 3) {
                        p->vec3Val[idx++] = std::stof(tok);
                    }
                    break;
                }
                case ParamType::ENUM: {
                    int idx = -1;
                    for (size_t i = 0; i < p->choices.size(); ++i) {
                        if (p->choices[i] == value) { idx = (int)i; break; }
                    }
                    if (idx < 0) {
                        std::cerr << "[dbg] set_param: ENUM value '" << value
                                  << "' not in choices for " << nodeName << "."
                                  << paramName << " (stringVal still set)" << std::endl;
                    } else {
                        p->intVal = idx;
                    }
                    break;
                }
                default:
                    // STRING / TEXTURE / MATERIAL / MESH / SHADER / PARTICLE / COMPOSITOR
                    // — stringVal is the source of truth, no extra work.
                    break;
            }
            node->portsFollow(*p);     // comme dans l'Inspecteur
        } catch (const std::exception& e) {
            std::cerr << "[dbg] set_param: '" << value << "' could not be parsed for "
                      << nodeName << "." << paramName << " (type-specific sync skipped): "
                      << e.what() << std::endl;
            // stringVal is still set — caller may recover by re-issuing a valid value.
        }
        std::cout << "[dbg] set_param: " << nodeName << "." << paramName << " = '" << value << "'" << std::endl;
        return true;
    };
    dbg["set_param"] = [](const std::string& nodeName, const std::string& paramName,
                          const std::string& value) -> bool {
        if (isAwaited(nodeName))
            return queueCall([=](const PendingOp::Names& actual) { applySetParam(actual(nodeName), paramName, value); });
        CommandManager::instance().touch();
        return applySetParam(nodeName, paramName, value);
    };

    // ── Switch mode (v3.2.4) ──────────────────────────────────────────────
    dbg["mode"] = [app](const std::string& modeName) {
        if (!app) return;
        const bool performance = modeName == "performance" || modeName == "perf" || modeName == "f5";
        if (!performance && modeName != "studio" && modeName != "design") return;
        std::cout << "[dbg] mode: switching to " << (performance ? "Performance" : "Studio") << " Mode" << std::endl;
        app->showPerformanceMode(performance);
    };

    // ── Detailed node + link trace (v3.2.4) ───────────────────────────────
    dbg["trace"] = [](const std::string& nodeName) {
        auto* animator = Animator::instance();
        if (!animator) return;
        auto* node = animator->getRegisteredNode(nodeName);
        if (!node) {
            std::cout << "[dbg] trace: node '" << nodeName << "' not found" << std::endl;
            return;
        }
        std::cout << "=== TRACE: " << nodeName << " (" << node->getTypeName() << ") ===" << std::endl;
        std::cout << "  enabled=" << (node->isEnabled() ? "yes" : "no") << std::endl;

        // Inputs + their sources
        std::cout << "  Inputs:" << std::endl;
        for (auto& [pname, port] : node->getInputs()) {
            auto sources = animator->getSourceNodes(port);
            std::cout << "    " << pname << " = " << port->getValue();
            if (!sources.empty()) {
                std::cout << " ← [";
                for (auto* src : sources) std::cout << src->getName() << " ";
                std::cout << "]";
            }
            std::cout << std::endl;
        }

        // Outputs
        std::cout << "  Outputs:" << std::endl;
        for (auto& [pname, port] : node->getOutputs())
            std::cout << "    " << pname << " = " << port->getValue() << std::endl;

        // ParamSpec
        if (node->getParamSpec() && !node->getParamSpec()->empty()) {
            std::cout << "  ParamSpec:" << std::endl;
            for (auto& p : node->getParamSpec()->getParams()) {
                std::cout << "    " << p.name << " = ";
                switch (p.type) {
                    case ParamType::FLOAT: std::cout << p.floatVal; break;
                    case ParamType::INT: std::cout << p.intVal; break;
                    case ParamType::BOOL: std::cout << (p.boolVal ? "true" : "false"); break;
                    default: std::cout << "'" << p.stringVal << "'"; break;
                }
                std::cout << std::endl;
            }
        }
    };

    // save: see full implementation below (v3.2.5 Save/Load section)

    // ── Lock-on orbit test ──────────────────────────────────────────────
    // Full 360° orbit around the ogre: 8 screenshots every 45°.
    // Uses direct camera positioning (same math as applyOrbit) to verify.
    dbg["lockon_test"] = [app]() {
        if (!app) return;
        auto* sm = app->getEngine()->getSceneManager();
        auto* cam = sm ? sm->getCamera("MainCamera") : nullptr;
        if (!sm || !cam) {
            std::cout << "[dbg] lockon_test: no camera" << std::endl;
            return;
        }
        auto* camNode = cam->getParentSceneNode();
        if (!camNode) return;

        // Ensure render target is big enough to see the ogre
        app->getEngine()->resizeRenderTexture(800, 600);

        // Find target
        Ogre::Vector3 center = Ogre::Vector3::ZERO;
        auto* animator = Animator::instance();
        if (animator) {
            for (auto& name : animator->getRegisteredNodeNames()) {
                auto* dagNode = animator->getRegisteredNode(name);
                auto* soNode = dynamic_cast<SceneObjectNode*>(dagNode);
                if (soNode && soNode->getSceneNode()) {
                    center = soNode->getSceneNode()->_getDerivedPosition();
                    std::cout << "[dbg] lockon_test: target '" << name << "' at ("
                              << center.x << "," << center.y << "," << center.z << ")" << std::endl;
                    break;
                }
            }
        }

        // Orbit params: distance 120, pitch 20° — ogre (scale 30) fills ~1/3 of frame
        float distance = 120.0f;
        float pitchDeg = 20.0f;
        float pitchRad = Ogre::Math::DegreesToRadians(pitchDeg);
        float cosP = std::cos(pitchRad);

        std::cout << "[dbg] lockon_test: 8 shots, dist=" << distance << " pitch=" << pitchDeg << std::endl;

        for (int i = 0; i < 8; i++) {
            float yawDeg = i * 45.0f;
            float yawRad = Ogre::Math::DegreesToRadians(yawDeg);

            Ogre::Vector3 offset(
                distance * std::sin(yawRad) * cosP,
                distance * std::sin(pitchRad),
                distance * std::cos(yawRad) * cosP
            );
            camNode->setPosition(center + offset);
            camNode->lookAt(center, Ogre::Node::TS_WORLD);

            app->getEngine()->updateRenderTarget();
            std::string filename = "lockon_orbit_" + std::to_string(i) + "_deg" + std::to_string((int)yawDeg) + ".png";
            app->getEngine()->captureFrame(filename);

            auto pos = camNode->getPosition();
            std::cout << "[dbg] shot " << i << " yaw=" << (int)yawDeg << " cam=("
                      << pos.x << "," << pos.y << "," << pos.z << ")" << std::endl;
        }

        // Now test handleLockOn specifically: enter + orbit 90° + screenshot
        auto* vp = app->getViewportPanel();
        auto* camCtrl = vp ? vp->getCameraController() : nullptr;
        if (camCtrl) {
            // Reset camera position
            camNode->setPosition(center + Ogre::Vector3(0, distance * std::sin(pitchRad), distance * cosP));
            camNode->lookAt(center, Ogre::Node::TS_WORLD);

            // Enter lock-on
            camCtrl->handleLockOn(0.016f, 0, 0, true);
            app->getEngine()->updateRenderTarget();
            app->getEngine()->captureFrame("lockon_handleLockOn_enter.png");
            std::cout << "[dbg] handleLockOn enter: cam=(" << camNode->getPosition().x
                      << "," << camNode->getPosition().y << "," << camNode->getPosition().z << ")" << std::endl;

            // Orbit 90° right via handleLockOn (90° / 0.15 sensitivity = 600 px total, 60 frames × 10px)
            for (int f = 0; f < 60; f++)
                camCtrl->handleLockOn(0.016f, 10.0f, 0, false);
            app->getEngine()->updateRenderTarget();
            app->getEngine()->captureFrame("lockon_handleLockOn_90deg.png");
            std::cout << "[dbg] handleLockOn +90°: cam=(" << camNode->getPosition().x
                      << "," << camNode->getPosition().y << "," << camNode->getPosition().z << ")" << std::endl;

            // Orbit another 90° right
            for (int f = 0; f < 60; f++)
                camCtrl->handleLockOn(0.016f, 10.0f, 0, false);
            app->getEngine()->updateRenderTarget();
            app->getEngine()->captureFrame("lockon_handleLockOn_180deg.png");
            std::cout << "[dbg] handleLockOn +180°: cam=(" << camNode->getPosition().x
                      << "," << camNode->getPosition().y << "," << camNode->getPosition().z << ")" << std::endl;
        }

        std::cout << "[dbg] lockon_test: done — check screenshots" << std::endl;
    };

    // ── UI automation commands (v3.2.5) ─────────────────────────────────

    // Multi-select nodes by name
    dbg["select_nodes"] = [app](sol::variadic_args names) {
        auto* panel = app ? app->getNodeEditorPanel() : nullptr;
        if (!panel) return;
        std::set<std::string> selection;
        for (auto name : names)
            if (name.is<std::string>()) selection.insert(name.as<std::string>());
        if (selection.empty()) panel->clearSelection();
        else panel->setSelection(std::move(selection));
    };

    // Create node group from current selection
    dbg["group"] = [app](const std::string& name) {
        if (app && app->getNodeEditorPanel()) app->getNodeEditorPanel()->groupSelection(name);
    };

    // Ungroup by name
    dbg["ungroup"] = [app](const std::string& name) {
        if (!app || !app->getNodeEditorPanel()) return;
        auto* panel = app->getNodeEditorPanel();
        auto& groups = panel->getNodeGroups();
        for (auto it = groups.begin(); it != groups.end(); ++it) {
            if (it->name == name) {
                groups.erase(it);
                std::cout << "[dbg] ungroup: dissolved '" << name << "'" << std::endl;
                return;
            }
        }
        std::cout << "[dbg] ungroup: '" << name << "' not found" << std::endl;
    };

    // List groups
    dbg["list_groups"] = [app]() -> sol::as_table_t<std::vector<std::string>> {
        std::vector<std::string> result;
        if (app && app->getNodeEditorPanel()) {
            for (auto& grp : app->getNodeEditorPanel()->getNodeGroups()) {
                result.push_back(grp.name);
                std::cout << "  Group '" << grp.name << "' (" << grp.memberNames.size() << " members)" << std::endl;
            }
        }
        return sol::as_table(result);
    };

    // Add/edit comment on a node
    dbg["comment"] = [app](const std::string& nodeName, const std::string& text) {
        if (!app || !app->getNodeEditorPanel()) return;
        auto* panel = app->getNodeEditorPanel();
        panel->getNodeComments()[nodeName] = text;
        std::cout << "[dbg] comment: '" << nodeName << "' = '" << text << "'" << std::endl;
    };

    // Get comment on a node
    dbg["get_comment"] = [app](const std::string& nodeName) -> std::string {
        if (!app || !app->getNodeEditorPanel()) return "";
        auto& comments = app->getNodeEditorPanel()->getNodeComments();
        auto it = comments.find(nodeName);
        return (it != comments.end()) ? it->second : "";
    };

    // Collapse/expand a node
    dbg["collapse"] = [app](const std::string& nodeName, bool collapsed) {
        if (!app || !app->getNodeEditorPanel()) return;
        auto& collapsedSet = app->getNodeEditorPanel()->getCollapsedNodes();
        if (collapsed) collapsedSet.insert(nodeName);
        else collapsedSet.erase(nodeName);
        std::cout << "[dbg] collapse: '" << nodeName << "' = " << (collapsed ? "collapsed" : "expanded") << std::endl;
    };

    // Check if node is collapsed
    dbg["is_collapsed"] = [app](const std::string& nodeName) -> bool {
        if (!app || !app->getNodeEditorPanel()) return false;
        return app->getNodeEditorPanel()->getCollapsedNodes().count(nodeName) > 0;
    };

    // Fondu : mémorise la scène sur le côté "A" ou "B".
    dbg["crossfade_capture"] = [app](const std::string& side) {
        if (app && app->getPerformanceModePanel()) app->getPerformanceModePanel()->captureCrossfade(side == "B" || side == "b");
    };
    dbg["crossfade_preset"] = [app](const std::string& side, const std::string& preset) {
        app->getPerformanceModePanel()->loadPresetOnSide(side == "B" || side == "b", preset);
    };
    dbg["crossfade_pos"] = [app]() { return app->getPerformanceModePanel()->getCrossfadePos(); };
    dbg["crossfading"] = [app]() { return app->getPerformanceModePanel()->isCrossfading(); };
    dbg["macro_running"] = [app]() { return app->getPerformanceModePanel()->isMacroRunning(); };

    // Créations demandées et ratées depuis le dernier appel.
    dbg["failed_creations"] = [] { return sol::as_table(std::exchange(sFailedCreations, {})); };

    // ── Automated test suite ───────────────────────────────────────────
    dbg["test"] = [&lua, app] { return runAutotest(lua, app); };

    // ── Help ───────────────────────────────────────────────────────────
    dbg["trigger_page"] = [app](int page) {
        if (app && app->getPerformanceModePanel()) app->getPerformanceModePanel()->setCurrentTriggerPage(page);
    };

    // ── Fader assign command (v3.2.5) ───────────────────────────────────
    dbg["fader_assign"] = [app](int idx, const std::string& nodeName, const std::string& portName) {
        if (!app) return;
        auto& faders = app->getPerformanceModePanel()->getFaders();
        if (idx >= 0 && idx < 8) {
            faders[idx].nodeName = nodeName;
            faders[idx].portName = portName;
            std::cout << "[dbg] fader_assign: fader " << idx << " → " << nodeName << "." << portName << std::endl;
        }
    };

    // ── v3.5 Lot M — live-protocols debug commands ─────────────────────
    dbg["midi_send_cc"] = [&lua](int outDev, int ch, int cc, int value) {
        lua.script("bbfx.midi.sendCC(" + std::to_string(outDev) + ","
            + std::to_string(ch) + "," + std::to_string(cc) + ","
            + std::to_string(value) + ")");
        std::cout << "[dbg] midi_send_cc: out=" << outDev << " ch=" << ch
                    << " cc=" << cc << " val=" << value << std::endl;
    };
    dbg["osc_send"] = [&lua](const std::string& dest, const std::string& address,
                                float value) {
        lua.script("bbfx.osc.send('" + dest + "', '" + address + "', " +
                    std::to_string(value) + ")");
        std::cout << "[dbg] osc_send: " << dest << " " << address
                    << " = " << value << std::endl;
    };
    dbg["artnet_send"] = [&lua](int universe, int channel, int value) {
        lua.script("bbfx.artnet.send('127.0.0.1', " + std::to_string(universe)
            + "," + std::to_string(channel) + "," + std::to_string(value) + ")");
        std::cout << "[dbg] artnet_send: u=" << universe << " ch=" << channel
                    << " val=" << value << std::endl;
    };
    dbg["texture_receiver_test"] = [&lua]() -> std::string {
        auto r = lua.script(
            "local rec = bbfx.textureShare.createReceiver('dbg_test'); "
            "return rec and rec.backend() or 'nil'");
        return r.valid() ? r.get<std::string>() : std::string("error");
    };

    // ── v3.5 Lot V — GitHub auth + publish dbg commands ──────────────────
    dbg["github_auth"] = [&lua]() {
        lua.script(
            "local d = bbfx.github.beginDeviceFlow(); "
            "if d.error and d.error ~= '' then "
            "    print('[dbg] github_auth error: '..d.error) "
            "else "
            "    print('[dbg] github_auth user_code='..d.userCode..' url='..d.verificationUri) "
            "end");
    };
    dbg["github_publish_dry_run"] = [&lua](const std::string& pluginId) {
        // Dry run : verify the publisher is authenticated + that the
        // plugin path exists, but do NOT actually commit anything.
        lua.script(
            "if not bbfx.github.isAuthenticated() then "
            "    print('[dbg] github_publish_dry_run : not authenticated') return end "
            "local login = bbfx.github.storedLogin(); "
            "print('[dbg] github_publish_dry_run : login='..login..' plugin='.."
            "       '" + pluginId + "') ");
    };

    // ── v3.5 Lot U — wizard + hot reload dbg commands ───────────────────
    dbg["plugin_new_wizard"] = [&lua](const std::string& id,
                                         const std::string& type) {
        // Non-interactive "New Plugin Wizard" : pick a template file
        // under lua/plugin/template_*.lua, copy it into a fresh plugin
        // directory, and generate a manifest. The `type` maps to the
        // template filename stem.
        lua.script(
            "local body = bbfx.fs.readFile('lua/plugin/template_" + type + ".lua'); "
            "if not body then print('[dbg] plugin_new_wizard: no such model'); return end "
            "local meta = { id = '" + id + "', name = '" + id + "', category = 'Custom', "
            "                permissions = bbfx.authoring.detectPermissions(body) }; "
            "local extra = {}; "
            "if body:find('my_shader.frag', 1, true) then "
            "    extra['my_shader.frag'] = 'lua/plugin/my_shader.frag' end "
            "local p, why = bbfx.authoring.writePlugin(meta, body, extra); "
            "print('[dbg] plugin_new_wizard -> '..tostring(p or why))");
    };
    dbg["plugin_hotreload_trigger"] = []() {
        PluginHotReloader::instance().invalidateAll();
        PluginHotReloader::instance().tick();
        std::cout << "[dbg] hot-reloader triggered : watched="
                    << PluginHotReloader::instance().watchedFileCount()
                    << " reloads=" << PluginHotReloader::instance().reloadsPerformedSinceStart()
                    << std::endl;
    };

    // ── v3.5 Lot T — RTT / framebuffer dbg commands ──────────────────────
    dbg["rtt_test"] = [&lua]() {
        lua.script(
            "local rt = bbfx.renderTexture.create('dbg_rtt', 64, 64); "
            "if rt then print('[dbg] rt tex='..rt.getTextureName()); "
            "rt.release() else print('[dbg] rtt_test failed') end");
    };
    dbg["fb_save_test"] = [&lua](const std::string& path) {
        lua.script(
            "local rt = bbfx.renderTexture.create('dbg_fb_src', 32, 32); "
            "local ok = bbfx.frameBuffer.saveToFile('" + path + "', 'dbg_fb_src'); "
            "if rt then rt.release() end "
            "print('[dbg] fb_save ok='..tostring(ok))");
    };

    // ── v3.5 Lot S — plugin export dbg commands ──────────────────────────
    dbg["plugin_export_subgraph"] = [&lua](const std::string& id,
                                              const std::string& name) {
        lua.script(
            "local meta = { id = '" + id + "', name = '" + name + "', "
            "category = 'Node', description = 'Exported via dbg' }; "
            "local spec = { nodes = {}, links = {} }; "
            "local path = bbfx.authoring.exportSubgraph(meta, spec); "
            "print('[dbg] plugin_export_subgraph -> '..tostring(path))");
    };
    dbg["plugin_export_scene"] = [&lua](const std::string& id) {
        lua.script(
            "local meta = { id = '" + id + "', name = '" + id + "', "
            "category = 'Scene' }; "
            "local path = bbfx.authoring.exportScenePreset(meta, {}); "
            "print('[dbg] plugin_export_scene -> '..tostring(path))");
    };
    dbg["plugin_export_output"] = [&lua](const std::string& id) {
        lua.script(
            "local meta = { id = '" + id + "', name = '" + id + "', "
            "category = 'OutputTemplate' }; "
            "local path = bbfx.authoring.exportOutputTemplate(meta, {}); "
            "print('[dbg] plugin_export_output -> '..tostring(path))");
    };

    // ── v3.5 Lot R — procedural geometry / SDF / fractals / L-system ────
    dbg["noise_gpu_test"] = [&lua]() {
        lua.script("local t = bbfx.noise.generateTexture(256,256,"
                    "{kind='fbm',octaves=4,seed=1}); print('[dbg] noise tex='..t)");
    };
    dbg["sdf_test"] = [&lua]() {
        lua.script("local m = bbfx.sdf.toMesh('dbg_sdf', "
                    "function(x,y,z) return bbfx.sdf.sphere(x,y,z,0,0,0,1) end, "
                    "-2,-2,-2,2,2,2,8); print('[dbg] sdf mesh='..tostring(m))");
    };
    dbg["fractal_test"] = [&lua](const std::string& type) {
        lua.script("local t; if '" + type + "' == 'julia' then "
                    "t = bbfx.fractals.julia(128,128,{maxIter=32}) else "
                    "t = bbfx.fractals.mandelbrot(128,128,{maxIter=32}) end; "
                    "print('[dbg] fractal '..'" + type + "'..' tex='..t)");
    };
    dbg["lsystem_test"] = [&lua]() {
        lua.script("local ls = bbfx.lsystem.create({axiom='F', "
                    "rules={F='F[+F]F[-F]F'}, iterations=3, angle=25.7, step=1.0}); "
                    "print('[dbg] lsystem derived len='..#ls.derive())");
    };

    // ── v3.5 Lot Q — media / images / sequences / models debug commands ──
    dbg["media_video"] = [&lua](const std::string& path) {
        lua.script("local c = bbfx.media.openVideo('" + path + "'); "
                    "print('[dbg] media_video ok=' .. tostring(c.isOpen()) .. "
                    "' tex=' .. tostring(c.getTextureName()))");
    };
    dbg["images_load"] = [&lua](const std::string& path) {
        lua.script("local i = bbfx.images.load('" + path + "'); "
                    "print('[dbg] images_load tex=' .. "
                    "tostring(i and i.getTextureName() or 'nil'))");
    };
    dbg["sequences_load"] = [&lua](const std::string& dir, const std::string& pattern,
                                      int s, int e) {
        lua.script(
            "local q = bbfx.sequences.loadSequence('" + dir + "','" + pattern + "',"
            + std::to_string(s) + "," + std::to_string(e) + "); "
            "print('[dbg] sequences_load frames=' .. q.frameCount() .. "
            "' backend=' .. q.backend())");
    };
    dbg["models_import"] = [&lua](const std::string& path) {
        lua.script("local m = bbfx.models.import('" + path + "'); "
                    "print('[dbg] models_import mesh=' .. "
                    "tostring(m and m.getMeshName() or 'nil'))");
    };

    // ── v3.5 Lot O — fs / json / http debug commands ────────────────────
    dbg["plugin_test_permissions"] = [&lua]() {
        // Exercises the gated namespaces : with no plugin installed, all
        // bbfx.* namespaces are unrestricted and reachable. The sandbox
        // filter runs when a plugin loads; this cmd just confirms the
        // raw bindings are alive.
        auto r = lua.script(
            "return (type(bbfx.fs) == 'table') and "
            "(type(bbfx.json) == 'table') and "
            "(type(bbfx.http) == 'table') and "
            "(type(bbfx.websocket) == 'table')");
        bool ok = r.valid() && r.get<bool>();
        std::cout << "[dbg] plugin_test_permissions: "
                    << (ok ? "namespaces present" : "namespaces MISSING") << std::endl;
    };

    // ── v3.5 Lot N — noise / tempo / timeline debug commands ────────────
    dbg["noise_test"] = [&lua]() {
        lua.script("print('[dbg] simplex2D(1,2,0) = ' .. bbfx.noise.simplex2D(1, 2, 0))");
    };
    dbg["tempo_source"] = [&lua](const std::string& src) {
        lua.script("bbfx.tempo.setSource('" + src + "')");
        std::cout << "[dbg] tempo_source: " << src << std::endl;
    };
    dbg["timeline_test"] = [&lua]() -> bool {
        auto r = lua.script(
            "local t = bbfx.timeline.create({duration=10}); "
            "t.addKey(0,0,'linear'); t.addKey(10,100,'linear'); "
            "t.seek(5); return math.abs(t.getValue() - 50) < 0.01");
        return r.valid() && r.get<bool>();
    };

    dbg["fader_get"] = [app](int idx) -> std::string {
        if (!app) return "";
        auto& faders = app->getPerformanceModePanel()->getFaders();
        if (idx >= 0 && idx < 8) {
            return faders[idx].nodeName + "." + faders[idx].portName;
        }
        return "";
    };

    // ── Save/Load project (v3.2.5) — save is immediate, load is deferred ─
    dbg["save"] = [app](const std::string& path) -> bool {
        if (!app) return false;
        try {
            const bool saved = app->saveProject(path);
            std::cout << "[dbg] save: " << path << (saved ? "" : " (failed)") << std::endl;
            return saved;
        } catch (...) { return false; }
    };

    // Load / new-project must be deferred — they mutate the DAG, which crashes if done during Animator evaluation
    static std::string sPendingLoadPath;
    static bool sPendingNewProject = false;
    dbg["load"] = [](const std::string& path) -> bool {
        sPendingLoadPath = path;
        std::cout << "[dbg] load queued: " << path << std::endl;
        return true;
    };
    // dbg.new() — File → New from script: wipes the user graph + 3D scene (deferred, like dbg.load).
    dbg["new"] = []() {
        sPendingNewProject = true;
        std::cout << "[dbg] new project queued" << std::endl;
    };

    // Process pending load / new (called from _dbg_process_pending, outside Animator scope)
    lua.set_function("_dbg_process_pending_load", [app]() {
        if (sPendingNewProject && app) {
            sPendingNewProject = false;
            try { app->newProject(); std::cout << "[dbg] new project executed" << std::endl; }
            catch (const std::exception& e) { std::cerr << "[dbg] new project error: " << e.what() << std::endl; }
        }
        if (!sPendingLoadPath.empty() && app) {
            std::string path = sPendingLoadPath;
            sPendingLoadPath.clear();
            try {
                if (app->loadProject(path)) std::cout << "[dbg] load executed: " << path << std::endl;
            } catch (const std::exception& e) {
                std::cerr << "[dbg] load error: " << e.what() << std::endl;
            }
        }
    });

    // ── Align/Distribute (v3.2.5) ──────────────────────────────────────
    dbg["align"] = [app](const std::string& edge) {
        using Edge = NodeEditorPanel::Edge;
        static const std::map<std::string, Edge> edges{
            {"top", Edge::Top}, {"bottom", Edge::Bottom}, {"left", Edge::Left}, {"right", Edge::Right}};
        if (const auto it = edges.find(edge); app && app->getNodeEditorPanel() && it != edges.end())
            app->getNodeEditorPanel()->alignSelection(it->second);
    };

    dbg["distribute"] = [app](const std::string& direction) {
        if (app && app->getNodeEditorPanel()) app->getNodeEditorPanel()->distributeSelection(direction == "vertically");
    };

    // ── FX Stack reorder (v3.2.5) ──────────────────────────────────────
    dbg["fx_reorder"] = [app](const std::string& sceneObj, sol::as_table_t<std::vector<std::string>> fxList) {
        if (!app || !app->getInspectorPanel()) return;
        auto& order = app->getInspectorPanel()->getFxStackOrder();
        order[sceneObj] = fxList.value();
        std::cout << "[dbg] fx_reorder: " << sceneObj << " (" << fxList.value().size() << " FX)" << std::endl;
    };

    // ── Crossfader set position (v3.2.5) ────────────────────────────────
    dbg["crossfade_set"] = [app](float pos) {
        if (!app || !app->getPerformanceModePanel()) return;
        app->getPerformanceModePanel()->setCrossfadePos(pos);
        std::cout << "[dbg] crossfade_set: " << pos << std::endl;
    };

    dbg["crossfade_auto"] = [app](float beats) {
        if (!app || !app->getPerformanceModePanel()) return;
        app->getPerformanceModePanel()->startAutoCrossfade(beats);
        std::cout << "[dbg] crossfade_auto: " << beats << " beats" << std::endl;
    };

    // ── Trigger macro (v3.2.5) ──────────────────────────────────────────
    dbg["trigger_set_macro"] = [app](int page, int idx, sol::as_table_t<std::vector<std::string>> actions) {
        if (!app || !app->getPerformanceModePanel()) return;
        auto& pages = app->getPerformanceModePanel()->getTriggerPages();
        if (page >= 0 && page < static_cast<int>(pages.size()) && idx >= 0 && idx < 16) {
            pages[page][idx].macroActions = actions.value();
            std::cout << "[dbg] trigger_set_macro: page " << page << " idx " << idx
                      << " (" << actions.value().size() << " actions)" << std::endl;
        }
    };

    dbg["trigger_set_action"] = [app](int page, int idx, const std::string& action) {
        auto& pages = app->getPerformanceModePanel()->getTriggerPages();
        if (page < 0 || page >= static_cast<int>(pages.size()) || idx < 0 || idx >= 16) return;
        pages[page][idx].macroActions.clear();
        pages[page][idx].action = action;
    };
    // Un clic sur le déclencheur : allumé, puis éteint.
    dbg["trigger_fire"] = [app](int page, int idx) {
        if (app && app->getPerformanceModePanel()) app->getPerformanceModePanel()->clickTrigger(page, idx);
    };

    // ── Preset wheel (v3.2.5) ──────────────────────────────────────────
    dbg["wheel_add"] = [app](const std::string& preset) {
        if (!app || !app->getPerformanceModePanel()) return;
        auto& wheel = app->getPerformanceModePanel()->getWheelPresets();
        if (std::find(wheel.begin(), wheel.end(), preset) == wheel.end())
            wheel.push_back(preset);
        std::cout << "[dbg] wheel_add: " << preset << std::endl;
    };

    dbg["wheel_remove"] = [app](const std::string& preset) {
        if (!app || !app->getPerformanceModePanel()) return;
        auto& wheel = app->getPerformanceModePanel()->getWheelPresets();
        wheel.erase(std::remove(wheel.begin(), wheel.end(), preset), wheel.end());
        std::cout << "[dbg] wheel_remove: " << preset << std::endl;
    };

    dbg["wheel_fire"] = [app, &lua](int idx) {
        if (!app || !app->getPerformanceModePanel()) return;
        auto& wheel = app->getPerformanceModePanel()->getWheelPresets();
        if (idx >= 0 && idx < static_cast<int>(wheel.size())) {
            app->getPerformanceModePanel()->fireWheel(idx);
            std::cout << "[dbg] wheel_fire: " << wheel[idx] << std::endl;
        }
    };

    // ── Material edit/create (v3.2.5) ───────────────────────────────────
    dbg["material_edit"] = [](const std::string& matName, const std::string& prop,
                              float r, float g, float b) {
        try {
            auto look = MaterialEdits::read(matName);
            if (!look) return;
            const Ogre::ColourValue colour(r, g, b, 1.0f);
            if (prop == "diffuse") look->diffuse = colour;
            else if (prop == "specular") look->specular = colour;
            else if (prop == "ambient") look->ambient = colour;
            MaterialEdits::instance().apply(matName, *look);
            std::cout << "[dbg] material_edit: " << matName << "." << prop << std::endl;
        } catch (...) {}
    };
    dbg["material_look"] = [&lua](const std::string& name) -> std::optional<sol::table> {
        const auto look = MaterialEdits::read(name);
        if (!look) return std::nullopt;
        return lua.create_table_with("r", look->diffuse.r, "g", look->diffuse.g, "b", look->diffuse.b, "shininess", look->shininess);
    };

    // Sans départ, une matière classique vide ; sinon une copie (« BBFx/PlainMatter » : physique toute simple).
    dbg["material_create"] = [](const std::string& name, const sol::optional<std::string>& from) { return MaterialEdits::instance().create(name, from.value_or("")); };
    // Réglage d'une matière physique : son nom dans matter::settings(), « pattern », ou une image.
    dbg["material_set"] = [](const std::string& name, const std::string& setting, const sol::object& value) {
        auto look = MaterialEdits::read(name);
        if (!look || !look->physical) return false;
        auto& own = *look->physical;
        bool known = setting == "pattern";
        if (known) own.pattern = value.as<int>();
        for (std::size_t i = 0; i < own.values.size(); ++i) if (setting == matter::settings()[i].name) { own.values[i] = value.as<float>(); known = true; }
        for (std::size_t i = 0; i < own.pictures.size(); ++i) if (setting == matter::pictures()[i].name) { own.pictures[i] = value.as<std::string>(); known = true; }
        if (known) MaterialEdits::instance().apply(name, *look);
        return known;
    };
    dbg["material_get"] = [&lua](const std::string& name) -> std::optional<sol::table> {
        const auto look = MaterialEdits::read(name);
        if (!look || !look->physical) return std::nullopt;
        sol::table out = lua.create_table_with("pattern", look->physical->pattern, "r", look->diffuse.r, "g", look->diffuse.g, "b", look->diffuse.b);
        for (std::size_t i = 0; i < look->physical->values.size(); ++i) out[matter::settings()[i].name] = look->physical->values[i];
        for (std::size_t i = 0; i < look->physical->pictures.size(); ++i) out[matter::pictures()[i].name] = look->physical->pictures[i];
        return out;
    };

    // ── Shader apply (v3.2.5) ──────────────────────────────────────────
    dbg["shader_apply"] = [&lua](const std::string& fragShader, const std::string& targetNode) {
        static int sac = 0;
        std::string name = "shader_apply_" + std::to_string(++sac);
        lua.script("dbg.create_with_shader('" + name + "', 'passthrough.vert', '" + fragShader + "')");
        if (!targetNode.empty()) {
            lua.script("dbg.link('" + targetNode + "', 'entity', '" + name + "', 'entity')");
        }
        std::cout << "[dbg] shader_apply: " << fragShader << " -> " << targetNode << std::endl;
    };

    // ── Camera control (v3.2.5) ────────────────────────────────────────
    dbg["camera_move"] = [app](float x, float y, float z) {
        if (!app || !app->getViewportPanel()) return;
        auto* sm = app->getEngine()->getSceneManager();
        if (!sm || !sm->hasCamera("MainCamera")) return;
        auto* cam = sm->getCamera("MainCamera");
        auto* camNode = cam->getParentSceneNode();
        if (camNode) {
            camNode->setPosition(x, y, z);
            std::cout << "[dbg] camera_move: " << x << "," << y << "," << z << std::endl;
        }
    };

    dbg["camera_orbit"] = [app](float yaw, float pitch) {
        if (!app || !app->getViewportPanel()) return;
        auto* sm = app->getEngine()->getSceneManager();
        if (!sm || !sm->hasCamera("MainCamera")) return;
        auto* cam = sm->getCamera("MainCamera");
        auto* camNode = cam->getParentSceneNode();
        if (camNode) {
            camNode->yaw(Ogre::Degree(yaw));
            camNode->pitch(Ogre::Degree(pitch));
            std::cout << "[dbg] camera_orbit: yaw=" << yaw << " pitch=" << pitch << std::endl;
        }
    };

    // ── Transform node (v3.2.5) ────────────────────────────────────────
    dbg["transform"] = [](const std::string& nodeName, float px, float py, float pz) {
        auto* animator = Animator::instance();
        if (!animator) return;
        auto* node = animator->getRegisteredNode(nodeName);
        auto* soNode = dynamic_cast<SceneObjectNode*>(node);
        if (soNode && soNode->getSceneNode()) {
            // Par les entrées : elles sont relues à chaque image.
            soNode->getInputs().at("position.x")->setValue(px);
            soNode->getInputs().at("position.y")->setValue(py);
            soNode->getInputs().at("position.z")->setValue(pz);
            std::cout << "[dbg] transform: " << nodeName << " pos=" << px << "," << py << "," << pz << std::endl;
        }
    };

    // ── Reparent (v3.2.5) ──────────────────────────────────────────────
    dbg["reparent"] = [](const std::string& child, const std::string& newParent) {
        CommandManager::instance().execute(std::make_unique<ReparentNodeCommand>(child, newParent));
        std::cout << "[dbg] reparent: " << child << " under " << newParent << std::endl;
    };

    // ── Timeline record (v3.2.5) ───────────────────────────────────────
    dbg["record_start"] = [app]() {
        if (app && app->getTimelinePanel()) app->getTimelinePanel()->startRecording();
    };

    dbg["record_stop"] = [app]() {
        if (app && app->getTimelinePanel()) app->getTimelinePanel()->stopRecording();
    };

    // ── Run ImGui Test Engine tests (v3.2.5) ─────────────────────────
    // ── MIDI commands (v3.3) ──────────────────────────────────────────
    dbg["midi_devices"] = []() -> sol::as_table_t<std::vector<std::string>> {
        auto* mgr = MidiDeviceManager::instance();
        std::vector<std::string> result;
        if (mgr) {
            result = mgr->getInputDeviceNames();
            for (auto& n : result) std::cout << "  MIDI IN: " << n << std::endl;
        }
        std::cout << "[dbg] " << result.size() << " MIDI input devices" << std::endl;
        return sol::as_table(result);
    };

    dbg["midi_open"] = [](int index) -> bool {
        auto* mgr = MidiDeviceManager::instance();
        if (!mgr) return false;
        return mgr->openInput(index);
    };

    dbg["midi_close"] = [](int index) {
        auto* mgr = MidiDeviceManager::instance();
        if (mgr) mgr->closeInput(index);
    };

    dbg["midi_inject"] = [](int channel, int status, int data1, int data2) {
        auto* mgr = MidiDeviceManager::instance();
        if (!mgr) return;
        MidiMessage msg;
        msg.deviceId = -1; // virtual
        msg.status = static_cast<uint8_t>(status | ((channel - 1) & 0x0F));
        msg.data1 = static_cast<uint8_t>(data1);
        msg.data2 = static_cast<uint8_t>(data2);
        mgr->injectMessage(msg);
        std::cout << "[dbg] midi_inject: ch=" << channel << " st=0x" << std::hex << status
                  << " d1=" << std::dec << data1 << " d2=" << data2 << std::endl;
    };

    dbg["midi_monitor"] = [](bool on) {
        if (auto* mgr = MidiDeviceManager::instance()) mgr->setMonitor(on);
        std::cout << "[dbg] midi_monitor: " << (on ? "ON" : "OFF") << std::endl;
    };

    dbg["midi_send"] = [](int channel, int status, int data1, int data2) {
        auto* mgr = MidiDeviceManager::instance();
        if (!mgr) return;
        mgr->sendMessage(0, static_cast<uint8_t>(status | ((channel - 1) & 0x0F)),
                         static_cast<uint8_t>(data1), static_cast<uint8_t>(data2));
        std::cout << "[dbg] midi_send: ch=" << channel << " st=0x" << std::hex << status
                  << " d1=" << std::dec << data1 << " d2=" << data2 << std::endl;
    };

    dbg["midi_poll"] = []() -> sol::as_table_t<std::vector<std::string>> {
        auto* mgr = MidiDeviceManager::instance();
        std::vector<std::string> result;
        if (mgr) {
            for (const auto& m : mgr->messages()) {
                std::string info = "ch=" + std::to_string(m.channel()) +
                    " type=0x" + std::to_string(m.type()) +
                    " d1=" + std::to_string(m.data1) +
                    " d2=" + std::to_string(m.data2);
                result.push_back(info);
            }
        }
        return sol::as_table(result);
    };

    // ── MIDI Clock commands (v3.4 Lot L) ────────────────────────────
    const auto midiOutput = [](const std::string& name) -> MidiOutputNode* {
        auto* animator = Animator::instance();
        auto* node = animator ? dynamic_cast<MidiOutputNode*>(animator->getRegisteredNode(name)) : nullptr;
        if (!node) std::cout << "[dbg] " << name << " is not a MidiOutputNode" << std::endl;
        return node;
    };
    dbg["midi_clock_start"] = [midiOutput](std::string nodeName, float bpm) {
        if (auto* node = midiOutput(nodeName)) {
            node->getInputs().at("bpm")->setValue(bpm);
            node->getParamSpec()->getParam("mode")->intVal = 1;
        }
    };

    dbg["midi_clock_stop"] = [midiOutput](std::string nodeName) {
        if (auto* node = midiOutput(nodeName)) node->getParamSpec()->getParam("mode")->intVal = 0;
    };

    dbg["midi_clock_status"] = [midiOutput](std::string nodeName) {
        if (auto* node = midiOutput(nodeName))
            std::cout << "[dbg] midi_clock_status: " << nodeName << " running=" << (node->isClockRunning() ? "yes" : "no")
                      << " bpm=" << node->getClockBpm() << std::endl;
    };

    // ── MIDI Learn commands (v3.3) ──────────────────────────────────
    dbg["midi_learn_fader"] = [](int faderIndex) {
        MidiLearnTarget target;
        target.type = "fader";
        target.index = faderIndex;
        MidiLearnManager::instance().startLearn(target);
        std::cout << "[dbg] MIDI Learn started for fader " << faderIndex << std::endl;
    };

    dbg["midi_learn_trigger"] = [](int trigIndex) {
        MidiLearnTarget target;
        target.type = "trigger";
        target.index = trigIndex;
        MidiLearnManager::instance().startLearn(target);
        std::cout << "[dbg] MIDI Learn started for trigger " << trigIndex << std::endl;
    };

    dbg["midi_learn_port"] = [](const std::string& nodeName, const std::string& portName) {
        MidiLearnTarget target;
        target.type = "port";
        target.nodeName = nodeName;
        target.portName = portName;
        MidiLearnManager::instance().startLearn(target);
        std::cout << "[dbg] MIDI Learn started for " << nodeName << "." << portName << std::endl;
    };

    dbg["midi_learn_cancel"] = []() {
        MidiLearnManager::instance().cancelLearn();
        std::cout << "[dbg] MIDI Learn cancelled" << std::endl;
    };

    dbg["midi_bindings"] = []() -> int {
        auto& bindings = MidiLearnManager::instance().getBindings();
        for (size_t i = 0; i < bindings.size(); ++i) {
            auto& b = bindings[i];
            std::cout << "  [" << i << "] " << b.midiType << "#" << b.number
                      << " ch" << b.channel << " → " << b.target.type;
            if (b.target.index >= 0) std::cout << "[" << b.target.index << "]";
            if (!b.target.nodeName.empty()) std::cout << " " << b.target.nodeName << "." << b.target.portName;
            std::cout << std::endl;
        }
        std::cout << "[dbg] " << bindings.size() << " MIDI bindings" << std::endl;
        return static_cast<int>(bindings.size());
    };

    dbg["midi_clear_bindings"] = []() {
        MidiLearnManager::instance().clearBindings();
        std::cout << "[dbg] All MIDI bindings cleared" << std::endl;
    };

    // ── Output commands (v3.3) ──────────────────────────────────────
    dbg["output_open"] = [app](int w, int h) {
        if (app && app->getEngine()) {
            app->getEngine()->openOutputWindow(w, h);
            std::cout << "[dbg] Output window opened: " << w << "x" << h << std::endl;
        }
    };

    dbg["output_close"] = [app]() {
        if (app && app->getEngine()) {
            app->getEngine()->closeOutputWindow();
            std::cout << "[dbg] Output window closed" << std::endl;
        }
    };

    dbg["output_fullscreen"] = [app]() {
        if (app && app->getEngine()) {
            app->getEngine()->toggleOutputFullscreen();
            std::cout << "[dbg] Output fullscreen toggled" << std::endl;
        }
    };

    dbg["output_resolution"] = [app](int w, int h) {
        if (app && app->getEngine()) {
            app->getEngine()->setOutputResolution(w, h);
            std::cout << "[dbg] Output resolution: " << w << "x" << h << std::endl;
        }
    };

    // ── Output commands (v3.4) ─────────────────────────────────────────
    dbg["output_add"] = [app](int w, int h) -> int {
        if (app && app->getEngine() && app->getEngine()->getOutputManager()) {
            int id = app->getEngine()->getOutputManager()->addOutput(w, h);
            std::cout << "[dbg] output_add(" << w << "x" << h << ") → id=" << id << std::endl;
            return id;
        }
        return -1;
    };

    dbg["output_remove"] = [app](int id) {
        if (app && app->getEngine() && app->getEngine()->getOutputManager()) {
            app->getEngine()->getOutputManager()->removeOutput(id);
            std::cout << "[dbg] output_remove(id=" << id << ")" << std::endl;
        }
    };

    dbg["output_list"] = [app]() {
        if (!app || !app->getEngine() || !app->getEngine()->getOutputManager()) {
            std::cout << "[dbg] output_list: OutputManager not available" << std::endl;
            return;
        }
        const auto& slots = app->getEngine()->getOutputManager()->getAllSlots();
        std::cout << "[dbg] Outputs: " << slots.size() << std::endl;
        for (const auto& s : slots) {
            std::cout << "  [" << s.id << "] "
                      << s.width << "x" << s.height
                      << " monitor=" << s.monitorIndex
                      << " fullscreen=" << (s.fullscreen ? "yes" : "no")
                      << " warp=" << (s.warpEnabled ? "on" : "off")
                      << std::endl;
        }
    };

    // Warp commands (v3.4)
    dbg["output_warp"] = [app](int id,
                               float tl_x, float tl_y,
                               float tr_x, float tr_y,
                               float bl_x, float bl_y,
                               float br_x, float br_y) {
        if (!app || !app->getEngine() || !app->getEngine()->getOutputManager()) return;
        auto* mgr = app->getEngine()->getOutputManager();
        auto* slot = mgr->getSlot(id);
        if (!slot) { std::cout << "[dbg] output_warp: slot " << id << " not found" << std::endl; return; }
        float* c = slot->warpProfile.corners;
        c[0]=tl_x; c[1]=tl_y; c[2]=tr_x; c[3]=tr_y;
        c[4]=bl_x; c[5]=bl_y; c[6]=br_x; c[7]=br_y;
        if (!slot->warpEnabled) mgr->enableWarp(id);
        std::cout << "[dbg] output_warp(" << id << "): TL=(" << tl_x << "," << tl_y
                  << ") TR=(" << tr_x << "," << tr_y
                  << ") BL=(" << bl_x << "," << bl_y
                  << ") BR=(" << br_x << "," << br_y << ")" << std::endl;
    };

    dbg["output_warp_reset"] = [app](int id) {
        if (!app || !app->getEngine() || !app->getEngine()->getOutputManager()) return;
        auto* mgr = app->getEngine()->getOutputManager();
        auto* slot = mgr->getSlot(id);
        if (!slot) return;
        slot->warpProfile.reset();
        std::cout << "[dbg] output_warp_reset(" << id << "): identity restored" << std::endl;
    };

    dbg["output_warp_panic"] = [app]() {
        if (!app || !app->getEngine() || !app->getEngine()->getOutputManager()) return;
        app->getEngine()->getOutputManager()->resetAllWarps();
        std::cout << "[dbg] output_warp_panic: all warps reset" << std::endl;
    };

    // Blend commands (v3.4)
    dbg["output_blend"] = [app](int id,
                                float left, float right,
                                float top, float bottom, float gamma) {
        if (!app || !app->getEngine() || !app->getEngine()->getOutputManager()) return;
        auto* mgr = app->getEngine()->getOutputManager();
        auto* slot = mgr->getSlot(id);
        if (!slot) { std::cout << "[dbg] output_blend: slot " << id << " not found" << std::endl; return; }
        slot->blendProfile.left   = left;
        slot->blendProfile.right  = right;
        slot->blendProfile.top    = top;
        slot->blendProfile.bottom = bottom;
        slot->blendProfile.gamma  = gamma;
        if (!slot->blendEnabled) mgr->enableBlend(id);
        std::cout << "[dbg] output_blend(" << id << "): L=" << left << " R=" << right
                  << " T=" << top << " B=" << bottom << " g=" << gamma << std::endl;
    };

    dbg["output_blend_reset"] = [app](int id) {
        if (!app || !app->getEngine() || !app->getEngine()->getOutputManager()) return;
        auto* mgr = app->getEngine()->getOutputManager();
        auto* slot = mgr->getSlot(id);
        if (!slot) return;
        slot->blendProfile.reset();
        std::cout << "[dbg] output_blend_reset(" << id << "): cleared" << std::endl;
    };

    // ── WarpWizard commands (v3.4 Lot D) ──────────────────────────────────────

    dbg["wizard_start"] = [app](int slotId) {
        if (!app || !app->getEngine() || !app->getEngine()->getOutputManager()) return;
        auto& wizard = app->getWarpWizard();
        if (wizard.isActive()) {
            std::cout << "[dbg] wizard_start: wizard already active on slot "
                      << wizard.getOutputSlotId() << std::endl;
            return;
        }
        wizard.start(slotId, app->getEngine()->getOutputManager());
        std::cout << "[dbg] wizard_start(" << slotId << "): state="
                  << wizard.getInstructionText() << std::endl;
    };

    dbg["wizard_click"] = [app](float nx, float ny) {
        if (!app) return;
        auto& wizard = app->getWarpWizard();
        if (!wizard.isActive()) {
            std::cout << "[dbg] wizard_click: no wizard active" << std::endl;
            return;
        }
        app->calibrate(nx, ny);
        std::cout << "[dbg] wizard_click(" << nx << ", " << ny
                  << "): clicks=" << wizard.getNumClicked()
                  << " state=" << wizard.getInstructionText() << std::endl;
    };

    dbg["wizard_cancel"] = [app]() {
        if (!app) return;
        auto& wizard = app->getWarpWizard();
        if (!wizard.isActive()) {
            std::cout << "[dbg] wizard_cancel: no wizard active" << std::endl;
            return;
        }
        wizard.cancel();
        std::cout << "[dbg] wizard_cancel: done" << std::endl;
    };

    dbg["wizard_state"] = [app]() {
        if (!app) return;
        auto& wizard = app->getWarpWizard();
        if (!wizard.isActive()) {
            std::cout << "[dbg] wizard_state: IDLE" << std::endl;
        } else {
            std::cout << "[dbg] wizard_state: slot=" << wizard.getOutputSlotId()
                      << " clicks=" << wizard.getNumClicked()
                      << " text=\"" << wizard.getInstructionText() << "\"" << std::endl;
        }
    };

    // ── Surface Map / Zone commands (v3.4 Lot E) ──────────────────────────────

    dbg["zone_add"] = [app](std::string name, float x, float y, float w, float h) -> int {
        if (!app) return -1;
        auto* sm = app->getSurfaceMap();
        if (!sm) { std::cout << "[dbg] zone_add: SurfaceMap not available" << std::endl; return -1; }
        int id = sm->addZone(name, x, y, w, h);
        std::cout << "[dbg] zone_add(\"" << name << "\", " << x << ", " << y
                  << ", " << w << ", " << h << ") → id=" << id << std::endl;
        return id;
    };

    dbg["zone_remove"] = [app](int id) {
        if (!app) return;
        auto* sm = app->getSurfaceMap();
        if (!sm) return;
        app->getEngine()->getOutputManager()->removeZone(id);
        std::cout << "[dbg] zone_remove(" << id << ")" << std::endl;
    };

    dbg["zone_assign"] = [app](int zoneId, int outputSlotId) {
        if (!app) return;
        auto* sm = app->getSurfaceMap();
        if (!sm) return;
        app->getEngine()->getOutputManager()->assignZone(zoneId, outputSlotId);
        std::cout << "[dbg] zone_assign(" << zoneId << ", " << outputSlotId << ")" << std::endl;
    };

    // Point de vue propre à une zone : place, puis tour, inclinaison et angle de vue en degrés.
    dbg["zone_camera"] = [app](int id, bool on, float x, float y, float z, float yaw, float pitch, float fov) {
        auto* zone = app && app->getSurfaceMap() ? app->getSurfaceMap()->getZone(id) : nullptr;
        if (!zone) return false;
        zone->customCamera = on;
        zone->camera = ZoneCamera{{x, y, z}, yaw, pitch, fov};
        return true;
    };

    dbg["zone_list"] = [app]() {
        auto* sm = app->getSurfaceMap();
        if (!sm) { std::cout << "[dbg] zone_list: no SurfaceMap" << std::endl; return; }
        std::cout << "[dbg] Zones (" << sm->size() << "):" << std::endl;
        for (const auto& z : sm->getAllZones()) {
            std::cout << "  [" << z.id << "] \"" << z.name << "\""
                      << " pos=(" << z.x << "," << z.y << ")"
                      << " size=(" << z.width << "," << z.height << ")"
                      << " output=" << z.outputSlotId << std::endl;
        }
    };

    // ── PANIC ALL (v3.4 Lot M) ───────────────────────────────────────────────
    dbg["panic_all"] = [app]() {
        if (!app) { std::cout << "[dbg] panic_all: no StudioApp" << std::endl; return; }
        app->panic(true);
    };

    // ── Spout Output (v3.4 Lot H) ─────────────────────────────────────────────

    dbg["spout_enable"] = [app](int slotId, sol::optional<std::string> name) {
        auto* mgr = app && app->getEngine() ? app->getEngine()->getOutputManager() : nullptr;
        if (!mgr) { std::cout << "[dbg] spout_enable: OutputManager not available" << std::endl; return; }
        std::string srcName = name.value_or("");
        mgr->enableTextureShare(slotId, srcName);
        std::cout << "[dbg] spout_enable(" << slotId << ", \"" << srcName << "\")" << std::endl;
    };

    dbg["spout_disable"] = [app](int slotId) {
        auto* mgr = app && app->getEngine() ? app->getEngine()->getOutputManager() : nullptr;
        if (!mgr) { std::cout << "[dbg] spout_disable: OutputManager not available" << std::endl; return; }
        mgr->disableTextureShare(slotId);
        std::cout << "[dbg] spout_disable(" << slotId << ")" << std::endl;
    };

    // ── NDI Output (v3.4 Lot I) ───────────────────────────────────────────────

    dbg["ndi_status"] = []() {
        auto* animator = Animator::instance();
        if (!animator) { std::cout << "[dbg] ndi_status: no Animator" << std::endl; return; }
        bool found = false;
        for (const auto& n : animator->getRegisteredNodeNames()) {
            auto* node = animator->getRegisteredNode(n);
            if (node && node->getTypeName() == "NdiOutputNode") {
                found = true;
                std::cout << "[dbg] ndi_status: NdiOutputNode \"" << n << "\" active" << std::endl;
            }
        }
        if (!found) std::cout << "[dbg] ndi_status: no NdiOutputNode in DAG" << std::endl;
    };

    // ── Artnet/DMX (v3.4 Lot J) ──────────────────────────────────────────────

    dbg["artnet_send"] = [](std::string ip, int universe, sol::variadic_args channels) {
        // Build a minimal Art-Net packet and log a hex dump
        std::vector<uint8_t> data;
        for (auto ch : channels) {
            float v = ch.get<float>();
            data.push_back(static_cast<uint8_t>(std::clamp(static_cast<int>(v * 255.f), 0, 255)));
        }
        if (data.empty()) { std::cout << "[dbg] artnet_send: no channels" << std::endl; return; }
        auto pkt = ArtnetInput::buildDmxPacket(universe, data, 1);
        std::cout << "[dbg] artnet_send(" << ip << ", uni=" << universe
                  << ", ch=" << data.size() << ") packet=" << pkt.size() << " bytes" << std::endl;
        std::cout << "[dbg] hex:";
        for (size_t i = 0; i < std::min(pkt.size(), size_t(32)); ++i)
            printf(" %02X", pkt[i]);
        std::cout << std::endl;
    };

    dbg["artnet_quick_assign"] = [](std::string nodeName) {
        auto* animator = Animator::instance();
        if (!animator) { std::cout << "[dbg] artnet_quick_assign: no Animator" << std::endl; return; }
        auto* n = animator->getRegisteredNode(nodeName);
        if (!n || n->getTypeName() != "ArtnetOutputNode") {
            std::cout << "[dbg] artnet_quick_assign: " << nodeName << " is not an ArtnetOutputNode" << std::endl;
            return;
        }
        static_cast<ArtnetOutputNode*>(n)->quickAssignAudio();
    };

    // dbg.output_gridwarp(id, row, col, x, y) — move one grid point on output <id>
    dbg["output_gridwarp"] = [app](int id, int row, int col, float x, float y) {
        if (!app || !app->getEngine() || !app->getEngine()->getOutputManager()) {
            std::cout << "[dbg] output_gridwarp: OutputManager not available" << std::endl;
            return;
        }
        auto* mgr  = app->getEngine()->getOutputManager();
        auto* slot = mgr->getSlot(id);
        if (!slot) {
            std::cout << "[dbg] output_gridwarp: no slot with id=" << id << std::endl;
            return;
        }
        if (row < 0 || row >= GridWarpProfile::N || col < 0 || col >= GridWarpProfile::N) {
            std::cout << "[dbg] output_gridwarp: row/col out of range (0-" << GridWarpProfile::N - 1 << ")" << std::endl;
            return;
        }
        slot->gridWarpProfile.setPoint(row, col, x, y);
        if (!slot->gridWarpEnabled) mgr->enableGridWarp(id);
        std::cout << "[dbg] output_gridwarp: slot=" << id
                  << " pt(" << row << "," << col << ")=(" << x << "," << y << ")" << std::endl;
    };

    // dbg.output_gridwarp_reset(id) — reset grid warp to identity on output <id>
    dbg["output_gridwarp_reset"] = [app](int id) {
        if (!app || !app->getEngine() || !app->getEngine()->getOutputManager()) return;
        auto* mgr  = app->getEngine()->getOutputManager();
        auto* slot = mgr->getSlot(id);
        if (!slot) return;
        slot->gridWarpProfile.reset();
        std::cout << "[dbg] output_gridwarp_reset: slot=" << id << " reset to identity" << std::endl;
    };

    // Master View panel toggle (v3.4 Lot N)
    dbg["master_view"] = [app]() {
        if (!app) return;
        bool& show = app->showMasterView();
        show = !show;
        std::cout << "[dbg] master_view: visible=" << (show ? "true" : "false") << std::endl;
    };

    // Scene Switcher commands (v3.4 Lot O)
    dbg["scene_capture"] = [app](const std::string& chordName) {
        if (!app || !app->getPerformanceModePanel()) {
            std::cout << "[dbg] scene_capture: no perf panel" << std::endl;
            return;
        }
        if (chordName.empty()) {
            std::cout << "[dbg] scene_capture: usage: dbg.scene_capture('chordName')" << std::endl;
            return;
        }
        auto* surfMap = app->getSurfaceMap();
        Ogre::Camera* cam = nullptr;
        if (app->getEngine() && app->getEngine()->getSceneManager()) {
            const auto& cameras = app->getEngine()->getSceneManager()->getCameras();
            if (!cameras.empty()) cam = cameras.begin()->second;
        }
        if (!surfMap) {
            std::cout << "[dbg] scene_capture: no surface map" << std::endl;
            return;
        }
        app->getPerformanceModePanel()->captureChordZoneSnapshot(chordName, *surfMap, cam);
        auto& snaps = app->getPerformanceModePanel()->getChordZoneSnapshots();
        auto it2 = snaps.find(chordName);
        int n = (it2 != snaps.end()) ? static_cast<int>(it2->second.zoneCount()) : 0;
        std::cout << "[dbg] scene_capture: captured zone snapshot '" << chordName << "' (" << n << " zones)" << std::endl;
    };

    dbg["scene_apply"] = [app](const std::string& chordName) {
        if (!app || !app->getPerformanceModePanel()) {
            std::cout << "[dbg] scene_apply: no perf panel" << std::endl;
            return;
        }
        if (chordName.empty()) {
            std::cout << "[dbg] scene_apply: usage: dbg.scene_apply('chordName')" << std::endl;
            return;
        }
        if (!app->getPerformanceModePanel()->hasChordZoneSnapshot(chordName)) {
            std::cout << "[dbg] scene_apply: no zone snapshot for chord '" << chordName << "'" << std::endl;
            return;
        }
        app->getPerformanceModePanel()->applyChordZoneSnapshot(chordName);
        std::cout << "[dbg] scene_apply: applied zone snapshot '" << chordName << "'" << std::endl;
    };

    dbg["scene_list"] = [app]() {
        if (!app || !app->getPerformanceModePanel()) {
            std::cout << "[dbg] scene_list: no perf panel" << std::endl;
            return;
        }
        auto& snaps = app->getPerformanceModePanel()->getChordZoneSnapshots();
        if (snaps.empty()) {
            std::cout << "[dbg] scene_list: no zone snapshots" << std::endl;
            return;
        }
        std::cout << "[dbg] scene_list: " << snaps.size() << " zone snapshot(s)" << std::endl;
        for (auto& [name, zs] : snaps) {
            std::cout << "  '" << name << "': " << zs.zoneCount() << " zones, camera("
                      << zs.camPosX() << ", " << zs.camPosY() << ", " << zs.camPosZ()
                      << ") FOV=" << zs.camFov() << std::endl;
        }
    };

    dbg["run_ui_tests"] = [app](sol::optional<std::string> filter) {
        if (!app || !app->getTestEngine()) {
            std::cout << "[dbg] run_ui_tests: test engine not available" << std::endl;
            return;
        }
        ImGuiTestEngine_QueueTests(app->getTestEngine(), ImGuiTestGroup_Tests,
                                   filter && !filter->empty() ? filter->c_str() : nullptr);
        std::cout << "[dbg] run_ui_tests: all UI tests queued" << std::endl;
    };

    // État des tests d'interface : { done, tested, passed, failed = {noms} }.
    dbg["ui_tests_result"] = [app](sol::this_state ts) -> sol::object {
        sol::state_view view(ts);
        if (!app || !app->getTestEngine()) return sol::make_object(view, sol::lua_nil);
        sol::table out = view.create_table(), failed = view.create_table();
        int tested = 0, passed = 0;
        const bool done = ImGuiTestEngine_IsTestQueueEmpty(app->getTestEngine());
        ImVector<ImGuiTest*> tests;
        ImGuiTestEngine_GetTestList(app->getTestEngine(), &tests);
        for (auto* t : tests) {
            // Compté ici : GetResultSummary n'admet pas qu'un essai soit en cours.
            tested += t->Output.Status == ImGuiTestStatus_Success || t->Output.Status == ImGuiTestStatus_Error;
            passed += t->Output.Status == ImGuiTestStatus_Success;
            if (t->Output.Status != ImGuiTestStatus_Error) continue;
            failed.add(std::string(t->Category) + "/" + t->Name);
            if (done) std::cout << "[ui] " << t->Category << "/" << t->Name << "\n" << t->Output.Log.Buffer.c_str() << std::endl;
        }
        out["done"] = done;
        out["tested"] = tested;
        out["passed"] = passed;
        out["failed"] = failed;
        return out;
    };

    // Flush gPendingDeletes synchronously (for test suite W() calls)
    lua.set_function("_dbg_flush_deletes", [&lua]() {
        flushPendingDeletes();
    });

    dbg["help"] = []() {
        std::cout << "--- BBFx Studio Debugger ---" << std::endl;
        std::cout << "  dbg.create(type, name)              Create node" << std::endl;
        std::cout << "  dbg.delete(name)                    Delete node" << std::endl;
        std::cout << "  dbg.preset(name)                    Instantiate preset" << std::endl;
        std::cout << "  dbg.link(from, fport, to, tport)    Create link" << std::endl;
        std::cout << "  dbg.unlink(from, fport, to, tport)  Remove link" << std::endl;
        std::cout << "  dbg.set(node, port, value)          Set port value" << std::endl;
        std::cout << "  dbg.get(node, port)                 Get port value" << std::endl;
        std::cout << "  dbg.list()                          List all nodes" << std::endl;
        std::cout << "  dbg.links()                         List all links" << std::endl;
        std::cout << "  dbg.inspect(name)                   Detail a node" << std::endl;
        std::cout << "  dbg.types()                         List node types" << std::endl;
        std::cout << "  dbg.presets()                       List presets" << std::endl;
        std::cout << "  dbg.screenshot(path)                Capture viewport" << std::endl;
        std::cout << "  dbg.clear()                         Clear DAG" << std::endl;
        std::cout << "  dbg.test()                          Run test suite" << std::endl;
        std::cout << "  dbg.fps()                           Show FPS" << std::endl;
        std::cout << "--- MIDI (v3.3) ---" << std::endl;
        std::cout << "  dbg.midi_devices()                  List MIDI input devices" << std::endl;
        std::cout << "  dbg.midi_open(index)                Open MIDI input" << std::endl;
        std::cout << "  dbg.midi_close(index)               Close MIDI input" << std::endl;
        std::cout << "  dbg.midi_inject(ch,st,d1,d2)        Inject virtual MIDI message" << std::endl;
        std::cout << "  dbg.midi_monitor(bool)              Toggle MIDI monitor" << std::endl;
        std::cout << "  dbg.midi_send(ch,st,d1,d2)          Send MIDI output" << std::endl;
        std::cout << "  dbg.midi_poll()                     MIDI messages of this frame" << std::endl;
        std::cout << "--- MIDI Clock Master (v3.4 Lot L) ---" << std::endl;
        std::cout << "  dbg.midi_clock_start(node,bpm)      Start clock master on MidiOutputNode" << std::endl;
        std::cout << "  dbg.midi_clock_stop(node)           Stop clock master" << std::endl;
        std::cout << "  dbg.midi_clock_status(node)         Show clock running state + BPM" << std::endl;
        std::cout << "  dbg.midi_learn_fader(index)         Start MIDI Learn for fader" << std::endl;
        std::cout << "  dbg.midi_learn_trigger(index)       Start MIDI Learn for trigger" << std::endl;
        std::cout << "  dbg.midi_learn_port(node,port)      Start MIDI Learn for DAG port" << std::endl;
        std::cout << "  dbg.midi_learn_cancel()             Cancel MIDI Learn" << std::endl;
        std::cout << "  dbg.midi_bindings()                 List MIDI bindings" << std::endl;
        std::cout << "  dbg.midi_clear_bindings()           Clear all MIDI bindings" << std::endl;
        std::cout << "--- Output (v3.3 compat) ---" << std::endl;
        std::cout << "  dbg.output_open(w,h)                Open output window (slot 0)" << std::endl;
        std::cout << "  dbg.output_close()                  Close output window (slot 0)" << std::endl;
        std::cout << "  dbg.output_fullscreen()             Toggle output fullscreen (slot 0)" << std::endl;
        std::cout << "  dbg.output_resolution(w,h)          Set output resolution (slot 0)" << std::endl;
        std::cout << "--- Output (v3.4 multi) ---" << std::endl;
        std::cout << "  dbg.output_add(w,h)                 Add output window, returns id" << std::endl;
        std::cout << "  dbg.output_remove(id)               Remove output window by id" << std::endl;
        std::cout << "  dbg.output_list()                   List all active outputs" << std::endl;
        std::cout << "  dbg.output_shot(id, path)           Save the picture sent by an output (PNG)" << std::endl;
        std::cout << "--- Warp (v3.4) ---" << std::endl;
        std::cout << "  dbg.output_warp(id,tl_x,tl_y,tr_x,tr_y,bl_x,bl_y,br_x,br_y)" << std::endl;
        std::cout << "  dbg.output_warp_reset(id)           Reset warp to identity" << std::endl;
        std::cout << "  dbg.output_warp_panic()             Reset all warps (all outputs)" << std::endl;
        std::cout << "--- Blend (v3.4) ---" << std::endl;
        std::cout << "  dbg.output_blend(id,left,right,top,bottom,gamma)" << std::endl;
        std::cout << "  dbg.output_blend_reset(id)          Reset blend to zero" << std::endl;
        std::cout << "--- Warp Wizard (v3.4 Lot D) ---" << std::endl;
        std::cout << "  dbg.wizard_start(slotId)            Start calibration wizard" << std::endl;
        std::cout << "  dbg.wizard_click(nx, ny)            Simulate a click (normalised 0-1)" << std::endl;
        std::cout << "  dbg.wizard_cancel()                 Cancel wizard and restore warp" << std::endl;
        std::cout << "  dbg.wizard_state()                  Show current wizard state" << std::endl;
        std::cout << "--- Surface Map (v3.4 Lot E) ---" << std::endl;
        std::cout << "  dbg.zone_add(name, x, y, w, h)      Add zone (normalised 0-1 coords)" << std::endl;
        std::cout << "  dbg.zone_remove(id)                 Remove zone by id" << std::endl;
        std::cout << "  dbg.zone_assign(zoneId, outputId)   Assign zone to output slot" << std::endl;
        std::cout << "  dbg.zone_list()                     List all zones" << std::endl;
        std::cout << "  dbg.zone_camera(id,on,x,y,z,turn,tilt,angle)  Give a zone its own point of view" << std::endl;
        std::cout << "--- Grid Warp (v3.4 Lot K) ---" << std::endl;
        std::cout << "  dbg.output_gridwarp(id,row,col,x,y)  Move grid control point (row,col) on output id" << std::endl;
        std::cout << "  dbg.output_gridwarp_reset(id)        Reset grid warp to identity on output id" << std::endl;
        std::cout << "--- Network Sync (v3.4 Lot F) ---" << std::endl;
        std::cout << "  dbg.link_lead()                     Lead a show followed by other PCs" << std::endl;
        std::cout << "  dbg.link_join(address, code)        Follow the show led by another PC" << std::endl;
        std::cout << "  dbg.link_stop()                     Play alone again" << std::endl;
        std::cout << "  dbg.link_state()                    Role, code, PCs connected, beat error" << std::endl;
        std::cout << "  dbg.remote_set(on, password, full)  Commands from other PCs" << std::endl;
        std::cout << "  dbg.remote_visitors()               Who is connected to port 33195" << std::endl;
        std::cout << "--- Spout Output (v3.4 Lot H) ---" << std::endl;
        std::cout << "  dbg.spout_enable(id, name)          Enable Spout on output slot" << std::endl;
        std::cout << "  dbg.spout_disable(id)               Disable Spout on output slot" << std::endl;
        std::cout << "--- NDI Output (v3.4 Lot I) ---" << std::endl;
        std::cout << "  dbg.ndi_status()                    Show NDI sender status" << std::endl;
        std::cout << "--- Artnet/DMX (v3.4 Lot J) ---" << std::endl;
        std::cout << "  dbg.artnet_send(ip, uni, ...ch)     Send Art-Net DMX packet" << std::endl;
        std::cout << "  dbg.artnet_quick_assign(name)       Auto-link audio bands to DMX ch1-3" << std::endl;
        std::cout << "--- Master View (v3.4 Lot N) ---" << std::endl;
        std::cout << "  dbg.master_view()                   Toggle Master View panel" << std::endl;
        std::cout << "--- Scene Switcher (v3.4 Lot O) ---" << std::endl;
        std::cout << "  dbg.scene_capture('name')           Capture zone snapshot for chord" << std::endl;
        std::cout << "  dbg.scene_apply('name')             Apply zone snapshot (t=1.0)" << std::endl;
        std::cout << "  dbg.scene_list()                    List all zone snapshots" << std::endl;
        std::cout << "--- PANIC ---" << std::endl;
        std::cout << "  dbg.panic_all()                     Reset all warps, blends, DMX, Spout, network" << std::endl;
        std::cout << "--- Plugins (v3.5 Lot A) ---" << std::endl;
        std::cout << "  dbg.plugin_scan()                   Scan user+bundled plugin dirs, returns count" << std::endl;
        std::cout << "  dbg.plugin_list()                   List installed plugin ids" << std::endl;
        std::cout << "  dbg.plugin_info(id)                 Show details of one plugin" << std::endl;
        std::cout << "  dbg.plugin_validate(path)           Validate a plugin directory on disk" << std::endl;
        std::cout << "  dbg.plugin_user_dir()               Print the user plugins directory" << std::endl;
        std::cout << "  dbg.help()                          This help" << std::endl;
    };

    // ── v3.5 Lot A: plugin commands ─────────────────────────────────────────
    dbg["plugin_scan"] = [&lua]() -> size_t {
        PluginManager::instance().scanDirectories();
        auto ids = PluginManager::instance().listPlugins();
        std::cout << "[dbg] plugin_scan: " << ids.size() << " plugin(s) discovered" << std::endl;
        for (const auto& id : ids) {
            const PluginInfo* p = PluginManager::instance().getPlugin(id);
            if (p) {
                std::cout << "  - " << id << " (" << toString(p->state);
                if (!p->lastError.empty()) std::cout << ": " << p->lastError;
                std::cout << ")" << std::endl;
            }
        }
        return ids.size();
    };
    dbg["plugin_list"] = [&lua]() -> sol::table {
        sol::table out = lua.create_table();
        const auto ids = PluginManager::instance().listPlugins();
        int i = 1;
        for (const auto& id : ids) out[i++] = id;
        return out;
    };
    dbg["plugin_info"] = [&lua](const std::string& id) -> sol::object {
        const PluginInfo* p = PluginManager::instance().getPlugin(id);
        if (!p) {
            std::cout << "[dbg] plugin_info: unknown plugin '" << id << "'" << std::endl;
            return sol::nil;
        }
        std::cout << "  id            : " << p->id << std::endl;
        std::cout << "  name          : " << p->manifest.name << std::endl;
        std::cout << "  version       : " << p->manifest.version << std::endl;
        std::cout << "  bbfx_version  : " << p->manifest.bbfxVersion << std::endl;
        std::cout << "  author        : " << p->manifest.author.name << std::endl;
        std::cout << "  license       : " << p->manifest.license << std::endl;
        std::cout << "  category      : " << p->manifest.category << std::endl;
        std::cout << "  state         : " << toString(p->state) << std::endl;
        std::cout << "  directory     : " << p->directoryPath << std::endl;
        std::cout << "  is_builtin    : " << (p->isBuiltin ? "true" : "false") << std::endl;
        std::cout << "  resource_group: " << p->resourceGroupName << std::endl;
        if (!p->lastError.empty())
            std::cout << "  last_error    : " << p->lastError << std::endl;
        if (!p->manifest.permissions.empty()) {
            std::cout << "  permissions   :";
            for (auto pm : p->manifest.permissions) std::cout << " " << toString(pm);
            std::cout << std::endl;
        }
        sol::table t = lua.create_table();
        t["id"]           = p->id;
        t["state"]        = toString(p->state);
        t["name"]         = p->manifest.name;
        t["version"]      = p->manifest.version;
        t["is_builtin"]   = p->isBuiltin;
        return t;
    };
    dbg["plugin_validate"] = [&lua](const std::string& path) -> sol::table {
        auto r = PluginValidator::validatePath(std::filesystem::path(path));
        sol::table t = lua.create_table();
        t["ok"] = r.ok;
        sol::table errs = lua.create_table();
        int i = 1;
        for (const auto& e : r.errors) errs[i++] = e;
        t["errors"] = errs;
        if (!r.ok) {
            std::cout << "[dbg] plugin_validate: INVALID" << std::endl;
            for (const auto& e : r.errors) std::cout << "  - " << e << std::endl;
        } else {
            std::cout << "[dbg] plugin_validate: ok" << std::endl;
        }
        return t;
    };
    dbg["plugin_user_dir"] = []() -> std::string {
        auto p = PluginManager::instance().getUserPluginsDir().string();
        std::cout << "[dbg] plugin_user_dir: " << p << std::endl;
        return p;
    };

    // v3.5 Lot B: lifecycle commands
    dbg["plugin_load"] = [](const std::string& id) -> bool {
        bool ok = PluginManager::instance().load(id);
        std::cout << "[dbg] plugin_load(" << id << "): " << (ok ? "OK" : "FAIL") << std::endl;
        if (!ok) {
            const PluginInfo* p = PluginManager::instance().getPlugin(id);
            if (p && !p->lastError.empty()) std::cout << "  error: " << p->lastError << std::endl;
        }
        return ok;
    };
    dbg["plugin_enable"] = [](const std::string& id) -> bool {
        bool ok = PluginManager::instance().enable(id);
        std::cout << "[dbg] plugin_enable(" << id << "): " << (ok ? "OK" : "FAIL") << std::endl;
        if (!ok) {
            const PluginInfo* p = PluginManager::instance().getPlugin(id);
            if (p && !p->lastError.empty()) std::cout << "  error: " << p->lastError << std::endl;
        }
        return ok;
    };
    dbg["plugin_disable"] = [](const std::string& id) -> bool {
        bool ok = PluginManager::instance().disable(id);
        std::cout << "[dbg] plugin_disable(" << id << "): " << (ok ? "OK" : "FAIL") << std::endl;
        return ok;
    };
    dbg["plugin_unload"] = [](const std::string& id) -> bool {
        bool ok = PluginManager::instance().unload(id);
        std::cout << "[dbg] plugin_unload(" << id << "): " << (ok ? "OK" : "FAIL") << std::endl;
        return ok;
    };
    dbg["plugin_sandbox_violation"] = [](const std::string& id, const std::string& detail) {
        // Manual trigger, useful when iterating on the violation reporter.
        PluginManager::instance().onSandboxViolation(id, detail);
    };

    // ── v3.5 Lot E: HTTP + WebSocket debug commands ───────────────────────
    dbg["http_get_sync"] = [&lua](const std::string& url) -> sol::table {
        HttpResponse r = HttpClient::instance().getSync(url, 30);
        sol::table t = lua.create_table();
        t["status"] = r.status;
        t["bytes"]  = r.bytes;
        t["error"]  = r.error;
        t["body_preview"] = r.body.substr(0, std::min<size_t>(r.body.size(), 200));
        std::cout << "[dbg] http_get_sync " << url << " -> " << r.status;
        if (!r.error.empty()) std::cout << " (" << r.error << ")";
        std::cout << "  " << r.bytes << " bytes" << std::endl;
        return t;
    };
    dbg["http_pump"] = []() { HttpClient::instance().pumpMainThread(); };
    dbg["http_wait_idle"] = [](sol::optional<int> secs) -> bool {
        return HttpClient::instance().waitIdle(secs.value_or(30));
    };
    dbg["http_sha256"] = [](const std::string& path) -> std::string {
        auto h = HttpClient::sha256File(path);
        std::cout << "[dbg] sha256(" << path << ") = " << h << std::endl;
        return h;
    };

    // ── v3.5 Lot H: community index debug commands ────────────────────────
    dbg["community_refresh"] = [](sol::this_state ts) -> bool {
        sol::state_view lua(ts);
        bool done = false, okFinal = false;
        CommunityIndex::instance().refresh([&](bool ok) { okFinal = ok; done = true; });
        // Pump up to 15s to let the network round-trip land.
        for (int i = 0; i < 150 && !done; ++i) {
            HttpClient::instance().pumpMainThread();
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        std::cout << "[dbg] community_refresh -> "
                  << (okFinal ? "OK" : "FAIL")
                  << " (" << CommunityIndex::instance().size() << " entries)"
                  << std::endl;
        return okFinal;
    };
    dbg["community_search"] = [&lua](const std::string& q) -> sol::table {
        CommunityIndex::Filter f; f.search = q;
        auto hits = CommunityIndex::instance().filtered(f);
        sol::table t = lua.create_table();
        int i = 1;
        for (const auto* e : hits) t[i++] = e->id;
        std::cout << "[dbg] community_search '" << q << "' -> " << hits.size()
                  << " result(s)" << std::endl;
        return t;
    };
    dbg["community_load_json"] = [](const std::string& path) -> bool {
        std::ifstream f(path, std::ios::binary);
        if (!f.is_open()) {
            std::cout << "[dbg] community_load_json: cannot open " << path << std::endl;
            return false;
        }
        std::stringstream b; b << f.rdbuf();
        std::string err;
        bool ok = CommunityIndex::instance().loadFromJsonString(b.str(), err);
        std::cout << "[dbg] community_load_json: " << (ok ? "OK" : ("FAIL: " + err))
                  << " (" << CommunityIndex::instance().size() << " entries)" << std::endl;
        return ok;
    };
    dbg["community_size"] = []() -> size_t {
        return CommunityIndex::instance().size();
    };

    std::cout << "[Debugger] Installed. Type dbg.help() for commands." << std::endl;
}

} // namespace bbfx
