-- v380_graphic.lua — les formes à plat : couleurs exactes, lumière générale, formes, croisements, palettes, mots
local T = require 'tests.harness'

local function set(name, values)
    for key, value in pairs(values or {}) do
        if type(value) == "number" and dbg.has_input(name, key) then dbg.set(name, key, value) else dbg.set_param(name, key, tostring(value)) end
    end
end
local function add(kind, name, values)
    dbg.create(kind, name)
    T.wait_until(function() return T.exists(name) end, 100)
    set(name, values)
end
local function color(name, port, c) for i, part in ipairs { ".r", ".g", ".b" } do dbg.set(name, port .. part, c[i]) end end
local function stage(values, hdr)
    dbg.replay()
    dbg.new()
    T.wait(8)
    dbg.hdr(hdr ~= false)
    dbg.performance_mode(true)
    dbg.tempo(120)
    dbg.reset_look()
    dbg.look("exact", 1)
    add("GraphicNode", "flat", values)
    T.wait(8)
end
local function see(wait) T.wait(wait or 6) return dbg.image_stats() end
local function gap(a, b)
    local sum = 0
    for i = 1, #a.thumb do sum = sum + math.abs(a.thumb[i] - b.thumb[i]) end
    return sum / #a.thumb
end
local function keep(name)
    local folder = os.getenv("BBFX_SHOTS")
    if folder then dbg.screenshot(folder .. "/plat_" .. name:gsub("[ :]", "_") .. ".png") T.wait(2) end
