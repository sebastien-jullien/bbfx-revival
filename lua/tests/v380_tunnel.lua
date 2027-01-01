-- v380_tunnel.lua — le tunnel : conduit, embranchements, images et dalles (OBJ-380-101 à 116).
-- BBFX_SHOTS : dossier où garder une capture de chaque état, à regarder.
-- BBFX_LONG : parcourt dix minutes entières au lieu de comparer le début et la dixième minute.

local T = require "tests.harness"

local shots = os.getenv("BBFX_SHOTS")
local CENTRE = 200      -- place d'office du tunnel, sur Z

local function keep(name)
    if shots then
        dbg.screenshot(shots .. "/" .. name:gsub("[ /:,]", "_") .. ".png")
        T.wait(3)
    end
end

local function set(name, values)
    for key, value in pairs(values or {}) do
        if type(value) == "number" and dbg.has_input(name, key) then dbg.set(name, key, value) else dbg.set_param(name, key, tostring(value)) end
    end
end

local function add(kind, name, values)
    dbg.create(kind, name)
    T.wait(3)
    set(name, values)
    T.wait(2)
end

local function clean(id)
    local why = dbg.node_error("tube")
    return T.check(id .. " sans erreur", not why or why == "", why)
end

--- Une image d'une seule couleur par case. `cells` : lignes de { rouge, vert, bleu }, la première en haut.
local made = {}
local function picture(name, cells, side)
    if made[name] then return made[name] end
    side = side or 32
    local high, wide = #cells * side, #cells[1] * side
    local rows = {}
    for y = high - 1, 0, -1 do
        local row = {}
        for x = 0, wide - 1 do
            local c = cells[y // side + 1][x // side + 1]
            row[#row + 1] = string.char(c[3], c[2], c[1])
        end
        rows[#rows + 1] = table.concat(row) .. ("\0"):rep(-wide * 3 % 4)
    end
    local pixels = table.concat(rows)
    local path = T.tmp(name .. ".bmp")
    local f = assert(io.open(path, "wb"))
    f:write("BM" .. string.pack("<I4I2I2I4I4i4i4I2I2I4I4i4i4I4I4", 54 + #pixels, 0, 0, 54, 40, wide, high, 1, 24, 0, #pixels, 0, 0, 0, 0) .. pixels)
    f:close()
    made[name] = bbfx.images.load(path).getTextureName()
    return made[name]
end

local WHITE, BLACK, RED, GREEN, BLUE, YELLOW = { 255, 255, 255 }, { 0, 0, 0 }, { 255, 0, 0 }, { 0, 255, 0 }, { 0, 0, 255 }, { 255, 255, 0 }
local function plain(name, color) return picture(name, { { color } }) end

--- Relie une image à une entrée du tunnel.
local function lay(texture, port, name)
    name = name or "image"
    if not T.exists(name) then add("MultiTextureBankNode", name, { slot_count = 1 }) end
    dbg.set_param(name, "presets", texture)
    dbg.link(name, "slot_0", "tube", port or "material_source")
    T.wait(4)
    T.ready(60)
    T.wait(2)
end

--- Un tunnel droit, à l'arrêt, sans joint ni lampe, vu de son axe.
local function stage(values, view)
    dbg.new()
    T.wait(8)
    dbg.hdr(false)
    dbg.performance_mode(true)
    dbg.tempo(120)
    add("TunnelNode", "tube", { path = "straight", speed = 0, slabs = "none", joints = 0 })
    set("tube", values)
    add("ShotNode", "vue", { kind = "fixed", ["from.x"] = 0, ["from.y"] = 0, ["from.z"] = CENTRE, ["look.x"] = 0, ["look.y"] = 0, ["look.z"] = 0, lens = 66 })
    set("vue", view)
    dbg.free_camera(false)
    dbg.shot_play("vue")
    T.ready(60)
    T.wait(4)
end

local eye
--- Une sortie où lire la couleur d'un point, comptée de 0 à 1 depuis le haut à gauche.
local function open_eye()
    local size = dbg.image_stats()
    eye = dbg.output_add(size.width, size.height)
    T.wait(6)
    return size.width, size.height
end
local function light(x, y)
    local r, g, b = dbg.output_color(eye, x, y)
    return (r + g + b) / 3, r, g, b
end

local function gap(a, b)
    local sum = 0
    for i = 1, #a.thumb do sum = sum + math.abs(a.thumb[i] - b.thumb[i]) end
    return sum / #a.thumb
end

--- L'écart de la case qui a le plus changé.
local function brightest(a, b)
    local most = 0
    for i = 1, #a.thumb do most = math.max(most, math.abs(a.thumb[i] - b.thumb[i])) end
    return most
end

local function see(wait)
    T.wait(wait or 6)
    return dbg.image_stats()
end

--- Demi-ouverture du bout du tunnel dans une direction, en pixels : la paroi est blanche, le dehors est noir.
local function opening(width, height, dx, dy)
    for r = 2, math.floor(math.min(width / 2 / math.max(math.abs(dx), 1e-3), height / 2 / math.max(math.abs(dy), 1e-3))) - 2, 2 do
        if light(0.5 + r * dx / width, 0.5 + r * dy / height) > 128 then return r end
    end
    return -1
end

return T.parts({
    { "Sections", function()
        stage({ length = 6, behind = 1 })
        lay(plain("blanc", WHITE))
        local w, h = open_eye()
        --- Rapport de la demi-largeur à la demi-hauteur, et de la diagonale à la demi-hauteur.
        local forms = { round = { 1, 1 }, square = { 1, 1.414 }, hexagon = nil, corridor = { 2, 1.414 }, slit = { 1 / 3, nil } }
        local seen = {}
        for _, name in ipairs({ "round", "square", "hexagon", "star", "corridor", "slit" }) do
            set("tube", { section = name })
            T.wait(5)
            local across, up, slant = opening(w, h, 1, 0), opening(w, h, 0, -1), opening(w, h, 0.7071, 0.7071)
            seen[name] = { across, up, slant }
            keep("section " .. name)
            T.check("TUN-001 section " .. name .. " : on voit le bout", across > 0 and up > 0 and slant > 0, across .. " " .. up .. " " .. slant)
            local form = forms[name]
            if form then T.near("TUN-002 section " .. name .. " : largeur sur hauteur", across / up, form[1], 0.08 * form[1] + 0.02) end
            if form and form[2] then T.near("TUN-002 section " .. name .. " : diagonale", slant / up, form[2], 0.1) end
        end
        T.check("TUN-003 l'hexagone et l'étoile ont leur contour", math.abs(seen.hexagon[1] / seen.hexagon[2] - 1) > 0.05 and math.abs(seen.star[1] / seen.star[2] - 1) > 0.05,
            seen.hexagon[1] / seen.hexagon[2] .. " " .. seen.star[1] / seen.star[2])
        -- De l'une à l'autre : à mi-chemin, l'ouverture est entre les deux, et le passage est continu.
        for _, pair in ipairs({ { "round", "square" }, { "square", "corridor" }, { "corridor", "slit" }, { "hexagon", "star" } }) do
            set("tube", { section = pair[1], second_section = pair[2] })
            local before, worst
            worst = 0
            for step = 0, 10 do
                set("tube", { passage = step / 10 })
                T.wait(3)
                local now = opening(w, h, 1, 0)
                if step == 0 then T.near("TUN-004 " .. pair[1] .. " vers " .. pair[2] .. " : départ", now, seen[pair[1]][1], 4) end
                if step == 5 then keep("passage " .. pair[1] .. " " .. pair[2]) end
                if step == 10 then T.near("TUN-004 " .. pair[1] .. " vers " .. pair[2] .. " : arrivée", now, seen[pair[2]][1], 4) end
                if before then worst = math.max(worst, math.abs(now - before)) end
                before = now
            end
            local whole = math.abs(seen[pair[1]][1] - seen[pair[2]][1])
            T.check("TUN-005 " .. pair[1] .. " vers " .. pair[2] .. " : sans saut", worst <= whole * 0.35 + 6, worst .. " pour " .. whole)
            set("tube", { passage = 0 })
        end
        clean("TUN-006")
    end },

    { "Trajets", function()
        stage({ speed = 4, bend = 0.8, ahead = 20 })
        lay(picture("damier", { { WHITE, BLUE }, { RED, WHITE } }))
        --- Les places du point en avant, aux mêmes battements.
        local function walk()
            local places = {}
            for _, beat in ipairs({ 3, 7.5, 12, 31, 55 }) do
                dbg.replay(beat)
                T.wait(2)
                for _, axis in ipairs({ "x", "y", "z" }) do places[#places + 1] = dbg.get("tube", "ahead." .. axis) end
            end
            return places
        end
        local function apart(a, b)
            local most = 0
            for i = 1, #a do most = math.max(most, math.abs(a[i] - b[i])) end
            return most
        end
        local ways = {}
        for _, path in ipairs({ "straight", "curve", "helix", "coaster", "chance" }) do
            set("tube", { path = path })
            T.wait(2)
            ways[path] = walk()
            keep("trajet " .. path)
            for other, before in pairs(ways) do
                if other ~= path then T.check("TUN-011 " .. path .. " n'est pas " .. other, apart(ways[path], before) > 10, apart(ways[path], before)) end
            end
            T.check("TUN-012 " .. path .. " : le même trajet à chaque fois", apart(walk(), ways[path]) < 0.01, apart(walk(), ways[path]))
        end
        set("tube", { seed = 2 })
        local other = walk()
        T.check("TUN-013 une autre graine, un autre trajet", apart(other, ways.chance) > 10, apart(other, ways.chance))
        set("tube", { seed = 1 })
        T.check("TUN-013 la première graine rend le premier trajet", apart(walk(), ways.chance) < 0.01, apart(walk(), ways.chance))
        for name, values in pairs({ force = { bend = 0.1 }, longueur = { bend = 0.8, bend_length = 60 } }) do
            set("tube", values)
            T.wait(2)
            T.check("TUN-014 régler la " .. name .. " des virages change le trajet", apart(walk(), ways.chance) > 5, apart(walk(), ways.chance))
        end
        dbg.replay()

        -- À l'export : aux mêmes battements, le même trajet qu'en direct.
        set("tube", { bend = 0.8, bend_length = 24 })
        local target = dbg.user_folder("exports") .. "/tunnel_" .. os.time()
        dbg.export_part { target = target, width = 320, height = 180, fps = 30, from = 12, to = 16 }
        local filmed = {}
        T.wait_until(function()
            if dbg.exporting() then filmed[#filmed + 1] = { dbg.get("time", "beat"), dbg.get("tube", "ahead.x"), dbg.get("tube", "ahead.y") } end
            return not dbg.exporting()
        end, 900)
        T.equal("TUN-015 l'export se termine sans faute", dbg.export_error(), "")
        dbg.replay(12)
        local live = {}
        for i = 1, 62 do T.wait(1) live[i] = { dbg.get("time", "beat"), dbg.get("tube", "ahead.x"), dbg.get("tube", "ahead.y") } end
        dbg.replay()
        local compared, worst = 0, 0
        for _, a in ipairs(filmed) do
            for _, b in ipairs(live) do
                if a[1] > 12.2 and math.abs(a[1] - b[1]) < 1e-3 then
                    compared = compared + 1
                    worst = math.max(worst, math.abs(a[2] - b[2]), math.abs(a[3] - b[3]))
                end
            end
        end
        T.check("TUN-016 l'export suit le même trajet que le direct", compared > 20 and worst < 0.5, compared .. " images, écart " .. worst)
        clean("TUN-017")
    end },

    { "Dix minutes", function()
        -- Même allure à la dixième minute qu'au début : ni saut, ni perte de précision.
        stage({ path = "curve", bend = 0.6, speed = 1, slabs = "one piece each", joints = 1, length = 24 })
        lay(picture("damier", { { WHITE, BLUE }, { RED, WHITE } }))
        local function pace(from, count)
            dbg.replay(from)
            T.wait(3)
            dbg.image_change()
            local most, sum = 0, 0
            for _ = 1, count do
                T.wait(1)
                local change = dbg.image_change()
                most, sum = math.max(most, change), sum + change
            end
            return most, sum / count
        end
        if os.getenv("BBFX_LONG") then
            local most, usual = pace(0, 18000)
            T.check("TUN-021 dix minutes sans un saut", most < 3 * usual, most .. " au plus, " .. usual .. " d'ordinaire")
        else
            local first, usual = pace(10, 60)
            -- Le compte des anneaux repart à 1 200 : le passage ne se voit pas. 72 000 battements : dix heures de show.
            for _, beat in ipairs({ 1199, 72003 }) do
                local later = pace(beat, 60)
                T.check("TUN-021 au battement " .. beat .. ", aucun saut", later < 1.8 * math.max(first, usual * 1.5), later .. " au plus, " .. first .. " au début")
            end
        end
        -- La vitesse se compte en battements : deux fois le tempo, deux fois le chemin.
        set("tube", { path = "straight", speed = 2, ahead = 0, fork_every = 0 })
        dbg.replay()
        clean("TUN-022")
    end },

    { "Formes extrêmes", function()
        stage({ length = 10 })
        lay(plain("blanc", WHITE))
        open_eye()
        local calm = see()
        T.check("TUN-031 au repos, le bout du tunnel se voit", light(0.5, 0.5) < 60, light(0.5, 0.5))
        lay(picture("damier", { { WHITE, BLUE }, { RED, WHITE } }))
        calm = see()
        for _, one in ipairs({ { "tordu", { twist = 0.25 } }, { "étranglé", { squeeze = 1, squeeze_length = 5 } }, { "ondulé", { wave = 1, wave_length = 3 } } }) do
            set("tube", one[2])
            local image = see()
            keep("forme " .. one[1])
            T.check("TUN-032 " .. one[1] .. " se voit", gap(image, calm) > 2, gap(image, calm))
            set("tube", { twist = 0, squeeze = 0, wave = 0 })
        end
        dbg.hear(90, 0) T.wait(4)
        for _, one in ipairs({ { "le son élargit les anneaux", { sound = 1 } }, { "un coup gonfle la paroi", { hits = 1 } } }) do
            set("tube", one[2])
            local quiet, most = see(), 0
            for i = 1, 24 do dbg.hear(90, i % 12 < 4 and 0.8 or 0.02) T.wait(1) most = math.max(most, gap(dbg.image_stats(), quiet)) end
            dbg.hear(90, 0) T.wait(6)
            T.check("TUN-033 " .. one[1], most > 1, most)
            set("tube", { sound = 0, hits = 0 })
        end
        -- Tout au plus fort, ensemble : le passage reste ouvert.
        set("tube", { twist = 0.25, squeeze = 1, squeeze_length = 1, wave = 1, wave_length = 0.5, wave_speed = 8, sound = 2, hits = 1, roll = 4 })
        lay(plain("blanc", WHITE))
        local closed = 0
        for i = 1, 40 do
            dbg.hear(90, i % 8 < 4 and 0.9 or 0) T.wait(1)
            if light(0.5, 0.5) > 60 then closed = closed + 1 end
        end
        dbg.hear(90, 0)
        T.equal("TUN-034 tous les réglages au plus fort : le passage n'est jamais fermé", closed, 0)
        keep("forme extrême")
        clean("TUN-035")
    end },

    { "Réglage changé en direct", function()
        -- Un petit changement se voit autant au millième anneau qu'au départ : rien ne se met à tourner ni à défiler.
        stage({ section = "square", speed = 1, length = 12 })
        lay(picture("damier", { { WHITE, BLUE }, { RED, WHITE } }))
        for _, one in ipairs({
            { "la torsion", "twist", 0.02, 0.0213 }, { "la longueur des ondes", "wave_length", 3, 3.02, { wave = 1 } },
            { "la longueur des étranglements", "squeeze_length", 5, 5.04, { squeeze = 0.7 } }, { "la longueur des images", "along", 1.5, 1.507 },
        }) do
            local seen = {}
            for i, beat in ipairs({ 0, 1003 }) do
                set("tube", { speed = 1, [one[2]] = one[3] })
                set("tube", one[5])
                dbg.replay(beat)
                T.wait(3)
                set("tube", { speed = 0 })
                local before = see()
                set("tube", { [one[2]] = one[4] })
                seen[i] = gap(see(), before)
            end
            T.check("TUN-036 " .. one[1] .. " change en direct sans que l'image défile", seen[2] < 2 * seen[1] + 1, seen[2] .. " au loin, " .. seen[1] .. " au départ")
            set("tube", { twist = 0, wave = 0, squeeze = 0, along = 0 })
        end
        dbg.replay()
        clean("TUN-037")
    end },

    { "Point en avant", function()
        -- Une boule presque aussi large que le tunnel, au point donné : elle ne sort par la paroi que si elle n'est plus au centre.
        stage({ path = "chance", bend = 0.7, speed = 1, length = 16, ahead = 6, section = "round" },
            { ["from.y"] = 620, ["from.z"] = -40, ["look.z"] = -41, ["from.x"] = 0 })
        lay(plain("noir", BLACK))
        add("SceneObjectNode", "boule", { mesh = "geosphere8000.mesh" })
        dbg.link("tube", "ahead.x", "boule", "position.x") dbg.link("tube", "ahead.y", "boule", "position.y") dbg.link("tube", "ahead.z", "boule", "position.z")
        add("TextureNode", "peau") dbg.set_param("peau", "texture", plain("rouge", RED)) dbg.link("boule", "entity", "peau", "entity")
        add("LightNode", "lampe", { light_type = "directional", ["direction.x"] = 0, ["direction.y"] = -1, ["direction.z"] = 0 })
        T.ready(60)
        --- Part de rouge de la case la plus rouge.
        local function red()
            local most, image = 0, dbg.image_stats()
            for i = 1, #image.thumb, 3 do most = math.max(most, image.thumb[i] - image.thumb[i + 1]) end
            return most
        end
        local function wide(size) for _, axis in ipairs({ "x", "y", "z" }) do dbg.set("boule", "scale." .. axis, size) end T.wait(4) end
        -- L'échelle qui fait affleurer la boule : on la cherche, puis on la tient pendant 64 battements.
        local low, high = 0.01, 40
        for _ = 1, 14 do
            local middle = (low * high) ^ 0.5
            wide(middle)
            if red() > 1 then high = middle else low = middle end
        end
        T.check("TUN-041 une boule trop large sort de la paroi", high < 39 and low > 0.011, low .. " à " .. high)
        wide(low * 0.9)
        local worst = 0
        dbg.replay(8)
        for _ = 1, 160 do T.wait(6) worst = math.max(worst, red()) end        -- 960 images à 30 par seconde : 64 battements
        dbg.replay()
        keep("point en avant")
        T.check("TUN-042 64 battements de virages : l'objet reste au centre du conduit", worst < 1, worst)
        clean("TUN-043")
    end },

    { "Embranchements", function()
        -- Paroi blanche, dehors noir : un trou, ou une paroi traversée, se voit en noir.
        stage({ path = "curve", bend = 1, speed = 16, fork_every = 14, length = 90, behind = 3, fork_by = "chance" })
        lay(plain("blanc", WHITE))
        local forks = 0
        for _, section in ipairs({ "round", "square", "hexagon", "corridor" }) do
            set("tube", { section = section })
            dbg.replay(0)
            T.wait(3)
            local before, worst, sides = 0, 0, { 0, 0 }
            local count = 0
            for _ = 1, 520 do
                T.wait(1)
                local forking = dbg.get("tube", "forking")
                if forking ~= 0 and before == 0 then
                    count = count + 1
                    sides[forking < 0 and 1 or 2] = sides[forking < 0 and 1 or 2] + 1
                end
                before = forking
                local image = dbg.image_stats()
                if image.busy > worst then
                    worst = image.busy
                    if worst > 0.0001 then keep("trou " .. section) end
                end
            end
            forks = forks + count
            T.check("TUN-051 " .. section .. " : ni trou ni paroi traversée", worst < 0.0001, worst .. " de l'image, " .. count .. " embranchements")
            T.check("TUN-052 " .. section .. " : les deux branches servent", sides[1] > 2 and sides[2] > 2, sides[1] .. " à gauche, " .. sides[2] .. " à droite")
        end
        T.check("TUN-053 cent embranchements passés", forks >= 100, forks)
        dbg.replay()

        -- À la main, à tour de rôle, et sur la musique.
        local function side_taken(values, feed)
            set("tube", values)
            dbg.replay(0)
            local taken, before = {}, 0
            for _ = 1, 150 do
                if feed then dbg.hear(feed, 0.7) end
                T.wait(1)
                local forking = dbg.get("tube", "forking")
                if forking ~= 0 and before == 0 then taken[#taken + 1] = forking < 0 and "g" or "d" end
                before = forking
            end
            dbg.replay()
            return table.concat(taken)
        end
        T.check("TUN-054 à la main : à gauche", side_taken({ fork_by = "hand", branch = -1 }):match("^ggg+$"), side_taken({ fork_by = "hand", branch = -1 }))
        T.check("TUN-054 à la main : à droite", side_taken({ fork_by = "hand", branch = 1 }):match("^ddd+$"), side_taken({ fork_by = "hand", branch = 1 }))
        local turns = side_taken({ fork_by = "turns" })
        T.check("TUN-055 à tour de rôle", #turns > 2 and not turns:find("gg") and not turns:find("dd"), turns)
        local low, high = side_taken({ fork_by = "music" }, 60), side_taken({ fork_by = "music" }, 7000)
        T.check("TUN-056 la musique choisit : les graves à gauche", low:match("g+$") and #low > 1, low)
        T.check("TUN-056 la musique choisit : les aigus à droite", high:match("d+$") and #high > 1, high)
        clean("TUN-057")
    end },

    { "Images", function()
        -- Un damier vu de face, sur un mur : cases carrées.
        local cells = {}
        for y = 1, 8 do cells[y] = {} for x = 1, 8 do cells[y][x] = (x + y) % 2 == 0 and WHITE or BLACK end end
        stage({ section = "square", length = 8, behind = 8 }, { ["look.x"] = 200, ["look.z"] = CENTRE })
        lay(picture("cases", cells, 16))
        local w, h = open_eye()
        keep("damier de face")
        --- Largeur moyenne d'une case, en pixels, le long d'une ligne ou d'une colonne.
        local function cell(dx, dy)
            local changes, first, last, before = 0, nil, nil, nil
            for r = -math.floor(h * 0.3), math.floor(h * 0.3) do
                local lit = light(0.52 + r * dx / w, 0.52 + r * dy / h) > 128
                if before ~= nil and lit ~= before then
                    changes = changes + 1
                    first, last = first or r, r
                end
                before = lit
            end
            return changes > 1 and (last - first) / (changes - 1) or 0
        end
        local along, up = cell(1, 0), cell(0, 1)
        T.check("TUN-061 un damier garde ses cases carrées, à 10 % près", along > 4 and math.abs(along / up - 1) < 0.1, along .. " sur " .. up)
        set("tube", { along = 0.5 })
        T.wait(4)
        T.check("TUN-062 un anneau pour deux images : cases plus courtes", cell(1, 0) < along * 0.8, cell(1, 0) .. " au lieu de " .. along)
        set("tube", { along = 0, across = 8 })
        T.wait(4)
        T.near("TUN-063 deux fois plus d'images autour : cases deux fois plus petites", cell(0, 1), up / 2, up * 0.08)

        -- Défiler, tourner.
        set("vue", { ["look.x"] = 0, ["look.z"] = 0 })
        set("tube", { across = 0, section = "round" })
        lay(picture("damier", { { WHITE, BLUE }, { RED, WHITE } }))
        for _, one in ipairs({ { "défiler", "scroll" }, { "tourner", "scroll_around" } }) do
            dbg.replay(4) T.wait(3)
            local before = dbg.image_stats()
            dbg.replay(4) T.wait(12)
            T.check("TUN-064 sans vitesse, l'image ne bouge pas (" .. one[1] .. ")", gap(dbg.image_stats(), before) < 0.5, gap(dbg.image_stats(), before))
            set("tube", { [one[2]] = 1 })
            dbg.replay(4) T.wait(3)
            before = dbg.image_stats()
            T.wait(9)
            T.check("TUN-065 " .. one[1], gap(dbg.image_stats(), before) > 2, gap(dbg.image_stats(), before))
            set("tube", { [one[2]] = 0 })
        end
        dbg.replay()

        -- Le raccord : un dégradé posé bout à bout montre une arête, que le miroir efface.
        local ramp = { {} }
        for x = 1, 64 do ramp[1][x] = { x * 4 - 1, x * 4 - 1, x * 4 - 1 } end
        set("tube", { across = 4 })
        lay(picture("rampe", ramp, 4))
        --- Le plus grand saut de clarté en faisant le tour de la paroi.
        local function edge()
            local most, before = 0, nil
            for i = 0, 720 do
                local a = math.pi * i / 360
                local now = light(0.5 + 0.35 * h / w * math.cos(a), 0.5 + 0.35 * math.sin(a))
                if before then most = math.max(most, math.abs(now - before)) end
                before = now
            end
            return most
        end
        T.wait(8) keep("raccord sans miroir")
        local seam = edge()
        set("tube", { mirror = true })
        T.wait(8) keep("raccord avec miroir")
        local none = edge()
        T.check("TUN-066 le miroir cache le raccord", seam > 120 and none < 25, "saut de " .. none .. " au lieu de " .. seam)
        set("tube", { mirror = false, across = 0 })

        -- Aucune coupure en virage : la même paroi blanche, sans rien voir du dehors.
        lay(plain("blanc", WHITE))
        set("tube", { path = "chance", bend = 1, bend_length = 16, length = 60 })
        local worst = 0
        for beat = 0, 40, 2 do
            set("tube", { speed = 4 })
            dbg.replay(beat) T.wait(3)
            worst = math.max(worst, dbg.image_stats().busy)
        end
        dbg.replay()
        T.check("TUN-067 aucune coupure en virage", worst < 0.004, worst)
        set("tube", { speed = 0, path = "curve", bend = 1, bend_length = 12 })
        lay(picture("cases", cells, 16))
        T.wait(8) keep("damier en virage")

        -- L'image aux deux couleurs choisies : du blanc et du gris deviennent la couleur des clairs et celle des sombres.
        set("tube", { path = "straight", recolor = 1, ["darks.r"] = 1, ["darks.g"] = 0, ["darks.b"] = 0, ["lights.r"] = 0, ["lights.g"] = 1, ["lights.b"] = 0 })
        for _, one in ipairs({ { "blanc", WHITE, 1, 2 }, { "gris", { 128, 128, 128 }, 2, 1 } }) do
            lay(plain(one[1], one[2]))
            T.wait(4)
            local _, r, g = light(0.1, 0.5)
            local tones = { r, g }
            T.check("TUN-070 deux couleurs : le " .. one[1], tones[one[4]] > 180 and tones[one[3]] < 110, r .. " " .. g)
        end
        set("tube", { recolor = 0 })

        -- Jusqu'à quatre images, d'un anneau à l'autre ou d'une paroi à l'autre.
        set("tube", { path = "straight", section = "square", length = 20 })
        lay(plain("rouge", RED)) lay(plain("vert", GREEN), "source_2", "image2") lay(plain("bleu", BLUE), "source_3", "image3")
        --- Avec trois images, aucune place ne reste vide : une paroi sans image serait blanche.
        for _, order in ipairs({ "rings", "walls", "chance" }) do
            set("tube", { picture_order = order })
            local image, pale = see(8), 0
            for i = 1, #image.thumb, 3 do pale = math.max(pale, math.min(image.thumb[i], image.thumb[i + 1], image.thumb[i + 2])) end
            T.check("TUN-060 trois images, " .. order .. " : aucune place vide", pale < 130, pale)
        end
        lay(plain("jaune", YELLOW), "source_4", "image4")
        local looks = {}
        for _, order in ipairs({ "rings", "walls", "chance" }) do
            set("tube", { picture_order = order })
            local image = see(8)
            keep("quatre images " .. order)
            T.check("TUN-068 quatre images, " .. order .. " : on les voit toutes", image.colors >= 4, image.colors)
            for other, before in pairs(looks) do T.check("TUN-068 " .. order .. " n'est pas " .. other, gap(image, before) > 5, gap(image, before)) end
            looks[order] = image
        end
        clean("TUN-069")
    end },

    { "Texte sur les parois", function()
        stage({ section = "square", length = 20 })
        open_eye()
        add("TextNode", "mots", { text = "AVANT", shown = "nowhere", ["color.r"] = 1, ["color.g"] = 1, ["color.b"] = 0, ["ground.r"] = 0, ["ground.g"] = 0, ["ground.b"] = 1 })
        dbg.link("mots", "texture_ready", "tube", "material_source")
        T.check("TUN-080 le mot devient une image", T.wait_until(function() return dbg.get("mots", "texture_ready") == 1 end, 200), dbg.get("mots", "texture_ready"))
        T.ready(60)
        --- Part de la paroi aux couleurs du mot, et de son fond.
        local function shares()
            T.wait(6)
            local word, ground, n = 0, 0, 0
            for x = 0.02, 0.98, 0.012 do
                for _, y in ipairs({ 0.45, 0.48, 0.51, 0.54 }) do
                    local _, r, g, b = light(x, y)
                    n = n + 1
                    if r > 100 and g > 100 and b < 90 then word = word + 1 elseif b > 100 and r < 90 then ground = ground + 1 end
                end
            end
            return word / n, ground / n
        end
        local word, ground = shares()
        keep("texte sur les parois")
        T.check("TUN-081 le mot et son fond couvrent les parois, dans leurs couleurs", word > 0.08 and ground > 0.2, word .. " et " .. ground)
        local before = see()
        set("mots", { text = "APRES" })
        T.wait(10) T.ready(60)
        T.check("TUN-082 un autre texte change les parois", gap(see(), before) > 1.5, gap(see(1), before))
        -- Une liste : un mot par battement, sur les parois aussi.
        set("mots", { words = "UN;DEUX;TROIS", beats = 1 })
        T.wait(20) T.ready(60)
        local seen = {}
        for beat = 0, 3 do dbg.replay(beat + 0.4) T.wait(4) T.ready(60) seen[beat] = see(3) end
        T.check("TUN-083 une liste de mots défile sur les parois", gap(seen[0], seen[1]) > 1 and gap(seen[1], seen[2]) > 1, gap(seen[0], seen[1]) .. " puis " .. gap(seen[1], seen[2]))
        T.check("TUN-084 le premier mot revient", gap(seen[0], seen[3]) < 0.5, gap(seen[0], seen[3]))
        dbg.replay()
        set("mots", { words = "" })
        T.wait(10)
        -- Sans fond, le dehors paraît entre les lettres.
        set("mots", { see_through = "true" })
        word, ground = shares()
        keep("texte sans fond")
        T.check("TUN-085 sans fond, il ne reste que les lettres", word > 0.05 and ground < 0.01, word .. " et " .. ground)
        -- Nulle part : rien dans la scène.
        dbg.set("tube", "enabled", 0)
        local hidden = see()
        dbg.set("mots", "enabled", 0)
        T.check("TUN-086 réglé sur nulle part, le texte n'est pas dans la scène", gap(see(), hidden) == 0, gap(see(1), hidden))
        dbg.set("mots", "enabled", 1)
        set("mots", { shown = "scene" })
        T.check("TUN-087 remis dans la scène, il s'y montre", brightest(see(12), hidden) > 20, brightest(see(1), hidden))
        dbg.set("tube", "enabled", 1)
        T.check("TUN-088 et les parois gardent son image", shares() > 0.05, shares())
        dbg.output_remove(eye)
        clean("TUN-089")
        local why = dbg.node_error("mots")
        T.check("TUN-089 le texte n'a pas d'erreur", not why or why == "", why)
    end },
    { "Cascade", function()
        local film = T.tmp("rouge_bleu.ogv")
        T.shell('"' .. dbg.ffmpeg() .. '" -y -v error -f lavfi -i color=red:s=64x48:r=25:d=3 -f lavfi -i color=blue:s=64x48:r=25:d=3 -filter_complex "[0][1]concat" -c:v libtheora -q:v 9 "' .. film .. '"')
        stage({ section = "square", length = 16, cascade = 0.5 })
        add("TheoraClipNode", "film") dbg.set_param("film", "filename", film) dbg.set_param("film", "loop", "true")
        T.wait_until(function() return not dbg.waiting() end, 6000)
        dbg.link("film", "material_ready", "tube", "material_source")
        open_eye()
        -- Du plus proche au plus lointain, le long du sol.
        local points, blue = { 0.96, 0.82, 0.72, 0.65 }, {}
        dbg.replay(0)
        for frame = 1, 330 do
            T.wait(1)
            for i, y in ipairs(points) do
                local _, r, _, b = light(0.5, y)
                if frame < 30 and r < b then break end
                if not blue[i] and b > r + 60 then blue[i] = frame end
            end
            if blue[2] and not blue[4] and not blue.kept then blue.kept = true keep("cascade") end
        end
        dbg.replay()
        local order = true
        for i = 1, #points - 1 do order = order and blue[i] and blue[i + 1] and blue[i] < blue[i + 1] end
        T.check("TUN-071 une vidéo rouge puis bleue : les anneaux changent l'un après l'autre", order,
            string.format("%s, %s, %s, %s", blue[1], blue[2], blue[3], blue[4]))
        clean("TUN-072")
        dbg.new() T.wait(6)
        os.remove(film)
    end },

    { "Dalles", function()
        local target = {}
        for y = 1, 8 do target[y] = {} for x = 1, 8 do local far = math.max(math.abs(x - 4.5), math.abs(y - 4.5)) target[y][x] = far < 1 and RED or far < 3 and WHITE or BLUE end end
        stage({ section = "square", length = 14, slabs_around = 8, slabs_along = 1, gap = 0.1 })
        lay(picture("cible", target, 8)) lay(plain("vert", GREEN), "source_2", "image2") lay(plain("jaune", YELLOW), "source_3", "image3")
        local looks = {}
        for _, kind in ipairs({ "one piece each", "whole picture", "a picture of its own" }) do
            set("tube", { slabs = kind })
            local image = see(8)
            keep("dalles " .. kind)
            for other, before in pairs(looks) do T.check("TUN-081 « " .. kind .. " » n'est pas « " .. other .. " »", gap(image, before) > 3, gap(image, before)) end
            looks[kind] = image
        end

        -- Un son grave et un son aigu n'allument pas les mêmes dalles.
        for _, notes in ipairs({ "around", "away", "chance" }) do
            set("tube", { slabs = "whole picture", slab_notes = notes, slab_sound = 1 })
            dbg.hear(0, 0)
            local silence = see(30)
            local heard = {}
            for _, hertz in ipairs({ 70, 6000 }) do
                for _ = 1, 24 do dbg.hear(hertz, 0.7) T.wait(1) end
                heard[#heard + 1] = dbg.image_stats()
                keep("notes " .. notes .. " " .. hertz)
            end
            for i, name in ipairs({ "le grave", "l'aigu" }) do T.check("TUN-082 " .. notes .. " : " .. name .. " allume des dalles", brightest(heard[i], silence) > 3, brightest(heard[i], silence)) end
            T.check("TUN-082 dalles sur leur note, " .. notes .. " : le grave et l'aigu allument ailleurs", gap(heard[1], heard[2]) > 2, gap(heard[1], heard[2]))
        end
        dbg.hear(90, 0)
        set("tube", { slab_sound = 0 })

        -- Des dalles retirées laissent voir un objet placé dehors.
        dbg.unlink("image2", "slot_0", "tube", "source_2") dbg.unlink("image3", "slot_0", "tube", "source_3")
        lay(plain("bleu", BLUE))
        set("tube", { slabs = "one piece each", section = "round" })
        add("SceneObjectNode", "dehors", { mesh = "geosphere8000.mesh", ["position.x"] = 140, ["position.z"] = 40 })
        add("TextureNode", "peau") dbg.set_param("peau", "texture", plain("rouge", RED)) dbg.link("dehors", "entity", "peau", "entity")
        T.ready(60)
        -- Le rouge en plus du bleu : la paroi n'en montre jamais. Toujours au même battement, donc les mêmes dalles.
        local function red()
            dbg.replay(8) T.frames(6)
            local sum, thumb = 0, dbg.image_stats().thumb
            for i = 1, #thumb, 3 do sum = sum + math.max(0, thumb[i] - thumb[i + 2]) end
            return sum
        end
        local shut = red()
        set("tube", { removed = 0.5 })
        local open_ = red()
        keep("dalles retirées")
        dbg.replay()
        T.check("TUN-083 des dalles retirées laissent voir dehors", shut < 5 and open_ > 100, open_ .. " au lieu de " .. shut)
        set("tube", { removed = 1 }) T.wait(6)
        T.check("TUN-084 toutes retirées, il ne reste pas de paroi", dbg.image_stats().thumb[3] < 40, dbg.image_stats().thumb[3])
        clean("TUN-085")
    end },

    { "Lumière", function()
        for _, hdr in ipairs({ true, false }) do
            local name = hdr and "rendu 3.6" or "rendu classique"
            stage({ path = "curve", bend = 0.5, material = "Matter/Polished Concrete", slabs = "one piece each", gap = 0.06 })
            dbg.hdr(hdr) T.wait(8)
            local dark = see(8)
            add("LightNode", "lampe", { light_type = "point" })
            for _, axis in ipairs({ "x", "y", "z" }) do dbg.link("tube", "ahead." .. axis, "lampe", "position." .. axis) end
            local lit = see(10)
            keep("lampe " .. name)
            T.check("TUN-091 " .. name .. " : une lampe au point en avant éclaire la paroi", gap(lit, dark) > 2, gap(lit, dark))
            set("tube", { joints = 4 })
            local lines = see(8)
            T.check("TUN-092 " .. name .. " : les joints s'allument", gap(lines, lit) > 0.5, gap(lines, lit))
            add("FogNode", "brume", { fog_type = "linear", start = 50, ["end"] = 700, ["color.r"] = 0.8, ["color.g"] = 0.3, ["color.b"] = 0.2 })
            local veiled = see(12)
            keep("brume " .. name)
            T.check("TUN-093 " .. name .. " : la brume le voile", gap(veiled, lines) > 2, gap(veiled, lines))
            dbg.delete("brume") dbg.delete("lampe") T.wait(6)
            clean("TUN-094 " .. name)
        end
        -- L'ombre : avec elle, un soleil n'entre que par les dalles retirées.
        dbg.hdr(true)
        set("tube", { joints = 0, removed = 0 })
        add("LightNode", "soleil", { light_type = "directional", ["direction.x"] = -0.7, ["direction.y"] = -0.7, ["direction.z"] = -0.2, power = 6, shadow = true })
        local through = see(12).mean
        set("tube", { shadow = true })
        local closed = see(12)
        local shut = closed.mean
        keep("ombre fermée")
        set("tube", { removed = 0.35 })
        local pierced, rays = see(12), 0
        for i = 1, #pierced.thumb do rays = math.max(rays, pierced.thumb[i] - closed.thumb[i]) end
        keep("ombre percée")
        T.check("TUN-095 l'ombre arrête le soleil", shut < through * 0.8, shut .. " au lieu de " .. through)
        T.check("TUN-096 il entre par les dalles retirées", rays > 40, rays)
        clean("TUN-097")
    end },

    { "Ajout à la main", function()
        dbg.replay()
        dbg.free_camera(false)
        dbg.performance_mode(false)     -- en spectacle, un outil attend un accord
        dbg.new()
        T.wait(4)
        local function made(name, values)
            local id = dbg.tool("build", { nodes = { { name = name, type = "TunnelNode", values = values } } })
            T.wait_until(function() return dbg.tool_reply(id) ~= nil end, 300)
            T.wait(3)
            return dbg.tool_reply(id)
        end
        dbg.assistant.settings { other_programs = true }
        dbg.editor_camera(true)
        T.wait(2)
        local reply = made("tube")
        T.check("TUN-111 il se crée d'un geste", reply and reply.ok, reply and reply.text)
        local view = dbg.view_now()
        local x, y, z = dbg.get("tube", "position.x"), dbg.get("tube", "position.y"), dbg.get("tube", "position.z")
        T.check("TUN-112 la vue est au milieu du tunnel", math.abs(x - view.x) + math.abs(y - view.y) + math.abs(z - view.z) <= 2, string.format("%g %g %g au lieu de %g %g %g", x, y, z, view.x, view.y, view.z))
        keep("ajout à la main")
        -- Parois vertes : on en voit partout, où que le tunnel en soit de sa marche.
        lay(plain("vert", GREEN))
        T.ready(60)
        local thumb, green = dbg.image_stats().thumb, 0
        for i = 1, #thumb, 3 do if thumb[i + 1] > 1.5 * math.max(thumb[i], thumb[i + 2], 2) then green = green + 1 end end
        T.check("TUN-113 la paroi couvre l'image", green >= 140, green .. " cases sur 144")
        made("other", { position = { 0, 0, 40 } })
        T.equal("TUN-114 une place demandée est gardée", dbg.get("other", "position.z"), 40.0)
        dbg.editor_camera(false)
        dbg.assistant.settings { other_programs = false }
    end },
    { "Coût", timed = true, function()
        stage({ path = "curve", bend = 0.6, speed = 2, fork_every = 32, length = 60, joints = 1, slabs = "one piece each", twist = 0.02 })
        dbg.hdr(true)
        add("TheoraClipNode", "film", { filename = "resources/pack/video/city.ogg" })
        dbg.link("film", "material_ready", "tube", "material_source")
        dbg.timeline_paused(false)
        T.ready(120)
        local function card()
            T.wait(40)
            dbg.perf_clear()
            T.wait(150)
            local r = dbg.perf_report()
            return r.gpu.median, r.cpu.median
        end
        local with, calc = card()
        dbg.set("tube", "enabled", 0)
        local without, idle = card()
        T.timed("TUN-101 le tunnel coûte 2 ms au plus à la carte", with - without <= 2.0, string.format("%.2f ms, calcul %.2f ms", with - without, calc - idle))
        dbg.timeline_paused(true)
    end },
})
