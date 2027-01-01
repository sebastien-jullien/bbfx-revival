#pragma once

#include "../../core/Language.h"
#include "../OutputManager.h"
#include "../commands/CommandManager.h"

#include <memory>
#include <optional>

namespace bbfx {

/// Rend annulable ce qu'un panneau change dans la projection, bouton ou glissé : un glissé compte pour un geste.
/// Ce que des nœuds changent pendant ce temps n'en fait pas partie.
class ProjectionGesture {
public:
    /// Avant, puis après le dessin du panneau.
    void begin(const OutputManager& outputs) { mFrame = outputs.getProjection(); }
    void end(OutputManager& outputs) {
        const auto now = outputs.getProjection();
        if (!now.sameThings(mFrame)) mBefore.reset();       // une sortie ou une zone vient de partir
        else if (!mBefore && !(now == mFrame)) mBefore = mFrame;
        if (!mBefore || ImGui::IsAnyItemActive()) return;
        const auto before = *std::exchange(mBefore, std::nullopt);
        if (now == before) return;
        CommandManager::instance().execute(std::make_unique<LambdaCommand>(tr("Edit projection"),
            [&outputs, now] { outputs.setProjection(now); }, [&outputs, before] { outputs.setProjection(before); }));
    }

    /// Les réglages tels qu'ils étaient avant le dessin du panneau.
    const OutputManager::Projection& atStart() const { return mFrame; }

private:
    OutputManager::Projection mFrame;
    std::optional<OutputManager::Projection> mBefore;
};

} // namespace bbfx
