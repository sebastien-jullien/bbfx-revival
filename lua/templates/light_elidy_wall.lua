-- Template: ELIDY Wall
-- Description: Two ELIDY Wall panels behind a singer, addressed and ready to send
-- BPM: 120
--
-- Une alimentation par panneau, 225 canaux chacune : 1.1 et 1.226. Un troisième panneau se pose avec Lamps = 3, et ouvre
-- l'univers 2. Rien ne part tant que l'utilisateur n'a pas donné l'adresse de son boîtier puis son accord (panneau Lights).
local M = 20                       -- unités par mètre
local show = require("show").new("ELIDY Wall", { about = "Two LED panels behind a singer, on one Art-Net universe: one power supply each, at 1.1 and 1.226", look = { exposure = 1.2, bloom = 0.35, vignette = 0.3, grain = 0.08 } })
show:add("MusicNode", "music", { kick_fall = 0.25 })
show:add("EnvironmentNode", "room", { surroundings = "studio_softbox", strength = 0.02, ambient = { 0.0014, 0.001, 0.0008 }, floor = "Polished Concrete", floor_height = 0, floor_size = 500, floor_mirror = 0.55 })
show:add("FogNode", "haze", { fog_type = "exp", density = 0.0011, color = { 0.003, 0.002, 0.0012 }, dust = 0.7 })

local WALL = { 0, 1.72 * M, -1.3 * M }
show:add("TrussNode", "gate", { shape = "arch", length = 2.5, height = 2.6, width = 0.22, finish = "black", position = { WALL[1], 0, WALL[3] - 5 } })
show:add("FixtureNode", "panels", { profile = "ereimul/elidy-wall", mode = "Pixel Engine", count = 2, columns = 2, layout = "wall", facing = "front", spacing = 0, position = WALL, universe = 1, channel = 1, afterglow = 0.15, air = 0.25, shadow = true })
local function put(name, mesh, x, z, turn) show:add("SceneObjectNode", name, { mesh_file = "stage_" .. mesh .. ".mesh", position = { x * M, 0, z * M }, rotation = { 0, turn or 0, 0 }, scale = { M, M, M } }) end
put("singer", "singer", -0.32, 0, 12)
put("monitor", "monitor", -0.2, 1.25, 186)
put("amp", "amp", 1.75, -0.9, -14)

-- Quatre dessins au choix : un look en allume un et éteint les autres. L'anneau de chaque coup passe par-dessus.
show:add("LightPatternNode", "sun", { pattern = "discs", speed = 0, tail = 0.4, size = 0.7, amount = 0.3 })
show:add("LightPatternNode", "blinds", { pattern = "bars", turn = 90, number = 3, size = 0.5, tail = 0.15, speed = 0.125, level = 0 })
show:add("LightPatternNode", "embers", { pattern = "sparkle", amount = 0.14, tail = 0.5, fall = 2, speed = 0.25, level = 0 })
show:add("LightPatternNode", "veil", { pattern = "clouds", size = 0.7, amount = 0.7, speed = 0.06, level = 0.35 })
show:add("LightPatternNode", "ring", { pattern = "discs", ring = true, drive = "hit", hit_by = "kick", blend = "add", speed = 0.6, tail = 0.25, fall = 0.6 })
for _, layer in ipairs({ "sun", "blinds", "embers", "veil", "ring" }) do show:link(layer .. ".light", "panels.light") end
show:drive("music.low", "sun.size", 0.7, 0.78)

show:add("ShotNode", "camera", { kind = "orbit", radius = 74, angle = -17, turn = 14, height = -9, look = { -2, 1.2 * M, WALL[3] * 0.4 }, lens = 46, beats = 64, after = "back and forth", ease = "smooth", punch_size = 0.03 })
show:link("music.kick", "camera.punch")

show:group("The panels", "Two ELIDY Wall panels, one PSX9 power supply each. Pixel Engine: 225 channels, Artnet.Universe 0, DMX.Addr 1 on the left and 226 on the right, seen from the audience.", { "panels", "gate" })
show:group("What they show", "Each layer covers the one before. The looks of the desk turn them on and off.", { "sun", "blinds", "embers", "veil", "ring" })
show:group("The room", "The haze carries the light: without it, only the panels show.", { "haze", "room", "singer", "monitor", "amp" })
show:try("Press F5, then the pads Sun, Blinds, Embers and Full: each one is a look kept in the light desk. F5 again comes back here.", "panels")
show:try("In the Inspector, set Lamps to 4: the wall grows, and the two new panels take universe 2. Their PSX9 are set to Artnet.Universe 1, with DMX.Addr 1 and 226 again.", "panels")
show:pads({ { "Sun", "look:Sun", hue = 0.08 }, { "Blinds", "look:Blinds", hue = 0.1 }, { "Embers", "look:Embers", hue = 0.04 }, { "Full", "look:Full", hue = 0.13 }, { "Blackout", "blackout", hue = 0 } })

local function look(name, levels) return { name = name, nodes = { sun = { level = levels[1] }, blinds = { level = levels[2] }, embers = { level = levels[3] }, veil = { level = levels[4] } } } end
local function dots(rgb) return { { 31, 50, rgb }, { 69, 50, rgb } } end           -- la vignette d'un look : un point par lampe, x, y, couleur
local document = show:document()
-- Les pages du guide, avant les groupes et les essais. Les mots du PSX9 sont ceux de son écran.
document.guide = {
    { title = "Set the PSX9", nodes = { "panels" }, text = "One PSX9 for each panel. On both screens:\n- Patch Mode: 1x Big/Wall\n- Animation Maker > Mode: Off\n- Pixel Engine > Mode: 225 channels\n- Pixel Engine > Artnet.Universe: 0\n\nPixel Engine > DMX.Addr: 1 for the panel on the left, seen from the audience, 226 for the one on the right." },
    { title = "Send to the panels", panel = "Lights/Boxes", text = "Plug this PC and both PSX9 into the same network. In the panel Lights, tab Boxes, press Look for boxes, then Use it for each PSX9: one line each, both on universe 1.\n\nNo answer? This PC needs an address that starts like the one shown in Network > IP address: 2.0.0.1, with the mask 255.0.0.0, for instance.\n\nThen press Send to the lamps." },
    { title = "Nothing lights up?", panel = "Lights/Boxes", text = "At the top of the panel Lights, the bar says what stops the lamps on this side. The rest is on the PSX9:\n- Test > Test Full lights the panel without this PC. If it stays dark, look at its cables and its power supply.\n- Utility > Data In says what the Pixel Engine receives. None: the network, the universe, or Artnet in Pixel Engine > Source. DMX or sACN: another source plays too, unplug it.\n- Setup > Rotation turns a panel hung upside down." },
}
document.rig = {
    fade = 2, universes = { { universe = 1, name = "ELIDY panels", protocol = "artnet", remote = 0 } },
    looks = { look("Sun", { 1, 0, 0, 0.35 }), look("Blinds", { 0, 1, 0, 0 }), look("Embers", { 0, 0, 1, 0 }), look("Full", { 0, 0, 0, 0 }) },
    lookPictures = { Sun = dots(0xE8A860), Blinds = dots(0xB07838), Embers = dots(0x6A4420), Full = dots(0xFFC880) },
}
return document
