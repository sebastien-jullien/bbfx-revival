-- v390_son_video_1_b.lua — défauts d'avant la 3.9 corrigés dans l'écoute, l'analyse et la vidéo (FIX-2950 à FIX-2999).

local T = require "tests.harness"

local FFMPEG = dbg.ffmpeg()
local PACK = "resources/pack/music/"
local FILM, REVERSED = "resources/video/bombe.ogg", "resources/video/bombe_reverse.ogg"

local function read(path) local f = io.open(path, "rb"); if not f then return nil end; local text = f:read("a"); f:close(); return text end
local function write(path, text) local f = assert(io.open(path, "wb")); f:write(text); f:close() end
local function reset() dbg.new(); T.wait(4); dbg.tempo(120); dbg.toast_clear() end
local function add(kind, name, values, ports)
    dbg.create(kind, name); T.wait_until(function() return T.exists(name) end, 100)
    for key, value in pairs(values or {}) do dbg.set_param(name, key, tostring(value)) end
    for port, value in pairs(ports or {}) do dbg.set(name, port, value) end
    T.wait(2); T.ready(1)
end
local function load(path)
    dbg.music_load(path); T.wait(3)
    T.wait_until(function() return not dbg.music_info().loading end, 3600)
    return dbg.music_info()
end
local function beat() return dbg.show_state().beat end

