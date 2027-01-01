#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include <sol/sol.hpp>

namespace bbfx {

/// v3.5 Lot N — generic keyframe + event timeline exposed to Lua.
///
/// A timeline stores an ordered list of (time, value) keyframes and a
/// separate list of (time, callback) events. It advances when `update(dt)`
/// is called, interpolates between adjacent keys using a named easing
/// function (from lua/plugin/easing.lua), and fires every event whose
/// time is crossed during the step (once per loop cycle), dans le sens où
/// va la tête de lecture. Un événement placé là où elle part compte aussi.
///
/// Timelines are value-type; the Lua binding layer owns instances via a
/// shared_ptr wrapper so handles survive across frames.
class LuaTimeline {
public:
    struct Key {
        float        time;
        float        value;
        std::string  easing;  // name from easing.lua; empty => linear
    };
    struct Event {
        float              time;
        sol::main_function cb;
        bool               fired = false;   ///< déjà passé dans ce tour
    };

    LuaTimeline() = default;

    // ── Configuration --------------------------------------------------
    void setDuration(float seconds)  { mDuration = std::max(0.001f, seconds); }
    void setLoop    (bool enabled)    { mLoop = enabled; }
    /// Une vitesse négative joue à l'envers.
    void setSpeed   (float s);

    // ── Content --------------------------------------------------------
    /// Insert a keyframe; keeps the internal list sorted by time.
    void addKey(float t, float value, const std::string& easing);
    void addEvent(float t, sol::main_function cb);
    void clearKeys()   { mKeys.clear(); }
    void clearEvents() { mEvents.clear(); }

    // ── Transport ------------------------------------------------------
    /// Arrivée au bout, sans boucle, elle repart de l'autre.
    void play();
    void pause()          { mPlaying = false; }
    void stop()           { mPlaying = false; seek(0.0f); }
    /// Les événements qui restent devant la tête de lecture sonneront, même s'ils avaient déjà sonné.
    void seek(float t);
    bool isPlaying() const { return mPlaying; }
    float getCurrentTime() const { return mCurrent; }
    float getDuration()    const { return mDuration; }
    float getSpeed()       const { return mSpeed; }

    // ── Sampling -------------------------------------------------------
    /// Valeur à la tête de lecture, avec la courbe de la seconde des deux clés qui l'entourent ;
    /// 0 sans aucune clé. `easingLua` : la table de `lua/plugin/easing.lua`.
    float getValue(const sol::table& easingLua) const;

    /// Avance la tête de lecture de dt secondes, à la vitesse réglée, puis appelle les événements dépassés.
    void update(float dt);

    // Lua binding helpers
    static float evaluateEasing(const sol::table& lib,
                                 const std::string& name, float t);

private:
    bool backwards() const { return mSpeed < 0.0f; }
    /// Vrai pour un moment que la tête a déjà dépassé, dans le sens où elle va.
    bool passed(float t) const { return backwards() ? t > mCurrent : t < mCurrent; }
    /// Ajoute les événements que la tête vient d'atteindre.
    void collect(std::vector<sol::main_function>& due);

    std::vector<Key>   mKeys;    // sorted by time
    std::vector<Event> mEvents;
    float  mDuration = 10.0f;
    float  mCurrent  = 0.0f;
    float  mSpeed    = 1.0f;
    bool   mLoop     = false;
    bool   mPlaying  = false;
};

} // namespace bbfx
