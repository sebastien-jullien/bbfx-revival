-- v390_lumiere_motifs.lua — motifs de lumière : ce que la relecture a trouvé, un essai par défaut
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
    if T.exists("m") then dbg.clear() T.wait_until(function() return not T.exists("m") end, 100) end
    add("LightPatternNode", "m", values)
    dbg.replay(beat or 0)
    T.frames(1)
end
local function beat() return dbg.get("time", "beat") end
local function pass(beats)
    local from = beat()
    T.wait_until(function() return beat() >= from + beats end, 2000)
end
local ROW = { lamps = 100, cell = 2 }
local function see(how) return dbg.layer("m", how or ROW) end
local function brightest(list)
    local at, most = 1, -1
    for i, v in ipairs(list) do if v > most + 1e-5 then at, most = i, v end end
    return at, most
end
local function spread(list)
    local low, high = 1e9, -1e9
    for _, v in ipairs(list) do low, high = math.min(low, v), math.max(high, v) end
    return high - low
end
--- L'écart moyen entre deux relevés.
local function drift(a, b)
    local sum = 0
    for i = 1, #a do sum = sum + math.abs(a[i] - b[i]) end
    return sum / math.max(#a, 1)
end
--- La part d'un relevé qui revient à un appareil de `cells` cellules.
local function lampMean(list, lamp, cells)
    local sum = 0
    for i = 1, cells do sum = sum + list[(lamp - 1) * cells + i] end
    return sum / cells
end
--- Un coup par l'entrée « Hit ».
local function strike() dbg.set("m", "hit", 1) T.frames(1) dbg.set("m", "hit", 0) T.frames(1) end
--- Le pas d'une image ordinaire, puis celui de l'image où ces réglages changent.
local function stepWith(values, how)
    local before = see(how)
    T.frames(1)
    local usual = see(how)
    set("m", values)
    T.frames(1)
    return drift(before, usual), drift(usual, see(how))
end
local function hidden(name)
    for _, def in ipairs(dbg.param_defs("m")) do if def.name == name then return def.hidden end end
    return nil
end

return T.parts {
    { "Un réglage tourné en jouant", function()
        empty()
        local CURTAIN = { lamps = 20, rows = 40, gap = 4 }
        pattern({ pattern = "clouds", direction = "width", size = 0.5, speed = 0.5 }, 200)
        local usual, turned = stepWith({ size = 0.505 })
        T.check("FIX-3901 la taille des nuages change sans refaire tout leur chemin", turned < usual * 2 + 0.03, usual .. " " .. turned)
        pattern({ pattern = "clouds", direction = "width", size = 0.5, speed = 0.5 }, 200)
        usual, turned = stepWith({ speed = -0.5 })
        T.check("FIX-3902 à l'envers, les nuages repartent d'où ils sont", turned < usual * 2 + 0.03, usual .. " " .. turned)
        pattern({ pattern = "drops", variety = 0.5, speed = 0.5, tail = 0.4 }, 200)
        usual, turned = stepWith({ variety = 0.505 }, CURTAIN)
        T.check("FIX-3903 la variété écarte les gouttes sans les redistribuer", turned < usual * 2 + 0.03, usual .. " " .. turned)
        -- La matière se répète juste là où son chemin est replié : 2 048 cases, soit 1 228,8 tours à la taille 1.
        for _, matter in ipairs { "soft", "veins", "cells", "sheets" } do
            local function most(from, images)
                pattern({ pattern = "clouds", matter = matter, direction = "width", size = 1, speed = 1 }, from)
                local before, worst = see(), 0
                for _ = 1, images do T.frames(1) local now = see() worst = math.max(worst, drift(before, now)) before = now end
                return worst
            end
            local far, fold = most(600, 60), most(1228.7, 10)       -- loin du repli, puis dessus
            T.check("FIX-3912 " .. matter .. " : aucun saut au repli", fold < 1.5 * far + 0.02 and beat() > 1228.9, fold .. " " .. far .. " " .. beat())
        end
        T.equal("FIX-3900 aucune erreur", table.concat(dbg.frame_errors(), " | "), "")
    end },

    { "La place des cellules", function()
        empty()
        pattern({ pattern = "run", number = 8, size = 0.1, tail = 0, speed = 0.25 }, 0)
        local most = 0
        for _ = 1, 30 do most = math.max(most, spread(see { lamps = 12 })) T.frames(1) end
        T.check("FIX-3906 huit têtes sur douze cellules se distinguent encore", most > 0.4, most)
        pattern({ pattern = "run", size = 0.1, tail = 0, speed = 0.25 }, 1)
        most = spread(see { lamps = 20, way = "y" })
        T.check("FIX-3907 une colonne de lampes se suit en hauteur", most > 0.5, most)
        pattern({ pattern = "run", direction = "along the fixture", size = 0.1, tail = 0, speed = 0.5 }, 0)
        most = 0
        for _ = 1, 60 do local list = see { lamps = 1, columns = 10 } most = math.max(most, math.abs(list[1] - list[10])) T.frames(1) end
        T.check("FIX-3908 le long de l'appareil, le bout n'est pas le début", most > 0.5, most)
        pattern({ pattern = "fill", speed = 0, iris = 0.99 }, 0)
        local list = see { lamps = 1, columns = 40, rows = 10 }
        T.check("FIX-3914 un iris presque ouvert laisse voir tout un panneau large", list.mean > 0.8, list.mean)
        pattern({ pattern = "fill", speed = 0, iris = 0 }, 0)
        T.near("FIX-3914 fermé, plus rien", see().mean, 0, 0.02)
        pattern({ pattern = "fill", fill_by = "snake", direction = "one after the other", speed = 0, amount = 0.5 }, 0)
        list = see { lamps = 6, rows = 10, gap = 4 }
        T.check("FIX-3924 en serpentin, un appareil se remplit après l'autre", lampMean(list, 1, 10) > 0.9 and lampMean(list, 6, 10) < 0.1, lampMean(list, 1, 10) .. " " .. lampMean(list, 6, 10))
        pattern({ pattern = "run", speed = -0.25, phase = 0.25, size = 0, tail = 0 }, 2)
        T.near("FIX-3927 à l'envers, la phase va dans le même sens que la tête", (brightest(see()) - 0.5) / 100, (1 - (beat() * 0.25 - 0.25)) % 1, 0.021)
        pattern({ pattern = "fill", direction = "width", speed = 0, amount = 0.6 }, 0)
        local still = see { lamps = 1 } [1]
        set("m", { ["center.x"] = 2 }) T.frames(1)
        T.near("FIX-3928 une lampe seule ne bascule pas quand le milieu bouge un peu", see { lamps = 1 } [1], still, 0.35)
        for _, kind in ipairs { "sparkle", "clouds" } do
            pattern({ pattern = kind, direction = "width", mirror = "halves", speed = 0.25, amount = 0.5 }, 3)
            list = see()
            local wrong = 0
            for i = 1, 50 do wrong = math.max(wrong, math.abs(list[i] - list[101 - i])) end
            T.check("FIX-3923 " .. kind .. " : les deux moitiés sont en miroir", wrong < 0.01 and spread(list) > 0.2, wrong .. " " .. spread(list))
        end
    end },

    { "Les coups et les notes", function()
        empty()
        pattern({ pattern = "fill", drive = "hit", hit_by = "input", speed = 0.5, fall = 0.5 }, 0)
        strike() T.frames(80)
        T.check("FIX-3904 un coup remplit tout, et la lumière reste", see().mean > 0.95, see().mean)
        pattern({ pattern = "run", drive = "hit", hit_by = "input", direction = "along the fixture", spread = -0.1, speed = 0.5, size = 0.3, tail = 0 }, 0)
        strike() T.frames(3)
        local list = see { lamps = 10, rows = 10, gap = 4 }
        T.check("FIX-3909 un étalement sous zéro fait partir le dernier d'abord", lampMean(list, 10, 10) > 0.03 and lampMean(list, 1, 10) < 1e-4, lampMean(list, 1, 10) .. " " .. lampMean(list, 10, 10))
        pattern({ pattern = "discs", plane = "front", drive = "notes", size = 0.3, low_note = 40, high_note = 80, note = 80 }, 0)
        dbg.set("m", "note", 80) dbg.set("m", "gate", 1) T.frames(3)
        list = see { lamps = 1, columns = 40, rows = 10 }
        local at, most = brightest(list)
        T.check("FIX-3915 la note la plus aiguë éclaire le bord du panneau", most > 0.3 and (at - 1) % 40 + 1 > 34, at .. " " .. most)
        dbg.set("m", "gate", 0)
        pattern({ pattern = "run", drive = "hit", hit_by = "input", speed = 0.1, size = 0.2, tail = 0 }, 0)
        strike() T.frames(20)
        local lit = see().mean
        dbg.set("m", "enabled", 0) T.frames(10) dbg.set("m", "enabled", 1) T.frames(2)
        T.check("FIX-3919 rallumé, le motif ne reprend pas un coup d'avant", lit > 0.01 and see().mean < 1e-4, lit .. " " .. see().mean)
        -- Deux coups serrés : du noir entre les deux têtes.
        pattern({ pattern = "run", drive = "hit", hit_by = "input", speed = 0.5, size = 0.02, tail = 0.5 }, 0)
        strike() T.frames(4) strike() T.frames(16)
        list = see()
        local front = 100
        while front > 1 and list[front] < 0.6 do front = front - 1 end
        local low, hole = 1, front
        for i = front - 1, math.max(front - 14, 1), -1 do if list[i] < low then low, hole = list[i], i end end
        local behind = 0
        for i = math.max(hole - 6, 1), hole do behind = math.max(behind, list[i]) end
        T.check("FIX-3931 la nouvelle tête se détache de la traîne d'avant", low < 0.6 and behind > 0.7 and front > hole, low .. " " .. behind .. " " .. hole .. " " .. front)
    end },

    { "Le temps et le son", function()
        empty()
        pattern({ pattern = "morse", words = "T", drive = "section", speed = 1 }, 20)
        local first = see { lamps = 1 } [1]
        dbg.replay(28) T.frames(1)
        T.check("FIX-3917 un mot en morse tient dans la partie, du début", first > 0.9 and see { lamps = 1 } [1] < 0.1, first .. " " .. see { lamps = 1 } [1])
        pattern({ pattern = "drawing", drawing = "countdown", number = 25, speed = 1, size = 1 }, 0.1)
        local ten = see { lamps = 1, columns = 9, rows = 9 }
        dbg.replay(0.6) T.frames(1)
        T.check("FIX-3930 vingt-cinq se lit en deux chiffres", drift(ten, see { lamps = 1, columns = 9, rows = 9 }) > 0.05, drift(ten, see { lamps = 1, columns = 9, rows = 9 }))
        -- Les barres : chacune garde sa couleur d'un tour à l'autre.
        pattern({ pattern = "bars", number = 4, size = 0.5, tail = 0, speed = 0.25, colors = "pass" }, 0)
        for key, value in pairs { ["color.r"] = 1, ["color.g"] = 0, ["color.b"] = 0, ["second.r"] = 0, ["second.g"] = 0, ["second.b"] = 1 } do dbg.set("m", key, value) end
        dbg.replay(0) T.frames(1)
        local function red()
            local all = {}
            for i, c in ipairs(see { lamps = 100, cell = 2, colors = true }) do all[i] = c[1] end
            return all
        end
        local before, worst = red(), 0
        for _ = 1, 150 do T.frames(1) local now = red() worst = math.max(worst, drift(before, now)) before = now end
        T.check("FIX-3925 une barre garde sa couleur en avançant", worst < 0.15, worst)
        -- Une goutte partie finit sa chute, même si le son s'arrête.
        pattern({ pattern = "drops", drive = "sound", band = "low", amount = 1, speed = 0.25, variety = 0 }, 0)
        dbg.replay() dbg.timeline_paused(false) T.wait(3)
        dbg.hear(60, 0.9) pass(3) dbg.hear(60, 0.0001) pass(0.7)
        local list = see { lamps = 10, rows = 40, gap = 4 }
        T.check("FIX-3921 le son arrêté, les gouttes parties tombent encore", list.mean > 0.01, list.mean)
        dbg.hear(0, 0)
        T.equal("FIX-3933 aucune erreur", table.concat(dbg.frame_errors(), " | "), "")
    end },

    { "Les réglages montrés", function()
        empty()
        pattern({}, 0)
        local wrong = {}
        for _, case in ipairs {
            { { pattern = "clouds", plane = "front" }, "variety", true }, { { pattern = "clouds", plane = "each" }, "variety", false },
            { { pattern = "checks", plane = "front" }, "direction", false }, { { pattern = "run", plane = "front" }, "direction", false },
            { { pattern = "discs", drive = "hit", ring = true }, "size", true }, { { pattern = "discs", drive = "time", ring = false }, "size", false },
            { { pattern = "drops", drive = "hit" }, "number", true }, { { pattern = "drops", drive = "time" }, "number", false },
            { { pattern = "fill", drive = "time", fill_by = "random" }, "number", true }, { { pattern = "fill", fill_by = "stacked" }, "number", false },
            { { pattern = "run", direction = "around" }, "twist", false }, { { pattern = "run", direction = "width" }, "twist", true },
            { { pattern = "meter", band = "low" }, "order", true }, { { pattern = "meter", band = "each" }, "order", false },
        } do
            set("m", case[1])
            T.frames(2)
            if hidden(case[2]) ~= case[3] then wrong[#wrong + 1] = case[1].pattern .. " " .. case[2] end
        end
        T.equal("FIX-3922 l'Inspecteur ne montre que ce qui agit", table.concat(wrong, ", "), "")
    end },

    { "L'image du spectacle", function()
        empty()
        dbg.replay()
        add("PictureLightsNode", "p", { reads = "scene", fit = "stretch" })
        T.wait(30)
        local list = dbg.layer("p", { lamps = 1, columns = 32, rows = 18 })
        T.check("FIX-3932 la grille de l'éditeur n'allume pas les lampes", spread(list) < 0.02, spread(list))
    end },
}
