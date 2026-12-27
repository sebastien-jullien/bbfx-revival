#pragma once

#include "StageState.h"
#include "../network/ShowLink.h"

#include <array>
#include <functional>
#include <string>
#include <vector>

namespace bbfx {

class PerformanceModePanel;
class TimelinePanel;

/// Ce que plusieurs BBFx partagent d'un spectacle : lecture, section, scène, accords, faders choisis et
/// PANIC. Lit l'état de ce Studio quand il mène, l'applique quand il suit (ShowLink porte les lignes).
class SharedShow {
public:
    SharedShow(PerformanceModePanel& stage, TimelinePanel& timeline);

    ShowLink& getLink() { return mLink; }
    /// Juste après que la lecture a avancé : le battement est celui de cet instant.
    void tellClock();
    /// Une fois par image.
    void update();
    void tellPanic(bool all) { mLink.tell({{"panic", all}}); }
    /// PANIC demandé par celui qui mène.
    std::function<void(bool all)> onPanic;

    /// Faders que ceux qui suivent reçoivent. Gardés dans le projet.
    std::array<bool, 8> faders{};

    nlohmann::json toJson() const;
    void fromJson(const nlohmann::json& j);

private:
    void obey(const nlohmann::json& order);
    nlohmann::json faderLine(int index, float part) const { return {{"fader", {index, part}}}; }

    PerformanceModePanel& mStage;
    TimelinePanel& mTimeline;
    ShowLink mLink;
    StageState mTold;
};

} // namespace bbfx
