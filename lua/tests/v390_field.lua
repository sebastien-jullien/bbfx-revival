-- v390_field.lua — le rendu des appareils de lumière (LUM) : surfaces éclairées, faisceaux dans l'air, lentilles.
-- Des sources fabriquées par `dbg.field_probe` : aucun appareil, aucun nœud. BBFX_SHOTS : dossier où garder les images.

local T = require "tests.harness"

local shots = os.getenv("BBFX_SHOTS")
local AMBER = { 1.0, 0.58, 0.22 }

local function keep(name)
    if shots then dbg.screenshot(shots .. "/field_" .. name .. ".png") T.wait(3) end
end

local function add(kind, name, params, ports)
    dbg.create(kind, name)
    T.wait(3)
    for key, value in pairs(params or {}) do dbg.set_param(name, key, tostring(value)) end
    for port, value in pairs(ports or {}) do dbg.set(name, port, value) end
    T.wait(2)
    local why = dbg.node_error(name)
    if why and why ~= "" then T.check(name .. " sans erreur", false, why) end
end

--- Un sol mat à y = 0, presque pas de lumière d'ambiance, une caméra fixe, aucun effet d'image.
local function stage(o)
    o = o or {}
    dbg.new()
    T.wait(8)
    dbg.hdr(true)
    dbg.performance_mode(true)
    dbg.picture_size(o.size or "720p")
    dbg.editor_camera(false)
    dbg.timeline_paused(true)
    for _, key in ipairs({ "bloom", "grain", "vignette", "aberration", "occlusion", "auto_exposure" }) do dbg.look(key, 0) end
    add("EnvironmentNode", "autour", { floor = o.floor or "Polished Concrete" }, { strength = o.strength or 0.02, floor_height = 0, floor_size = 900, floor_mirror = o.mirror or 0, floor_relief = 0 })
    add("FogNode", "brume", { color = "0,0,0" }, { density = 0, dust = o.dust or 0 })
    add("ShotNode", "plan", { kind = "fixed", ease = "even" }, { lens = 45 })
    dbg.shot_play("plan")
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

--- Attend que tout soit prêt, puis rend la clarté (0 à 255) de l'image à ces places, comptées de 0 à 1 depuis le haut.
local function lights(places, wait)
    T.wait(wait or 6)
    T.wait_until(function() return not dbg.waiting() end, 900)
    T.wait(3)
    local list = {}
    for i, c in ipairs((dbg.pixels(places))) do list[i] = (c[1] + c[2] + c[3]) / 3 end
    return list
end
--- La même chose à des points du décor.
local function lit(points, wait)
    local places = {}
    for i, p in ipairs(points) do places[i] = onImage(p) end
    return lights(places, wait)
end
local function mean() T.wait(6) return dbg.image_stats().mean end
local function said(list) local text = {} for i, v in ipairs(list) do text[i] = string.format("%.0f", v) end return table.concat(text, " ") end