end
local function why(name) return dbg.node_error(name or "flat") or "" end
local function clean(id)
    T.check(id .. " sans erreur", why() == "" and (dbg.frame_errors and #dbg.frame_errors() or 0) == 0, why())
end
--- La couleur d'un point de l'image : x et y de 0 à 1, depuis le haut à gauche.
local function at(x, y, file) local list, w, h = dbg.pixels({ { x, y } }, file) local c = list[1] return c, w, h end
local function near(c, r, g, b, off) off = off or 1 return math.abs(c[1] - r) <= off and math.abs(c[2] - g) <= off and math.abs(c[3] - b) <= off end
local function told(c) return string.format("%d %d %d", c[1], c[2], c[3]) end
--- Une rangée entière de points, à cette hauteur.
local function row(y)
    local _, w, h = dbg.pixels { { 0, 0 } }
    local places = {}
    for i = 1, w do places[i] = { (i - 0.5) / w, y } end
    return dbg.pixels(places), w, h
end

local SHAPES = { "disc", "ring", "stripes", "checks", "dots", "triangles", "rays", "grid" }
local PALETTES = { "paper", "poster", "print", "peach", "chess", "signal", "cobalt", "scarlet" }

return T.parts {
    { "Couleurs", function()
        -- Un disque plus grand que l'image : une seule couleur partout.
        stage { shape = "disc", size = 4 }
        for _, c in ipairs { { 255, 255, 255 }, { 0, 0, 0 }, { 230, 20, 26 }, { 10, 41, 168 }, { 255, 214, 0 }, { 128, 128, 128 }, { 3, 5, 9 }, { 0, 153, 217 } } do
            color("flat", "color", { c[1] / 255, c[2] / 255, c[3] / 255 })
            T.wait(4)
            local worst, list = 0, dbg.pixels { { 0.5, 0.5 }, { 0.02, 0.03 }, { 0.98, 0.03 }, { 0.02, 0.97 }, { 0.98, 0.97 }, { 0.3, 0.6 } }
            for _, p in ipairs(list) do for i = 1, 3 do worst = math.max(worst, math.abs(p[i] - c[i])) end end
            T.check("PLT-001 " .. table.concat(c, " ") .. " à l'écran, à 1 près, jusque dans les coins", worst <= 1, told(list[1]) .. ", écart " .. worst)
        end
        -- La même chose sans les couleurs exactes : la courbe de film les change.
        color("flat", "color", { 0.9, 0.08, 0.1 })
        dbg.look("exact", 0)
        T.wait(4)
        T.check("PLT-002 sans couleurs exactes, l'image de cinéma d'avant", not near(at(0.5, 0.5), 230, 20, 26, 3), told(at(0.5, 0.5)))
        dbg.look("exact", 1)
        -- Une couleur franche n'a pas de halo ; ce qui dépasse le blanc en garde un.
        set("flat", { size = 0.4 })
        color("flat", "color", { 1, 1, 1 })
        dbg.look("bloom", 1.5)
        T.wait(6)
        T.check("PLT-003 un blanc pur ne déborde pas sur le noir", near(at(0.5, 0.24), 0, 0, 0), told(at(0.5, 0.24)))
        dbg.look("bloom", 0.35)

        -- La lumière générale : tout baisse d'autant, les teintes restent.
        stage { shape = "disc", size = 4 }
        color("flat", "color", { 200 / 255, 100 / 255, 50 / 255 })
        dbg.look("light", 0.3)
        T.wait(4)
        T.check("PLT-010 à 30 pour cent, 200 100 50 devient 60 30 15", near(at(0.5, 0.5), 60, 30, 15), told(at(0.5, 0.5)))
        dbg.look("light", 0)
        T.wait(4)
        T.check("PLT-011 à zéro, le noir", near(at(0.5, 0.5), 0, 0, 0, 0), told(at(0.5, 0.5)))
        dbg.look("light", 1) dbg.look("exact", 0)
        T.wait(4)
        local full = at(0.5, 0.5)
        dbg.look("light", 0.5)
        T.wait(4)
        local half = at(0.5, 0.5)
        T.check("PLT-012 dans l'image de cinéma aussi", near(half, full[1] / 2, full[2] / 2, full[3] / 2, 2), told(full) .. " puis " .. told(half))
        -- Le réglage se relie : l'effet « Look » de la scène, poussé par un fader.
        dbg.reset_look()
        clean("PLT-013")

        -- Le même disque dans le rendu classique, qui montre les couleurs telles quelles.
        stage({ shape = "disc", size = 4 }, false)
        color("flat", "color", { 230 / 255, 20 / 255, 26 / 255 })
        T.wait(4)
        T.check("PLT-014 le rendu classique montre la même couleur", near(at(0.5, 0.5), 230, 20, 26), told(at(0.5, 0.5)))
    end },

    { "Export", function()
        stage { shape = "disc", size = 0.5 }
        color("flat", "color", { 230 / 255, 20 / 255, 26 / 255 })
        color("flat", "ground", { 1, 1, 1 })
        for _, size in ipairs { { 1280, 720 }, { 3840, 2160 } } do
            local place = dbg.user_folder("exports") .. "/plat_" .. size[2] .. "_" .. os.time()
            T.check("PLT-020 l'export démarre en " .. size[2] .. "p", dbg.export_start(place, size[1], size[2], 30, 1), dbg.export_error())
            T.wait_until(function() return not dbg.exporting() end, 6000)
            local file = place .. "/frame_000003.png"
            local c, w = at(0.5, 0.5, file)
            T.check("PLT-021 la couleur exacte dans le fichier en " .. size[2] .. "p", near(c, 230, 20, 26) and w == size[1], told(c) .. ", largeur " .. w)
            T.check("PLT-022 et le fond blanc pur", near(at(0.05, 0.05, file), 255, 255, 255), told(at(0.05, 0.05, file)))
            -- Le bord : sur une rangée, pas plus de deux points entre les deux couleurs de chaque côté.
            local places = {}
            for i = 1, w do places[i] = { (i - 0.5) / w, 0.5 } end
            local between = 0
            for _, p in ipairs((dbg.pixels(places, file))) do if not near(p, 230, 20, 26, 2) and not near(p, 255, 255, 255, 2) then between = between + 1 end end
            T.check("PLT-023 des bords nets en " .. size[2] .. "p", between <= 6, between .. " points mêlés sur la rangée")
        end
    end },

    { "Formes", function()
        local seen, alike, still = {}, {}, {}
        local places = {}
        for i = 0, 1199 do places[i + 1] = { (i % 40 + 0.5) / 40, (i // 40 + 0.5) / 30 } end
        for _, name in ipairs(SHAPES) do
            stage { shape = name, size = 0.8, ["repeat"] = (name == "disc" or name == "ring") and 1 or 8 }
            local now = see()
            keep(name)
            T.check("PLT-030 " .. name .. " se dessine", now.mean > 20 and now.mean < 230, now.mean)
            -- Point par point : réduites, des rayures et un damier ont le même gris partout.
            local points = dbg.pixels(places)
            for other, before in pairs(seen) do
                local apart = 0
                for i, p in ipairs(points) do if math.abs(p[1] - before[i][1]) > 128 then apart = apart + 1 end end
                if apart < #points * 0.03 then alike[#alike + 1] = name .. " et " .. other .. " : " .. apart end
            end
            seen[name] = points
            -- Net : presque aucun point entre le blanc et le noir.
            local list = row(0.43)
            local between = 0
            for _, p in ipairs(list) do if p[1] > 6 and p[1] < 249 then between = between + 1 end end
            T.check("PLT-032 " .. name .. " a des bords nets", between < #list * 0.09, between .. " points sur " .. #list)
            -- Chaque réglage change l'image.
            for _, one in ipairs { { "size", 0.5 }, { "repeat", 5 }, { "fill", 0.8 }, { "x", 0.23 }, { "turn", 30 }, { "phase", 0.5 }, { "bulge", 0.6 }, { "wave", 0.6 }, { "tiles", 3 }, { "swap", 1 } } do
                local key, value = one[1], one[2]
                local round = name == "disc" and (key == "fill" or key == "turn" or key == "phase") or name == "ring" and key == "turn" or name == "checks" and key == "fill"
                if not round then
                    local kept = dbg.get("flat", key)
                    dbg.image_change()
                    dbg.set("flat", key, value)
                    T.wait(5)
                    local moved = dbg.image_change()
                    if moved <= 1 then still[#still + 1] = name .. " " .. key end
                    dbg.set("flat", key, kept)
                    T.wait(5)
                end
            end
            T.check("PLT-034 " .. name .. " revient comme avant", gap(see(), now) < 0.3, gap(see(1), now))
        end
        T.check("PLT-031 huit formes différentes", #alike == 0, table.concat(alike, ", "))
        T.check("PLT-033 chaque réglage change l'image de chaque forme", #still == 0, table.concat(still, ", "))
        clean("PLT-035")
        -- Des valeurs folles n'arrêtent rien.
        for key, value in pairs { size = 0, ["repeat"] = 1e9, fill = -5, bulge = 40, wave = 1e6, tiles = 0, turn = 1e12, speed = 1e9 } do dbg.set("flat", key, value) end
        see(20)
        dbg.set("flat", "size", 0 / 0) dbg.set("flat", "phase", 1 / 0)
        see(20)
        clean("PLT-036 valeurs folles")
    end },

    { "Croisements", function()
        -- Deux disques noirs sur blanc : là où ils se croisent, le blanc revient.
        stage { shape = "disc", size = 0.6, x = -0.15, second_shape = "disc", size_2 = 0.6, x_2 = 0.15, crossing = "invert" }
        color("flat", "color", { 0, 0, 0 }) color("flat", "second", { 0, 0, 0 }) color("flat", "ground", { 1, 1, 1 })
        T.wait(6)
        local _, w, h = at(0.5, 0.5)
        local aside = 0.3 * h / w
        keep("deux disques")
        T.check("PLT-040 noir à gauche, noir à droite, blanc au croisement et autour", near(at(0.5 - aside, 0.5), 0, 0, 0) and near(at(0.5 + aside, 0.5), 0, 0, 0)
            and near(at(0.5, 0.5), 255, 255, 255) and near(at(0.03, 0.5), 255, 255, 255), told(at(0.5 - aside, 0.5)) .. ", " .. told(at(0.5, 0.5)))
        color("flat", "color", { 1, 0, 0 }) color("flat", "second", { 0, 0, 1 })
        for kind, wanted in pairs { cover = { { 255, 0, 0 }, { 0, 0, 255 }, { 0, 0, 255 } }, inside = { { 255, 0, 0 }, { 0, 0, 255 }, { 255, 255, 255 } }, cut = { { 255, 0, 0 }, { 255, 255, 255 }, { 255, 255, 255 } } } do
            set("flat", { crossing = kind })
            T.wait(6)
            local left, middle, right = at(0.5 - aside, 0.5), at(0.5, 0.5), at(0.5 + aside, 0.5)
            T.check("PLT-041 croisement " .. kind, near(left, table.unpack(wanted[1])) and near(middle, table.unpack(wanted[2])) and near(right, table.unpack(wanted[3])),
                told(left) .. ", " .. told(middle) .. ", " .. told(right))
        end
        -- Les carreaux alternés, et l'échange des couleurs.
        stage { shape = "disc", size = 0.8, tiles = 3, alternate = "true" }
        keep("carreaux")
        local one, two = at(0.5, 0.5), at(0.5 + h / w / 3, 0.5)
        T.check("PLT-042 un carreau sur deux est inversé", math.abs(one[1] - two[1]) > 200, told(one) .. ", " .. told(two))
        dbg.set("flat", "swap", 1)
        T.wait(5)
        T.check("PLT-043 l'échange inverse tout", math.abs(at(0.5, 0.5)[1] - one[1]) > 200, told(at(0.5, 0.5)))
        clean("PLT-044")
    end },

    { "Musique", function()
        -- La vitesse se compte en battements ; elle peut changer sans saut, et un même battement rend la même image.
        stage { shape = "stripes", size = 1, ["repeat"] = 4, speed = 1 }
        dbg.replay(8) T.frames(3)
        local a = dbg.image_stats()
        dbg.replay(8.5) T.frames(3)
        local b = dbg.image_stats()
        dbg.replay(9) T.frames(3)
        local c = dbg.image_stats()
        T.check("PLT-050 un battement plus tard, chaque rayure a pris la place de la suivante", gap(a, c) < 1 and gap(a, b) > 20, gap(a, c) .. ", au milieu " .. gap(a, b))
        dbg.replay()
        for _, name in ipairs { "stripes", "dots", "ring", "rays", "triangles", "grid" } do
            stage { shape = name, size = 1, ["repeat"] = 8, fill = 0.3, sound = 1.5 }
            dbg.music_load("resources/pack/music/ignition.ogg")
            T.wait(2) dbg.music_wait()
            dbg.replay(96) T.frames(4)
            local before, most = dbg.image_stats(), 0
            for _ = 1, 30 do T.frames(2) local now = dbg.image_stats() most = math.max(most, gap(now, before)) before = now end
            T.check("PLT-051 " .. name .. " suit la musique", most > 0.5, most)
            dbg.replay()
        end
        clean("PLT-052")
    end },

    { "Image reliée", function()
        stage { shape = "dots", size = 1, ["repeat"] = 40, fill = 1, turn = 45 }
        add("TheoraClipNode", "film", { filename = "resources/pack/video/dancer.ogg" })
        local bare = see(10)
        dbg.link("film", "playing", "flat", "material_source")
        T.ready(120)
        for _, use in ipairs { "size", "fill", "ground" } do
            set("flat", { picture_as = use, fill = use == "size" and 1 or 0.4 })
            local now = see(20)
            keep("film " .. use)
            T.check("PLT-060 l'image reliée, " .. use, gap(now, bare) > 5, gap(now, bare))
        end
        -- La trame rend la clarté du film : plus il est clair, plus les points sont gros.
        set("flat", { picture_as = "size", fill = 1 })
        T.wait(20)
        local before = dbg.image_stats()
        T.wait(30)
        T.check("PLT-061 elle bouge avec le film", gap(dbg.image_stats(), before) > 0.4, gap(dbg.image_stats(), before))
        -- Des points noirs sur du papier blanc : cette fois, plus il est sombre, plus ils sont gros.
        color("flat", "color", { 0, 0, 0 }) color("flat", "ground", { 1, 1, 1 })
        T.wait(8)
        local dark = dbg.image_stats()
        keep("film imprimé")
        T.check("PLT-062 à l'encre noire sur du papier, le clair reste clair", dark.mean < 120, dark.mean)
        set("flat", { picture_as = "negative" }) local swapped = see(8)
        T.check("PLT-064 en négatif, le sombre du film devient clair", swapped.mean < 255 and math.abs(swapped.mean + dark.mean - 255) < 90 and gap(swapped, dark) > 5, swapped.mean .. " et " .. dark.mean)
        dbg.unlink("film", "playing", "flat", "material_source")
        T.check("PLT-063 sans le film, les points d'avant", see(20) and why() == "", why())
    end },

    { "Emplacements", function()
        -- Un modèle éclairé devant un fond exact.
        stage { shape = "stripes", size = 1, ["repeat"] = 5 }
        color("flat", "color", { 1, 214 / 255, 0 }) color("flat", "ground", { 10 / 255, 41 / 255, 168 / 255 })
        add("SceneObjectNode", "head", { mesh_file = "ogrehead.mesh" })
        add("MaterialNode", "gold", { material = "Matter/Gold" })
        dbg.link("head", "entity", "gold", "entity")
        add("LightNode", "lamp", { light_type = "point", ["position.x"] = 60, ["position.y"] = 80, ["position.z"] = 120, power = 3 })
        T.ready(60)
        T.wait(20)
        keep("modèle devant un fond")
        local yellow, blue, other = 0, 0, 0
        for _, p in ipairs((row(0.5))) do
            if near(p, 255, 214, 0) then yellow = yellow + 1 elseif near(p, 10, 41, 168) then blue = blue + 1 else other = other + 1 end
        end
        T.check("PLT-070 le fond garde ses couleurs exactes, le modèle est devant", yellow > 100 and blue > 100 and other > 60, yellow .. " jaunes, " .. blue .. " bleus, " .. other .. " autres")
        set("flat", { shown = "front" })
        T.wait(8)
        other = 0
        for _, p in ipairs((row(0.5))) do if not near(p, 255, 214, 0) and not near(p, 10, 41, 168) then other = other + 1 end end
        T.check("PLT-071 devant tout, le modèle est caché", other < 40, other)
        set("flat", { see_through = "true" })
        T.wait(8)
        T.check("PLT-072 sans fond, on voit au travers", not near(at(0.5, 0.5), 10, 41, 168) or not near(at(0.42, 0.5), 10, 41, 168), told(at(0.5, 0.5)))
        keep("devant sans fond")
        set("flat", { shown = "panel", see_through = "false", panel_size = 60, ["position.z"] = -40, ["rotation.y"] = 30 })
        local panel = see(10)
        keep("panneau")
        set("flat", { shown = "nowhere" })
        local none = see(10)
        T.check("PLT-073 un panneau de la scène, puis nulle part", gap(panel, none) > 1, gap(panel, none))
        -- Nulle part, son image sert encore : elle habille le modèle.
        dbg.link("flat", "texture_ready", "head", "material_source")
        T.ready(30)
        local dressed = see(20)
        keep("sur le modèle")
        T.check("PLT-074 l'image donnée habille un modèle", gap(dressed, none) > 0.8, gap(dressed, none))
        dbg.set("flat", "enabled", 0)
        T.wait(4)
        clean("PLT-075")
        -- Le même fond dans une sortie d'une autre forme : un disque y reste rond.
        stage { shape = "disc", size = 0.5 }
        local _, _, h = at(0.5, 0.5)
        local wide, tall = 0, 0
        for _, p in ipairs((row(0.5))) do if p[1] > 128 then wide = wide + 1 end end
        local places = {}
        for i = 1, h do places[i] = { 0.5, (i - 0.5) / h } end
        for _, p in ipairs((dbg.pixels(places))) do if p[1] > 128 then tall = tall + 1 end end
        T.check("PLT-076 un disque est rond, à la taille demandée", math.abs(wide - tall) <= 2 and math.abs(tall / h - 0.5) < 0.01, wide .. " sur " .. tall .. ", hauteur " .. h)
    end },

    { "Palettes", function()
        stage { shape = "disc", size = 0.6, second_shape = "stripes", size_2 = 1, repeat_2 = 6, fill_2 = 0.25, crossing = "cover" }
        add("PaletteNode", "colors", {})
        for from, to in pairs { main = "color", accent = "second", deep = "ground" } do
            for _, part in ipairs { ".r", ".g", ".b" } do dbg.link("colors", from .. part, "flat", to .. part) end
        end
        local clear, seen, alike = 0, {}, {}
        for _, name in ipairs(PALETTES) do
            set("colors", { first_set = name })
            local now = see(8)
            keep("palette " .. name)
            local r, g, b = dbg.get("colors", "deep.r"), dbg.get("colors", "deep.g"), dbg.get("colors", "deep.b")
            if 0.3 * r + 0.59 * g + 0.11 * b > 0.7 then clear = clear + 1 end
            for other, before in pairs(seen) do if gap(now, before) < 8 then alike[#alike + 1] = name .. " et " .. other end end
            seen[name] = now
        end
        T.check("PLT-080 huit palettes différentes", #alike == 0, table.concat(alike, ", "))
        T.equal("PLT-081 quatre ont un fond clair", clear, 4)
        clean("PLT-082")
    end },

    { "Mots", function()
        stage { shown = "nowhere" }
        local function words(values)
            if T.exists("title") then dbg.delete("title") T.wait_until(function() return not T.exists("title") end, 60) end
            add("TextNode", "title", { words = "UN;DEUX;TROIS;QUATRE", flat = "true", depth = 0, fit_width = 150, fit_height = 70 })
            set("title", values)
            T.wait(20)
        end
        -- Un mot par temps, à une image près : l'image ne change qu'au battement.
        words { beats = 1 }
        dbg.replay(16) T.frames(2)
        local last, changes, wrong = dbg.image_stats(), {}, 0
        for _ = 1, 60 do
            T.frames(1)
            local now, beat = dbg.image_stats(), dbg.get("time", "beat")
            if gap(now, last) > 0.5 then changes[#changes + 1] = beat end
            last = now
        end
        for _, beat in ipairs(changes) do if beat % 1 > 1 / 15 + 0.01 then wrong = wrong + 1 end end
        T.check("PLT-090 un mot par temps, à une image près", #changes >= 3 and #changes <= 4 and wrong == 0, #changes .. " changements, " .. wrong .. " hors du temps : " .. table.concat(changes, " "))
        dbg.replay(16) T.frames(2) local first = dbg.image_stats()
        keep("mot un")
        dbg.replay(20) T.frames(2)
        T.check("PLT-091 quatre mots plus loin, le premier revient", gap(dbg.image_stats(), first) < 0.5, gap(dbg.image_stats(), first))
        dbg.replay(17) T.frames(2)
        keep("mot deux")
        T.check("PLT-092 chaque mot remplit la même largeur", gap(dbg.image_stats(), first) > 2, gap(dbg.image_stats(), first))
        dbg.replay()
        -- À la main : chaque montée de « next » passe au suivant.
        words { beats = 0 }
        local shown = { see(4) }
        for _ = 1, 4 do dbg.set("title", "next", 1) T.wait(3) dbg.set("title", "next", 0) shown[#shown + 1] = see(3) end
        T.check("PLT-093 à la main, un mot par coup", gap(shown[1], shown[2]) > 1 and gap(shown[2], shown[3]) > 1 and gap(shown[1], shown[5]) < 0.5, gap(shown[1], shown[2]) .. ", " .. gap(shown[1], shown[5]))
        -- Au hasard : jamais deux fois de suite le même, et le même battement rend le même mot.
        words { beats = 1, order = "at random" }
        local same, before, again = 0, nil, nil
        for beat = 16, 27 do
            dbg.replay(beat) T.frames(2)
            local now = dbg.image_stats()
            if before and gap(now, before) < 0.5 then same = same + 1 end
            if beat == 20 then again = now end
            before = now
        end
        dbg.replay(20) T.frames(2)
        T.check("PLT-094 au hasard, jamais deux fois de suite le même mot", same == 0, same)
        T.check("PLT-095 et le même battement rend le même mot", gap(dbg.image_stats(), again) < 0.5, gap(dbg.image_stats(), again))
        dbg.replay()
        -- La couleur exacte, le cadre, les lignes et les tranches.
        words { words = "IIIIIIII", beats = 0, fit_width = 400, fit_height = 300, stretch = "true", spacing = -0.2, ["color.r"] = 230 / 255, ["color.g"] = 20 / 255, ["color.b"] = 26 / 255 }
        local full = 0
        for _, p in ipairs((row(0.5))) do if near(p, 230, 20, 26) then full = full + 1 end end
        T.check("PLT-100 un texte à plat a la couleur exacte", full > 200, full .. " points")
        words { words = "", text = "BBFX", beats = 0, fit_width = 60, fit_height = 0 }
        local alone = see(4)
        set("title", { rows = 7, columns = 5, row_gap = 0.3 })
        local many = see(8)
        keep("lignes")
        T.check("PLT-101 le texte se répète en lignes", many.mean > alone.mean * 6, alone.mean .. " puis " .. many.mean)
        set("title", { scroll = 0.5 })
        dbg.replay(8) T.frames(3) local a = dbg.image_stats()
        dbg.replay(9) T.frames(3) local b = dbg.image_stats()
        dbg.replay(10) T.frames(3) local c = dbg.image_stats()
        T.check("PLT-102 les lignes défilent, comptées en battements", gap(a, b) > 1 and gap(a, c) < 0.5, gap(a, b) .. ", un tour " .. gap(a, c))
        dbg.replay()
        words { words = "", text = "TRANCHE", beats = 0, slices = 6, slice_shift = 0 }
        local whole = see(6)
        words { words = "", text = "TRANCHE", beats = 0 }
        T.check("PLT-103 des tranches sans décalage : le texte entier, sans fente", gap(see(6), whole) < 0.3, gap(see(1), whole))
        for _, kind in ipairs { "alternate", "wave", "random" } do
            words { words = "", text = "TRANCHE", beats = 0, slices = 6, slice_shift = 0.6, slice_as = kind }
            local cut = see(6)
            keep("tranches " .. kind)
            T.check("PLT-104 tranches décalées, " .. kind, gap(cut, whole) > 1.5, gap(cut, whole))
        end
        T.check("PLT-105 sans erreur", why("title") == "", why("title"))
        -- Un texte d'avant, en volume et éclairé, reste un texte d'avant.
        words { words = "", text = "BBFX", beats = 0, flat = "false", depth = 0.35, fit_width = 0, fit_height = 0, size = 40, come_in = 0 }
        T.check("PLT-106 en volume et éclairé, comme avant", see(10).mean > 1, see(1).mean)
    end },

    { "Affiches", function()
        -- Trois couleurs qu'on ne peut pas confondre : 1, 2 et 3.
        local THREE = { { 230, 20, 26 }, { 10, 41, 168 }, { 255, 214, 0 } }
        local places = {}
        for y = 1, 45 do for x = 1, 80 do places[#places + 1] = { (x - 0.5) / 80, (y - 0.5) / 45 } end end
        --- Part de chacune des trois couleurs dans l'image.
        local function shares()
            local n = { 0, 0, 0 }
            for _, c in ipairs((dbg.pixels(places))) do for i, w in ipairs(THREE) do if near(c, w[1], w[2], w[3], 2) then n[i] = n[i] + 1 end end end
            return { n[1] / #places, n[2] / #places, n[3] / #places }
        end
        local function percent(p) return string.format("%.0f %.0f %.0f %%", p[1] * 100, p[2] * 100, p[3] * 100) end
        local function poster(values)
            stage { renew = 4 }
            set("flat", values)
            for i, name in ipairs { "color", "second", "ground" } do color("flat", name, { THREE[i][1] / 255, THREE[i][2] / 255, THREE[i][3] / 255 }) end
        end
        local function show(beat) dbg.replay(beat) T.frames(3) return dbg.image_stats() end

        poster()
        local drawings, still, empty = {}, 0, {}
        for i = 0, 11 do
            local now, part = show(i * 4 + 0.5), shares()
            keep("affiche " .. i)
            still = math.max(still, gap(now, show(i * 4 + 3.5)))
            for j, before in ipairs(drawings) do if gap(now, before) < 2 then empty[#empty + 1] = i .. " comme " .. j - 1 end end
            if part[3] < 0.05 or part[3] > 0.95 then empty[#empty + 1] = i .. " vide : " .. percent(part) end
            drawings[#drawings + 1] = now
        end
        T.check("PLT-120 douze affiches différentes, aucune vide", #empty == 0, table.concat(empty, ", "))
        T.check("PLT-121 l'affiche ne change qu'à la mesure", still < 0.3, still)
        T.check("PLT-122 le même battement rend la même affiche", gap(show(20.5), drawings[6]) < 0.3, gap(show(20.5), drawings[6]))

        -- Une couleur de côté : deux dans l'image, la troisième à la sortie.
        poster { renew_colors = "leave one out" }
        local wrong = {}
        for i = 0, 11 do
            show(i * 4 + 0.5)
            local part = shares()
            local spare = { dbg.get("flat", "spare.r") * 255, dbg.get("flat", "spare.g") * 255, dbg.get("flat", "spare.b") * 255 }
            local out = 0
            for k, w in ipairs(THREE) do if near(spare, w[1], w[2], w[3], 1) then out = k end end
            if out == 0 or part[out] > 0.002 then wrong[#wrong + 1] = i .. " : " .. out .. ", " .. percent(part) end
            if i < 6 then keep("affiche deux couleurs " .. i) end
        end
        T.check("PLT-123 la couleur laissée de côté n'est pas dans l'image, et sort", #wrong == 0, table.concat(wrong, " | "))
        poster { renew_colors = "take turns" }
        local all = 0
        for i = 0, 11 do show(i * 4 + 0.5) local part = shares() if part[1] > 0.02 and part[2] > 0.02 and part[3] > 0.02 then all = all + 1 end end
        T.check("PLT-124 à tour de rôle, les trois couleurs servent", all >= 6, all .. " affiches sur 12")
        dbg.replay()

        -- À la main, et l'agrandissement.
        poster { renew = 0, shape = "disc", size = 0.4 }
        local set_by_hand = see(6)
        dbg.set("flat", "redraw", 1) local one = see(4)
        dbg.set("flat", "redraw", 0) local held = see(4)
        dbg.set("flat", "redraw", 1) local two = see(4)
        T.check("PLT-125 chaque montée fait un autre dessin, et un seul", gap(set_by_hand, one) > 2 and gap(one, held) < 0.3 and gap(held, two) > 2, gap(set_by_hand, one) .. ", " .. gap(one, held) .. ", " .. gap(held, two))
        stage { shape = "disc", size = 0.4 }
        local function wide() local n, list = 0, row(0.5) for _, c in ipairs(list) do if c[1] > 128 then n = n + 1 end end return n end
        T.wait(6) local small = wide()
        dbg.set("flat", "zoom", 2) T.wait(6)
        T.near("PLT-126 deux fois plus grand", wide() / math.max(small, 1), 2, 0.03)
        clean("PLT-127")

        -- Le texte : huit mises en page, dans son cadre.
        stage { shown = "nowhere" }
        add("TextNode", "title", { words = "MOVE", flat = "true", depth = 0, fit_width = 180, fit_height = 90, renew = 4 })
        T.wait(20)
        local layouts, alike, outside = {}, {}, {}
        for i = 0, 7 do
            local now = show(i * 4 + 0.5)
            keep("mise en page " .. i)
            for j, before in ipairs(layouts) do if gap(now, before) < 0.5 then alike[#alike + 1] = i .. " comme " .. j - 1 end end
            layouts[#layouts + 1] = now
            local lit = 0
            for _, c in ipairs((dbg.pixels(places))) do if c[1] > 128 then lit = lit + 1 end end
            if lit < 20 then outside[#outside + 1] = i .. " : " .. lit .. " points" end
        end
        T.check("PLT-128 huit mises en page différentes, le mot toujours là", #alike == 0 and #outside == 0, table.concat(alike, ", ") .. table.concat(outside, ", "))
        T.check("PLT-129 le même battement rend la même mise en page", gap(show(12.5), layouts[4]) < 0.3, gap(show(12.5), layouts[4]))
        dbg.replay()
        T.check("PLT-130 sans erreur", why("title") == "" and #dbg.frame_errors() == 0, why("title"))
    end },

    { "Sans fond", function()
        -- Un disque bleu sans fond devant un fond rouge, sur chaque nœud qui montre une image reliée.
        stage { shape = "disc", size = 4 } color("flat", "color", { 1, 0, 0 })
        add("GraphicNode", "drawn", { shape = "disc", size = 0.4, shown = "nowhere", see_through = true }) color("drawn", "color", { 0, 0, 1 }) color("drawn", "ground", { 0, 1, 0 })
        local function red(c) return c[1] > 200 and c[2] < 40 and c[3] < 40 end
        local function blue(c) return c[3] > 200 and c[1] < 40 and c[2] < 40 end
        local function green(c) return c[2] > 200 and c[1] < 40 and c[3] < 40 end
        for _, case in ipairs {
            { "un panneau", "BillboardLayerNode", { width = 96, height = 54, position = { 0, 0, 0 } } },
            { "un calque dans la scène", "FullscreenOverlayNode", { mode = "camera_locked", distance = 60 } },
            { "un calque sur l'image", "FullscreenOverlayNode", {} } } do
            add(case[2], "board", case[3]) dbg.link("drawn", "texture_ready", "board", "material_source") T.wait(20)
            local middle, beside = at(0.5, 0.5), at(0.36, 0.4)
            keep("sans fond " .. case[2])
            T.check("PLT-140 sur " .. case[1] .. ", le fond rouge reste visible", blue(middle) and red(beside), told(middle) .. " / " .. told(beside))
            dbg.set_param("drawn", "see_through", "false") T.wait(12)
            T.check("PLT-141 sur " .. case[1] .. ", le fond du dessin revient", green(at(0.36, 0.4)), told(at(0.36, 0.4)))
            dbg.set_param("drawn", "see_through", "true") T.wait(12)
            dbg.set("board", "alpha", 0.5) T.wait(8) local half = at(0.5, 0.5)
            T.check("PLT-142 sur " .. case[1] .. ", l'opacité s'y ajoute", half[1] > 60 and half[3] > 60 and red(at(0.36, 0.4)), told(half))
            dbg.set("board", "alpha", 1) T.wait(8)
            T.check("PLT-143 sur " .. case[1] .. ", et repart", blue(at(0.5, 0.5)) and red(at(0.36, 0.4)), told(at(0.5, 0.5)))
            dbg.delete("board") T.wait(6)
        end
        clean("PLT-144")
    end },

    { "Coût", timed = true, function()
        stage { shape = "dots", size = 1, ["repeat"] = 40, turn = 45, second_shape = "rays", repeat_2 = 24, size_2 = 3, sound = 1 }
        dbg.timeline_paused(false)
        local function card() T.wait(40) dbg.perf_clear() T.wait(150) local r = dbg.perf_report() return r.gpu.median, r.cpu.median end
        local with, calc = card()
        dbg.set("flat", "enabled", 0)
        local without, idle = card()
        T.timed("PLT-110 au plus 1,5 ms à la carte", with - without <= 1.5, string.format("%.2f ms, calcul %.2f ms", with - without, calc - idle))
        dbg.timeline_paused(true)
    end },
}
