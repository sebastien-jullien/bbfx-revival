-- v390_fixture.lua — nœuds d'appareils : dispositions, canaux octet par octet, aller-retour par le réseau, repos, noir,
-- moteurs, couches, looks, rejeu identique et coût (LUM-401 à 470), puis cibles, scènes, parcours, appareils partagés, clarté
-- et fil (LUM-890 à 919).
-- BBFX_SHOTS : dossier où garder une capture de chaque état, à regarder.

local T = require "tests.harness"

local shots = os.getenv("BBFX_SHOTS")
local USER = ((os.getenv("BBFX_USER_DIR") or "."):gsub("\\", "/"))
local METRE = 20
local light

local DALLE = '"kind":"matrix","size":[1,1,0.1],"cells":{"columns":4,"rows":3,"step":[0.25,0.25],"colored":false},"modes":[{"channels":[{"each_cell":["cell"]}]}]'

local function keep(name)
    if not shots then return end
    dbg.screenshot(shots .. "/appareils_" .. name .. ".png")
    T.wait(3)
end
local function set(name, values)
    for key, value in pairs(values or {}) do
        if type(value) == "number" and dbg.has_input(name, key) then dbg.set(name, key, value) else dbg.set_param(name, key, tostring(value)) end
    end
end
local function add(kind, name, values)
    dbg.create(kind, name)
    T.wait_until(function() return T.exists(name) end, 100)
    set(name, values)
    T.wait(2)
end
local function rig(name, values) add("FixtureNode", name, values) end
local function fresh()
    light.desk { master = 1, blackout = false, frozen = false, flash = false, limit = 0, located = "", lamp = -1 }
    dbg.new()
    T.wait(4)
    light.desk { limit = 0 }
end
local function color(name, r, g, b) set(name, { ["color.r"] = r, ["color.g"] = g, ["color.b"] = b }) end

-- ── Fiches d'essai ──────────────────────────────────────────────────────────

--- Écrit une fiche dans le dossier de l'utilisateur ; rend son nom.
local written = {}
local function profile(name, body)
    if not next(written) then T.make_folder(USER .. "/documents/fixtures/essai") end
    if not written[name] then
        local file = assert(io.open(USER .. "/documents/fixtures/essai/" .. name .. ".json", "wb"))
        file:write('{"maker":"Essai","model":"' .. name .. '",' .. body .. "}")
        file:close()
        written[name] = true
    end
    return "essai/" .. name
end
local FLASHES = '{"does":"strobe","ranges":[{"dmx":[0,9],"is":"closed"},{"dmx":[10,19],"is":"open"},{"dmx":[20,120],"is":"flashes","value":[0,20]}]}'
local LYRE = '"moves":{"pan":540,"tilt":270,"pan_seconds":2,"tilt_seconds":1},"beam":{"angle":[4,40]}'

--- Ce que la lampe reçoit pour paraître à `v` : sa lumière, puisqu'elle ne s'adapte pas d'elle-même à l'œil.
local function lin(v) return v ^ 2.2 end
local function byte(v) return math.floor(math.min(math.max(v, 0), 1) * 255 + 0.5) end
local function pair(v) local n = math.floor(math.min(math.max(v, 0), 1) * 65535 + 0.5); return n // 256, n % 256 end

--- Les octets d'un appareil, à partir de ce canal du premier univers.
local function bytes(first, count, universe)
    local page, out = light.shown(universe or 1), {}
    for i = 1, count do out[i] = page[first + i - 1] end
    return out
