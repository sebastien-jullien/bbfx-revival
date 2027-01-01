-- v390_lumiere_depart.lua — le départ : jouer au micro, l'effet à quatre coins, l'horloge MIDI reçue, et ce que BBFx dit
-- à qui le découvre (FIX-4300 à FIX-4399).
-- Sans essai : la fenêtre d'enregistrement de Windows, ffmpeg absent, et la fenêtre d'un démarrage raté.

local T = require "tests.harness"

local function tmp(name) return (T.tmp(name):gsub("\\", "/")) end
local function reset() dbg.new(); T.wait(4); dbg.toast_clear() end
local function add(kind, name, values)
    dbg.create(kind, name); T.wait_until(function() return T.exists(name) end, 100)
    for key, value in pairs(values or {}) do dbg.set_param(name, key, value) end
    T.wait(2)
end
--- Le message est affiché : on cherche le plus long morceau fixe de sa traduction.
local function said(english)
    local best = ""
    for piece in (dbg.tr(english) .. "{}"):gmatch("(.-){}") do if #piece > #best then best = piece end end
    return dbg.toast_showing(best)
end
--- Tout ce que l'interface écrit, sur une ligne.
local function written()
    dbg.read_text(); T.wait(3)
    return (dbg.shown_text():gsub("%s+", " "))
end
local function playing() local s = dbg.gallery_state(); return s.staged and not s.opening end

-- ── Jouer en direct, au micro ─────────────────────────────────────────────

local function by_ear()
    reset()
    dbg.gallery_open(true); T.wait_until(function() return dbg.gallery_state().read end, 1200)
    dbg.gallery_listen(); T.wait_until(playing, 1800)
    T.check("FIX-4300 Régie est à l'écran, avec ses commandes", playing() and not dbg.gallery_state().bare, dbg.gallery_state().error)
    T.equal("FIX-4301 aucun morceau ne passe avant le micro", dbg.music_info().path, "")
    T.check("FIX-4302 le micro est écouté", dbg.heard().live)
    T.check("FIX-4303 et BBFx le dit", said("BBFx listens to the microphone. Keys 1 to 8: the scenes.") or said("No microphone: {}"))
    dbg.gallery_escape(); T.wait(4)

    -- Le bouton puis un autre show : le second garde son morceau.
    dbg.gallery_listen(); dbg.gallery_play("show", "regie"); T.wait_until(playing, 1800)
    T.check("FIX-4304 un show choisi ensuite garde son morceau", dbg.music_info().path ~= "" and not dbg.heard().live, dbg.music_info().path)
    dbg.gallery_escape(); T.wait(4)
    dbg.gallery_open(false); reset()
end

-- ── Quatre coins ──────────────────────────────────────────────────────────

local function corners()
    reset()
    add("SceneObjectNode", "tete", { mesh_file = "ogrehead.mesh" }); add("LightNode", "lumiere")
    add("PostProcessNode", "effet", { compositor = "QuadWarp" }); T.ready(12)
    dbg.image_change(); T.wait(4)
    local still = dbg.image_change()        -- le grain qui adoucit les dégradés change à chaque image
    dbg.ui_enable("effet", false); T.wait(4)
    local change = dbg.image_change()
    T.check("FIX-4310 coins en place, l'image ne change pas", change < still + 0.05, change .. " " .. still)
    dbg.ui_enable("effet", true); T.wait(4)
    dbg.image_change(); dbg.set("effet", "tl_x", 0.2); dbg.set("effet", "bl_x", 0.2); T.wait(4)
    change = dbg.image_change()
    T.check("FIX-4311 un côté déplacé la déforme", change > still + 0.5, change)
    reset()
end

-- ── Horloge MIDI reçue ────────────────────────────────────────────────────

--- À 75 et 150 BPM, les tops gardent la même place entre deux images : lus à l'image, ils avaient tous le même retard.
local function clock()
    reset()
    dbg.midi_ports({ "Horloge d'essai" }, {}); T.wait(4)
    dbg.clock_source("midi_clock")
    for i, bpm in ipairs { 75, 150 } do
        local first = dbg.midi_beat(0, bpm)
        T.wait(240)
        local worst = 0
        for _ = 1, 120 do
            T.wait(1)
            local at = dbg.steady()
            worst = math.max(worst, math.abs(dbg.midi_clock().beat - (at - first) * bpm / 60) * 60 / bpm)
        end
        T.near("FIX-432" .. i .. " tempo suivi à " .. bpm, dbg.midi_clock().bpm, bpm, 0.15)
        T.timed("FIX-433" .. i .. " battement à moins de 3 ms à " .. bpm, worst < 0.003, string.format("%.1f ms", worst * 1000))
        dbg.midi_beat(0, 0); T.wait(80)
    end
    dbg.midi_ports(); reset()
end

-- ── Ce que BBFx dit ───────────────────────────────────────────────────────

local function track()
    reset()
    dbg.music_load("resources/pack/music/regie.ogg")
    T.check("FIX-4340 le morceau choisi est annoncé, une fois lu", T.wait_until(function() return said("{} is loaded. Space: play or pause. The Music panel is in the Connect menu.") end, 900) and dbg.music_info().ready)
    reset()
    local bad = tmp("abime.ogg")
    local file = assert(io.open(bad, "wb")); file:write("ceci n'est pas un morceau"); file:close()
    dbg.music_load(bad); T.wait_until(function() return dbg.music_info().error ~= "" end, 300); T.wait(3)
    T.check("FIX-4341 un morceau illisible dit pourquoi", dbg.toast_showing(dbg.music_info().error) and not said("{} is loaded. Space: play or pause. The Music panel is in the Connect menu."), dbg.music_info().error)
    reset(); os.remove(bad)
end

local function saved()
    reset()
    add("MathNode", "travail"); dbg.toast_clear()
    local path = tmp("enregistre.bbfx-project")
    dbg.save(path); T.wait(4)
    T.check("FIX-4342 enregistrer se dit", said("Saved: {}") and dbg.toast_showing(path))
    reset(); os.remove(path)
end

local function keys()
    reset()
    dbg.press("F1"); T.wait(4)
    T.check("FIX-4343 F1 ouvre la documentation", dbg.panel_visible("Documentation"))
    dbg.show_panel("Documentation", false); T.wait(3)
    dbg.press("F11"); T.wait(4)
    local full = dbg.ui_state().full_screen
    dbg.press("F11"); T.wait(4)
    T.check("FIX-4344 F11, sans sortie ouverte, met BBFx en plein écran et l'en sort", full and not dbg.ui_state().full_screen)
end

local function sentences()
    reset()
    dbg.focus_panel("Inspector"); T.wait(3)
    local text = written()
    local function has(english) return text:find((dbg.tr(english):gsub("%%s", "")), 1, true) ~= nil end
    T.check("FIX-4345 l'Inspecteur vide dit quoi faire", has("Click an object in the 3D view, or a node in the graph: its settings appear here."), text)
    T.check("FIX-4346 la barre d'état parle de l'entrée son", has("Sound input: %s"), text)
    for _, name in ipairs { "Toggle Music", "Toggle Lights" } do
        local count = 0
        for _, label in ipairs(dbg.palette_find(name)) do if label == name then count = count + 1 end end
        T.equal("FIX-4347 " .. name .. " est une seule fois dans la palette", count, 1)
    end
end

return T.parts({
    { "Au micro", by_ear },
    { "Quatre coins", corners },
    { "Horloge reçue", clock, timed = true },
    { "Morceau annoncé", track },
    { "Projet enregistré", saved },
    { "F1 et F11", keys },
    { "Phrases", sentences },
})
