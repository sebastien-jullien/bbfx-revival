-- v390_lumiere_essais.lua — exigences du cahier de la 3.9 qu'aucun essai ne prouvait : canaux de la notice, trois groupes,
-- ordre des lampes, prisme, damier au sol, réglages à l'image, adresses des scènes de panneaux, export muet, fiche gardée dans le projet, paquets hors du PC (FIX-4100 à FIX-4199).

local T = require "tests.harness"

local light

local function set(name, values)
    for key, value in pairs(values or {}) do
        if type(value) == "number" and dbg.has_input(name, key) then dbg.set(name, key, value) else dbg.set_param(name, key, tostring(value)) end
    end
end
local function add(kind, name, values)
    dbg.create(kind, name); T.wait_until(function() return T.exists(name) end, 100)
    set(name, values)
    T.wait(2)
end
local function fresh()
    light.allow(false); light.routes {}
    dbg.new(); T.wait(4)
    light.desk { master = 1, blackout = false, frozen = false, flash = false, limit = 0, located = "", lamp = -1 }
end

-- ── Les canaux de la notice V3.1 (OBJ-390-221) ────────────────────────────

local MAKER = { "dimmer", "dimmer, fine", "shutter", "iris", "mix a/b", "mix type", "bank a", "bank a speed", "bank b", "bank b speed", "symmetry", "effect", "effect value", "fade out" }
local EIGHT = { "dimmer", "dimmer, fine", "shutter", "iris", "bank a", "bank a speed", "symmetry", "fade out" }
local SIX = { "dimmer", "dimmer, fine", "shutter", "bank a", "bank a speed", "fade out" }
local FOUR, TWO = { "dimmer", "dimmer, fine", "shutter", "iris" }, { "dimmer", "dimmer, fine" }
--- Une LED par canal, de gauche à droite puis de haut en bas ; `more` : ce qui suit.
local function leds(count, more)
    local out = {}
    for i = 1, count do out[i] = "led " .. i end
    for _, one in ipairs(more or {}) do out[#out + 1] = one end
    return out
end
local PANEL = { ["Pixel Engine"] = leds(225), ["Animation Maker, 14 channels"] = MAKER, ["Animation Maker, 4 channels"] = FOUR, ["Animation Maker, 2 channels"] = TWO,
                ["Pixel Engine, linked to the 14 channels"] = leds(225, MAKER) }
local function strip(count) return { ["Pixel Engine"] = leds(count), ["Animation Maker, 6 channels"] = SIX, ["Animation Maker, 2 channels"] = TWO } end
local NOTICE = {
    ["ereimul/elidy-s"] = { ["Pixel Engine"] = leds(25), ["Animation Maker, 8 channels"] = EIGHT, ["Animation Maker, 4 channels"] = FOUR, ["Animation Maker, 2 channels"] = TWO },
    ["ereimul/elidy-big"] = PANEL, ["ereimul/elidy-wall"] = PANEL, ["ereimul/elidy-strip-5"] = strip(5), ["ereimul/elidy-strip-15"] = strip(15),
    ["ereimul/pixelidy-s"] = { ["Pixelidy Drive, 16 bits"] = TWO, ["Pixelidy Drive, 8 bits"] = { "dimmer" } },
}
-- Les plages imprimées, de la première valeur à la dernière.
local RANGES = {
    shutter = "0-4 5-66 67-69 70-131 132-193 194-255", iris = "0-64 65-128 129-191 192-255", ["mix a/b"] = "0-127 128-128 129-255",
    ["mix type"] = "0-7 8-15 16-23 24-31 32-39 40-47 48-55 56-63 64-255", ["bank b speed"] = "0-2 3-126 127-128 129-252 253-255",
    symmetry = "0-31 32-63 64-95 96-127 128-159 160-191 192-223 224-255", ["fade out"] = "0-127 128-254 255-255",
}

local function notice()
    for id, modes in pairs(NOTICE) do
        local profile, count = bbfx.fixtures.get(id), 0
        for _ in pairs(modes) do count = count + 1 end
        T.equal("FIX-4100 " .. id .. " : ses modes", #profile.modes, count)
        for _, mode in ipairs(profile.modes) do
            local want, got, wrong, most = modes[mode.name], {}, nil, 0
            for _, c in ipairs(mode.channels) do
                got[c.place] = c.cell > 0 and "led " .. c.cell or (c.label ~= "" and c.label or c.does):lower():gsub("^animation maker: ", "")
                if c.fine then got[c.fine] = "dimmer, fine" end
                most = math.max(most, c.place, c.fine or 0)
            end
            for i = 1, want and #want or 0 do if not wrong and got[i] ~= want[i] then wrong = "canal " .. i .. " : " .. tostring(got[i]) .. ", attendu " .. want[i] end end
            T.check("FIX-4101 " .. id .. ", " .. mode.name .. " : chaque canal à la place de la notice", want and not wrong and most == #want, wrong or most .. " canaux")
        end
    end
    -- Les plages, sur le mode complet du Big.
    for _, mode in ipairs(bbfx.fixtures.get("ereimul/elidy-big").modes) do
        if mode.name == "Animation Maker, 14 channels" then
            for _, c in ipairs(mode.channels) do
                local want, got = RANGES[c.label:lower()], {}
                for i, r in ipairs(c.ranges) do got[i] = math.floor(r.from) .. "-" .. math.floor(r.to) end
                if want then T.equal("FIX-4102 " .. c.label .. " : les plages de la notice", table.concat(got, " "), want) end
            end
        end
    end
end

-- ── Trois groupes, cinq ordres (OBJ-390-314 et 316) ───────────────────────

local function groups()
    fresh()
    add("FixtureNode", "dalle", { profile = "ereimul/elidy-s", mode = "Pixel Engine", count = 1, dimmer = 1, universe = 1, channel = 1, ["color.r"] = 1, ["color.g"] = 1, ["color.b"] = 1 })
    T.wait(4)
    local whole = light.value(1, 1)
    T.check("FIX-4110 une dalle allumée", whole > 200, whole)
    for i = 1, 3 do
        add("LightGroupNode", "groupe" .. i, { dimmer = 0.5 })
        dbg.link("groupe" .. i, "light", "dalle", "light"); T.wait(4)
        T.near("FIX-4111 " .. i .. " maître(s) à la moitié se multiplient", light.value(1, 1), whole * 0.5 ^ i, 1.01)
    end
    dbg.set("groupe2", "enabled", 0); T.wait(4)
    T.near("FIX-4112 l'un éteint, les deux autres tiennent encore", light.value(1, 1), whole * 0.25, 1.01)
end

--- L'instant où chaque lampe s'allume quand un remplissage monte : un rang, compté à partir de 1.
local function ranks(order)
    set("rangee", { order = order }); set("motif", { amount = 0 }); T.wait(4)
    local at = {}
    for step = 1, 40 do
        set("motif", { amount = step / 40 }); T.wait(2)
        for i, c in ipairs(light.output("rangee").cells) do if not at[i] and math.max(c.x, c.y, c.z) > 0.5 then at[i] = step end end
    end
    local seen, list = {}, {}
    for i = 1, 8 do at[i] = at[i] or 99; if not seen[at[i]] then seen[at[i]] = true; list[#list + 1] = at[i] end end
    table.sort(list)
    for i = 1, 8 do for rank, step in ipairs(list) do if at[i] == step then at[i] = rank break end end end
    return table.concat(at, " ")
end

local function orders()
    fresh()
    add("FixtureNode", "rangee", { profile = "bbfx/par-led", count = 8, spacing = 1, dimmer = 1, ["color.r"] = 1, ["color.g"] = 1, ["color.b"] = 1 })
    add("LightPatternNode", "motif", { pattern = "fill", direction = "one after the other", grain = "fixture", speed = 0, tail = 0, amount = 0 })
    dbg.link("motif", "light", "rangee", "light"); T.wait(5)
    for order, want in pairs { forward = "1 2 3 4 5 6 7 8", backward = "8 7 6 5 4 3 2 1", mirror = "1 2 3 4 4 3 2 1", center = "4 3 2 1 1 2 3 4" } do
        T.equal("FIX-4115 ordre « " .. order .. " » : le rang de chaque lampe", ranks(order), want)
    end
    local once = ranks("random")
    local sorted = {}
    for rank in once:gmatch("%d+") do sorted[#sorted + 1] = tonumber(rank) end
    table.sort(sorted)
    T.check("FIX-4116 au hasard : les huit rangs, mêlés", table.concat(sorted, " ") == "1 2 3 4 5 6 7 8" and once ~= "1 2 3 4 5 6 7 8" and once ~= "8 7 6 5 4 3 2 1", once)
    ranks("forward")
    T.equal("FIX-4117 le même hasard à chaque fois", ranks("random"), once)
end

-- ── À l'image : prisme et damier (OBJ-390-102 et 113) ─────────────────────

--- Un sol mat dans le noir, une caméra fixe, aucun effet d'image.
local EYE = { 0, 90, 130 }
local function floor(matter)
    dbg.new(); T.wait(8)
    dbg.hdr(true); dbg.performance_mode(true); dbg.picture_size("720p"); dbg.editor_camera(false); dbg.timeline_paused(true)
    for _, key in ipairs { "bloom", "grain", "vignette", "aberration", "occlusion", "auto_exposure" } do dbg.look(key, 0) end
    add("EnvironmentNode", "autour", { floor = matter or "Polished Concrete", strength = 0.02, floor_height = 0, floor_size = 900, floor_mirror = 0, floor_relief = 0 })
    add("FogNode", "brume", { color = "0,0,0", density = 0, dust = 0 })
    add("ShotNode", "plan", { kind = "fixed", ease = "even", lens = 45, ["from.x"] = EYE[1], ["from.y"] = EYE[2], ["from.z"] = EYE[3], ["look.x"] = 0, ["look.y"] = 0, ["look.z"] = 0 })
    dbg.shot_play("plan"); T.ready(40)
end
--- La clarté, de 0 à 255, de ces points { x, z } du sol.
local function ground(points)
    T.wait(8); T.wait_until(function() return not dbg.waiting() end, 900); T.wait(3)
    local away = math.sqrt(EYE[2] ^ 2 + EYE[3] ^ 2)
    local down, ahead, places, out = -EYE[2] / away, -EYE[3] / away, {}, {}
    for i, p in ipairs(points) do
        local y, z = -EYE[2], p[2] - EYE[3]
        local far = (y * down + z * ahead) * math.tan(math.rad(22.5))
        places[i] = { 0.5 + p[1] / far * 0.5 * 9 / 16, 0.5 - (y * -ahead + z * down) / far * 0.5 }
    end
    for i, c in ipairs((dbg.pixels(places))) do out[i] = (c[1] + c[2] + c[3]) / 3 end
    return out
end
local function closed() dbg.field_probe(); dbg.performance_mode(false); dbg.editor_camera(true); fresh() end

local function prism()
    floor()
    local circle, lamp = {}, { place = { 0, 80, 0 }, half = 3, softness = 0.05, facet_spread = 14 }
    for i = 0, 71 do local a = math.rad(i * 5); circle[i + 1] = { 80 * math.tan(math.rad(14)) * math.cos(a), 80 * math.tan(math.rad(14)) * math.sin(a) } end
    --- Les taches traversées en faisant le tour, et leurs places.
    local function spots(facets, turn)
        lamp.facets, lamp.facet_turn, lamp.color = facets, turn, { facets, facets, facets }        -- chaque facette n'a que sa part
        dbg.field_probe { beams = { lamp } }
        local list, count, map = ground(circle), 0, {}
        local high, low = 0, 255
        for _, v in ipairs(list) do high, low = math.max(high, v), math.min(low, v) end
        for i, v in ipairs(list) do
            map[i] = high > low + 15 and v > (high + low) / 2
            if map[i] and list[(i - 2) % 72 + 1] <= (high + low) / 2 then count = count + 1 end
        end
        return count, map
    end
    local one = spots(1, 0)
    local six, before = spots(6, 0)
    local again, after = spots(6, 30)
    T.equal("FIX-4120 sans prisme, rien sur le cercle", one, 0)
    T.equal("FIX-4121 six facettes : six taches sur un cercle", six, 6)
    local moved = 0
    for i = 1, 72 do if before[i] ~= after[i] then moved = moved + 1 end end
    T.check("FIX-4122 le prisme tourne : six taches, ailleurs", again == 6 and moved > 20, again .. " taches, " .. moved .. " points changés")
    closed()
end

local function checkers()
    floor()
    -- Un panneau de quinze LED sur quinze, à un mètre cinquante du sol : des carreaux de cinq LED, de six unités.
    dbg.field_probe { panels = { { place = { 0, 30, 0 }, right = { 1, 0, 0 }, down = { 0, 0, 1 }, way = { 0, -1, 0 }, half = 4.5, color = { 1, 1, 1 }, reach = 400, picture = "checker" } } }
    local list, light_, dark = ground { { 0, 0 }, { -6, -6 }, { 6, -6 }, { -6, 6 }, { 6, 6 }, { 0, -6 }, { -6, 0 }, { 6, 0 }, { 0, 6 } }, 255, 0
    for i, v in ipairs(list) do if i <= 5 then light_ = math.min(light_, v) else dark = math.max(dark, v) end end
    T.check("FIX-4125 à un mètre cinquante, un damier de cinq LED se lit au sol", light_ > dark * 1.25 and light_ > 20, string.format("le plus sombre des clairs %.0f, le plus clair des sombres %.0f", light_, dark))
    closed()
end

--- La lueur d'un tube suit la formule exacte d'une ligne de lumière, à 2 % près (OBJ-390-103 en demande 5). À chaque point, le tube est
--- réglé pour y donner la même lumière qu'une lampe à la verticale, elle-même un peu trop faible puis un peu trop forte.
local function tube()
    floor "White Marble"                            -- clair : le brillant qui lui reste, même mat, compte peu à côté de la lueur
    dbg.set("autour", "floor_gloss", 0)             -- la lueur seule, sans le reflet du tube ni celui de la lampe
    local half, high, reach = 20, 8, 160
    local function exact(x, z)
        local sum, steps, d2 = 0, 4000, high * high + z * z
        for i = 1, steps do local l = -half + (i - 0.5) * 2 * half / steps - x; sum = sum + high * math.sqrt(d2) / (d2 + l * l) ^ 2 end
        local near = math.max(math.abs(x) - half, 0)
        local edge = 1 - ((d2 + near * near) / (reach * reach)) ^ 2
        return sum * 2 * half / steps * edge * edge
    end
    local level, wrong, most = 0.5, {}, 0
    local first = level / exact(0, 10)
    local function lamp(x, z, force) return { beams = { { place = { x, 300, z }, half = 3, softness = 0.02, reach = 4000, color = { force, force, force } } } } end
    -- Vingt-cinq points serrés : un seul se lit à un deux cent cinquante-cinquième près, soit deux pour cent de lumière.
    local function seen(sources, x, z)
        local points, sum = {}, 0
        for i = -2, 2 do for j = -2, 2 do points[#points + 1] = { x + i * 0.2, z + j * 0.2 } end end
        dbg.field_probe(sources)
        for _, v in ipairs(ground(points)) do sum = sum + v / 25 end
        return sum
    end
    local unit, found = nil, {}      -- la force trouvée au premier point : les autres en sont proches
    --- Force d'une lampe à la verticale qui éclaire ce point comme `v`, par moitiés.
    local function forceOf(v, x, z, around)
        local low, up = unit and around * 0.6 or around * 0.1, unit and around * 1.6 or around * 4
        for _ = 1, unit and 8 or 11 do local middle = (low + up) / 2; if seen(lamp(x, z, middle), x, z) < v then low = middle else up = middle end end
        return (low + up) / 2
    end
    local function tubeAt(force) return { tubes = { { from = { -half, high, 0 }, to = { half, high, 0 }, color = { force, force, force }, reach = reach, cells = 1 } } } end
    for i, p in ipairs { { 0, 10 }, { 0, 16 }, { 0, 26 }, { 14, 14 }, { 24, 12 }, { 34, 14 } } do
        local x, z = p[1], p[2]
        local got = forceOf(seen(tubeAt(first / 6.3661977 * exact(0, 10) / exact(x, z)), x, z), x, z, unit or level)
        unit = unit or got
        found[i] = { x = x, z = z, got = got }
    end
    -- La formule donne une forme ; l'échelle entre la lampe et le tube se prend sur les six points, pas sur un seul.
    local scale = 0
    for _, one in ipairs(found) do scale = scale + one.got / #found end
    for _, one in ipairs(found) do
        local far = math.abs(one.got / scale - 1)
        most = math.max(most, far)
        if far > 0.02 then wrong[#wrong + 1] = string.format("%d,%d : %.1f %%", one.x, one.z, far * 100) end
    end
    print(string.format("  MESURE : lueur du tube, plus grand écart à la formule %.2f %%", most * 100))
    T.check("FIX-4160 la lueur d'un tube suit la formule d'une ligne de lumière, à 2 % près", #wrong == 0, table.concat(wrong, " ; "))
    closed()
end

--- Chaque LED d'un panneau se voit au sol à vingt centimètres ; à plus d'un mètre, elles se fondent. Le rayon suit l'angle
--- de l'optique (OBJ-390-112).
local function merging()
    local held = EYE
    EYE = { 0, 34, 20 }
    floor()
    local panel = { right = { 1, 0, 0 }, down = { 0, 0, 1 }, way = { 0, -1, 0 }, half = 4.5, color = { 1, 1, 1 }, reach = 400, picture = "full" }
    --- Les creux d'une rangée de LED : combien de taches, et leur contraste.
    local function row(height, along)
        panel.place = { 0, height, 0 }
        dbg.field_probe { panels = { panel } }
        local points = {}
        for i = 0, 280 do local at = (i / 280 - 0.5) * 18; points[i + 1] = along and { 0, at } or { at, 0 } end
        local list, count, high, low = ground(points), 0, 0, 255
        for i = 40, 242 do high, low = math.max(high, list[i]), math.min(low, list[i]) end
        for i = 2, #list do if list[i] > (high + low) / 2 and list[i - 1] <= (high + low) / 2 then count = count + 1 end end
        return count, (high - low) / math.max(high, 1)
    end
    local across, sharp = row(4)
    local down = row(4, true)
    T.check("FIX-4161 à vingt centimètres, quinze LED sur quinze se distinguent", across == 15 and down == 15 and sharp > 0.3, string.format("%d et %d, contraste %.2f", across, down, sharp))
    local _, soft = row(24)
    T.check("FIX-4162 au-delà d'un mètre, une nappe", soft < 0.08, string.format("contraste %.2f", soft))
    --- Largeur au sol, à mi-clarté, d'une LED seule de cet angle.
    local function wide(half)
        local points, list, high = {}, nil, 0
        for i = 0, 200 do points[i + 1] = { (i / 200 - 0.5) * 36, 0 } end
        --- Une LED seule est faible : sa force monte jusqu'à une tache bien visible, jamais blanche.
        local force = 8
        for _ = 1, 12 do
            dbg.field_probe { panels = { { place = { 0, 60, 0 }, right = { 1, 0, 0 }, down = { 0, 0, 1 }, way = { 0, -1, 0 }, columns = 1, rows = 1, half = half, color = { force, force, force }, reach = 800 } } }
            list, high = ground(points), 0
            for _, v in ipairs(list) do high = math.max(high, v) end
            if high >= 90 and high <= 170 then break end
            force = force * (high < 90 and 1.8 or 0.7)
        end
        local dark, count = math.min(list[1], list[#list]), 0
        for _, v in ipairs(list) do if v - dark > (high - dark) / 2 then count = count + 1 end end
        return count * 0.18, high
    end
    local four, bright4 = wide(4)
    local eight, bright8 = wide(8)
    print(string.format("  MESURE : LED de 4° : %.1f unités de large au sol, clarté %.0f ; de 8° : %.1f, clarté %.0f", four, bright4, eight, bright8))
    T.near("FIX-4163 le rayon au sol suit l'angle de l'optique", (eight - 0.3) / math.max(four - 0.3, 0.1), math.tan(math.rad(8)) / math.tan(math.rad(4)), 0.15)
    closed()
    EYE = held
end

--- Un treillis allongé garde ses travées : autant de tubes croisés par mètre (OBJ-390-211).
local function truss()
    floor()
    dbg.set("autour", "strength", 1)
    add("TrussNode", "pont", { ["position.y"] = 60, length = 4 })
    for axis, v in pairs { ["from.x"] = 0, ["from.y"] = 60, ["from.z"] = 80, ["look.x"] = 0, ["look.y"] = 60, ["look.z"] = 0 } do dbg.set("plan", axis, v) end
    T.ready(20)
    --- Les tubes croisés par une ligne au quart de la hauteur du pont, sur ses trois mètres du milieu.
    local function crossed()
        local places, count = {}, 0
        for i = 0, 1199 do places[i + 1] = { 0.5 + (i / 1199 - 0.5) * 60 / (2 * 80 * math.tan(math.rad(22.5)) * 16 / 9), 0.5 + 1.5 / (2 * 80 * math.tan(math.rad(22.5))) } end
        local with = dbg.pixels(places)
        dbg.ui_enable("pont", false) T.wait(4)
        local without = dbg.pixels(places)
        dbg.ui_enable("pont", true) T.wait(4)
        local inside = false
        for i, a in ipairs(with) do
            local b = without[i]
            local on = math.abs(a[1] - b[1]) + math.abs(a[2] - b[2]) + math.abs(a[3] - b[3]) > 24
            if on and not inside then count = count + 1 end
            inside = on
        end
        return count
    end
    local per = {}
    for i, length in ipairs { 4, 6, 9 } do
        dbg.set("pont", "length", length); T.wait(8)
        per[i] = crossed() / 3
    end
    T.check("FIX-4165 un treillis allongé garde le même pas", per[1] > 1 and math.abs(per[2] / per[1] - 1) < 0.12 and math.abs(per[3] / per[1] - 1) < 0.12,
        string.format("%.2f, %.2f et %.2f tubes par mètre", per[1], per[2], per[3]))
    dbg.delete("pont")
    closed()
end

--- Chaque réglage d'une lampe se voit au sol, et le remettre rend l'image d'avant (OBJ-390-302).
local function settings()
    floor()
    light.desk { master = 1, blackout = false, frozen = false, flash = false, limit = 0, located = "", lamp = -1 }
    add("FixtureNode", "lyre", { profile = "bbfx/spot-head", count = 1, dimmer = 1, facing = "down", ["position.y"] = 80, ["color.r"] = 1, ["color.g"] = 1, ["color.b"] = 1 })
    add("SceneObjectNode", "cible", { mesh_file = "cube_1m.mesh", ["position.x"] = 25, ["position.y"] = 0, ["scale.x"] = 0.1, ["scale.y"] = 0.1, ["scale.z"] = 0.1 })
    local points = {}
    for z = -6, 6 do for x = -10, 10 do points[#points + 1] = { x * 4, z * 4 } end end
    --- Le sol, une fois les moteurs posés : ils finissent exactement sur la place demandée.
    local function seen()
        T.wait(4)
        T.wait_until(function() local l = light.lamps("lyre")[1] return l.motor_pan == l.pan and l.motor_tilt == l.tilt end, 900)
        T.wait(2)
        return ground(points)
    end
    local function apart(a, b) local worst = 0 for i = 1, #a do worst = math.max(worst, math.abs(a[i] - b[i])) end return worst end
    dbg.set("lyre", "tilt", 10)                 -- penchée : un panoramique se voit
    local plain = seen()
    for _, one in ipairs { { "dimmer", 0.4 }, { "color.g", 0 }, { "pan", 90 }, { "tilt", -10 }, { "zoom", 1 }, { "gobo", 2 }, { "prism", 1 }, { "frost", 1 } } do
        local name, was = one[1], dbg.get("lyre", one[1])
        dbg.set("lyre", name, one[2])
        local now = seen()
        dbg.set("lyre", name, was)
        local back = seen()
        T.check("FIX-4155 « " .. name .. " » change l'image, et la rend", apart(plain, now) > 8 and apart(plain, back) < 3, string.format("%.0f, puis %.0f au retour", apart(plain, now), apart(plain, back)))
    end
    dbg.link("cible", "entity", "lyre", "target")
    T.check("FIX-4156 viser un objet aussi", apart(plain, seen()) > 8)
    dbg.unlink("cible", "entity", "lyre", "target")
    seen()
    dbg.set("lyre", "strobe", 3); dbg.timeline_paused(false)
    local low, high = 255, 0
    T.wait_until(function()
        local v = dbg.image_stats().mean
        low, high = math.min(low, v), math.max(high, v)
        return high > low + 0.5
    end, 240)
    T.check("FIX-4157 les éclats éteignent et rallument l'image", high > low + 0.5, string.format("de %.2f à %.2f", low, high))
    closed()
end

-- ── Les six scènes de panneaux (OBJ-390-502) ──────────────────────────────

local function scenes()
    for _, key in ipairs { "amber_columns", "backlit_diamonds", "dancer_on_light", "lit_path", "strip_arcs", "trio_in_haze" } do
        dbg.new(); T.wait(10)               -- rien à enregistrer : la Galerie ne demande rien
        dbg.gallery_play("scene", key); T.wait(2)
        T.wait_until(function() return #light.patch().lines > 0 and not dbg.gallery_state().opening end, 900); T.ready(20)
        local panels, wrong = 0, nil
        for _, line in ipairs(light.patch().lines) do
            if not line.known or #line.rivals > 0 then wrong = wrong or line.name .. " : fiche absente ou canaux partagés" end
            local id = dbg.get_param(line.name, "profile")
            if id:find("^ereimul/") then
                local grid = light.profile(id).cells
                local leds_ = grid.columns * grid.rows
                for i, lamp in ipairs(light.lamps(line.name)) do
                    panels = panels + 1
                    -- Une alimentation : 225 canaux, à 1 ou à 226. Aucun panneau n'est à cheval sur deux.
                    local from = (lamp.channel - 1) % 225
                    if lamp.channel < 1 or lamp.channel + leds_ - 1 > 450 or from % leds_ ~= 0 or from + leds_ > 225 then
                        wrong = wrong or string.format("%s %d : %d.%d", line.name, i, lamp.universe, lamp.channel)
                    end
                end
            end
        end
        T.check("FIX-4130 " .. key .. " : ses panneaux aux adresses de la notice, 225 canaux par alimentation, deux par univers", panels > 0 and not wrong and #light.clashes() == 0,
            wrong or panels .. " panneaux, " .. #light.clashes() .. " conflits")
        dbg.gallery_escape(); T.wait(3)
    end
    fresh()
end

-- ── Rien ne sort (§ 5 et OBJ-390-407) ─────────────────────────────────────

local function silent_export()
    fresh()
    bbfx.osc.listen(9148)
    local heard = 0
    local handle = bbfx.osc.on("/essai/export", function() heard = heard + 1 end)
    add("LFONode", "onde", { frequency = 4 })
    add("OscOutputNode", "osc", { target_ip = "127.0.0.1", target_port = 9148, address = "/essai/export" })
    dbg.link("onde", "out", "osc", "value1"); dbg.timeline_paused(false)
    T.check("FIX-4140 en direct, l'OSC part", T.wait_until(function() return heard > 5 end, 300), heard)
    local folder = T.tmp("export_muet")
    T.remove_folder(folder)
    T.check("FIX-4141 l'export commence", dbg.export_start(folder, 160, 90, 30, 3), dbg.export_error())
    T.wait_until(function() return dbg.export_frames() > 5 end, 900)
    local before, from = heard, dbg.export_frames()
    T.wait_until(function() return dbg.export_frames() > from + 40 or not dbg.exporting() end, 1800)
    T.check("FIX-4142 pendant l'export, plus un message", dbg.export_frames() > from + 20 and heard == before, heard - before .. " messages en " .. dbg.export_frames() - from .. " images")
    T.wait_until(function() return not dbg.exporting() end, 1800); T.wait(3)
    bbfx.osc.off(handle); bbfx.osc.listen(0)
    T.remove_folder(folder)
    fresh()
end

--- Une fiche de l'utilisateur voyage dans son projet : ouvert là où elle n'est pas, le parc est le même (§ 7).
local function travelling()
    fresh()
    local folder, id = ((os.getenv("BBFX_USER_DIR") or "."):gsub("\\", "/")) .. "/documents/fixtures/essai", "essai/voyageuse"
    T.make_folder(folder)
    local file = assert(io.open(folder .. "/voyageuse.json", "wb"))
    file:write('{"maker":"Essai","model":"voyageuse","kind":"par","size":[0.4,0.4,0.4],"weight":3.25,"beam":{"angle":[12,12]},"modes":[{"channels":["dimmer","red","green","blue"]}]}')
    file:close()
    bbfx.fixtures.refresh()
    add("FixtureNode", "parc", { profile = id, count = 3, dimmer = 1 }); T.wait(4)
    T.check("FIX-4150 trois appareils d'une fiche à soi", #light.output("parc").beams == 3 and (dbg.node_error("parc") or "") == "", dbg.node_error("parc"))
    local half, path = light.output("parc").beams[1].half, T.tmp("voyageuse.bbfx-project")
    dbg.save(path)
    dbg.new(); T.wait(3)
    os.remove(folder .. "/voyageuse.json"); bbfx.fixtures.refresh()
    T.check("FIX-4151 la fiche n'est plus sur ce PC", bbfx.fixtures.get(id) == nil)
    dbg.load(path); T.wait(6)
    local beams = light.output("parc").beams
    T.check("FIX-4152 le projet l'apporte : le même parc, sans message", #beams == 3 and math.abs(beams[1].half - half) < 1e-4 and (dbg.node_error("parc") or "") == "", dbg.node_error("parc"))
    os.remove(path)
    fresh()
end

local function stays()
    fresh()
    T.equal("FIX-4145 depuis le lancement, aucun paquet de lumière hors de ce PC", dbg.dmx.outside(), "")
end

return function()
    light = dbg.light
    dbg.dmx.reach("local")
    if dbg.dmx.port() == 6454 then dbg.dmx.port(47720) end
    T.parts {
        { "Notice", notice }, { "Trois groupes", groups }, { "Ordres", orders }, { "Prisme", prism }, { "Damier", checkers }, { "Tube exact", tube }, { "Nappe", merging }, { "Treillis allongé", truss }, { "Chaque réglage", settings }, { "Scènes de panneaux", scenes },
        { "Export muet", silent_export }, { "Fiche qui voyage", travelling }, { "Rien ne sort", stays },
    }()
end
