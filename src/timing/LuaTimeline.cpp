#include "LuaTimeline.h"

#include <algorithm>
#include <cmath>
#include <iostream>

#include "../bindings/LuaCall.h"

namespace bbfx {

void LuaTimeline::addKey(float t, float value, const std::string& easing) {
    Key k{ std::max(0.0f, t), value, easing };
    auto it = std::upper_bound(mKeys.begin(), mKeys.end(), k,
        [](const Key& a, const Key& b) { return a.time < b.time; });
    mKeys.insert(it, k);
}

void LuaTimeline::addEvent(float t, sol::main_function cb) {
    t = std::max(0.0f, t);
    mEvents.push_back(Event{t, std::move(cb), passed(t)});
}

void LuaTimeline::seek(float t) {
    mCurrent = std::clamp(t, 0.0f, mDuration);
    for (auto& e : mEvents) e.fired = passed(e.time);
}

void LuaTimeline::setSpeed(float s) {
    const bool turned = backwards() != (s < 0.0f);
    mSpeed = s;
    if (turned) for (auto& e : mEvents) if (e.time != mCurrent) e.fired = passed(e.time);
}

void LuaTimeline::play() {
    if (!mPlaying && !mLoop && mCurrent == (backwards() ? 0.0f : mDuration)) seek(backwards() ? mDuration : 0.0f);
    mPlaying = true;
}

float LuaTimeline::evaluateEasing(const sol::table& lib,
                                     const std::string& name, float t) {
    if (name.empty() || name == "linear") return t;
    auto fn = lib.get<sol::optional<sol::function>>(name);
    if (!fn) return t;
    const sol::protected_function_result done = (*fn)(t);
    if (!done.valid()) {
        const sol::error error = done;
        std::cerr << "[LuaTimeline] easing '" << name << "' failed: " << error.what() << std::endl;
        return t;
    }
    return done.get_type() == sol::type::number ? done.get<float>() : t;
}

float LuaTimeline::getValue(const sol::table& easingLua) const {
    if (mKeys.empty()) return 0.0f;
    if (mKeys.size() == 1) return mKeys.front().value;
    if (mCurrent <= mKeys.front().time) return mKeys.front().value;
    if (mCurrent >= mKeys.back().time)  return mKeys.back().value;
    // Find bracketing keys.
    for (size_t i = 0; i + 1 < mKeys.size(); ++i) {
        const auto& a = mKeys[i];
        const auto& b = mKeys[i + 1];
        if (mCurrent >= a.time && mCurrent <= b.time) {
            float span = b.time - a.time;
            if (span <= 0.0f) return a.value;
            float u = (mCurrent - a.time) / span;
            return a.value + (b.value - a.value) * evaluateEasing(easingLua, b.easing, u);
        }
    }
    return mKeys.back().value;
}

void LuaTimeline::collect(std::vector<sol::main_function>& due) {
    for (auto& e : mEvents) {
        if (e.fired || (backwards() ? e.time < mCurrent : e.time > mCurrent)) continue;
        e.fired = true;
        due.push_back(e.cb);
    }
}

void LuaTimeline::update(float dt) {
    if (!mPlaying) return;
    mCurrent += dt * mSpeed;
    const float over = backwards() ? -mCurrent : mCurrent - mDuration;
    std::vector<sol::main_function> due;
    if (over >= 0.0f) {
        mCurrent = backwards() ? 0.0f : mDuration;
        collect(due);
        if (mLoop) {        // le tour suivant part de l'autre bout, avec ce qui dépassait
            seek(backwards() ? mDuration : 0.0f);
            const float inside = std::fmod(over, mDuration);
            mCurrent = backwards() ? mDuration - inside : inside;
        } else {
            mPlaying = false;
        }
    }
    collect(due);
    // En dernier : une fonction peut ajouter ou effacer des événements, et déplacer la tête.
    for (const auto& cb : due) callLua(cb, "bbfx.timeline");
}

} // namespace bbfx
