-- partition.lua — donne au morceau de la bande-annonce sa carte exacte (tempo, coups, parties), tirée de sa partition
--
-- `annonce.py` le lance dans le Studio. BBFX_FILMS_MUSIC est le morceau ; sa partition porte le même nom, en .json, et la
-- carte s'écrit à côté, en .map.json. Sans elle, les coups seraient devinés à l'écoute.
--
-- Auteur : Sébastien Jullien

local T = require("tests.harness")
local song = os.getenv("BBFX_FILMS_MUSIC") or error("BBFX_FILMS_MUSIC: the song")
local name = song:gsub("%.%w+$", "")

T.run({ { "partition", function()
    dbg.music_load(song)
    T.wait(4)
    T.wait_until(function() return dbg.music_info().analyzed end, 60000)
    dbg.music_map_write(name .. ".json", name .. ".map.json")
    T.check("PARTITION " .. dbg.music_info().bpm .. " battements par minute", true)
end } })
