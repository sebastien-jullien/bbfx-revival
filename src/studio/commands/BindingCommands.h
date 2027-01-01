#pragma once

#include "CommandManager.h"
#include "../../core/Language.h"
#include "../../midi/MidiLearnManager.h"

#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

namespace bbfx {

/// Remplace toutes les liaisons MIDI, d'un geste que Ctrl+Z défait : celles d'avant reviennent, et celles apprises depuis restent.
inline void changeBindings(const char* title, std::vector<MidiBinding> after) {
    auto& midi = MidiLearnManager::instance();
    midi.cancelLearn();
    const auto has = [](const std::vector<MidiBinding>& list, const MidiBinding& one) {
        return std::ranges::any_of(list, [&](const MidiBinding& other) { return other.target == one.target; });
    };
    CommandManager::instance().execute(std::make_unique<LambdaCommand>(tr(title),
        [after] { MidiLearnManager::instance().getBindings() = after; },
        [after, before = midi.getBindings(), has] {
            auto& bindings = MidiLearnManager::instance().getBindings();
            auto kept = before;
            for (const auto& one : bindings) if (!has(after, one) && !has(kept, one)) kept.push_back(one);
            bindings = std::move(kept);
        }));
}

} // namespace bbfx
