-- previews.lua — filme deux secondes et demie de chaque scène et de chaque effet de la galerie, en boucle.
--
-- Appelé par previews.ps1, qui range ensuite les images sur une planche (resources/pack/thumbs/<nom>.jpg).
-- BBFX_PREVIEWS : dossier des films ; BBFX_LIST : noms voulus, séparés par des virgules (vide = tous).

package.path = "lua/?.lua;" .. package.path
local T = require "tests.harness"

local OUT = assert(os.getenv("BBFX_PREVIEWS"), "BBFX_PREVIEWS is not set")
local WANTED = os.getenv("BBFX_LIST") or ""
local BPM, FROM, SECONDS = 126, 96, 2.5         -- « Régie », à son premier temps fort

T.run({ { "previews", function()
    dbg.gallery_open(true)
    T.wait_until(function() return dbg.gallery_state().read end, 600)
    local state = dbg.gallery_state()
    for kind, list in pairs { scene = state.scenes, effect = state.effects } do
        for _, key in ipairs(list) do
            if WANTED == "" or ("," .. WANTED .. ","):find("," .. key .. ",", 1, true) then
                dbg.gallery_play(kind, key)
                T.wait(3)
                T.wait_until(function() return not dbg.gallery_state().opening end, 3000)
                T.wait(5)
                dbg.export_part { target = OUT .. "/" .. key .. ".mp4", width = 512, height = 288, fps = 30, from = FROM, to = FROM + SECONDS * BPM / 60, loop = true }
                T.wait(2)
                local done = T.wait_until(function() return not dbg.exporting() end, 6000)
                T.check(key, done and dbg.export_error() == "", dbg.export_error())
                dbg.gallery_escape()
                T.wait(3)
            end
        end
    end
end } })
