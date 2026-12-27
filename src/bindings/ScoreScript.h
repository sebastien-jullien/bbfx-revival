#pragma once

#include "../core/Score.h"

#include <nlohmann/json_fwd.hpp>

#include <string>

namespace bbfx {

/// La partition écrite à la main, en Lua (OBJ-360-125). Les mesures se comptent à partir de 1,
/// comme sur la timeline ; une section sans `bar` suit la précédente.
///
///     bbfx.score.write({
///         { name = "Intro", bars = 8, scene = "Tunnel" },
///         { name = "Drop", bars = 16, scene = "Reactor", transition = "flash", beats = 1,
///           shots = { { "cam_low", bar = 1 }, { "cam_orbit", bar = 5 } }, patterns = { drums = "B" } },
///     }, {
///         { "effect:Glitch", on = "kick", section = "Drop", every = true },
///         { "blackout", section = "Drop", bar = 16 },
///     })
///
/// Lève une exception qui dit quelle ligne ne va pas.
Score scoreFromScript(const nlohmann::json& sections, const nlohmann::json& cues);

/// La même écriture, à partir de la partition ouverte : la coller dans un script la redonne.
std::string scoreToScript(const Score& score);

} // namespace bbfx
