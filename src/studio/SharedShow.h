#pragma once

#include "StageState.h"
#include "../network/ShowLink.h"

#include <array>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace bbfx {

class PerformanceModePanel;

/// Ce que plusieurs BBFx partagent d'un spectacle : lecture, section, scène, accords, faders choisis, pupitre de
/// lumière et PANIC. Un seul PC tient les vraies lampes : celui qui mène, s'il leur envoie. Lit l'état de ce Studio quand il mène, l'applique quand il suit (ShowLink porte les lignes).
class SharedShow {
public:
    explicit SharedShow(PerformanceModePanel& stage);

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
    void keep(const nlohmann::json& order);
    nlohmann::json faderLine(int index, float part) const { return {{"fader", {index, part}}}; }

    PerformanceModePanel& mStage;
    ShowLink mLink;
    StageState mTold;
    std::array<bool, 8> mToldShared{};  // faders déjà partagés à l'image d'avant
    nlohmann::json mKept = nlohmann::json::object();    // ordres reçus pendant un export, tenus à sa fin
    std::map<int, nlohmann::json> mKeptFaders;
    std::uint64_t mToldLight = 0;       // gestes du pupitre déjà transmis
    bool mToldLamps = false;            // ceux qui suivent savent que ce PC tient les lampes
};

} // namespace bbfx
