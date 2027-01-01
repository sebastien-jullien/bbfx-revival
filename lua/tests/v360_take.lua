-- v360_take.lua — enregistrer ce qu'on joue et le retrouver à l'identique (OBJ-360-720 à 722).

local T = require "tests.harness"

local PORTS = { { "calcul", "a" }, { "calcul", "b" }, { "cube", "position.x" }, { "cube", "enabled" }, { "eclat", "in_max" } }

local function state_now()
    local s = dbg.show_state()
    local row = { beat = s.beat, paused = s.paused, scene = s.scene, shot = s.shot }
    for _, p in ipairs(PORTS) do row[p[1] .. "." .. p[2]] = dbg.get(p[1], p[2]) end
    row.pad = dbg.trigger_active(0, 4)
    row.chord = dbg.chord_active("Verse")
    return row
end

--- Compte les images de `a` dont l'état n'a pas été vu dans `b` au même endroit de la prise, à 40 ms près :
--- les deux n'ont pas été dessinées aux mêmes instants.
local function differences(a, b, keys)
    local bad, first, at = 0, nil, 1
    local why = {}
    for i, row in ipairs(a) do
        while at < #b and b[at].time < row.time - 0.04 do at = at + 1 end
        local fits, off = false, nil
        for j = math.max(1, at - 1), #b do
            if b[j].time > row.time + 0.04 and j > at then break end
            local same = true
            for _, k in ipairs(keys) do
                local x, y = row[k], b[j][k]
                local equal = x == y or type(x) == "number" and type(y) == "number" and math.abs(x - y) < 1e-3
                if not equal then off = off or string.format("%s %s / %s", k, x, y) end
                same = same and equal
            end
            fits = fits or same
        end
        if not fits then
            bad = bad + 1
            first = first or i
            if #why < 6 then why[#why + 1] = string.format("%.3f s : %s", row.time, off) end
        end
    end
    return bad, first, table.concat(why, " | ")
end

local KEYS = { "calcul.a", "calcul.b", "cube.position.x", "cube.enabled", "eclat.in_max", "pad", "chord", "scene", "shot", "paused" }
local FILE = T.tmp("prise.bbfx-session")
local gestures

local made = 0      -- réglages touchés pendant la prise
local function touch(...)
    made = made + 1
    dbg.set(...)
end

--- Joue une prise d'une vingtaine de secondes : gestes continus, boutons, pads, scène, pause, saut.
local function perform()
    local rows, from = {}, dbg.steady()
    local function run(seconds, each)
        local start = dbg.steady()
        while dbg.steady() - start < seconds do
            if each then each((dbg.steady() - start) / seconds) end
            T.wait(1)
            local row = state_now()
            row.time = dbg.take_state().time
            table.insert(rows, row)
        end
    end
    run(0.5)
    run(2.0, function(p) touch("calcul", "a", math.sin(p * 9) * 4) end)
    run(0.4)
    touch("calcul", "b", 3)
    dbg.trigger_fire(0, 4)
    run(0.8)
    run(1.5, function(p) touch("cube", "position.x", p * 30) end)
    dbg.scene_show("Autre", 0)
    run(1.0)
    dbg.shot_play("plan")
    run(0.7)
    dbg.timeline_paused(true)
    run(1.0, function(p) touch("eclat", "in_max", 1 + p) end)
    dbg.timeline_paused(false)
    run(0.8)
    dbg.seek(32)
    run(0.8)
    touch("cube", "enabled", 0)
    run(0.5)
    dbg.trigger_fire(0, 4)
    dbg.scene_show("", 0)
    dbg.seek(2)
    run(1.2, function(p) touch("calcul", "a", 4 - p * 8) end)
    run(0.3)
    return rows, dbg.steady() - from
end

local function scene()
    dbg.new()
    T.wait(4)
    dbg.create("MathNode", "calcul")
    dbg.create("MapperNode", "eclat")
    dbg.create("SceneObjectNode", "cube")
    dbg.create("SceneObjectNode", "ailleurs")
    dbg.create("ShotNode", "plan")
    dbg.create("LFONode", "vague")
    dbg.create("MathNode", "suite")
    T.wait(6)
    dbg.link("vague", "out", "suite", "a")
    dbg.scene_make("Autre", { "ailleurs" })
    T.wait(6)
    dbg.trigger_set_action(0, 4, "chord:Verse")
    T.wait(2)
end

