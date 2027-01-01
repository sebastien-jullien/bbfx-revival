-- Template: Small Concert
-- Description: A club stage with moving heads, washes and blinders, all on one DMX universe
-- BPM: 120
--
-- Adresses rondes, à recopier sur les appareils : lyres 1, 17… 81 ; washes 101… 149 ; blinders 201… 207.
local M = 20                       -- unités par mètre
local show = require("show").new("Small Concert", { about = "A club stage: six beams behind the band, four washes above it, four blinders for the choruses, on a single DMX universe", look = { exposure = 1, bloom = 0.35, vignette = 0.3, grain = 0.06 } })
show:add("MusicNode", "music", { kick_fall = 0.2, snare_fall = 0.25 })
show:add("EnvironmentNode", "club", { surroundings = "studio_rim", strength = 0.012, ambient = { 0.002, 0.002, 0.003 }, floor = "Polished Concrete", floor_height = -0.62 * M, floor_size = 700, floor_mirror = 0.3 })
show:add("FogNode", "haze", { fog_type = "exp", density = 0.001, color = { 0.0015, 0.002, 0.004 }, dust = 1.4 })

-- ── Le plateau et le groupe ──
local function put(name, mesh, x, y, z, turn) show:add("SceneObjectNode", name, { mesh_file = "stage_" .. mesh .. ".mesh", position = { x * M, y * M, z * M }, rotation = { 0, turn or 0, 0 }, scale = { M, M, M } }) end
put("deck", "floor", 0, 0, 0)
put("front riser", "riser", 0, 0, -1.5)
put("back riser", "riser", 0, 0, -2.5)
put("drums", "drums", 0, 0.4, -2)
put("drummer", "drummer", 0, 0.4, -2)
put("singer", "singer", -0.5, 0, 1.7)
put("guitarist", "guitarist", -2.5, 0, 0.6, 18)
put("bassist", "guitarist", 2.6, 0, 0.4, -22)
put("guitar amp", "amp", -2.9, 0, -1.9, 10)
put("bass amp", "amp", 2.9, 0, -1.9, -10)
put("left monitor", "monitor", -0.9, 0, 2.9, 190)
put("right monitor", "monitor", 0.9, 0, 2.9, 170)
-- Le premier rang, sur le sol de la salle, de dos.
for i, at in ipairs({ { 1, -3.6, 5.2 }, { 2, -2.5, 5.5 }, { 4, -1.5, 5.1 }, { 3, -0.3, 5.6 }, { 1, 0.8, 5.2 }, { 2, 2.0, 5.5 }, { 3, 3.1, 5.1 }, { 4, 4.1, 5.6 } }) do
    show:add("SceneObjectNode", "guest " .. i, { mesh_file = "stage_spectator_" .. at[1] .. ".mesh", material = "Matter/Matte Black", position = { at[2] * M, -0.62 * M, at[3] * M }, rotation = { 0, 172 + (i * 7) % 17, 0 }, scale = { M, M, M } })
end

-- ── Le pont et les lampes ──
show:add("TrussNode", "bridge", { shape = "arch", length = 8.6, height = 5, finish = "black", position = { 0, 0, -3.2 * M } })
local BAR = 4.68 * M              -- le bas de la poutre
show:add("FixtureNode", "beams", { profile = "bbfx/beam-head", mode = "16 channels", count = 6, facing = "up", spacing = 1.45, position = { 0, 0, -3.55 * M }, order = "mirror", tilt = 14, fan = 46, zoom = 0.06, air = 2.2, color = { 0.42, 0.68, 1 }, universe = 1, channel = 1 })
show:add("FixtureNode", "washes", { profile = "bbfx/wash-head", mode = "16 channels", count = 4, facing = "down", spacing = 2.1, position = { 0, BAR, -3.2 * M }, tilt = 24, zoom = 0.45, air = 0.7, color = { 1, 0.5, 0.16 }, shadow = true, universe = 1, channel = 101 })
show:add("FixtureNode", "blinders", { profile = "bbfx/blinder-2", mode = "2 channels", count = 4, facing = "front", spacing = 2.1, position = { 0, 5.32 * M, -3.1 * M }, tilt = -14, afterglow = 0.3, universe = 1, channel = 201 })

show:add("LightPatternNode", "chase", { pattern = "run", grain = "fixture", direction = "one after the other", order = "outward", size = 0.35, tail = 0.5, speed = 0.25, level = 0.7 })
show:add("LightPatternNode", "pulse", { pattern = "clouds", grain = "fixture", size = 0.5, amount = 0.8, speed = 0.05, level = 0.5 })
show:add("LightPatternNode", "hits", { pattern = "run", grain = "fixture", direction = "one after the other", order = "outward", drive = "hit", hit_by = "snare", size = 0.35, tail = 0.4, speed = 1, fall = 0.8 })
show:link("chase.light", "beams.light")
show:link("pulse.light", "washes.light")
show:link("hits.light", "blinders.light")

