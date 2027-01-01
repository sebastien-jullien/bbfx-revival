-- v390_noyau_2_a.lua — défauts d'avant la 3.9 corrigés dans la lecture : sauts et boucles, fonctions confiées au tempo
-- (FIX-2800 à FIX-2849).

local T = require "tests.harness"

local function beat() return dbg.show_state().beat end
local function looping() return (dbg.loop_region()) end
--- Trois sections de seize battements ; « Trois » commence au 32.
local function scene(bpm)
    dbg.new(); T.wait(4); dbg.tempo(bpm or 120)
    bbfx.score.write({ { name = "Un", bars = 4 }, { name = "Deux", bars = 4 }, { name = "Trois", bars = 4 } })
end
--- Lance la lecture à ce battement.
local function from(place)
    dbg.timeline_paused(true); dbg.seek(place); T.wait(2)
    dbg.timeline_paused(false)
end
--- La boucle d'office : les deux premières mesures.
local function loop() dbg.press("L"); return T.wait_until(looping, 60) end

local function jumps()
    scene()
    T.check("FIX-2800 la boucle est allumée", loop())
    from(1)
    bbfx.score.jump("Trois")
    T.wait_until(function() return beat() > 31 end, 600)
    T.check("FIX-2801 la section demandée après la boucle continue", T.wait_until(function() return beat() > 34 end, 300), beat())
    T.check("FIX-2802 la boucle s'est éteinte", not looping())

    -- La fin de la boucle est trop proche pour le son : le départ passe à la mesure suivante, jouée après le retour.
    loop()
    from(7.75)
    bbfx.score.jump("Trois")
    local low = beat()
    local gone = T.wait_until(function() low = math.min(low, beat()); return beat() > 31 end, 600)
    T.check("FIX-2803 demandé à la toute fin d'une boucle, le saut part", gone, beat())
    T.check("FIX-2804 après une mesure de plus", low < 4, low)

    loop()
    dbg.timeline_paused(true)
    bbfx.score.jump("Trois"); T.wait(4)
    T.check("FIX-2805 en pause aussi, la boucle s'éteint", not looping() and beat() == 32, beat())
end

local function late()
    scene()
    dbg.music_load("resources/pack/music/regie.ogg")
    T.wait_until(function() return dbg.music_info().analyzed end, 900)
    bbfx.music.setLatency(200)
    -- Deux dixièmes de seconde avant la mesure : le son de la suivante est déjà parti.
    from(5)
    T.wait_until(function() return beat() > 7.55 end, 300)
    bbfx.score.jump("Trois")
    T.wait_until(function() return beat() > 31 end, 600)
    local there = beat()
    T.check("FIX-2806 l'image continue après un saut demandé tard", T.wait_until(function() return beat() > there + 2 end, 120), beat() - there)

    -- Une boucle allumée quand sa fin est déjà partie vers la carte son.
    from(5)
    T.wait_until(function() return beat() > 7.6 end, 300)
    loop()
    local last, back = beat(), 0
    local over = dbg.steady() + 3
    while dbg.steady() < over do
        T.wait(1)
        if beat() < last then back = back + 1 end
        last = beat()
    end
    T.check("FIX-2807 une boucle allumée à sa fin ne revient qu'une fois par tour", back >= 1 and back <= 2, back)
    dbg.timeline_paused(true)
    bbfx.music.setLatency(0)
end

local function callbacks()
    scene(240)
    loop()
    dbg.timeline_paused(true); dbg.seek(0.5); T.wait(2)
    local each, chained, run = 0, 0, true
    local handle = bbfx.tempo.onSubdivision(1, function() each = each + 1 end)
    local function again() if run then chained = chained + 1; bbfx.tempo.onNextBeat(again) end end
    bbfx.tempo.onNextBeat(again)
    T.frames(20)
    T.check("FIX-2808 en pause, aucun appel", each == 0 and chained == 0, each .. " et " .. chained)

    -- Deux tours de huit battements.
    dbg.timeline_paused(false)
    local last, laps = beat(), 0
    T.wait_until(function()
        if beat() < last then laps = laps + 1 end
        last = beat()
        return laps == 2 and last > 0.5
    end, 1200)
    bbfx.tempo.off(handle); run = false
    T.near("FIX-2809 à chaque battement, retours de boucle compris", each, 16, 1)
    T.near("FIX-2810 une fonction qui se réinscrit ne perd pas son tour", chained, 16, 1)

    -- Un nœud qui s'inscrit dans l'image où un battement passe attend le suivant.
    dbg.press("L"); T.wait_until(function() return not looping() end, 60)
    local seen, gap
    local node = bbfx.LuaAnimationNode("abonne", function()
        local at = bbfx.tempo.getBeat()
        if seen and seen ~= true and math.floor(at) ~= seen then
            seen = true
            bbfx.tempo.onNextBeat(function() gap = bbfx.tempo.getBeat() - at end)
        end
        seen = seen or math.floor(at)
    end)
    node:addOutput("out")
    bbfx.Animator.instance():addNode(node)
    T.wait_until(function() return gap end, 300)
    T.near("FIX-2811 le prochain battement n'est pas celui en cours", gap or 0, 1, 0.4)
    dbg.delete("abonne"); T.wait(4)
    dbg.timeline_paused(true)
end

return T.parts({
    { "Sauts et boucles", jumps },
    { "Trop tard pour le son", late },
    { "Fonctions confiées au tempo", callbacks },
})
