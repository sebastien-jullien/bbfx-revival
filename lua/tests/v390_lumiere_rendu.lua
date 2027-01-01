-- v390_lumiere_rendu.lua — le rendu des appareils en nombre et de loin, leurs ombres, leur part dans un décor (FIX-4000 à FIX-4099).
-- Des sources fabriquées par `dbg.field_probe` : aucun nœud d'appareils, sauf pour l'ambiance d'office.

local T = require "tests.harness"

local function add(kind, name, params, ports)
    dbg.create(kind, name)
    T.wait_until(function() return T.exists(name) end, 100)
    for key, value in pairs(params or {}) do dbg.set_param(name, key, tostring(value)) end
    for port, value in pairs(ports or {}) do dbg.set(name, port, value) end
    T.wait(2)
end

local eye, aim, wide = {}, {}, 45
local function see(from, look, lens)
    for i, axis in ipairs({ "x", "y", "z" }) do
        dbg.set("plan", "from." .. axis, from[i])
        dbg.set("plan", "look." .. axis, look[i])
    end
    dbg.set("plan", "lens", lens or 45)
    eye, aim, wide = from, look, lens or 45
end

--- Un sol mat à y = 0, presque pas d'ambiance, un plan fixe, aucun effet d'image. `bare` : ni sol ni ambiance réglée.
local function stage(o)
    o = o or {}
    dbg.new()
    T.wait(8)
    dbg.hdr(not o.classic)
    dbg.performance_mode(true)
    dbg.picture_size("720p")
    dbg.editor_camera(false)
    dbg.timeline_paused(true)
    for _, key in ipairs({ "bloom", "grain", "vignette", "aberration", "occlusion", "auto_exposure" }) do dbg.look(key, 0) end
    if not o.bare then
        add("EnvironmentNode", "autour", { floor = o.floor or "Polished Concrete" }, { strength = 0.02, floor_height = 0, floor_size = 900, floor_mirror = o.mirror or 0, floor_relief = 0 })
    end
    add("FogNode", "brume", { color = "0,0,0" }, { density = 0, dust = 0 })
    add("ShotNode", "plan", { kind = "fixed", ease = "even" }, { lens = 45 })
    dbg.shot_play("plan")
end

--- Où se voit un point du décor dans l'image, de 0 à 1 depuis le haut à gauche.
local function onImage(p)
    local function minus(a, b) return { a[1] - b[1], a[2] - b[2], a[3] - b[3] } end
    local function dot(a, b) return a[1] * b[1] + a[2] * b[2] + a[3] * b[3] end
    local function cross(a, b) return { a[2] * b[3] - a[3] * b[2], a[3] * b[1] - a[1] * b[3], a[1] * b[2] - a[2] * b[1] } end
    local function unit(a) local l = math.sqrt(dot(a, a)) return { a[1] / l, a[2] / l, a[3] / l } end
    local ahead = unit(minus(aim, eye))
    local right = unit(cross(ahead, { 0, 1, 0 }))
    local up, to = cross(right, ahead), minus(p, eye)
    local far = dot(to, ahead) * math.tan(math.rad(wide / 2))
    return { 0.5 + dot(to, right) / far * 0.5 * 9 / 16, 0.5 - dot(to, up) / far * 0.5 }
end
--- Clarté de l'image à ces places, de 0 à 255.
local function lights(places, wait)
    T.wait(wait or 6)
    T.wait_until(function() return not dbg.waiting() end, 900)
    T.wait(3)
    local list = {}
    for i, c in ipairs((dbg.pixels(places))) do list[i] = (c[1] + c[2] + c[3]) / 3 end
    return list
end
local function lit(points, wait)
    local places = {}
    for i, p in ipairs(points) do places[i] = onImage(p) end
    return lights(places, wait)
