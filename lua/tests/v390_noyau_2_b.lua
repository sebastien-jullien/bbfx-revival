-- v390_noyau_2_b.lua — défauts du noyau d'avant la 3.9 corrigés : temps joué, renommages, compte des pas, lancement
-- (FIX-2850 à FIX-2899). L'animation des objets reliés est dans `dbg.test()`, ANIM-011 à 015.

local T = require "tests.harness"

local function write(path, text) local f = assert(io.open(path, "wb")); f:write(text); f:close() end
local function read(path) local f = io.open(path, "rb"); if not f then return nil end; local text = f:read("a"); f:close(); return text end
local function reset() dbg.new(); T.wait(4); dbg.set("time", "bpm", 120); dbg.toast_clear() end
local function add(kind, name)
    dbg.create(kind, name); T.wait_until(function() return T.exists(name) end, 100)
    T.wait(2)
end
local function rename(from, to)
    dbg.rename(from, to)
    return T.wait_until(function() return T.exists(to) and not T.exists(from) end, 100)
end
local function undo(back) dbg.undo(); return T.wait_until(function() return T.exists(back) end, 100) end
--- Rouvre la scène avec ces parties en plus, écrites en JSON.
local function reopen_with(parts)
    local path = T.tmp("noyau_2_b.bbfx-project")
    dbg.save(path)
    write(path, (read(path):gsub("}%s*$", "," .. parts .. "}")))
    dbg.new(); T.wait(3); dbg.load(path); T.wait(6)
    os.remove(path)
end

-- ── Horloge du dehors ─────────────────────────────────────────────────────

local CLOCK, START, STOP, CONTINUE, POSITION = 0xF8, 0xFA, 0xFC, 0xFB, 0xF2

