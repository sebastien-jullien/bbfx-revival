-- v390_lumiere_contenus.lua — les contenus de lumière : quinze scènes, quinze effets et le show « Lumière » (FIX-4200 à FIX-4299).

local T = require "tests.harness"
local light = dbg.light

local SCENES = { "amber_columns", "backlit_diamonds", "beam_cathedral", "crossing_corridor", "dancer_on_light", "festival_night", "light_rose", "lit_path", "nested_frames",
                 "rain_ceiling", "strip_arcs", "the_cage", "the_twist", "trio_in_haze", "warehouse" }
local EFFECTS = { "beam_ballet", "beam_fan", "blinder_hit", "chase_bars", "color_wash", "crossing_beams", "elidy_floor", "elidy_wall", "falling_drops", "gobo_forest",
                  "light_halo", "picture_in_the_haze", "spectrum_tubes", "strobe_bar", "tube_curtain" }

local function pack(folder, key) return require(folder .. "." .. key) end
--- Pose un contenu dans un projet neuf ; ses nœuds portent son nom devant le leur.
local function put(key)
    dbg.new() T.wait(4)
    dbg.preset(key)
    T.check("FIX-4200 " .. key .. " se pose", T.wait_until(function() return T.exists(key .. "_controls") end, 900))
    T.wait(8) T.ready(4)
