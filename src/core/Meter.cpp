#include "Meter.h"
#include "AnimationNode.h"
#include "Gl.h"
#include "../studio/render/Drawable.h"

#include <OgreMovableObject.h>
#include <OgreNode.h>
#include <OgreRenderObjectListener.h>
#include <OgreRenderable.h>
#include <OgreSceneManager.h>
#include <OgreSubEntity.h>
#include <OgreEntity.h>

#include <algorithm>

namespace bbfx {

static const std::string kOwner = "bbfx_owner";

namespace {
/// Voit passer chaque objet juste avant son dessin.
struct ObjectWatcher : Ogre::RenderObjectListener {
    void notifyRenderSingleObject(Ogre::Renderable* drawn, const Ogre::Pass*, const Ogre::AutoParamDataSource*, const Ogre::LightList*, bool) override {
        auto& meter = Meter::instance();
        if (!meter.isDetailed()) return;
        const Ogre::MovableObject* object = nullptr;
        if (const auto* part = dynamic_cast<const Ogre::SubEntity*>(drawn)) object = part->getParent();
        else if (const auto* own = dynamic_cast<const Drawable::Part*>(drawn)) object = &own->getOwner();
        else object = dynamic_cast<const Ogre::MovableObject*>(drawn);
        if (object) meter.mark(*object);
    }
};
} // namespace

Meter& Meter::instance() {
    static Meter meter;
    return meter;
}

void Meter::own(Ogre::Node& place, const AnimationNode& node) {
    place.getUserObjectBindings().setUserAny(kOwner, Ogre::Any(&node));
}

void Meter::watch(Ogre::SceneManager& scene) {
    static ObjectWatcher watcher;
    scene.addRenderObjectListener(&watcher);
}

void Meter::mark(const Ogre::MovableObject& object) {
    for (const auto* place = object.getParentNode(); place; place = place->getParent()) {
        const auto& owner = place->getUserObjectBindings().getUserAny(kOwner);
        if (!owner.has_value()) continue;
        open(Objects, Ogre::any_cast<const AnimationNode*>(owner)->getName());
        return;
    }
    open(Objects, "(editor)");
}

int Meter::lineOf(Track track, const std::string& name) {
    // Ce qu'un nœud dessine compte avec ce qu'il calcule.
    const Track kept = track == Objects ? Nodes : track;
    const auto [place, isNew] = mPlaces[kept].try_emplace(name, static_cast<int>(mLines.size()));
    if (isNew) {
        // Une ligne oubliée laisse sa place.
        const auto free = std::find_if(mLines.begin(), mLines.end(), [](const Line& l) { return l.name.empty(); });
        if (free != mLines.end()) place->second = static_cast<int>(free - mLines.begin());
        else mLines.emplace_back();
        auto& line = mLines[place->second];
        line = {};
        line.name = name;
        line.track = kept;
    }
    return place->second;
}

GLuint Meter::stamp() {
    auto& queries = mQueries[mSlot];
    auto& pending = mPending[mSlot];
    if (pending.used == static_cast<int>(queries.size())) {
        queries.resize(queries.size() + 64);
        gl::GenQueries(64, queries.data() + queries.size() - 64);
    }
    const GLuint query = queries[pending.used++];
    gl::QueryCounter(query, GL_TIMESTAMP);
    return query;
}

void Meter::open(Track track, const std::string& name) {
    if (!mStarted) return;
    auto& now = mOpen[track];
    const int line = lineOf(track, name);
    if (now.line == line) return;
    // Le même repère ferme un moment et ouvre le suivant.
    const GLuint at = stamp();
    const auto time = Clock::now();
    if (now.line >= 0) {
        mPending[mSlot].moments.push_back({now.line, now.from, at});
        if (track != Objects) mLines[now.line].cpuNow += std::chrono::duration<double, std::milli>(time - now.since).count();
    }
    now = {line, at, time};
}

void Meter::close(Track track) {
    auto& now = mOpen[track];
    mPending[mSlot].moments.push_back({now.line, now.from, stamp()});
    if (track != Objects) mLines[now.line].cpuNow += std::chrono::duration<double, std::milli>(Clock::now() - now.since).count();
    now.line = -1;
}

void Meter::readBack(GLsizei width, GLsizei height, GLenum format, GLenum type) {
    const GLuint before = mStarted ? stamp() : 0;
    glReadPixels(0, 0, width, height, format, type, nullptr);
    if (mStarted) mPending[mSlot].pauses.push_back({-1, before, stamp()});
}

void Meter::beginFrame() {
    gl::load();
    const auto now = Clock::now();
    if (mBefore != Clock::time_point{}) mInterval = std::chrono::duration<float, std::milli>(now - mBefore).count();
    mBefore = mStart = now;
    mSlot = static_cast<int>(++mCount % kDelay);
    if (mPending[mSlot].waiting) collect(mSlot);
    mPending[mSlot] = {};
    mPending[mSlot].start = stamp();
    mStarted = true;
}

void Meter::endFrame() {
    if (!mStarted) return;
    for (int track = 0; track < kTracks; ++track) stop(static_cast<Track>(track));
    auto& pending = mPending[mSlot];
    pending.end = stamp();
    pending.waiting = true;
    mCursor = static_cast<int>(mCount % kKept);
    pending.cursor = mCursor;
    const float cpu = std::chrono::duration<float, std::milli>(Clock::now() - mStart).count();
    mCpuHistory[mCursor] = cpu;
    mGpuHistory[mCursor] = mFrame.gpu;          // en attendant la vraie valeur
    mIntervals[mCursor] = mInterval;
    mFrame.cpu += (cpu - mFrame.cpu) * 0.1f;
    for (auto& line : mLines) {
        line.cpuThen[mSlot] = line.cpuNow;
        line.cpuNow = 0.0;
        line.gpuNow[mSlot] = 0.0;
    }
    mStarted = false;
}

void Meter::collect(int slot) {
    auto& pending = mPending[slot];
    const auto read = [](GLuint query) { GLuint64 value = 0; gl::GetQueryObjectui64v(query, GL_QUERY_RESULT, &value); return value; };
    GLuint ready = 0;
    gl::GetQueryObjectuiv(pending.end, GL_QUERY_RESULT_AVAILABLE, &ready);
    if (!ready) return;                         // la carte a plus de trois images de retard : on ne l'attend pas
    std::vector<std::pair<GLuint64, GLuint64>> pauses;
    for (const auto& pause : pending.pauses) pauses.emplace_back(read(pause.from), read(pause.to));
    /// Le temps entre deux repères, sans l'attente qui suit une lecture.
    const auto worked = [&](GLuint first, GLuint last) {
        const GLuint64 from = read(first), to = read(last);
        GLuint64 waited = 0;
        for (const auto& [begun, ended] : pauses) if (begun >= from && ended <= to) waited += ended - begun;
        return static_cast<double>(to - from - waited) * 1e-6;
    };
    const auto whole = static_cast<float>(worked(pending.start, pending.end));
    mGpuHistory[pending.cursor] = whole;
    mFrame.gpu += (whole - mFrame.gpu) * 0.1f;
    for (const auto& moment : pending.moments)
        mLines[moment.line].gpuNow[slot] += worked(moment.from, moment.to);
    if (pending.moments.empty()) return;
    for (auto& line : mLines) {
        if (line.name.empty()) continue;
        const auto cpu = static_cast<float>(line.cpuThen[slot]), gpu = static_cast<float>(line.gpuNow[slot]);
        if (cpu == 0.0f && gpu == 0.0f) {
            if (++line.idle > 2 * kKept) {      // plus rien depuis longtemps : nœud supprimé
                mPlaces[line.track].erase(line.name);
                line = {};
                continue;
            }
        } else {
            line.idle = 0;
        }
        line.cpu += (cpu - line.cpu) * 0.1f;
        line.gpu += (gpu - line.gpu) * 0.1f;
        line.cpuTop = std::max(cpu, line.cpuTop * 0.995f);
        line.gpuTop = std::max(gpu, line.gpuTop * 0.995f);
        line.history[pending.cursor] = cpu + gpu;
    }
}

const Meter::Line* Meter::getHeaviest(Track track) const {
    const Line* top = nullptr;
    for (const auto& line : mLines)
        if (!line.name.empty() && line.track == track && (!top || line.cost() > top->cost())) top = &line;
    return top;
}

void Meter::clear() {
    mLines.clear();
    for (auto& places : mPlaces) places.clear();
    for (auto& open : mOpen) open = {};
    for (auto& pending : mPending) pending.moments.clear();
    mFrame = {};
    mCpuHistory = mGpuHistory = mIntervals = {};
}

void Meter::release() {
    for (auto& queries : mQueries) {
        if (!queries.empty()) gl::DeleteQueries(static_cast<GLsizei>(queries.size()), queries.data());
        queries.clear();
    }
    for (auto& pending : mPending) pending = {};
}

} // namespace bbfx
