#include "TestHooks.h"
#include "NodeTypeRegistry.h"
#include "panels/PanelText.h"
#include "../core/Language.h"

#include "Debugger.h"
#include "PresetLoader.h"
#include "StudioApp.h"
#include "SettingsManager.h"
#include "SurfaceMap.h"
#include "AssistantHooks.h"
#include "CameraHooks.h"
#include "assistant/Channel.h"
#include "assistant/Tools.h"
#include "OpenExternal.h"
#include "StudioEngine.h"
#include "LearnBindingManager.h"
#include "ToastSystem.h"
#include "commands/CommandManager.h"
#include "commands/AutomationCommands.h"
#include "commands/EditCommands.h"
#include "commands/GraphCommands.h"
#include "dialogs/PluginInstall.h"
#include "OutputManager.h"
#include "panels/CommandPalette.h"
#include "panels/ConsolePanel.h"
#include "panels/EffectRackPanel.h"
#include "panels/GamepadPanel.h"
#include "panels/LearnPanel.h"
#include "panels/MidiActivityPanel.h"
#include "panels/NodeEditorPanel.h"
#include "panels/PerformanceModePanel.h"
#include "panels/TimelinePanel.h"
#include "panels/SetEditorPanel.h"
#include "panels/SurfaceEditorPanel.h"
#include "../fx/MeshFxNode.h"
#include "nodes/CameraNode.h"
#include "nodes/ParticleNode.h"
#include "panels/ViewportPanel.h"
#include "commands/LinkCommands.h"
#include "commands/TransformCommands.h"
#include "../audio/AudioCapture.h"
#include "../bindings/LuaJson.h"
#include "../core/MeshNormals.h"
#include "../core/Animator.h"
#include "../core/PrimitiveNodes.h"
#include "../input/InputManager.h"
#include "../midi/MidiDeviceManager.h"
#include "../midi/MidiLearnManager.h"
#include "../network/ArtnetInput.h"
#include "../network/UdpServer.h"
#include "../plugin/CommunityIndex.h"
#include "../plugin/PluginErrorLog.h"
#include "nodes/PostProcessNode.h"
#include "nodes/SceneObjectNode.h"
#include "../core/UserPaths.h"
#include "../core/Version.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <string>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

#include <OgreEntity.h>
#include <OgreParticleEmitter.h>
#include <OgreParticleSystem.h>
#include <OgreHighLevelGpuProgramManager.h>
#include <OgreImage.h>
#include <OgreMaterialManager.h>
#include <OgreMesh.h>
#include <OgreMeshManager.h>
#include <OgreSceneManager.h>
#include <OgreSubEntity.h>
#include <OgreSubMesh.h>
#include <OgreTextureManager.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>
#include <imgui.h>
#include <imgui_internal.h>
#include <nlohmann/json.hpp>
#include <sol/sol.hpp>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#else
#include <ctime>
#include <unistd.h>
#endif

namespace bbfx {

namespace {

/// Temps de calcul écoulé depuis le démarrage du PC, tous cœurs réunis, en secondes : en tout, au repos, et pour ce programme.
struct ProcessorTime { double all = 0.0, idle = 0.0, mine = 0.0; };
ProcessorTime processorTime() {
    ProcessorTime time;
#ifdef _WIN32
    const auto seconds = [](const FILETIME& t) {
        return static_cast<double>((static_cast<unsigned long long>(t.dwHighDateTime) << 32) | t.dwLowDateTime) / 1.0e7;
    };
    FILETIME idle, kernel, user, born, dead, myKernel, myUser;
    if (GetSystemTimes(&idle, &kernel, &user) && GetProcessTimes(GetCurrentProcess(), &born, &dead, &myKernel, &myUser))
        time = {seconds(kernel) + seconds(user), seconds(idle), seconds(myKernel) + seconds(myUser)};
#else
    std::string label;
    std::ifstream stat("/proc/stat");       // utilisateur, nice, système, repos, attente du disque, interruptions, volé
    double value = 0.0;
    stat >> label;
    for (int i = 0; i < 8 && stat >> value; ++i) {
        time.all += value;
        if (i == 3 || i == 4) time.idle += value;
    }
    const double perSecond = static_cast<double>(sysconf(_SC_CLK_TCK));
    timespec mine{};
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &mine);
    time = {time.all / perSecond, time.idle / perSecond, static_cast<double>(mine.tv_sec) + static_cast<double>(mine.tv_nsec) / 1.0e9};
#endif
    return time;
}

SDL_Joystick* gTestGamepad = nullptr;       ///< manette virtuelle des essais

/// Appareils MIDI d'essai : les tests branchent, débranchent, envoient et relisent ce qui sort.
struct TestMidi {
    std::vector<std::string> inputs, outputs;
    std::unordered_map<int, MidiDriver::Receive> receivers;    // ports d'entrée ouverts
    std::vector<std::string> sent;
};

class TestMidiDriver : public MidiDriver {
public:
    explicit TestMidiDriver(TestMidi& midi) : mMidi(midi) {}
    std::vector<std::string> inputs() override { return mMidi.inputs; }
    std::vector<std::string> outputs() override { return mMidi.outputs; }
    std::shared_ptr<void> openInput(int port, Receive receive) override {
        mMidi.receivers[port] = std::move(receive);
        return {&mMidi, [port](TestMidi* midi) { midi->receivers.erase(port); }};
    }
    std::shared_ptr<Output> openOutput(int port) override {
        struct Sent : Output {
            TestMidi& midi;
            std::string name;
            Sent(TestMidi& m, std::string n) : midi(m), name(std::move(n)) {}
            void send(const std::vector<uint8_t>& bytes) override {
                std::string line = name + ":";
                for (const uint8_t byte : bytes) {
                    char text[8];
                    std::snprintf(text, sizeof(text), " %02X", byte);
                    line += text;
                }
                midi.sent.push_back(line);
            }
        };
        return std::make_shared<Sent>(mMidi, mMidi.outputs.at(port));
    }

private:
    TestMidi& mMidi;
};

TestMidi sMidi;
bool sMidiTest = false;

std::string sWindowShot;    // image de la fenêtre demandée par un test

std::vector<std::string> sFrameErrors;

AnimationNode* findNode(const std::string& name) {
    auto* animator = Animator::instance();
    return animator ? animator->getRegisteredNode(name) : nullptr;
}

nlohmann::json readJson(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("cannot read " + path);
    return nlohmann::json::parse(file);
}

/// Texte JSON à l'endroit indiqué (« /graph/nodes/0/id ») ; rien s'il n'existe pas.
sol::optional<std::string> jsonAt(const nlohmann::json& document, const std::string& pointer) {
    const nlohmann::json::json_pointer at(pointer);
    if (!document.contains(at)) return sol::nullopt;
    return document.at(at).dump();
}

const char* paramTypeName(ParamType type) {
    switch (type) {
        case ParamType::FLOAT:  return "float";
        case ParamType::INT:    return "int";
        case ParamType::BOOL:   return "bool";
        case ParamType::ENUM:   return "enum";
        case ParamType::COLOR:  return "color";
        case ParamType::VEC3:   return "vec3";
        case ParamType::MESH:   return "mesh";
        case ParamType::TEXTURE: return "texture";
        case ParamType::MATERIAL: return "material";
        case ParamType::SHADER: return "shader";
        case ParamType::PARTICLE: return "particle";
        case ParamType::COMPOSITOR: return "compositor";
        case ParamType::STRING: return "string";
    }
    return "?";
}

/// Part des triangles d'un maillage dont le sens contredit les normales.
double insideOut(const Ogre::Mesh& mesh) {
    size_t total = 0, wrong = 0;
    for (const auto* sub : mesh.getSubMeshes()) {
        const auto* vertices = sub->useSharedVertices ? mesh.sharedVertexData : sub->vertexData;
        const auto* indices = sub->indexData;
        if (sub->operationType != Ogre::RenderOperation::OT_TRIANGLE_LIST || !vertices || !indices->indexBuffer) continue;
        const auto read = [&](Ogre::VertexElementSemantic what) {
            std::vector<Ogre::Vector3f> out;
            const auto* element = vertices->vertexDeclaration->findElementBySemantic(what);
            if (!element || element->getType() != Ogre::VET_FLOAT3) return out;
            const auto buffer = vertices->vertexBufferBinding->getBuffer(element->getSource());
            Ogre::HardwareBufferLockGuard lock(buffer, Ogre::HardwareBuffer::HBL_READ_ONLY);
            const auto* bytes = static_cast<const unsigned char*>(lock.pData) + vertices->vertexStart * buffer->getVertexSize() + element->getOffset();
            for (size_t i = 0; i < vertices->vertexCount; ++i, bytes += buffer->getVertexSize())
                out.emplace_back(reinterpret_cast<const float*>(bytes));
            return out;
        };
        const auto positions = read(Ogre::VES_POSITION), normals = read(Ogre::VES_NORMAL);
        if (positions.empty() || normals.empty()) continue;
        Ogre::HardwareBufferLockGuard lock(indices->indexBuffer, Ogre::HardwareBuffer::HBL_READ_ONLY);
        const bool wide = indices->indexBuffer->getType() == Ogre::HardwareIndexBuffer::IT_32BIT;
        const auto at = [&](size_t i) -> size_t {
            i += indices->indexStart;
            return wide ? static_cast<const uint32_t*>(lock.pData)[i] : static_cast<const uint16_t*>(lock.pData)[i];
        };
        for (size_t i = 0; i + 2 < indices->indexCount; i += 3) {
            const size_t a = at(i), b = at(i + 1), c = at(i + 2);
            const auto face = (positions[b] - positions[a]).crossProduct(positions[c] - positions[a]);
            if (face.squaredLength() == 0.0f) continue;
            ++total;
            if (face.dotProduct(normals[a] + normals[b] + normals[c]) < 0.0f) ++wrong;
        }
    }
    return total ? static_cast<double>(wrong) / total : 0.0;
}

} // namespace