return T.parts({
    { "Motifs et relevé", function()
        local names, known = dbg.gobo_names(), {}
        for _, name in ipairs(names) do known[name] = (known[name] or 0) + 1 end
        local double = 0
        for _, count in pairs(known) do if count > 1 then double = double + 1 end end
        T.check("LUM-001 la planche offre au moins vingt motifs, sans doublon, et commence par aucun", #names > 20 and names[1] == "none" and double == 0, #names .. " motifs")

        stage()
        see({ 0, 60, 120 }, { 0, 0, 0 })
        dbg.field_probe {
            beams = { {}, { facets = 6 }, { color = { 0, 0, 0 } } },
            panels = { { picture = "none" }, { place = { 40, 60, 0 }, columns = 5 } },
            tubes = { { cells = 8 } },
        }
        T.wait(6)
        local info = dbg.field_info()
        T.check("LUM-002 un prisme à six facettes compte six faisceaux, une source éteinte aucun", info.beams == 7, info.beams)
        T.check("LUM-003 un panneau éteint n'est pas relevé, un panneau allumé l'est", info.panels == 1 and info.tubes == 1 and info.cells == 33, info.panels .. " panneaux, " .. info.cells .. " cellules")
        dbg.field_probe()
        T.wait(4)
        info = dbg.field_info()
        T.check("LUM-004 sans source, plus rien n'est relevé", info.beams + info.panels + info.tubes == 0)
    end },

    { "Lumière au sol", function()
        stage()
        see({ 0, 90, 130 }, { 0, 0, 0 })
        local centre, rim, out = { 0, 0, 0 }, { 11, 0, 0 }, { 22, 0, 0 }
        local dark = lit({ centre, out }, 40)
        dbg.field_probe { beams = { { place = { 0, 80, 0 }, half = 10, color = { 1, 0.5, 0.2 }, softness = 0.05 } } }     -- rayon au sol : 14
        local one = lit({ centre, rim, out })
        keep("sol")
        T.check("LUM-010 un faisceau éclaire son cercle, pas à côté", one[1] > dark[1] + 20 and one[2] > dark[1] + 20 and one[3] < dark[2] + 3, said(one) .. " ; avant " .. said(dark))
        local c = dbg.pixels({ onImage(centre) })[1]
        T.check("LUM-011 il garde sa couleur", c[1] > c[2] * 1.15 and c[2] > c[3] * 1.15, string.format("%d %d %d", c[1], c[2], c[3]))
        dbg.field_probe { beams = { { place = { 0, 80, 0 }, half = 10, color = { 1, 0.5, 0.2 }, softness = 1 } } }
        local soft = lit({ centre, rim, out })
        T.check("LUM-012 un bord adouci pâlit vers son bord", soft[1] > one[1] * 0.9 and soft[2] < one[2] * 0.75, said(soft))
        dbg.field_probe { beams = { { place = { 0, 80, 0 }, half = 10, color = { 1, 0.5, 0.2 }, softness = 0.05, reach = 70 } } }
        local short = lit({ centre })
        T.check("LUM-013 au-delà de sa portée, rien", short[1] < dark[1] + 3, said(short))
        dbg.field_probe { beams = { { place = { 0, 80, 0 }, half = 10, softness = 0.05, gobo = "bars" } } }
        local line = {}
        for i = 1, 45 do line[i] = { (i - 23) * 0.5, 0, 0 } end
        local bars, turned = lit(line), nil
        dbg.field_probe { beams = { { place = { 0, 80, 0 }, half = 10, softness = 0.05, gobo = "bars", turn = 90 } } }
        turned = lit(line)
        local function edges(list) local n, high = 0, 0 for _, v in ipairs(list) do high = math.max(high, v) end for i = 2, #list do if (list[i] > high / 2) ~= (list[i - 1] > high / 2) then n = n + 1 end end return n end
        keep("barreaux")
        T.check("LUM-014 un motif se lit au sol, et tourne", math.max(edges(bars), edges(turned)) >= 4 and math.min(edges(bars), edges(turned)) <= 3, edges(bars) .. " bords, puis " .. edges(turned))
        dbg.field_probe { beams = { { place = { 0, 80, 0 }, half = 10, softness = 0.05, gobo = "bars", turn = edges(bars) > edges(turned) and 0 or 90, blur = 1 } } }
        local blurred = lit(line)
        T.check("LUM-015 flou, il disparaît", edges(blurred) <= 2, edges(blurred) .. " bords")
        -- Une surface qui tourne le dos à la lampe n'en reçoit rien.
        dbg.field_probe { beams = { { place = { 0, -80, 0 }, way = { 0, 1, 0 }, half = 10 } } }
        T.check("LUM-016 par-dessous, le sol reste noir", lit({ centre })[1] < dark[1] + 3)
        dbg.field_probe()
    end },

    { "Panneau", function()
        stage()
        see({ 0, 90, 130 }, { 0, 0, 0 })
        local dark = lit({ { 0, 0, 0 } }, 40)
        local flat = { place = { 0, 30, 0 }, right = { 1, 0, 0 }, down = { 0, 0, 1 }, way = { 0, -1, 0 }, color = { 1, 1, 1 }, half = 3, reach = 400 }      -- 15 × 15 cellules, 17 unités de côté
        local function with(o) local t = {} for k, v in pairs(flat) do t[k] = v end for k, v in pairs(o) do t[k] = v end return { panels = { t } } end
        dbg.field_probe(with { picture = "full" })
        local full = lit({ { 0, 0, 0 }, { 6, 0, 6 }, { 14, 0, 0 } })
        dbg.field_probe { beams = { { place = { 0, 30, 0 }, half = 20, softness = 0.02, color = { 1, 1, 1 }, reach = 400 } } }
        local lamp = lit({ { 0, 0, 0 } })
        T.check("LUM-020 un panneau allumé éclaire devant lui comme une lampe de puissance 1", math.abs(full[1] - lamp[1]) < lamp[1] * 0.08 and full[2] > full[1] * 0.85 and full[3] < dark[1] + 8, said(full) .. " ; lampe " .. said(lamp))
        dbg.field_probe(with { picture = "ramp" })
        local ramp = lit({ { -6, 0, 0 }, { 6, 0, 0 } })
        T.check("LUM-021 son image est à l'endroit : la colonne de droite éclaire à droite", ramp[2] > ramp[1] * 1.3, said(ramp))
        dbg.field_probe(with { picture = "row", rows = 15 })
        local near = lit({ { 0, 0, 0 }, { 0, 0, 7 } })
        dbg.field_probe(with { picture = "row", place = { 0, 150, 0 } })
        local far = lit({ { 0, 0, 0 }, { 0, 0, 7 } })
        T.check("LUM-022 une ligne est nette de près et s'étale de loin", near[2] < near[1] * 0.3 and far[2] > far[1] * 0.45, "près " .. said(near) .. " ; loin " .. said(far))
        -- La même lumière, passée de l'image exacte à l'image floutée : aucune marche entre les deux.
        -- Mesuré sur une cellule entière : au ras du panneau, chaque petit rond se voit encore.
        local values, cell = {}, {}
        for i = 0, 35 do cell[i + 1] = { (i % 6 - 2.5) * 0.2, 0, (i // 6 - 2.5) * 0.2 } end
        for i = 1, 12 do
            dbg.field_probe(with { picture = "full", place = { 0, 6 + i * 2.5, 0 } })
            local sum = 0
            for _, v in ipairs(lit(cell, 3)) do sum = sum + v end
            values[i] = sum / #cell
        end
        local worst = 0
        for i = 2, #values do worst = math.max(worst, math.abs(values[i] - values[i - 1])) end
        T.check("LUM-023 aucune marche quand le panneau s'éloigne", worst < 6, said(values))
        dbg.field_probe()
    end },

    { "Tubes", function()
        stage()
        see({ 0, 60, 90 }, { 0, 0, 0 })
        local dark = lit({ { 0, 0, 0 } }, 40)
        dbg.field_probe { tubes = { { from = { -20, 8, 0 }, to = { 20, 8, 0 }, color = { 1, 1, 1 } } } }
        local round = lit({ { 0, 0, 4 }, { 0, 0, 30 }, { 18, 0, 4 } })
        keep("tube")
        T.check("LUM-030 un tube éclaire le sol tout le long, moins en s'éloignant", round[1] > dark[1] + 60 and round[3] > round[1] * 0.6 and round[2] < round[1] * 0.6, said(round))
        dbg.field_probe { tubes = { { from = { -20, 8, 0 }, to = { 20, 8, 0 }, color = { 1, 1, 1 }, facing = { 0, 1, 0 } } } }
        local up = lit({ { 0, 0, 4 } })
        T.check("LUM-031 tourné vers le haut, il laisse le sol dans le noir", up[1] < dark[1] + 8, said(up))
        dbg.field_probe { tubes = { { from = { -20, 8, 0 }, to = { 20, 8, 0 }, color = { 1, 1, 1 }, picture = "ramp", cells = 20 } } }
        local ramp = lit({ { -14, 0, 3 }, { 14, 0, 3 } })
        T.check("LUM-032 ses cellules éclairent chacune devant elle", ramp[2] > ramp[1] * 1.5, said(ramp))
        local rod = lit({ { -14, 8, 0 }, { 14, 8, 0 }, { 0, 12, 0 } })
        T.check("LUM-033 il brille lui-même, cellule par cellule", rod[2] > 150 and rod[2] > rod[1] * 1.2 and rod[3] < rod[2] * 0.4, said(rod))
        -- De près, son milieu est plus proche de l'œil que ses deux bouts : son propre corps, juste derrière, ne le cache pas.
        see({ 0, 40, 60 }, { 0, 40, 0 })
        add("SceneObjectNode", "corps", { mesh_file = "cube_1m.mesh", material = "Matter/Matte Black" }, { ["position.y"] = 40, ["position.z"] = -1.8, ["scale.x"] = 42, ["scale.y"] = 2, ["scale.z"] = 1 })
        dbg.field_probe { tubes = { { from = { -20, 40, 0 }, to = { 20, 40, 0 }, color = { 0.15, 0.15, 0.15 } } } }
        local whole = lit({ { -18, 40, 0 }, { -10, 40, 0 }, { 0, 40, 0 }, { 10, 40, 0 }, { 18, 40, 0 } }, 12)
        keep("tube_de_pres")
        T.check("LUM-034 vu de près, le milieu d'un tube brille autant que ses bouts", math.min(whole[2], whole[3], whole[4]) > 0.8 * math.max(whole[1], whole[5]) and whole[1] > 60, said(whole))
        dbg.delete("corps")
        dbg.field_probe()
    end },

    { "Dans l'air", function()
        stage({ dust = 1 })
        see({ 0, 40, 120 }, { 0, 40, 0 })
        local dark = lit({ { 0, 40, 0 } }, 40)
        dbg.field_probe { beams = { { place = { 0, 80, 0 }, half = 5, color = { 1, 1, 1 } } } }
        local beam = lit({ { 0, 70, 0 }, { 0, 20, 0 }, { 12, 40, 0 } })
        keep("faisceau")
        T.check("LUM-040 un faisceau se voit dans l'air, plus fort près de sa lampe, et rien à côté", beam[1] > beam[2] and beam[2] > dark[1] + 4 and beam[3] < dark[1] + 3, said(beam))
        dbg.field_probe { beams = { { place = { 0, 80, 0 }, half = 5, color = { 1, 1, 1 }, air = 0 } } }
        T.check("LUM-041 sans air, il ne se voit plus", lit({ { 0, 50, 0 } })[1] < dark[1] + 3)
        dbg.field_probe { beams = { { place = { 0, 80, 0 }, half = 5, color = { 1, 1, 1 } } } }
        dbg.set("brume", "dust", 0)
        T.check("LUM-042 sans poussière dans la brume non plus", lit({ { 0, 50, 0 } })[1] < dark[1] + 3)
        dbg.set("brume", "dust", 1)

        -- Une image devient un volume : un disque, une colonne ; une ligne, une lame. Vus de côté.
        local flat = { place = { 0, 70, 0 }, right = { 1, 0, 0 }, down = { 0, 0, 1 }, way = { 0, -1, 0 }, color = { 1, 1, 1 } }
        local function with(picture) local t = { picture = picture } for k, v in pairs(flat) do t[k] = v end return { panels = { t } } end
        --- Largeur, en unités, où la lumière dépasse la moitié de la plus forte, à cette hauteur.
        local function width(height)
            local line = {}
            for i = 1, 81 do line[i] = { (i - 41) * 0.4, height, 0 } end
            local list, high, count = lit(line), 0, 0
            for _, v in ipairs(list) do high = math.max(high, v - dark[1]) end
            for _, v in ipairs(list) do if v - dark[1] > high / 2 then count = count + 1 end end
            return count * 0.4, high
        end
        dbg.field_probe(with("full")) local full, lightFull = width(55)
        keep("colonne")
        dbg.field_probe(with("disc")) local disc = width(55)
        dbg.field_probe(with("line")) local blade = width(55)
        T.check("LUM-043 dalle pleine, disque et ligne : trois largeurs de colonne", full > 14 and full < 24 and disc < full * 0.85 and disc > full * 0.35 and blade < full * 0.35, string.format("%.1f, %.1f et %.1f", full, disc, blade))
        dbg.field_probe(with("full"))
        local tall = lit({ { 0, 66, 0 }, { 0, 50, 0 }, { 0, 30, 0 }, { 0, 8, 0 } })
        T.check("LUM-044 la colonne descend jusqu'au sol en s'affaiblissant", tall[1] > tall[3] and tall[4] > dark[1] + 3 and lightFull > 20, said(tall))
        -- Près du panneau, chaque petit faisceau : une colonne sur quatre donne des traits séparés.
        dbg.field_probe(with("dots"))
        local fine = {}
        for i = 1, 100 do fine[i] = { (i - 50.5) * 0.2, 68, 0 } end
        see({ 0, 67, 40 }, { 0, 67, 0 }, 30)
        local list, turns, top = lit(fine), 0, 0
        for _, v in ipairs(list) do top = math.max(top, v) end
        for i, v in ipairs(list) do if v > top * 0.15 and (list[i - 1] or 0) <= top * 0.15 then turns = turns + 1 end end
        keep("traits")
        T.check("LUM-045 au ras du panneau, chaque rang allumé se distingue", turns == 4, turns .. " traits")

        -- Un objet plein coupe la lumière qui est derrière lui.
        see({ 0, 40, 120 }, { 0, 40, 0 })
        dbg.field_probe { beams = { { place = { 0, 80, 0 }, half = 5, color = { 1, 1, 1 } } } }
        add("SceneObjectNode", "ecran", { mesh_file = "cube_1m.mesh", material = "Matter/Matte Black" }, { ["position.y"] = 40, ["position.z"] = 40, ["scale.x"] = 14, ["scale.y"] = 14, ["scale.z"] = 2 })
        local hidden = lit({ { 0, 40, 40 }, { 0, 66, 0 } }, 12)
        T.check("LUM-046 un objet devant le faisceau le cache", hidden[1] < dark[1] + 6 and hidden[2] > dark[1] + 10, said(hidden))
        dbg.delete("ecran") T.wait(6)

        -- Un fil de moins de deux points de large : il cache sa largeur de lumière, ni plus ni moins, sur toute sa longueur.
        dbg.field_probe { beams = { { place = { 0, 110, -20 }, half = 14, softness = 1, color = { 2, 2, 2 }, reach = 400 } } }
        local rows, columns, places = 60, 16, {}
        for y = 1, rows do
            for x = 1, columns do
                local at = onImage({ 0, 22 + y * 0.6, 40 })
                places[#places + 1] = { at[1] + ((22 + y * 0.6 - 40) * -0.2126) / 80 / math.tan(math.rad(22.5)) * 0.5 * 9 / 16 + (x - 8.5) / 1280, at[2] }        -- le long du fil, penché de 12°
            end
        end
        add("SceneObjectNode", "fil", { mesh_file = "cube_1m.mesh", material = "Matter/Matte Black" }, { ["position.y"] = 40, ["position.z"] = 40, ["rotation.z"] = 12, ["scale.x"] = 0.15, ["scale.y"] = 60, ["scale.z"] = 0.15 })
        local crossed, least, most = lights(places, 12), 1e9, 0
        keep("fil")
        local dimmest = 255
        for y = 0, rows - 1 do
            -- La lumière sans le fil se lit de part et d'autre, dans la même image : d'une image à l'autre, la brume a bougé.
            local function side(from) return (crossed[y * columns + from] + crossed[y * columns + from + 1] + crossed[y * columns + from + 2]) / 3 end
            local left, right, gone = side(1), side(columns - 2), 0
            for x = 1, columns do gone = gone + 1 - math.min(crossed[y * columns + x] / math.max(left + (right - left) * (x - 2) / (columns - 3), 1), 1.2) end
            least, most, dimmest = math.min(least, gone), math.max(most, gone), math.min(dimmest, left, right)
        end
        print(string.format("MESURE: fil de 1,6 point, de %.2f à %.2f points cachés", least, most))
        T.check("LUM-049 un fil devant un faisceau ne le coupe ni en pointillés ni trop large", least > 0.8 and most < 2.3 and dimmest > 20, string.format("de %.2f à %.2f points cachés, pour 1,6", least, most))
        dbg.delete("fil") T.wait(6)

        -- La caméra dans la lumière : l'image vit, sans blanc partout ni trou.
        dbg.field_probe(with("full"))
        see({ 0, 30, 0 }, { 0, 0, 12 }, 60)
        T.wait(10)
        local inside = dbg.image_stats()
        T.check("LUM-047 caméra dans la colonne, dos au panneau : ni blanc ni noir", inside.mean > 6 and inside.mean < 200, string.format("%.1f", inside.mean))
        see({ 0, 30, 0.5 }, { 0, 70, 0 }, 60)
        T.wait(10)
        keep("dedans")
        local toward = dbg.image_stats()
        T.check("LUM-048 face au panneau : éblouissante, sans rien d'uni", toward.mean > inside.mean and toward.mean < 245, string.format("%.1f", toward.mean))
        dbg.field_probe()
    end },

    { "Lentilles", function()
        stage()
        see({ 0, 40, 60 }, { 0, 40, 0 })
        local function lamp(turn, o)
            local a = math.rad(turn)
            local t = { place = { 0, 40, 0 }, way = { math.sin(a), 0, math.cos(a) }, half = 6, lens = 1.6, color = { 1, 0.6, 0.3 } }
            for k, v in pairs(o or {}) do t[k] = v end
            return { beams = { t } }
        end
        local dark = lights({ { 0.5, 0.5 } }, 40)
        local seen, spread = {}, {}
        for i, turn in ipairs({ 0, 12, 60, 180 }) do
            dbg.field_probe(lamp(turn))
            local list = lights({ { 0.5, 0.5 }, { 0.5, 0.36 } })
            keep("lentille_" .. turn)
            seen[i], spread[i] = list[1], list[2]
        end
        T.check("LUM-050 dans l'axe la lentille brûle et éblouit autour d'elle ; de côté, bien moins ; de dos, rien", seen[1] > 240 and spread[1] > spread[2] + 8 and spread[3] < 5 and seen[3] < seen[1] and seen[4] < dark[1] + 3,
            said(seen) .. " ; autour " .. said(spread))
        add("SceneObjectNode", "ecran", { mesh_file = "cube_1m.mesh", material = "Matter/Matte Black" }, { ["position.y"] = 40, ["position.z"] = 20, ["scale.x"] = 10, ["scale.y"] = 10, ["scale.z"] = 1 })
        dbg.field_probe(lamp(0))
        T.check("LUM-051 cachée, elle n'éblouit plus", lights({ { 0.5, 0.36 } }, 12)[1] < 10)
        dbg.delete("ecran") T.wait(6)
        -- De loin, un point ne scintille pas quand la caméra glisse de moins d'un point d'image.
        -- Les points autour d'elle seulement : noyée dans la moyenne de toute l'image, une lampe absente ne scintillerait pas non plus.
        local around = {}
        for y = -12, 12 do for x = -12, 12 do around[#around + 1] = { 0.5 + (x + 0.5) / 1280, 0.5 + (y + 0.5) / 720 } end end
        local function far(step)
            see({ step * 0.05, 40, 900 }, { step * 0.05, 40, 0 }, 45)
            local sum = 0
            for _, v in ipairs(lights(around)) do sum = sum + v end
            return sum
        end
        dbg.field_probe()
        local unlit = far(0)
        dbg.field_probe(lamp(40))
        local low, high = 1e9, 0
        for step = 0, 11 do local v = far(step) - unlit low, high = math.min(low, v), math.max(high, v) end
        T.check("LUM-052 de très loin, elle se voit", low > 40, string.format("%.0f de plus que le noir", low))
        T.check("LUM-052 son éclat ne scintille pas", high - low < math.max(low, 1) * 0.25, string.format("de %.0f à %.0f", low, high))
        dbg.field_probe()
    end },

    { "Ombres", function()
        stage({ dust = 1 })
        add("SceneObjectNode", "ecran", { mesh_file = "cube_1m.mesh", material = "Matter/Matte Black" }, { ["position.y"] = 40, ["scale.x"] = 12, ["scale.y"] = 1, ["scale.z"] = 12 })
        see({ 0, 60, 130 }, { 0, 20, 0 })
        local under, beside, air = { 0, 0, 0 }, { 15, 0, 0 }, { 0, 20, 0 }
        local dark = lit({ under, beside, air }, 40)
        local kinds = {
            beam = function(shadow) return { beams = { { place = { 0, 80, 0 }, half = 14, color = { 1, 1, 1 }, softness = 0.05, shadow = shadow } } } end,
            panel = function(shadow) return { panels = { { place = { 0, 80, 0 }, right = { 1, 0, 0 }, down = { 0, 0, 1 }, way = { 0, -1, 0 }, columns = 30, rows = 30, half = 3, color = { 1, 1, 1 }, shadow = shadow } } } end,
        }
        local names = { beam = "LUM-060 sous un objet, un faisceau à ombre laisse le sol et l'air dans le noir", panel = "LUM-061 un panneau aussi : la silhouette se découpe" }
        for _, kind in ipairs({ "beam", "panel" }) do
            dbg.field_probe(kinds[kind](false))
            local without = lit({ under, beside, air })
            dbg.field_probe(kinds[kind](true))
            local with = lit({ under, beside, air })
            keep("ombre_" .. kind)
            local function part(i) return (with[i] - dark[i]) / math.max(without[i] - dark[i], 1) end       -- la brume éclairée devant l'ombre reste
            T.check(names[kind], without[1] > dark[1] + 25 and part(1) < 0.35 and part(2) > 0.85 and part(3) < 0.8,
                "sans " .. said(without) .. " ; avec " .. said(with) .. " ; éteint " .. said(dark))
        end
        local many = {}
        for i = 1, 12 do many[i] = { place = { (i - 6.5) * 10, 80, 0 }, shadow = true, color = { i / 4, i / 4, i / 4 } } end
        dbg.field_probe { beams = many }
        T.wait(6)
        T.check("LUM-062 douze ombres demandées, huit accordées", dbg.field_info().shadows == 8, dbg.field_info().shadows)
        dbg.field_probe()
        dbg.delete("ecran")
        -- Ce qui ne fait pas d'ombre ne se dessine pas dans les cartes d'ombre.
        dbg.field_probe { beams = { { place = { 0, 80, 0 }, half = 14, shadow = true }, { place = { 30, 80, 0 }, half = 14, shadow = true } } }
        add("SwarmNode", "foule", { shadow = "false" }, { ["position.y"] = 20 })
        T.wait(12)
        local quiet = dbg.field_info().casters
        dbg.set_param("foule", "shadow", "true") T.wait(6)
        T.check("LUM-063 un essaim sans ombre n'entre pas dans les cartes d'ombre", quiet < dbg.field_info().casters, quiet .. " objets, puis " .. dbg.field_info().casters)
        dbg.delete("foule")
        dbg.field_probe()
    end },

    { "Reflet", function()
        stage({ dust = 1, mirror = 1, floor = "Chrome" })
        see({ 0, 24, 120 }, { 0, 10, 0 })
        local above, below = { 0, 20, 0 }, { 0, -20, 0 }        -- un point du faisceau, et là où le sol le montre
        local dark = lit({ above, below, { 14, -20, 0 } }, 40)
        dbg.field_probe { beams = { { place = { 0, 60, 0 }, half = 5, color = { 3, 3, 3 } } } }
        local list = lit({ above, below, { 14, -20, 0 } }, 12)
        keep("reflet")
        T.check("LUM-065 un faisceau se voit dans un sol qui reflète, à sa place", list[1] > dark[1] + 15 and list[2] > dark[2] + (list[1] - dark[1]) * 0.25 and list[3] < dark[3] + (list[2] - dark[2]) * 0.4, said(list) .. " ; avant " .. said(dark))
        local before = dbg.field_info().made
        T.wait(40)
        T.check("LUM-066 rien n'est refait d'une image à l'autre", dbg.field_info().made == before, before .. " puis " .. dbg.field_info().made)
        -- Deux tailles tour à tour, comme une vue et une sortie : chacune garde ses textures.
        dbg.picture_size("1080p") T.wait(8)
        local both = dbg.field_info().made
        for _ = 1, 3 do dbg.picture_size("720p") T.wait(5) dbg.picture_size("1080p") T.wait(5) end
        T.check("LUM-067 deux tailles tour à tour ne refont rien", dbg.field_info().made == both, both .. " puis " .. dbg.field_info().made)
        dbg.picture_size("720p")
        -- Le reflet d'un tube dans un sol poli : un dégradé autour d'un trait, sans palier ni second trait.
        dbg.field_probe { tubes = { { from = { -30, 30, 10 }, to = { 30, 30, 10 }, color = { 1, 1, 1 }, facing = { 0, 0, 1 } } } }
        see({ 0, 20, 150 }, { 0, 30, 0 }, 55)
        local places = {}
        for i = 1, 90 do places[i] = { 0.46, 0.8 + i / 720 } end
        local column, top = lights(places, 12), 1
        for i, v in ipairs(column) do if v > column[top] then top = i end end
        keep("reflet_tube")
        local flat = 0                                          -- la plus longue suite de points clairs et pareils, hors du tube
        local run = 0
        for i = 2, #column do
            run = (column[i] > 40 and column[i] < 200 and math.abs(column[i] - column[i - 1]) < 1.5) and run + 1 or 0
            flat = math.max(flat, run)
        end
        T.check("LUM-068 le reflet d'un tube s'éteint en dégradé autour de lui", column[top] > 200 and flat < 6, flat .. " points pareils ; " .. said(column))
        dbg.field_probe()
        -- L'œil d'un reflet est sous le sol : l'éclat d'une lampe sur un objet ne change pas de place selon qu'un appareil est allumé ou non.
        dbg.set("brume", "dust", 0)
        add("LightNode", "lampe", {}, { ["position.x"] = 60, ["position.y"] = 90, ["position.z"] = 80 })
        add("SceneObjectNode", "boule", { mesh_file = "geosphere4500.mesh", material = "Matter/Glossy Red" }, { ["position.y"] = 32, ["scale.x"] = 0.2, ["scale.y"] = 0.2, ["scale.z"] = 0.2 })
        see({ 0, 40, 150 }, { 0, 10, 0 })
        lights({ { 0.5, 0.5 } }, 40)
        local grid = {}
        for y = 1, 60 do for x = 1, 60 do grid[#grid + 1] = { 0.3 + x * 0.4 / 60, 0.45 + y * 0.5 / 60 } end end
        local alone = lights(grid, 12)
        keep("reflet_boule")
        dbg.field_probe { beams = { { place = { 0, 400, -900 }, way = { 0, 0, -1 }, reach = 20, half = 3, color = { 0.01, 0.01, 0.01 } } } }        -- un appareil allumé loin derrière, qui n'éclaire rien ici
        local aided, worst = lights(grid, 12), 0
        for i, v in ipairs(alone) do worst = math.max(worst, math.abs(v - aided[i])) end
        T.check("LUM-069 dans un sol qui reflète, les éclats sont à leur place même sans appareil", worst < 3 and dbg.field_info().beams == 1, string.format("%.1f d'écart au plus", worst))
        dbg.field_probe()
    end },

    { "En nombre", function()
        stage({ dust = 1 })
        see({ 0, 60, 130 }, { 0, 0, 0 })
        local list = {}
        for i = 1, 500 do list[i] = { place = { (i % 25 - 12) * 12, 90, (i // 25 - 10) * 12 }, way = { math.sin(i) * 0.3, -1, math.cos(i) * 0.3 }, half = 3 + i % 4, gobo = i % 5 == 0 and "dots" or nil } end
        dbg.field_probe { beams = list }
        T.wait(20)
        local info = dbg.field_info()
        T.check("LUM-070 cinq cents faisceaux, tous relevés", info.beams == 500 and info.longest <= 200, info.beams .. ", " .. info.longest .. " au plus dans une case")
        keep("cinq_cents")
        -- Une lampe derrière la caméra éclaire ce qu'on voit.
        local dark = { 0, 0, 0 }
        dbg.field_probe() dark = lit({ { 0, 0, 0 } }, 12)
        dbg.field_probe { beams = { { place = { 0, 90, 190 }, way = { 0, -0.43, -0.9 }, half = 8, color = { 2, 2, 2 }, reach = 600 } } }
        T.check("LUM-071 une lampe derrière la caméra éclaire ce qu'elle voit", lit({ { 0, 0, 0 } }, 12)[1] > dark[1] + 20)
        -- Des valeurs absurdes venues d'une fiche ou d'un script n'arrêtent rien, et n'éteignent pas le décor.
        dbg.field_probe() T.wait(12)
        local plain = dbg.image_stats().mean
        dbg.field_probe {
            beams = { { half = 0, lens = 0, reach = 0 }, { way = { 0, 0, 0 } }, { color = { 0 / 0, 1, 1 } }, { color = { -5, 0, 0 }, half = 89, facets = 500, softness = -4, blur = 9 } },
            panels = { { across = 0, lens = 0, half = 0, reach = 0 }, { columns = 1, rows = 1 } },
            tubes = { { from = { 0, 5, 0 }, to = { 0, 5, 0 }, radius = 0, cells = 1 } },
        }
        T.wait(12)
        local odd = dbg.image_stats()
        T.check("LUM-072 des sources absurdes laissent une image, ni noire ni blanche", odd.mean > plain * 0.8 and odd.mean < 250, string.format("%.1f, et %.1f sans elles", odd.mean, plain))
        dbg.field_probe() T.wait(12)
        T.near("LUM-072 retirées, l'image d'avant revient", dbg.image_stats().mean, plain, 0.5)
        -- Une force sans mesure éblouit, puis la vue s'en remet.
        dbg.field_probe { beams = { { color = { 1e9, 1e9, 1 / 0 }, half = 89 } } } T.wait(12)
        T.check("LUM-072 une force sans mesure éblouit", dbg.image_stats().mean > plain, dbg.image_stats().mean)
        dbg.field_probe() T.wait(12)
        T.near("LUM-072 et la vue s'en remet", dbg.image_stats().mean, plain, 0.5)
        -- Plus de tubes que n'en garde une case de la vue : les autres comptent en bloc, et d'une case à l'autre le sol ne montre aucun trait.
        stage()
        dbg.set("autour", "floor_gloss", 0)
        local crowd = { tubes = {} }
        for i = 1, 250 do local x, z = ((i - 1) % 25 - 12) * 10, -80 + (i - 1) // 25 * 8 crowd.tubes[i] = { from = { x, 60, z }, to = { x, 40, z }, color = { 9, 9, 9 }, air = 0 } end
        see({ 0, 34, 190 }, { 0, 50, 0 }, 50)
        local places = {}
        for row = 1, 60 do for across = 1, 40 do places[#places + 1] = { 0.4 + across / 200, (518.5 + row * 3) / 720 } end end
        --- Clarté moyenne de soixante rangées du sol.
        local function rows(sources)
            dbg.field_probe(sources)
            local list, seen = {}, lights(places, 30)
            for row = 1, 60 do list[row] = 0 for across = 1, 40 do list[row] = list[row] + seen[(row - 1) * 40 + across] / 40 end end
            return list
        end
        -- Le même sol sous une lampe lointaine, partout pareille : son dessin s'annule dans le rapport des deux.
        local even, crowded = rows { beams = { { place = { 0, 3000, 90 }, half = 8, softness = 0.02, reach = 60000, color = { 0.4, 0.4, 0.4 } } } }, rows(crowd)
        local line, where = 0, 0
        for row = 1, 60 do crowded[row] = crowded[row] / math.max(even[row], 1) end
        --- Un trait : la lumière change d'un coup, bien plus qu'autour.
        for row = 4, 57 do
            local jump = math.abs((crowded[row + 1] - crowded[row]) - (crowded[row + 3] - crowded[row - 2]) / 5) / crowded[row] * 100
            if jump > line then line, where = jump, row end
        end
        keep("foule_de_tubes")
        print(string.format("  MESURE foule de tubes : sol uni à %.0f, plus grand trait %.2f %% à la rangée %d", even[30], line, where))
        T.check("LUM-084 une foule de tubes éclaire le sol sans trait d'une case à l'autre", even[30] > 40 and line < 3, string.format("%.2f %%", line))
        dbg.field_probe()
    end },

    { "Rejeu", function()
        stage({ dust = 1 })
        see({ 0, 50, 130 }, { 0, 30, 0 })
        dbg.look("bloom", 0.35)
        T.wait(40)
        local function pass() dbg.replay(2) T.frames(12) return dbg.image_change() end
        pass()
        T.check("LUM-080 sans appareil, deux passages donnent la même image", pass() == 0)
        local rig = { beams = { { place = { 0, 80, 0 }, half = 8, gobo = "foliage", turn = 20 }, { place = { 30, 80, 0 }, facets = 5, facet_spread = 12, half = 4, gobo = "dots" } },
                      panels = { { place = { -30, 80, 0 }, right = { 1, 0, 0 }, down = { 0, 0, 1 }, way = { 0, -1, 0 }, picture = "disc", color = AMBER } },
                      tubes = { { from = { -10, 10, 20 }, to = { 10, 10, 20 }, picture = "dots" } } }
        -- La dernière image relevée est celle de LUM-080, sans appareil : c'est à elle qu'on compare.
        dbg.field_probe(rig) dbg.replay(2) T.frames(12)
        dbg.field_probe()
        local left = pass()
        T.check("LUM-083 appareils retirés, l'image d'avant revient exactement", left == 0, left)
        dbg.field_probe(rig)
        local away = pass()
        T.check("LUM-081 avec appareils non plus, au point près", away > 0 and pass() == 0, string.format("%.3f à l'allumage", away))
        -- Une autre disposition passe entre deux : comparée à l'image de LUM-081, aucune trace n'en reste sur la planche.
        dbg.field_probe { panels = { { columns = 40, rows = 3 }, { columns = 9, rows = 9, place = { 20, 60, 0 } } } } T.wait(5)
        dbg.field_probe(rig)
        left = pass()
        T.check("LUM-082 une autre disposition n'y laisse rien", left == 0, left)
        dbg.field_probe()
        dbg.replay()
    end },

    { "Vitesse", timed = true, function()
        stage({ dust = 1, size = "1080p" })
        see({ 0, 34, 190 }, { 0, 50, 0 }, 50)
        T.wait(90)
        --- Temps de la carte que coûtent les appareils : le meilleur de trois, moins celui du décor seul.
        local function card() local best = 1e9 for _ = 1, 3 do dbg.perf_clear() T.wait(60) best = math.min(best, dbg.perf_report().gpu.median) end return best end
        local empty = card()
        local function beams(n)
            local list, side = {}, math.ceil(math.sqrt(n * 1.8))
            for i = 1, n do
                local k = i - 1
                list[i] = { place = { (k % side - (side - 1) / 2) * (360 / side), 120, -120 + (k // side) * (200 / math.max(1, n / side)) }, way = { math.sin(i * 1.7) * 0.35, -1, math.cos(i * 2.3) * 0.35 },
                            half = 3 + i % 5, reach = 260, gobo = i % 3 == 0 and (1 + i % 24) or 0, color = { 1, 0.6, 0.4 } }
            end
            return { beams = list }
        end
        local mixed = { panels = {}, tubes = {} }
        for i = 1, 8 do mixed.panels[i] = { place = { (i - 4.5) * 30, 100, -20 }, right = { 1, 0, 0 }, down = { 0, 0, 1 }, way = { 0, -1, 0 }, picture = i % 2 == 0 and "disc" or "bars", color = AMBER } end
        for i = 1, 100 do local x, z = ((i - 1) % 25 - 12) * 10, -80 + (i - 1) // 25 * 20 mixed.tubes[i] = { from = { x, 60, z }, to = { x, 40, z }, picture = "dots", color = { 0.4, 0.7, 1 } } end
        for _, case in ipairs({ { "LUM-090 cent faisceaux", beams(100), 5 }, { "LUM-091 cinq cents faisceaux", beams(500), 11 }, { "LUM-092 huit panneaux et cent tubes", mixed, 5 } }) do
            dbg.field_probe(case[2])
            T.wait(30)
            local cost = card() - empty
            T.timed(string.format("%s : moins de %d ms de carte à 1080p", case[1], case[3]), cost < case[3], string.format("%.2f ms (décor seul %.2f), processeur %.2f ms", cost, empty, dbg.field_info().milliseconds))
        end
        dbg.field_probe()
    end },
})