end
--- Les appareils qui prennent les canaux d'un autre, allumés ou non.
local function rivals()
    local bad = {}
    for _, line in ipairs(light.patch().lines) do for _, other in ipairs(line.rivals) do bad[#bad + 1] = line.name .. " et " .. other end end
    return table.concat(bad, " ; ")
end
--- Les nœuds d'un contenu par nom, et ce que chaque sortie conduit : liste de { nœud, entrée }.
local function read(content)
    local nodes, leads = {}, {}
    for _, node in ipairs(content.nodes) do nodes[node.name] = node; leads[node.name] = {} end
    for _, link in ipairs(content.links) do if leads[link.from] then table.insert(leads[link.from], { link.to, link.toPort }) end end
    return nodes, leads
end

-- ── Adresses et curseurs ──────────────────────────────────────────────────

local function settled(folder, list)
    for _, key in ipairs(list) do if T.mine() then
        put(key)
        T.equal("FIX-4201 " .. key .. " : un canal, un appareil", rivals(), "")
        local outside = {}
        for _, node in ipairs(pack(folder, key).nodes) do
            local limits = {}
            for _, def in ipairs(dbg.param_defs(key .. "_" .. node.name) or {}) do limits[def.name] = #def.choices == 0 and def or nil end       -- une liste de choix n'a pas de curseur
            for name, value in pairs(node.settings or {}) do
                local def = limits[name]
                if type(value) == "number" and def and def.max > def.min and (value < def.min - 1e-4 or value > def.max + 1e-4) then outside[#outside + 1] = node.name .. "." .. name .. " = " .. value end
            end
        end
        T.equal("FIX-4202 " .. key .. " : aucune valeur hors de son curseur", table.concat(outside, " ; "), "")
    end end
end

-- ── Commandes ─────────────────────────────────────────────────────────────

--- Une commande garde son effet jusqu'au bout : ce qu'elle conduit et qui s'arrête à 1 n'y arrive pas avant elle.
local function courses()
    for folder, list in pairs { scenes = SCENES, presets = EFFECTS } do for _, key in ipairs(list) do
        local nodes, leads = read(pack(folder, key))
        local early = {}
        local function stops(name)          -- mène à un gradateur ou à une quantité, droit ou par une somme
            for _, to in ipairs(leads[name] or {}) do
                if to[2] == "dimmer" or to[2] == "amount" then return true end
                if to[2] == "in_1" and to[1]:find("^sum ") and stops(to[1]) then return true end
            end
            return false
        end
        local function look(knob, name)
            local node = nodes[name]
            if node and node.type == "MapperNode" and stops(name) and node.settings.out_max > 1.0001 then early[#early + 1] = knob .. " : " .. name .. " finit à " .. node.settings.out_max end
        end
        for _, link in ipairs(pack(folder, key).links) do if link.from == "controls" then
            look(link.fromPort, link.to)
            if link.to:find("^hit ") then for _, to in ipairs(leads[link.to]) do look(link.fromPort, to[1]) end end     -- un coup : au plus fort de la musique
        end end
        T.equal("FIX-4210 " .. key .. " : aucune commande n'est pleine avant la fin de sa course", table.concat(early, " ; "), "")
    end end
end

--- Au réglage de départ, la musique touche au moins une lampe, pas seulement la caméra.
local function heard()
    for _, key in ipairs(SCENES) do
        local content = pack("scenes", key)
        local nodes, leads = read(content)
        local starts = {}
        for name, value in nodes.controls.settings.knobs:gmatch("([%a ]+)=([%d.]+)") do starts[name:gsub("^%s+", ""):lower()] = tonumber(value) end
        local moved = false
        for name, node in pairs(nodes) do
            if node.type == "LightPatternNode" and (node.settings.drive == "hit" or node.settings.drive == "sound") then moved = true end
            if node.type == "MathNode" and name:find("^hit ") and not name:find("camera", 1, true) then
                local by = 0
                for _, link in ipairs(content.links) do if link.to == name and link.toPort == "b" and link.from == "controls" then by = starts[link.fromPort] or 0 end end
                if by > 0 and #leads[name] > 0 then moved = true end
            end
        end
        T.check("FIX-4211 " .. key .. " : une lampe répond à la musique dès le départ", moved)
    end
end

-- ── Rosace, cadres ────────────────────────────────────────────────────────

local function rose()
    put("light_rose")
    dbg.timeline_paused(false)
    dbg.seek(128) T.wait(10)
    local function turned() return dbg.get("light_rose_turned", "out") end
    local before = turned()
    dbg.set("light_rose_controls", "speed", 1)
    T.wait(2)
    local jump = (turned() - before) % 360
    T.check("FIX-4220 changer Speed ne fait pas sauter les couronnes", jump < 20, string.format("%.1f degrés", jump))
    before = turned()
    T.check("FIX-4221 et elles tournent toujours", T.wait_until(function() return math.abs(turned() - before) > 1 end, 300))
end

local function frames()
    put("nested_frames")
    dbg.set("nested_frames_form", "amplitude", 0) dbg.set("nested_frames_form", "offset", 1)        -- la pyramide : le petit cadre en bas
    dbg.set("nested_frames_controls", "surprise", 1)
    local function low() return dbg.get("nested_frames_front 1", "position.y") end
    T.check("FIX-4222 Surprise abaisse le petit cadre", T.wait_until(function() return low() < 50 end, 300), low())
    T.wait(10)
    T.check("FIX-4223 sans descendre sur la danseuse", low() > 41, low())
end

local function veils()
    for i, node in ipairs(pack("scenes", "dancer_on_light").nodes) do
        if node.name == "left veil" then
            local after = {}
            for k = i, i + 5 do local one = pack("scenes", "dancer_on_light").nodes[k]; if one and one.name:find("veil$") then after[#after + 1] = one.name end end
            T.equal("FIX-4224 les voiles se créent toujours dans le même ordre", table.concat(after, ", "), "left veil, right veil")
            return
        end
    end
    T.check("FIX-4224 les voiles se créent toujours dans le même ordre", false, "le voile de droite vient avant")
end

-- ── Panneau Lumières ──────────────────────────────────────────────────────

local function panel()
    dbg.new() T.wait(4)
    for name, at in pairs { lyres = 1, face = 20 } do
        dbg.create("FixtureNode", name) T.wait_until(function() return T.exists(name) end, 100)
        dbg.set_param(name, "profile", "bbfx/beam-head") dbg.set_param(name, "count", "1") dbg.set_param(name, "universe", "1") dbg.set_param(name, "channel", tostring(at))
    end
    T.wait(4)
    T.equal("FIX-4240 côte à côte, aucun canal n'est encadré dans la grille", #light.taken_twice(1), 0)
    dbg.set_param("face", "channel", "10") T.wait(4)
    local twice = light.taken_twice(1)
    T.check("FIX-4241 l'un sur l'autre, les canaux communs le sont", #twice > 0 and twice[1] == 10 and #light.patch().lines[1].rivals == 1, table.concat(twice, " "))
    local path = (T.tmp("faute_de_frappe.json"):gsub("\\", "/"))
    local file = assert(io.open(path, "wb"))
    file:write('{\n  "maker": "Essai",\n  "model": "Faute"\n  "modes": []\n}\n') file:close()
    local why = light.import(path)
    T.check("FIX-4242 une fiche JSON fautive dit sa ligne", type(why) == "string" and why:find("%f[%d]4%f[%D]") ~= nil, why)
    dbg.toast_clear()
    dbg.drop_file(path)
    T.check("FIX-4243 déposée sur la fenêtre, elle dit la même chose", T.wait_until(function() return dbg.toast_showing(why) end, 600))
    dbg.toast_clear() dbg.show_panel("Lights", false)
    os.remove(path)
end

--- Envoyer fixe les adresses : un groupe ajouté ensuite, même devant dans l'alphabet, ne déplace pas les vraies lampes.
local function addresses()
    dbg.new() T.wait(4)
    local function add(name)
        dbg.create("FixtureNode", name) T.wait_until(function() return T.exists(name) end, 100)
        dbg.set_param(name, "profile", "bbfx/beam-head") T.wait(3)
    end
    local function of(name) for _, line in ipairs(light.patch().lines) do if line.name == name then return line end end end
    add("milieu")
    local before = of("milieu").channel
    T.check("FIX-4244 sans envoi, son adresse est automatique", of("milieu").automatic)
    light.routes { { universe = 1, protocol = "artnet", address = "127.0.0.1", remote = 0 } }
    light.allow(true) T.wait(2)
    light.press_send() T.wait(2) light.press_send() T.wait(3)
    T.check("FIX-4245 l'envoi lancé la fixe", light.desk().sending and not of("milieu").automatic)
    add("avant")
    T.check("FIX-4246 un groupe ajouté ne la déplace pas", of("milieu").channel == before and #of("avant").rivals == 0, of("milieu").channel)
    light.allow(false) light.routes {} T.wait(2)
end

-- ── Le show ───────────────────────────────────────────────────────────────

--- La valeur écrite d'une courbe à ce battement, par son dernier point.
local function written(show, place, beat)
    for _, lane in ipairs(show.automation.lanes) do if lane.id == place then
        local value
        for _, key in ipairs(lane.keyframes) do if key.beat <= beat then value = key.value end end
        return value
    end end
end

local function show()
    local content = require "shows.lumiere"
    local function at(bar, beat) return (bar - 1) * 4 + beat - 1 end
    T.equal("FIX-4230 le dernier coup de caisse claire allume encore les dalles", written(content, "tiles.enabled", at(76, 4.2)), 1)
    T.check("FIX-4231 et elles sont pleines à cet instant", written(content, "tiles.dimmer", at(76, 4.1)) > 0.5)
    T.equal("FIX-4232 puis noires à la mesure suivante", written(content, "tiles.dimmer", at(77, 1.5)), 0)
    dbg.new() T.wait(4)
    dbg.show_open("lumiere")
    T.check("FIX-4233 le show s'ouvre", T.wait_until(function() return T.exists("bass light") and T.exists("house") end, 2400))
    T.wait(10) T.ready(6)
    T.equal("FIX-4234 un canal, un appareil, du premier au dernier univers", rivals(), "")
    T.equal("FIX-4235 vingt-huit univers, comme il le dit", #light.patch().universes, 28)
    dbg.new() T.wait(4)
end

return T.parts({
    { "Commandes", courses },
    { "Musique", heard },
    { "Voiles", veils },
    { "Adresses des scènes", shared = true, function() settled("scenes", SCENES) end },
    { "Adresses des effets", shared = true, function() settled("presets", EFFECTS) end },
    { "Rosace", rose },
    { "Cadres emboîtés", frames },
    { "Panneau", panel },
    { "Adresses gardées", addresses },
    { "Show Lumière", show },
})
