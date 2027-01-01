#include "FirstStart.h"
#include "../NodeTypeRegistry.h"
#include "../StudioEngine.h"
#include "../../core/Gl.h"
#include "../../core/KeptGlState.h"
#include "../../core/Preload.h"
#include "../../core/ShaderCache.h"
#include "../../core/Stage.h"
#include "../../fx/PostProcessStack.h"

#include <chrono>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace bbfx::FirstStart {

namespace {

using Step = std::function<void(const std::shared_ptr<Stage>&)>;

/// Un nœud de cette sorte, calculé et dessiné comme pendant un spectacle.
Step node(StudioEngine& engine, sol::state& lua, std::string type, nlohmann::json params = nlohmann::json::object()) {
    return [&engine, &lua, type = std::move(type), params = std::move(params)](const std::shared_ptr<Stage>& stage) {
        const NodeTypeRegistry::WithoutCompanions alone;
        const StageScope scope(stage);
        const std::unique_ptr<AnimationNode> made(NodeTypeRegistry::instance().create(type, "first_start_" + type, lua, {{"params", params}}));
        if (!made) throw std::runtime_error("unknown kind");
        for (int image = 0; image < 2; ++image) {       // la deuxième dessine ce que la première a posé
            made->tick();
            engine.drawHidden(stage);
        }
        made->cleanup();
    };
}

/// Un effet d'image, posé sur le décor vide.
Step effect(StudioEngine& engine, std::string name, std::string material) {
    return [&engine, name = std::move(name), material = std::move(material)](const std::shared_ptr<Stage>& stage) {
        stage->getEffects().addEffect(name, material);
        engine.drawHidden(stage);
        stage->getEffects().clear();
    };
}

/// Un programme qui couvre l'image, employé hors du décor.
Step program(const char* file) {
    return [file](const std::shared_ptr<Stage>&) {
        const KeptGlState kept;
        if (!gl::Program(file).use()) throw std::runtime_error("does not compile");
    };
}

} // namespace

bool isDone() { return ShaderCache::isPrepared(); }

int prepare(StudioEngine& engine, sol::state& lua, const std::function<bool(int, int)>& tell) {
    const auto start = std::chrono::steady_clock::now();
    std::vector<std::pair<std::string, Step>> steps;
    // Les plus longs d'abord : le compte avance ensuite sans s'arrêter.
    steps.emplace_back("SculptNode", node(engine, lua, "SculptNode"));
    steps.emplace_back("TextNode", node(engine, lua, "TextNode", {{"text", "BBFx"}}));
    steps.emplace_back("SwarmNode", node(engine, lua, "SwarmNode", {{"count", 100}}));
    steps.emplace_back("TunnelNode", node(engine, lua, "TunnelNode"));
    steps.emplace_back("WorldNode", node(engine, lua, "WorldNode"));
    steps.emplace_back("GraphicNode", node(engine, lua, "GraphicNode"));
    // Trois sortes de matières d'objet : unie, avec image, avec image et relief.
    steps.emplace_back("SceneObjectNode", node(engine, lua, "SceneObjectNode"));
    for (const char* mesh : {"cube_1m.mesh", "marble_bust.mesh"}) steps.emplace_back(mesh, node(engine, lua, "SceneObjectNode", {{"mesh_file", mesh}}));
    for (const char* type : {"LightRigNode", "GpuParticleNode", "RibbonNode", "EnvironmentNode", "SkyboxNode", "TextureFeedbackNode", "TextureBlendNode"})
        steps.emplace_back(type, node(engine, lua, type));
    // La lumière de scène : une structure, puis une sorte d'appareil par sorte de source.
    steps.emplace_back("TrussNode", node(engine, lua, "TrussNode"));
    for (const char* lamp : {"bbfx/spot-head", "ereimul/elidy-s", "bbfx/tube-1m"})
        steps.emplace_back(lamp, node(engine, lua, "FixtureNode", {{"profile", lamp}, {"count", 2}, {"shadow", true}}));
    for (const char* file : {"picture_look.frag", "video.frag", "noise.frag", "pattern.frag", "spectrogram.frag", "grayscale.frag",
                             "fluid_move.frag", "fluid_curl.frag", "fluid_push.frag", "fluid_spread.frag", "fluid_press.frag", "fluid_even.frag", "fluid_carry.frag",
                             "fluid_sum.frag", "fluid_pour.frag", "fluid_solid.frag", "fluid_watch.frag", "fluid_look.frag",
                             "camera.frag", "person_learn.frag", "person_apart.frag", "person_clean.frag", "person_look.frag", "person_small.frag",
                             "picture_lights.frag", "picture_lights_soften.frag"})
        steps.emplace_back(file, program(file));
    for (const auto& one : getAvailableEffects()) steps.emplace_back(one.name, effect(engine, one.name, one.materialName));

    // Tout se lit sur place, et se dessine comme dans un projet neuf.
    struct Before {
        StudioEngine& engine;
        const bool hdr = engine.isHdr(), atOnce = Preload::instance().isAtOnce();
        ~Before() { engine.setHdr(hdr); Preload::instance().setAtOnce(atOnce); }
    } const before{engine};
    engine.setHdr(true);
    Preload::instance().setAtOnce(true);

    int failed = 0;
    const auto stage = Stages::instance().get("BBFx first start");
    for (std::size_t i = 0; i < steps.size(); ++i) {
        if (!tell(static_cast<int>(i), static_cast<int>(steps.size()))) return failed;
        try {
            steps[i].second(stage);
        } catch (const std::exception& problem) {
            ++failed;
            std::cerr << "[Image] First start, " << steps[i].first << ": " << problem.what() << std::endl;
        }
    }
    ShaderCache::save();
    ShaderCache::setPrepared();
    std::cout << "[Image] Graphics card prepared in " << std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() << " s" << std::endl;
    return failed;
}

} // namespace bbfx::FirstStart