end
local function same(id, got, wanted, slack)
    local bad
    for i = 1, #wanted do if math.abs((got[i] or -99) - wanted[i]) > (slack or 0) then bad = bad or i end end
    return T.check(id, not bad and #got == #wanted, "canal " .. tostring(bad) .. " : obtenu " .. table.concat(got, " ") .. ", attendu " .. table.concat(wanted, " "))
end

-- ── Parties ─────────────────────────────────────────────────────────────────

local function places()
    fresh()
    local one = profile("point", '"kind":"par","size":[0.4,0.4,0.4],"modes":[{"channels":["dimmer"]}]')
    rig("a", { profile = one, count = 5, spacing = 2, ["position.x"] = 10, ["position.y"] = 100, ["position.z"] = -30 })
    local function each() return light.cells("a") end
    local got = each()
    T.equal("LUM-401 cinq appareils, une place chacun", #got, 5)
    local straight, step = true, 2 * METRE
    for i, c in ipairs(got) do straight = straight and math.abs(c.x - (10 + (i - 3) * step)) < 0.01 and math.abs(c.y - 100) < 0.01 and math.abs(c.z + 30) < 0.01 end
    T.check("LUM-401 ligne : centrée, au pas demandé en mètres", straight, got[1].x .. " … " .. got[5].x)

    set("a", { spacing = 0 }); T.wait(3)
    got = each()
    T.near("LUM-402 pas nul : bord à bord, à la largeur du modèle", got[2].x - got[1].x, 0.4 * METRE, 0.01)

    set("a", { layout = "circle", count = 8, spacing = 1.5 }); T.wait(3)
    got = each()
    local round, chord = true, 1.5 * METRE
    for i, c in ipairs(got) do
        local next = got[i % 8 + 1]
        local d = math.sqrt((next.x - c.x) ^ 2 + (next.z - c.z) ^ 2)
        round = round and math.abs(d - chord) < 0.02 and math.abs(c.y - 100) < 0.01
    end
    T.check("LUM-403 cercle : à plat, le même pas entre voisins", round)

    set("a", { layout = "wall", count = 6, columns = 3, spacing = 1, row_spacing = 2 }); T.wait(3)
    got = each()
    T.check("LUM-404 mur : le premier en haut à gauche, rangées de trois", got[1].x < got[2].x and got[1].y > got[4].y and math.abs(got[1].x - got[4].x) < 0.01, #got)
    T.near("LUM-404 écart entre rangées", got[1].y - got[4].y, 2 * METRE, 0.01)
    set("a", { layout = "grid" }); T.wait(3)
    got = each()
    T.check("LUM-405 grille : à plat", math.abs(got[1].y - got[6].y) < 0.01 and got[4].z - got[1].z > 2 * METRE - 0.01)
    set("a", { layout = "column", count = 3, spacing = 1 }); T.wait(3)
    got = each()
    T.check("LUM-406 colonne : de bas en haut", math.abs(got[2].y - got[1].y - METRE) < 0.01 and math.abs(got[1].x - got[3].x) < 0.01)
    set("a", { layout = "arch", count = 9, spacing = 1 }); T.wait(3)
    got = each()
    T.check("LUM-407 arche : le milieu en haut, les pieds à la même hauteur", got[5].y > got[1].y and math.abs(got[1].y - got[9].y) < 0.05 and math.abs(got[5].x - 10) < 0.05)
    set("a", { layout = "fan", count = 5, spacing = 1 }); T.wait(3)
    T.equal("LUM-408 éventail : cinq places", #each(), 5)

    set("a", { layout = "line", count = 2, spacing = 2, ["rotation.y"] = 90 }); T.wait(3)
    got = each()
    T.check("LUM-409 rotation du parc entier", math.abs(got[1].x - got[2].x) < 0.01 and math.abs(math.abs(got[1].z - got[2].z) - 2 * METRE) < 0.01)

    -- Un panneau, pour savoir où est son haut et sa gauche.
    set("a", { profile = profile("dalle", DALLE),
               count = 1, ["rotation.y"] = 0, facing = "front" })
    T.wait(4)
    got = each()
    T.equal("LUM-410 douze cellules", #got, 12)
    T.check("LUM-410 vu de face : la première en haut à gauche, ligne par ligne", got[1].x < got[4].x and got[1].y > got[9].y and math.abs(got[1].y - got[4].y) < 0.01 and math.abs(got[1].x - got[9].x) < 0.01,
        ("%.1f,%.1f → %.1f,%.1f"):format(got[1].x, got[1].y, got[12].x, got[12].y))
    T.near("LUM-410 écart entre cellules", got[2].x - got[1].x, 0.25 * METRE, 0.01)
    local function way() local o = light.output("a"); return (o.panels[1] or o.beams[1]).way end
    local w = way()
    T.near("LUM-411 facing front : vers le public", w.z, 1, 1e-3)
    for facing, axis in pairs({ down = { "y", -1 }, up = { "y", 1 }, outward = { "z", 1 }, inward = { "z", 1 } }) do
        set("a", { facing = facing }); T.wait(3)
        T.near("LUM-411 facing " .. facing, way()[axis[1]], axis[2], 1e-3)
    end
    -- Une lyre dans chaque sens : son faisceau part où l'on a dit.
    set("a", { profile = "bbfx/beam-head", count = 6, layout = "circle", spacing = 1 })
    for _, facing in ipairs({ "down", "up", "front", "inward", "outward" }) do
        set("a", { facing = facing }); T.wait(4)
        local good, beams, sites = true, light.output("a").beams, each()
        for i, b in ipairs(beams) do
            local x, z = sites[i].x - 10, sites[i].z + 30
            local r = math.sqrt(x * x + z * z)
            local out = (b.way.x * x + b.way.z * z) / r
            good = good and ((facing == "down" and b.way.y < -0.999) or (facing == "up" and b.way.y > 0.999) or (facing == "front" and b.way.z > 0.999)
                or (facing == "inward" and out < -0.999) or (facing == "outward" and out > 0.999))
        end
        T.check("LUM-412 lyres en cercle, " .. facing, good and #beams == 6, #beams)
    end
    -- Toutes les dispositions, pour un appareil à lyre, un appareil fixe et une barre.
    local straight = { down = { "y", -1 }, up = { "y", 1 }, front = { "z", 1 } }
    for _, kind in ipairs({ "bbfx/beam-head", "bbfx/blinder-2", "bbfx/bar-18" }) do
        for _, layout in ipairs({ "line", "circle", "grid", "arch", "column", "fan", "wall" }) do
            local bad = {}
            for facing, axis in pairs(straight) do
                -- Un éventail ouvre ses faisceaux : seul celui du milieu part droit.
                set("a", { profile = kind, layout = layout, facing = facing, count = 7, spacing = 1, columns = 0 }); T.wait(4)
                local o = light.output("a")
                for i = 1, 7 do
                    local way = o.panels[1] and o.panels[i].way or o.beams[(i - 1) * (#o.beams // 7) + 1].way
                    if (layout ~= "fan" or i == 4) and way[axis[1]] * axis[2] < 0.999 then bad[#bad + 1] = facing .. " " .. i end
                end
            end
            T.check("LUM-413 " .. kind .. ", " .. layout .. " : chaque sens est le bon", #bad == 0, table.concat(bad, ", "))
        end
    end
    -- Une barre suit la courbe d'une arche ; une vrille fait tourner chacun un peu plus que le précédent.
    set("a", { profile = "bbfx/tube-1m", layout = "arch", facing = "front", count = 5, spacing = 1.2 }); T.wait(4)
    local tubes = light.output("a").tubes
    local function lean(t) return math.deg(math.atan(t.to.y - t.from.y, t.to.x - t.from.x)) end
    T.check("LUM-414 tubes sur une arche : debout aux pieds, couché au sommet", math.abs(math.abs(lean(tubes[1])) - 90) < 0.1 and math.abs(lean(tubes[3])) < 0.1 and math.abs(math.abs(lean(tubes[2])) - 45) < 0.1,
        lean(tubes[1]) .. " " .. lean(tubes[2]) .. " " .. lean(tubes[3]))
    set("a", { layout = "wall", columns = 5, twist = 10 }); T.wait(4)
    tubes = light.output("a").tubes
    T.check("LUM-415 vrille : dix degrés de plus à chacun, celui du milieu droit", math.abs(lean(tubes[1]) + 20) < 0.1 and math.abs(lean(tubes[3])) < 0.1 and math.abs(lean(tubes[4]) - 10) < 0.1,
        lean(tubes[1]) .. " " .. lean(tubes[4]))
    -- Debout : une cage de tubes, un rideau bord à bord, et une cible qui ne les recouche pas.
    local function standing() return light.output("a").tubes end
    set("a", { ["position.x"] = 0, ["position.y"] = 60, ["position.z"] = 0 })
    set("a", { profile = "bbfx/tube-2m", layout = "circle", facing = "outward", count = 8, spacing = 1, twist = 0, on_end = true }); T.wait(4)
    local bad, radius = {}, standing()[1].from.z
    for i, t in ipairs(standing()) do
        local across = math.sqrt((t.to.x - t.from.x) ^ 2 + (t.to.z - t.from.z) ^ 2)
        if across > 0.01 or math.abs(t.to.y - t.from.y) < 36 or math.abs(math.sqrt(t.from.x ^ 2 + t.from.z ^ 2) - radius) > 0.01 then bad[#bad + 1] = i end
    end
    T.check("LUM-416 une cage : huit tubes debout sur un cercle", #standing() == 8 and #bad == 0, table.concat(bad, ", "))
    set("a", { layout = "line", facing = "front", count = 3, spacing = 0 }); T.wait(4)
    local gap = standing()[2].from.x - standing()[1].from.x
    T.check("LUM-416 debout et bord à bord : l'épaisseur d'un tube, pas sa longueur", gap > 0.2 and gap < 4, gap)
    set("a", { layout = "wall", facing = "front", count = 1, spacing = 1 })
    T.wait(4)
    local before = standing()[1]
    T.check("LUM-416 seul, il est debout aussi", math.abs(before.to.x - before.from.x) < 0.01 and math.abs(before.to.y - before.from.y) > 36)
    set("a", { on_end = false }); T.wait(4)
    T.check("LUM-416 et se recouche", math.abs(standing()[1].to.y - standing()[1].from.y) < 0.01)
    set("a", { ["position.y"] = 0 })
end

local function channels()
    fresh()
    local wide = '"beam":{"angle":[10,40]},"kind":"par",'
    -- Gradateur seul.
    rig("a", { profile = profile("gradateur", '"kind":"dimmer","modes":[{"channels":["dimmer"]}]'), count = 1, channel = 1, dimmer = 1 })
    same("LUM-420 gradateur plein", bytes(1, 1), { 255 })
    set("a", { dimmer = 0.5 }); T.wait(3)
    same("LUM-420 gradateur à moitié : la lumière qui paraît à moitié", bytes(1, 1), { byte(lin(0.5)) })
    -- La même fiche, d'une lampe qui s'adapte déjà à l'œil.
    set("a", { profile = profile("gradateur-oeil", '"kind":"dimmer","curve":"eye","modes":[{"channels":["dimmer"]}]') }); T.wait(4)
    same("LUM-421 lampe déjà adaptée à l'œil : la valeur telle quelle", bytes(1, 1), { 128 })

    -- Rouge, vert, bleu, sans gradateur.
    set("a", { profile = profile("rvb", wide .. '"modes":[{"channels":["red","green","blue"]}]'), dimmer = 0.8 })
    color("a", 1, 0.5, 0.25); T.wait(4)
    same("LUM-422 RVB : le gradateur passe dans les couleurs", bytes(1, 3), { byte(lin(0.8)), byte(lin(0.4)), byte(lin(0.2)) })
    -- Gradateur, rouge, vert, bleu, blanc : le blanc est retiré des trois couleurs.
    set("a", { profile = profile("rvbb", wide .. '"modes":[{"channels":["dimmer","red","green","blue","white"]}]') }); T.wait(4)
    local r, g, b = lin(1), lin(0.5), lin(0.25)
    same("LUM-423 RVBB : gradateur à part, le blanc retiré des couleurs", bytes(1, 5), { byte(lin(0.8)), byte(r - b), byte(g - b), 0, byte(b) }, 1)
    color("a", 1, 1, 1); T.wait(3)
    same("LUM-423 RVBB blanc : le blanc seul", bytes(1, 5), { byte(lin(0.8)), 0, 0, 0, 255 })
    set("a", { dimmer = 0 }); color("a", 1, 0, 0); T.wait(3)
    same("LUM-423 éteint : la couleur reste prête", bytes(1, 5), { 0, 255, 0, 0, 0 })
    set("a", { dimmer = 0.8 })

    -- Cyan, magenta, jaune, et un gradateur sur deux octets.
    set("a", { profile = profile("cmj", wide .. '"modes":[{"channels":["dimmer 16","cyan","magenta","yellow"]}]') })
    color("a", 1, 0.5, 0); T.wait(4)
    local high, low = pair(lin(0.8))
    same("LUM-424 CMJ et gradateur fin", bytes(1, 5), { high, low, 0, byte(1 - lin(0.5)), 255 }, 1)

    -- Une roue de couleurs, un obturateur, des motifs, un prisme.
    set("a", { profile = profile("roue", wide .. '"wheel":["#ffffff","#ff0000","#0000ff"],"gobos":["dots","bars"],"modes":[{"channels":["dimmer",{"does":"color_wheel","ranges":['
        .. '{"dmx":[0,9],"is":"color","value":[0,0]},{"dmx":[10,19],"is":"color","value":[1,1],"color":"#ff0000"},{"dmx":[20,29],"is":"color","value":[2,2],"color":"#0000ff"},{"dmx":[30,255],"is":"turn","value":[0,1]}]},'
        .. FLASHES .. ',{"does":"gobo","ranges":[{"dmx":[0,19],"is":"open"},{"dmx":[20,39],"is":"gobo","value":[1,1]},{"dmx":[40,59],"is":"gobo","value":[2,2]}]},'
        .. '{"does":"prism","ranges":[{"dmx":[0,99],"is":"open"},{"dmx":[100,199],"is":"value","value":[3,3]},{"dmx":[200,255],"is":"value","value":[8,8]}]},'
        .. '{"does":"prism_turn","ranges":[{"dmx":[0,100],"is":"value","value":[0,360]},{"dmx":[101,199],"is":"turn","value":[-2,-0.1]},{"dmx":[200,255],"is":"turn","value":[0.1,2]}]},{"does":"fixed","rest":0.2},"focus"]}]') })
    color("a", 0.9, 0.2, 0.1); T.wait(4)
    local d = byte(lin(0.8 * 0.9))
    same("LUM-425 roue : la couleur la plus proche, le reste au repos", bytes(1, 8), { d, 14, 14, 9, 49, 0, 51, 128 }, 0)
    color("a", 0.1, 0.2, 0.9); T.wait(3)
    T.equal("LUM-425 roue : bleu", bytes(1, 8)[2], 24)
    color("a", 0.9, 0.9, 0.8); T.wait(3)
    T.equal("LUM-425 roue : ouverte pour un blanc", bytes(1, 8)[2], 4)
    set("a", { gobo = 2, prism = 2, prism_turn = 2, strobe = 10, focus = 1 }); T.wait(3)
    local got = bytes(1, 8)
    T.check("LUM-426 motif, prisme et rotations dans leurs plages", got[4] == 49 and got[5] == 227 and got[6] == 255 and got[8] == 255, table.concat(got, " "))
    T.equal("LUM-426 dix éclats par seconde : au milieu de la plage", got[3], 70)
    light.desk { limit = 4 }; T.wait(3)
    T.equal("LUM-427 la limite d'éclats borne aussi le canal de l'appareil", bytes(1, 8)[3], 40)
    light.desk { limit = 0 }
    set("a", { gobo = 1, prism = 1, prism_turn = -2, strobe = 0 }); T.wait(3)
    got = bytes(1, 8)
    T.check("LUM-426 l'autre sens, l'autre motif, l'autre prisme", got[3] == 14 and got[4] == 29 and got[5] == 149 and got[6] == 101, table.concat(got, " "))
    set("a", { gobo = 0, prism = 0, prism_turn = 0 })

    -- Une lyre : le milieu de la course au repos, les canaux fins rangés à part, un canal retourné.
    set("a", { profile = profile("lyre", '"kind":"spot",' .. LYRE .. ',"modes":[{"channels":["pan","tilt","pan fine","tilt fine",{"does":"zoom","inverted":true},"dimmer"]}]'), pan = 0, tilt = 0, zoom = 0.25 })
    color("a", 1, 1, 1); T.wait(5)
    local ph, pl = pair(0.5)
    same("LUM-428 lyre au milieu de sa course", bytes(1, 6), { ph, ph, pl, pl, byte(0.75), byte(lin(0.8)) })
    set("a", { pan = 135, tilt = -45 }); T.wait(3)
    local th, tl
    ph, pl = pair(0.5 + 135 / 540); th, tl = pair(0.5 - 45 / 270)
    same("LUM-428 pan et tilt sur seize bits, canaux fins à leur place", bytes(1, 4), { ph, th, pl, tl }, 1)
    set("a", { pan = 270, tilt = 135 }); T.wait(3)
    same("LUM-428 butées", bytes(1, 4), { 255, 255, 255, 255 })
    set("a", { pan = 0, tilt = 0 })

    -- Cellule par cellule.
    set("a", { profile = profile("barre", '"kind":"bar","cells":{"columns":4,"rows":1,"step":[0.1,0],"colored":true},"modes":[{"name":"cellules","channels":["dimmer",{"each_cell":["red","green","blue"]}]},{"name":"bloc","channels":["red","green","blue"]}]') })
    color("a", 1, 0.5, 0); T.wait(4)
    local wanted = { byte(lin(0.8)) }
    for _ = 1, 4 do for _, v in ipairs({ 255, byte(lin(0.5)), 0 }) do wanted[#wanted + 1] = v end end
    same("LUM-429 barre : trois canaux par cellule, gradateur commun", bytes(1, 13), wanted)
    set("a", { mode = "bloc" }); T.wait(4)
    same("LUM-429 l'autre mode : trois canaux pour tout l'appareil", bytes(1, 4), { byte(lin(0.8)), byte(lin(0.4)), 0, 0 })

    -- Des canaux comme on en trouve dans les catalogues : force et éclats sur le même, gradateur retourné, obturateur seul.
    set("a", { profile = profile("partage", wide .. '"modes":[{"channels":[{"does":"dimmer","ranges":[{"dmx":[0,9],"is":"closed"},{"dmx":[10,109],"is":"value"},{"dmx":[110,199],"is":"flashes","value":[1,20]},{"dmx":[200,255],"is":"open"}]},'
        .. '{"does":"strobe","rest":1,"inverted":true}]}]'), dimmer = 1 }); T.wait(4)
    same("LUM-437 force et éclats sur un canal : la pleine force au bout de sa plage", bytes(1, 2), { 109, 255 })
    set("a", { dimmer = 0.5 }); T.wait(3)
    T.equal("LUM-437 à moitié, dans la même plage", bytes(1, 1)[1], math.floor(10 + lin(0.5) * 99 + 0.5))
    set("a", { dimmer = 0 }); T.wait(3)
    T.equal("LUM-437 éteint : la plage fermée", bytes(1, 1)[1], 4)
    set("a", { profile = profile("retourne", wide .. '"modes":[{"channels":[{"does":"dimmer","inverted":true}]}]'), dimmer = 1 }); T.wait(4)
    T.equal("LUM-438 gradateur retourné : plein à zéro", bytes(1, 1)[1], 0)
    light.desk { blackout = true }; T.wait(3)
    T.equal("LUM-438 un noir l'éteint vraiment", bytes(1, 1)[1], 255)
    light.desk { blackout = false }
    set("a", { profile = profile("obturateur", wide .. '"modes":[{"channels":[' .. FLASHES .. ',"focus"]}]'), dimmer = 0.6 }); T.wait(4)
    local on, seen = bytes(1, 1)[1], light.output("a").cells[1].x
    light.desk { blackout = true }; T.wait(3)
    T.check("LUM-439 sans gradateur : ouvert ou fermé, à l'image comme au câble", on == 14 and seen > 0.99 and bytes(1, 1)[1] == 0 and light.output("a").cells[1].x == 0, on .. " " .. seen .. " " .. bytes(1, 1)[1])
    light.desk { blackout = false }

    -- Les fiches livrées, chaque mode : autant de canaux que promis, et de la lumière.
    for _, id in ipairs({ "beam-head", "spot-head", "wash-head", "par-led", "profile", "blinder-2", "strobe", "bar-18", "tube-1m", "tube-2m" }) do
        local sheet = light.profile("bbfx/" .. id)
        for _, mode in ipairs(sheet and sheet.modes or {}) do
            set("a", { profile = "bbfx/" .. id, mode = mode.name, dimmer = 1 }); T.wait(4)
            local lit = 0
            local used = dbg.get("a", "channels")
            for _, v in ipairs(bytes(1, math.floor(used))) do lit = lit + (v > 0 and 1 or 0) end
            T.check("LUM-430 " .. id .. ", " .. mode.name, used == light.fixtures()[1].footprint and lit > 0 and dbg.get("a", "level") > 0.9 and dbg.node_error("a") == "", dbg.node_error("a") .. " " .. lit .. "/" .. used)
        end
    end
end

local function addresses()
    fresh()
    local wash = profile("huit", '"kind":"wash","modes":[{"channels":["dimmer","red","green","blue","white","amber","uv","fixed"]}]')
    rig("a", { profile = wash, count = 10 })
    rig("b", { profile = wash, count = 3 })
    local a, b = light.lamps("a"), light.lamps("b")
    T.check("LUM-431 à la suite : 1.1, 1.9… puis le nœud suivant", a[1].universe == 1 and a[1].channel == 1 and a[2].channel == 9 and a[10].channel == 73 and b[1].channel == 81 and b[1].universe == 1,
        a[1].channel .. " " .. a[10].channel .. " " .. b[1].channel)
    set("a", { count = 70 }); T.wait(4)
    a, b = light.lamps("a"), light.lamps("b")
    T.check("LUM-432 un appareil n'est jamais coupé entre deux univers", a[64].universe == 1 and a[64].channel == 505 and a[65].universe == 2 and a[65].channel == 1 and b[1].universe == 2 and b[1].channel == 49,
        a[65].universe .. "." .. a[65].channel .. " puis " .. b[1].universe .. "." .. b[1].channel)
    set("b", { universe = 3, channel = 100 }); T.wait(4)
    b = light.lamps("b")
    T.check("LUM-433 une adresse donnée est gardée", b[1].universe == 3 and b[1].channel == 100 and b[2].channel == 108)
    T.equal("LUM-433 aucun canal tenu par deux nœuds", #light.clashes(), 0)
    -- Neuf dalles par alimentation, deux alimentations par univers.
    set("a", { profile = "ereimul/elidy-s", mode = "Pixel Engine", count = 20 }); T.wait(5)
    a = light.lamps("a")
    T.check("LUM-434 ELIDY : l'alimentation de 225 canaux n'est jamais coupée", a[1].channel == 1 and a[9].channel == 201 and a[10].channel == 226 and a[18].channel == 426 and a[19].universe == 2 and a[19].channel == 1,
        a[10].channel .. " " .. a[19].universe .. "." .. a[19].channel)
    -- Neuf dalles qui lisent les mêmes canaux.
    set("a", { mode = "Animation Maker, 2 channels" }); T.wait(5)
    a = light.lamps("a")
    T.check("LUM-434 appareils partagés : la même adresse", a[1].channel == a[9].channel and a[10].channel ~= a[1].channel, a[1].channel .. " " .. a[10].channel)
    -- La limite d'une scène.
    set("a", { profile = wash, mode = "", count = 128 })
    for i = 1, 4 do rig("c" .. i, { profile = wash, count = 128 }) end
    T.wait(5)
    local all = 0
    for _, name in ipairs({ "a", "b", "c1", "c2", "c3", "c4" }) do all = all + #light.lamps(name) end
    T.equal("LUM-435 cinq cents appareils au plus dans une scène", all, 500)
    -- Une fiche inconnue.
    fresh()
    rig("a", { profile = "personne/inconnue", count = 2 })
    T.check("LUM-436 fiche absente : un appareil simple, et un message", #light.output("a").beams == 2 and (dbg.node_error("a") or "") ~= "", dbg.node_error("a"))
    set("a", { profile = "bbfx/par-led" }); T.wait(4)
    T.check("LUM-436 fiche retrouvée : plus de message", (dbg.node_error("a") or "") == "", dbg.node_error("a"))
end

local function desk()
    fresh()
    rig("a", { profile = profile("noir", '"kind":"spot",' .. LYRE .. ',"modes":[{"channels":["pan 16","tilt 16","dimmer","red","green","blue",{"does":"fixed","rest":0.4}]}]'), count = 2, channel = 1, pan = 90, tilt = 30 })
    T.wait(4)
    local before = bytes(1, 9)
    light.desk { master = 0.5 }; T.wait(3)
    T.equal("LUM-440 le maître baisse le gradateur", bytes(1, 9)[5], byte(0.5))
    light.desk { master = 1, blackout = true }; T.wait(4)
    local dark = bytes(1, 9)
    T.check("LUM-441 noir : plus de lumière, moteurs et réglages immobiles", dark[5] == 0 and dark[1] == before[1] and dark[2] == before[2] and dark[3] == before[3] and dark[9] == before[9], table.concat(dark, " "))
    T.equal("LUM-441 noir : rien à dessiner", #light.output("a").beams, 0)
    set("a", { pan = -90 }); T.wait(6)
    T.equal("LUM-441 pendant le noir, un nouveau panoramique attend", bytes(1, 9)[1], before[1])
    light.desk { blackout = false }; T.wait(4)
    T.check("LUM-441 la lumière revenue, il part", bytes(1, 9)[1] ~= before[1])
    set("a", { dimmer = 0 }); T.wait(3)
    light.desk { flash = true }; T.wait(3)
    T.equal("LUM-442 éclat du pupitre : plein, même gradateur fermé", bytes(1, 9)[5], 255)
    light.desk { flash = false, located = "a", lamp = 1 }; T.wait(3)
    local page = light.shown(1)
    T.check("LUM-443 repérer un appareil : lui seul s'allume, en blanc", page[5] == 0 and page[14] == 255 and page[15] == 255 and page[17] == 255, page[5] .. " " .. page[14])
    light.desk { located = "", lamp = -1 }; T.wait(3)
    -- Éteint par sa case : ses canaux ne sont plus écrits, ses lumières et son corps disparaissent.
    set("a", { dimmer = 1 }); T.wait(2)
    dbg.set("a", "enabled", 0); T.wait(4)
    T.check("LUM-444 nœud éteint : lumière à zéro", bytes(1, 9)[5] == 0 and light.output("a").shown == false)
    dbg.set("a", "enabled", 1); T.wait(4)
    T.check("LUM-444 rallumé", bytes(1, 9)[5] == 255 and light.output("a").shown == true)
end

--- Un modèle importé agrandit le corps qu'on lui prête : la tête bascule plus bas, et vise encore juste de tout près.
local function enlarged()
    fresh()
    local big = profile("grande", '"kind":"beam","body":{"yoke_drop":0.1,"head_drop":0.3,"lens_drop":0.2,"scale":3},' .. LYRE .. ',"modes":[{"channels":["pan 16","tilt 16","dimmer"]}]')
    rig("a", { profile = big, ["position.y"] = 100 })
    add("SceneObjectNode", "cible", { ["position.x"] = 30, ["position.y"] = 50, ["position.z"] = 20 })
    dbg.link("cible", "entity", "a", "target"); T.wait(260)
    local beam, target = light.output("a").beams[1], dbg.shown_place("cible")
    local x, y, z = target.x - beam.place.x, target.y - beam.place.y, target.z - beam.place.z
    local off = math.acos(math.min((beam.way.x * x + beam.way.y * y + beam.way.z * z) / math.sqrt(x * x + y * y + z * z), 1)) * 180 / math.pi
    T.check("LUM-470 un corps agrandi trois fois vise juste, de tout près", off < 1, off .. "°")
end

local function motion()
    fresh()
    dbg.tempo(120)
    local lyre = profile("mouvement", '"kind":"beam",' .. LYRE .. ',"modes":[{"channels":["pan 16","tilt 16","dimmer"]}]')
    rig("a", { profile = lyre, count = 4, spacing = 2, ["position.y"] = 100 })
    add("SceneObjectNode", "cible", { ["position.x"] = 60, ["position.y"] = 0, ["position.z"] = 80 })
    dbg.link("cible", "entity", "a", "target"); T.wait(4)
    -- Les moteurs mettent leur temps ; les canaux, eux, disent tout de suite où aller.
    T.wait(260)
    local worst = 0
    local target = dbg.shown_place("cible")
    for _, b in ipairs(light.output("a").beams) do
        local x, y, z = target.x - b.place.x, target.y - b.place.y, target.z - b.place.z
        local d = math.sqrt(x * x + y * y + z * z)
        worst = math.max(worst, math.acos(math.min((b.way.x * x + b.way.y * y + b.way.z * z) / d, 1)) * 180 / math.pi)
    end
    T.check("LUM-445 tous visent l'objet relié", worst < 1.5, worst .. "°")
    dbg.unlink("cible", "entity", "a", "target"); T.wait(260)
    -- Vitesse d'un vrai moteur : 270° par seconde pour 540° en deux secondes.
    set("a", { pan = -200 }); T.wait(200)
    dbg.replay(16, 60); T.frames(2)                 -- à pas fixe : la vitesse se compte en images
    set("a", { pan = 200 }); T.frames(2)
    local first = light.lamps("a")[1]
    T.near("LUM-446 le câble reçoit la cible tout de suite", first.pan, 200, 0.01)
    local from, images = first.motor_pan, 0
    while light.lamps("a")[1].motor_pan < 199.5 and images < 400 do T.frames(1); images = images + 1 end
    dbg.replay(); dbg.timeline_paused(false); T.wait(2)
    local took = (199.5 - from) / 270
    T.check("LUM-446 le corps suit à sa vitesse : 270° par seconde", from < 0 and math.abs(images / 60 - took) < 0.25, images / 60 .. " s au lieu de " .. took .. ", parti de " .. from)
    -- Figures : amplitude, et décalage d'un appareil au suivant.
    for _, figure in ipairs({ "sweep", "circle", "eight", "wave", "random" }) do
        set("a", { pan = 0, figure = figure, figure_size = 20, speed = 0.5, spread = 1, tilt = 0 })
        T.wait(4)
        local widest, apart = 0, 0
        for _ = 1, 40 do
            T.wait(3)
            local lamps = light.lamps("a")
            widest = math.max(widest, math.abs(lamps[1].tilt))
            apart = math.max(apart, math.abs(lamps[1].tilt - lamps[3].tilt), math.abs(lamps[1].tilt - lamps[2].tilt))
        end
        T.check("LUM-447 figure " .. figure .. " : dans son amplitude, décalée d'un appareil à l'autre", widest > 5 and widest < 20.1 and apart > 5, ("%.1f° et %.1f°"):format(widest, apart))
    end
    set("a", { figure = "none", fan = 60 }); T.wait(4)
    local lamps = light.lamps("a")
    T.check("LUM-448 éventail : 60° du premier au dernier, symétrique", math.abs(math.abs(lamps[1].tilt) - 30) < 0.1 and math.abs(math.abs(lamps[4].tilt) - 30) < 0.1 and math.abs(math.abs(lamps[2].tilt) - 10) < 0.1,
        lamps[1].tilt .. " " .. lamps[2].tilt)
    T.wait(200)
    local beams = light.output("a").beams
    T.check("LUM-448 vers l'extérieur", beams[1].way.x < -0.45 and beams[4].way.x > 0.45, beams[1].way.x)
end

local function network()
    fresh()
    local lyre = profile("miroir", '"kind":"spot",' .. LYRE .. ',"gobos":["dots","bars"],"modes":[{"channels":["pan 16","tilt 16","dimmer","red","green","blue","white","zoom",'
        .. '{"does":"gobo","ranges":[{"dmx":[0,19],"is":"open"},{"dmx":[20,39],"is":"gobo","value":[1,1]},{"dmx":[40,59],"is":"gobo","value":[2,2]}]},' .. FLASHES .. ']}]')
    rig("show", { profile = lyre, count = 3, channel = 1, pan = 77, tilt = -33, dimmer = 0.7, zoom = 0.6, gobo = 2 })
    color("show", 0.9, 0.5, 0.2)
    -- Personne n'envoie : éteint, sans erreur.
    rig("copie", { profile = lyre, count = 3, channel = 1, universe = 1, source = "network" })
    if not light.desk().reach then
        T.wait(5)
        T.equal("LUM-450 personne n'envoie : tout est éteint", #light.output("copie").beams, 0)
        print("  (aller-retour par le réseau : relancer avec BBFX_DMX=local)")
        return
    end
    light.routes { { universe = 1, protocol = "artnet", address = "127.0.0.1", remote = 1, enabled = true } }
    light.allow(true)
    local heard = T.wait_until(function() return #light.output("copie").beams == 3 end, 400)
    T.check("LUM-451 l'univers revient par le réseau", heard)
    T.wait(20)
    local a, b = light.lamps("show"), light.lamps("copie")
    local function near(key, slack) for i = 1, 3 do if math.abs(a[i][key] - b[i][key]) > slack then return false, key .. " " .. a[i][key] .. " / " .. b[i][key] end end return true end
    for key, slack in pairs({ pan = 0.02, tilt = 0.02, zoom = 0.005, gobo = 0, strobe = 0 }) do T.check("LUM-451 " .. key .. " : la copie fait ce que fait le show", near(key, slack)) end
    T.check("LUM-451 la couleur, blanc compris", math.abs(a[1].hue.y - b[1].hue.y) < 0.02 and math.abs(a[1].hue.z - b[1].hue.z) < 0.02, b[1].hue.y .. " " .. b[1].hue.z)
    -- Le gradateur et la couleur se partagent la force autrement ; la lumière montrée, elle, est la même.
    local mine, theirs, gap = light.output("show").cells, light.output("copie").cells, 0
    for i, c in ipairs(mine) do for _, k in ipairs({ "x", "y", "z" }) do gap = math.max(gap, math.abs(c[k] - theirs[i][k])) end end
    T.check("LUM-451 la même lumière à l'image", gap < 0.01, gap)
    light.allow(false)
    light.routes {}
end

local function layers()
    fresh()
    local dalle = profile("dalle", DALLE)
    rig("a", { profile = dalle, count = 2, facing = "front", spacing = 1.2, channel = 1 })
    rig("b", { profile = dalle, count = 1, facing = "front", channel = 101, ["position.y"] = 100 })
    add("LightGroupNode", "groupe", { dimmer = 0.5 })
    dbg.link("groupe", "light", "a", "light"); dbg.link("groupe", "light", "b", "light"); T.wait(4)
    T.check("LUM-452 un groupe baisse tous ceux qui lui sont reliés", bytes(1, 1)[1] == byte(lin(0.5)) and bytes(101, 1)[1] == byte(lin(0.5)), bytes(1, 1)[1])
    set("groupe", { flash = 1 }); T.wait(3)
    T.equal("LUM-452 son éclat les ouvre en grand", bytes(1, 1)[1], 255)
    set("groupe", { flash = 0, amount = 0 }); T.wait(3)
    T.equal("LUM-452 à zéro, il ne change rien", bytes(1, 1)[1], 255)
    set("groupe", { amount = 1 })
    dbg.set("groupe", "enabled", 0); T.wait(3)
    T.equal("LUM-452 éteint, il ne change rien", bytes(1, 1)[1], 255)
    dbg.set("groupe", "enabled", 1); T.wait(2)
    -- Un motif sur deux nœuds : un seul ensemble de trois appareils.
    do
        local plain = { a = light.output("a").cells, b = light.output("b").cells }
        add("LightPatternNode", "motif", { pattern = "run", grain = "fixture", direction = "one after the other", speed = 0, phase = 0.4 })
        dbg.link("motif", "light", "a", "light"); dbg.link("motif", "light", "b", "light"); T.wait(5)
        T.equal("LUM-453 un motif relié à deux nœuds, sans erreur", dbg.node_error("motif") or "", "")
        T.equal("LUM-453 vingt-quatre cellules", #light.output("a").cells, 24)
        for name, was in pairs(plain) do
            local changed = 0
            for i, c in ipairs(light.output(name).cells) do if math.abs(c.x - was[i].x) > 0.02 then changed = changed + 1 end end
            T.check("LUM-453 il change la lumière du nœud « " .. name .. " »", changed > 0, changed)
        end
    end
end

local function looks()
    fresh()
    dbg.tempo(120)
    rig("a", { profile = "bbfx/par-led", count = 6, spacing = 2, dimmer = 0, ["position.y"] = 100, channel = 1 })
    add("LightGroupNode", "groupe", { dimmer = 1 })
    dbg.link("groupe", "light", "a", "light")
    light.store_look("noir")
    set("a", { dimmer = 1, zoom = 1 }); color("a", 1, 0, 0); set("groupe", { dimmer = 0.5 }); T.wait(2)
    light.store_look("rouge")
    T.equal("LUM-454 deux looks", table.concat(light.looks(), ","), "noir,rouge")
    light.play("look:noir@0"); T.wait(3)
    T.check("LUM-454 rappel immédiat", dbg.get("a", "dimmer") == 0 and dbg.get("groupe", "dimmer") == 1, dbg.get("a", "dimmer"))
    set("a", { count = 4, ["position.x"] = 50 })
    light.play("look:rouge@2")
    T.wait(3)
    T.check("LUM-455 un fondu part de l'état du moment", dbg.get("a", "dimmer") < 0.4, dbg.get("a", "dimmer"))
    T.wait_until(function() return dbg.get("a", "dimmer") > 0.45 end, 200)
    local half = dbg.get("a", "dimmer")
    T.check("LUM-455 au milieu, tout est à mi-chemin", math.abs(dbg.get("groupe", "dimmer") - (1 - half * 0.5)) < 0.02 and math.abs(dbg.get("a", "zoom") - (0.25 + 0.75 * half)) < 0.02, dbg.get("groupe", "dimmer"))
    T.wait_until(function() return dbg.get("a", "dimmer") == 1 end, 300)
    T.check("LUM-455 il arrive juste", dbg.get("a", "dimmer") == 1 and dbg.get("groupe", "dimmer") == 0.5 and dbg.get("a", "color.g") == 0)
    T.check("LUM-456 un look ne touche ni au nombre ni à la place", #light.lamps("a") == 4 and dbg.get("a", "position.x") == 50)
    -- Un fondu qui parcourt la scène.
    light.look_travel("noir", "right")
    light.play("look:noir@4")
    T.wait_until(function() return light.lamps("a")[1].level < 0.3 end, 300)
    local lamps = light.lamps("a")
    T.check("LUM-457 fondu de gauche à droite : la première s'éteint avant la dernière", lamps[1].level < lamps[4].level - 0.2, lamps[1].level .. " / " .. lamps[4].level)
    T.wait_until(function() return light.lamps("a")[4].level == 0 end, 400)
    lamps = light.lamps("a")
    T.check("LUM-457 à la fin, toutes y sont", lamps[1].level == 0 and lamps[4].level == 0, lamps[4].level)
    -- Enregistrés avec le projet.
    T.reopen("looks")
    T.equal("LUM-458 le projet garde ses looks", table.concat(light.looks(), ","), "noir,rouge")
    light.play("look:rouge@0"); T.wait(4)
    T.check("LUM-458 et ils marchent encore", dbg.get("a", "dimmer") == 1 and dbg.get("groupe", "dimmer") == 0.5)
    dbg.rename("a", "rampe"); T.wait(3)
    light.play("look:noir@0"); T.wait(4)
    T.equal("LUM-459 un nœud renommé garde ses looks", dbg.get("rampe", "dimmer"), 0)
end

--- La vitesse des éclats tournée à la main, loin dans le morceau : jamais plus d'éclats que la limite du pupitre.
local function flashes()
    light.desk { limit = 4 }
    local wide = '"beam":{"angle":[10,40]},"kind":"par",'
    for name, id in pairs({ ["avec son canal d'éclats"] = "bbfx/spot-head", ["sans canal d'éclats"] = profile("sans_eclats", wide .. '"modes":[{"channels":["dimmer"]}]') }) do
        rig("a", { profile = id, count = 3, spacing = 2, strobe = 0.4 })
        T.wait(4)
        dbg.replay(150, 60); T.wait(3)
        local rises, frames, was, together = {}, 0, false, true
        for i = 1, 300 do                                       -- trois secondes de montée, puis deux à pleine vitesse
            dbg.set("a", "strobe", 0.4 + math.min(i / 180, 1) * 9.6)
            T.wait(1); frames = frames + 1
            local cells = light.output("a").cells
            local lit = cells[1].x + cells[1].y + cells[1].z > 0.01
            for k = 2, #cells do if (cells[k].x + cells[k].y + cells[k].z > 0.01) ~= lit then together = false end end
            if lit and not was then rises[#rises + 1] = i end
            was = lit
        end
        dbg.replay()
        local worst = 0
        for i = 1, #rises do
            local n = 0
            for k = i, #rises do if rises[k] < rises[i] + 59 then n = n + 1 end end
            worst = math.max(worst, n)
        end
        T.check("LUM-463 éclats " .. name .. " : quatre au plus dans la pire seconde", worst <= 4 and #rises >= 8, worst .. " dans la pire, " .. #rises .. " en tout")
        T.check("LUM-463 éclats " .. name .. " : toutes les lampes ensemble", together)
        T.wait(2)
    end
    light.desk { limit = 0 }
end

local function replayed()
    fresh()
    dbg.tempo(120)
    rig("a", { profile = "bbfx/spot-head", count = 6, spacing = 2, ["position.y"] = 100, figure = "random", figure_size = 30, speed = 0.5, strobe = 3, afterglow = 0.3, gobo = 2, gobo_turn = 0.4 })
    rig("b", { profile = "bbfx/blinder-2", count = 4, spacing = 2, ["position.y"] = 100, ["position.z"] = -60, strobe = 2 })
    local function pass()
        dbg.replay(16)
        local seen = {}
        for _ = 1, 90 do
            T.frames(1)
            for _, name in ipairs({ "a", "b" }) do
                for _, lamp in ipairs(light.lamps(name)) do seen[#seen + 1] = ("%.6f %.6f"):format(lamp.motor_pan, lamp.motor_tilt) end
                for _, c in ipairs(light.output(name).cells) do seen[#seen + 1] = ("%.6f"):format(c.x) end
            end
        end
        dbg.replay()
        return table.concat(seen, ",")
    end
    local once, twice = pass(), pass()
    T.check("LUM-460 deux passages à pas fixe : mouvements et lumières identiques", once == twice)
    -- Le même morceau de show, exporté deux fois : les mêmes fichiers, au point près.
    add("FixtureNode", "tubes", { profile = "bbfx/tube-1m", count = 8, layout = "arch", facing = "front", spacing = 1, ["position.y"] = 20 })
    add("FixtureNode", "dalles", { profile = "ereimul/elidy-s", count = 6, facing = "front", spacing = 0.6, ["position.y"] = 60, ["position.z"] = -80, dimmer = 0.6 })
    add("LightPatternNode", "motif", { pattern = "sparkle" })
    dbg.link("motif", "light", "dalles", "light"); dbg.link("motif", "light", "tubes", "light")
    add("FogNode", "brume", { fog_type = "exp", density = 0.0008, dust = 1 })
    dbg.hdr(true)
    local function export(name)
        local place = dbg.user_folder("exports") .. "/parc_" .. os.time() .. "_" .. name
        dbg.export_part { target = place, width = 320, height = 180, fps = 30, from = 16, to = 19 }
        T.wait_until(function() return not dbg.exporting() end, 900)
        T.equal("LUM-462 l'export « " .. name .. " » se termine sans faute", dbg.export_error(), "")
        local pictures = {}
        for i, n in ipairs({ 1, 20, 45 }) do
            local file = io.open(("%s/frame_%06d.png"):format(place, n), "rb")
            pictures[i] = file and file:read("a") or ""
            if file then file:close() end
        end
        return pictures
    end
    T.ready(9)
    local first = export("premier"); T.wait(37)
    local second = export("second")
    for i, n in ipairs({ 1, 20, 45 }) do T.check("LUM-462 deux exports d'un parc : même image " .. n, #first[i] > 1000 and first[i] == second[i], #first[i] .. " et " .. #second[i] .. " octets") end
    T.check("LUM-462 et la lumière bouge d'un moment à l'autre", first[1] ~= first[2] and first[2] ~= first[3])
end

local function cost()
    fresh()
    dbg.tempo(120)
    for i = 1, 4 do
        rig("a" .. i, { profile = i == 1 and "bbfx/beam-head" or i == 2 and "bbfx/par-led" or i == 3 and "bbfx/spot-head" or "bbfx/wash-head", count = 125, layout = "grid", spacing = 1,
                        ["position.y"] = 160, ["position.z"] = -100 * i, figure = "circle" })
    end
    T.wait(60)
    local all = 0
    for i = 1, 4 do all = all + #light.lamps("a" .. i) end
    T.equal("LUM-461 cinq cents appareils", all, 500)
    local best = 1e9
    light.measure(true)
    for _ = 1, 3 do
        dbg.perf_clear()
        T.wait(90)
        local sum = 0
        for _, line in ipairs(dbg.perf_report().lines) do if line.kind == "node" and line.name:match("^a%d$") then sum = sum + line.cpu end end
        best = math.min(best, sum)
    end
    light.measure(false)
    print(("MESURE: 500 appareils mobiles, %.2f ms de calcul par image"):format(best))
    T.timed("LUM-461 moins de 1,5 ms de calcul", best > 0 and best < 1.5 * T.unhurried, best .. " ms")
    keep("500")
end

-- ── Reprises : cibles, scènes, looks parcourus, appareils partagés, clarté, réseau (LUM-890 à 929) ─────────────────

local RVB = '"beam":{"angle":[10,40]},"kind":"par","modes":[{"channels":["dimmer","red","green","blue"]}]'

--- Range ces nœuds dans une scène neuve ; `beats` : la durée de son arrivée.
local function scene(name, nodes, beats)
    dbg.scene_make(name, nodes)
    T.wait_until(function() return dbg.scene_list()[name] ~= nil end, 100)
    if beats then set(name, { transition = "crossfade", beats = beats }) end
    T.wait(2)
end
--- La montre, jusqu'à la fin de son arrivée ; "" : rien que le décor commun.
local function show(name)
    dbg.scene_show(name)
    T.wait_until(function() local mix = dbg.scene_mix(); return mix.to == name and mix.part >= 1 end, 900)
    T.wait(3)
end
local function levels(name) local out = {} for i, lamp in ipairs(light.lamps(name)) do out[i] = lamp.level end return out end
local function said(list) local out = {} for i, v in ipairs(list) do out[i] = ("%.2f"):format(v) end return table.concat(out, " ") end
local function farthest(a, b) local worst = #a == #b and 0 or 99 for i = 1, math.min(#a, #b) do worst = math.max(worst, math.abs(a[i] - b[i])) end return worst end

local function aims()
    fresh()
    dbg.tempo(120)
    local lyre = profile("mouvement", '"kind":"beam",' .. LYRE .. ',"modes":[{"channels":["pan 16","tilt 16","dimmer"]}]')
    -- Une figure tourne autour de la cible : elle n'emporte pas la visée avec elle.
    rig("a", { profile = lyre, count = 1, ["position.y"] = 60 })
    add("SceneObjectNode", "cible")
    dbg.link("cible", "entity", "a", "target")
    set("a", { figure = "circle", figure_size = 20, speed = 1, spread = 0 })
    dbg.replay(16, 60); T.frames(4)
    local least, most = 999, -999
    for _ = 1, 120 do
        T.frames(1)
        local pan = light.lamps("a")[1].pan
        least, most = math.min(least, pan), math.max(most, pan)
    end
    T.check("LUM-890 cercle de 20° sur une cible juste dessous : le panoramique reste autour d'elle", least > -60 and most < 60 and most - least > 20, ("%.1f à %.1f"):format(least, most))
    set("cible", { ["position.x"] = 60 * math.tan(math.rad(15)) }); set("a", { figure_size = 45, speed = 0.25 }); T.frames(4)
    local jump, was = 0, light.lamps("a")[1].pan
    for _ = 1, 240 do
        T.frames(1)
        local pan = light.lamps("a")[1].pan
        jump, was = math.max(jump, math.abs(pan - was)), pan
    end
    dbg.replay(); T.wait(2)
    T.check("LUM-890 cercle de 45° autour d'une cible à 15° : jamais d'une butée à l'autre", jump <= 90, jump)

    -- Un appareil qui n'a que la bascule vise dans son plan.
    rig("barre", { profile = "bbfx/bar-18", count = 1, ["position.y"] = 1200 })
    set("cible", { ["position.x"] = 1000, ["position.y"] = 200, ["position.z"] = 1000 })
    dbg.link("cible", "entity", "barre", "target"); T.wait(4)
    local bar = light.lamps("barre")[1]
    T.check("LUM-891 une barre sans panoramique bascule vers la cible, sans la dépasser", math.abs(bar.tilt - 45) < 0.5 and bar.pan == 0, bar.tilt .. ", pan " .. bar.pan)
    dbg.unlink("cible", "entity", "barre", "target")
    set("barre", { count = 4, spacing = 1.2, fan = 60 }); T.wait(4)
    local tilts = {}
    for i, lamp in ipairs(light.lamps("barre")) do tilts[i] = math.abs(lamp.tilt) end
    T.check("LUM-891 un éventail en travers de leur axe ne les fait pas basculer", math.max(table.unpack(tilts)) < 0.1, said(tilts))

    -- Une cible suivie au-delà d'un demi-tour : une lampe de plus ne fait pas refaire le tour aux autres.
    rig("tour", { profile = lyre, count = 4, spacing = 0.1, ["position.y"] = 60, channel = 201 })
    dbg.link("cible", "entity", "tour", "target")
    for angle = 0, 230, 5 do
        set("cible", { ["position.x"] = 100 * math.sin(math.rad(angle)), ["position.y"] = 0, ["position.z"] = 100 * math.cos(math.rad(angle)) })
        T.wait(1)
    end
    T.wait(3)
    local before = light.lamps("tour")
    local cable = bytes(201, 20)
    T.check("LUM-892 la cible a mené les lyres au-delà d'un demi-tour", math.abs(before[1].pan) > 180, before[1].pan)
    set("tour", { count = 5 }); T.wait(3)
    local after, worst = light.lamps("tour"), 0
    for i = 1, 4 do worst = math.max(worst, math.abs(after[i].pan - before[i].pan)) end
    T.check("LUM-892 une cinquième lampe : les quatre autres restent où elles visaient", #after == 5 and worst < 5, worst)
    local now, gap = bytes(201, 20), 0
    for i = 1, 20, 5 do gap = math.max(gap, math.abs(now[i] - cable[i])) end
    T.check("LUM-892 sur le câble aussi", gap <= 3, gap)
end

local function scenes()
    fresh()
    dbg.tempo(120)
    local lamp = profile("rampe_rvb", RVB)
    -- Un motif endormi, relié à des appareils du décor commun dont l'un disparaît.
    for i = 1, 3 do rig("n" .. i, { profile = lamp, count = 2, channel = 1 + 8 * (i - 1) }) end
    add("LightPatternNode", "motif", { pattern = "run", speed = 0 })
    for i = 1, 3 do dbg.link("motif", "light", "n" .. i, "light") end
    add("LightGroupNode", "vide")
    T.wait(3)
    scene("A", { "motif" }); scene("B", { "vide" })
    T.equal("LUM-893 le motif de la scène A garde ses trois liens", T.link_count("motif", "light", "n1", "light") + T.link_count("motif", "light", "n2", "light") + T.link_count("motif", "light", "n3", "light"), 3)
    show("A"); show("B")
    dbg.delete("n1"); T.wait(10)
    T.check("LUM-893 supprimer un appareil pendant que son motif dort", not T.exists("n1") and #light.output("n2").cells == 2 and (dbg.node_error("motif") or "") == "" and (dbg.node_error("n2") or "") == "", dbg.node_error("motif"))
    show("A")
    T.check("LUM-893 et le motif reprend sur ceux qui restent", #light.output("n3").cells == 2 and (dbg.node_error("motif") or "") == "", dbg.node_error("motif"))

    -- Une lampe du décor commun prend la couleur de la scène montrée, et d'elle seule.
    fresh()
    rig("rampe", { profile = lamp, count = 2, channel = 1 })
    add("LightGroupNode", "rouge"); color("rouge", 1, 0, 0)
    add("LightGroupNode", "vert"); color("vert", 0, 1, 0)
    dbg.link("rouge", "light", "rampe", "light"); dbg.link("vert", "light", "rampe", "light"); T.wait(2)
    scene("A", { "rouge" }, 4); scene("B", { "vert" }, 4)
    show("A")
    same("LUM-894 la scène A montrée : rouge", bytes(1, 4), { 255, 255, 0, 0 })
    show("B")
    same("LUM-894 la scène B montrée : vert, sans reste de l'autre", bytes(1, 4), { 255, 0, 255, 0 })
    show("")
    same("LUM-894 aucune des deux : la lampe seule, blanche", bytes(1, 4), { 255, 255, 255, 255 })
    show("A")
    dbg.scene_show("B")
    T.wait_until(function() local mix = dbg.scene_mix(); return mix.to == "B" and mix.part > 0.4 end, 400)
    local mix, c = dbg.scene_mix(), light.output("rampe").cells[1]
    T.check("LUM-894 à mi-passage : la moyenne des deux", mix.part < 0.8 and math.abs(c.x - lin(1 - mix.part)) < 0.03 and math.abs(c.y - lin(mix.part)) < 0.03 and c.z < 0.01,
        ("part %.2f : %.2f %.2f %.2f"):format(mix.part, c.x, c.y, c.z))

    -- Un motif commun relié aux appareils de deux scènes ne compte que ceux qui sont à l'image.
    fresh()
    rig("ici", { profile = lamp, count = 4, channel = 1 }); rig("ailleurs", { profile = lamp, count = 4, channel = 1 })
    add("LightPatternNode", "motif", { pattern = "run", direction = "one after the other", grain = "fixture", speed = 0, phase = 0.4, size = 0.2, tail = 0.5 })
    dbg.link("motif", "light", "ailleurs", "light"); dbg.link("motif", "light", "ici", "light"); T.wait(2)
    scene("A", { "ici" }); scene("B", { "ailleurs" })
    show("A")
    local together = light.output("ici").cells
    dbg.unlink("motif", "light", "ailleurs", "light"); T.wait(4)
    local alone, gap, spread = light.output("ici").cells, 0, 0
    for i = 1, 4 do gap = math.max(gap, math.abs(together[i].x - alone[i].x)); spread = math.max(spread, math.abs(alone[i].x - alone[1].x)) end
    T.check("LUM-895 un motif relié à deux scènes court sur la rangée montrée, comme si elle était seule", gap < 1e-3 and spread > 0.1, gap .. ", écart entre lampes " .. spread)

    -- La rémanence ne traverse pas un sommeil.
    fresh()
    rig("tenace", { profile = lamp, count = 1, channel = 1, afterglow = 3 }); add("LightGroupNode", "vide"); T.wait(2)
    scene("A", { "tenace" }); scene("B", { "vide" })
    show("A"); T.wait(30)
    T.equal("LUM-896 la lampe est pleine", bytes(1, 1)[1], 255)
    show("B"); set("tenace", { dimmer = 0 }); T.wait(4)
    dbg.scene_show("A")
    T.wait_until(function() return dbg.scene_mix().to == "A" end, 200)
    T.equal("LUM-896 revenue éteinte, elle l'est dès la première image", bytes(1, 1)[1], 0)
    T.wait(3)
    T.equal("LUM-896 et le reste", bytes(1, 1)[1], 0)

    -- Les canaux au milieu d'un fondu, image par image : la lumière à sa part, les moteurs entre les deux, la roue de motifs au milieu.
    fresh()
    dbg.tempo(120)
    local spot = profile("passage", '"kind":"spot",' .. LYRE .. ',"gobos":["dots","bars"],"modes":[{"channels":["pan 16","tilt 16","dimmer",{"does":"gobo","ranges":[{"dmx":[0,19],"is":"open"},{"dmx":[20,39],"is":"gobo","value":[1,1]},{"dmx":[40,59],"is":"gobo","value":[2,2]}]}]}]')
    rig("un", { profile = spot, count = 1, channel = 1, pan = -90, tilt = 20, gobo = 1 })
    rig("deux", { profile = spot, count = 1, channel = 1, pan = 90, tilt = -40, gobo = 2, dimmer = 0.5 }); T.wait(2)
    scene("A", { "un" }, 4); scene("B", { "deux" }, 4)
    show("A"); show("B"); show("A")
    local first = bytes(1, 6)
    dbg.replay(16); T.frames(4)
    dbg.scene_show("B")
    local bad, half, seen = {}, nil, 0
    local coming = byte(lin(0.5))
    for _ = 1, 90 do
        T.frames(1)
        local at = dbg.scene_mix()
        if at.to == "B" and at.part > 0 and at.part < 1 then
            seen = seen + 1
            local got = bytes(1, 6)
            local pan, tilt = 0.5 + (-90 + 180 * at.part) / 540, 0.5 + (20 - 60 * at.part) / 270
            local right = math.abs(got[5] - (255 * (1 - at.part) + coming * at.part)) <= 1
                and math.abs(got[1] * 256 + got[2] - pan * 65535) <= 2 and math.abs(got[3] * 256 + got[4] - tilt * 65535) <= 2 and got[6] == (at.part < 0.4999 and first[6] or 49)
            if not right then bad[#bad + 1] = ("%.3f : %s"):format(at.part, table.concat(got, " ")) end
            if math.abs(at.part - 0.5) < 0.005 then half = got end
        end
    end
    dbg.replay()
    T.check("LUM-897 les canaux pendant un fondu, à une valeur près", seen > 50 and #bad == 0, seen .. " images, " .. #bad .. " fausses, d'abord " .. tostring(bad[1]))
    T.check("LUM-897 au milieu : la moitié des deux lumières, les moteurs à mi-course", half and math.abs(half[5] - (255 + coming) / 2) <= 1 and math.abs(half[1] - 127.5) <= 1, half and table.concat(half, " "))
end

local function travels()
    fresh()
    dbg.tempo(120)
    rig("a", { profile = "bbfx/par-led", count = 6, spacing = 2, ["position.y"] = 100, channel = 1, dimmer = 0 }); T.wait(2)
    light.store_look("noir")
    set("a", { dimmer = 1 }); color("a", 1, 0, 0); T.wait(2)
    light.store_look("rouge")
    light.look_travel("rouge", "right")

    -- Dans la partition : le milieu du fondu ne dépend pas de l'endroit d'où l'on vient.
    bbfx.score.write({ { name = "Debut", bars = 2 }, { name = "Suite", bars = 6 } }, { { "look:noir@0", section = "Debut", bar = 1 }, { "look:rouge@8", section = "Suite", bar = 1 } })
    T.wait(3)
    local function at(from) dbg.replay(from); T.frames(8); dbg.replay(12); T.frames(3); return bytes(1, 48) end
    local early, late = at(1), at(28)
    same("LUM-898 aller au milieu d'un fondu de look, depuis le début ou depuis la fin : mêmes octets", early, late)
    local level = light.lamps("a")[1].level
    T.check("LUM-898 et c'est bien le milieu", level > 0.45 and level < 0.6, level)
    -- Au milieu d'un autre passage du même fondu, en plein parcours cette fois : ce qui se voyait ne compte pas davantage.
    dbg.replay(7.9); T.frames(20)
    dbg.replay(12); T.frames(3)
    same("LUM-898 depuis le fondu lui-même", bytes(1, 48), early)
    dbg.replay(); T.wait(2)
    bbfx.score.write({ { name = "Seule", bars = 4 } }, {}); T.wait(2)

    -- Un second look, au quart du premier fondu : personne ne saute. À pas fixe, trente images par seconde.
    dbg.replay(0); T.frames(3)
    light.play("look:noir@0"); T.frames(3)
    light.play("look:rouge@8"); T.frames(36)
    local was, worst = levels("a"), 0
    T.check("LUM-899 le premier fondu est en route", was[1] > 0.7 and was[6] < 0.05, said(was))
    light.play("look:noir@4")
    for _ = 1, 70 do
        T.frames(1)
        local now = levels("a")
        worst, was = math.max(worst, farthest(now, was)), now
    end
    dbg.replay(); T.wait(2)
    T.check("LUM-899 un look rappelé en plein parcours part de ce que chaque lampe montre", worst < 0.1, worst)
    T.check("LUM-899 et arrive", math.max(table.unpack(levels("a"))) == 0, said(levels("a")))

    -- Un nœud que le look éteint, puis allume : chaque lampe à son tour.
    set("a", { dimmer = 1 }); dbg.set("a", "enabled", 0); T.wait(3)
    light.store_look("coupe")
    dbg.set("a", "enabled", 1); T.wait(3)
    light.store_look("plein")
    light.look_travel("coupe", "right"); light.look_travel("plein", "right")
    light.play("look:coupe@4"); T.wait(2)
    T.wait_until(function() return light.lamps("a")[1].level < 0.02 end, 300)
    local now = levels("a")
    T.check("LUM-900 un look qui éteint le nœud : la première lampe à zéro, la dernière encore pleine", now[1] < 0.02 and now[6] > 0.98 and dbg.get("a", "enabled") == 1, said(now))
    T.wait_until(function() return dbg.get("a", "enabled") == 0 end, 400)
    T.check("LUM-900 à la fin, il est éteint", dbg.get("a", "enabled") == 0 and light.output("a").shown == false)
    light.play("look:plein@4"); T.wait(2)
    T.check("LUM-901 un look qui allume le nœud : il est allumé, ses lampes pas encore", dbg.get("a", "enabled") == 1 and light.lamps("a")[6].level < 0.05, said(levels("a")))
    T.wait_until(function() return light.lamps("a")[1].level > 0.98 end, 300)
    now = levels("a")
    T.check("LUM-901 la première s'allume, la dernière attend", now[1] > 0.98 and now[6] < 0.02, said(now))
    T.wait_until(function() return light.lamps("a")[6].level == 1 end, 400)
    T.check("LUM-901 à la fin, toutes y sont", math.min(table.unpack(levels("a"))) == 1, said(levels("a")))

    -- Un parc plus large dans une scène qui dort ne ralentit pas le parcours de celui qu'on voit.
    fresh()
    rig("ici", { profile = "bbfx/par-led", count = 6, spacing = 2, channel = 1, dimmer = 0 }); rig("loin", { profile = "bbfx/par-led", count = 24, spacing = 2, channel = 1, dimmer = 0 }); T.wait(2)
    scene("A", { "ici" }); scene("B", { "loin" })
    show("B"); show("A")
    light.store_look("noir"); set("ici", { dimmer = 1 }); set("loin", { dimmer = 1 }); T.wait(2)
    light.store_look("plein"); light.look_travel("plein", "right")
    local function middle()
        dbg.replay(16); T.frames(3)
        light.play("look:noir@0"); T.frames(3)
        light.play("look:plein@8"); T.frames(60)
        local out = levels("ici")
        dbg.replay(); T.wait(4)
        return out
    end
    local wide = middle()
    dbg.delete("loin"); T.wait(4)
    local lone = middle()
    T.check("LUM-902 le parcours se mesure sur ce qui est à l'image", farthest(wide, lone) < 1e-3 and lone[1] > 0.9 and lone[6] < 0.1, said(wide) .. " et seul " .. said(lone))

    -- Le motif d'un look change d'un coup.
    fresh()
    rig("a", { profile = "bbfx/spot-head", count = 1, channel = 1, gobo = 1 }); T.wait(2)
    light.store_look("un"); set("a", { gobo = 5, zoom = 1 }); T.wait(2); light.store_look("cinq")
    light.play("look:un@0"); T.wait(3)
    light.play("look:cinq@4")
    local met = {}
    T.wait_until(function() local s = light.lamps("a")[1]; met[s.gobo] = true; return s.zoom == 1 end, 400)
    T.check("LUM-903 d'un look au motif 1 à un look au motif 5 : jamais 2, 3 ou 4", met[1] and met[5] and not (met[0] or met[2] or met[3] or met[4]))

    -- Un nom de nœud déjà gardé par un look, sans nœud pour le porter.
    fresh()
    rig("Wash", { profile = "bbfx/par-led", count = 1, dimmer = 0.2 }); rig("Wash 2", { profile = "bbfx/par-led", count = 1, dimmer = 0.7 }); T.wait(2)
    light.store_look("garde")
    dbg.delete("Wash"); T.wait(4)
    local text = dbg.document_text()
    dbg.rename("Wash 2", "Wash"); T.wait(3)
    set("Wash", { dimmer = 0 }); light.play("look:garde@0"); T.wait(3)
    T.near("LUM-904 un nœud renommé du nom d'un disparu garde ses propres valeurs", dbg.get("Wash", "dimmer"), 0.7, 1e-4)
    dbg.undo(); T.wait(4)
    T.check("LUM-904 l'annulation rend le projet tel quel", dbg.document_text() == text)

    -- Annuler un geste sur les looks n'arrête pas le fondu en cours.
    fresh()
    rig("a", { profile = "bbfx/par-led", count = 1, dimmer = 0 }); T.wait(2)
    light.store_look("noir"); set("a", { dimmer = 1 }); T.wait(2); light.store_look("plein")
    light.play("look:noir@0"); T.wait(3)
    dbg.replay(16); T.frames(2)                     -- à pas fixe : trente images pour ce fondu, quelle que soit la charge du PC
    light.play("look:plein@2"); T.frames(6)
    light.store_look("de trop"); T.frames(2); dbg.undo(); T.frames(2)
    T.check("LUM-905 annuler un look gardé par erreur", table.concat(light.looks(), ",") == "noir,plein" and dbg.get("a", "dimmer") < 1, table.concat(light.looks(), ",") .. " " .. dbg.get("a", "dimmer"))
    T.frames(40)
    T.equal("LUM-905 le fondu en cours va au bout", dbg.get("a", "dimmer"), 1)
    dbg.replay(); T.wait(2)
    light.store_look("bref"); T.wait(2); light.play("look:bref@0"); T.wait(2)
    T.equal("LUM-905 le look rappelé", light.look(), "bref")
    dbg.undo(); T.wait(2)
    T.equal("LUM-905 il n'existe plus : aucun look n'est à l'image", light.look(), "")
end

local function shared()
    fresh()
    -- Dix-huit dalles, deux alimentations : neuf dalles y lisent les mêmes canaux.
    rig("a", { profile = "ereimul/elidy-s", mode = "Animation Maker, 2 channels", count = 18, facing = "front", spacing = 0.6, channel = 1, dimmer = 0 }); T.wait(4)
    light.desk { located = "a", lamp = 4 }; T.wait(4)
    local lamps, cells = light.lamps("a"), light.output("a").cells
    local first, second = 0, 0
    for i = 1, 9 do first = first + lamps[i].level + (cells[(i - 1) * 25 + 1].x > 0.9 and 1 or 0); second = second + lamps[i + 9].level + cells[(i + 8) * 25 + 1].x end
    T.check("LUM-906 repérer une dalle : les neuf qui lisent ses canaux s'allument, pas les neuf autres", first == 18 and second == 0, first .. " et " .. second)
    same("LUM-906 au câble aussi", bytes(1, 4), { 255, 255, 0, 0 })
    light.desk { located = "", lamp = -1 }
    set("a", { count = 20 }); T.wait(4)
    T.equal("LUM-907 vingt dalles par neuf, deux canaux : trois groupes, six canaux", dbg.get("a", "channels"), 6)
    -- Un panneau repéré seul montre le coin de sa première LED.
    set("a", { profile = "ereimul/elidy-wall", mode = "Pixel Engine", count = 2, spacing = 1.2, dimmer = 1 }); T.wait(4)
    light.desk { located = "a", lamp = 0 }; T.wait(4)
    local page = bytes(1, 225)
    local edge, inside = 255, 0
    for i = 1, 225 do if i <= 15 or i % 15 == 1 then edge = math.min(edge, page[i]) else inside = math.max(inside, page[i]) end end
    T.check("LUM-908 un panneau repéré : première rangée et première colonne pleines, le reste au dixième", edge == 255 and inside == byte(0.1), edge .. " et " .. inside)
    light.desk { located = "", lamp = -1 }

    -- Quatre panneaux qui s'assemblent : les LED gardent leur pas d'un panneau à l'autre.
    set("a", { layout = "wall", columns = 2, count = 4, spacing = 0 }); T.wait(4)
    local sites = light.cells("a")
    local function site(lampe, k) return sites[(lampe - 1) * 225 + k] end
    T.near("LUM-909 bord à bord : la rangée du dessous suit au pas des LED", site(1, 211).y - site(3, 1).y, 0.06 * METRE, 0.01)
    T.near("LUM-909 et la colonne d'à côté", site(2, 1).x - site(1, 15).x, 0.06 * METRE, 0.01)
    -- Couchés au sol, face au ciel : ils touchent leur position, sans l'étrier qui les pend à un pont.
    set("a", { layout = "grid", facing = "down", ["position.y"] = 60 }); T.wait(4)
    T.near("LUM-928 pendu à un pont : la face est sous l'étrier", light.cells("a")[1].y, 60 - (0.48 + 0.0448) * METRE, 0.01)
    set("a", { facing = "up", ["position.y"] = 0 }); T.wait(4)
    T.near("LUM-929 couché au sol : la face est à l'épaisseur du panneau", light.cells("a")[1].y, 0.0448 * METRE, 0.01)

    -- Miroir et centre : deux appareils symétriques font la même chose, sans laisser de trou dans la suite.
    fresh()
    dbg.tempo(120)
    rig("a", { profile = "bbfx/par-led", count = 8, spacing = 1, order = "mirror" })
    add("LightPatternNode", "motif", { pattern = "checks", direction = "one after the other", grain = "fixture", speed = 0, tail = 0 })
    dbg.link("motif", "light", "a", "light"); T.wait(5)
    for _, order in ipairs({ "mirror", "center" }) do
        set("a", { order = order }); T.wait(5)
        local on, off = 0, 0
        for _, c in ipairs(light.output("a").cells) do if c.x > 0.9 then on = on + 1 elseif c.x < 0.01 then off = off + 1 end end
        T.check("LUM-910 un appareil sur deux, ordre " .. order .. " : quatre allumés, quatre éteints", on == 4 and off == 4, on .. " et " .. off)
    end
    set("a", { order = "mirror" }); set("motif", { pattern = "clouds", direction = "width", speed = 1, tail = 0.3 }); T.wait(5)
    local apart = 0
    for _ = 1, 120 do T.wait(1); local c = light.output("a").cells; apart = math.max(apart, math.abs(c[4].x - c[5].x)) end
    T.check("LUM-911 des nuages dans la scène : deux voisins n'y sont pas à la même place, même en miroir", apart > 0.1, apart)

    -- Un petit effet sans gradateur, ni couleur, ni obturateur : un noir ne peut rien, et le nœud le dit.
    fresh()
    rig("a", { profile = profile("toujours_allume", '"beam":{"angle":[10,40]},"kind":"par","modes":[{"channels":[{"does":"gobo_turn"}]}]'), count = 1 }); T.wait(3)
    T.equal("LUM-920 un mode que rien n'éteint est signalé", dbg.get_param("a", "blackout"), dbg.tr("Nothing in this mode turns the lamp off: a blackout leaves it lit"))
    rig("b", { profile = "bbfx/par-led", count = 1 }); T.wait(3)
    T.equal("LUM-920 les autres n'en disent rien", dbg.get_param("b", "blackout"), "")

    -- Entre deux couleurs d'une roue, la lumière traîne, pas la teinte.
    fresh()
    rig("a", { profile = profile("roue_seule", '"beam":{"angle":[10,40]},"kind":"spot","wheel":["#ffffff","#ff0000","#0000ff"],"modes":[{"channels":["dimmer",{"does":"color_wheel","ranges":[{"dmx":[0,9],"is":"color","value":[0,0]},{"dmx":[10,19],"is":"color","value":[1,1],"color":"#ff0000"},{"dmx":[20,29],"is":"color","value":[2,2],"color":"#0000ff"}]}]}]'),
               count = 1, channel = 1, afterglow = 1 })
    color("a", 1, 0, 0); T.wait(60)
    color("a", 0, 0, 1)
    local strange
    for _ = 1, 90 do
        T.wait(1)
        local c = light.output("a").cells[1]
        if c.x > 0.02 and c.z > 0.02 and math.abs(c.x - c.z) > 0.02 then strange = strange or ("%.2f %.2f %.2f"):format(c.x, c.y, c.z) end
    end
    T.check("LUM-912 rémanence et roue de couleurs : jamais une couleur que la roue n'a pas", not strange, strange)

    -- Un filament qui s'éteint baisse sans à-coup, et rougit.
    fresh()
    rig("a", { profile = "bbfx/blinder-2", count = 1 }); T.wait(4)
    dbg.replay(16, 60); T.frames(30)
    local function glow() return light.output("a").cells[1] end
    local full = glow()
    set("a", { dimmer = 0 })
    local curve, falls, last = {}, true, full.x
    for i = 1, 60 do
        T.frames(1)
        local c = glow()
        falls = falls and c.x <= last + 1e-6
        curve[i], last = c, c.x
    end
    dbg.replay()
    T.check("LUM-921 un filament s'éteint en plusieurs images, sans remonter", falls and curve[5].x > 0.1 * full.x and curve[5].x < full.x and curve[60].x < 0.01 * full.x, ("%.3f %.3f %.3f"):format(full.x, curve[5].x, curve[60].x))
    T.check("LUM-921 et sa lumière rougit", curve[12].x > 0 and curve[12].x / math.max(curve[12].z, 1e-6) > 1.2 * full.x / full.z, ("%.2f puis %.2f"):format(full.x / full.z, curve[12].x / math.max(curve[12].z, 1e-6)))
end

--- Neuf petites dalles jointives font la même image qu'une grande faite des mêmes LED.
local function brightness()
    fresh()
    dbg.hdr(true)
    dbg.performance_mode(true)
    dbg.picture_size("720p")
    dbg.editor_camera(false)
    dbg.timeline_paused(true)
    for _, key in ipairs({ "bloom", "grain", "vignette", "aberration", "occlusion", "auto_exposure" }) do dbg.look(key, 0) end
    add("EnvironmentNode", "autour", { floor = "Polished Concrete", strength = 0.02, floor_height = 0, floor_size = 900, floor_mirror = 0, floor_relief = 0 })
    add("FogNode", "brume", { color = "0,0,0", density = 0, dust = 0 })
    add("ShotNode", "plan", { kind = "fixed", ease = "even", lens = 45, ["from.x"] = 0, ["from.y"] = 60, ["from.z"] = 120, ["look.x"] = 0, ["look.y"] = 0, ["look.z"] = 0 })
    dbg.shot_play("plan")
    rig("petites", { profile = "ereimul/elidy-s", count = 9, layout = "grid", columns = 3, spacing = 0.3, ["position.y"] = 5 * METRE, dimmer = 0.6 })
    rig("grande", { profile = "ereimul/elidy-big", count = 1, ["position.y"] = 5 * METRE, dimmer = 0.6 })
    -- Une grande dalle pend plus bas sous son accroche : ce sont les LED qui doivent être à cinq mètres.
    for _, name in ipairs({ "petites", "grande" }) do dbg.set(name, "position.y", 10 * METRE - light.output(name).panels[1].place.y) end
    -- Clarté du sol, ramenée à la lumière reçue, au centre de l'image et à côté.
    local function floor(small, big)
        dbg.set("petites", "enabled", small and 1 or 0); dbg.set("grande", "enabled", big and 1 or 0)
        T.wait(8); T.wait_until(function() return not dbg.waiting() end, 900); T.wait(6)
        local out = {}
        for i, c in ipairs((dbg.pixels({ { 0.5, 0.5 }, { 0.53, 0.5 }, { 0.47, 0.52 } }))) do out[i] = (c[1] + c[2] + c[3]) / 3 end
        return out
    end
    local none, nine, one = floor(false, false), floor(true, false), floor(false, true)
    T.check("LUM-913 le sol est éclairé, sans être brûlé", one[1] > none[1] + 25 and one[1] < 245, said(none) .. " puis " .. said(one))
    local function gap(i) return math.abs(lin(nine[i] / 255) / lin(one[i] / 255) - 1) end
    T.check("LUM-913 neuf ELIDY S jointives éclairent le sol comme une ELIDY Big : à 10 % près dans l'axe", gap(1) < 0.1, said(nine) .. " contre " .. said(one) .. ", soit " .. gap(1))
    T.check("LUM-913 et à côté de l'axe, à 20 % près", math.max(gap(2), gap(3)) < 0.2, gap(2) .. " et " .. gap(3))
    local power = {}
    for i, name in ipairs({ "elidy-s", "elidy-strip-15", "elidy-strip-5", "elidy-big", "elidy-wall" }) do
        set("grande", { profile = "ereimul/" .. name }); T.wait(4)
        power[i] = light.output("grande").panels[1].power
    end
    local least, most = math.min(table.unpack(power)), math.max(table.unpack(power))
    T.check("LUM-914 la même LED a la même force sur chaque appareil ELIDY", most / least < 1.05, said(power))
    dbg.performance_mode(false)
    keep("clarte")
end

-- ── Par le réseau, sur ce PC : le faux boîtier (tests/fake_dmx.py) ──────────

local D = dbg.dmx
local BOX, PORT = "127.0.0.3", tonumber(os.getenv("BBFX_DMX_PORT") or "") or 47640
local REPORT = T.tmp("boitier_appareils.lua")
local stamp = 0
local function tell(words) return D.push(BOX, PORT, "BBFX " .. words, true) end
local function box()
    stamp = stamp + 1
    tell("report " .. stamp)
    local found
    T.wait_until(function()
        local ok, read = pcall(dofile, REPORT)
        if ok and type(read) == "table" and read.stamp == stamp then found = read end
        return found ~= nil
    end, 180)
    return found or { flows = {} }
end
local function seconds(count) local over = dbg.steady() + count; while dbg.steady() < over do T.wait(1) end end

--- Fait jouer `body` avec le réseau de ce PC ouvert et le faux boîtier à l'écoute, puis remet tout comme avant.
local function wired(id, body)
    return function()
        fresh()
        local reach, port, routes = D.reach(), D.port(), light.routes()
        light.allow(false); light.routes {}
        D.reach("local"); D.port(PORT)
        os.remove(REPORT)
        local words = string.format('-B "%s" %d %d "%s"', os.getenv("BBFX_FAKE_DMX") or (os.getenv("BBFX_REPO") or "../../..") .. "/tests/fake_dmx.py", PORT, PORT + 1, REPORT)
        if T.linux then os.execute("python3 " .. words .. " > /dev/null 2>&1 &") else os.execute('start "" /b python ' .. words .. " > nul 2>&1") end
        local here = T.wait_until(function()
            tell("report 0"); T.wait(6)
            local file = io.open(REPORT, "r")
            if file then file:close() end               -- resté ouvert, il empêcherait le boîtier de le récrire
            return file ~= nil
        end, 900)
        local fine, why = true, nil
        if T.check(id .. " le faux boîtier répond", here) then fine, why = pcall(body) end
        light.allow(false)
        fresh()
        light.routes(routes)
        T.wait(12)
        tell("stop")
        os.remove(REPORT)
        D.port(port); D.reach(reach)
        if not fine then error(why, 0) end
    end
end

local wire = wired("LUM-915", function()
    local lamp = profile("rampe_rvb", RVB)
    local function to(remote, more)
        local one = { universe = 1, protocol = "artnet", address = BOX, remote = remote }
        for key, value in pairs(more or {}) do one[key] = value end
        return one
    end
    -- Un nœud qui suit une console se tait : BBFx n'envoie plus cet univers, elle seule le conduit.
    light.routes { to(5) }; light.allow(true)
    rig("a", { profile = lamp, count = 2, channel = 1 }); T.wait(20)
    local sent = box().flows["artnet:5"]
    T.check("LUM-915 le nœud écrit : son univers part", sent and sent.values[1] == 255, sent and sent.values[1])
    set("a", { source = "network" }); seconds(1)
    tell("reset"); seconds(1.5)
    T.equal("LUM-915 il suit une console : une seconde après, plus une trame", box().flows["artnet:5"], nil)
    set("a", { source = "show" }); T.wait(20)
    sent = box().flows["artnet:5"]
    T.check("LUM-915 il reprend la main : l'univers repart", sent and sent.values[1] == 255, sent and sent.values[1])
    light.allow(false); light.routes {}

    -- Sans ligne dans le panneau, l'univers 1 est écouté sous ses numéros d'usage ; et le nœud dit lesquels.
    fresh()
    rig("a", { profile = lamp, count = 1, channel = 1, universe = 1, source = "network" }); T.wait(10)
    local function waits(artnet, sacn)
        local text = dbg.tr("Nothing received on Art-Net universe {} or sACN universe {}"):gsub("{}", artnet, 1):gsub("{}", sacn, 1)
        return text
    end
    T.equal("LUM-916 le nœud dit où il écoute", dbg.get_param("a", "signal"), waits(0, 1))
    set("a", { universe = 4 }); T.wait(4)
    T.equal("LUM-916 et change avec l'univers, avant d'avoir rien reçu", dbg.get_param("a", "signal"), waits(3, 4))
    set("a", { universe = 1 }); T.wait(20)
    tell("play artnet 127.0.0.4 127.0.0.1 0 0 2 255,0,255,0")
    T.check("LUM-917 sans ligne, l'Art-Net 0 conduit l'univers 1", T.wait_until(function() return dbg.get("a", "level") > 0.9 end, 300), dbg.get("a", "level"))
    T.equal("LUM-917 et le nœud le dit", dbg.get_param("a", "signal"), dbg.tr("Received"))
    -- Une ligne décochée n'envoie plus, mais dit toujours par où passe l'univers.
    light.routes { to(12, { enabled = false }) }; T.wait(10)
    T.equal("LUM-918 une ligne décochée : c'est son numéro qui est écouté", dbg.get_param("a", "signal"), (dbg.tr("Nothing received on Art-Net universe {}"):gsub("{}", "12")))
    tell("play artnet 127.0.0.4 127.0.0.1 12 0 2 255,255,0,0")
    T.check("LUM-918 et elle conduit les lampes", T.wait_until(function() return dbg.get("a", "level") > 0.9 end, 300), dbg.get("a", "level"))
end)

local stalled = wired("LUM-919", function()
    -- L'image s'arrête une demi-seconde : le câble, lui, garde sa cadence.
    light.routes { { universe = 1, protocol = "artnet", address = BOX, remote = 5 } }; light.allow(true)
    rig("a", { profile = profile("rampe_rvb", RVB), count = 1, channel = 1, dimmer = 0 }); T.wait(40)
    tell("reset"); T.wait(2)
    set("a", { dimmer = 0.5 }); T.wait(2)
    local over = dbg.steady() + 0.5
    while dbg.steady() < over do end
    set("a", { dimmer = 1 }); T.wait(20)
    local flow = box().flows["artnet:5"] or { track = {} }
    local count, from, to = 0, nil, 0
    for _, one in ipairs(flow.track) do
        if one[2] == byte(lin(0.5)) then count = count + 1; from = from or one[1]; to = one[1] end
    end
    local rate = count > 1 and (count - 1) / (to - from) or 0
    print(("MESURE image arrêtée une demi-seconde : %d trames, %.1f par seconde"):format(count, rate))
    T.check("LUM-919 image arrêtée une demi-seconde : au moins dix-huit trames partent", count >= 18, count)
    T.timed("LUM-919 à quarante par seconde", rate > 38 and rate < 42, rate)
end)

return function()
    light = dbg.light
    T.parts({
        { "places", places }, { "channels", channels }, { "addresses", addresses }, { "desk", desk }, { "enlarged", enlarged }, { "motion", motion }, { "network", network },
        { "layers", layers }, { "looks", looks }, { "flashes", flashes }, { "replayed", replayed }, { "cost", cost, timed = true },
        { "aims", aims }, { "scenes", scenes }, { "travels", travels }, { "shared", shared }, { "brightness", brightness }, { "wire", wire }, { "stalled", stalled, timed = true },
    })()
    light.desk { limit = 4 }
end
