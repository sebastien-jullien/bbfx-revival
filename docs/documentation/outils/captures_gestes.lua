-- captures_gestes.lua — captures qui demandent une vraie manipulation : une prise au fader et une matière livrée par un plugin.
-- Usage, depuis le dossier du Studio, avec BBFX_USER_DIR défini :
--   1. copier outils/exemple_matieres/mon-nom.matieres dans BBFX_USER_DIR/documents/plugins ;
--   2. BBFX_DOC_OUT=<dossier>/scenes bbfx-studio.exe <chemin>/captures_gestes.lua
package.path = "lua/?.lua;" .. package.path
local T = require "tests.harness"
local OUT = assert(os.getenv("BBFX_DOC_OUT"), "BBFX_DOC_OUT manque")
local function shot(name) dbg.toast_clear() T.wait(4) dbg.window_shot(OUT .. "/" .. name .. ".png") T.wait(4) end
local function click(x, y) dbg.mouse(x, y, false) T.wait(3) dbg.mouse(x, y, true) T.wait(2) dbg.mouse(x, y, false) T.wait(5) end
local function drag(x0, y0, x1, y1)
    dbg.mouse(x0, y0, false) T.wait(3) dbg.mouse(x0, y0, true) T.wait(3)
    for i = 1, 14 do dbg.mouse(x0 + (x1 - x0) * i / 14, y0 + (y1 - y0) * i / 14, true) T.wait(1) end
    T.wait(3) dbg.mouse(x1, y1, false) T.wait(8)
end
local function start() dbg.window_size(1600, 1000) T.wait(12) dbg.new() T.wait(8) dbg.toast_clear() end

T.run({ { "prise", function()
    start() dbg.create("LightNode", "lampe") T.wait(10) dbg.fader_auto() T.wait(3)
    dbg.keyframe("lampe", "power", 0, 1) T.wait(5)
    local _, y = dbg.lane_point("lampe", "power", 0, 10)
    click(222, y + 9) dbg.timeline_paused(false) click(294, 740)          -- R, puis REC
    dbg.performance_mode(true) T.wait(12)
    local f for _, r in ipairs(dbg.perf_layout()) do if r.name == "fader" and not f then f = r end end
    local x = (f.x0 + f.x1) / 2
    drag(x, f.y0 + 50, x, f.y0 + 8) T.wait(10) drag(x, f.y0 + 8, x, f.y0 + 80)
    dbg.performance_mode(false) T.wait(10) click(294, 740) dbg.timeline_paused(true) T.wait(6)
    dbg.mouse(700, 940, false) shot("timeline_prise")
end }, { "matiere", function()
    start() T.check("le plugin d'exemple s'allume", bbfx.plugin.enable("mon-nom.matieres")) T.wait(10)
    dbg.create("SceneObjectNode", "tete") dbg.create("LightNode", "lampe") T.wait(10)
    dbg.set_param("tete", "mesh_file", "ogrehead.mesh") T.wait(6)
    dbg.set("lampe", "position.x", 60) dbg.set("lampe", "position.y", 80) dbg.set("lampe", "position.z", 120)
    dbg.set_param("tete", "material", "MesMatieres/Or") dbg.clear_selection() T.wait(12) dbg.mouse(700, 940, false) shot("tuto_matiere")
    bbfx.plugin.disable("mon-nom.matieres") T.wait(4)
end } })