end
--- La lumière linéaire que montre une clarté de l'image : pour comparer des forces.
local function force(v) return (v / 255) ^ 2.2 end
local function bounds(list) local low, high = 1e9, 0 for _, v in ipairs(list) do low, high = math.min(low, v), math.max(high, v) end return low, high end
local function said(list) local text = {} for i, v in ipairs(list) do text[i] = string.format("%.0f", v) end return table.concat(text, " ") end

local DOWN = { way = { 0, -1, 0 }, right = { 1, 0, 0 }, down = { 0, 0, 1 } }
local function panel(o) for k, v in pairs(DOWN) do o[k] = v end return o end

return T.parts({
    { "En nombre dans une case", function()
        stage()
        see({ 0, 200, 500 }, { 0, 0, 0 })
        lit({ { 0, 0, 0 } }, 40)
        -- Un plafond de 64 dalles vu de loin.
        local panels, under = {}, {}
        for i = 0, 63 do
            local x, z = (i % 8 - 3.5) * 19.2, (i // 8 - 3.5) * 19.2
            panels[#panels + 1] = panel { place = { x, 100, z }, color = { 0.12, 0.12, 0.12 } }
            under[#under + 1] = { x, 0, z }
        end
        dbg.field_probe { panels = panels }
        local low, high = bounds(lit(under, 12))
        T.check("FIX-4000 sous un plafond de 64 dalles vu de loin, aucune n'est oubliée", high > 20 and low > 0.6 * high, string.format("%.0f à %.0f", low, high))
        T.equal("FIX-4001 toutes sont relevées", dbg.field_info().panels, 64)

        -- Des centaines de tubes presque éteints ne chassent pas un faisceau.
        local ray = { { place = { 0, 90, 0 }, half = 10, softness = 0.1, color = { 0.4, 0.4, 0.4 } } }
        dbg.field_probe { beams = ray }
        local alone = lit({ { 0, 0, 0 } }, 12)[1]
        local tubes = {}
        for i = 0, 255 do local x, z = (i % 16 - 7.5) * 6, (i // 16 - 7.5) * 6 tubes[#tubes + 1] = { from = { x, 60, z }, to = { x, 80, z }, color = { 0.001, 0.001, 0.001 } } end
        dbg.field_probe { beams = ray, tubes = tubes }
        local crowded = lit({ { 0, 0, 0 } }, 12)[1]
        T.check("FIX-4002 parmi 256 tubes, un faisceau éclaire autant que seul", alone > 30 and math.abs(crowded - alone) < 0.08 * alone, string.format("%.0f seul, %.0f parmi eux", alone, crowded))

        -- Une nappe de tubes : le sol n'a pas de carreaux.
        see({ 0, 100, 440 }, { 0, 0, 0 })
        tubes = {}
        for i = 0, 47 do local x, z = (i % 4 - 1.5) * 44, (i // 4 - 5.5) * 16 tubes[#tubes + 1] = { from = { x - 20, 100, z }, to = { x + 20, 100, z }, color = { 0.25, 0.25, 0.25 } } end
        dbg.field_probe { tubes = tubes }
        local line = {}
        for z = -80, 80, 4 do line[#line + 1] = { 0, 0, z } end
        local seen, step = lit(line, 12), 0
        for i = 2, #seen do step = math.max(step, math.abs(seen[i] - seen[i - 1])) end
        T.check("FIX-4003 sous 48 tubes, la clarté du sol ne fait pas de marche", seen[#seen // 2] > 20 and step < 6, string.format("%.1f au plus d'un point à l'autre ; %s", step, said(seen)))
        dbg.field_probe()
    end },

    { "Tubes et barres", function()
        stage()
        see({ 0, 60, 90 }, { 0, 0, 0 })
        lit({ { 0, 0, 0 } }, 40)
        local row = {}
        for i = 0, 4 do row[#row + 1] = { from = { i * 20 - 50, 10, 0 }, to = { i * 20 - 30, 10, 0 }, cells = 16, color = { 0.1, 0.1, 0.1 } } end
        dbg.field_probe { tubes = row }
        local seen = lit({ { 0, 0, 0 }, { 10, 0, 0 } }, 12)
        T.check("FIX-4010 sous des tubes bout à bout, un joint est aussi clair qu'un milieu", seen[1] > 20 and force(seen[2]) > 0.9 * force(seen[1]), said(seen))
        dbg.field_probe { tubes = { { from = { -20, 60, 0 }, to = { 20, 60, 0 }, cells = 32, color = { 2, 2, 2 } } } }
        local whole = lit({ { 0, 0, 0 } }, 12)[1]
        dbg.field_probe { tubes = { { from = { -20, 60, 0 }, to = { 0, 60, 0 }, cells = 16, color = { 2, 2, 2 } }, { from = { 0, 60, 0 }, to = { 20, 60, 0 }, cells = 16, color = { 2, 2, 2 } } } }
        local halves = lit({ { 0, 0, 0 } }, 12)[1]
        T.check("FIX-4011 deux tubes d'un mètre éclairent comme un de deux", whole > 15 and math.abs(halves - whole) < 0.05 * whole, string.format("%.0f et %.0f", whole, halves))

        -- Le cône d'une barre ouverte continue de s'élargir.
        see({ 0, 150, 260 }, { 0, 0, 0 })
        dbg.field_probe { panels = { panel { place = { 0, 160, 0 }, columns = 18, rows = 1, across = 1.09, lens = 0.48, half = 22.5, reach = 600, power = 60, color = { 0.3, 0.3, 0.3 } } } }
        seen = lit({ { 0, 0, 0 }, { 55, 0, 0 } }, 12)
        T.check("FIX-4012 loin d'une barre, sa lumière va jusqu'où s'ouvre son faisceau", seen[1] > 15 and force(seen[2]) > 0.3 * force(seen[1]), said(seen))
        dbg.field_probe()
    end },

    { "Ombres", function()
        stage()
        add("SceneObjectNode", "ecran", { mesh_file = "cube_1m.mesh", material = "Matter/Matte Black" }, { ["position.y"] = 40, ["scale.x"] = 200, ["scale.y"] = 1, ["scale.z"] = 6 })
        see({ 0, 110, 190 }, { 0, 0, 0 })
        lit({ { 0, 0, 0 } }, 40)
        local function row(last)
            local beams = {}
            for i = 1, 9 do beams[i] = { place = { (i - 5) * 18, 80, 0 }, half = 5, softness = 0.05, shadow = true, color = { 1, 1, 1 } } end
            beams[9].color = { last, last, last }
            return { beams = beams }
        end
        local eighth = { { 54, 0, 0 }, { 72, 0, 0 } }
        dbg.field_probe(row(1))
        local before = lit(eighth, 12)
        dbg.field_probe(row(1.05))
        local after = lit(eighth, 12)
        T.check("FIX-4020 une lampe qui forcit un peu ne prend pas l'ombre d'une autre", before[2] > before[1] + 40 and math.abs(after[1] - before[1]) < 3, "avant " .. said(before) .. " ; après " .. said(after))
        dbg.field_probe { beams = { { place = { 0, 80, 0 }, half = 5, facets = 8, facet_spread = 10, shadow = true }, { place = { 60, 80, 0 }, half = 5, shadow = true } } }
        T.wait(6)
        T.equal("FIX-4021 un prisme à huit facettes ne demande qu'une ombre", dbg.field_info().shadows, 2)
        -- Les images de gauche et de droite du prisme passent par l'écran : elles tombent à x = 14 et -14.
        local spots = { { 14, 0, 0 }, { -14, 0, 0 } }
        local prism = { place = { 0, 80, 0 }, half = 4, softness = 0.05, facets = 4, facet_spread = 10, color = { 4, 4, 4 }, shadow = false }
        dbg.field_probe { beams = { prism } }
        local open = lit(spots, 12)
        prism.shadow = true
        dbg.field_probe { beams = { prism } }
        local cut = lit(spots, 12)
        T.check("FIX-4022 et elle vaut pour chacune de ses images", open[1] > 40 and open[2] > 40 and cut[1] < 0.4 * open[1] and cut[2] < 0.4 * open[2], "sans " .. said(open) .. " ; avec " .. said(cut))
        dbg.field_probe()
        dbg.delete("ecran")
        -- Un dessin plein posé en panneau arrête la lumière, comme avant la 3.9 : debout, il cache le sol derrière lui.
        dbg.field_probe { beams = { { place = { 0, 60, 80 }, way = { 0, -0.6, -0.8 }, half = 12, color = { 2, 2, 2 }, softness = 0.05, reach = 400, shadow = true } } }
        see({ 0, 190, -60 }, { 0, 0, -10 })
        local floor = { { 0, 0, -10 } }
        local clear = lit(floor, 12)[1]
        add("GraphicNode", "dessin", { shown = "panel" }, { ["position.y"] = 20, ["position.z"] = 30, panel_size = 40 })
        T.wait_until(function() return dbg.get("dessin", "texture_ready") == 1 end, 300)
        local hidden = lit(floor, 12)[1]
        T.check("FIX-4023 un dessin plein posé en panneau fait de l'ombre", clear > hidden + 30, string.format("%.0f sans lui, %.0f derrière lui", clear, hidden))
        dbg.delete("dessin")
        dbg.field_probe()
    end },

    { "Panneaux", function()
        stage()
        see({ 0, 200, 260 }, { 0, 0, 0 })
        lit({ { 0, 0, 0 } }, 40)
        -- La même barre, couchée puis debout : la même tache, tournée.
        local function bar(o) o.place, o.lens, o.half, o.reach, o.power, o.color = { 0, 100, 0 }, 0.4, 12, 500, 30, { 0.3, 0.3, 0.3 } return { panels = { panel(o) } } end
        dbg.field_probe(bar { columns = 1, rows = 12, across = 4, down_step = 1 })
        local tall = lit({ { 0, 0, 0 }, { 0, 0, 18 }, { 18, 0, 0 } }, 12)
        dbg.field_probe(bar { columns = 12, rows = 1, across = 1, down_step = 4 })
        local flat = lit({ { 0, 0, 0 }, { 18, 0, 0 }, { 0, 0, 18 } }, 12)
        local worst = 0
        for i = 1, 3 do worst = math.max(worst, math.abs(tall[i] - flat[i])) end
        T.check("FIX-4040 une barre debout ouvre ses faisceaux comme une barre couchée", tall[1] > 25 and worst < 12, said(tall) .. " ; couchée " .. said(flat))
        -- Une grille aux deux pas différents : sa lumière s'ouvre autant dans les deux sens.
        dbg.field_probe(bar { columns = 3, rows = 5, across = 4, down_step = 2 })
        local grid = lit({ { 0, 0, 0 }, { 20, 0, 0 }, { 0, 0, 20 } }, 12)
        T.check("FIX-4041 une grille aux deux pas différents éclaire un rond, pas une ellipse", grid[2] > 15 and math.abs(grid[2] - grid[3]) < 0.25 * grid[2], said(grid))

        -- Beaucoup de dalles, de longues barres, et ce qui dépasse.
        local many = {}
        for i = 0, 499 do many[#many + 1] = panel { place = { (i % 25 - 12) * 30, 200, (i // 25 - 10) * 30 }, color = { 0.05, 0.05, 0.05 } } end
        dbg.field_probe { panels = many }
        T.wait(6)
        local info = dbg.field_info()
        T.check("FIX-4042 cinq cents dalles se dessinent toutes", info.panels == 500 and info.refused == 0, info.panels .. " dessinées, " .. info.refused .. " refusées")
        dbg.field_probe { panels = { panel { columns = 256, rows = 256 }, panel { columns = 256, rows = 256 }, panel { columns = 256, rows = 256 }, panel { columns = 256, rows = 256 },
                                     panel { columns = 256, rows = 256 }, panel { columns = 256, rows = 256 } } }
        T.wait(6)
        info = dbg.field_info()
        T.check("FIX-4043 ce qui n'a pas de place se compte", info.refused > 0 and info.panels + info.refused == 6, info.panels .. " dessinés, " .. info.refused .. " refusés")

        -- Le regard à ras d'une longue barre croise toutes ses colonnes : une moitié allumée se voit autant que l'autre.
        dbg.set("brume", "dust", 1)
        see({ 40, 59, 0 }, { 0, 59, 0 }, 30)
        local function half(from)
            local cells = {}
            for i = 1, 128 do cells[i] = i > from and i <= from + 64 and 1 or 0 end
            dbg.field_probe { panels = { panel { place = { 0, 60, 0 }, columns = 128, rows = 1, across = 0.2, lens = 0.05, half = 2, color = { 1, 1, 1 }, picture = cells } } }
            return lights({ { 0.5, 0.5 } }, 12)[1]
        end
        local first, second = half(0), half(64)
        T.check("FIX-4044 à ras d'une barre de cent vingt-huit cellules, ses deux moitiés se voient", first > 5 and math.abs(first - second) < 0.3 * first, string.format("%.0f et %.0f", first, second))
        dbg.set("brume", "dust", 0)

        -- L'image d'un panneau est gardée à part de sa force : baissé puis remonté, il éclaire pareil, et un autre dessin se voit aussitôt.
        see({ 0, 200, 260 }, { 0, 0, 0 })
        local function tile(k, picture) return { panels = { panel { place = { 0, 100, 0 }, picture = picture or "ramp", power = k, color = { 0.4, 0.4, 0.4 } } } } end
        local spots = { { -6, 0, 0 }, { 0, 0, 0 }, { 6, 0, 0 } }
        dbg.field_probe(tile(1)) local full = lit(spots, 12)
        dbg.field_probe(tile(0.25)) local low = lit(spots, 12)
        dbg.field_probe(tile(1)) local back = lit(spots, 12)
        dbg.field_probe(tile(1, "one")) local other = lit(spots, 12)
        T.check("FIX-4045 un panneau baissé garde son image, moins claire", full[2] > low[2] + 10 and low[1] < low[3] and math.abs(back[1] - full[1]) + math.abs(back[2] - full[2]) + math.abs(back[3] - full[3]) <= 3, "plein " .. said(full) .. " ; baissé " .. said(low) .. " ; remonté " .. said(back))
        T.check("FIX-4046 un autre dessin le change aussitôt", math.abs(other[3] - full[3]) > 5, said(other))
        dbg.field_probe()
    end },

    { "Sans appareil allumé", function()
        -- Un décor sans EnvironmentNode : ses appareils éteints, il garde l'ambiance faible d'un décor qui a ses lampes.
        stage { bare = true }
        see({ 0, 40, 150 }, { 0, 20, 0 })
        add("SceneObjectNode", "boule", { mesh_file = "geosphere4500.mesh", material = "Matter/Glossy Red" }, { ["position.y"] = 20, ["scale.x"] = 0.2, ["scale.y"] = 0.2, ["scale.z"] = 0.2 })
        local heart = { { 0.5, 0.5 } }
        local plain = lights(heart, 40)[1]
        dbg.field_probe { shown = false, beams = { {} } }
        local dark = lights(heart, 12)[1]
        T.check("FIX-4030 des appareils au noir ne laissent pas l'ambiance d'un décor vide", plain > 20 and dark < 0.75 * plain, string.format("%.0f sans appareil, %.0f avec", plain, dark))
        dbg.field_probe()

        -- Rendu des projets d'avant : l'éclat vu dans le sol ne saute pas au noir.
        stage { classic = true, mirror = 1, floor = "Chrome" }
        add("LightNode", "lampe", {}, { ["position.x"] = 60, ["position.y"] = 90, ["position.z"] = 80 })
        add("SceneObjectNode", "boule", { mesh_file = "geosphere4500.mesh", material = "Matter/Glossy Red" }, { ["position.y"] = 32, ["scale.x"] = 0.2, ["scale.y"] = 0.2, ["scale.z"] = 0.2 })
        see({ 0, 40, 150 }, { 0, 10, 0 })
        local grid = {}
        for y = 1, 50 do for x = 1, 50 do grid[#grid + 1] = { 0.3 + x * 0.4 / 50, 0.45 + y * 0.5 / 50 } end end
        lights({ { 0.5, 0.5 } }, 40)
        local function behind(power) return { beams = { { place = { 0, 400, -900 }, way = { 0, 0, -1 }, reach = 20, half = 3, color = { power, power, power } } } } end
        dbg.field_probe(behind(0.01))
        local on = lights(grid, 12)
        dbg.field_probe(behind(0))
        local off, worst = lights(grid, 12), 0
        for i, v in ipairs(on) do worst = math.max(worst, math.abs(v - off[i])) end
        T.check("FIX-4031 un appareil qui passe au noir ne déplace pas les éclats dans le sol", worst < 3, string.format("%.1f d'écart au plus", worst))
        dbg.field_probe()
    end },

    { "Une passe coupée par le pilote", function()
        -- Sur un PC chargé, le pilote AMD n'écrit parfois qu'une partie d'une passe plus grande que la précédente (gl::drawScreen).
        -- Chacune est coupée exprès, dans la même image : rien ne doit s'en voir. Un faisceau compté deux fois ferait un éclair.
        stage { mirror = 1, floor = "Chrome" }
        dbg.look("bloom", 0.5) dbg.look("occlusion", 0.6)
        dbg.set("brume", "dust", 0.6)
        see({ 0, 60, 260 }, { 0, 50, 0 })
        dbg.field_probe {
            beams = { { place = { -60, 140, 0 }, way = { 0.3, -1, 0 }, reach = 260, half = 8, color = { 4, 2, 1 } }, { place = { 60, 140, -20 }, way = { -0.4, -1, 0.1 }, reach = 260, half = 6, color = { 1, 2, 4 } } },
            panels = { { place = { 0, 90, -60 }, right = { 1, 0, 0 }, down = { 0, -1, 0 }, way = { 0, 0, 1 }, picture = "disc", color = { 1, 0.6, 0.3 } } },
        }
        T.wait(40)
        local function drawn(rank) dbg.cut_pass(rank or 0) return dbg.image_stats().thumb end
        local function apart(a, b) local most = 0 for i, v in ipairs(a) do most = math.max(most, math.abs(v - b[i])) end return most end
        local function worst()
            drawn()
            local passes, most, at = dbg.cut_pass(0), 0, 0
            for rank = 1, passes do
                local whole = drawn()
                local seen = math.max(apart(drawn(rank), whole), apart(drawn(), whole))
                if seen > most then most, at = seen, rank end
            end
            return passes, most, string.format("%.0f d'écart, passe %d sur %d", most, at, passes)
        end
        local passes, most, words = worst()
        T.check("FIX-4050 en direct, une passe coupée ne se voit pas", passes >= 6 and most <= 1, words)
        -- Témoin : si l'image change au même moment, la partie non écrite montre bien celle d'avant.
        drawn()
        dbg.look("exposure", 0.2)
        T.check("FIX-4051 et la coupure de l'essai a bien lieu", apart(drawn(passes), drawn()) > 8)
        dbg.look("exposure", 1)
        dbg.replay(8)
        T.wait(4)
        local again
        again, most, words = worst()
        T.check("FIX-4052 à pas fixe, elle est toujours entière", again == passes and most == 0, words)
        dbg.look("exposure", 0.2)
        T.check("FIX-4053 même si l'image vient de changer", apart(drawn(passes), drawn()) == 0)
        dbg.look("exposure", 1)
        dbg.replay()
        dbg.field_probe()
    end },
})
