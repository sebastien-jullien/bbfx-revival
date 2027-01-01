-- v390_layers.lua — les couches de lumière : motifs calculés à la place des cellules, images lues par les lampes
--
-- `dbg.layer(nœud, parc)` donne la clarté de chaque cellule d'un parc fabriqué, sans appareil dans la scène.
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
local function empty()
    dbg.replay()
    dbg.midi_ports()
    dbg.hear(0, 0)
    dbg.new()
    T.wait(8)
    dbg.tempo(120)
end
--- Un motif neuf, à ce battement exact.
local function pattern(values, beat)
    dbg.replay()
    if T.exists("m") then dbg.clear() T.wait(3) end
    add("LightPatternNode", "m", values)
    dbg.replay(beat or 0)
    T.frames(1)
end
--- Le battement de l'image en cours : la relecture en a déjà fait passer une.
local function beat() return dbg.get("time", "beat") end
--- Le direct, lecture lancée.
local function live() dbg.replay() dbg.timeline_paused(false) T.wait(3) end
--- Laisse passer ce nombre de battements, quelle que soit l'allure des images.
local function pass(beats)
    local from = beat()
    T.wait_until(function() return beat() >= from + beats end, 2000)
end
--- Une rangée de cent cellules, un appareil par cellule.
local ROW = { lamps = 100, cell = 2 }
local function see(how) return dbg.layer("m", how or ROW) end
local function brightest(list)
    local at, most = 1, -1
    for i, v in ipairs(list) do if v > most + 1e-5 then at, most = i, v end end
    return at, most