local function played()
    reset()
    dbg.midi_ports({ "Horloge d'essai" }, {})
    dbg.clock_source("midi_clock")
    local last, due
    local function send(at, status, a, b) dbg.midi_in(0, last and at - last or 0, status, a or 0, b or 0); last = at end
    --- Bat la mesure à ce tempo ; `seen` est appelée à chaque image.
    local function run(bpm, seconds, seen)
        local over = dbg.steady() + seconds
        while dbg.steady() < over do
            local now = dbg.steady()
            due = due or now
            while due <= now do send(due, CLOCK); due = due + 60 / bpm / 24 end
            T.wait(1)
            if seen then seen() end
        end
    end
    run(120, 1)
    send(dbg.steady(), START); run(120, 0.3); send(dbg.steady(), STOP)
    send(dbg.steady(), POSITION, 8000 % 128, 8000 // 128)       -- le battement 2000
    send(dbg.steady(), CONTINUE); run(120, 1)
    T.check("FIX-2850 la position envoyée est loin", dbg.get("time", "beat") > 1990, dbg.get("time", "beat"))
    local before, back, from, start = dbg.get("time", "total"), 0, dbg.get("time", "total"), dbg.steady()
    local images, still = 0, 0
    local function look()
        local now = dbg.get("time", "total")
        back, before = math.max(back, before - now), now
        images, still = images + 1, still + (dbg.get("time", "dt") > 0 and 0 or 1)
    end
    run(120, 3, look); run(126, 6, look)
    T.check("FIX-2851 le temps joué ne recule jamais quand le tempo change", back < 0.001, string.format("%.3f s en arrière", back))
    T.near("FIX-2852 et avance comme le vrai", before - from, dbg.steady() - start, 1)
    T.equal("FIX-2853 chaque image dure son vrai temps : les vitesses en secondes ne s'arrêtent pas", still, 0)
    dbg.create("MathNode", "calcul"); T.wait_until(function() return T.exists("calcul") end, 100)
    local soon = dbg.get("time", "beat") + 10
    reopen_with(([["score":{"cues":[{"action":"set_param:calcul.a=3","beat":%.3f}]}]]):format(soon))
    dbg.clock_source("midi_clock")
    run(126, 7)
    T.near("FIX-2854 la partition se joue sous cette horloge", dbg.get("calcul", "a"), 3)
    send(dbg.steady(), STOP); T.wait(4)
    dbg.clock_source("manual"); dbg.midi_ports()
end

-- ── Renommages ────────────────────────────────────────────────────────────

local function pads()
    reset()
    add("SceneObjectNode", "Torus"); add("SceneObjectNode", "Torus.001")
    dbg.trigger_set_action(0, 0, "set_param:Torus.scale.x=2")
    dbg.trigger_set_action(0, 1, "set_param:Torus.001.scale.x=3")
    local function both(id, first, title)
        dbg.trigger_fire(0, 0); dbg.trigger_fire(0, 1); T.wait(4)
        T.near(id .. " " .. title .. " : le pad du premier le change", dbg.get(first, "scale.x"), 2)
        T.near(id .. " " .. title .. " : celui du second aussi", dbg.get("Torus.001", "scale.x"), 3)
        dbg.trigger_fire(0, 0); dbg.trigger_fire(0, 1); T.wait(4)
    end
    T.check("FIX-2855 renommer un objet", rename("Torus", "Anneau"))
    both("FIX-2856", "Anneau", "renommé")
    T.check("FIX-2857 annuler", undo("Torus"))
    both("FIX-2858", "Torus", "annulé")
end

local function cues()
    reset()
    add("MathNode", "calcul")
    reopen_with([["score":{"sections":[{"name":"calcul","bar":0,"bars":4}],"cues":[{"action":"set_param:calcul.a=3"},{"action":"scene:calcul","beat":1},{"action":"section:calcul","beat":2}]}]])
    T.check("FIX-2860 renommer un nœud nommé par la partition", rename("calcul", "somme"))
    local found = dbg.score_json().cues
    T.equal("FIX-2861 son réglage suit", found[1] and found[1].action, "set_param:somme.a=3")
    T.equal("FIX-2862 sa scène aussi", found[2] and found[2].action, "scene:somme")
    T.equal("FIX-2863 la section du même nom garde le sien", found[3] and found[3].action, "section:calcul")
end

local function fading()
    reset()
    add("MathNode", "calcul"); dbg.set("calcul", "a", 0)
    reopen_with([=["chords":[{"name":"Monte","startBeat":4,"endBeat":40,"hue":0.2,"transitionBeats":8,"snapshot":[{"node":"calcul","port":"a","value":10}]}]]=])
    dbg.set("time", "bpm", 240)
    dbg.seek(3); dbg.timeline_paused(false)
    T.check("FIX-2864 un fondu commence", T.wait_until(function() return dbg.get("calcul", "a") > 1 end, 600), dbg.get("calcul", "a"))
    rename("calcul", "somme")
    T.check("FIX-2865 et va à son terme sous le nouveau nom", T.wait_until(function() return math.abs(dbg.get("somme", "a") - 10) < 0.01 end, 600), dbg.get("somme", "a"))
    dbg.timeline_paused(true)
end

local function code()
    reset()
    add("SceneObjectNode", "un"); add("LuaAnimationNode", "code")
    dbg.link("un", "entity", "code", "entity"); T.wait(2)
    local function height(y) return "local o = node:getTargetSceneNode()\nif o then o:setPosition(Ogre.Vector3(0, " .. y .. ", 0)) end" end
    dbg.write_code("code", height(34)); T.wait(4)
    rename("un", "premier")
    dbg.write_code("code", height(56))
    T.check("FIX-2866 un code Lua garde son objet renommé", T.wait_until(function() return dbg.shown_place("premier").y == 56 end, 60), dbg.shown_place("premier").y)
    undo("un"); dbg.write_code("code", height(78))
    T.check("FIX-2867 et quand le nom revient", T.wait_until(function() return dbg.shown_place("un").y == 78 end, 60), dbg.shown_place("un").y)
end

local function nowhere()
    reset()
    dbg.trigger_set_action(0, 0, "section:Introuvable")
    dbg.trigger_fire(0, 0); T.wait(2)
    T.check("FIX-2868 un pad vers une section absente le dit", dbg.toast_showing("Introuvable"))
end

-- ── Pas au tempo ──────────────────────────────────────────────────────────

local function steps()
    reset()
    add("TextureCycleNode", "suite")
    dbg.set_param("suite", "textures", "BumpyMetal.jpg;RustySteel.jpg;Chrome.jpg"); dbg.set_param("suite", "mode", "bpm_synced")
    dbg.set_param("suite", "transition_time", "0")
    dbg.timeline_paused(true); dbg.seek(200.25); dbg.set_param("suite", "auto_advance_bpm", "1"); T.ready(6)
    local before = dbg.node_state("suite").params.next_texture
    for pace = 1.1, 2, 0.1 do dbg.set_param("suite", "auto_advance_bpm", tostring(pace)); T.wait(2) end
    T.equal("FIX-2870 changer l'allure ne fait pas défiler la suite", dbg.node_state("suite").params.next_texture, before)
end

-- ── Lancement ─────────────────────────────────────────────────────────────

local function launched()
    local mine = "noyau_2_b_" .. os.time()      -- à lui : un moteur resté ouvert tiendrait le dossier d'avant
    local folder, script, out = T.tmp(mine), T.tmp(mine .. "_arguments.lua"), T.tmp(mine .. "_recu.txt")
    T.make_folder(folder .. "/essai/settings")
    write(folder .. "/essai/settings/shaders.cache", "la réserve commune d'avant")
    write(script, ('local f = io.open(%q, "w"); f:write(tostring(arg[2]), "\\n", (bbfx.userFile("essai", "txt"):gsub("\\\\", "/"))); f:close()\n' ..
        'bbfx.Animator.instance():addNode(bbfx.LuaAnimationNode("fin", function() bbfx.Engine.instance():stopRendering() end))'):format(out))
    -- Lancé depuis un autre dossier, avec un BBFX_USER_DIR relatif à celui-là.
    T.shell(T.linux and ('here="$PWD"; cd "%s" && BBFX_USER_DIR=essai "$here/bbfx" "%s" perlin > journal.txt 2>&1'):format(folder, script)
        or ('cd /d "%s" && set "BBFX_USER_DIR=essai" && "%%CD%%\\bbfx.exe" "%s" perlin > journal.txt 2>&1'):format((folder:gsub("/", "\\")), script))
    local given, place = (read(out) or ""):match("^(%C*)%c+(%C*)")
    T.equal("FIX-2872 le premier argument est le script, le suivant est pour lui", given, "perlin")
    T.check("FIX-2876 un BBFX_USER_DIR relatif part du dossier du lancement", place and place:find(mine .. "/essai/", 1, true), place)
    if dbg.programs_recalled() then
        T.equal("FIX-2874 la réserve de shaders commune d'avant est retirée", read(folder .. "/essai/settings/shaders.cache"), nil)
    end
    T.remove_folder(folder); os.remove(script); os.remove(out)
end

return T.parts({
    { "Temps joué sous une horloge du dehors", played },
    { "Pads d'un objet renommé", pads },
    { "Partition et renommage", cues },
    { "Fondu et renommage", fading },
    { "Code Lua et renommage", code },
    { "Section absente", nowhere },
    { "Pas au tempo", steps },
    { "Arguments et dossiers", launched },
})
