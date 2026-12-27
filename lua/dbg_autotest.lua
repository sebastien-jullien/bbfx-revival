-- Autotest du Studio : dbg.test() après quelques images, puis fermeture.
-- Code de sortie : 0 si tout passe, 1 sur un échec, 2 si le Studio s'arrête avant la fin.
dbg.expect_verdict()

local frame = 0
dbg.each_frame(function()
    frame = frame + 1
    if frame < 5 then return end
    dbg.each_frame(nil)
    dbg.quit(dbg.test() == 0 and 0 or 1)
end)
