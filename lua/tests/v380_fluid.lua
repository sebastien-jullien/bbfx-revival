-- v380_fluid.lua — le fluide : calcul, jets, fonte, film, obstacle, sorties (OBJ-380-201 à 216).
-- BBFX_SHOTS : dossier où garder une capture de chaque état, à regarder.

local T = require "tests.harness"

local shots = os.getenv("BBFX_SHOTS")

local function keep(name)
    if shots then
        dbg.screenshot(shots .. "/fluide_" .. name:gsub("[ /:,']", "_") .. ".png")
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
    local why = dbg.node_error("fluid")
    return T.check(id .. " sans erreur", not why or why == "", why)
end

--- Une image dessinée case par case : `at(x, y)` rend { rouge, vert, bleu }, la première ligne en haut.
local made = {}
local function picture(name, wide, high, at)
    if made[name] then return made[name] end
    local rows = {}
    for y = high - 1, 0, -1 do
        local row = {}
        for x = 0, wide - 1 do local c = at(x, y) row[#row + 1] = string.char(c[3], c[2], c[1]) end
        rows[#rows + 1] = table.concat(row) .. ("\0"):rep(-wide * 3 % 4)
    end
    local pixels = table.concat(rows)
    local path = T.tmp("fluide_" .. name .. ".bmp")
    local f = assert(io.open(path, "wb"))
    f:write("BM" .. string.pack("<I4I2I2I4I4i4i4I2I2I4I4i4i4I4I4", 54 + #pixels, 0, 0, 54, 40, wide, high, 1, 24, 0, #pixels, 0, 0, 0, 0) .. pixels)
    f:close()
    made[name] = bbfx.images.load(path).getTextureName()
    return made[name]
end

--- Relie une image fixe à une entrée du fluide.
local function lay(name, port)
    add("MultiTextureBankNode", "bank_" .. port, { presets = name, slot_count = 1 })
    dbg.link("bank_" .. port, "slot_0", "fluid", port)
    T.wait(4)
    T.ready(60)
end

--- Une feuille blanche, un fluide au repos, montré plein écran.
local bare
local function sheet(values, screen)
    dbg.new()
    T.wait(4)
    dbg.performance_mode(true)
    add("FluidNode", "fluid", { fade = 0, stir = 0, swirl = 0.35, color = "0,0,0", second = "0,0,0", paper = "1,1,1" })
    set("fluid", values)
    if screen ~= false then
        add("FullscreenOverlayNode", "screen")
        dbg.link("fluid", "texture_ready", "screen", "material_source")
        T.wait(3)
        bare = dbg.image_stats().thumb
    end
end

local function open(jet, frames, level)
    dbg.set("fluid", "jet_" .. jet, level or 1)
    T.frames(frames)
    dbg.set("fluid", "jet_" .. jet, 0)
end

--- L'image réduite, en points plus sombres que la feuille vide, retenue par `sheet` : 0 = la feuille.
local function darks()
    local thumb, out = dbg.image_stats().thumb, {}
    for i = 0, 143 do out[i] = (bare[i * 3 + 1] + bare[i * 3 + 2] + bare[i * 3 + 3] - thumb[i * 3 + 1] - thumb[i * 3 + 2] - thumb[i * 3 + 3]) / 3 end
    return out
end

--- Où est l'encre : centre (de -1 à 1, y vers le haut) et part de l'image foncée, d'après l'image réduite.
local function where()
    local thumb, cells = dbg.image_stats().thumb, darks()
    local sum, x, y, most = 0, 0, 0, 0
    for row = 0, 8 do
        for column = 0, 15 do
            local dark = cells[row * 16 + column]
            if dark < 6 then dark = 0 end
            sum, x, y = sum + dark, x + dark * ((column + 0.5) / 8 - 1), y + dark * (1 - (row + 0.5) / 4.5)
            most = math.max(most, dark)
        end
    end
    return { x = sum > 0 and x / sum or 0, y = sum > 0 and y / sum or 0, dark = sum / 144, most = most, thumb = thumb }
end

local function apart(a, b)
    local sum = 0
    for i = 1, #a do sum = sum + math.abs(a[i] - b[i]) end
    return sum / #a
end

local function farthest(a, b)
    local most = 0
    for i = 1, #a do most = math.max(most, math.abs(a[i] - b[i])) end
    return most
end

return T.parts({
    { "Encre", function()
        sheet()
        dbg.replay(0)
        T.frames(6)
        T.check("FLU-001 la feuille est blanche", dbg.image_stats().mean > 220, dbg.image_stats().mean)
        open(1, 8)
        T.frames(4)
        local first, dropped = where(), dbg.get("fluid", "ink")
        T.check("FLU-002 un jet pose de l'encre", dropped > 0 and first.dark > 0.5, dropped .. ", " .. first.dark)
        T.check("FLU-003 le fluide bouge", dbg.get("fluid", "movement") > 0.005, dbg.get("fluid", "movement"))
        keep("goutte au début")
        local most, least = dropped, dropped
        for _ = 1, 10 do
            T.frames(60)
            most, least = math.max(most, dbg.get("fluid", "ink")), math.min(least, dbg.get("fluid", "ink"))
        end
        local last = where()
        keep("goutte dix secondes après")
        T.check("FLU-004 dix secondes après, autant d'encre à 1 % près", most <= dropped * 1.01 and least >= dropped * 0.99, string.format("%.5f, de %.5f à %.5f", dropped, least, most))
        T.check("FLU-005 la goutte s'est étalée", last.most < first.most * 0.98 or last.dark > first.dark * 1.1, last.most .. " au lieu de " .. first.most)
        T.check("FLU-006 et déplacée", apart(first.thumb, last.thumb) > 1, apart(first.thumb, last.thumb))
        dbg.replay()
        clean("FLU-007")
    end },

    { "Réglages", function()
        sheet({ fineness = 512 })
        --- La même goutte, avec ce réglage : image et quantité d'encre deux secondes après.
        local function drop(values)
            local before = {}
            for key in pairs(values) do before[key] = dbg.has_input("fluid", key) and dbg.get("fluid", key) or dbg.get_param("fluid", key) end
            set("fluid", values)
            dbg.replay(0)
            T.frames(2)
            open(1, 8) open(2, 8)
            T.frames(44)
            local seen = where()
            seen.ink, seen.movement = dbg.get("fluid", "ink"), dbg.get("fluid", "movement")
            set("fluid", before)
            return seen
        end
        local plain = drop({})
        local again = drop({})
        T.check("FLU-011 la même goutte rend la même image", farthest(plain.thumb, again.thumb) <= 1, farthest(plain.thumb, again.thumb))
        for _, one in ipairs({ { "l'épaisseur", { thickness = 0.8 } }, { "les tourbillons", { swirl = 2 } }, { "les courants lents", { stir = 3 } }, { "l'effacement", { fade = 1.5 } },
            { "la montée", { rise = 1.5 } }, { "la chute", { rise = -1.5 } }, { "la largeur", { width = 0.12 } }, { "la force", { force = 3 } }, { "la quantité", { amount = 3 } },
            { "l'écart des jets", { spread = 0.3 } }, { "la direction", { direction = 60 } }, { "la place", { x = 0.5, y = 0.4 } }, { "la finesse", { fineness = 1536 } } }) do
            local seen = drop(one[2])
            T.check("FLU-012 change l'image : " .. one[1], apart(plain.thumb, seen.thumb) > 0.4, apart(plain.thumb, seen.thumb))
        end
        local thick, up, down, faded = drop({ thickness = 1 }), drop({ rise = 1.5 }), drop({ rise = -1.5 }), drop({ fade = 1.5 })
        T.check("FLU-013 épais, il ralentit", thick.movement < plain.movement * 0.7, thick.movement .. " au lieu de " .. plain.movement)
        T.check("FLU-014 l'encre monte ou tombe", up.y > plain.y + 0.1 and down.y < plain.y - 0.1, string.format("%.2f, %.2f, %.2f", up.y, plain.y, down.y))
        T.check("FLU-015 elle s'efface", faded.ink < plain.ink * 0.4, faded.ink .. " au lieu de " .. plain.ink)
        dbg.replay(0)
        open(1, 8)
        T.wait(20)
        open(1, 1, 0)
        dbg.set("fluid", "wipe", 1)
        T.frames(16)
        dbg.set("fluid", "wipe", 0)
        T.frames(3)
        T.check("FLU-016 une feuille neuve d'un geste", dbg.get("fluid", "ink") < plain.ink * 0.05, dbg.get("fluid", "ink"))
        dbg.replay()
        clean("FLU-017")
    end },

    { "Bords", function()
        -- Un jet vers la droite, contre le bord.
        sheet({ fineness = 512, arrangement = "point", x = 0.6, direction = 90, force = 3, width = 0.06 })
        local seen = {}
        for _, borders in ipairs({ "closed", "open", "endless" }) do
            set("fluid", { borders = borders })
            dbg.replay(0)
            T.frames(2)
            open(1, 20)
            T.frames(2)                 -- la quantité est relue une image plus tard
            local poured = dbg.get("fluid", "ink")
            T.wait(40)
            seen[borders] = where()
            seen[borders].kept = dbg.get("fluid", "ink") / math.max(poured, 1e-6)
            local cells, left = darks(), 0
            for row = 0, 8 do for column = 0, 6 do left = left + cells[row * 16 + column] end end
            seen[borders].left = left / 63
            keep("bords " .. borders)
        end
        T.near("FLU-021 fermés : toute l'encre reste", seen.closed.kept, 1, 0.05)
        T.check("FLU-022 fermés : rien à gauche", seen.closed.left < 3, seen.closed.left)
        T.check("FLU-023 ouverts : l'encre sort", seen.open.kept < 0.8, seen.open.kept)
        T.check("FLU-024 sans fin : elle revient par la gauche", seen.endless.left > seen.closed.left + 5, seen.endless.left)
        T.near("FLU-025 sans fin : toute l'encre reste", seen.endless.kept, 1, 0.05)
        dbg.replay()
        clean("FLU-026")
    end },

    { "Cadence", function()
        sheet({ fineness = 512 })
        local function at(fps)
            dbg.replay(0, fps)
            T.frames(1)
            dbg.set("fluid", "jet_1", 1)
            T.frames(fps // 5)
            dbg.set("fluid", "jet_1", 0)
            dbg.set("fluid", "jet_2", 1)
            T.frames(fps // 5)
            dbg.set("fluid", "jet_2", 0)
            T.frames(fps * 2)
            return dbg.image_stats()
        end
        local thirty, sixty, fast = at(30), at(60), at(144)
        T.check("FLU-031 30 et 60 images par seconde : même clarté", math.abs(thirty.mean - sixty.mean) <= 1, thirty.mean .. " et " .. sixty.mean)
        T.check("FLU-032 144 aussi", math.abs(fast.mean - sixty.mean) <= 1, fast.mean .. " et " .. sixty.mean)
        T.check("FLU-033 et la même image", apart(thirty.thumb, sixty.thumb) <= 2 and apart(fast.thumb, sixty.thumb) <= 2, apart(thirty.thumb, sixty.thumb) .. " et " .. apart(fast.thumb, sixty.thumb))
        dbg.replay()

        -- Deux exports de la même partie : mêmes fichiers.
        add("LFONode", "wave", { frequency = 0.5 })
        dbg.link("wave", "out", "fluid", "jet_1")
        T.wait(3)
        local function film(which)
            local target = dbg.user_folder("exports") .. "/fluide_" .. which .. "_" .. os.time()
            dbg.export_part { target = target, width = 320, height = 180, fps = 30, from = 12, to = 16 }
            T.wait_until(function() return not dbg.exporting() end, 6000)
            T.equal("FLU-034 l'export se termine sans faute", dbg.export_error(), "")
            return target
        end
        local first, second = film("a"), film("b")
        local same, all = 0, 0
        for i = 0, 200 do
            local function read(folder)
                for _, name in ipairs({ "frame_%05d.png", "frame_%06d.png", "%05d.png", "%06d.png", "bbfx_%05d.png", "bbfx_%06d.png" }) do
                    local f = io.open(folder .. "/" .. name:format(i), "rb")
                    if f then local text = f:read("a") f:close() return text end
                end
            end
            local a, b = read(first), read(second)
            if a then all = all + 1 if a == b then same = same + 1 end end
        end
        T.check("FLU-035 deux exports donnent les mêmes fichiers", all >= 50 and same == all, same .. " sur " .. all)
        clean("FLU-036")
    end },

    { "Aspects", function()
        sheet({ color = "0.05,0.25,0.75", second = "0.9,0.15,0.3", width = 0.12, amount = 2 })
        local seen = {}
        for _, look in ipairs({ "ink", "smoke", "paint", "oil" }) do
            set("fluid", { look = look, see_through = "false" })
            dbg.replay(0)
            for i = 1, 6 do open((i - 1) % 4 + 1, 5) T.frames(8) end
            seen[look] = dbg.image_stats()
            keep("aspect " .. look)
        end
        T.check("FLU-041 l'encre se pose sur un fond blanc", seen.ink.thumb[1] > 215 and seen.ink.mean > 120, seen.ink.thumb[1])
        T.check("FLU-042 la fumée sur du noir", seen.smoke.mean < 90 and seen.smoke.colors > 8, seen.smoke.mean)
        T.check("FLU-043 la peinture sur la feuille", seen.paint.thumb[1] > 200, seen.paint.thumb[1])
        T.check("FLU-044 l'huile sur du noir", seen.oil.mean < 120 and seen.oil.colors > 8, seen.oil.mean .. ", " .. seen.oil.colors)
        for _, pair in ipairs({ { "ink", "paint" }, { "smoke", "oil" }, { "ink", "smoke" } }) do
            T.check("FLU-045 " .. pair[1] .. " et " .. pair[2] .. " ne se ressemblent pas", apart(seen[pair[1]].thumb, seen[pair[2]].thumb) > 8, apart(seen[pair[1]].thumb, seen[pair[2]].thumb))
        end
        set("fluid", { look = "smoke", see_through = "true" })
        T.wait(4)
        T.check("FLU-046 sans fond, on voit derrière", dbg.image_stats().busy > 0.05)
        dbg.replay()
        clean("FLU-047")
    end },

    { "Extrêmes", function()
        sheet({ fineness = 512, color = "0.05,0.25,0.75", second = "0.9,0.15,0.3" })
        dbg.replay(0)
        set("fluid", { force = 4, amount = 4, swirl = 2, stir = 4, rise = 2, thickness = 0, width = 0.4 })
        for i = 1, 8 do dbg.set("fluid", "jet_" .. i, 1) end
        local worst = 0
        for i = 1, 90 do                       -- quarante-cinq secondes de fluide, puis quinze de valeurs impossibles
            T.frames(30)
            dbg.set("fluid", "x", math.sin(i * 2.1)) dbg.set("fluid", "y", math.cos(i * 1.7))
            worst = math.max(worst, dbg.get("fluid", "ink"))
        end
        keep("extrêmes")
        T.check("FLU-051 poussé à fond, l'encre reste bornée", worst <= 1 and worst > 0, worst)
        for _, bad in ipairs({ 0 / 0, math.huge, -math.huge, 1e30 }) do
            for _, port in ipairs({ "x", "y", "force", "amount", "swirl", "rise", "stir", "width", "jet_1", "melt", "fade", "thickness", "spread", "direction" }) do dbg.set("fluid", port, bad) end
            T.frames(225)
        end
        for port, value in pairs({ x = 0, y = 0, force = 1, amount = 1, swirl = 0.35, rise = 0, stir = 0, width = 0.05, jet_1 = 0, melt = 0, fade = 0, thickness = 0.05, spread = 0.75, direction = 0 }) do dbg.set("fluid", port, value) end
        for i = 2, 8 do dbg.set("fluid", "jet_" .. i, 0) end
        dbg.set("fluid", "wipe", 1) T.frames(30) dbg.set("fluid", "wipe", 0)
        T.frames(10)
        local blank = dbg.image_stats().mean
        T.check("FLU-052 après des valeurs impossibles, la feuille redevient blanche", blank > 220, blank)
        open(1, 8)
        T.frames(4)
        T.check("FLU-053 et le fluide vit encore", dbg.get("fluid", "ink") > 0 and dbg.image_stats().mean < blank - 0.3, dbg.get("fluid", "ink"))
        dbg.replay()
        clean("FLU-054")
    end },

    { "Jets", function()
        sheet({ fineness = 512, second = "1,0,0", jet_colors = "own", width = 0.08, force = 0.5 })
        -- Chaque jet a sa couleur : on lit celle qu'il laisse.
        local wanted = { "1,0,0", "0,1,0", "0,0,1", "1,1,0", "1,0,1", "0,1,1", "1,0.5,0", "0.5,0,1" }
        for i = 1, 8 do dbg.set_param("fluid", "jet_" .. i .. "_color", wanted[i]) end
        local good = {}
        for i = 1, 8 do
            dbg.replay(0)
            T.frames(2)
            open(i, 14)
            T.frames(3)
            local thumb, strongest, best = dbg.image_stats().thumb, 0, nil
            for c = 0, 143 do
                local r, g, b = thumb[c * 3 + 1], thumb[c * 3 + 2], thumb[c * 3 + 3]
                local full = math.max(r, g, b) - math.min(r, g, b)
                if full > strongest then strongest, best = full, { r, g, b } end
            end
            local tone = {}
            for part in wanted[i]:gmatch("[^,]+") do tone[#tone + 1] = tonumber(part) end
            if best then
                local high, low = 0, 255
                for c = 1, 3 do if tone[c] == 1 then high = math.max(high, best[c]) elseif tone[c] == 0 then low = math.min(low, best[c]) end end
                good[i] = strongest > 15 and high > low + 10
            end
        end
        local count = 0
        for i = 1, 8 do if good[i] then count = count + 1 end end
        T.equal("FLU-061 huit jets, huit couleurs", count, 8)

        -- Les grosses caisses d'un morceau ouvrent un jet.
        dbg.replay()
        dbg.set("fluid", "wipe", 1) T.wait(30) dbg.set("fluid", "wipe", 0) T.wait(5)
        dbg.music_load("resources/pack/music/ignition.ogg") T.wait(2) dbg.music_wait()
        add("MusicNode", "music")
        dbg.link("music", "kick", "fluid", "jet_1")
        T.wait(5)
        local quiet = dbg.get("fluid", "ink")
        dbg.replay(96)
        T.frames(60)
        T.check("FLU-062 la grosse caisse ouvre un jet", dbg.get("fluid", "ink") > quiet + 0.0005, dbg.get("fluid", "ink") .. " au lieu de " .. quiet)

        -- Un jet suit une manette : le doigt va à droite, l'encre aussi.
        set("fluid", { arrangement = "point", jet_colors = "two colors", color = "0,0,0" })
        dbg.unlink("music", "kick", "fluid", "jet_1")
        local function drag(sign)
            dbg.set("fluid", "x", -0.6 * sign)
            dbg.set("fluid", "wipe", 1) T.wait(30) dbg.set("fluid", "wipe", 0)
            dbg.set("fluid", "jet_1", 1)
            for i = 0, 40 do dbg.set("fluid", "x", sign * (-0.6 + 1.2 * i / 40)) T.frames(1) end
            dbg.set("fluid", "jet_1", 0)
            T.frames(3)
            return where()
        end
        local right, left = drag(1), drag(-1)
        T.check("FLU-063 un jet suit la main", right.dark > 0.5 and left.dark > 0.5 and right.x > left.x, right.x .. " et " .. left.x)
        for _, arrangement in ipairs({ "ring", "point", "row", "chance" }) do
            set("fluid", { arrangement = arrangement, x = 0, jet_colors = "rainbow", color = "0.1,0.3,0.9" })
            dbg.replay(0)
            T.frames(2)
            for i = 1, 8 do dbg.set("fluid", "jet_" .. i, 1) end
            T.frames(12)
            for i = 1, 8 do dbg.set("fluid", "jet_" .. i, 0) end
            T.frames(4)
            keep("jets " .. arrangement)
            T.check("FLU-064 huit jets rangés : " .. arrangement, dbg.image_stats().busy > 0.05, dbg.image_stats().busy)
        end
        dbg.replay()
        clean("FLU-065")
    end },

    { "Fonte", function()
        sheet({ words_size = 0.8, stir = 2.5, fineness = 1024 })
        set("fluid", { words = "BBFX" })
        dbg.replay(0)
        T.wait(40)
        local whole = where()
        keep("mot entier")
        T.check("FLU-071 le mot se lit", whole.dark > 10 and whole.most > 90, whole.dark .. ", " .. whole.most)
        dbg.set("fluid", "melt", 1)
        T.wait(120)
        local molten = where()
        keep("mot fondu")
        T.check("FLU-072 il se dissout", apart(whole.thumb, molten.thumb) > 12, apart(whole.thumb, molten.thumb))
        for i = 20, 0, -1 do dbg.set("fluid", "melt", i / 20) T.frames(2) end
        T.wait(40)
        local back = where()
        keep("mot reformé")
        T.check("FLU-073 et se reforme, lisible", apart(whole.thumb, back.thumb) < 4, apart(whole.thumb, back.thumb))

        -- Une image en couleurs : à 0, elle est entière.
        dbg.set_param("fluid", "words", "")
        local four = picture("quatre", 160, 90, function(x, y) return x < 80 and (y < 45 and { 255, 0, 0 } or { 0, 0, 255 }) or (y < 45 and { 0, 200, 0 } or { 250, 220, 0 }) end)
        lay(four, "material_source")
        T.wait(60)
        local thumb = dbg.image_stats().thumb
        local function at(column, row) local i = (row * 16 + column) * 3 return thumb[i + 1], thumb[i + 2], thumb[i + 3] end
        local r1, _, b1 = at(3, 2) local r2, _, b2 = at(3, 6) local _, g3, b3 = at(12, 2)
        keep("image entière")
        T.check("FLU-074 l'image reliée garde ses couleurs, le haut en haut", r1 > b1 + 80 and b2 > r2 + 80 and g3 > b3 + 60, string.format("%d %d, %d %d, %d %d", r1, b1, r2, b2, g3, b3))
        dbg.set("fluid", "melt", 1)
        T.wait(90)
        keep("image fondue")
        T.check("FLU-075 et elle fond", apart(thumb, dbg.image_stats().thumb) > 8, apart(thumb, dbg.image_stats().thumb))
        set("fluid", { font = "absente.ttf", words = "A", melt = 0 })
        T.wait(8)
        T.check("FLU-076 une police introuvable se dit sur le nœud", (dbg.node_error("fluid") or ""):find("absente.ttf", 1, true) ~= nil, dbg.node_error("fluid"))
        set("fluid", { font = "Anton-Regular.ttf" }); T.wait(4)
        clean("FLU-076 remplacée,")
        dbg.replay()
    end },

    { "Film", function()
        -- Une forme claire va à droite, puis à gauche ; une encre posée au milieu doit la suivre.
        sheet({ fineness = 512, push = 2.5 })
        local steps = 24
        local frames = {}
        for i = 0, steps - 1 do
            local from = 10 + i * 5
            frames[i] = picture("passage_" .. i, 160, 90, function(x) return x >= from and x < from + 30 and { 255, 255, 255 } or { 0, 0, 0 } end)
        end
        lay(frames[0], "push_source")
        local function pass(sign)
            dbg.set_param("bank_push_source", "presets", frames[sign > 0 and 0 or steps - 1])
            T.wait(10)
            dbg.replay(0)
            T.frames(2)
            set("fluid", { arrangement = "point", width = 0.12, force = 0, x = 0 })
            open(1, 8)
            T.frames(2)
            local before = where()
            for i = 0, steps - 1 do
                dbg.set_param("bank_push_source", "presets", frames[sign > 0 and i or steps - 1 - i])
                T.frames(1)
            end
            T.frames(6)
            local after = where()
            keep(sign > 0 and "film vers la droite" or "film vers la gauche")
            return after.x - before.x
        end
        local right, left = pass(1), pass(-1)
        T.check("FLU-081 ce qui va à droite entraîne l'encre à droite", right > 0.03, right)
        T.check("FLU-082 et à gauche, à gauche", left < -0.03, left)
        dbg.replay()
        clean("FLU-083")
    end },

    { "Obstacle", function()
        -- Un mur blanc au milieu : l'encre qui vient de la gauche ne passe pas au travers.
        sheet({ fineness = 512, arrangement = "point", x = -0.7, direction = 90, force = 2.5, width = 0.08, borders = "open" })
        local block = picture("bloc", 160, 90, function(x, y) return x >= 70 and x < 90 and y >= 33 and y < 57 and { 255, 255, 255 } or { 0, 0, 0 } end)
        local function flow()
            dbg.replay(0)
            T.frames(2)
            dbg.set("fluid", "jet_1", 1)
            local most, far = 0, 0
            for i = 1, 40 do
                T.frames(4)
                local cells, inside, beyond = darks(), 0, 0
                for column = 7, 8 do inside = inside + cells[4 * 16 + column] / 2 end
                for row = 0, 8 do for column = 9, 15 do beyond = beyond + cells[row * 16 + column] / 63 end end
                most, far = math.max(most, inside), math.max(far, beyond)
            end
            dbg.set("fluid", "jet_1", 0)
            return most, far
        end
        local free = flow()
        lay(block, "obstacle_source")
        local inside, beyond = flow()
        keep("obstacle")
        T.check("FLU-091 sans obstacle, l'encre passe par le milieu", free > 20, free)
        T.check("FLU-092 avec, elle n'y entre pas", inside < 6, inside)
        T.check("FLU-093 elle passe à côté", beyond > 2, beyond)
        dbg.unlink("bank_obstacle_source", "slot_0", "fluid", "obstacle_source")
        set("fluid", { words = "I", words_as = "obstacle", words_size = 0.6 })
        inside = flow()
        keep("obstacle écrit")
        T.check("FLU-094 un mot arrête aussi l'encre", inside < free * 0.7, inside .. " au lieu de " .. free)
        dbg.replay()
        clean("FLU-095")
    end },

    { "Partout", function()
        -- Le résultat, relié à tout ce qui accepte une image.
        sheet({ look = "smoke", color = "1,0.3,0.1", second = "0.2,0.5,1", fineness = 512, stir = 1 }, false)
        dbg.replay(0)
        for i = 1, 6 do dbg.set("fluid", "jet_" .. i, 1) end
        T.wait(40)
        -- Une feuille vidée puis remplie : ce qui change sur l'objet vient du fluide.
        local function shown(id, make, unmake)
            make()
            T.wait(10)
            T.ready(60)
            T.wait(6)
            local after = dbg.image_stats()
            keep("sur " .. id)
            dbg.set("fluid", "wipe", 1) dbg.set("fluid", "amount", 0) T.wait(40)
            local empty = dbg.image_stats()
            T.check("FLU-101 visible sur : " .. id, apart(empty.thumb, after.thumb) > 0.3, apart(empty.thumb, after.thumb))
            dbg.set("fluid", "wipe", 0) dbg.set("fluid", "amount", 1) T.wait(40)
            unmake()
            T.wait(6)
        end
        local function gone(...) for _, name in ipairs({ ... }) do dbg.delete(name) end end
        shown("un écran entier", function() add("FullscreenOverlayNode", "screen") dbg.link("fluid", "texture_ready", "screen", "material_source") end, function() gone("screen") end)
        shown("un modèle", function() add("SceneObjectNode", "ball") add("MaterialBridgeNode", "bridge") dbg.link("ball", "entity", "bridge", "entity") dbg.link("fluid", "texture_ready", "bridge", "material_source") end, function() gone("bridge", "ball") end)
        shown("un essaim", function() add("SwarmNode", "swarm") dbg.link("fluid", "texture_ready", "swarm", "material_source") end, function() gone("swarm") end)
        shown("un texte", function() add("TextNode", "text") dbg.link("fluid", "texture_ready", "text", "material_source") end, function() gone("text") end)
        shown("un tunnel", function() add("TunnelNode", "tube", { size = 400, ring = 200, screen = 1.5 }) dbg.link("fluid", "texture_ready", "tube", "material_source") end, function() gone("tube") end)
        shown("un monde", function() add("WorldNode", "arches", { ["position.z"] = 200, screen = 1.5 }) dbg.link("fluid", "texture_ready", "arches", "material_source") end, function() gone("arches") end)
        dbg.replay()
        clean("FLU-102")
    end },

    { "Particules", function()
        -- Un jet monte au milieu : les grains portés par le courant montent, les autres restent.
        sheet({ arrangement = "point", force = 2.5, width = 0.15, fineness = 512 }, false)
        dbg.free_camera(true)
        add("GpuParticleNode", "grains", { count = 20000, birth = "box", birth_size = 60, life = 0, speed = 0, flow = 0, drag = 1, grain = 0.6, current = 1, current_size = 80 })
        local function height()
            local thumb, sum, y = dbg.image_stats().thumb, 0, 0
            for row = 0, 8 do for column = 0, 15 do
                local i = (row * 16 + column) * 3
                local light = (thumb[i + 1] + thumb[i + 2] + thumb[i + 3]) / 3
                sum, y = sum + light, y + light * (4 - row)
            end end
            return sum > 0 and y / sum or 0
        end
        local function carried()
            dbg.replay(0)
            T.frames(4)
            local before = height()
            open(1, 40)
            keep("grains portés")
            return height() - before
        end
        local alone = carried()
        dbg.link("fluid", "texture_ready", "grains", "current_source")
        T.wait(3)
        local with = carried()
        T.check("FLU-111 sans lien, les grains restent", math.abs(alone) < 0.1, alone)
        T.check("FLU-112 reliés, ils suivent le courant", with > 0.25, with)
        dbg.replay()
        clean("FLU-113")
    end },

    { "Mosaïque", function()
        -- Une image qui rougit vers la droite et verdit vers le bas, un morceau par copie : d'une copie à l'autre, elle ne revient jamais en arrière.
        local ramp = picture("rampe", 160, 90, function(x, y) return { 30 + x * 225 // 160, 30 + y * 225 // 90, 0 } end)
        for _, mesh in ipairs({ "cube.mesh", "cube_1m.mesh", "brick.mesh", "curved_screen.mesh" }) do
            dbg.new()
            T.wait(4)
            dbg.performance_mode(true)
            dbg.picture_size("720p")
            dbg.free_camera(true)
            add("SwarmNode", "wall", { mesh = mesh, layout = "wall", count = 8, columns = 4, size = 150, copy_size = 48, picture_place = "the swarm", material = "Matter/Matte Black", screen = 1 })
            if mesh == "curved_screen.mesh" then dbg.set("wall", "copy_turn.x", -90) else dbg.set("wall", "copy_height", 1) end      -- à plat : seule la face avant se voit
            add("MultiTextureBankNode", "bank", { presets = ramp, slot_count = 1 })
            dbg.link("bank", "slot_0", "wall", "material_source")
            T.wait(8)
            T.ready(60)
            local thumb, back = dbg.image_stats().thumb, 0
            -- La part de rouge ne dépend pas du noir autour des copies : elle grandit vers la droite et baisse vers le bas.
            local function share(column, row)
                if column < 0 or row < 0 then return nil end
                local i = (row * 16 + column) * 3
                return thumb[i + 1] + thumb[i + 2] > 40 and thumb[i + 1] / (thumb[i + 1] + thumb[i + 2]) or nil
            end
            for row = 0, 8 do for column = 0, 15 do
                local here, left, above = share(column, row), share(column - 1, row), share(column, row - 1)
                if here and left then back = math.max(back, left - here) end
                if here and above then back = math.max(back, here - above) end
            end end
            keep("mosaïque " .. mesh)
            T.check("FLU-131 " .. mesh .. " : l'image continue d'une copie à l'autre", back < 0.05, string.format("%.3f", back))
        end
    end },

    { "Coût", timed = true, function()
        sheet({ color = "0.05,0.25,0.75", second = "0.9,0.15,0.3" })
        dbg.hdr(true)
        add("LFONode", "wave", { frequency = 1 })
        dbg.link("wave", "out", "fluid", "jet_1")
        dbg.link("wave", "out", "fluid", "jet_2")
        dbg.timeline_paused(false)
        local function card()
            T.wait(40)
            dbg.perf_clear()
            T.wait(150)
            local r = dbg.perf_report()
            return r.gpu.median, r.cpu.median
        end
        local with, calc = card()
        dbg.set("fluid", "enabled", 0)
        local without, idle = card()
        T.timed("FLU-121 le fluide coûte 3 ms au plus à la carte", with - without <= 3.0, string.format("%.2f ms, calcul %.2f ms", with - without, calc - idle))
        dbg.timeline_paused(true)
    end },
})