--- Un son écrit sur place : une voie, 16 bits. `wave(t)` rend une valeur de -1 à 1.
local function sound(name, seconds, rate, wave)
    local path, values = T.tmp(name), {}
    for i = 0, math.floor(seconds * rate) - 1 do values[#values + 1] = string.pack("<i2", math.floor(wave(i / rate) * 32000)) end
    local data = table.concat(values)
    write(path, "RIFF" .. string.pack("<I4", 36 + #data) .. "WAVEfmt " .. string.pack("<I4I2I2I4I4I2I2", 16, 1, 1, rate, rate * 2, 2, 16) .. "data" .. string.pack("<I4", #data) .. data)
    return path
end
local function tone(hertz) return function(t) return 0.5 * math.sin(2 * math.pi * hertz * t) end end

-- ── Écoute et analyse ─────────────────────────────────────────────────────

local function captures()
    local odd = bbfx.AudioCapture(22050, 3000)
    T.equal("FIX-2950 un tampon de 3000 devient la puissance de deux suivante", odd:getBufferSize(), 4096)
    T.equal("FIX-2951 et un tampon vide est refusé", bbfx.AudioCapture(44100, 0):getBufferSize(), 256)

    -- Le nœud d'écoute n'ouvre le micro que s'il s'en sert.
    reset()
    add("AudioCaptureNode", "ecoute"); T.wait(4)
    local heard = dbg.mic()
    dbg.set_param("ecoute", "source", "music"); T.wait(4)
    T.check("FIX-2952 réglé sur la musique, il referme le micro", not dbg.mic())
    T.check("FIX-2953 et rien d'autre n'écoute la salle", not dbg.heard().live)
    dbg.set_param("ecoute", "source", "microphone"); T.wait(4)
    T.equal("FIX-2954 remis sur le micro, il le rouvre", dbg.mic(), heard)

    -- Un nouveau projet repart de zéro.
    dbg.listen(true); bbfx.music.setVolume(0.3); bbfx.music.setLatency(150)
    dbg.new(); T.wait(4)
    local info = dbg.music_info()
    T.check("FIX-2955 un nouveau projet rend le micro, le volume et le délai", not dbg.mic() and info.volume == 1 and info.latency == 0,
        tostring(dbg.mic()) .. " " .. info.volume .. " " .. info.latency)
end

--- Des impulsions sur un pas de temps donné, sans dépendre de la vitesse de l'écran : `level(i)` donne la force de l'image i.
local function pulses(step, count, level)
    dbg.set("pas", "a", step)
    local beats = 0
    for i = 0, count - 1 do
        dbg.audio_feed(level(i), 100); T.wait(1)
        if dbg.get("bd", "beat") > 0.5 then beats = beats + 1 end
    end
    return beats
end
local function detector(sensitivity)
    reset()
    add("MathNode", "pas"); add("BeatDetectorNode", "bd"); T.wait(2)
    dbg.unlink("time", "dt", "bd", "dt"); dbg.link("pas", "out", "bd", "dt")
    dbg.set("bd", "sensitivity", sensitivity); T.wait(2)
end

local function tempo()
    detector(0.5)
    local function hit(i) return i % 10 < 2 and 0.8 or 0 end        -- 120 par minute, à 20 images par seconde
    local function rest() return 0 end
    pulses(0.05, 200, hit); pulses(0.05, 160, rest); pulses(0.05, 40, hit)
    T.near("FIX-2956 un silence de huit secondes ne divise pas le tempo", dbg.get("bd", "bpm"), 120, 5)

    detector(0.5)
    pulses(40000, 1, rest); pulses(0.05, 20, rest); pulses(0.05, 160, hit)
    T.near("FIX-2957 après onze heures, le tempo est encore juste", dbg.get("bd", "bpm"), 120, 1)

    -- Un coup d'un quart de seconde, toutes les demi-secondes : un seul battement, à toute vitesse d'image.
    local seen = {}
    for _, rate in ipairs { 32, 128 } do
        detector(0.65)
        local function long(i) return i % (rate / 2) < rate / 4 and 0.8 or 0 end
        pulses(1 / rate, rate, rest); pulses(1 / rate, rate, long)
        seen[#seen + 1] = pulses(1 / rate, rate * 4, long)
    end
    T.equal("FIX-2958 huit coups, huit battements à 32 images par seconde", seen[1], 8)
    T.equal("FIX-2959 et autant à 128", seen[2], 8)
end

local function bands()
    reset()
    add("AudioCaptureNode", "ecoute", { source = "music" }); add("AudioAnalyzerNode", "analyse"); T.wait(2)
    if T.link_count("ecoute", "audio", "analyse", "audio") == 0 then dbg.link("ecoute", "audio", "analyse", "audio") end
    local loudest = {}
    for _, rate in ipairs { 44100, 96000 } do
        local path = sound("bande_" .. rate .. ".wav", 3, rate, tone(1100))
        load(path); dbg.seek(0); dbg.music_play()
        T.wait_until(function() return dbg.music_info().seconds > 0.6 and dbg.get("analyse", "rms") > 0.05 end, 300)
        local best = 0
        for i = 1, 7 do if dbg.get("analyse", "band_" .. i) > dbg.get("analyse", "band_" .. best) then best = i end end
        loudest[#loudest + 1] = best
        dbg.music_pause(); dbg.music_load(""); T.wait(4); os.remove(path)
    end
    T.equal("FIX-2960 1 100 Hz est dans sa bande à 44,1 kHz", loudest[1], 4)
    T.equal("FIX-2961 et dans la même à 96 kHz", loudest[2], 4)
end

--- Part des coups annoncés qui ne sont dans la carte exacte de personne, à 25 ms près.
local function invented(got, truth, last)
    local wrong = 0
    for _, hit in ipairs(got) do
        local near = false
        for _, at in ipairs(truth) do if at < last and math.abs(at - hit[1]) < 0.025 then near = true; break end end
        if not near then wrong = wrong + 1 end
    end
    return #got > 0 and wrong / #got or 1
end
local function exact(name, family)
    local list, text = {}, read(PACK .. name .. ".map.json")
    for at in (text:match('"' .. family .. '":%[(%[.-%])%]') or ""):gmatch("%[([%d%.]+),") do list[#list + 1] = tonumber(at) end
    return list
end

local function analysis()
    if FFMPEG == "" then return T.check("FIX-2962 sans ffmpeg, partie passée", true) end
    reset()
    local path = T.tmp("regie_96.wav")
    os.remove(path)
    T.shell(string.format('"%s" -y -v error -i %sregie.ogg -t 90 -ar 96000 "%s"', FFMPEG, PACK, path))
    load(path)
    local map = bbfx.music.getMap()
    T.near("FIX-2962 à 96 kHz, le tempo est juste", map.bpm, 126, 0.1)
    local kicks, snares = invented(map.kicks, exact("regie", "kicks"), 91), invented(map.snares, exact("regie", "snares"), 91)
    T.check("FIX-2963 et les coups sont ceux du morceau", kicks <= 0.2 and snares <= 0.2, string.format("%.0f %% et %.0f %% de trop", kicks * 100, snares * 100))

    -- Une carte gardée par une version d'avant se refait, une fois.
    local folder, old = dbg.settings_path():match("^(.*)/[^/]*$") .. "/music", nil
    for _, name in ipairs(T.names_in(folder)) do
        local text = name:find("%.json$") and read(folder .. "/" .. name)
        local length = text and text:find('"analysis":2', 1, true) and tonumber(text:match('"duration_s":([%d%.]+)'))
        if length and math.abs(length - 90) < 0.5 then old = folder .. "/" .. name end
    end
    if T.check("FIX-2964 la carte est gardée, avec la version de son analyse", old ~= nil) then
        write(old, (read(old):gsub('"analysis":2,', ""):gsub('"kicks":%[%[.-%]%]', '"kicks":[]')))
        load(path)
        T.check("FIX-2965 celle d'une version d'avant est refaite", #bbfx.music.getMap().kicks > 0, #bbfx.music.getMap().kicks)
    end
    reset(); os.remove(path)
end

local function tagged()
    if FFMPEG == "" then return T.check("FIX-2966 sans ffmpeg, partie passée", true) end
    reset()
    local path = T.tmp("etiquette.flac")
    os.remove(path)
    T.shell(string.format('"%s" -y -v error -ss 40 -t 4 -i %sregie.ogg "%s"', FFMPEG, PACK, path))
    write(path, "ID3\4\0\0\0\0\0\0" .. (read(path) or ""))
    local info = load(path)
    T.check("FIX-2966 un FLAC derrière une étiquette ID3 se lit", info.ready and info.error == "" and math.abs(info.duration - 4) < 0.15, info.error)
    reset(); os.remove(path)
end

-- ── Le morceau et son nœud ────────────────────────────────────────────────

local function song()
    local path = sound("dix_secondes.wav", 10, 22050, tone(220))
    reset(); load(path)
    dbg.music_grid(120, 0); T.wait(2)           -- vingt battements
    dbg.loop_region(16, 24); dbg.seek(16); dbg.music_play(); T.wait(2)
    local returns, before = {}, beat()
    T.wait_until(function()
        local now = beat()
        if now < before - 4 then returns[#returns + 1] = dbg.steady() end
        before = now
        return #returns == 3
    end, 1200)
    local first, second = (returns[2] or 0) - (returns[1] or 0), (returns[3] or 0) - (returns[2] or 0)
    T.check("FIX-2967 une boucle qui dépasse la fin garde sa longueur", math.abs(first - 4) < 0.08 and math.abs(second - 4) < 0.08, string.format("%.2f s puis %.2f s", first, second))

    -- Deux boucles posées coup sur coup, avec du retard : l'image ne bondit pas.
    bbfx.music.setLatency(200)
    dbg.loop_region(0, 16); dbg.seek(2); T.wait_until(function() return beat() > 4 end, 400)
    local worst, last, at = 0, beat(), dbg.steady()
    for i = 1, 40 do
        if i == 4 then dbg.loop_region(0, 14) elseif i == 10 then dbg.loop_region(0, 12) end
        T.frames(1)
        local now, clock = beat(), dbg.steady()
        worst = math.max(worst, (now - last) * 0.5 - (clock - at)); last, at = now, clock
    end
    T.check("FIX-2968 deux changements de boucle rapprochés ne font pas bondir l'image", worst < 0.05, string.format("%.0f ms de trop", worst * 1000))
    dbg.music_pause(); reset(); os.remove(path)
end

local function commands()
    reset()
    add("MusicNode", "morceau"); T.wait(4)
    dbg.timeline_paused(true); T.wait(2)
    dbg.set("morceau", "seek", 32); T.wait(3)
    T.near("FIX-2969 le nœud Musique place la lecture", dbg.playhead(), 32, 0.1)
    dbg.seek(0); T.wait(2)
    local path = T.tmp("place.bbfx-project")
    dbg.save(path); dbg.new(); T.wait(3)
    dbg.load(path); T.wait_until(function() return T.exists("morceau") end, 200)
    dbg.timeline_paused(true); T.wait(6)
    T.check("FIX-2970 sa valeur enregistrée ne déplace rien à l'ouverture", dbg.playhead() < 16, dbg.playhead())
    os.remove(path)

    dbg.seek(4); dbg.timeline_paused(false); T.wait(4)
    dbg.ui_delete("morceau"); T.wait(4)
    local from, clock = beat(), dbg.steady()
    dbg.undo(); T.wait_until(function() return T.exists("morceau") end, 200); T.wait(6)
    T.near("FIX-2971 ni quand on annule sa suppression pendant la lecture", beat() - from, (dbg.steady() - clock) * 2, 0.5)

    -- En pause, l'énergie vient du micro, comme les autres sorties.
    load(PACK .. "regie.ogg"); T.wait_until(function() return dbg.music_info().analyzed end, 900)
    dbg.music_pause(); dbg.seek(96); T.wait(6)
    local silent = dbg.get("morceau", "energy")
    dbg.listen(true); T.wait(20)
    if dbg.mic() then T.check("FIX-2972 en pause, micro ouvert et muet, l'énergie retombe", silent > 0.1 and dbg.get("morceau", "energy") < silent / 2, silent .. " puis " .. dbg.get("morceau", "energy"))
    else T.near("FIX-2972 en pause et sans micro, l'énergie du moment reste lisible", dbg.get("morceau", "energy"), silent, 0.01) end
    dbg.listen(false); reset()
end

-- ── Vidéos ────────────────────────────────────────────────────────────────

local function clip(values, ports) reset(); add("TheoraClipNode", "video", values, ports) end
local function place() return dbg.video_time("video") end
local function plays() return dbg.get("video", "playing") > 0.5 end
local shown = dbg.video_blitted_index

local function gestures()
    -- Arrivée au bout, sans boucle, chaque geste la relance.
    for i, one in ipairs {
        { "Sauter", function() dbg.set("video", "jump_to", 0.2); dbg.set("video", "jump", 1) end },
        { "Temps conduit", function() dbg.set("video", "time_control", 3) end },
        { "Marche arrière", function() dbg.set("video", "reverse", 1) end },
        { "Boucle", function() dbg.set("video", "loop", 1) end } } do
        clip({ filename = FILM, quantize = "none" }, { loop = 0 })
        dbg.set("video", "time_control", dbg.video_duration("video") - 0.2)
        T.wait_until(function() return not plays() end, 300)
        T.wait(4); local still = shown("video")
        one[2]()
        T.check("FIX-" .. 2972 + i .. " « " .. one[1] .. " » relance une vidéo finie", T.wait_until(function() return plays() and shown("video") ~= still end, 120), still)
    end

    -- Calée sur les temps et sans boucle : finie, elle le dit.
    clip({ filename = FILM, beats = 4 }, { loop = 0, beats = 4 })
    dbg.timeline_paused(false); dbg.seek(0)
    T.check("FIX-2977 calée et sans boucle, elle finit", T.wait_until(function() return beat() > 5 and not plays() end, 400), beat())
    dbg.seek(0)
    T.check("FIX-2978 et rejoue après un retour au début", T.wait_until(plays, 60))

    -- « Répéter » ne bouge pas une vidéo en pause.
    clip({ filename = FILM, quantize = "none" })
    dbg.set("video", "time_control", 5); T.wait(20)
    dbg.set("video", "play", 0); T.wait(6)
    local still = place()
    dbg.set("video", "repeat", 1); T.wait(30)
    T.near("FIX-2979 « Répéter » tenu, une vidéo en pause ne bouge pas", place(), still, 0.02)
    dbg.set("video", "repeat", 0); T.wait(4)
    T.near("FIX-2980 ni quand on le lâche", place(), still, 0.02)
end

local function loops()
    -- Un geste demandé en fin de boucle part au retour, même si son pas ne revient jamais.
    for i, one in ipairs { { "Sauter", "jump" }, { "Marche arrière", "reverse" } } do
        clip({ filename = FILM, quantize = "4" }, { jump_to = 0.5 })
        dbg.set("video", "time_control", 2)
        dbg.loop_region(8, 12); dbg.timeline_paused(false); dbg.seek(8)
        T.wait_until(function() return beat() > 10.8 end, 300)
        dbg.set("video", one[2], 1)
        T.wait_until(function() return beat() < 9 end, 300); T.wait(8)
        local half = dbg.video_duration("video") / 2
        local done = one[2] == "jump" and math.abs(place() - half) < 1.5 or one[2] == "reverse" and dbg.video_is_reversed("video")
        T.check("FIX-" .. 2980 + i .. " « " .. one[1] .. " » attendu en fin de boucle part au retour", done, place())
    end

    -- « Répéter » tenu sur une vidéo calée survit au retour.
    clip({ filename = FILM, beats = 8, quantize = "1" }, { beats = 8, repeat_beats = 0.5 })
    local piece = dbg.video_duration("video") / 16
    dbg.loop_region(9, 13); dbg.timeline_paused(false); dbg.seek(9); T.wait(4)
    dbg.set("video", "repeat", 1)
    T.wait_until(function() return beat() > 12 end, 300); T.wait_until(function() return beat() < 10 end, 300)
    T.wait_until(function() return beat() > 10.2 end, 300)
    local low, high = math.huge, -math.huge
    T.wait_until(function() low, high = math.min(low, place()), math.max(high, place()); return beat() > 12.5 end, 300)
    T.check("FIX-2983 « Répéter » tenu tient après le retour de la boucle", high - low <= piece * 1.1, string.format("%.2f s de film pour %.2f", high - low, piece))

    -- Vidéo libre, retour en arrière : jamais avant le point de répétition.
    clip({ filename = FILM, quantize = "none" }, { repeat_beats = 2 })
    dbg.timeline_paused(false); dbg.set("video", "time_control", 10); dbg.seek(16); T.wait(20)
    dbg.set("video", "repeat", 1); T.wait(2)
    local from = math.huge
    local turn = beat()
    T.wait_until(function() from = math.min(from, place()); return beat() > turn + 2.5 end, 400)
    dbg.seek(0); T.wait(2)
    local least = math.huge
    T.wait_until(function() least = math.min(least, place()); return beat() > 2.5 end, 400)
    T.check("FIX-2984 un retour en arrière garde le morceau répété", least >= from - 0.1, string.format("%.2f s, au lieu de %.2f", least, from))
end

local function files()
    -- Deux nœuds dont les vidéos porteraient le même nom chez OGRE.
    clip({ filename = FILM })
    dbg.rename("video", "autre"); T.wait(3)
    add("TheoraClipNode", "video", { filename = T.linux and FILM or (FILM:gsub("/", "\\")) })
    T.equal("FIX-2985 la même vidéo se rouvre sous l'ancien nom du premier nœud", dbg.node_error("video"), "")
    local a, b = shown("autre"), shown("video")
    T.check("FIX-2986 et les deux avancent", T.wait_until(function() return shown("autre") ~= a and shown("video") ~= b end, 200))

    -- Fichier inversé : le retirer, et savoir pourquoi il est refusé. Ici le « jumeau » est la vidéo à l'endroit : il se reconnaît.
    clip({ filename = FILM, quantize = "none" }, { speed = 0 })
    dbg.set("video", "time_control", 5); dbg.set("video", "reverse", 1); T.wait(20)
    local function tint() T.wait(20); return dbg.get("video", "color.r") + dbg.get("video", "color.g") + dbg.get("video", "color.b") end
    local own = tint()
    dbg.set_param("video", "reverse_filename", FILM); T.wait(2); T.ready(2)
    local twin = tint()
    dbg.set_param("video", "reverse_filename", "")
    T.near("FIX-2987 vider le réglage rend la vidéo elle-même (jumeau : " .. string.format("%.3f", twin) .. ")", tint(), own, 0.005)
    dbg.set_param("video", "reverse_filename", "resources/video/nexiste_pas.ogg"); T.wait(2); T.ready(2)
    T.check("FIX-2988 un fichier inversé introuvable est dit", dbg.node_error("video") ~= "")
    dbg.set("video", "speed", 1)
    local before = shown("video")
    T.check("FIX-2989 et la lecture à l'envers marche sans lui", T.wait_until(function() return shown("video") < before end, 200))
    dbg.set_param("video", "reverse_filename", REVERSED); T.wait(2); T.ready(2)
    T.equal("FIX-2990 un bon fichier efface l'erreur", dbg.node_error("video"), "")

    -- Une ouverture abandonnée ne garde pas le fichier.
    local copy = T.tmp("abandonnee.ogg")
    write(copy, read(FILM))
    dbg.set_param("video", "filename", copy); T.wait(1)
    dbg.set_param("video", "filename", FILM); T.ready(2)
    T.check("FIX-2991 une vidéo abandonnée pendant son ouverture se laisse effacer", T.wait_until(function() return os.remove(copy) or not read(copy) end, 300))
end

-- ── Exports ───────────────────────────────────────────────────────────────

local count = 0
--- Les images 1, 20 et 45 d'une seconde et demie exportée à partir d'un battement.
local function export(from)
    count = count + 1
    local folder = dbg.user_folder("exports") .. "/son_video_" .. os.time() .. "_" .. count
    dbg.export_part { target = folder, width = 320, height = 180, fps = 30, from = from, to = from + 3 }
    T.wait_until(function() return not dbg.exporting() end, 6000)
    local pictures = { error = dbg.export_error() }
    for _, n in ipairs { 1, 20, 45 } do pictures[#pictures + 1] = read(string.format("%s/frame_%06d.png", folder, n)) or "" end
    return pictures
end
local function same(a, b) return #a[1] > 500 and a[1] == b[1] and a[2] == b[2] and a[3] == b[3] end
local function screen(source)
    add("FullscreenOverlayNode", "image", { mode = "screen_aligned" }, { alpha = 1 })
    dbg.link(source, "material_ready", "image", "material_source"); T.wait(6)
end

local function exports()
    -- Finie en direct, une vidéo sans boucle se rejoue à l'export ; après sa fin, elle reste sur sa dernière image.
    clip({ filename = FILM }, { loop = 0 }); screen("video")
    dbg.set("video", "time_control", dbg.video_duration("video") - 0.2)
    T.wait_until(function() return not plays() end, 300)
    local film = export(0)
    T.check("FIX-2992 une vidéo finie en direct bouge à l'export", film.error == "" and film[1] ~= film[2] and film[2] ~= film[3], film.error)
    clip({ filename = "resources/pack/video/city.ogg" }, { loop = 0 }); screen("video")     -- sa dernière image n'est pas noire
    dbg.hdr(false); T.wait(6)       -- le tramage de l'image finie change à chaque image
    film = export(math.ceil(dbg.video_duration("video") + 5) * 2)
    T.check("FIX-2993 après sa fin, elle ne recommence pas", #film[1] > 500 and film[1] == film[2] and film[2] == film[3])

    reset(); add("VideoLibraryNode", "banque", { clips = FILM, play_mode = "once" }); screen("banque")
    dbg.set("banque", "play", 1); T.wait(6)
    dbg.set("banque", "seek", dbg.get("banque", "duration") - 0.2)
    T.wait_until(function() return dbg.get("banque", "is_playing") < 0.5 end, 300)
    film = export(0)
    T.check("FIX-2994 la vidéothèque aussi", film.error == "" and film[1] ~= film[2] and film[2] ~= film[3], film.error)

    -- Marche arrière allumée : le direct d'avant ne change pas l'export.
    clip({ filename = FILM }, { reverse = 1 }); screen("video"); dbg.timeline_paused(false)
    local once = export(20.3); T.wait(37); local twice = export(20.3)
    T.check("FIX-2995 deux exports d'une vidéo à l'envers sont identiques", same(once, twice))

    -- Le micro ne s'entend pas dans un export.
    reset(); dbg.hdr(true)
    add("SceneObjectNode", "boule", { mesh_file = "cube_1m.mesh" }, { ["scale.x"] = 40, ["scale.y"] = 40, ["scale.z"] = 40 })
    add("AudioAnalyzerNode", "analyse"); add("MapperNode", "monte", {}, { in_min = 0, in_max = 1, out_min = 0, out_max = 60 })
    dbg.link("analyse", "peak", "monte", "in"); dbg.link("monte", "out", "boule", "position.y"); T.wait(4)
    dbg.audio_feed(0.9, 440); once = export(0)
    dbg.audio_feed(0.1, 440); twice = export(0)
    T.check("FIX-2996 deux exports sont identiques, quel que soit le bruit de la pièce", same(once, twice))
    dbg.audio_feed(0.9, 440); T.wait(1)
    T.check("FIX-2997 et le direct entend de nouveau le micro", T.wait_until(function() dbg.audio_feed(0.9, 440); return dbg.get("analyse", "peak") > 0.5 end, 60), dbg.get("analyse", "peak"))
    reset()
end

return T.parts {
    { "Micro", captures },
    { "Tempo entendu", tempo },
    { "Bandes", bands },
    { "Analyse à 96 kHz", analysis },
    { "Étiquette", tagged },
    { "Boucles du morceau", timed = true, song },
    { "Nœud Musique", commands },
    { "Gestes d'une vidéo finie", gestures },
    { "Gestes et boucles", loops },
    { "Fichiers vidéo", files },
    { "Exports", exports },
}