void TestHooks::frameDrawn(int width, int height) {
    if (sWindowShot.empty()) return;
    const std::string path = std::exchange(sWindowShot, {});
    std::vector<unsigned char> pixels(static_cast<std::size_t>(width) * height * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    Ogre::Image image;
    image.loadDynamicImage(pixels.data(), width, height, 1, Ogre::PF_BYTE_RGB);
    image.flipAroundX();
    std::filesystem::create_directories(std::filesystem::path(path).parent_path());
    image.save(path);
}

void TestHooks::noteFrameError(const char* what) {
    // Une même faute revient à chaque image : quelques exemples suffisent.
    if (sFrameErrors.size() < 50) sFrameErrors.emplace_back(what);
}

/// Souris d'un essai. Redite à chaque image : ni la vraie souris, ni une autre fenêtre qui prend le focus au
/// milieu d'un glissement ne la dérangent. Sans nouvel ordre, elle rend la main après `frames` images.
static struct { float x = 0.0f, y = 0.0f; bool down = false; int frames = 0; } sMouse;

/// Un essai est en cours ; ses propres touches portent cette marque.
static bool sTesting = false;

bool TestHooks::isStray(const SDL_Event& event) {
    const bool typed = event.type >= SDL_EVENT_KEY_DOWN && event.type <= SDL_EVENT_TEXT_INPUT;
    const bool moved = event.type >= SDL_EVENT_MOUSE_MOTION && event.type <= SDL_EVENT_MOUSE_WHEEL;
    return sTesting && (typed || moved) && event.common.reserved != kFromTest;
}

void TestHooks::beforeInterface() {
    if (sMouse.frames <= 0) return;
    --sMouse.frames;
    auto& io = ImGui::GetIO();
    // Un double-clic d'essai se compte en images : sur un PC chargé, deux images durent plus que son délai.
    constexpr float kDoubleClick = 0.3f;
    io.MouseDoubleClickTime = sMouse.frames > 0 ? std::max(kDoubleClick, io.DeltaTime * 4.0f) : kDoubleClick;
    io.AddFocusEvent(true);
    io.AddMousePosEvent(sMouse.x, sMouse.y);
    io.AddMouseButtonEvent(0, sMouse.down);
}

void TestHooks::runFrame(sol::state& lua) {
    sol::object step = lua["dbg"]["_each_frame"];
    sTesting = step.is<sol::protected_function>();
    if (!step.is<sol::protected_function>()) return;
    auto result = step.as<sol::protected_function>()();
    if (!result.valid()) {
        sol::error err = result;
        std::cerr << "[test] " << err.what() << std::endl;
        lua["dbg"]["_each_frame"] = sol::lua_nil;
        noteFrameError(err.what());
    }
}

void TestHooks::install(sol::state& lua, StudioApp* app) {
    AnimationNode::sOnUpdateError = &TestHooks::noteFrameError;
    sol::table dbg = lua["dbg"];

    // ── Déroulement ────────────────────────────────────────────────────
    dbg["each_frame"] = [&lua](sol::object step) { lua["dbg"]["_each_frame"] = step; };
    dbg["quit"] = [app](int code) { if (app) app->requestQuit(code); };
    dbg["expect_verdict"] = [app] { if (app) app->setExitCode(2); };   // arrêt prématuré = échec
    dbg["frame_errors"] = [] { return sol::as_table(sFrameErrors); };
    /// Oublie les erreurs que l'essai vient de provoquer exprès, reconnues à leur texte.
    dbg["forget_errors"] = [](const std::string& text) {
        return static_cast<int>(std::erase_if(sFrameErrors, [&](const std::string& e) { return e.find(text) != std::string::npos; }));
    };
    dbg["version"] = [] { return std::string(BBFX_VERSION_STRING); };
    dbg["user_dir_overridden"] = [] { return UserPaths::isOverridden(); };

    // ── Graphe ─────────────────────────────────────────────────────────
    // Liste des incohérences entre les nœuds inscrits et le graphe (vide si tout va bien).
    dbg["check_graph"] = [] {
        auto* animator = Animator::instance();
        return sol::as_table(animator ? animator->findInconsistencies() : std::vector<std::string>{});
    };
    // Liens « nœud.port -> nœud.port ».
    dbg["graph_links"] = [] {
        std::vector<std::string> links;
        if (auto* animator = Animator::instance())
            for (const auto& lk : animator->getLinks())
                links.push_back(lk.fromNode + "." + lk.fromPort + " -> " + lk.toNode + "." + lk.toPort);
        return sol::as_table(links);
    };
    dbg["node_type"] = [](const std::string& name) -> std::string {
        auto* node = findNode(name);
        return node ? node->getTypeName() : std::string();
    };
    // Valeur d'un paramètre, dans son type ; nil s'il n'existe pas.
    dbg["get_param"] = [&lua](const std::string& name, const std::string& param) -> sol::object {
        auto* node = findNode(name);
        const auto* def = node && node->getParamSpec() ? node->getParamSpec()->getParam(param) : nullptr;
        if (!def) return sol::lua_nil;
        switch (def->type) {
            case ParamType::FLOAT: return sol::make_object(lua, def->floatVal);
            case ParamType::INT:   return sol::make_object(lua, def->intVal);
            case ParamType::BOOL:  return sol::make_object(lua, def->boolVal);
            default:               return sol::make_object(lua, def->stringVal);
        }
    };
    // Description des réglages d'un nœud : { {name, type, value, min, max, choices, read_only}, … }.
    dbg["param_defs"] = [&lua](const std::string& name) -> sol::object {
        auto* node = findNode(name);
        if (!node) return sol::lua_nil;
        sol::table out = lua.create_table();
        if (!node->getParamSpec()) return out;
        const auto values = node->getParamSpec()->toJson();
        for (const auto& p : node->getParamSpec()->getParams()) {
            sol::table d = lua.create_table();
            d["name"] = p.name;
            d["type"] = paramTypeName(p.type);
            d["value"] = values.contains(p.name) ? values[p.name].dump() : "";
            d["min"] = p.minVal;
            d["max"] = p.maxVal;
            d["choices"] = sol::as_table(p.choices);
            d["read_only"] = p.readOnly;
            out.add(d);
        }
        return out;
    };
    // Règle un paramètre depuis sa forme JSON (« 0.5 », « "texte" », « [1,0,0] »).
    dbg["set_param_json"] = [](const std::string& name, const std::string& param, const std::string& value) {
        auto* node = findNode(name);
        if (!node || !node->getParamSpec()) return false;
        node->getParamSpec()->fromJson(nlohmann::json{{param, nlohmann::json::parse(value)}});
        return true;
    };
    // État complet d'un nœud, tel qu'un projet doit le rendre.
    dbg["node_state"] = [&lua](const std::string& name) -> sol::object {
        auto* node = findNode(name);
        if (!node) return sol::lua_nil;
        sol::table out = lua.create_table(), inputs = lua.create_table(), outputs = lua.create_table(),
                   params = lua.create_table();
        for (const auto& [port, p] : node->getInputs()) inputs[port] = p->getValue();
        for (const auto& [port, p] : node->getOutputs()) outputs[port] = true;
        if (node->getParamSpec()) {
            const auto values = node->getParamSpec()->toJson();
            for (const auto& p : node->getParamSpec()->getParams())
                if ((!p.readOnly || p.creationOnly) && values.contains(p.name)) params[p.name] = values[p.name].dump();
        }
        out["type"] = node->getTypeName();
        out["enabled"] = node->isEnabled();
        out["inputs"] = inputs;
        out["outputs"] = outputs;
        out["params"] = params;
        return out;
    };
    // Place d'un objet dans son décor, telle que l'image la montre : une fois composée avec celle de son porteur.
    dbg["shown_place"] = [&lua](const std::string& name) -> std::optional<sol::table> {
        const auto* object = dynamic_cast<const SceneObjectNode*>(findNode(name));
        if (!object || !object->getSceneNode()) return std::nullopt;
        const auto at = object->getSceneNode()->_getDerivedPosition(), size = object->getSceneNode()->_getDerivedScale();
        const auto ahead = object->getSceneNode()->_getDerivedOrientation() * Ogre::Vector3::UNIT_Z;
        const auto up = object->getSceneNode()->_getDerivedOrientation() * Ogre::Vector3::UNIT_Y;
        return lua.create_table_with("x", at.x, "y", at.y, "z", at.z, "size", size.x, "size_y", size.y, "ahead_x", ahead.x, "ahead_y", ahead.y, "up_x", up.x, "up_y", up.y,
                                     "visible", object->getEntity() && object->getEntity()->getVisible());
    };
    // Active ou désactive par la commande du bouton de l'éditeur.
    // Un réglage changé dans l'Inspecteur, donc annulable.
    dbg["ui_set"] = [](const std::string& node, const std::string& port, float value) {
        auto* input = findInput({node, port});
        if (!input) return false;
        CommandManager::instance().execute(std::make_unique<EditPortValueCommand>(node, port, input->getValue(), value));
        return true;
    };
    // Une entrée poussée en direct, comme par un contrôleur : ce n'est pas une modification du projet.
    dbg["live_set"] = [](const std::string& node, const std::string& port, float value) {
        auto* input = findInput({node, port});
        if (input) input->setValue(value);
        return input != nullptr;
    };
    dbg["has_input"] = [](const std::string& node, const std::string& port) { return findInput({node, port}) != nullptr; };
    dbg["ui_enable"] = [](const std::string& name, bool enabled) {
        auto* node = findNode(name);
        if (node && node->isEnabled() != enabled)
            CommandManager::instance().execute(std::make_unique<SetEnabledCommand>(name, !enabled, enabled));
    };
    // Entrées qui ne portent pas de valeur mais un lien vers un nœud.
    dbg["entity_inputs"] = [](const std::string& name) {
        std::vector<std::string> ports;
        if (auto* node = findNode(name))
            for (const auto& [port, p] : node->getInputs()) if (p->isMultiLink()) ports.push_back(port);
        return sol::as_table(ports);
    };
    dbg["node_error"] = [](const std::string& name) -> std::string {
        auto* node = findNode(name);
        return node ? node->getErrorText() : std::string("no such node");
    };

    // ── Contenus livrés ────────────────────────────────────────────────
    dbg["open_template"] = [app](const std::string& name) { if (app) app->openTemplate(name); };
    dbg["open_demo"] = [app](const std::string& name) { if (app) app->openDemo(name); };
    // Noms, sans leur fin, des fichiers d'un dossier qui se terminent par `suffix`.
    dbg["list_files"] = [](const std::string& folder, const std::string& suffix) {
        std::vector<std::string> names;
        std::error_code ec;
        for (const auto& entry : std::filesystem::directory_iterator(folder, ec)) {
            const std::string file = entry.path().filename().string();
            if (file.size() > suffix.size() && file.ends_with(suffix)) names.push_back(file.substr(0, file.size() - suffix.size()));
        }
        std::sort(names.begin(), names.end());
        return sol::as_table(names);
    };
    // Résumé de l'image de la scène : `busy` = part des pixels qui se détachent de la couleur
    // la plus répandue, `mean` = luminosité moyenne, `colors` = teintes occupant plus de 1/500 de l'image, `thumb` = vignette 16×9 (RVB, 0 à 255).
    // Ce que le programme garde en mémoire : octets privés, et ressources graphiques par genre.
    dbg["resources"] = [&lua]() {
        sol::table out = lua.create_table();
#ifdef _WIN32
        PROCESS_MEMORY_COUNTERS_EX memory{};
        GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&memory), sizeof(memory));
        out["private_mb"] = memory.PrivateUsage / 1048576.0;
#else
        // Ce que BBFx a demandé pour lui, en mémoire ou mis de côté par le système.
        double kept = 0;
        std::ifstream status("/proc/self/status");
        for (std::string line; std::getline(status, line);)
            if (line.rfind("RssAnon:", 0) == 0 || line.rfind("VmSwap:", 0) == 0) kept += std::stod(line.substr(line.find(':') + 1));
        out["private_mb"] = kept / 1024.0;
#endif
        const auto count = [&](const char* kind, Ogre::ResourceManager& manager) {
            sol::table names = lua.create_table();
            for (auto it = manager.getResourceIterator(); it.hasMoreElements();) {
                const auto resource = it.getNext();
                names[resource->getName()] = resource->isLoaded();
            }
            out[kind] = names;
        };
        count("textures", Ogre::TextureManager::getSingleton());
        count("materials", Ogre::MaterialManager::getSingleton());
        count("meshes", Ogre::MeshManager::getSingleton());
        count("programs", Ogre::HighLevelGpuProgramManager::getSingleton());
        int movables = 0;
        auto* scene = Engine::instance()->getSceneManager();
        for (const char* type : {"Entity", "Light", "ParticleSystem", "BillboardSet", "ManualObject"})
            for (const auto& object : scene->getMovableObjects(type)) { (void)object; ++movables; }
        out["movables"] = movables;
        return out;
    };
    // Nombre de shaders créés depuis le lancement : il ne doit pas monter quand seule une valeur change.
    dbg["programs_created"] = []() {
        auto& programs = Ogre::HighLevelGpuProgramManager::getSingleton();
        const auto probe = programs.createProgram("bbfx/count", Ogre::RGN_DEFAULT, "glsl", Ogre::GPT_VERTEX_PROGRAM);
        static int asked = 0;
        const auto handle = static_cast<int>(probe->getHandle());
        programs.remove(probe);
        return handle - ++asked;
    };
    // Images absentes des matières montrées : OGRE y met son damier jaune et noir.
    dbg["blank_pictures"] = [] {
        std::set<std::string> blank;
        for (const auto& [name, scene] : Ogre::Root::getSingleton().getSceneManagers())
            for (const auto& [id, movable] : scene->getMovableObjects("Entity")) {
                const auto* entity = static_cast<Ogre::Entity*>(movable);
                if (!entity->isInScene() || !entity->isVisible()) continue;
                for (const auto* part : entity->getSubEntities())
                    if (const auto& material = part->getMaterial(); material && material->getNumTechniques() > 0)
                        for (const auto* pass : material->getTechnique(0)->getPasses())
                            for (const auto* unit : pass->getTextureUnitStates())
                                if (unit->getContentType() == Ogre::TextureUnitState::CONTENT_NAMED && (unit->getTextureName().empty() || unit->isTextureLoadFailing()))
                                    blank.insert(material->getName());
            }
        return sol::as_table(std::vector<std::string>(blank.begin(), blank.end()));
    };
    dbg["object_material"] = [](const std::string& name) -> std::string {
        auto* node = dynamic_cast<SceneObjectNode*>(Animator::instance()->getRegisteredNode(name));
        return node && node->getEntity() ? node->getEntity()->getSubEntity(0)->getMaterialName() : std::string();
    };
    // Accord des normales d'un modèle avec sa surface : 1 quand la lumière y tombe juste.
    dbg["mesh_normals"] = [](const std::string& name) -> sol::optional<float> {
        const auto mesh = Ogre::MeshManager::getSingleton().getByName(name, Ogre::RGN_AUTODETECT);
        return mesh && mesh->isLoaded() ? sol::optional<float>(MeshNormals::agreement(*mesh)) : sol::nullopt;
    };
    // Écart moyen, point par point, avec l'image de l'appel précédent (0 à 255).
    dbg["image_change"] = [app]() {
        static std::vector<unsigned char> last;
        int width = 0, height = 0;
        auto pixels = app->getEngine()->readFrame(width, height);
        double sum = 0.0;
        const bool comparable = !pixels.empty() && pixels.size() == last.size();
        for (std::size_t i = 0; comparable && i < pixels.size(); ++i) sum += std::abs(int(pixels[i]) - int(last[i]));
        last = std::move(pixels);
        return comparable ? sum / static_cast<double>(last.size()) : 255.0;
    };
    // Couleurs exactes de l'image, ou d'un fichier d'image, à ces places : { { x, y }, … } de 0 à 1, depuis le haut à gauche.
    // Rend { { r, g, b }, … } puis la largeur et la hauteur.
    dbg["pixels"] = [&lua, app](const sol::table& places, sol::optional<std::string> file) {
        int width = 0, height = 0;
        std::vector<unsigned char> pixels;
        if (file) {
            std::ifstream stream(*file, std::ios::binary);
            if (!stream) throw std::runtime_error("cannot open '" + *file + "'");
            Ogre::DataStreamPtr data(new Ogre::FileStreamDataStream(&stream, false));
            Ogre::Image image;
            image.load(data, "png");
            width = static_cast<int>(image.getWidth());
            height = static_cast<int>(image.getHeight());
            pixels.resize(static_cast<std::size_t>(width) * height * 3);
            Ogre::PixelUtil::bulkPixelConversion(image.getPixelBox(), Ogre::PixelBox(width, height, 1, Ogre::PF_BYTE_RGB, pixels.data()));
        } else pixels = app->getEngine()->readFrame(width, height);
        sol::table out = lua.create_table();
        for (std::size_t i = 1; !pixels.empty() && i <= places.size(); ++i) {
            const sol::table place = places[i];
            const auto x = static_cast<std::size_t>(std::clamp(place.get<float>(1) * static_cast<float>(width), 0.0f, static_cast<float>(width - 1)));
            const auto y = static_cast<std::size_t>(std::clamp(place.get<float>(2) * static_cast<float>(height), 0.0f, static_cast<float>(height - 1)));
            const auto* at = &pixels[(y * static_cast<std::size_t>(width) + x) * 3];
            out.add(lua.create_table_with(1, int(at[0]), 2, int(at[1]), 3, int(at[2])));
        }
        return std::make_tuple(out, width, height);
    };
    dbg["image_stats"] = [&lua, app]() -> sol::object {
        int width = 0, height = 0;
        const auto pixels = app && app->getEngine() ? app->getEngine()->readFrame(width, height)
                                                    : std::vector<unsigned char>{};
        if (pixels.empty()) return sol::lua_nil;
        std::unordered_map<unsigned, size_t> colors;
        double sum = 0.0;
        for (size_t i = 0; i < pixels.size(); i += 3) {
            ++colors[(pixels[i] / 8u << 10) | (pixels[i + 1] / 8u << 5) | pixels[i + 2] / 8u];
            sum += (pixels[i] + pixels[i + 1] + pixels[i + 2]) / 3.0;
        }
        size_t most = 0;
        const size_t total = pixels.size() / 3;
        int shown = 0;
        for (const auto& [color, count] : colors) {
            most = std::max(most, count);
            if (count * 500 > total) ++shown;
        }
        constexpr int columns = 16, rows = 9;
        std::vector<int> thumb;
        for (int row = 0; row < rows; ++row)
            for (int column = 0; column < columns; ++column) {
                size_t acc[3] = {}, n = 0;
                for (int y = row * height / rows; y < (row + 1) * height / rows; ++y)
                    for (int x = column * width / columns; x < (column + 1) * width / columns; ++x, ++n)
                        for (int c = 0; c < 3; ++c) acc[c] += pixels[(static_cast<size_t>(y) * width + x) * 3 + c];
                for (const size_t value : acc) thumb.push_back(n ? static_cast<int>(value / n) : 0);
            }
        // Une trame ou un grain : l'écart de chaque point avec ses voisins de gauche et de droite. Un dégradé n'en a pas.
        double grain = 0.0;
        const auto light = [&](size_t i) { return pixels[i * 3] + pixels[i * 3 + 1] + pixels[i * 3 + 2]; };
        for (size_t i = 2; i + 2 < total; ++i) grain += std::abs(2 * light(i) - light(i - 2) - light(i + 2)) / 6.0;
        return sol::make_object(lua, lua.create_table_with(
            "width", width, "height", height, "busy", double(total - most) / double(total),
            "mean", sum / double(total), "colors", shown, "grain", grain / double(total), "thumb", sol::as_table(thumb)));
    };

    dbg["update_count"] = [](const std::string& name) -> double {
        auto* animator = Animator::instance();
        auto* node = animator ? animator->getRegisteredNode(name) : nullptr;
        return node ? static_cast<double>(node->getUpdateCount()) : -1.0;
    };

