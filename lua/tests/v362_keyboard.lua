-- v362_keyboard.lua — Ctrl+Z et Ctrl+Y répondent toujours (OBJ-362-201, 202)
--
-- Un clic dans un champ de recherche lui donne le clavier, et rien ne le montre ensuite. Jusqu'à la 3.6.1,
-- Ctrl+Z restait alors sans effet, alors que Ctrl+S agissait.
local T = require 'tests.harness'

local function click(x, y)
    dbg.mouse(x, y, false); T.wait(3); dbg.mouse(x, y, true); T.wait(2); dbg.mouse(x, y, false); T.wait(4)
end

--- Donne le clavier au premier champ trouvé, depuis le haut ou depuis le bas de ce panneau.
local function take(panel, from)
    local x, y, w, h = dbg.panel_rect(panel)
    for step = 8, 110, 6 do
        click(x + w * 0.4, from == "bas" and y + h - step or y + step + 20)
        if dbg.ui_state().typing then return true end
    end
    return false
end

return function()
    dbg.new(); T.wait(6)
    dbg.create("MathNode", "calc"); T.wait(4)
    for _, one in ipairs({ { "Presets", "haut" }, { "Console", "bas" } }) do
        local panel, from = one[1], one[2]
        dbg.show_panel(panel, true); T.wait(6)
        dbg.ui_enable("calc", false); T.wait(2)
        T.check("KEY-001 un clic donne le clavier au champ de " .. panel, take(panel, from))
        dbg.press("Z", "ctrl"); T.wait(3)
        T.check("KEY-002 Ctrl+Z annule quand même (" .. panel .. ")", dbg.ui_state().typing and dbg.is_enabled("calc"))
        dbg.press("Y", "ctrl"); T.wait(3)
        T.check("KEY-003 Ctrl+Y rétablit (" .. panel .. ")", not dbg.is_enabled("calc"))
        dbg.press("G"); T.wait(3)
        T.check("KEY-004 une lettre reste au champ (" .. panel .. ")", not dbg.ui_state().gizmo_keyboard)
        dbg.press("Escape"); T.wait(3)
        dbg.ui_enable("calc", true); T.wait(2)
    end
end