local before, ended     -- ce qui a été joué, et le battement où la prise s'est arrêtée
return T.parts({
    { "Enregistrer", function()
        scene()
        dbg.seek(0)
        dbg.timeline_paused(false)
        T.wait(3)
        T.check("TAK-001 l'enregistrement commence", dbg.take_record(FILE))
        before = perform()
        dbg.take_finish()
        T.wait(2)
        ended = dbg.show_state().beat
        local file, count, linked = io.open(FILE, "r"), 0, 0
        local kinds = {}
        for line in file:lines() do
            count = count + 1
            if line:find('"set":["suite"', 1, true) then linked = linked + 1 end
            for _, k in ipairs({ "set", "pad", "chord", "scene", "shot", "play", "jump", "end" }) do
                if count > 1 and line:find('"' .. k .. '"', 1, true) then kinds[k] = (kinds[k] or 0) + 1 end
            end
        end
        file:close()
        T.check("TAK-002 tous les gestes y sont", kinds.set == made and made > 10 and kinds.chord == 2 and not kinds.pad and kinds.scene == 2 and kinds.shot == 1 and kinds.play == 2 and kinds.jump == 2 and kinds["end"] == 1,
            string.format("set %s sur %d pad %s accord %s scene %s shot %s play %s jump %s", kinds.set, made, kinds.pad, kinds.chord, kinds.scene, kinds.shot, kinds.play, kinds.jump))
        T.equal("TAK-003 ce qui bouge seul n'est pas un geste", linked, 0)
    end },

    { "Rejouer", function()
        -- Tout est déréglé avant de rejouer : la prise remet son départ.
        dbg.set("calcul", "a", -50)
        dbg.set("calcul", "b", -50)
        dbg.set("cube", "position.x", -50)
        dbg.seek(90)
        T.wait(5)
        dbg.take_play(FILE)
        T.wait(2)
        local after = {}
        while dbg.take_state().playing and #after < 6000 do
            local row = state_now()
            row.time = dbg.take_state().time
            table.insert(after, row)
            T.wait(1)
        end
        T.check("TAK-010 la prise se rejoue en entier", #after > 60 and #after < 6000 and after[#after].time > before[#before].time - 0.5,
            #after .. " images, jusqu'à " .. after[#after].time .. " s sur " .. before[#before].time)
        local bad, first, why = differences(after, before, KEYS)
        T.check("TAK-011 mêmes valeurs aux mêmes moments", bad <= math.max(2, #after * 0.01), bad .. " images sur " .. #after .. ", la première à " .. tostring(first and after[first].time) .. " — " .. why)
        local worst, where, reach = 0, "", 0.2      -- il faut trouver une image voisine, même quand elles sont longues
        for i = 2, #after do reach = math.max(reach, (after[i].time - after[i - 1].time) * 1.5) end
        for _, row in ipairs(before) do
            local best, seen = 1e9, nil
            for _, other in ipairs(after) do
                if math.abs(other.time - row.time) < reach and other.paused == row.paused then
                    local gap = math.abs((other.beat - row.beat) - (other.time - row.time) * (row.paused and 0 or 2))
                    if gap < best then best, seen = gap, other end
                end
            end
            if best < 1e9 and best > worst then worst, where = best, string.format("à %.3f s : %.3f ; à %.3f s : %.3f%s", row.time, row.beat, seen.time, seen.beat, row.paused and " en pause" or "") end
        end
        T.check("TAK-012 mêmes places du morceau aux mêmes moments", worst < 0.06, worst .. " " .. where)
        T.check("TAK-013 la prise finie laisse la main", dbg.show_state().paused and #dbg.take_state().missing == 0)
        gestures = after
    end },

    { "La main reprend", function()
        dbg.take_play(FILE)
        T.wait(30)
        T.check("TAK-020 elle joue", dbg.take_state().playing)
        dbg.timeline_paused(true)
        T.wait(3)
        local at = dbg.take_state().time
        T.wait(40)
        T.near("TAK-021 en pause elle attend", dbg.take_state().time, at, 0.05)
        dbg.timeline_paused(false)
        T.wait(20)
        T.check("TAK-022 puis continue", dbg.take_state().time > at + 0.1)
        dbg.seek(60)
        T.wait(3)
        T.check("TAK-023 choisir une autre place l'arrête", not dbg.take_state().playing)
    end },

    { "En pistes", function()
        dbg.take_tracks(FILE)
        T.wait(4)
        local lanes = {}
        for _, l in ipairs(dbg.lanes()) do lanes[l.node .. "." .. l.port] = l end
        local a = lanes["calcul.a"]
        T.check("TAK-030 une piste par réglage touché", a and lanes["cube.position.x"] and lanes["cube.enabled"] and not lanes["suite.a"])
        T.check("TAK-031 avec bien moins d'images clés que de valeurs", a and a.keys > 4 and a.keys < 60, a and a.keys)
        -- Le premier passage, avant tout saut, se relit dans les pistes.
        dbg.set("calcul", "a", 0)
        dbg.seek(0)
        dbg.timeline_paused(false)
        local track = {}
        T.wait(2)
        while dbg.show_state().beat < 12 do
            local row = state_now()
            row.time = row.beat
            table.insert(track, row)
            T.wait(1)
        end
        local rows, bad, count, why = before, 0, 0, ""
        local over = ended + 0.05
        -- Entre deux images, une valeur parcourt un intervalle : ceux de la prise et de la piste doivent se toucher.
        local function span(list, i, j, key)
            local low, high = math.huge, -math.huge
            for k = math.max(1, i), math.min(#list, j) do low, high = math.min(low, list[k][key]), math.max(high, list[k][key]) end
            return low, high
        end
        local function apart(i, j, key)
            local a, b = span(rows, i - 1, i + 1, key)
            local c, d = span(track, j, j + 1, key)
            return math.max(0, c - b, a - d)
        end
        for i, row in ipairs(rows) do
            if row.time > 5.6 then break end
            if row.beat > over then     -- plus bas, le dernier passage a remplacé le premier
                count = count + 1
                local j = 1
                while j < #track and track[j + 1].beat <= row.beat do j = j + 1 end
                local near = track[j]
                if apart(i, j, "cube.position.x") + apart(i, j, "calcul.b") > 0.5 then
                    bad = bad + 1
                    if #why < 300 then why = why .. string.format(" | battement %.2f : x %.2f / %.2f, b %.2f / %.2f", row.beat, row["cube.position.x"], near["cube.position.x"], row["calcul.b"], near["calcul.b"]) end
                end
            end
        end
        local same = "TAK-032 les pistes donnent le même résultat"
        if count > 30 then T.check(same, bad == 0, bad .. " images sur " .. count .. why)
        else T.timed(same, false, count .. " images, trop peu pour comparer") end
        dbg.timeline_paused(true)
        dbg.undo()
        T.wait(3)
        T.equal("TAK-033 un seul Ctrl+Z les retire", #dbg.lanes(), 0)
    end },

    { "En vidéo", function()
        if dbg.ffmpeg() == "" then return T.check("TAK-040 sans ffmpeg, rien à vérifier", true) end
        local target = T.tmp("prise.mp4")
        os.remove(target)
        T.check("TAK-040 l'export d'une prise part", dbg.export_part { target = target, width = 320, height = 180, fps = 30, take = FILE })
        T.wait_until(function() return not dbg.exporting() end, 9000)
        local seconds = before[#before].time
        T.near("TAK-041 autant d'images que la prise a duré", dbg.export_frames() / 30, seconds, 0.15)
        local file = io.open(target, "rb")
        T.check("TAK-042 la vidéo est écrite", file ~= nil and file:seek("end") > 20000, dbg.export_error())
        if file then file:close() end
        os.remove(target)
    end },

    { "Prises abîmées et anciennes", function()
        local function put(name, text)
            local path = T.tmp(name)
            local file = io.open(path, "w")
            file:write(text)
            file:close()
            return path
        end
        local cut = put("coupee.bbfx-session", io.open(FILE, "r"):read("a"):sub(1, -200))
        dbg.take_play(cut)
        T.wait(5)
        T.check("TAK-050 une prise interrompue par une panne se rejoue", dbg.take_state().playing)
        dbg.take_stop()
        dbg.take_play(put("fausse.bbfx-session", "ceci n'est pas une prise"))
        T.wait(5)
        T.check("TAK-051 un autre fichier est refusé sans dégât", not dbg.take_state().playing)
        dbg.create("PostProcessNode", "effet")
        T.wait(4)
        dbg.bind_key("effet", "G")
        dbg.take_play(put("ancienne.bbfx-session", '{"t":0.1,"type":"beat"}\n{"t":0.2,"type":"key","code":103,"state":"press"}\n{"t":0.3,"type":"key","code":103,"state":"release"}\n'))
        local lit = dbg.get("effet", "enabled")
        T.wait(60)
        T.check("TAK-052 une prise de la 3.5 rejoue ses touches", dbg.get("effet", "enabled") ~= lit)
        os.remove(cut)
        os.remove(FILE)
    end },
})