end
local function gap(a, b)
    local worst = 0
    for i = 1, math.max(#a, #b) do worst = math.max(worst, math.abs((a[i] or 9) - (b[i] or 9))) end
    return worst
end
local function spread(list)
    local low, high = 1e9, -1e9
    for _, v in ipairs(list) do low, high = math.min(low, v), math.max(high, v) end
    return high - low
end
local function sound(id)
    T.check(id .. " sans erreur", (dbg.node_error("m") or "") == "" and #dbg.frame_errors() == 0, (dbg.node_error("m") or "") .. " " .. tostring(dbg.frame_errors()[1]))
end

--- Écrit une image connue : un grand disque rouge dans le quart en haut à gauche, du noir ailleurs.
local function quarter(file)
    pattern({ pattern = "discs", size = 0.45, tail = 0, amount = 0, ["center.x"] = -32, ["center.y"] = 32 }, 0)
    dbg.set("m", "color.r", 1) dbg.set("m", "color.g", 0) dbg.set("m", "color.b", 0)
    T.frames(2)
    dbg.layer("m", { lamps = 1, columns = 64, rows = 64, dot = 2, picture = file })
    dbg.replay()
end

local KINDS = { "run", "wave", "sparkle", "spectrum", "meter", "river", "drops", "fill", "lighthouse", "bounce", "clouds", "fire", "checks", "discs", "bars", "morse", "drawing" }

return T.parts {
    { "La place des cellules", function()
        empty()
        pattern({ pattern = "run", speed = 0.25, size = 0, tail = 0 }, 1)
        local at = brightest(see())
        T.near("LUM-501 la tête est à la place que donne le battement", (at - 0.5) / 100, (beat() * 0.25) % 1, 0.011)
        pattern({ pattern = "run", speed = -0.25, size = 0, tail = 0 }, 1)
        at = brightest(see())
        T.near("LUM-502 une vitesse sous zéro la fait partir de l'autre bout", (at - 0.5) / 100, 1 - (beat() * 0.25) % 1, 0.011)
        pattern({ pattern = "run", direction = "height", speed = 0.25, size = 0, tail = 0 }, 1)
        local tube = see { lamps = 3, rows = 50, gap = 4 }
        at = brightest(tube)
        T.near("LUM-503 en hauteur, elle monte de bas en haut", 1 - (at - 0.5) / 50, (beat() * 0.25) % 1, 0.021)
        T.near("LUM-503 au même niveau sur tous les tubes", gap({ tube[at] }, { tube[at + 50] }), 0, 1e-5)
        -- Deux nœuds d'appareils, un seul ensemble : la place compte, non le rang.
        pattern({ pattern = "run", direction = "from a point", speed = 0.25, size = 0.1, tail = 0.3 }, 1)
        local row, wrong = see(), 0
        for i = 1, 50 do wrong = math.max(wrong, math.abs(row[i] - row[101 - i])) end
        T.check("LUM-504 depuis un point, la course part du milieu dans les deux sens", wrong < 1e-3 and spread(row) > 0.5, wrong)
        -- La traîne descend sans remonter, du front vers l'arrière.
        pattern({ pattern = "run", speed = 0.25, size = 0.1, tail = 0.5 }, 3)
        row = see()
        local front = brightest(row)
        while row[front + 1] and row[front + 1] > 0.99 do front = front + 1 end
        local ok = true
        for i = front - 1, 2, -1 do if row[i] > row[i + 1] + 1e-5 then ok = false end end
        T.check("LUM-505 la traîne s'éteint régulièrement derrière la tête", ok and row[front] > 0.99 and (row[front + 2] or 0) < 0.01, front)
        pattern({ pattern = "run", speed = 0.25, number = 4, size = 0.02, tail = 0 }, 1)
        local heads = 0
        row = see()
        for i, v in ipairs(row) do if v > 0.5 and (row[i - 1] or 0) <= 0.5 then heads = heads + 1 end end
        T.check("LUM-506 quatre têtes à la fois", heads == 4 or heads == 5, heads)
        sound("LUM-507")
        -- La direction naturelle : les ondes partent du milieu, les flammes montent, une rangée sans hauteur se suit en largeur.
        pattern({ pattern = "wave", speed = 0.25, size = 0.2 }, 1)
        row, wrong = see(), 0
        for i = 1, 50 do wrong = math.max(wrong, math.abs(row[i] - row[101 - i])) end
        T.check("LUM-508 naturelle : une onde part du milieu", wrong < 1e-3 and spread(row) > 0.5, wrong)
        pattern({ pattern = "fire", size = 0.5 }, 1)
        tube = see { lamps = 20, rows = 40 }
        local below, above = 0, 0
        for l = 0, 19 do for i = 1, 40 do if i > 30 then below = below + tube[l * 40 + i] elseif i <= 10 then above = above + tube[l * 40 + i] end end end
        T.check("LUM-508 naturelle : le feu est en bas des tubes", below > above * 3 + 1, below .. " " .. above)
        pattern({ pattern = "bounce", speed = 0.25, size = 0.1 }, 1)
        T.check("LUM-508 naturelle : sur une rangée sans hauteur, le motif suit la rangée", spread(see()) > 0.5, spread(see()))
        -- À l'envers, les barres et les disques vont dans l'autre sens, sans sauter au changement de signe.
        pattern({ pattern = "bars", speed = 0.25, number = 2, tail = 0.5, size = 0.3 }, 1)
        local plain = see()
        pattern({ pattern = "bars", speed = -0.25, number = 2, tail = 0.5, size = 0.3 }, 1)
        local turned = see()
        wrong = 0
        for i = 1, 100 do wrong = math.max(wrong, math.abs(plain[i] - turned[101 - i])) end
        T.check("LUM-509 une vitesse sous zéro montre les barres en miroir", wrong < 1e-3 and spread(plain) > 0.5, wrong)
    end },

    { "Appareils, grain et symétries", function()
        empty()
        local WALL = { lamps = 6, columns = 5, rows = 5 }
        pattern({ pattern = "clouds", grain = "fixture", size = 0.3 }, 5)
        local wall, same = see(WALL), 0
        for l = 0, 5 do for c = 2, 25 do same = math.max(same, math.abs(wall[l * 25 + c] - wall[l * 25 + 1])) end end
        T.check("LUM-510 grain appareil : chaque panneau d'un seul ton, tous différents", same < 1e-5 and spread(wall) > 0.05, same)
        set("m", { grain = "row" })
        T.frames(1)
        wall, same = see(WALL), 0
        for l = 0, 5 do for r = 0, 4 do for c = 2, 5 do same = math.max(same, math.abs(wall[l * 25 + r * 5 + c] - wall[l * 25 + r * 5 + 1])) end end end
        T.check("LUM-511 grain ligne : cinq tons par panneau", same < 1e-5 and math.abs(wall[1] - wall[21]) > 1e-4, same)
        set("m", { grain = "column" })
        T.frames(1)
        wall, same = see(WALL), 0
        for l = 0, 5 do for c = 1, 5 do for r = 1, 4 do same = math.max(same, math.abs(wall[l * 25 + r * 5 + c] - wall[l * 25 + c])) end end end
        T.check("LUM-512 grain colonne", same < 1e-5 and math.abs(wall[1] - wall[5]) > 1e-4, same)

        -- D'appareil en appareil, et l'ordre de départ.
        pattern({ pattern = "run", direction = "one after the other", speed = 0.125, size = 0.05, tail = 0 }, 1)
        local first = see { lamps = 8, rows = 10 }
        local lit = {}
        for l = 0, 7 do if first[l * 10 + 1] > 0.5 then lit[#lit + 1] = l end end
        T.check("LUM-513 d'appareil en appareil : un seul à la fois, à son tour", #lit == 1 and lit[1] == math.floor(beat() % 8), table.concat(lit, " ") .. " au battement " .. beat())
        set("m", { order = "backward" })
        T.frames(1)
        first, lit = see { lamps = 8, rows = 10 }, {}
        for l = 0, 7 do if first[l * 10 + 1] > 0.5 then lit[#lit + 1] = l end end
        T.check("LUM-514 à rebours", lit[1] == 7 - math.floor(beat() % 8), table.concat(lit, " "))
        T.near("LUM-514 pile sur le temps, il est tout entier allumé", first[(7 - math.floor(beat() % 8)) * 10 + 1], beat() % 1 == 0 and 1 or 0.9, 0.11)
        set("m", { order = "outward" })
        dbg.replay(2) T.frames(1)       -- quatre rangs, deux battements chacun
        first, lit = see { lamps = 8, rows = 10 }, {}
        for l = 0, 7 do if first[l * 10 + 1] > 0.5 then lit[#lit + 1] = l end end
        T.check("LUM-515 depuis le milieu : deux appareils, l'un en face de l'autre", #lit == 2 and lit[1] + lit[2] == 7, table.concat(lit, " "))
        pattern({ pattern = "run", direction = "along the fixture", speed = 0.25, size = 0.05, tail = 0, spread = 0.1 }, 3)
        local tubes = see { lamps = 4, rows = 100 }
        local tops = {}
        for l = 0, 3 do
            local most = 1
            for i = 1, 100 do if tubes[l * 100 + i] > tubes[l * 100 + most] + 1e-5 then most = i end end
            tops[l + 1] = most
        end
        T.check("LUM-516 chaque appareil part un dixième de tour après son voisin", math.abs((tops[1] - tops[2]) % 100 - 10) <= 1 and math.abs((tops[2] - tops[3]) % 100 - 10) <= 1, table.concat(tops, " "))

        -- Miroir, croisé, inverse, iris.
        pattern({ pattern = "run", speed = 0.25, size = 0.2, tail = 0.3, mirror = "halves" }, 2)
        local row, wrong = see(), 0
        for i = 1, 50 do wrong = math.max(wrong, math.abs(row[i] - row[101 - i])) end
        T.check("LUM-517 deux moitiés pareilles", wrong < 1e-3 and spread(row) > 0.5, wrong)
        pattern({ pattern = "run", direction = "along the fixture", speed = 0.25, size = 0.1, tail = 0.3, cross = true }, 1)
        tubes, wrong = see { lamps = 2, rows = 40 }, 0
        for i = 1, 40 do wrong = math.max(wrong, math.abs(tubes[i] - tubes[81 - i])) end
        T.check("LUM-518 croisé : un appareil sur deux va dans l'autre sens", wrong < 1e-4 and spread(tubes) > 0.5, wrong)
        pattern({ pattern = "clouds" }, 1)
        local plain = see()
        set("m", { invert = true })
        T.frames(0)
        dbg.replay(1) T.frames(1)
        local turned = see()
        wrong = 0
        for i, v in ipairs(plain) do wrong = math.max(wrong, math.abs(1 - v - turned[i])) end
        T.check("LUM-519 inversé : le clair devient sombre", wrong < 1e-4, wrong)
        pattern({ pattern = "fill", speed = 0, amount = 1, iris = 0 }, 1)
        T.near("LUM-520 iris fermé : rien", see(WALL).mean, 0, 1e-6)
        set("m", { iris = 0.4 })
        T.frames(1)
        local half = see { lamps = 1, columns = 15, rows = 15 }
        T.check("LUM-521 iris à demi : le milieu seul", half[113] > 0.99 and half[1] < 0.01 and half.mean > 0.1 and half.mean < 0.5, half.mean)
        sound("LUM-522")
    end },

    { "Remplissages, gouttes, scintillement, dessins", function()
        empty()
        for i, by in ipairs { "shutter", "snake", "random", "stacked" } do
            pattern({ pattern = "fill", fill_by = by, speed = 0, tail = 0, amount = 0 }, 1)
            local none = see().mean
            set("m", { amount = 0.5 }) T.frames(1)
            local half = see().mean
            set("m", { amount = 1 }) T.frames(1)
            T.check("LUM-53" .. i .. " remplissage " .. by .. " : rien, la moitié, tout", none < 1e-4 and math.abs(half - 0.5) < 0.08 and see().mean > 0.9999, none .. " " .. half .. " " .. see().mean)
        end
        pattern({ pattern = "fill", fill_by = "snake", speed = 0, tail = 0, amount = 0.3 }, 1)
        local wall = see { lamps = 1, columns = 10, rows = 10 }
        -- La première ligne est celle du bas ; trois lignes sur dix sont prises.
        local low, high = 0, 0
        for i = 1, 100 do if i > 70 then low = low + wall[i] else high = high + wall[i] end end
        T.check("LUM-535 le serpent monte ligne après ligne", low > 28.5 and high < 1.5, low .. " " .. high)
        -- Il suit la section de la partition : plein à la fin.
        pattern({ pattern = "fill", drive = "section", tail = 0 }, 12)
        T.near("LUM-536 aux trois quarts de la section, aux trois quarts plein", see().mean, (beat() % 16) / 16, 0.02)

        pattern({ pattern = "sparkle", amount = 0.3, size = 1, fall = 0, speed = 0.25 }, 4)
        local many = see { lamps = 40, columns = 10, rows = 10 }
        T.near("LUM-540 trois cellules sur dix scintillent", many.mean, 0.3, 0.03)
        local before = many
        dbg.replay(5) T.frames(1)
        T.check("LUM-541 d'autres au battement suivant", gap(before, see { lamps = 40, columns = 10, rows = 10 }) > 0.9)
        pattern({ pattern = "drops", direction = "height", size = 0.05, tail = 0.3, speed = 0.5, amount = 1 }, 3)
        local a = see { lamps = 1, rows = 50 }
        T.frames(6)
        local b = see { lamps = 1, rows = 50 }
        local function middle(list) local sum, all = 0, 0 for i, v in ipairs(list) do if v > 0.98 then sum, all = sum + i, all + 1 end end return all > 0 and sum / all or 0 end
        local moved = middle(b) - middle(a)
        T.check("LUM-542 une goutte tombe", moved > 0 or moved < -25, moved)      -- elle peut être repartie d'en haut

        pattern({ pattern = "discs", plane = "each", size = 0.6, tail = 0, amount = 0 }, 1)
        local panel = see { lamps = 3, columns = 5, rows = 5, gap = 3 }
        T.check("LUM-545 un disque plein sur chaque panneau : le milieu, pas les coins", panel[13] > 0.99 and panel[25 + 13] > 0.99 and panel[1] < 0.01 and panel[25] < 0.01, panel[13] .. " " .. panel[1])
        set("m", { ring = true, size = 0.8, tail = 0.3 })
        T.frames(1)
        panel = see { lamps = 1, columns = 9, rows = 9 }
        T.check("LUM-546 un anneau : le milieu est vide", panel[41] < 0.01 and panel[37] + panel[38] > 0.8, panel[41] .. " " .. panel[37])
        pattern({ pattern = "checks", number = 4, tail = 0, speed = 0.25 }, 0)
        wall = see { lamps = 1, columns = 40, rows = 40 }
        T.check("LUM-547 un damier : autant de clair que de sombre", math.abs(wall.mean - 0.5) < 0.02 and math.abs(wall[5 * 40 + 5] - wall[5 * 40 + 15]) > 0.99, wall.mean)

        for i, name in ipairs { "eye", "cross", "arrow", "heart", "hourglass", "star", "countdown", "smile" } do
            pattern({ pattern = "drawing", drawing = name, number = 5, speed = 0.5 }, name == "arrow" and 1 or 0.2)
            local picture = see { lamps = 1, columns = 31, rows = 31 }
            local corner = picture[1] + picture[31] + picture[31 * 31]
            T.check("LUM-55" .. i .. " dessin " .. name .. " : dans le panneau, ni vide ni plein", picture.mean > 0.03 and picture.mean < 0.75 and corner < 0.05, picture.mean .. " " .. corner)
        end
        -- Le décompte change de chiffre à chaque tour.
        pattern({ pattern = "drawing", drawing = "countdown", number = 3, speed = 1 }, 0.1)
        local BIG = { lamps = 1, columns = 21, rows = 21 }
        local three = see(BIG)
        dbg.replay(1.1) T.frames(1)
        local two = see(BIG)
        dbg.replay(3.1) T.frames(1)
        T.check("LUM-559 trois, deux, puis trois de nouveau", gap(three, two) > 0.9 and gap(three, see(BIG)) < 1e-4, gap(three, two))
        -- Un décalage par appareil : chacun en est à son propre chiffre.
        pattern({ pattern = "drawing", drawing = "countdown", number = 3, speed = 1, plane = "each" }, 0.1)
        local THREE = { lamps = 3, columns = 5, rows = 5, gap = 3 }
        local digits, one, two = see(THREE), 0, 0
        for i = 1, 25 do one = math.max(one, math.abs(digits[i] - digits[25 + i])) end
        set("m", { spread = 1 })
        dbg.replay(3.1) T.frames(1)
        digits = see(THREE)
        for i = 1, 25 do two = math.max(two, math.abs(digits[i] - digits[25 + i])) end
        T.check("LUM-561 un décalage par appareil : ensemble sans lui, chacun son chiffre avec lui", one == 0 and two > 0.9, one .. " " .. two)
        sound("LUM-560")
    end },

    { "Morse", function()
        empty()
        pattern({ pattern = "morse", words = "SOS", speed = 0.25 }, 0)
        local read = ""
        for i = 0, 26 do
            dbg.replay(i * 0.5 + 0.2) T.frames(1)
            read = read .. (see { lamps = 1 } [1] > 0.5 and "#" or ".")
        end
        T.equal("LUM-565 SOS : trois points, trois traits, trois points", read, "#.#.#...###.###.###...#.#.#")
    end },

    { "Couleurs", function()
        empty()
        local function colored(values, at)
            pattern(values, at)
            dbg.set("m", "color.r", 1) dbg.set("m", "color.g", 0) dbg.set("m", "color.b", 0)
            dbg.set("m", "second.r", 0) dbg.set("m", "second.g", 0) dbg.set("m", "second.b", 1)
            dbg.replay(at) T.frames(1)
            return see { lamps = 100, colors = true }
        end
        local list = colored({ pattern = "fill", speed = 0, colors = "place" }, 1)
        T.check("LUM-570 d'une couleur à l'autre selon la place", list[1][1] > 0.98 and list[1][3] < 0.02 and list[100][3] > 0.98 and math.abs(list[50][1] - 0.5) < 0.02, list[50][1])
        list = colored({ pattern = "fill", speed = 0.25, colors = "pass", tail = 0 }, 2)
        T.check("LUM-571 un passage sur deux : la nouvelle couleur recouvre l'ancienne", list[10][1] ~= list[90][1] and list[10][1] + list[10][3] > 0.99 and list[90][1] + list[90][3] > 0.99, list[10][1] .. " " .. list[90][1])
        list = colored({ pattern = "clouds", colors = "level" }, 1)
        local wrong = 0
        for _, c in ipairs(list) do local v = c[1] + c[3] if v > 0.01 then wrong = math.max(wrong, math.abs(c[1] - v * v)) end end
        T.check("LUM-572 selon la clarté : le clair prend la première couleur", wrong < 0.01, wrong)
        -- Les six mélanges, sur du blanc : la couche rouge à moitié forte.
        pattern({ pattern = "fill", speed = 0, level = 0.5 }, 1)
        dbg.set("m", "color.r", 1) dbg.set("m", "color.g", 0) dbg.set("m", "color.b", 0)
        T.frames(1)
        T.near("LUM-574 mélangées une par une ou à la suite, les cellules reçoivent la même lumière", dbg.blends(6000), 0, 2e-5)
        local waited = { multiply = 0.5, replace = 0.5, add = 1, brightest = 1, darkest = 0.5, cut = 0.5 }
        for name, green in pairs(waited) do
            set("m", { blend = name })
            T.frames(1)
            T.near("LUM-573 mélange " .. name .. " à demi-force", see { lamps = 1, colors = true } [1][2], green, 1e-4)
        end
    end },

    { "Ce qui conduit la lumière", function()
        empty()
        -- Un son fabriqué, comme au micro.
        pattern({ pattern = "meter", band = "low", fall = 0 }, 0)
        live()
        T.near("LUM-575 sans son, la jauge est vide", see().mean, 0, 0.02)
        dbg.hear(60, 0.9) T.wait(40)
        local low = see().mean
        set("m", { band = "high" }) T.wait(2)
        T.check("LUM-576 un son grave remplit la jauge des graves, pas celle des aigus", low > 0.4 and see().mean < low * 0.5, low .. " " .. see().mean)
        set("m", { band = "each" }) T.wait(2)
        local tubes = see { lamps = 8, rows = 30 }
        local first, last = 0, 0
        for i = 1, 30 do first, last = first + tubes[i] / 30, last + tubes[210 + i] / 30 end
        T.check("LUM-577 un appareil par bande : le premier entend les graves, le dernier les aigus", first > last + 0.3, first .. " " .. last)
        set("m", { pattern = "spectrum", amount = 1 }) T.wait(2)
        local list = see()
        T.check("LUM-578 spectre : la gauche s'allume, pas la droite", list[8] + list[12] + list[16] > list[90] * 3 + 0.3, list[12] .. " " .. list[90])
        dbg.hear(0, 0)

        -- Le son parcourt l'appareil : ce qui vient de sonner est encore au bout.
        pattern({ pattern = "river", speed = 0.5, band = "low", amount = 1 }, 0)
        live()
        dbg.hear(60, 0.9) pass(2) dbg.hear(60, 0.0001) pass(1.2)
        list = see()
        T.check("LUM-580 mémoire : le son s'éloigne du premier appareil", list[1] < 0.3 and spread(list) > 0.3 and brightest(list) > 20, list[1] .. " " .. spread(list) .. " " .. brightest(list))
        dbg.hear(0, 0)

        -- L'entrée « Hit » : un front montant, un départ.
        pattern({ pattern = "run", drive = "hit", hit_by = "input", speed = 0.5, size = 0.1, tail = 0 }, 0)
        T.frames(2)
        T.near("LUM-581 rien tant qu'aucun coup n'arrive", see().mean, 0, 1e-6)
        dbg.set("m", "hit", 1) T.frames(1)
        local start = beat()
        T.frames(9)
        list = see()
        T.near("LUM-582 un coup lance la tête, qui avance avec le battement", (brightest(list)) / 100, (beat() - start) * 0.5 - 0.1, 0.03)
        T.frames(80)
        T.near("LUM-583 passée, elle ne revient pas tant que l'entrée reste haute", see().mean, 0, 1e-6)
        dbg.set("m", "hit", 0) T.frames(1)

        -- Un clavier.
        pattern({ pattern = "sparkle", drive = "notes", amount = 1, size = 0.3, fall = 2, low_note = 40, high_note = 80 }, 0)
        dbg.replay()
        dbg.midi_ports({ "Clavier d'essai" }, {}) T.wait(5)
        dbg.midi_in(0, 0, 0x90, 40, 120) T.wait(3)
        local left = brightest(see())
        dbg.midi_in(0, 0.05, 0x80, 40, 0) dbg.midi_in(0, 0, 0x90, 80, 120) T.wait_until(function() return see()[100] > 0.5 end, 60)
        list = see()
        T.check("LUM-585 la note grave éclaire un bout, l'aiguë l'autre", left <= 8 and list[98] > 0.5 and list[50] < 0.05, left .. " " .. list[98])
        T.wait(60)
        T.check("LUM-586 une note tenue reste allumée", see()[98] > 0.5, see()[98])
        dbg.midi_in(0, 1, 0x80, 80, 0)
        T.check("LUM-587 relâchée, elle s'éteint, même lecture en pause", T.wait_until(function() return see().mean < 1e-4 end, 400) and dbg.timeline_paused(), see().mean)
        dbg.midi_ports()
        -- La même chose par un lien : note et porte.
        pattern({ pattern = "discs", plane = "front", drive = "notes", size = 0.3, low_note = 40, high_note = 80 }, 0)
        dbg.midi_ports({ "Clavier d'essai" }, {}) dbg.replay() T.wait(4)
        dbg.set("m", "note", 60) dbg.set("m", "gate", 1) T.wait(4)
        list = see()
        local sum, all = 0, 0
        for i, v in ipairs(list) do sum, all = sum + i * v, all + v end
        T.near("LUM-588 une note du milieu, un disque au milieu", sum / math.max(all, 1e-6), 50.5, 1)
        dbg.set("m", "gate", 0)
        dbg.midi_ports()
        sound("LUM-589")
    end },

    { "Un morceau", function()
        empty()
        dbg.music_load("resources/pack/music/regie.ogg")
        T.wait(4)
        T.wait_until(function() local m = dbg.music_info() return m.ready and m.analyzed end, 1800)
        T.wait(4)
        for i, values in ipairs { { pattern = "river", speed = 0.25 }, { pattern = "wave", direction = "from a point", drive = "hit", speed = 0.5, fall = 1 },
                                  { pattern = "meter", band = "each" }, { pattern = "sparkle", drive = "notes", amount = 1, fall = 1 }, { pattern = "run", drive = "sound" } } do
            pattern(values, 64)
            local direct = see()
            dbg.replay(60) T.frames(1)
            for _ = 1, 400 do if beat() >= 64.02 then break end T.frames(1) end
            local walked, at = see(), beat()
            dbg.replay(at) T.frames(1)
            local again = see()
            T.check("LUM-" .. 522 + i .. " " .. values.pattern .. " : la lumière vient du morceau, à ce battement, d'où qu'on arrive", spread(direct) > 0.05 and gap(walked, again) < 0.02, spread(direct) .. " " .. gap(walked, again) .. " " .. at .. " " .. beat())
        end
        dbg.new()
        T.wait(5)
    end },

    { "Deux relectures", function()
        empty()
        local WALL = { lamps = 10, columns = 5, rows = 5, gap = 2 }
        local worst, still = "", ""
        for _, kind in ipairs(KINDS) do
            pattern({ pattern = kind, variety = 0.5, number = 2, spread = 0.03, amount = 0.6, tail = 0.4 }, 33.3)
            T.frames(20)
            local one = see(WALL)
            dbg.set("m", "speed", 1.7) T.frames(7) dbg.set("m", "speed", 0.25)      -- une vitesse changée ne laisse pas de trace
            dbg.replay(33.3) T.frames(21)
            local two = see(WALL)
            if gap(one, two) > 0 then worst = worst .. " " .. kind .. " " .. gap(one, two) end
            T.frames(kind == "morse" and 60 or 17)
            if gap(two, see(WALL)) < 0.01 and kind ~= "spectrum" and kind ~= "meter" and kind ~= "river" then still = still .. " " .. kind end
        end
        T.equal("LUM-600 la même partie rejouée rend la même lumière, au bit près", worst, "")
        T.equal("LUM-601 tous les motifs bougent", still, "")
        sound("LUM-602")
    end },

    { "Une image sur les lumières", function()
        empty()
        local file = T.tmp("quart.png")
        quarter(file)
        local quarter = dbg.pixels({ { 0.25, 0.25 }, { 0.75, 0.25 }, { 0.25, 0.75 }, { 0.75, 0.75 } }, file)
        local bright = {}
        for i, p in ipairs(quarter) do bright[i] = p[1] > 128 and 1 or 0 end
        T.equal("LUM-610 l'image d'essai est claire dans son quart en haut à gauche", table.concat(bright, " "), "1 0 0 0")

        dbg.clear() T.wait(3)
        add("MultiTextureBankNode", "photo", { presets = file, slot_count = "1" })
        add("PictureLightsNode", "p", { fit = "stretch" })
        dbg.link("photo", "slot_0", "p", "picture")
        T.wait(20)
        local PANEL = { lamps = 1, columns = 20, rows = 20, colors = true }
        local function look(how) return dbg.layer("p", how or PANEL) end
        local function corners(list, n) return { list[n * 5 + 6], list[n * 5 + 16], list[n * 15 + 6], list[n * 15 + 16] } end
        local seen = corners(look(), 20)
        local right = true
        for i = 1, 4 do right = right and math.abs(seen[i][1] - bright[i]) < 0.02 end
        T.check("LUM-611 chaque cellule montre l'image à sa place, à l'endroit", right, seen[1][1] .. " " .. seen[2][1] .. " " .. seen[3][1] .. " " .. seen[4][1])
        local wall = dbg.layer("p", { lamps = 2, columns = 10, rows = 20, colors = true })
        T.check("LUM-612 deux panneaux côte à côte se partagent l'image", math.abs(wall[5 * 10 + 5][1] - bright[1]) < 0.02 and math.abs(wall[200 + 5 * 10 + 5][1] - bright[2]) < 0.02, wall[55][1] .. " " .. wall[255][1])
        set("p", { projection = "each" }) T.wait(8)
        wall = dbg.layer("p", { lamps = 3, columns = 20, rows = 20, colors = true })
        local same = 0
        for i = 1, 400 do same = math.max(same, math.abs(wall[i][1] - wall[400 + i][1]), math.abs(wall[i][1] - wall[800 + i][1])) end
        T.check("LUM-613 chaque appareil montre l'image entière", same == 0 and math.abs(wall[20 * 5 + 6][1] - bright[1]) < 0.02, same)
        set("p", { projection = "front", scale = 0.5, beyond = "dark" }) T.wait(8)
        seen = look()
        T.check("LUM-614 à demi-taille, hors de l'image : le noir", seen[1][1] == 0 and seen[400][1] == 0, seen[1][1])
        set("p", { beyond = "untouched" }) T.wait(4)
        T.near("LUM-615 ou ce qui était dessous", look()[1][2], 1, 1e-5)
        set("p", { beyond = "repeat", scale = 0.5 }) T.wait(8)
        seen = look()
        T.check("LUM-616 ou l'image répétée", math.abs(seen[20 * 2 + 3][1] - seen[20 * 12 + 13][1]) < 0.02, seen[43][1] .. " " .. seen[253][1])
        set("p", { scale = 1, turn = 90, beyond = "dark" }) T.wait(8)
        seen = corners(look(), 20)
        T.check("LUM-617 tournée d'un quart vers la gauche, le disque passe en bas", seen[3][1] > 0.95 and seen[1][1] + seen[2][1] + seen[4][1] < 0.05, seen[1][1] .. " " .. seen[3][1])
        set("p", { turn = 0 }) T.wait(8)
        local sharp = look()
        set("p", { soft = 1 }) T.wait(8)
        seen = look()
        local top, before = 0, 0
        for i = 1, 400 do top, before = math.max(top, seen[i][1]), math.max(before, sharp[i][1]) end
        T.check("LUM-618 fondue : le disque pâlit et déborde", before > 0.95 and top < 0.9 and seen[190][1] > sharp[190][1] + 0.02, before .. " " .. top .. " " .. seen[190][1])
        set("p", { soft = 0, takes = "brightness" }) T.wait(8)
        seen = corners(look(), 20)
        T.check("LUM-619 la clarté seule laisse leur couleur aux lampes", math.abs(seen[1][1] - seen[1][3]) < 1e-5, seen[1][1])
        T.check("LUM-620 sans erreur", (dbg.node_error("p") or "") == "", dbg.node_error("p"))

        -- Une image qui bouge : l'export lit l'image du moment, le direct ne l'attend pas.
        dbg.clear() T.wait(3)
        add("NoiseTextureNode", "noise", {})
        add("PictureLightsNode", "p", { contrast = 2 })
        dbg.link("noise", "texture_ready", "p", "picture")
        T.wait(20)
        local WALL = { lamps = 6, columns = 10, rows = 10 }
        dbg.replay(8) T.frames(12)
        local one = dbg.layer("p", WALL)
        dbg.replay() T.wait(30)
        dbg.replay(8) T.frames(12)
        local two = dbg.layer("p", WALL)
        T.check("LUM-625 deux relectures d'une image qui bouge : la même lumière", spread(one) > 0.1 and gap(one, two) == 0, spread(one) .. " " .. gap(one, two))
        dbg.replay()
        os.remove(file)
    end },

    { "De vrais appareils", function()
        empty()
        local file = T.tmp("quart_mur.png")
        quarter(file)
        empty()
        local light = dbg.light
        light.desk { limit = 0 }
        -- Un mur de dalles et une rangée de tubes, bien plus large que lui.
        add("FixtureNode", "mur", { profile = "ereimul/elidy-s", count = 8, layout = "wall", columns = 4, facing = "front", spacing = 0.31, row_spacing = 0.31, ["position.y"] = 80 })
        add("FixtureNode", "tubes", { profile = "bbfx/tube-1m", count = 6, facing = "front", spacing = 1.1, ["position.y"] = 20 })
        T.wait_until(function() return light.cells("mur") and #light.cells("mur") == 200 and #light.cells("tubes") == 96 end, 300)
        local function cells(name)
            local places, colors, out = light.cells(name), light.output(name).cells, {}
            for i, p in ipairs(places) do local c = colors[i] out[i] = { x = p.x, y = p.y, lamp = p.lamp, v = c and math.max(c.x, c.y, c.z) or -1 } end
            return out
        end
        --- Le milieu de ce qui est allumé.
        local function centre(list)
            local sum, all = 0, 0
            for _, c in ipairs(list) do sum, all = sum + c.x * c.v, all + c.v end
            return all > 1e-6 and sum / all or 1e9
        end
        local function sum(list) local all = 0 for _, c in ipairs(list) do all = all + c.v end return all end
        T.wait(4)
        local fullWall, fullTubes = sum(cells("mur")), sum(cells("tubes"))
        add("LightPatternNode", "m", { pattern = "run", direction = "width", speed = 0.25, size = 0.1, tail = 0 })
        dbg.link("m", "light", "mur", "light") dbg.link("m", "light", "tubes", "light")
        dbg.replay(1) T.frames(2)
        local tubes, wall = cells("tubes"), cells("mur")
        local low, high = 1e9, -1e9
        for _, c in ipairs(tubes) do low, high = math.min(low, c.x), math.max(high, c.x) end
        local function head() return low + (high - low) * ((beat() * 0.25) % 1 - 0.05) end
        T.near("LUM-640 la course suit la rangée de tubes, au mètre près de la scène", centre(tubes), head(), (high - low) * 0.03)
        T.near("LUM-640 elle n'est pas encore au mur, plus étroit", sum(wall), 0, fullWall * 0.02)
        dbg.replay(2.2) T.frames(2)
        tubes, wall = cells("tubes"), cells("mur")
        T.near("LUM-641 au milieu, elle éclaire le mur et les tubes au même endroit", centre(wall), centre(tubes), 4)
        T.check("LUM-641 une part du mur seulement", sum(wall) > fullWall * 0.1 and sum(wall) < fullWall * 0.9, sum(wall) / fullWall)
        -- D'appareil en appareil : les dalles d'abord, puis les tubes, dans l'ordre des liens.
        set("m", { direction = "one after the other", size = 0, speed = 1 / 14 })
        dbg.replay(9) T.frames(2)
        tubes, wall = cells("tubes"), cells("mur")
        local most = tubes[1]
        for _, c in ipairs(tubes) do if c.v > most.v then most = c end end
        T.check("LUM-642 au neuvième battement, le deuxième tube : les rangs comptent tous les appareils", most.lamp == 1 and sum(wall) < fullWall * 0.02, tostring(most.lamp) .. " " .. sum(wall))
        dbg.set("m", "enabled", 0) T.frames(2)
        T.near("LUM-643 le nœud éteint, tout se rallume", sum(cells("mur")) + sum(cells("tubes")), fullWall + fullTubes, 1e-2)
        dbg.set("m", "enabled", 1)

        -- Deux couches l'une sur l'autre, dans l'ordre des liens : la seconde retire ce que montre la première.
        set("m", { pattern = "fill", speed = 0, size = 0.3 })
        add("LightPatternNode", "trou", { pattern = "discs", plane = "each", size = 0.4, tail = 0, amount = 0, blend = "cut" })
        dbg.link("trou", "light", "mur", "light")
        T.frames(3)
        wall = cells("mur")
        T.check("LUM-644 une seconde couche troue chaque dalle en son milieu", wall[13].v < 1e-3 and wall[1].v > 0 and wall[25 * 7 + 13].v < 1e-3, wall[13].v .. " " .. wall[1].v)

        -- Le projet gardé puis rouvert rend la même lumière.
        set("m", { pattern = "checks", number = 3, tail = 0.4, plane = "each", colors = "pass" })
        dbg.set("m", "color.g", 0.4)
        dbg.replay(5) T.frames(2)
        local before = cells("mur")
        local path = T.tmp("couches.bbfx-project")
        dbg.replay() dbg.save(path) T.wait(4)
        dbg.new() T.wait(5)
        dbg.load(path) T.wait(10)
        T.wait_until(function() return T.exists("m") and light.cells("mur") ~= nil end, 300)
        T.ready(4)
        dbg.replay(5) T.frames(2)
        local after, wrong = cells("mur"), 0
        for i = 1, math.max(#before, #after) do wrong = math.max(wrong, math.abs((before[i] or { v = 9 }).v - (after[i] or { v = 9 }).v)) end
        T.check("LUM-645 projet rouvert : la même lumière", wrong < 1e-4 and sum(after) > 0, wrong)

        -- Une image sur les deux : son quart clair ne touche que ce qui s'y trouve.
        dbg.replay()
        dbg.unlink("m", "light", "mur", "light") dbg.unlink("m", "light", "tubes", "light") dbg.unlink("trou", "light", "mur", "light")
        add("MultiTextureBankNode", "photo", { presets = file, slot_count = "1" })
        add("PictureLightsNode", "p", { fit = "stretch" })
        dbg.link("photo", "slot_0", "p", "picture") dbg.link("p", "light", "mur", "light") dbg.link("p", "light", "tubes", "light")
        T.wait(20)
        wall = cells("mur")
        local left, right = 0, 0
        for _, c in ipairs(wall) do if c.x < 0 then left = left + c.v else right = right + c.v end end
        T.check("LUM-647 l'image couvre le mur et les tubes ensemble : son disque ne touche que la gauche du mur", left > fullWall * 0.05 and right < fullWall * 0.01 and sum(cells("tubes")) < fullTubes * 0.01, left .. " " .. right .. " " .. sum(cells("tubes")))
        os.remove(path) os.remove(file)
        T.equal("LUM-646 aucune erreur", table.concat(dbg.frame_errors(), " | "), "")
        light.desk { limit = 4 }
        dbg.new() T.wait(4)
    end },

    { "D'un nœud à l'autre", function()
        empty()
        dbg.light.desk { limit = 0 }
        --- Les cellules de ces nœuds, rangées par place, à un quart d'unité près.
        local function near(v) return math.floor(v * 4 + 0.37) end
        local function cells(names)
            local out = {}
            for _, name in ipairs(names) do
                local colors = dbg.light.output(name).cells
                for i, p in ipairs(dbg.light.cells(name)) do
                    local c = colors[i]
                    out[string.format("%d %d %d", near(p.x), near(p.y), near(p.z))] = c and math.max(c.x, c.y, c.z) or -1
                end
            end
            return out
        end
        --- Le plus grand écart entre deux parcs posés aux mêmes places, puis le plus sombre et le plus clair du premier.
        local function compare(one, many)
            local a, b, worst, least, most, count = cells(one), cells(many), 0, 9, -9, 0
            for place, v in pairs(a) do
                worst, least, most, count = math.max(worst, math.abs(v - (b[place] or 9))), math.min(least, v), math.max(most, v), count + 1
            end
            for _ in pairs(b) do count = count - 1 end
            return count == 0 and worst or 9, least, most
        end
        --- « m » conduit le premier parc, « n » le second ; `check(nom, plus grand écart)` pour chaque motif et chaque direction.
        local function shapes(one, many, directions, values)
            local wrong = {}
            for _, kind in ipairs { "run", "wave", "drops", "fill", "bounce", "clouds", "fire", "checks", "discs", "bars" } do
                for _, direction in ipairs(directions) do
                    local how = { pattern = kind, direction = direction, size = 0.2, tail = 0.1, number = 1, speed = 0.25, variety = (kind == "drops" or kind == "fire") and 0.6 or 0 }
                    for key, value in pairs(values or {}) do how[key] = value end
                    set("m", how) set("n", how)
                    dbg.replay(5) T.frames(2)
                    local worst = compare(one, many)
                    if worst > 0.02 then wrong[#wrong + 1] = string.format("%s, %s : %.2f", kind, direction, worst) end
                end
            end
            return table.concat(wrong, " | ")
        end
        local function link(one, many)
            for _, name in ipairs(one) do dbg.link("m", "light", name, "light") end
            for _, name in ipairs(many) do dbg.link("n", "light", name, "light") end
            T.wait_until(function() return #dbg.light.output(one[1]).cells > 0 and #dbg.light.output(many[#many]).cells > 0 end, 300)
        end
        local function stage()
            dbg.replay() dbg.clear() T.wait(4)
            add("LightPatternNode", "m") add("LightPatternNode", "n")
        end

        -- Dix-huit tubes debout, deux par colonne : les deux premiers sont l'un au-dessus de l'autre.
        stage()
        add("FixtureNode", "mur", { profile = "bbfx/tube-2m", count = 18, layout = "wall", columns = 2, facing = "front", spacing = 2.06, row_spacing = 0.9, ["rotation.z"] = 90, ["position.y"] = 0 })
        for i, name in ipairs { "bas", "haut" } do
            add("FixtureNode", name, { profile = "bbfx/tube-2m", count = 9, layout = "column", facing = "front", spacing = 0.9, ["rotation.z"] = 90, ["position.y"] = (i - 1.5) * 41.2 })
        end
        link({ "mur" }, { "bas", "haut" })
        T.equal("LUM-590 un mur empilé donne les formes de ses deux étages", shapes({ "mur" }, { "bas", "haut" }, { "width", "height", "from a point" }), "")
        for _, name in ipairs { "m", "n" } do set(name, { pattern = "drops", direction = "height", size = 0.1, tail = 0.4, number = 1, speed = 0.25, variety = 0.6 }) end
        dbg.replay(5) T.frames(2)
        local columns, sorts, count, different = {}, {}, 0, 0
        for place, v in pairs(cells { "mur" }) do
            local x = place:match("%S+")
            columns[x] = columns[x] or {}
            table.insert(columns[x], string.format("%s : %.2f", place:match("%S+ (%S+)"), v))
        end
        for _, column in pairs(columns) do
            table.sort(column)
            local seen = table.concat(column, ", ")
            count, different, sorts[seen] = count + 1, different + (sorts[seen] and 0 or 1), true
        end
        T.check("LUM-591 à chaque colonne sa goutte", count == 9 and different == 9, count .. " colonnes, " .. different .. " différentes")
        -- Le parc glisse sur le côté : chaque tube garde sa goutte.
        local before, moved = {}, 0
        for i, c in ipairs(dbg.light.output("bas").cells) do before[i] = c.x end
        for _, name in ipairs { "bas", "haut" } do dbg.set(name, "position.x", 13) end
        dbg.replay(5) T.frames(2)
        for i, c in ipairs(dbg.light.output("bas").cells) do moved = math.max(moved, math.abs(c.x - before[i])) end
        T.near("LUM-592 le parc déplacé garde les mêmes gouttes", moved, 0, 0.01)

        -- Un cercle : les places s'y resserrent sur les côtés, et le bord d'une course y reste doux.
        stage()
        add("FixtureNode", "ronde", { profile = "bbfx/par-led", count = 24, layout = "circle", facing = "front", spacing = 1, ["position.y"] = 0 })
        dbg.link("m", "light", "ronde", "light")
        set("m", { pattern = "run", direction = "width", speed = 0.25, size = 0.5, tail = 0 })
        T.wait_until(function() return #dbg.light.output("ronde").cells == 24 end, 300)
        dbg.replay(5)
        local soft = 0
        for _ = 1, 60 do
            T.frames(2)
            for _, v in pairs(cells { "ronde" }) do if v > 0.1 and v < 0.9 then soft = soft + 1 break end end
        end
        T.check("LUM-597 sur un cercle, les lampes se passent la lumière en douceur", soft >= 24, soft .. " images sur 60")

        -- Trois rangées d'un mur de projecteurs, en un nœud ou en trois.
        stage()
        add("FixtureNode", "mur", { profile = "bbfx/par-led", count = 18, layout = "wall", columns = 6, facing = "front", spacing = 0.8, row_spacing = 1.2, ["position.y"] = 0 })
        for i = 1, 3 do add("FixtureNode", "rang" .. i, { profile = "bbfx/par-led", count = 6, layout = "line", facing = "front", spacing = 0.8, ["position.y"] = (2 - i) * 24 }) end
        link({ "mur" }, { "rang1", "rang2", "rang3" })
        T.equal("LUM-593 trois rangées donnent les formes du mur qu'elles composent", shapes({ "mur" }, { "rang1", "rang2", "rang3" }, { "width", "height", "from a point" }), "")

        -- Quarante-huit barres, une tous les huit pas en profondeur : en un nœud, ou un nœud chacune.
        stage()
        add("FixtureNode", "rampe", { profile = "bbfx/tube-2m", count = 48, layout = "grid", columns = 1, facing = "up", row_spacing = 0.4, ["position.y"] = 0 })
        local bars = {}
        for i = 1, 48 do bars[i] = "barre" .. i dbg.create("FixtureNode", bars[i]) end
        T.wait_until(function() return T.exists("barre48") end, 300)
        for i, name in ipairs(bars) do set(name, { profile = "bbfx/tube-2m", count = 1, facing = "up", ["position.y"] = 0, ["position.z"] = (i - 24.5) * 8 }) end
        link({ "rampe" }, bars)
        T.equal("LUM-594 quarante-huit nœuds d'une barre donnent les formes d'un nœud de quarante-huit", shapes({ "rampe" }, bars, { "depth", "from a point" }), "")
        T.equal("LUM-594 de même, barre par barre", shapes({ "rampe" }, bars, { "depth", "one after the other" }, { grain = "fixture" }), "")
        for _, name in ipairs { "m", "n" } do set(name, { pattern = "wave", direction = "depth", grain = "cell", size = 0.2, tail = 0, number = 1, variety = 0 }) end
        dbg.replay(5) T.frames(2)
        local worst, least, most = compare(bars, { "rampe" })
        T.check("LUM-595 l'onde y passe du noir au plein", worst <= 0.02 and least < 0.1 and most > 0.95, string.format("de %.2f à %.2f, écart %.3f", least, most, worst))
        T.equal("LUM-596 aucune erreur", table.concat(dbg.frame_errors(), " | "), "")
        dbg.replay()
        dbg.clear()
        dbg.light.desk { limit = 4 }
    end },

    { "Vitesse", timed = true, function()
        empty()
        local BIG = { lamps = 160, columns = 25, rows = 5, gap = 3, times = 12, quiet = true }
        local slow = ""
        local function best()
            local least = 1e9
            for _ = 1, 3 do least = math.min(least, dbg.layer("m", BIG).milliseconds) T.frames(1) end
            return least
        end
        local worst, which = 0, ""
        for _, kind in ipairs(KINDS) do
            local matters = kind == "clouds" and { "soft", "veins", "cells", "sheets" } or { "soft" }
            for _, matter in ipairs(matters) do
                pattern({ pattern = kind, matter = matter, variety = 0.5, number = 3, spread = 0.01, tail = 0.4, iris = 0.9, colors = "place" }, 20)
                local took = best()
                print(string.format("  MESURE %s %s : %.2f ms pour 20 000 cellules", kind, kind == "clouds" and matter or "", took))
                if took > worst then worst, which = took, kind .. " " .. matter end
            end
        end
        T.timed("LUM-630 vingt mille cellules en moins de 1,5 ms, motif le plus lent compris", worst < 1.5 * T.unhurried, string.format("%s : %.2f ms%s", which, worst, slow))
        dbg.replay()
        add("NoiseTextureNode", "noise", {})
        add("PictureLightsNode", "p", { contrast = 1.5, turn = 20, beyond = "mirror" })
        dbg.link("noise", "texture_ready", "p", "picture")
        T.wait(20)
        local least = 1e9
        for _ = 1, 3 do least = math.min(least, dbg.layer("p", BIG).milliseconds) T.wait(1) end
        print(string.format("  MESURE image : %.2f ms pour 20 000 cellules", least))
        T.timed("LUM-631 une image lue par vingt mille cellules en moins de 1,5 ms", least < 1.5 * T.unhurried, least)
        -- En direct, l'image réduite revient d'elle-même : le nœud n'attend jamais la carte.
        local light = dbg.light
        light.measure(true)
        local node = 1e9
        for _ = 1, 3 do
            dbg.perf_clear()
            T.wait(60)
            for _, line in ipairs(dbg.perf_report().lines) do if line.kind == "node" and line.name == "p" then node = math.min(node, line.cpu) end end
        end
        print(string.format("  MESURE nœud Image en direct : %.3f ms par image", node))
        T.timed("LUM-632 en direct, relire l'image coûte moins de 0,3 ms", node < 0.3, node)
        -- Relire des points fait partir la carte plus tôt ; elle attend ensuite le processeur. Ce temps-là n'est pas du travail : compté,
        -- il ferait baisser la finesse de l'image (résolution adaptative) sans raison.
        dbg.create("LuaAnimationNode", "calcul") T.wait(5)
        dbg.write_code("calcul", "local over = os.clock() + 0.006 while os.clock() < over do end") T.wait(5)
        local function card()
            local least = 1e9
            for _ = 1, 3 do dbg.perf_clear() T.wait(40) least = math.min(least, dbg.perf_report().gpu.median) end
            return least
        end
        local reading, busy = card(), dbg.perf_report().cpu.median
        dbg.set("p", "enabled", 0) T.wait(5)
        local still = card()
        print(string.format("  MESURE carte : %.2f ms en relisant une image, %.2f sans, calcul %.2f ms", reading, still, busy))
        T.check("LUM-634 le processeur travaille pendant ce temps", busy > 5, busy)
        T.timed("LUM-634 l'attente de la carte n'est pas comptée comme du travail", reading - still < 2, reading - still)
        dbg.set("p", "enabled", 1)

        -- Le vrai chemin : vingt mille cellules posées par des nœuds d'appareils, deux couches.
        dbg.clear() T.wait(4)
        light.desk { limit = 0 }
        for i = 1, 8 do
            add("FixtureNode", "mur" .. i, { profile = "ereimul/elidy-wall", count = 12, layout = "wall", columns = 6, facing = "front", spacing = 0.9, row_spacing = 0.9, ["position.y"] = 40 + i * 10, ["position.z"] = -10 * i })
        end
        T.wait(20)
        -- Cinq cents appareils au plus par scène : de grands panneaux, pour avoir vraiment le compte.
        local cells = 0
        for i = 1, 8 do cells = cells + #dbg.light.output("mur" .. i).cells end
        T.check("LUM-633 vingt mille cellules allumées", cells >= 20000, cells)
        local function price()
            local least = 1e9
            for _ = 1, 3 do
                dbg.perf_clear()
                T.wait(60)
                local sum = 0
                for _, line in ipairs(dbg.perf_report().lines) do if line.kind == "node" then sum = sum + line.cpu end end
                least = math.min(least, sum)
            end
            return least
        end
        local bare = price()
        add("LightPatternNode", "m", { pattern = "clouds", size = 0.4, speed = 0.25 })
        add("LightPatternNode", "n", { pattern = "wave", size = 0.3, blend = "add", level = 0.5 })
        for i = 1, 8 do dbg.link("m", "light", "mur" .. i, "light") dbg.link("n", "light", "mur" .. i, "light") end
        T.wait(10)
        local dressed = price()
        light.measure(false)
        print(string.format("  MESURE vrai parc : %d cellules sans couche %.2f ms, avec deux couches %.2f ms", cells, bare, dressed))
        T.timed("LUM-633 deux couches sur vingt mille vraies cellules : moins de 4 ms de plus", dressed - bare < 4 * T.unhurried, dressed - bare)
        light.desk { limit = 4 }
    end },
}
