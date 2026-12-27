-- studio_only.lua — pour les scripts qui se servent du Studio (`dbg`, sorties, MIDI et OSC)
--
--   if not require 'studio_only' ('demo_midi_live') then return end
--
-- Lancé avec bbfx.exe, le script le dit et s'arrête proprement (code 0).

return function(name)
    if dbg then return true end
    print("")
    print("[" .. name .. "] This demo needs the Studio:")
    print("    bbfx-studio.exe lua/demos/" .. name .. ".lua")
    print("")
    bbfx.Engine.instance():stopRendering()
    return false
end
