-- v390_son_video_1_a.lua — défauts d'avant la 3.9 corrigés dans la lecture du morceau : analyse abandonnée, sortie son branchée
-- ou débranchée, boucle gardée après une horloge du dehors (FIX-2900 à FIX-2949).

local T = require "tests.harness"

local TRACK = "resources/pack/music/regie.ogg"
local function info() return dbg.music_info() end
local function beat() return dbg.show_state().beat end
local function load(path)
    dbg.music_load(path)
    local wanted = path:gsub("\\", "/")
    return T.wait_until(function() return info().ready and info().path:gsub("\\", "/"):find(wanted, 1, true) ~= nil end, 1800)
end

--- Dix minutes de coups francs, deux par seconde : assez pour que l'analyse dure.
local function long_track(path)
    local rate, second, noise = 44100, {}, 7
    for i = 0, rate - 1 do
        noise = (noise * 16807) % 2147483647
        local level = math.exp(-(i % (rate // 2)) / 1500)
        second[#second + 1] = string.pack("<i2", math.floor((noise / 2147483647 - 0.5) * 40000 * level))
    end
    local data, seconds = table.concat(second), 600
    local file = assert(io.open(path, "wb"))
    file:write("RIFF", string.pack("<I4", 36 + #data * seconds), "WAVEfmt ", string.pack("<I4I2I2I4I4I2I2", 16, 1, 1, rate, rate * 2, 2, 16),
        "data", string.pack("<I4", #data * seconds))
    for _ = 1, seconds do file:write(data) end
    file:close()
end

local function abandoned()
    dbg.new(); T.wait(4)
    local path = T.tmp("long.wav")
    long_track(path)
    T.check("FIX-2900 le long morceau s'ouvre avant la fin de son analyse", load(path) and not info().analyzed, info().error)
    local longest, last = 0, dbg.steady()
    dbg.music_load(TRACK)
    local changed = T.wait_until(function()
        local now = dbg.steady()
        longest, last = math.max(longest, now - last), now
        return info().analyzed
    end, 1800)
    T.check("FIX-2901 un autre morceau prend sa place", changed and info().path:find("regie", 1, true) ~= nil, info().path)
    T.timed("FIX-2902 sans attendre la fin de l'analyse", longest < 0.3, string.format("%.2f s", longest))
    T.check("FIX-2903 la carte montrée est la sienne", info().duration < 599, info().duration)
    dbg.new(); T.wait(4)
    os.remove(path)
end

local function outputs()
    dbg.new(); T.wait(4)
    load(TRACK)
    dbg.timeline_paused(true); bbfx.music.seek(12); T.wait(3)
    T.check("FIX-2904 la sortie est ouverte", dbg.speaker(), info().sound_error)
    T.check("FIX-2905 fermée, plus rien ne sort", not dbg.speaker("off"))
    dbg.speaker("plugged")
    T.check("FIX-2906 une sortie branchée rouvre le son", T.wait_until(function() return dbg.speaker() end, 120))
    local sent = info().sent
    T.check("FIX-2907 et le son part de nouveau", T.wait_until(function() return info().sent > sent end, 300))
    T.near("FIX-2908 à la même place", dbg.music_position(), 12, 0.05)

    -- La sortie choisie s'en va pendant que le morceau joue : la lecture passe sur une autre, sans perdre sa place.
    dbg.music_device(dbg.music_device()[1])
    dbg.timeline_paused(false)
    T.wait_until(function() return info().sent > 48000 end, 600)
    local before, at = info().sent, dbg.music_position()
    dbg.speaker("unplugged")
    T.check("FIX-2909 la sortie se rouvre", T.wait_until(function() return info().sent < before end, 60) and dbg.speaker(), info().sent)
    local after = dbg.music_position()
    T.check("FIX-2910 la lecture n'a pas bougé", after >= at - 0.1 and after < at + 1, at .. " puis " .. after)
    T.check("FIX-2911 et continue", T.wait_until(function() return dbg.music_position() > after + 0.5 end, 300) and info().playing)
    dbg.timeline_paused(true)
    dbg.music_device("")
end

--- Bat la mesure à 120 comme un appareil MIDI, jusqu'à ce que `done` soit vrai.
local function ticking(done)
    local last, due
    return T.wait_until(function()
        local now = dbg.steady()
        due = due or now
        while due <= now do
            dbg.midi_in(0, last and due - last or 0, 0xF8, 0, 0)
            last, due = due, due + 60 / 120 / 24
        end
        return done()
    end, 1800)
end

local function outside()
    dbg.new(); T.wait(4)
    dbg.press("L")
    T.check("FIX-2912 la boucle est allumée", T.wait_until(function() return (dbg.loop_region()) end, 60))
    dbg.seek(1); dbg.timeline_paused(false); T.wait(10)
    dbg.midi_ports({ "Horloge d'essai" }, {})
    dbg.clock_source("midi_clock")
    local heard = ticking(function() return dbg.midi_clock().playing end)
    dbg.music_load(TRACK)
    T.check("FIX-2913 un morceau se charge sous une horloge du dehors", heard and ticking(function() return info().analyzed end), info().error)
    dbg.clock_source("manual")
    dbg.midi_ports()
    dbg.timeline_paused(false); dbg.seek(5)
    T.wait_until(function() return beat() < 6 end, 60)
    local last, back = beat(), 0
    T.wait_until(function()
        if beat() < last then back = back + 1 end
        last = beat()
        return back >= 2 and last > 3 and last < 5
    end, 1500)
    T.equal("FIX-2914 la boucle ne revient qu'une fois par tour", back, 2)
    T.near("FIX-2915 le son et l'image sont au même endroit", dbg.music_position(), info().seconds, 0.1)
    dbg.timeline_paused(true)
    dbg.new(); T.wait(4)
end

return T.parts({
    { "Analyse abandonnée", abandoned, timed = true },
    { "Sortie branchée et débranchée", outputs },
    { "Boucle et horloge du dehors", outside },
})
