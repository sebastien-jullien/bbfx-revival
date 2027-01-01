-- v360_score.lua — une partition calée sur la mesure (OBJ-360-120 à 126).

local T = require "tests.harness"

local function sections()
    local list = {}
    for i, s in ipairs(dbg.score_json().sections or {}) do list[i] = s end
    return list
end

local function start()
    dbg.new()
    T.wait(4)
    dbg.tempo(120)
end

local function scenes(names)
    for _, name in ipairs(names) do
        dbg.create("SceneObjectNode", "objet_" .. name)
        T.wait(3)
        dbg.scene_make(name, { "objet_" .. name })
        T.wait(4)
    end
end

return T.parts({
    { "Six sections", function()
        start()
        scenes({ "Rouge", "Bleu", "Vert" })
        dbg.create("ShotNode", "plan_a")
        dbg.create("ShotNode", "plan_b")
        dbg.create("StepSequencerNode", "motifs")
        T.wait(5)
        local wanted = {
            { name = "Entrée", bars = 2, scene = "Rouge", shots = { { "plan_a" } }, patterns = { motifs = "A" } },
            { name = "Montée", bars = 2, scene = "Bleu", transition = "crossfade", beats = 4, shots = { { "plan_b", bar = 2 } }, patterns = { motifs = "B" } },
            { name = "Drop", bars = 4, scene = "Vert", transition = "flash", beats = 1, patterns = { motifs = "C" } },
            { name = "Pause", bars = 2 },
            { name = "Drop 2", bars = 4, scene = "Rouge", transition = "wipe", beats = 2 },
            { name = "Fin", bars = 2, scene = "Bleu", transition = "fade_black", beats = 8 },
        }
        bbfx.score.write(wanted)
        T.wait(3)
        T.equal("SCO-001 six sections", #sections(), 6)
        dbg.timeline_paused(true)
        local expect = { "Rouge", "Bleu", "Vert", "Vert", "Rouge", "Bleu" }
        local at = { 4, 14, 20, 34, 50, 63 }
        for i, beat in ipairs(at) do
            dbg.seek(beat)
            T.wait(3)
            T.equal("SCO-002 " .. wanted[i].name .. " montre sa scène", dbg.scene_mix().to, expect[i])
            T.equal("SCO-003 " .. wanted[i].name .. " est la section jouée", dbg.score_section(), wanted[i].name)
        end
        for i, pattern in ipairs({ "A", "B", "C" }) do
            dbg.seek(at[i])
            T.wait(3)
            T.equal("SCO-004 le motif de la section " .. i, dbg.get_param("motifs", "pattern"), pattern)
        end
        -- Les plans partent à leur mesure, en lecture.
        dbg.seek(1)
        dbg.timeline_paused(false)
        T.wait(4)
        T.equal("SCO-005 premier plan", dbg.show_state().shot, "plan_a")
        T.wait_until(function() return dbg.show_state().beat > 12.2 end, 900)
        T.equal("SCO-006 le deuxième à la mesure dite", dbg.show_state().shot, "plan_b")
        dbg.timeline_paused(true)
    end },

    { "Édition annulable", function()
        local before = dbg.score_text()
        dbg.score_edit("duplicate", 3)
        T.wait(3)
        local list = sections()
        T.equal("SCO-010 dupliquer", #list, 7)
        dbg.score_edit("place", 1, 0, 1)
        T.wait(2)
        T.equal("SCO-011 raccourcir", sections()[1].bars, 1)
        dbg.score_edit("rename", 1, 0, 0, "Prologue")
        T.wait(2)
        T.equal("SCO-012 renommer", sections()[1].name, "Prologue")
        dbg.score_edit("erase", 7)
        T.wait(2)
        T.equal("SCO-013 supprimer", #sections(), 6)
        dbg.score_edit("insert", 0, 40, 4, "Rappel")
        T.wait(2)
        T.equal("SCO-014 ajouter", #sections(), 7)
        for i = 2, 7 do
            local a, b = sections()[i - 1], sections()[i]
            if b.bar < a.bar + a.bars then T.check("SCO-015 sans chevauchement", false, a.name .. " et " .. b.name) end
        end
        for _ = 1, 5 do dbg.undo() T.wait(2) end
        -- Les mêmes gestes à la souris, dans la timeline.
        dbg.focus_panel("Timeline")
        dbg.timeline_view(0, 8)
        T.wait(6)
        local function drag(from, to)
            dbg.mouse(from[1], from[2], false) T.wait(3)
            dbg.mouse(from[1], from[2], true) T.wait(3)
            for i = 1, 8 do dbg.mouse(from[1] + (to[1] - from[1]) * i / 8, from[2], true) T.wait(1) end
            dbg.mouse(to[1], from[2], false) T.wait(4)
        end
        local last = sections()[6]
        local here, one = { dbg.section_point("Fin", 0.5) }, { dbg.section_point("Fin", 1.0) }
        if here[1] and one[1] then
            local bar = (one[1] - here[1]) / (last.bars / 2)
            drag(here, { here[1] + 2 * bar })
            T.equal("SCO-017 glisser une section la déplace de deux mesures", sections()[6].bar, last.bar + 2)
            local edge = { dbg.section_point("Fin", 1.0) }
            edge[1] = edge[1] - 2
            drag(edge, { edge[1] + bar })
            T.equal("SCO-018 tirer son bord l'allonge d'une mesure", sections()[6].bars, last.bars + 1)
            dbg.undo() T.wait(2)
            dbg.undo() T.wait(2)
        else
            T.check("SCO-017 la section se trouve à l'écran", false, "section cachée")
        end
        T.equal("SCO-016 cinq Ctrl+Z rendent la partition d'avant", dbg.score_text(), before)
    end },

    { "Motifs", timed = true, function()
        start()
        dbg.create("StepSequencerNode", "motifs")
        T.wait(4)
        -- Piste 1 : tous les quatre pas ; piste 2 : contretemps faible ; piste 3 : pas décalés par le swing.
        dbg.set_param("motifs", "grid_A", "9000900090009000\n0040004000400040\n0900090009000900")
        dbg.set_param("motifs", "swing", "0.5")
        local seen
        local judged = T.sampled("SCO-020 à 023 les motifs", 0.2, function()       -- un pas dure un quart de temps
            seen = { {}, {}, {} }
            dbg.timeline_paused(true)
            dbg.seek(0)
            dbg.timeline_paused(false)
            T.wait(2)
            local last, before, longest = {}, dbg.show_state().beat, 0
            for t = 1, 3 do last[t] = dbg.get("motifs", "track_" .. t) end
            while before < 8 do
                T.wait(1)
                local beat = dbg.show_state().beat
                for t = 1, 3 do
                    local v = dbg.get("motifs", "track_" .. t)
                    if v > last[t] + 0.02 then table.insert(seen[t], { beat, v, beat - before }) end
                    last[t] = v
                end
                before, longest = beat, math.max(longest, beat - before)
            end
            dbg.timeline_paused(true)
            return longest
        end)
        if not judged then return end
        -- Retard du pire coup sur l'image où il devait tomber, nombre de coups, et coup le plus en avance.
        local function late(track, first, step)
            local worst, soonest = 0, step
            for _, hit in ipairs(seen[track]) do
                local off = (hit[1] - first) % step
                worst, soonest = math.max(worst, off - hit[3]), math.min(soonest, off)
            end
            return worst, #seen[track], soonest
        end
        local function strongest(track)
            local most = 0
            for _, hit in ipairs(seen[track]) do most = math.max(most, hit[2]) end
            return most
        end
        local a, na = late(1, 0, 1)
        T.check("SCO-020 un coup par temps, à l'image près", na >= 7 and a < 0.02, na .. " coups, " .. a)
        local b, nb = late(2, 0.5, 1)
        T.check("SCO-021 contretemps", nb >= 7 and b < 0.02, nb .. " coups, " .. b)
        T.check("SCO-022 force par pas", strongest(1) > 0.5 and strongest(2) > 0.3 * strongest(1) and strongest(2) < 0.65 * strongest(1), strongest(2) .. " et " .. strongest(1))
        local delay = 0.5 * 0.125        -- la moitié du décalage d'un triolet
        local c, nc, soonest = late(3, 0.25, 1)
        T.check("SCO-023 le swing retarde un pas sur deux", nc >= 7 and soonest > delay - 0.01 and c < delay + 0.02, soonest .. " et " .. c .. " pour " .. delay)
    end },

    { "Tops", function()
        start()
        dbg.create("MathNode", "calcul")
        T.wait(4)
        bbfx.score.write({ { name = "Un", bars = 2 }, { name = "Deux", bars = 2 } }, {
            { "set_param:calcul.a=3", beat = 2 },
            { "set_param:calcul.b=5", section = "Deux", bar = 2 },
        })
        dbg.set("calcul", "a", 0)
        dbg.set("calcul", "b", 0)
        dbg.seek(0)
        dbg.timeline_paused(false)
        local a, b
        local before = dbg.show_state().beat
        while before < 14 do
            T.wait(1)
            local beat = dbg.show_state().beat
            if not a and dbg.get("calcul", "a") == 3 then a = { before, beat } end
            if not b and dbg.get("calcul", "b") == 5 then b = { before, beat } end
            before = beat
        end
        dbg.timeline_paused(true)
        -- Le moment voulu est dans l'image où le top est parti.
        local function lands(id, image, beat)
            T.check(id, image and image[1] <= beat + 0.01 and image[2] >= beat - 0.01, image and string.format("image du temps %.3f à %.3f, attendu %d", image[1], image[2], beat))
        end
        lands("SCO-030 un top sur un temps", a, 1)             -- le deuxième temps
        lands("SCO-031 un top dans une section", b, 12)
        dbg.music_load("resources/pack/music/regie.ogg")
        T.wait_until(function() return dbg.music_info().analyzed end, 900)
        bbfx.score.write({ { name = "Tout", bars = 60 } }, { { "set_param:calcul.a=9", on = "kick", section = "Tout" } })
        dbg.set("calcul", "a", 0)
        dbg.seek(0)
        T.wait(2)
        local first = bbfx.music.getMap().kicks[1][1]
        dbg.seek(math.max(0, first * 126 / 60 - 2))
        dbg.timeline_paused(false)
        local at
        for _ = 1, 400 do
            T.wait(1)
            if dbg.get("calcul", "a") == 9 then at = dbg.music_info().seconds break end
        end
        dbg.timeline_paused(true)
        T.near("SCO-032 un top sur un coup détecté", at or -1, first, 0.05)
    end },

    { "Sauts à la mesure", function()
        start()
        bbfx.score.write({ { name = "Un", bars = 4 }, { name = "Deux", bars = 4 }, { name = "Trois", bars = 4 } })
        dbg.seek(1.5)
        dbg.timeline_paused(false)
        T.wait(2)
        bbfx.score.jump("Trois")
        -- L'image du saut va de la fin de la mesure au début de « Trois » : à elles deux, une durée d'image.
        local before, after, step, tempo = 0, nil, 0, dbg.show_state().bpm / 60
        local clock = dbg.steady()
        for _ = 1, 400 do
            local beat, now = dbg.show_state().beat, dbg.steady()
            step = math.max(step, (now - clock) * tempo)
            if beat > 30 then after = beat break end
            if beat > before then step = math.max(beat - before, (now - clock) * tempo) end
            before, clock = beat, now
            T.wait(1)
        end
        T.check("SCO-040 le saut attend la fin de la mesure", before < 4.01 and after and after > 31.99 and (4 - before) + (after - 32) < step + 0.05,
            before .. " puis " .. tostring(after) .. ", image de " .. step .. " temps")
        T.equal("SCO-041 et arrive à la section", dbg.score_section(), "Trois")
        T.check("SCO-042 une section inconnue est refusée", not pcall(bbfx.score.jump, "Rien"))
        dbg.timeline_paused(true)
    end },

    { "Écrite en Lua", function()
        start()
        scenes({ "Rouge", "Bleu" })
        bbfx.score.write({ { name = "Un", bars = 3, scene = "Rouge" }, { name = "Deux", bar = 6, bars = 2, scene = "Bleu", transition = "zoom", beats = 2 } },
            { { "panic:", section = "Deux", bar = 2 } })
        local text, saved = dbg.score_text(), T.tmp("partition.bbfx-project")
        dbg.save(saved)
        dbg.new()
        T.wait(4)
        T.equal("SCO-050 un nouveau projet n'a pas de partition", #sections(), 0)
        assert(load(text))()
        T.equal("SCO-051 le texte rendu redonne la partition", dbg.score_text(), text)
        dbg.load(saved)
        T.wait(6)
        T.equal("SCO-052 le projet enregistré aussi", dbg.score_text(), text)
        local ok, err = pcall(bbfx.score.write, { { name = "A", bars = 4 }, { name = "B", bar = 2, bars = 4 } })
        T.check("SCO-053 une erreur dit quelle ligne ne va pas", not ok and tostring(err):find("section 2", 1, true), err)
        os.remove(saved)
        -- Un autre morceau, un autre tempo : tout est en mesures.
        dbg.music_load("resources/pack/music/regie.ogg")
        T.wait_until(function() return dbg.music_info().ready end, 900)
        dbg.music_load("resources/pack/music/nuee.ogg")
        T.wait_until(function() return dbg.music_info().ready and dbg.music_info().path:find("nuee", 1, true) end, 900)
        T.equal("SCO-054 remplacer le morceau garde la partition", dbg.score_text(), text)
        dbg.seek(21)
        T.wait(3)
        T.equal("SCO-055 et ses sections restent à leur mesure", dbg.score_section(), "Deux")
        dbg.new()
        T.wait(4)
    end },
})
