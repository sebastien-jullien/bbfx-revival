-- v360_music.lua — BBFx joue un morceau et le comprend (OBJ-360-101 à 116).

local T = require "tests.harness"

local PACK = "resources/pack/music/"
local FFMPEG = dbg.ffmpeg()

local run = T.shell

local function load(path)
    dbg.music_load(path)
    T.wait(3)
    T.wait_until(function() return not dbg.music_info().loading end, 1800)
    return dbg.music_info()
end

local function copy(from, to)
    local a, b = assert(io.open(from, "rb")), assert(io.open(to, "wb"))
    b:write(a:read("a"))
    a:close()
    b:close()
end

--- La carte exacte écrite par le compositeur, lue sans BBFx.
local function exact(name)
    local file = assert(io.open(PACK .. name .. ".map.json", "r"))
    local text = file:read("a")
    file:close()
    local function hits(family)
        local list = { full = {} }              -- `full` : les coups francs, sans les notes fantômes (4 à 10 dB plus bas)
        for at, force in (text:match('"' .. family .. '":%[(%[.-%])%]') or ""):gmatch("%[([%d%.]+),%s*([%d%.]+)") do
            list[#list + 1] = tonumber(at)
            if tonumber(force) > 0.7 then list.full[#list.full + 1] = tonumber(at) end
        end
        return list
    end
    local sections = {}
    for part in text:match('"sections":%[(.-)%]'):gmatch("%b{}") do
        sections[#sections + 1] = { bar = tonumber(part:match('"bar":(%d+)')), kind = part:match('"kind":"([^"]*)"') }
    end
    return { bpm = tonumber(text:match('"bpm":([%d%.]+)')), first = tonumber(text:match('"first_beat_s":([%d%.%-]+)')),
             kicks = hits("kicks"), snares = hits("snares"), sections = sections }
end

--- Part des coups attendus retrouvés à 10 ms près.
local function found(expected, got)
    local ok, j = 0, 1
    for _, at in ipairs(expected) do
        while got[j] and got[j] < at - 0.010 do j = j + 1 end
        if got[j] and got[j] <= at + 0.010 then ok = ok + 1 end
    end
    return #expected > 0 and ok / #expected or 1
end

return T.parts({
    { "Formats", function()
        dbg.new()
        T.wait(4)
        if FFMPEG == "" then return T.check("MUS-001 sans ffmpeg, seul Ogg est essayé", load(PACK .. "regie.ogg").ready) end
        local n = 0
        for _, kind in ipairs({ { "wav", "-c:a pcm_s16le" }, { "wav", "-c:a pcm_s24le" }, { "flac", "" }, { "mp3", "-b:a 192k" }, { "ogg", "-c:a libvorbis" } }) do
            for _, way in ipairs({ { 1, 22050 }, { 2, 44100 }, { 2, 48000 }, { 2, 96000 } }) do
                if not (kind[1] == "mp3" and way[2] == 96000) then
                    n = n + 1
                    local path = T.tmp("son" .. n .. "." .. kind[1])
                    run(string.format('"%s" -y -v error -ss 40 -t 4 -i %sregie.ogg -ac %d -ar %d %s "%s"', FFMPEG, PACK, way[1], way[2], kind[2], path))
                    local info = load(path)
                    dbg.seek(0)
                    dbg.music_play()
                    local before = dbg.music_info().sent
                    T.wait(20)
                    local moved = dbg.music_info().sent > before
                    dbg.music_pause()
                    T.check(string.format("MUS-001 %s %s, %d voie(s), %d Hz", kind[1], kind[2], way[1], way[2]),
                        info.error == "" and info.ready and math.abs(info.duration - 4) < 0.15 and moved, info.error .. " " .. info.duration)
                    os.remove(path)
                end
            end
        end
        local wrong = T.tmp("faux.mp3")
        local file = io.open(wrong, "wb")
        file:write("rien de musical")
        file:close()
        T.check("MUS-002 un fichier illisible est dit", load(wrong).error ~= "")
        os.remove(wrong)
        -- Linux ouvre un dossier comme un fichier : le message doit être celui d'un fichier qui manque.
        T.check("MUS-003 un dossier n'est pas lu comme un morceau", load("lua").error:find("open", 1, true), dbg.music_info().error)
    end },

    { "Commandes", function()
        dbg.new()
        T.wait(4)
        load(PACK .. "regie.ogg")
        dbg.create("MusicNode", "morceau")
        dbg.create("OscInputNode", "osc")
        T.wait(5)
        dbg.timeline_paused(true)
        T.wait(3)
        local function plays() return dbg.music_info().sounding end
        local function toggles(id, on, off)
            on()
            local started = T.wait_until(plays, 60)
            off()
            T.check(id, started and T.wait_until(function() return not plays() end, 60))
        end
        toggles("MUS-010 lecture et pause depuis la timeline", function() dbg.timeline_paused(false) end, function() dbg.timeline_paused(true) end)
        dbg.set("morceau", "play", 0)
        T.wait(3)
        toggles("MUS-011 depuis MusicNode", function() dbg.set("morceau", "play", 1) end, function() dbg.set("morceau", "play", 0) end)
        toggles("MUS-012 depuis Lua", bbfx.music.play, bbfx.music.pause)
        bbfx.music.seek(12)
        T.wait(3)
        T.near("MUS-013 aller à 12 secondes par Lua", bbfx.music.getPosition(), 12, 0.05)
        dbg.set("morceau", "seek", 32)
        T.wait(3)
        T.near("MUS-014 aller au temps 32 par le nœud", dbg.playhead(), 32, 0.05)
        dbg.set("morceau", "volume", 0.25)
        T.wait(2)
        T.near("MUS-015 volume par le nœud", dbg.music_info().volume, 0.25, 1e-3)
        bbfx.music.setVolume(1)
        T.near("MUS-016 et par Lua", bbfx.music.getVolume(), 1, 1e-3)
        bbfx.music.stop()
        T.wait(3)
        T.check("MUS-017 arrêt : début, en pause", dbg.timeline_paused() and dbg.playhead() < 0.01, dbg.playhead())
        -- Glissé sur le Studio.
        dbg.new()
        T.wait(4)
        dbg.drop_file(PACK .. "nuee.ogg")
        T.check("MUS-018 un morceau déposé devient celui du projet", T.wait_until(function() return dbg.music_info().ready end, 900) and dbg.music_info().path:find("nuee", 1, true))
    end },

    { "Horloge", timed = true, function()
        load(PACK .. "regie.ogg")
        dbg.seek(0)
        dbg.music_play()
        T.wait(30)
        local worst, from = 0, dbg.steady()
        local hold = tonumber(os.getenv("BBFX_LONG") or "20")
        while dbg.steady() - from < hold do
            T.wait(1)
            local beat, at = dbg.show_state().beat, dbg.music_info().seconds
            worst = math.max(worst, math.abs(beat * 60 / 126 - at))
            if at > 100 then dbg.seek(4) T.wait(3) end
        end
        T.check("MUS-020 l'image suit le son à 5 ms près pendant " .. hold .. " s", worst < 0.005, worst * 1000)

        -- Une image bloquée : le fil du son continue seul. Juste après l'arrêt, la position ne tient qu'à une mesure de ce fil,
        -- que le système réveille parfois en retard : l'écart du milieu de trois arrêts. Un son coupé les fausserait tous.
        local gaps = {}
        for stop = 1, 3 do
            T.wait(20)
            local a, t = dbg.music_position(), dbg.steady()
            while dbg.steady() - t < 0.5 do end
            local b, u = dbg.music_position(), dbg.steady()
            gaps[stop] = (b - a) - (u - t)
        end
        table.sort(gaps, function(x, y) return math.abs(x) < math.abs(y) end)
        T.near("MUS-021 500 ms sans image ne coupent pas le son", gaps[2], 0, 0.25)       -- coupé, il en perdrait 500
        T.timed("MUS-021 et il reste à l'heure, à 30 ms près", math.abs(gaps[2]) <= 0.03, string.format("%.0f ms", gaps[2] * 1000))

        dbg.music_pause()
        bbfx.music.setLatency(500)
        T.near("MUS-022 le décalage s'arrête à 200 ms", bbfx.music.getLatency(), 200)
        bbfx.music.setLatency(-500)
        T.near("MUS-023 et à −200 ms", bbfx.music.getLatency(), -200)
        -- Ce que l'image montre, moins ce que la carte son a reçu depuis le départ : seul le réglage le change.
        local function ahead()
            dbg.seek(16)
            T.wait(2)
            local from = dbg.music_info().sent
            dbg.music_play()
            T.wait(40)
            local info = dbg.music_info()
            local offset = dbg.music_position() - (info.sent - from) / 48000          -- cadence du morceau
            dbg.music_pause()
            return offset
        end
        local early = ahead()
        bbfx.music.setLatency(200)
        local late = ahead()
        T.near("MUS-024 l'image se décale d'autant", early - late, 0.4, 0.05)
        bbfx.music.setLatency(0)
    end },

    { "Morceau du projet", function()
        dbg.new()
        T.wait(4)
        local song, moved, project = T.tmp("chanson.ogg"), T.tmp("ailleurs.ogg"), T.tmp("morceau.bbfx-project")
        copy(PACK .. "xray.ogg", song)
        load(song)
        dbg.save(project)
        dbg.new()
        T.wait(4)
        dbg.load(project)
        T.check("MUS-030 le projet rouvre son morceau", T.wait_until(function() return dbg.music_info().ready end, 900))
        dbg.new()
        T.wait(4)
        os.remove(moved)
        os.rename(song, moved)
        dbg.load(project)
        T.wait(20)
        T.check("MUS-031 un morceau déplacé est signalé", not dbg.music_info().ready and dbg.music_info().error ~= "", dbg.music_info().error)
        load(moved)
        T.check("MUS-032 et retrouvé d'un geste", dbg.music_info().ready and dbg.music_info().error == "")
        dbg.new()
        T.wait(4)
        os.remove(moved)
        os.remove(project)
    end },

    { "Analyse", timed = true, function()
        for _, name in ipairs({ "ignition", "cathedrale", "neon", "xray", "nuee", "organique", "regie", "facade" }) do
            local truth = exact(name)
            -- Copié sans sa carte : BBFx doit tout trouver seul.
            local path = T.tmp("analyse_" .. name .. ".ogg")
            copy(PACK .. name .. ".ogg", path)
            local from = dbg.steady()
            load(path)
            T.wait_until(function() return dbg.music_info().analyzed end, 3600)
            local took = dbg.steady() - from
            local map = bbfx.music.getMap()
            local length = dbg.music_info().duration
            T.timed("MUS-040 " .. name .. " analysé assez vite", took < 20 * math.max(1, length / 300) * (dbg.debug_build and 4 or 1), string.format("%.1f s pour %.0f s de musique", took, length))
            T.near("MUS-041 " .. name .. " : tempo", map.bpm, truth.bpm, 0.1)
            local bar = 240 / truth.bpm
            local off = (map.first_beat_s - truth.first + bar / 2) % bar - bar / 2
            T.near("MUS-042 " .. name .. " : premier temps", off, 0, 0.012)
            local function times(list) local t = {} for i, hit in ipairs(list) do t[i] = hit[1] end return t end
            local kicks, snares = found(truth.kicks.full, times(map.kicks)), found(truth.snares.full, times(map.snares))
            print(string.format("[music] %s, notes fantômes comprises : grosses caisses %.1f %%, caisses claires %.1f %%", name,
                found(truth.kicks, times(map.kicks)) * 100, found(truth.snares, times(map.snares)) * 100))
            T.check("MUS-043 " .. name .. " : 95 % des grosses caisses franches", kicks >= 0.95, string.format("%.1f %%", kicks * 100))
            T.check("MUS-044 " .. name .. " : 90 % des caisses claires franches", snares >= 0.90, string.format("%.1f %%", snares * 100))
            local drops, near = 0, 0
            for _, s in ipairs(truth.sections) do
                if s.kind == "drop" then
                    drops = drops + 1
                    for _, mine in ipairs(map.sections) do
                        if math.abs(mine.bar - s.bar) <= 1 then near = near + 1 break end
                    end
                end
            end
            T.check("MUS-045 " .. name .. " : débuts de drop", near == drops, near .. " sur " .. drops)
            os.remove(path)
        end
        local path = T.tmp("analyse_regie.ogg")
        copy(PACK .. "regie.ogg", path)
        local from = dbg.steady()
        load(path)
        T.wait_until(function() return dbg.music_info().analyzed end, 600)
        T.timed("MUS-046 le même morceau est reconnu aussitôt", dbg.steady() - from < 2.5, dbg.steady() - from)
        os.remove(path)
    end },

    { "Corriger la grille", function()
        load(PACK .. "regie.ogg")
        T.wait_until(function() return dbg.music_info().analyzed end, 600)
        local info = dbg.music_info()
        bbfx.music.setGrid(info.bpm / 2, info.first_beat + 0.31)
        T.wait(2)
        T.near("MUS-050 la grille faussée commande", dbg.tempo(), info.bpm / 2, 1e-3)
        bbfx.music.setGrid(info.bpm, info.first_beat)
        dbg.timeline_paused(true)
        T.wait(2)
        dbg.seek(0)
        T.wait(3)
        T.near("MUS-051 corrigée, le premier temps est au bon endroit", dbg.music_info().seconds, info.first_beat, 0.005)
        T.check("MUS-052 un tempo impossible est refusé", not pcall(bbfx.music.setGrid, 5, 0))
    end },

    { "Sorties", timed = true, function()
        dbg.new()
        T.wait(4)
        local truth = exact("regie")
        load(PACK .. "regie.ogg")
        T.wait_until(function() return dbg.music_info().analyzed end, 600)
        dbg.create("MusicNode", "morceau")
        T.wait(4)
        bbfx.score.write({ { name = "Un", bars = 24 }, { name = "Deux", bars = 8 }, { name = "Trois", bars = 8 } })
        dbg.seek(96)
        dbg.music_play()
        T.wait(5)
        local hits, before, from = {}, 1, dbg.music_info().seconds
        local wrong, longest, last = 0, 0, from
        while dbg.show_state().beat < 136 do        -- la section « Deux », puis le début de « Trois »
            T.wait(1)
            local kick, at, beat = dbg.get("morceau", "kick"), dbg.get("morceau", "position"), dbg.show_state().beat
            if kick > before + 0.05 then hits[#hits + 1] = at end
            longest, last = math.max(longest, at - last), at
            before = kick
            local section = beat < 96 and 1 or beat < 128 and 2 or 3
            if dbg.get("morceau", "section") ~= section then wrong = wrong + 1 end
        end
        local to, expected, seen = dbg.get("morceau", "position"), 0, 0
        for _, at in ipairs(truth.kicks) do
            if at > from + 0.05 and at < to - 0.05 then
                expected = expected + 1
                for _, hit in ipairs(hits) do if hit >= at - 0.002 and hit < at + 0.02 + longest then seen = seen + 1 break end end
            end
        end
        -- Deux coups dans une même image ne se distinguent pas : au-delà de 100 ms, rien à juger.
        if longest < 0.1 then T.check("MUS-060 la sortie « kick » monte à chaque grosse caisse", expected > 6 and seen >= expected - 1, seen .. " sur " .. expected)
        else T.sampled("MUS-060 la sortie « kick »", 0.1, function() return longest end) end
        T.check("MUS-061 la section en cours est la bonne", wrong <= 2, wrong)
        T.check("MUS-062 les niveaux vivent", dbg.get("morceau", "low") + dbg.get("morceau", "mid") + dbg.get("morceau", "high") > 0.05)
        dbg.create("AudioCaptureNode", "ecoute")
        dbg.create("AudioAnalyzerNode", "analyse")
        T.wait(4)
        dbg.link("ecoute", "audio", "analyse", "audio")
        local function loudest(source)
            dbg.set_param("ecoute", "source", source)
            T.wait(10)
            local loud = 0
            for _ = 1, 60 do T.wait(1) loud = math.max(loud, dbg.get("analyse", "peak")) end
            return loud
        end
        local loud = loudest("music")
        T.check("MUS-063 l'analyseur entend le morceau", loud > 0.02, loud)
        loud = loudest("microphone")
        T.check("MUS-064 puis le micro, ici muet, sans rien recharger", loud < 0.01, loud)
        loud = loudest("music")
        T.check("MUS-065 et de nouveau le morceau", loud > 0.02, loud)
        dbg.music_pause()
        dbg.set_param("ecoute", "source", "microphone")
        T.wait(20)
        dbg.audio_feed(0.6, 90)
        local mic = 0       -- le coup s'éteint vite : sur un PC lent, six images le laisseraient passer
        for _ = 1, 6 do T.wait(1) mic = math.max(mic, dbg.get("analyse", "peak")) end
        T.check("MUS-066 et le micro quand le morceau se tait", mic > 0.1, mic)
        dbg.new()
        T.wait(4)
    end },
})
