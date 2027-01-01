-- Template: Tube Installation
-- Description: Two arcs of standing pixel tubes around a visitor, on five DMX universes
-- BPM: 120
--
-- Un tube de deux mètres, 32 cellules de couleur, prend 96 canaux : cinq par univers. Dix tubes devant (univers 1 et 2),
-- quinze derrière (univers 3 à 5).
local M = 20                       -- unités par mètre
local show = require("show").new("Tube Installation", { about = "Twenty-five standing tubes in two arcs around a visitor: 32 colored cells each, five tubes per universe", look = { exposure = 1, bloom = 0.4, vignette = 0.35, grain = 0.05 } })
show:add("MusicNode", "music", { kick_fall = 0.3 })
show:add("EnvironmentNode", "room", { surroundings = "studio_rim", strength = 0.008, ambient = { 0.0012, 0.0016, 0.0024 }, floor = "Black Mirror", floor_height = 0, floor_size = 700, floor_mirror = 0.9, floor_gloss = 1 })
show:add("FogNode", "haze", { fog_type = "exp", density = 0.0016, color = { 0.001, 0.0025, 0.004 }, dust = 0.8 })
show:add("SceneObjectNode", "visitor", { mesh_file = "stage_spectator_3.mesh", material = "Matter/Matte Black", position = { 6, 0, 4 }, rotation = { 0, 196, 0 }, scale = { M, M, M } })

-- Un demi-cercle est un pont cintré couché en arrière : son rayon vient de l'écart entre ses tubes, plantés dans un socle rond.
local ARCS = { { "front arc", 10, 0.9, 1 }, { "back arc", 15, 0.9, 3 } }
for _, arc in ipairs(ARCS) do
    local name, count, gap, universe = table.unpack(arc)
    local radius = gap * (count - 1) / math.pi
    show:add("TrussNode", name .. " base", { shape = "circle", section = "ladder", length = radius * 2, width = 0.1, arc = 186, finish = "black", position = { 0, 1.2, 0 }, rotation = { 0, 180, 0 } })
    show:add("FixtureNode", name, { profile = "bbfx/tube-2m", mode = "Pixels RGB, 96 channels", count = count, layout = "arch", facing = "inward", spacing = gap, pan = 90, position = { 0, 1.08 * M, 0 }, rotation = { -90, 0, 0 }, universe = universe, channel = 1, air = 1.2 })
end
local function on_all(layer) for _, arc in ipairs(ARCS) do show:link(layer .. ".light", arc[1] .. ".light") end end

local SEA, FOAM = { 0.05, 0.42, 1 }, { 0.75, 1, 0.92 }
show:add("LightPatternNode", "tide", { pattern = "wave", direction = "width", number = 2, size = 0.6, tail = 0.6, speed = 0.06, colors = "level", color = SEA, second = FOAM })
show:add("LightPatternNode", "wind", { pattern = "clouds", matter = "sheets", size = 0.5, amount = 0.6, speed = 0.08, level = 0, colors = "place", direction = "height", color = SEA, second = FOAM })
show:add("LightPatternNode", "rain", { pattern = "drops", direction = "height", size = 0.06, tail = 0.5, amount = 0.5, variety = 0.7, speed = 0.2, level = 0, color = FOAM, second = FOAM })
show:add("LightPatternNode", "shiver", { pattern = "wave", direction = "from an axis", plane = "top", drive = "hit", hit_by = "kick", blend = "add", size = 0.18, tail = 0.4, speed = 0.7, fall = 0.8, color = FOAM, second = FOAM })
for _, layer in ipairs({ "tide", "wind", "rain", "shiver" }) do on_all(layer) end

show:add("ShotNode", "camera", { kind = "orbit", radius = 150, angle = -16, turn = 32, height = -7, look = { 0, 0.95 * M, -20 }, lens = 48, beats = 128, after = "back and forth", ease = "smooth", punch_size = 0.02 })
show:link("music.kick", "camera.punch")

show:group("The tubes", "Five tubes per universe, 96 channels each: 1, 97, 193, 289 and 385. The front arc takes universes 1 and 2, the back arc 3 to 5.", { "front arc", "back arc", "front arc base", "back arc base" })
show:group("What crosses them", "Three patterns to choose from, and a shiver on every kick. The looks keep one of them.", { "tide", "wind", "rain", "shiver" })
show:group("The place", "A black floor doubles the tubes. The visitor gives the scale.", { "visitor", "room", "haze" })
show:try("Press F5, then the pads Tide, Wind and Rain. F5 again comes back here.", "tide", "wind", "rain")
show:try("Set the pan of an arc to 45: its tubes lean, the light keeps its way.", "front arc")
show:pads({ { "Tide", "look:Tide", hue = 0.6 }, { "Wind", "look:Wind", hue = 0.52 }, { "Rain", "look:Rain", hue = 0.45 }, { "Full", "look:Full", hue = 0.13 }, { "Blackout", "blackout", hue = 0 } })

local function look(name, a, b, c) return { name = name, nodes = { tide = { level = a }, wind = { level = b }, rain = { level = c } } } end
-- La vignette d'un look : un point par tube, x, y, couleur, d'un bout à l'autre des deux arcs.
local function dots(first, second)
    local out = {}
    for row, count in ipairs({ 15, 10 }) do
        for i = 1, count do table.insert(out, { math.floor(50 - (row == 1 and 42 or 27) * math.cos(math.pi * (i - 1) / (count - 1)) + 0.5), row == 1 and 38 or 62, i % 3 == 0 and first or second }) end
    end
    return out
end
local document = show:document()
local universes = {}
for i, name in ipairs({ "Front arc 1-5", "Front arc 6-10", "Back arc 1-5", "Back arc 6-10", "Back arc 11-15" }) do universes[i] = { universe = i, name = name, protocol = "artnet", remote = i - 1 } end
document.rig = { fade = 4, universes = universes, looks = { look("Tide", 1, 0, 0), look("Wind", 0, 1, 0), look("Rain", 0, 0, 1), look("Full", 0, 0, 0) },
    lookPictures = { Tide = dots(0xD8FFF4, 0x3E9CFF), Wind = dots(0x3E9CFF, 0x8CC8E0), Rain = dots(0xD8FFF4, 0x406058), Full = dots(0xFFFFFF, 0xFFFFFF) } }
document.guide = {
    { title = "Set the tubes", panel = "Lights/Rig", nodes = { "front arc", "back arc" }, text = "These tubes are house models: 32 cells of red, green and blue, 96 channels. For yours, in the panel Lights, tab Rig, right-click a line, then Change the model.\n\nThen give each tube its universe and its address: the button Patch sheet writes the whole list." },
    { title = "Send to the tubes", panel = "Lights/Boxes", text = "Five universes: one box with several outputs, or tubes that take the network themselves. In the panel Lights, tab Boxes, Choose their box sends the five universes to one address. For several boxes, press Look for boxes, then Use it on each one.\n\nThen press Send to the lamps. Nothing leaves this PC before that." },
    { title = "Nothing lights up?", panel = "Lights/Rig", text = "At the top of the panel Lights, the bar says what stops the lamps: no box, another network, a blackout.\n\nIn the tab Rig, Locate lights one line fully. If a real lamp stays dark then, check its address, its mode and its cable." },
}
return document
