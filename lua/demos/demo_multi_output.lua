-- demo_multi_output.lua — BBFx v3.4 "Stage"
-- Demonstrates: 3 simultaneous output windows, each with a different quad warp preset.
-- Scene: an ogre head, deformed by Perlin, that swings.
--
-- Usage:
--   bbfx-studio.exe lua/demos/demo_multi_output.lua
--
-- After launch, open "Stage > Output Manager" (Ctrl+Shift+O) to manage the outputs.

package.path = "lua/?.lua;" .. package.path
if not require 'studio_only' ('demo_multi_output') then return end

local dbg = dbg  -- debug/command interface

-- ── Create scene ────────────────────────────────────────────────────────────
dbg.create("PerlinFxNode", "perlin")
dbg.create("SceneObjectNode", "head")
dbg.create("LFONode", "swing")
dbg.create("LightNode", "lamp")
dbg.set("lamp", "position.x", 80)
dbg.set("lamp", "position.y", 120)
dbg.set("lamp", "position.z", 200)

dbg.set_param("head", "mesh_file", "ogrehead.mesh")
dbg.set("perlin", "displacement", 0.1)
dbg.set("swing", "frequency", 0.1)
dbg.set("swing", "amplitude", 60)

dbg.link("head", "entity", "perlin", "entity")
dbg.link("swing", "out", "head", "rotation.y")

-- Optional: audio-reactive if analyzer is present
if dbg.list and type(dbg.list) == "function" then
    local nodes = dbg.list()
    for _, n in ipairs(nodes) do
        if n:find("AudioAnalyzerNode") then
            dbg.create("ArtnetOutputNode", "dmx1")
            dbg.artnet_quick_assign("dmx1")
            print("[demo_multi_output] Audio analyzer found → DMX auto-linked")
            break
        end
    end
end

-- ── Create 3 output windows ─────────────────────────────────────────────────
-- (These commands call OutputManager, which creates real SDL windows.)
-- In automated test mode, windows are hidden; in studio mode they appear.
print("[demo_multi_output] Creating 3 output windows...")
dbg.output_add(1280, 720)  -- output 0
dbg.output_add(1280, 720)  -- output 1
dbg.output_add(1280, 720)  -- output 2

-- ── Apply different quad warp on each output ─────────────────────────────────
-- Output 0: slight keystone (top wider)
dbg.output_warp(0,
    0.1, 0.0,   -- TL shifted right
    0.9, 0.0,   -- TR shifted left
    0.0, 1.0,   -- BL identity
    1.0, 1.0)   -- BR identity

-- Output 1: mild pincushion (center push)
dbg.output_warp(1,
    0.0, 0.05,  0.95, 0.05,
    0.0, 0.95,  0.95, 0.95)

-- Output 2: identity (straight)
dbg.output_warp_reset(2)

print("[demo_multi_output] Setup complete.")
print("  Use 'Stage > Output Manager' to adjust each output's warp and blend.")
print("  Press Ctrl+Shift+1 for PANIC ALL (picture straight again on every output).")
