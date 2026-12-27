#include "Stage.h"
#include "Engine.h"
#include "Preload.h"
#include "../fx/PostProcessStack.h"

#include <OgreParticleSystem.h>
#include <OgreSceneManager.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace bbfx {

static const std::shared_ptr<Stage> kCommon;
const std::shared_ptr<Stage>* Stage::sCurrent = &kCommon;
const std::shared_ptr<Stage>& Stage::common() { return kCommon; }
std::function<void(const Stage&)> Stage::sGoing;

Stage::Stage(std::string name) : mName(std::move(name)) {
    mScene = Engine::instance()->createStageScene();
    mCamera = mScene->getCamera("MainCamera");
    mEffects = std::make_unique<PostProcessStack>();
}

Stage::~Stage() {
    if (sGoing) sGoing(*this);
    mEffects.reset();
    if (auto* engine = Engine::instance()) engine->destroyStageScene(mScene);
}

Stages& Stages::instance() {
    static Stages stages;
    return stages;
}

std::shared_ptr<Stage> Stages::find(const std::string& name) const {
    const auto it = mStages.find(name);
    return it != mStages.end() ? it->second.lock() : nullptr;
}

std::vector<std::shared_ptr<Stage>> Stages::all() const {
    std::vector<std::shared_ptr<Stage>> alive;
    for (const auto& [name, stage] : mStages)
        if (auto held = stage.lock()) alive.push_back(std::move(held));
    return alive;
}

std::shared_ptr<Stage> Stages::get(const std::string& name) {
    if (name.empty()) return nullptr;
    if (auto known = find(name)) return known;
    std::erase_if(mStages, [](const auto& entry) { return entry.second.expired(); });
    auto stage = std::make_shared<Stage>(name);
    mStages[name] = stage;
    return stage;
}

void Stages::rename(const std::string& from, const std::string& to) {
    const auto stage = find(from);
    if (!stage || find(to)) return;
    stage->mName = to;
    mStages.erase(from);
    mStages[to] = stage;
    if (mAsked && mAsked->name == from) mAsked->name = to;
}

void Stages::show(const std::string& name, const StageTransition& transition, double elapsed) {
    const auto to = find(name);
    mAsked.reset();
    if (!name.empty() && !to) return;
    if (to == mMix.to) return;
    // Un passage pas encore fini s'arrête là : le nouveau part du décor qui arrivait.
    mMix = {mMix.to, to, transition, elapsed};
    mOfMusic = false;
    wake();
}

void Stages::place(const std::string& from, const std::string& to, const StageTransition& transition, double elapsed) {
    mAsked.reset();
    mMix = {find(from), find(to), transition, elapsed};
    mOfMusic = true;
    wake();
}

void Stages::ask(const std::string& name, const StageTransition& transition, int grid) {
    mAsked = std::make_unique<Asked>(Asked{name, transition, grid});
}

void Stages::leave(const Stage* stage) {
    if (mMix.to.get() == stage) mMix = {};
    else if (mMix.from.get() == stage) mMix.from = nullptr, mMix.elapsed = mMix.how.beats;
    if (mWarming.get() == stage) mWarming = nullptr;
    wake();
}

void Stages::reset() {
    mAsked.reset();
    mMix = {};
    mWarming = nullptr;
    wake();
}

void Stages::advance(double beats, double now, bool playing) {
    mOfMusic |= playing;
    if (playing || !mOfMusic) mMix.elapsed += beats;
    if (mAsked && (!playing || mAsked->grid <= 0)) {
        const Asked asked = *mAsked;
        show(asked.name, asked.how);
    } else if (mAsked) {
        // Le prochain temps se fixe à la demande ; un retour en arrière le recalcule.
        if (mAsked->beat < 0.0 || mAsked->beat - now > mAsked->grid) mAsked->beat = (std::floor(now / mAsked->grid) + 1.0) * mAsked->grid;
        if (now >= mAsked->beat) {
            const Asked asked = *mAsked;
            show(asked.name, asked.how, now - asked.beat);
        }
    }
    if (mMix.part() >= 1.0f) mMix.from = nullptr;

    mWarming = nullptr;
    for (const auto& [name, weak] : mStages) {
        auto stage = weak.lock();
        if (!stage || stage->mToWarm == 0) continue;
        if (stage == mMix.to || stage == mMix.from) { stage->mToWarm = 0; continue; }
        if (mWarming) continue;     // un seul par image
        if (!Preload::instance().isWaiting()) --stage->mToWarm;     // il attend une image ou une ambiance
        mWarming = std::move(stage);
    }
    wake();
}

bool Stages::isWarming() const {
    return std::any_of(mStages.begin(), mStages.end(), [](const auto& one) {
        const auto stage = one.second.lock();
        return stage && stage->mToWarm > 0;
    });
}

void Stages::wake() {
    for (const auto& [name, weak] : mStages)
        if (const auto stage = weak.lock()) {
            const bool awake = stage == mMix.to || stage == mWarming || (stage == mMix.from && mMix.part() < 1.0f);
            if (std::exchange(stage->mAwake, awake) == awake) continue;
            // OGRE fait avancer les particules de tous les décors, montrés ou non : celles-ci dorment avec le leur.
            for (const auto& [id, system] : stage->mScene->getMovableObjects("ParticleSystem"))
                static_cast<Ogre::ParticleSystem*>(system)->setNonVisibleUpdateTimeout(awake ? 0.0f : 1e-4f);
        }
}

} // namespace bbfx
