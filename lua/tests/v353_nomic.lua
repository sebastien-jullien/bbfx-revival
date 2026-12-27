-- v353_nomic.lua — un PC sans micro (OBJ-353-124)
--
-- À lancer avec un pilote audio qui n'existe pas : SDL_AUDIO_DRIVER=aucun.
-- bbfx-tests.ps1 vérifie en plus que le journal ne contient qu'un seul avertissement.

local T = require "tests.harness"

return function()
    dbg.new(); T.wait(4)
    dbg.create("BeatDetectorNode", "bd"); T.wait(5)
    T.equal("MIC-001 la chaîne audio se crée quand même", #T.nodes(), 3)
    dbg.create("AudioCaptureNode", "autre"); T.wait(60)
    T.equal("MIC-002 niveau à zéro", dbg.get("bd_analyzer", "rms"), 0)
    T.equal("MIC-003 aucun battement", dbg.get("bd", "beat"), 0)
    for i = 0, 7 do T.equal("MIC-004 bande " .. i .. " à zéro", dbg.get("bd_analyzer", "band_" .. i) or 0, 0) end
    dbg.set("autre", "enabled", 0); T.wait(3); dbg.set("autre", "enabled", 1); T.wait(30)
    T.graph_is_sound("MIC-005 graphe sain")
end
