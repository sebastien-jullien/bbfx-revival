#pragma once

#include <algorithm>
#include <string>
#include <vector>
#include <map>
#include <nlohmann/json_fwd.hpp>

namespace bbfx {

enum class InterpolationMode { Step, Linear, Smooth, EaseIn, EaseOut, Bezier };

struct Keyframe {
    bool operator==(const Keyframe&) const = default;
    float beat = 0.0f;
    float value = 0.0f;
    InterpolationMode mode = InterpolationMode::Linear;
    float tangentInBeat = -0.5f, tangentInValue = 0.0f;
    float tangentOutBeat = 0.5f, tangentOutValue = 0.0f;
};

struct AutomationLane {
    std::string id;
    std::string nodeName;
    std::string portName;
    std::string displayName;
    float hue = 0.0f;
    bool muted = false;
    bool collapsed = false;
    bool armed = false;
    float minVal = 0.0f;
    float maxVal = 1.0f;
    std::vector<Keyframe> keyframes;  // Always sorted by beat

    /// Élargit la plage pour qu'une valeur y tienne.
    void include(float value) { minVal = std::min(minVal, value); maxVal = std::max(maxVal, value); }
};

struct CueMarker {
    float beat = 0.0f;
    std::string name;
};

struct TriggerEvent {
    float beat = 0.0f;
    std::string action;
};

struct LoopRegion {
    bool active = false;
    float startBeat = 0.0f;
    float endBeat = 8.0f;
};

class AutomationData {
public:
    std::vector<AutomationLane> lanes;
    std::vector<CueMarker> cueMarkers;
    std::vector<TriggerEvent> triggerEvents;
    LoopRegion loopRegion;
    unsigned edits = 0;     ///< change à chaque geste sur les pistes, les images clés ou les repères ; pas enregistré

    /// Evaluate the interpolated value for a lane at a given beat position.
    float evaluate(const AutomationLane& lane, float beat) const;

    /// Serialization
    nlohmann::json toJson() const;
    void fromJson(const nlohmann::json& j);

    /// Insert a keyframe maintaining sorted order. Returns the insertion index. Posée au temps d'une autre, elle passe
    /// après : l'ancienne reste l'arrivée de la courbe, la nouvelle en est le départ.
    static int insertKeyframe(AutomationLane& lane, const Keyframe& kf);
    /// Range des images clés par temps ; celles du même temps gardent leur ordre.
    static void sort(std::vector<Keyframe>& keyframes);

    /// Retire d'une prise les points qu'une droite remplace à `part` de la plage près.
    /// Ceux de `before`, d'avant la prise, restent tous.
    static void thinTake(AutomationLane& lane, const std::vector<Keyframe>& before, float part = 0.01f);
};

// String conversion for InterpolationMode
const char* interpolationModeToString(InterpolationMode mode);
InterpolationMode interpolationModeFromString(const std::string& s);

} // namespace bbfx