#ifdef NDEBUG
    dbg["debug_build"] = false;
#else
    dbg["debug_build"] = true;
#endif
    dbg["graph_order"] = []() {
        auto* animator = Animator::instance();
        return sol::as_table(animator ? animator->getOrder() : std::vector<std::string>{});
    };
    dbg["graph_builds"] = []() { return static_cast<double>(Animator::instance()->getOrderBuilds()); };
    dbg["graph_ms"] = []() { return Animator::instance()->getLastPassMs(); };

    // ── Presets ────────────────────────────────────────────────────────
    dbg["load_preset"] = [](const std::string& name) { return Debugger::queuePreset(name); };
    dbg["unload_preset"] = [](int id) { Debugger::queuePresetUnload(id); };
    dbg["preset_info"] = [&lua](int id) -> sol::object {
        const auto* inst = PresetLoader::find(id);
        if (!inst) return sol::lua_nil;
        static const char* const names[] = {"pending", "loaded", "failed"};
        return sol::make_object(lua, lua.create_table_with(
            "state", names[static_cast<int>(inst->state)], "prefix", inst->prefix,
            "primary", inst->primary, "nodes", sol::as_table(inst->nodes),
            "problems", sol::as_table(inst->problems)));
    };

    // ── Projet ─────────────────────────────────────────────────────────
    dbg["project_path"] = [app] { return app->getProjectPath(); };
    dbg["project_modified"] = [app] { return app->isModified(); };
    dbg["window_title"] = [app] { return std::string(SDL_GetWindowTitle(app->getEngine()->getSDLWindow())); };
    dbg["load_problems"] = [app] { return sol::as_table(app->loadProblems()); };
    dbg["toast_clear"] = [] { ToastSystem::instance().clear(); };
    dbg["toast_showing"] = [](const std::string& text) { return ToastSystem::instance().isShowing(text); };
    // Geste de l'utilisateur, par le même chemin que le menu.
    dbg["request"] = [app](const std::string& gesture, sol::optional<std::string> what) {
        const std::string target = what.value_or("");
        if (gesture == "new") app->requestNew();
        else if (gesture == "open") app->requestOpen(target);
        else if (gesture == "demo") app->requestDemo(target);
        else if (gesture == "template") app->requestTemplate(target);
        else if (gesture == "exit") app->requestExit();
        else throw std::runtime_error("unknown gesture '" + gesture + "'");
    };
    dbg["modified_by"] = [app] { return app->modifiedBy(); };
    dbg["document_text"] = [app] { return app->documentText().first; };
    dbg["zone_output"] = [app](int zone) {
        const auto* found = app->getSurfaceMap()->getZone(zone);
        return found ? found->outputSlotId : -2;
    };
    dbg["asking_to_leave"] = [app] { return app->isAskingToLeave(); };
    dbg["answer_leave"] = [app](const std::string& answer) {
        app->answerLeave(answer == "save" ? StudioApp::LeaveAnswer::Save
                       : answer == "discard" ? StudioApp::LeaveAnswer::Discard : StudioApp::LeaveAnswer::Cancel);
    };
    dbg["choose_file"] = [app](const std::string& path) { app->setNextFileChoice(path); };
    dbg["file_dialogs"] = [app] { return app->fileDialogCount(); };
    dbg["autosave"] = [app] { app->autoSaveNow(); };
    dbg["own_session"] = [app](bool own) { app->ownSession(own); };
    dbg["recoverable"] = [app] { return app->recoverableFile(); };
    dbg["held_code"] = [app] {
        std::vector<std::string> names;
        for (const auto* node : app->heldCode()) names.push_back(node->getName());
        return sol::as_table(names);
    };
    dbg["asking_about_code"] = [app] { return app->isAskingAboutCode(); };
    dbg["allow_code"] = [app] { app->allowCode(); };
    dbg["write_code"] = [](const std::string& name, const std::string& source, sol::this_state lua) {     // « Apply » de l'Inspecteur
        auto* node = dynamic_cast<LuaAnimationNode*>(Animator::instance()->getRegisteredNode(name));
        return node && node->setSource(lua, source);
    };
    dbg["install_refusal"] = [](const std::string& url, const std::string& sha256) {
        CommunityIndexEntry entry;
        entry.downloadUrl = url;
        entry.sha256 = sha256;
        return PluginInstall::refusal(entry);
    };
    // Un arrêt brutal, dans un Studio d'essai lancé pour cela.
    // Les deux façons de tomber : une adresse interdite, une vérification qui échoue.
    dbg["fault"] = [](const std::string& kind) {
        if (kind == "abort") std::abort();
        *static_cast<volatile int*>(nullptr) = 1;
    };
    // Une erreur au milieu du dessin de l'interface, une fenêtre ouverte.
    dbg["break_frame"] = [] {
        ImGuiContextHook hook;
        hook.Type = ImGuiContextHookType_NewFramePost;
        hook.Callback = [](ImGuiContext* context, ImGuiContextHook* self) {
            ImGui::RemoveContextHook(context, self->HookId);
            ImGui::Begin("##broken");
            ImGui::BeginChild("##inside");
            throw std::runtime_error("broken on purpose");
        };
        ImGui::AddContextHook(ImGui::GetCurrentContext(), &hook);
    };
    dbg["recover"] = [app] { app->recover(); };
    dbg["is_running"] = [app] { return app->isRunning(); };
    // Renomme un nœud comme l'inspecteur.
    dbg["rename"] = [](const std::string& from, const std::string& to) {
        CommandManager::instance().execute(std::make_unique<RenameNodeCommand>(from, to));
    };
    dbg["keep_running"] = [app] { app->keepRunning(); };
    dbg["selected"] = [app] { return app->getNodeEditorPanel()->getSelectedNodeName(); };
    dbg["selection"] = [app] {
        const auto& names = app->getNodeEditorPanel()->getSelectedNodeNames();
        return sol::as_table(std::vector<std::string>(names.begin(), names.end()));
    };
    // Lecture et modification d'un fichier de projet, et état en mémoire dans la même forme.
    dbg["json_get"] = [](const std::string& path, const std::string& pointer) { return jsonAt(readJson(path), pointer); };
    dbg["json_set"] = [](const std::string& path, const std::string& pointer, const std::string& value) {
        auto document = readJson(path);
        document[nlohmann::json::json_pointer(pointer)] = nlohmann::json::parse(value);
        std::ofstream(path, std::ios::binary) << document.dump(2);
    };
    dbg["state_json"] = [app](const std::string& pointer) { return jsonAt(app->documentState(), pointer); };
    // ── Export et réglages ─────────────────────────────────────────────
    dbg["export_start"] = [app](const std::string& folder, int width, int height, int fps, int seconds) {
        const auto* time = RootTimeNode::instance();
        const double from = time->getExactBeat();
        return app->getExporter().start(*app->getEngine(), {folder, false, width, height, fps, from, from + seconds * time->getBPM() / 60.0});
    };
    // Export d'une partie en battements : { target, width, height, fps, from, to, loop }. Une fin en .mp4 fait une vidéo.
    dbg["export_part"] = [app](const sol::table& t) {
        const std::string target = t["target"];
        ShowExporter::Job job{target, target.ends_with(".mp4"), t.get_or("width", 320), t.get_or("height", 180),
            t.get_or("fps", 30), t.get_or("from", 0.0), t.get_or("to", 16.0), t.get_or("loop", false)};
        if (const sol::optional<std::string> take = t["take"]) job.take = std::make_shared<const Take>(Take::read(*take));
        return app->getExporter().start(*app->getEngine(), job);
    };
    // Rejoue depuis un battement comme un export : pas fixe de 1/30 s, horloges des effets remises à zéro. Deux passages
    // identiques donnent la même image. Sans battement : retour au direct.
    dbg["replay"] = [app](sol::optional<double> beat, sol::optional<int> perSecond) {
        auto& engine = *app->getEngine();
        if (beat) {
            engine.setOfflineMode(std::clamp(perSecond.value_or(30), 1, 240));
            auto* time = RootTimeNode::instance();
            time->startAt(*beat);
            engine.startEffects(time->getTotalTime());
        } else engine.setOnlineMode();
        app->getTimelinePanel()->setPaused(!beat);
    };
    dbg["export_total"] = [app] { return app->getExporter().getTotal(); };
    dbg["ffmpeg"] = [] { return VideoEncoder::findFFmpeg(); };
    dbg["export_stop"] = [app] { app->getExporter().stop(*app->getEngine()); };
    dbg["exporting"] = [app] { return app->getExporter().isExporting(); };
    dbg["export_frames"] = [app] { return app->getExporter().getFrameCount(); };
    dbg["export_error"] = [app] { return app->getExporter().getError(); };
    dbg["render_size"] = [app] {
        return std::make_tuple(app->getEngine()->getRenderWidth(), app->getEngine()->getRenderHeight());
    };
    // Choix de l'Output Manager : « auto », « window », « 720p »… Rend le choix en place.
    dbg["picture_size"] = [](sol::optional<std::string> name) {
        auto settings = SettingsManager::instance().get();
        if (name) {
            if (*name != PictureSize::choice(*name).name) throw std::runtime_error("unknown picture size '" + *name + "'");
            settings.pictureSize = *name;
            SettingsManager::instance().set(settings);
        }
        return settings.pictureSize;
    };
    // Sorties qui agrandissent l'image : { { id, picture = { w, h }, output = { w, h } } }
    dbg["soft_outputs"] = [app, &lua] {
        sol::table list = lua.create_table();
        for (const auto& soft : app->getEngine()->getOutputManager()->softOutputs())
            list.add(lua.create_table_with("id", soft.id, "picture", lua.create_table_with(1, soft.picture.width, 2, soft.picture.height),
                                           "output", lua.create_table_with(1, soft.output.width, 2, soft.output.height)));
        return list;
    };
    // Langue de l'interface. Sans nom, rend celle en place ; avec un nom, y passe.
    dbg["language"] = [](sol::optional<std::string> code) {
        auto& language = Language::instance();
        if (code && !language.use(*code)) throw std::runtime_error("no language '" + *code + "'");
        return language.code();
    };
    dbg["languages"] = [] {
        std::vector<std::string> names;
        for (const auto& c : Language::instance().choices()) names.push_back(c.code + " " + c.name);
        return sol::as_table(names);
    };
    // Ce que choisirait un système qui demande ces langues, dans l'ordre : dbg.language_for("de-DE,fr-FR").
    dbg["language_for"] = [](const std::string& wanted) {
        std::vector<std::string> list;
        std::stringstream in(wanted);
        for (std::string one; std::getline(in, one, ',');) list.push_back(one);
        return Language::instance().pick(list);
    };
    dbg["language_folder"] = [](const std::string& folder) { Language::instance().find(folder); };
    dbg["tr"] = [](const std::string& english) { return tr(english); };
    dbg["tr_label"] = [](const std::string& english) { return trLabel(english); };
    dbg["tr_keys"] = [](const std::string& keys) { return std::string(trKeys(keys.c_str())); };
    // Un libellé traduit garde-t-il son identité ?
    dbg["same_id"] = [](const std::string& english) {
        return ImHashStr(english.c_str()) == ImHashStr(trLabel(english).c_str()) && ImHashStr(english.c_str()) == ImHashStr(trLabel(english.c_str()));
    };
    // Nom affiché d'une sorte de nœud, d'une entrée, d'un choix ; et ce que trouve la recherche d'un nœud.
    dbg["node_name"] = [](const std::string& type) { return Language::instance().nodeName(type); };
    dbg["port_name"] = [](const std::string& type, const std::string& port) { return Language::instance().portName(type, port); };
    dbg["choice_name"] = [](const std::string& type, const std::string& value) { return Language::instance().choiceName(type, value); };
    dbg["port_help"] = [](const std::string& type, const std::string& port) { return Language::instance().portHelp(type, port, ""); };
    dbg["find_types"] = [](const std::string& text) {
        std::vector<std::string> found;
        for (const auto& [category, types] : NodeTypeRegistry::instance().getByCategory())
            for (const auto* one : types) if (containsText(Language::instance().searchable({one->typeName}), text)) found.push_back(one->typeName);
        return sol::as_table(found);
    };
    // Textes affichés sans traduction : `true` commence le relevé, sans argument le rend.
    dbg["untranslated"] = [](const sol::optional<bool>& watch) {
        auto& language = Language::instance();
        const auto found = language.missing();
        if (watch) language.watchMissing(*watch);
        return sol::as_table(found);
    };
    // Caractères d'un texte absents de la police.
    dbg["missing_glyphs"] = [](const std::string& text) {
        std::string missing;
        ImFontBaked* font = ImGui::GetIO().Fonts->Fonts.front()->GetFontBaked(14.0f);
        for (const char* c = text.c_str(); *c;) {
            unsigned int code = 0;
            const int size = ImTextCharFromUtf8(&code, c, nullptr);
            if (code >= 32 && !font->FindGlyphNoFallback(static_cast<ImWchar>(code))) missing.append(c, size);
            c += size;
        }
        return missing;
    };
    dbg["user_folder"] = [](const std::string& name) { return UserPaths::documentsDir(name).generic_string(); };
    dbg["setting"] = [app](const std::string& name, float value) {
        auto settings = SettingsManager::instance().get();
        if (name == "viewportScale") settings.viewportScale = value;
        else if (name == "fontSize") settings.fontSize = static_cast<int>(value);
        else if (name == "communityCacheTTL") settings.communityCacheTTL = static_cast<int>(value);
        else if (name == "defaultBPM") settings.defaultBPM = value;
        else if (name == "adaptiveScale") settings.adaptiveScale = value > 0.5f;
        else throw std::runtime_error("unknown setting '" + name + "'");
        SettingsManager::instance().set(settings);
        app->applySettings();
    };
    dbg["crash"] = [] { std::cout.flush(); std::_Exit(3); };   // arrêt brutal, rien n'est rangé

    // ── Événements ─────────────────────────────────────────────────────
    const auto window = [app] { return SDL_GetWindowID(app->getEngine()->getSDLWindow()); };
    // Touche appuyée puis relâchée, comme au clavier : dbg.press("S", "ctrl"), dbg.press("Escape").
    // Le troisième argument donne sa place quand le clavier la nomme autrement : en AZERTY, la
    // touche 1 est dbg.press("&", "", "1").
    dbg["press"] = [window](const std::string& key, sol::optional<std::string> modifiers, sol::optional<std::string> place) {
        const std::string mods = modifiers.value_or("");
        SDL_Event e{};
        e.common.reserved = kFromTest;
        e.key.windowID = window();
        e.key.key = SDL_GetKeyFromName(key.c_str());
        e.key.scancode = place ? SDL_GetScancodeFromName(place->c_str()) : SDL_GetScancodeFromKey(e.key.key, nullptr);
        if (mods.find("ctrl") != std::string::npos) e.key.mod |= SDL_KMOD_LCTRL;
        if (mods.find("shift") != std::string::npos) e.key.mod |= SDL_KMOD_LSHIFT;
        if (mods.find("alt") != std::string::npos) e.key.mod |= SDL_KMOD_LALT;
        e.type = SDL_EVENT_KEY_DOWN;
        e.key.down = true;
        SDL_PushEvent(&e);
        e.type = SDL_EVENT_KEY_UP;
        e.key.down = false;
        SDL_PushEvent(&e);
        return e.key.key != SDLK_UNKNOWN;
    };
    // Tient une touche, ou la lâche.
    dbg["hold_key"] = [window](const std::string& key, bool down) {
        SDL_Event e{};
        e.common.reserved = kFromTest;
        e.key.windowID = window();
        e.key.key = SDL_GetKeyFromName(key.c_str());
        e.key.scancode = SDL_GetScancodeFromKey(e.key.key, nullptr);
        e.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
        e.key.down = down;
        SDL_PushEvent(&e);
    };
    // Donne le clavier à un panneau, comme un clic dans son titre.
    dbg["focus_panel"] = [](const std::string& name) {
        auto* panel = ImGui::FindWindowByName(name.c_str());
        if (panel) ImGui::FocusWindow(panel);
        return panel != nullptr;
    };
    dbg["panel_rect"] = [](const std::string& name) {      // x, y, largeur, hauteur dans la fenêtre
        const auto* panel = ImGui::FindWindowByName(name.c_str());
        return panel ? std::make_tuple(panel->Pos.x, panel->Pos.y, panel->Size.x, panel->Size.y) : std::make_tuple(0.0f, 0.0f, 0.0f, 0.0f);
    };
    dbg["show_panel"] = [app](const std::string& name, bool on) { return app->showPanel(name, on); };
    dbg["panels"] = [app] {
        std::vector<std::string> names;
        for (const auto& [name, shown] : app->panelSwitches()) names.push_back(name);
        return sol::as_table(names);
    };
    dbg["panel_visible"] = [](const std::string& name) {
        const auto* panel = ImGui::FindWindowByName(name.c_str());
        return panel != nullptr && panel->WasActive;
    };
    // Ce qu'un raccourci peut changer, hors du graphe.
    dbg["ui_state"] = [app](sol::this_state lua) {
        sol::table out(lua, sol::create);
        const auto& timeline = app->getTimelinePanel()->getAutomation();
        auto* view = app->getViewportPanel();
        out["typing"] = ImGui::GetIO().WantTextInput;
        out["cues"] = timeline.cueMarkers.size();
        out["loop"] = timeline.loopRegion.active;
        out["tool"] = static_cast<int>(view->getToolbar().getTool());
        out["gizmo_target"] = view->getGizmo()->hasTarget();
        out["gizmo_keyboard"] = view->getGizmo()->isInKeyboardMode();
        out["trigger_page"] = app->getPerformanceModePanel()->getCurrentTriggerPage();
        out["midi_learn"] = MidiLearnManager::instance().isLearning();
        out["groups"] = app->getNodeEditorPanel()->annotationsToJson()["groups"].size();
        const auto eye = view->getCameraPosition();
        out["eye_x"] = eye.x; out["eye_y"] = eye.y; out["eye_z"] = eye.z;
        return out;
    };
    dbg["bookmark_set"] = [app](int index) { return app->getNodeEditorPanel()->hasBookmark(index); };
    dbg["bind_key"] = [app](const std::string& node, const std::string& key) {
        nlohmann::json j = app->getEffectRackPanel()->toJson();
        j["keyBindings"][node] = SDL_GetKeyFromName(key.c_str());
        app->getEffectRackPanel()->fromJson(j);
    };
    // Choisit une image clé, ou crée d'abord sa piste : select_keyframe(noeud, entrée, rang).
    dbg["select_keyframe"] = [app](const std::string& node, const std::string& port, int index) {
        app->getTimelinePanel()->selectKeyframe(node, port, index);
    };
    dbg["keyframe_beats"] = [app](const std::string& node, const std::string& port) {
        std::vector<float> beats;
        for (const auto& lane : app->getTimelinePanel()->getAutomation().lanes)
            if (lane.nodeName == node && lane.portName == port)
                for (const auto& keyframe : lane.keyframes) beats.push_back(keyframe.beat);
        return sol::as_table(beats);
    };
    dbg["close_window"] = [window] {
        SDL_Event e{};
        e.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
        e.window.windowID = window();
        SDL_PushEvent(&e);
    };
    dbg["drop_file"] = [window](const std::string& path) {
        static std::string dropped;   // SDL ne copie pas ce texte
        dropped = path;
        SDL_Event e{};
        e.type = SDL_EVENT_DROP_FILE;
        e.drop.windowID = window();
        e.drop.data = dropped.c_str();
        SDL_PushEvent(&e);
    };
    dbg["popup_open"] = [] { return ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel); };
    dbg["performance_mode"] = [app](sol::optional<bool> on) {
        if (on) app->showPerformanceMode(*on);
        return app->isPerformanceMode();
    };

    // ── Outils de l'assistant ──────────────────────────────────────────
    // Un outil demandé comme le ferait un programme d'IA, par les mêmes contrôles. Rend son numéro.
    struct Asked {
        std::shared_ptr<bool> dropped = std::make_shared<bool>(false);
        std::optional<assistant::Reply> reply;
        bool card = false;
    };
    static std::vector<std::shared_ptr<Asked>> sAsked;
    dbg["tool"] = [app](const std::string& name, sol::object args, sol::optional<std::string> conversation, sol::optional<std::string> client) {
        const auto asked = std::make_shared<Asked>();
        assistant::Call call;
        call.name = name;
        call.args = args.get_type() == sol::type::table ? luaToJson(args) : nlohmann::json::object();
        if (call.args.empty()) call.args = nlohmann::json::object();
        call.conversation = conversation.value_or("");
        call.client = client.value_or("test");
        call.answer = [asked](assistant::Reply reply) { asked->reply = std::move(reply); };
        call.waiting = [asked] { asked->card = true; };
        call.dropped = asked->dropped;
        app->getChannel().submit(std::move(call));
        sAsked.push_back(asked);
        return sAsked.size();
    };
    // Sa réponse ; rien tant qu'elle n'est pas venue.
    dbg["tool_reply"] = [](std::size_t number, sol::this_state lua) -> std::optional<sol::table> {
        const auto& asked = *sAsked.at(number - 1);
        if (!asked.reply) return std::nullopt;
        sol::table out(lua, sol::create);
        out["ok"] = asked.reply->ok;
        out["text"] = asked.reply->text;
        out["code"] = asked.reply->code;
        out["picture"] = asked.reply->picture;
        out["said"] = asked.reply->said;
        return out;
    };
    dbg["tool_waits_for_card"] = [](std::size_t number) { return sAsked.at(number - 1)->card; };
    dbg["tool_drop"] = [](std::size_t number) { *sAsked.at(number - 1)->dropped = true; };
    dbg["cards"] = [app](sol::this_state lua) {
        sol::table out(lua, sol::create);
        for (const auto* card : app->getTools().cards().list())
            out.add(sol::state_view(lua).create_table_with("id", card->id, "title", card->title, "lines", sol::as_table(card->lines), "note", card->note, "code", card->code,
                                                           "accept", card->accept, "client", card->client, "conversation", card->conversation, "left", app->getTools().cards().timeLeft(card->id)));
        return out;
    };
    dbg["card_answer"] = [app](int id, bool accepted) { app->getTools().cards().answer(id, accepted ? assistant::Answer::Accepted : assistant::Answer::Refused); };
    dbg["card_patience"] = [app](int seconds) { app->getTools().cards().patience = std::chrono::seconds(seconds); };
    dbg["channel"] = [app](sol::this_state lua) {
        const auto& channel = app->getChannel();
        return sol::state_view(lua).create_table_with("open", channel.isOpen(), "port", channel.port(), "key", channel.key(), "file", channel.file().string(),
                                                      "pictures", channel.pictures().string(), "journal", channel.journalFile().string(), "visitors", channel.visitors());
    };
    installAssistantHooks(dbg, app);
    installCameraHooks(dbg, app);

    // Image de la fenêtre entière, panneaux compris, prise à la prochaine image dessinée.
    dbg["window_shot"] = [](const std::string& path) { sWindowShot = path; };
    dbg["window_size"] = [app](int w, int h) { SDL_SetWindowSize(app->getEngine()->getSDLWindow(), w, h); };

    // ── Pads et faders ─────────────────────────────────────────────────
    dbg["trigger_page_add"] = [app] {
        app->getPerformanceModePanel()->getTriggerPages().emplace_back();
        return app->getPerformanceModePanel()->getTriggerPages().size() - 1;
    };
    // Appareils MIDI d'essai : noms des entrées et des sorties branchées ; sans argument, les vrais.
    dbg["midi_ports"] = [](sol::optional<sol::table> inputs, sol::optional<sol::table> outputs) {
        auto* midi = MidiDeviceManager::instance();
        const bool test = inputs || outputs;
        const auto fill = [](std::vector<std::string>& names, const sol::optional<sol::table>& table) {
            if (!table) return;
            names.clear();
            for (size_t i = 1; i <= table->size(); ++i) names.push_back(table->get<std::string>(i));
        };
        fill(sMidi.inputs, inputs);
        fill(sMidi.outputs, outputs);
        if (test != sMidiTest) midi->setDriver(test ? std::make_unique<TestMidiDriver>(sMidi) : MidiDriver::system());
        if (test != sMidiTest) midi->openAll();
        sMidiTest = test;
    };
    // Un message arrive sur une entrée (numéro du port), tant de secondes après le précédent.
    // Faux si le port n'est pas ouvert.
    dbg["midi_in"] = [](int port, double elapsed, int status, int data1, int data2) {
        const auto it = sMidi.receivers.find(port);
        if (it == sMidi.receivers.end()) return false;
        MidiMessage message;
        message.status = static_cast<uint8_t>(status);
        std::vector<uint8_t> bytes{message.status, static_cast<uint8_t>(data1), static_cast<uint8_t>(data2)};
        bytes.resize(message.size());
        it->second(elapsed, bytes);
        return true;
    };
    dbg["midi_sent"] = [] { return sol::as_table(std::exchange(sMidi.sent, {})); };
    dbg["midi_device"] = [](int id) { return MidiDeviceManager::instance()->getInputDeviceName(id); };
    dbg["midi_note_down"] = [](int channel, int note) { return MidiDeviceManager::instance()->isNoteDown(channel, note); };
    dbg["midi_activity"] = [app](bool on) { app->showMidiActivity(on); };
    dbg["midi_logged"] = [app] { return app->getMidiActivityPanel()->getMessageCount(); };
    dbg["midi_bindings_json"] = [](sol::optional<std::string> text) {
        if (text) MidiLearnManager::instance().fromJson(nlohmann::json::parse(*text));
        return MidiLearnManager::instance().toJson().dump();
    };
    // Un entier OSC : bbfx.osc.send n'envoie que des décimaux.
    dbg["osc_send_int"] = [](int port, const std::string& address, int value) {
        OscMessage message;
        message.address = address;
        message.args.emplace_back(static_cast<int32_t>(value));
        return UdpServer::send("127.0.0.1", port, message);
    };
    /// Envoie un groupe OSC (« #bundle ») : un nombre pour chaque adresse, et un groupe dans le groupe.
    dbg["osc_send_group"] = [](int port, sol::nested<std::vector<std::string>> list, float value) {
        const auto& addresses = list.value();
        const auto group = [](const std::vector<std::vector<uint8_t>>& parts) {
            std::vector<uint8_t> out{'#', 'b', 'u', 'n', 'd', 'l', 'e', 0, 0, 0, 0, 0, 0, 0, 0, 1};
            for (const auto& part : parts) {
                for (int shift = 24; shift >= 0; shift -= 8) out.push_back(static_cast<uint8_t>(part.size() >> shift));
                out.insert(out.end(), part.begin(), part.end());
            }
            return out;
        };
        std::vector<std::vector<uint8_t>> parts;
        for (const auto& address : addresses) {
            OscMessage message;
            message.address = address;
            message.args.emplace_back(value);
            parts.push_back(OscMessage::serialize(message));
        }
        if (parts.size() > 1) {     // les derniers dans un groupe à part
            const std::vector<std::vector<uint8_t>> inner(parts.begin() + 1, parts.end());
            parts.resize(1);
            parts.push_back(group(inner));
        }
        return ArtnetInput::sendRaw("127.0.0.1", port, group(parts));
    };
    /// Vrai si personne n'écoute ce port UDP sur ce PC.
    dbg["udp_port_free"] = [](int port) {
        UdpServer probe;
        return probe.start(port);
    };
    dbg["trigger_momentary"] = [app](int page, int idx, bool on) { app->getPerformanceModePanel()->getTriggerPages().at(page).at(idx).momentary = on; };
    dbg["trigger_active"] = [app](int page, int idx) { return app->getPerformanceModePanel()->getTriggerPages().at(page).at(idx).active; };
    // Emplacement de chaque élément du mode Performance : { nom, x0, y0, x1, y1 }.
    dbg["audio_received"] = [] { return static_cast<double>(AudioCapture::shared()->getReceived()); };
    dbg["perf_layout"] = [app](sol::this_state lua) {
        sol::table out(lua, sol::create);
        for (const auto& [name, r] : app->getPerformanceModePanel()->getLayout()) {
            sol::table item(lua, sol::create);
            item["name"] = name;
            item["x0"] = r.x; item["y0"] = r.y; item["x1"] = r.z; item["y1"] = r.w;
            out.add(item);
        }
        return out;
    };
    dbg["fader_auto"] = [app] { app->getPerformanceModePanel()->autoAssignAllFaders(); };
    /// Lit un fader ; avec une part de 0 à 1, le déplace d'abord comme le ferait la souris.
    dbg["fader"] = [app](int i, const sol::optional<float>& part) {
        if (part) app->getPerformanceModePanel()->moveFader(i, *part);
        const auto& f = app->getPerformanceModePanel()->getFaders()[i];
        return std::make_tuple(f.nodeName, f.portName, f.value);
    };
    // Écrans branchés, puis place réelle de la fenêtre d'une sortie : « x,y,largeur,hauteur ».
    const auto rect = [](const SDL_Rect& r) {
        return std::to_string(r.x) + "," + std::to_string(r.y) + "," + std::to_string(r.w) + "," + std::to_string(r.h);
    };
    dbg["screens"] = [rect] {
        std::vector<std::string> out;
        int count = 0;
        auto* displays = SDL_GetDisplays(&count);
        for (int i = 0; i < count; ++i) {
            SDL_Rect r{0, 0, 0, 0};
            SDL_GetDisplayBounds(displays[i], &r);
            out.push_back(rect(r));
        }
        SDL_free(displays);
        return out;
    };
    dbg["output_rect"] = [app, rect](int id) {
        const auto* slot = app->getEngine()->getOutputManager()->getSlot(id);
        return slot ? rect(OutputManager::windowRect(*slot)) : std::string();
    };
    dbg["output_size"] = [app](int id, int w, int h) { app->getEngine()->getOutputManager()->setResolution(id, w, h); };
    dbg["output_share"] = [app](int id, const std::string& name) { app->getEngine()->getOutputManager()->enableTextureShare(id, name); };
    dbg["output_cover"] = [app](int id) { app->getEngine()->getOutputManager()->toggleFullscreen(id); };
    dbg["output_monitor"] = [app](int id, int index) { app->getEngine()->getOutputManager()->setMonitor(id, index); };
    dbg["capture_graph"] = [&lua](sol::optional<sol::table> names) {
        std::set<std::string> only;
        if (names) for (const auto& [i, name] : *names) only.insert(name.as<std::string>());
        return jsonToLua(lua, captureScene(names ? &only : nullptr));
    };
    dbg["outputs"] = [app, &lua] { return jsonToLua(lua, app->getEngine()->getOutputManager()->toJson()); };
    dbg["is_openable_link"] = &isOpenableLink;
    // Débit et nombre de particules vivantes.
    dbg["particles"] = [&lua](const std::string& name) -> std::optional<sol::table> {
        const auto* node = dynamic_cast<ParticleNode*>(findNode(name));
        const auto* system = node ? node->getSystem() : nullptr;
        if (!system) return std::nullopt;
        sol::table out = lua.create_table();
        out["count"] = system->getNumParticles();
        out["rate"] = system->getNumEmitters() ? system->getEmitter(0)->getEmissionRate() : 0.0f;
        return out;
    };
    // Les entrées que montre le graphe pour un nœud, et les bornes d'une entrée.
    dbg["shown_pins"] = [app](const std::string& name) { return sol::as_table(app->getNodeEditorPanel()->shownInputs(name)); };
    dbg["input_range"] = [](const std::string& name, const std::string& port) {
        const auto* node = findNode(name);
        const auto range = node ? node->inputRange(port) : std::pair{0.0f, 0.0f};
        return std::tuple{range.first, range.second};
    };
    /// Maillage affiché pour un objet 3D (la copie d'un effet qui le déforme, sinon le sien), et son nombre de sommets.
    dbg["mesh_shown"] = [](const std::string& name) -> std::tuple<std::string, int> {
        const auto* object = dynamic_cast<SceneObjectNode*>(findNode(name));
        if (!object || !object->getEntity()) return {"", 0};
        int vertices = 0;
        auto mesh = object->getEntity()->getMesh();
        for (const auto* fx : Animator::instance()->nodesOf<MeshFxNode>())
            if (const auto copy = fx->shownFor(name); !copy.empty())
                if (const auto shown = Ogre::MeshManager::getSingleton().getByName(copy, Ogre::RGN_AUTODETECT)) mesh = shown;
        if (mesh->sharedVertexData) vertices += static_cast<int>(mesh->sharedVertexData->vertexCount);
        for (const auto* sub : mesh->getSubMeshes()) if (!sub->useSharedVertices) vertices += static_cast<int>(sub->vertexData->vertexCount);
        return {mesh->getName(), vertices};
    };
    /// Noms des parties d'un objet 3D, dans leur ordre ; vide pour une partie sans nom.
    dbg["mesh_parts"] = [](const std::string& name) {
        std::vector<std::string> parts;
        if (const auto* object = dynamic_cast<SceneObjectNode*>(findNode(name)); object && object->getEntity()) {
            const auto& mesh = object->getEntity()->getMesh();
            parts.resize(mesh->getNumSubMeshes());
            for (const auto& [part, place] : mesh->getSubMeshNameMap()) parts[place] = part;
        }
        return sol::as_table(parts);
    };
    /// Part des triangles d'un objet 3D dont le sens contredit les normales (0 : tous à l'endroit).
    dbg["mesh_inside_out"] = [](const std::string& name) -> double {
        const auto* object = dynamic_cast<SceneObjectNode*>(findNode(name));
        return object && object->getEntity() ? insideOut(*object->getEntity()->getMesh()) : -1.0;
    };
    /// Messages du journal des plugins pour l'un d'eux.
    dbg["plugin_log"] = [&lua](const std::string& id) {
        sol::table out = lua.create_table();
        for (const auto& entry : PluginErrorLog::instance().snapshot(id)) out.add(entry.message);
        return out;
    };
    // Un point de l'image projetée, de 0 à 1 depuis le haut à gauche : rouge, vert, bleu.
    dbg["output_color"] = [app](int id, float x, float y) {
        int width = 0, height = 0;
        const auto pixels = app->getEngine()->getOutputManager()->readOutput(id, width, height);
        if (pixels.empty()) return std::make_tuple(-1, -1, -1);
        const auto at = (static_cast<std::size_t>(std::clamp(y, 0.0f, 1.0f) * static_cast<float>(height - 1)) * width
                         + static_cast<std::size_t>(std::clamp(x, 0.0f, 1.0f) * static_cast<float>(width - 1))) * 3;
        return std::make_tuple(int(pixels[at]), int(pixels[at + 1]), int(pixels[at + 2]));
    };
    // L'image projetée par une sortie, dans un fichier PNG.
    dbg["output_shot"] = [app](int id, const std::string& path) {
        int width = 0, height = 0;
        auto pixels = app->getEngine()->getOutputManager()->readOutput(id, width, height);
        if (pixels.empty()) return false;
        Ogre::Image image;
        image.loadDynamicImage(pixels.data(), width, height, 1, Ogre::PF_BYTE_RGB);
        image.save(path);
        return true;
    };
    dbg["compiler_threads"] = [] { return gl::compilerThreads(); };
    // Un vrai clic, ou Échap, dans la fenêtre d'une sortie.
    dbg["output_click"] = [app](int id, float x, float y) {
#ifdef _WIN32
        const auto* slot = app->getEngine()->getOutputManager()->getSlot(id);
        if (!slot || !slot->nativeHWND) return false;
        const auto size = OutputManager::windowRect(*slot);
        const auto at = MAKELPARAM(static_cast<int>(x * static_cast<float>(size.w)), static_cast<int>(y * static_cast<float>(size.h)));
        return PostMessageW(static_cast<HWND>(slot->nativeHWND), WM_LBUTTONDOWN, MK_LBUTTON, at) != 0;
#else
        const auto* slot = app->getEngine()->getOutputManager()->getSlot(id);
        if (!slot || !slot->window) return false;
        const auto size = OutputManager::windowRect(*slot);
        SDL_Event e{};
        e.common.reserved = kFromTest;
        e.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
        e.button.windowID = SDL_GetWindowID(slot->window);
        e.button.button = SDL_BUTTON_LEFT;
        e.button.down = true;
        e.button.x = x * static_cast<float>(size.w);
        e.button.y = y * static_cast<float>(size.h);
        return SDL_PushEvent(&e);
#endif
    };
    dbg["output_escape"] = [app](int id) {
#ifdef _WIN32
        const auto* slot = app->getEngine()->getOutputManager()->getSlot(id);
        return slot && slot->nativeHWND && PostMessageW(static_cast<HWND>(slot->nativeHWND), WM_KEYDOWN, VK_ESCAPE, 0) != 0;
#else
        const auto* slot = app->getEngine()->getOutputManager()->getSlot(id);
        if (!slot || !slot->window) return false;
        SDL_Event e{};
        e.common.reserved = kFromTest;
        e.type = SDL_EVENT_KEY_DOWN;
        e.key.windowID = SDL_GetWindowID(slot->window);
        e.key.key = SDLK_ESCAPE;
        e.key.scancode = SDL_SCANCODE_ESCAPE;
        e.key.down = true;
        return SDL_PushEvent(&e);
#endif
    };
    dbg["calibrating"] = [app] { return app->getWarpWizard().isActive() ? app->getWarpWizard().getNumClicked() : -1; };
    dbg["output_state"] = [app](int id) {
        const auto* slot = app->getEngine()->getOutputManager()->getSlot(id);
        return slot ? slot->toJson().dump() : std::string();
    };

    // ── Timeline ───────────────────────────────────────────────────────
    dbg["timeline_paused"] = [app](sol::optional<bool> on) {
        if (on && *on != app->getTimelinePanel()->isPaused()) app->getTimelinePanel()->togglePause();
        return app->getTimelinePanel()->isPaused();
    };
    dbg["timeline_stop"] = [app] { app->getTimelinePanel()->stop(); };
    // Une piste prête à enregistrer, et la prise qui remplace ou qui s'ajoute.
    dbg["record_arm"] = [app](const std::string& node, const std::string& port, bool replace) {
        auto* timeline = app->getTimelinePanel();
        timeline->setRecordReplace(replace);
        for (auto& lane : timeline->getAutomation().lanes)
            if (lane.nodeName == node && lane.portName == port) lane.armed = true;
    };
    dbg["lane_value"] = [app](const std::string& node, const std::string& port, float beat) {
        const auto& automation = app->getTimelinePanel()->getAutomation();
        for (const auto& lane : automation.lanes)
            if (lane.nodeName == node && lane.portName == port) return automation.evaluate(lane, beat);
        return 0.0f;
    };
    dbg["record_value"] = [app](const std::string& node, const std::string& port, float value, float beat) {
        app->getTimelinePanel()->recordValue(node, port, value, beat);
    };
    dbg["surface_chords"] = [app] { return sol::as_table(app->getSurfaceEditorPanel()->chordNames()); };
    // Tab dans la console : la ligne complétée, et le nombre de choix.
    dbg["console_complete"] = [app](const std::string& line) {
        const auto found = app->getConsolePanel()->complete(line);
        return std::make_tuple(found.choices.empty() ? line : line.substr(0, found.start) + found.text, found.choices.size());
    };
    // Durée, en ms, de `count` calculs d'un nœud ; `port` change à chaque fois s'il est donné.
    dbg["update_cost"] = [](const std::string& name, int count, sol::optional<std::string> port) {
        auto* node = Animator::instance()->getRegisteredNode(name);
        const auto start = std::chrono::steady_clock::now();
        for (int i = 0; i < count; ++i) {
            if (port) node->getInputs().at(*port)->setValue(i % 2 ? 0.25f : 0.75f);
            node->update();
        }
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    };
    dbg["tempo"] = [](sol::optional<float> bpm) {
        auto* time = RootTimeNode::instance();
        if (bpm) time->setBPM(*bpm);
        return time->getBPM();
    };
    dbg["seek"] = [](float beat) { RootTimeNode::instance()->seekToBeat(beat); };
    // Ajoute une image clé, et sa piste s'il le faut, comme à la souris.
    dbg["keyframe"] = [app](const std::string& node, const std::string& port, float beat, float value) {
        auto& timeline = *app->getTimelinePanel();
        const auto* target = findNode(node);
        const auto [low, high] = target ? target->inputRange(port) : std::pair{0.0f, 1.0f};
        timeline.addLaneForPort(node, port, low, high);
        auto& lanes = timeline.getAutomation().lanes;
        const auto lane = std::find_if(lanes.begin(), lanes.end(), [&](const auto& l) { return l.nodeName == node && l.portName == port; });
        Keyframe keyframe;
        keyframe.beat = beat;
        keyframe.value = value;
        CommandManager::instance().execute(std::make_unique<AddKeyframeCommand>(
            &timeline.getAutomation(), static_cast<int>(lane - lanes.begin()), keyframe));
    };
    // Image envoyée aux sorties, et image montrée : les deux portent le même nom.
    dbg["shown_images"] = [app]() {
        const auto name = [](const Ogre::TexturePtr& texture) { return texture ? texture->getName() : std::string{}; };
        return std::tuple{name(app->getEngine()->getOutputManager()->getSourceTexture()), name(app->getEngine()->getShownImage())};
    };
    // Choix fait dans l'inspecteur : un effet, un matériau, une texture… (annulable).
    dbg["ui_param"] = [](const std::string& node, const std::string& name, const std::string& value) {
        const auto* target = Animator::instance()->getRegisteredNode(node);
        const auto* param = target && target->getParamSpec() ? target->getParamSpec()->getParam(name) : nullptr;
        if (!param) return;
        ParamValueSnapshot before, after;
        before.type = after.type = param->type;
        before.s = param->stringVal;
        after.s = value;
        CommandManager::instance().execute(std::make_unique<EditParamCommand>(node, name, before, after));
    };
    // Effets d'image : catalogue, réglages d'un nœud, ordre de la chaîne.
    dbg["effects"] = [] {
        std::vector<std::string> names;
        for (const auto& effect : getAvailableEffects()) names.push_back(effect.name);
        return sol::as_table(names);
    };
    dbg["effect_settings"] = [](const std::string& node) {
        std::vector<std::string> names;
        if (auto* effect = dynamic_cast<PostProcessNode*>(Animator::instance()->getRegisteredNode(node)))
            for (const auto& [name, value] : effect->getSettings()) names.push_back(name);
        return sol::as_table(names);
    };
    dbg["effect_chain"] = [app] { return sol::as_table(app->getCompositorStackPanel()->getStackOrder()); };
    dbg["effect_move"] = [app](const std::string& node, int rank) { app->getCompositorStackPanel()->move(node, rank - 1); };
    dbg["effect_solo"] = [app](const std::string& node) { app->getCompositorStackPanel()->solo(node); };
    // Set Editor : la liste en JSON, la lecture, et l'état « segment, lecture, battements, image gardée, noir ».
    dbg["set_list"] = [app](sol::optional<std::string> set) {
        if (set) app->getSetEditorPanel()->fromJson(nlohmann::json::parse(*set));
        return app->getSetEditorPanel()->toJson().dump();
    };
    dbg["set_play"] = [app](sol::optional<int> from) { app->getSetEditorPanel()->play(from.value_or(1) - 1); };
    dbg["set_stop"] = [app]() { app->getSetEditorPanel()->stop(); };
    dbg["set_step"] = [app](int direction) { app->getSetEditorPanel()->step(direction); };
    dbg["set_state"] = [app]() {
        const auto& panel = *app->getSetEditorPanel();
        const auto& stack = *app->getEngine()->getPostProcessStack();
        return std::tuple{panel.getCurrentSegment() + 1, panel.isPlaying(), panel.getElapsedBeats(), stack.getHeldPart(), stack.getBlackPart()};
    };
    /// Plage d'une piste : deux nombres, ou rien si la piste n'existe pas.
    dbg["lane_range"] = [app](const std::string& node, const std::string& port) -> std::optional<std::tuple<float, float>> {
        for (const auto& lane : app->getTimelinePanel()->getAutomation().lanes)
            if (lane.nodeName == node && lane.portName == port) return std::tuple{lane.minVal, lane.maxVal};
        return std::nullopt;
    };
    dbg["node_visible"] = [](const std::string& name) {
        const auto* node = findNode(name);
        return node && node->isUserVisible();
    };
    dbg["clear_selection"] = [app] { app->showSelection({}, nullptr); };
    dbg["playhead"] = [app] { return app->getTimelinePanel()->getShownBeat(); };
    dbg["timeline_point"] = [app](float beat) {
        const ImVec2 p = app->getTimelinePanel()->pointAt(beat);
        return std::make_tuple(p.x, p.y);
    };
    // Endroit où cliquer un accord, ou une valeur sur la piste d'une entrée ; rien si elle est cachée.
    const auto place = [](sol::this_state lua, const std::optional<ImVec2>& p) -> sol::variadic_results {
        sol::variadic_results out;
        if (p) { out.push_back(sol::make_object(lua, p->x)); out.push_back(sol::make_object(lua, p->y)); }
        return out;
    };
    dbg["chord_point"] = [app, place](sol::this_state lua, const std::string& name, float beat) {
        return place(lua, app->getTimelinePanel()->chordPoint(name, beat));
    };
    dbg["lane_point"] = [app, place](sol::this_state lua, const std::string& node, const std::string& port, float beat, float value) {
        return place(lua, app->getTimelinePanel()->lanePoint(node, port, beat, value));
    };
    dbg["chord_span"] = [app](const std::string& name) -> sol::optional<std::tuple<float, float>> {
        for (const auto& chord : app->getTimelinePanel()->getChordBlocks())
            if (chord.name == name) return std::tuple{chord.startBeat, chord.endBeat};
        return sol::nullopt;
    };
    dbg["loop_region"] = [app] {
        const auto& loop = app->getTimelinePanel()->getAutomation().loopRegion;
        return std::tuple{loop.active, loop.startBeat, loop.endBeat};
    };
    // Manette virtuelle : branchée ou non, puis une commande amenée à une position (-1 à 1 ; bouton : 0 ou 1).
    dbg["gamepad_plug"] = [](bool on) {
        static SDL_JoystickID id = 0;
        static SDL_Joystick* joystick = nullptr;
        if (on && !id) {
            SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
            SDL_VirtualJoystickDesc desc;
            SDL_INIT_INTERFACE(&desc);
            desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
            desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
            desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
            desc.name = "BBFx test gamepad";
            id = SDL_AttachVirtualJoystick(&desc);
            joystick = SDL_OpenJoystick(id);
        } else if (!on && id) {
            SDL_CloseJoystick(joystick);
            SDL_DetachVirtualJoystick(id);
            id = 0; joystick = nullptr;
        }
        gTestGamepad = joystick;
        return id != 0;
    };
    dbg["gamepad_move"] = [](const std::string& name, float value) {
        const auto* control = findGamepadControl(name);
        if (!control || !gTestGamepad) return false;
        return control->button ? SDL_SetJoystickVirtualButton(gTestGamepad, control->id, value > 0.5f)
                               : SDL_SetJoystickVirtualAxis(gTestGamepad, control->id, static_cast<Sint16>(value * 32767.0f));
    };
    // Manettes connues du programme ; `again` refait la recherche du démarrage.
    dbg["gamepad_count"] = [](sol::optional<bool> again) {
        auto& gamepads = InputManager::instance()->getJoystick();
        if (again.value_or(false)) gamepads.init();
        return gamepads.getCount();
    };
    dbg["learn_start"] = [app](const std::string& node, const std::string& port) { app->getLearnPanel()->startLearn({node, port}); };
    dbg["learn_pending"] = [app] { return app->getLearnPanel()->isLearning(); };
    dbg["learn_clear"] = [app] { app->getLearnPanel()->cancelLearn(); LearnBindingManager::instance().clearAll(); };
    dbg["gamepad_profile"] = [](const std::string& path) { GamepadPanel::applyProfile(path); };
    dbg["rack_learn_gamepad"] = [app](const std::string& node) { app->getEffectRackPanel()->learnGamepad(node); };
    // Menu View, « Use Editor Camera » : la vue suit l'éditeur, ou les nœuds caméra du projet.
    dbg["editor_camera"] = [app](bool on) {
        CameraNode::sEditorCameraActive = on;
        app->getViewportPanel()->getCameraController()->setMode(on ? ViewportCameraController::Mode::Editor : ViewportCameraController::Mode::DAGDriven);
    };
    // Caméra de la vue : distance et centre visé.
    dbg["camera_state"] = [app, &lua] {
        const auto orbit = app->getViewportPanel()->getCameraController()->getOrbitState();
        return lua.create_table_with("distance", orbit.distance, "x", orbit.center.x, "y", orbit.center.y, "z", orbit.center.z);
    };
    // Caméra d'un CameraNode : distance au centre du décor, et inclinaison de l'horizon en degrés.
    dbg["camera_node"] = [&lua](const std::string& name) {
        const auto* node = dynamic_cast<CameraNode*>(Animator::instance()->getRegisteredNode(name));
        if (!node) throw std::runtime_error("no camera node '" + name + "'");
        const float side = (node->getOrientation() * Ogre::Vector3::UNIT_X).y;
        return lua.create_table_with("distance", node->getPosition().length(), "tilt", Ogre::Math::ASin(side).valueDegrees());
    };
    // Geste des poignées : outil, axe (0 à 2) et mouvement de la souris en pixels. Rend faux sans cible.
    dbg["handle_drag"] = [app](const std::string& tool, int axis, float dx, float dy) {
        auto* gizmo = app->getViewportPanel()->getGizmo();
        if (!gizmo || !gizmo->hasTarget()) return false;
        gizmo->startKeyboardTransform(tool == "rotate" ? ViewportGizmo::Tool::Rotate
                                      : tool == "scale" ? ViewportGizmo::Tool::Scale : ViewportGizmo::Tool::Translate);
        if (!gizmo->isInKeyboardMode()) return false;
        gizmo->constrainAxis(axis);
        gizmo->handleMouseMove(0.5f, 0.5f, dx, dy, false);
        gizmo->confirmKeyboardTransform();
        return true;
    };
    // Vue 3D : place à l'écran d'un point du décor, et point du décor où un dépôt fait là poserait un objet.
    dbg["on_view"] = [app](float x, float y, float z) {
        const auto* view = app->getViewportPanel();
        auto* camera = app->getEngine()->getShownCamera();
        const auto seen = camera->getProjectionMatrix() * (camera->getViewMatrix() * Ogre::Vector4(x, y, z, 1.0f));
        const ImVec2 low = view->getImageMin(), high = view->getImageMax();
        const auto from = view->pointOnImage(low, low, high), to = view->pointOnImage(high, low, high);
        const float u = (seen.x / seen.w + 1.0f) * 0.5f, v = (1.0f - seen.y / seen.w) * 0.5f;
        return std::make_tuple(low.x + (u - from.x) / (to.x - from.x) * (high.x - low.x), low.y + (v - from.y) / (to.y - from.y) * (high.y - low.y));
    };
    dbg["drop_place"] = [app](float x, float y) {
        const auto* view = app->getViewportPanel();
        const auto at = view->pointOnImage({x, y}, view->getImageMin(), view->getImageMax());
        const auto place = view->viewportDropPosition(at.x, at.y);
        return std::make_tuple(place.x, place.y, place.z);
    };
    dbg["view_rect"] = [app] {
        const auto* view = app->getViewportPanel();
        return std::make_tuple(view->getImageMin().x, view->getImageMin().y, view->getImageMax().x, view->getImageMax().y);
    };
    // Les commandes de l'éditeur de nœuds.
    dbg["ui_link"] = [](const std::string& from, const std::string& out, const std::string& to, const std::string& in) {
        CommandManager::instance().execute(std::make_unique<CreateLinkCommand>(from, out, to, in));
    };
    dbg["ui_enable_selection"] = [app](bool on) { app->getNodeEditorPanel()->enableNodes(on); };
    dbg["wheel"] = [app] { return sol::as_table(app->getPerformanceModePanel()->getWheelPresets()); };
    // Ce que les poignées ont ajouté à la place d'un nœud.
    dbg["handle_offset"] = [&lua](const std::string& name) {
        const auto at = placementOf(*findNode(name));
        return lua.create_table_with("x", at.pos.x, "y", at.pos.y, "z", at.pos.z, "rx", at.rot.x, "ry", at.rot.y, "rz", at.rot.z,
                                     "sx", at.scale.x, "sy", at.scale.y, "sz", at.scale.z);
    };
    // Palette de commandes : ce qu'elle trouve, et lancer la première trouvée.
    dbg["palette_find"] = [](const std::string& text) {
        CommandPalette::instance().open();
        std::vector<std::string> labels;
        for (const auto* command : CommandPalette::instance().find(text)) labels.push_back(command->label);
        CommandPalette::instance().close();
        return sol::as_table(labels);
    };
    dbg["palette_run"] = [](const std::string& text) {
        CommandPalette::instance().open();
        const auto found = CommandPalette::instance().find(text);
        if (!found.empty() && found.front()->action) found.front()->action();
        CommandPalette::instance().close();
        return !found.empty();
    };
    dbg["visible_nodes"] = [] { return sol::as_table(Animator::instance()->getVisibleNodeNames()); };
    // Vrai si ce point tombe dans la partie visible du panneau.
    dbg["on_panel"] = [](const std::string& name, float x, float y) {
        const auto* panel = ImGui::FindWindowByName(name.c_str());
        return panel && panel->WasActive && panel->InnerClipRect.Contains({x, y});
    };
    dbg["hold_shift"] = [](bool down) { ImGui::GetIO().AddKeyEvent(ImGuiMod_Shift, down); };
    dbg["mouse"] = [](float x, float y, bool down) { sMouse = {x, y, down, 120}; };
    dbg["mouse_wheel"] = [](float steps) { ImGui::GetIO().AddMouseWheelEvent(0.0f, steps); };
    // Position de la souris et fenêtre survolée, telles que l'interface les a vues à cette image.
    dbg["mouse_state"] = [] {
        const auto* hovered = ImGui::GetCurrentContext()->HoveredWindow;
        return std::make_tuple(ImGui::GetIO().MousePos.x, ImGui::GetIO().MousePos.y, ImGui::GetIO().MouseDown[0],
                               std::string(hovered ? hovered->Name : ""));
    };
    dbg["chord_active"] = [app](const std::string& name) { return app->getPerformanceModePanel()->isChordActive(name); };
    dbg["chord_has_scene"] = [app](const std::string& name) { return app->getPerformanceModePanel()->hasChordZoneSnapshot(name); };
    dbg["rename_chord"] = [app](const std::string& from, const std::string& to) {
        const auto& chords = app->getTimelinePanel()->getChordBlocks();
        for (std::size_t i = 0; i < chords.size(); ++i)
            if (chords[i].name == from) { app->getTimelinePanel()->renameChord(i, to); return true; }
        return false;
    };

    // ── Audio ──────────────────────────────────────────────────────────
    // Un son pur, comme s'il arrivait au micro : amplitude de 0 à 1, fréquence en hertz.
    dbg["audio_feed"] = [](float amplitude, float hertz) {
        const auto capture = AudioCapture::shared();
        capture->stop();       // le micro se tait : un seul écrivain à la fois
        std::vector<float> samples(capture->getBufferSize());
        for (std::size_t i = 0; i < samples.size(); ++i)
            samples[i] = amplitude * std::sin(6.2831853f * hertz * static_cast<float>(i) / capture->getSampleRate());
        capture->write(samples.data(), static_cast<int>(samples.size()));
    };

    // Le micro commun : l'éteindre (« off »), ou faire comme si l'on venait d'en brancher un (« plugged »). Rend vrai s'il écoute.
    dbg["mic"] = [](sol::optional<std::string> what) {
        const auto capture = AudioCapture::open();
        if (what == "off" && capture) capture->stop();
        if (what == "plugged") {
            SDL_Event event{};
            event.type = SDL_EVENT_AUDIO_DEVICE_ADDED;
            event.adevice.recording = true;
            SDL_PushEvent(&event);
        }
        return capture && capture->isRunning();
    };

    // Part du processeur prise par les autres programmes depuis l'appel précédent, de 0 à 1.
    dbg["other_load"] = [before = ProcessorTime{}, last = 0.0]() mutable {
        const ProcessorTime now = processorTime();
        const double all = now.all - before.all;
        if (all < 8.0) return last;            // trop peu de temps écoulé pour en juger
        last = std::clamp((all - (now.idle - before.idle) - (now.mine - before.mine)) / all, 0.0, 1.0);
        before = now;
        return last;
    };

    // ── Annulation ─────────────────────────────────────────────────────
    dbg["undo_depth"] = [] { return CommandManager::instance().getUndoStack().size(); };
    dbg["redo_depth"] = [] { return CommandManager::instance().getRedoStack().size(); };

    // ── Éditeur de nœuds ───────────────────────────────────────────────
    // Range des nœuds hors du dessin de l'éditeur, comme le fait un chargement de preset.
    dbg["layout_nodes"] = [app](sol::table names) {
        auto* editor = app ? app->getNodeEditorPanel() : nullptr;
        if (!editor) return false;
        std::vector<std::string> list;
        for (auto& [key, value] : names) list.push_back(value.as<std::string>());
        editor->autoLayoutNodes(list);
        return true;
    };
    dbg["node_rect"] = [app](const std::string& name, sol::this_state lua) -> std::optional<sol::table> {
        float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
        const auto* editor = app->getNodeEditorPanel();
        if (!editor->wantedPosition(name, x, y) || !editor->shownSize(name, w, h)) return std::nullopt;
        return sol::state_view(lua).create_table_with("x", x, "y", y, "w", w, "h", h);
    };
    dbg["node_pos"] = [app](const std::string& name) -> std::tuple<bool, float, float> {
        if (auto* editor = app ? app->getNodeEditorPanel() : nullptr)
            for (const auto& pos : editor->getNodePositions())
                if (pos.name == name) return {true, pos.x, pos.y};
        return {false, 0.0f, 0.0f};
    };
}

} // namespace bbfx
