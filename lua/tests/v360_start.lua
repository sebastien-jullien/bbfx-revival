-- v360_start.lua — ce que dure un démarrage jusqu'à la première image d'un show (OBJ-360-420).
-- Lancé deux fois de suite par bbfx-tests.ps1 avec les mêmes réglages : la deuxième fois, les programmes
-- graphiques sont déjà prêts.

package.path = "lua/?.lua;" .. package.path
local T = require "tests.harness"

T.run({ { "un show s'ouvre", function()
    local programs = dbg.programs_created()
    dbg.show_open("ignition", false)
    T.wait_until(function() return #T.nodes() > 10 end, 2000)
    T.wait(12)
    for bar = 1, 32, 4 do dbg.seek((bar - 1) * 4) T.wait(3) end
    T.check("STA-001 le show est ouvert", #T.nodes() > 10, #T.nodes())
    -- BBFX_TURN : « premier » démarrage avec ces réglages, ou un des suivants.
    local turn = os.getenv("BBFX_TURN")
    if turn and not dbg.programs_recalled() then print("  NON JUGÉ: STA-002 ce pilote ne sait pas garder un programme assemblé")
    elseif turn == "premier" then T.check("STA-002 rien n'est gardé d'avant", dbg.programs_recalled() == 0, dbg.programs_recalled())
    elseif turn then T.check("STA-002 les programmes gardés sont repris", dbg.programs_recalled() > 0, dbg.programs_recalled()) end
    print("[Start] programs " .. programs .. " -> " .. dbg.programs_created())
end } })
