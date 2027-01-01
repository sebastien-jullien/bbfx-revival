-- v390_panneaux_2_a.lua — défauts d'avant la 3.9 corrigés dans l'Inspecteur et les Liaisons (FIX-2500 à FIX-2549).
--
-- Les gestes à la souris et au clavier sont dans StudioTests.cpp (U-2500 à U-2507) ; cette suite les lance.

local T = require "tests.harness"

local CC = 0xB0
local HALF = 64 / 127

--- Branche cet appareil, et attend que le Studio l'ait vu.
local function plug(name)
    dbg.midi_ports({ name }, {})
    T.wait_until(function() return table.concat(dbg.midi_devices(), ",") == name end, 600)
    T.wait(2)
end
local function turn(channel, value) dbg.midi_in(0, 0.001, CC + channel - 1, 7, value); T.wait(3) end
--- Relie une entrée au contrôle 7 de ce canal.
local function learn(port, channel)
    dbg.learn_start("cible", port); T.wait(2)
    turn(channel, 64)
    return T.wait_until(function() return not dbg.learn_pending() end, 60)
end
local function read(path) local f = assert(io.open(path, "rb")); local text = f:read("a"); f:close(); return text end
local function write(path, text) local f = assert(io.open(path, "wb")); f:write(text); f:close() end

-- ── Canal et appareil d'une liaison ─────────────────────────────────────────
local function channels()
    dbg.new(); T.wait(4); dbg.learn_clear()
    plug("Pupitre")
    dbg.create("MathNode", "cible")
    T.wait_until(function() return T.exists("cible") end, 100)
    T.check("FIX-2500 deux faders de même numéro s'apprennent, chacun sur son canal", learn("a", 1) and learn("b", 2))
    turn(1, 64); turn(2, 127)
    T.near("FIX-2501 le fader du canal 2 conduit son entrée", dbg.get("cible", "b"), 1, 1e-3)
    T.near("FIX-2502 et pas celle du canal 1", dbg.get("cible", "a"), HALF, 1e-3)

    local path = T.tmp("liaisons.bbfx-project")
    dbg.save(path); dbg.new(); T.wait(3)
    dbg.load(path); T.wait_until(function() return T.exists("cible") end, 300); T.wait(4)
    turn(1, 32); turn(2, 96)
    T.near("FIX-2503 rouvert, le projet garde le canal", dbg.get("cible", "a"), 32 / 127, 1e-3)
    T.near("FIX-2504 de chaque liaison", dbg.get("cible", "b"), 96 / 127, 1e-3)

    -- Un projet d'avant la 3.9 ne disait ni le canal, ni l'appareil : tous les canaux répondent.
    local text = read(path):gsub('"channel"%s*:%s*%d+%s*,', ""):gsub('"device"%s*:%s*"Pupitre"%s*,', "")
    write(path, text)
    dbg.new(); T.wait(3)
    dbg.load(path); T.wait_until(function() return T.exists("cible") end, 300); T.wait(4)
    turn(5, 127)
    T.near("FIX-2505 une liaison d'avant répond à tous les canaux", dbg.get("cible", "a"), 1, 1e-3)
    T.near("FIX-2506 comme toutes celles du même numéro", dbg.get("cible", "b"), 1, 1e-3)

    os.remove(path)
    dbg.learn_clear(); dbg.midi_ports(); dbg.new(); T.wait(4)
end

-- ── L'Inspecteur, à la souris et au clavier ─────────────────────────────────
local function by_hand()
    dbg.new(); T.wait(4)
    for i, name in ipairs({ "U-2500", "U-2501", "U-2502", "U-2503", "U-2504", "U-2505", "U-2506", "U-2507" }) do
        local result = {}
        dbg.run_ui_tests(name); T.wait(2)
        T.wait_until(function() result = dbg.ui_tests_result(); return result.done end, 6000)
        local failed = table.concat(result.failed or {}, " ; ")
        T.check(("FIX-%d %s passe"):format(2509 + i, name), result.done and not failed:find(name, 1, true), failed)
    end
    T.clear()
end

return T.parts({
    { "Canaux des liaisons", channels },
    { "Inspecteur", by_hand },
})