show:add("ShotNode", "camera", { kind = "travel", from = { -40, 26, 206 }, to = { 34, 34, 186 }, look = { 0, 50, -30 }, lens = 46, beats = 64, after = "back and forth", ease = "smooth", punch_size = 0.03 })
show:link("music.kick", "camera.punch")

show:group("The rig", "Beams from address 1, washes from 101, blinders from 201: one universe, one cable. Change a model or a number of lamps in the Inspector, and check the addresses in the panel Lights.", { "beams", "washes", "blinders", "bridge" })
show:group("What moves", "A chase on the beams, a slow breath on the washes, the snare on the blinders.", { "chase", "pulse", "hits" })
show:group("The band", "Replace them with your own objects: the lamps stay where they are.", { "singer", "guitarist", "bassist", "drummer", "drums" })
show:try("Press F5, then the pads Verse, Chorus and Bridge: each look fades in over four beats. F5 again comes back here.", "beams", "washes", "blinders")
show:try("Set the figure of the beams to wave or eight, and its size to 30.", "beams")
show:pads({ { "Verse", "look:Verse", hue = 0.08 }, { "Chorus", "look:Chorus", hue = 0.58 }, { "Bridge", "look:Bridge", hue = 0.62 }, { "Flash", "flash:1", hue = 0.12 }, { "Blackout", "blackout", hue = 0 } })

local AMBER, STEEL, DEEP = { 1, 0.5, 0.16 }, { 0.42, 0.68, 1 }, { 0.1, 0.22, 1 }
-- La vignette d'un look : un point par lampe, x, y, couleur ; blinders en haut, washes dessous, lyres au sol.
local function dots(blinders, washes, beams)
    local out = {}
    for _, x in ipairs({ 19, 40, 60, 81 }) do table.insert(out, { x, 8, blinders }) table.insert(out, { x, 20, washes }) end
    for _, x in ipairs({ 14, 29, 43, 57, 71, 86 }) do table.insert(out, { x, 92, beams }) end
    return out
end
local document = show:document()
document.guide = {
    { title = "Set your lamps", panel = "Lights/Rig", nodes = { "beams", "washes", "blinders" }, text = "The lamps of this stage are house models. Yours have their own channels: in the panel Lights, tab Rig, right-click a line, then Change the model. Choose the mode shown on the screen of the lamp.\n\nThen give each lamp its address. The beams start at 1, the washes at 101 and the blinders at 201; the button Patch sheet writes the whole list." },
    { title = "Send to the lamps", panel = "Lights/Boxes", text = "One universe, one box, one DMX cable from lamp to lamp. In the panel Lights, tab Boxes, press Look for boxes, then Use it. No answer? Press Add a box and write the address shown on its screen.\n\nThen press Send to the lamps. Nothing leaves this PC before that." },
    { title = "Nothing lights up?", panel = "Lights/Rig", text = "At the top of the panel Lights, the bar says what stops the lamps: no box, another network, a blackout.\n\nIn the tab Rig, Locate lights one line fully. If a real lamp stays dark then, check its address, its mode and its cable." },
}
document.rig = {
    fade = 4, universes = { { universe = 1, name = "Stage", protocol = "artnet", remote = 0 } },
    looks = {
        { name = "Verse", nodes = { beams = { dimmer = 0.35, color = AMBER, fan = 20, tilt = 4, figure_size = 0 }, washes = { dimmer = 0.9, color = AMBER, tilt = 24 }, blinders = { dimmer = 0 }, chase = { level = 0.7 } } },
        { name = "Chorus", nodes = { beams = { dimmer = 1, color = STEEL, fan = 70, tilt = 20, figure_size = 18 }, washes = { dimmer = 1, color = AMBER, tilt = 40 }, blinders = { dimmer = 1 }, chase = { level = 0.4 } } },
        { name = "Bridge", nodes = { beams = { dimmer = 0.8, color = DEEP, fan = -40, tilt = 8, figure_size = 6 }, washes = { dimmer = 0.5, color = AMBER, tilt = 20 }, blinders = { dimmer = 0 }, chase = { level = 0.9 } } },
    },
    lookPictures = { Verse = dots(0x201408, 0xF0B060, 0x90683A), Chorus = dots(0xFFE0B0, 0xFFBC70, 0xACD8FF), Bridge = dots(0x080C20, 0x9C7038, 0x5880F0) },
}
return document
