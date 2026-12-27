-- captures_panneaux.lua — une image de la fenêtre du Studio pour chaque panneau.
-- Usage : BBFX_DOC_SHOTS=<dossier> bbfx-studio --default <chemin>/captures_panneaux.lua
-- La scène montrée est la démo « VJ Full ». Les images sont recadrées ensuite par `recadrer.ps1`.
package.path = "lua/?.lua;" .. package.path
local T = require "tests.harness"
local OUT = os.getenv("BBFX_DOC_SHOTS") or "."
local ONLY = os.getenv("BBFX_DOC_ONLY")

local PANELS = {
    "Console", "Set Editor", "Scene Hierarchy", "Compositor Stack", "Shader Gallery", "Material Editor",
    "Undo History", "MIDI Activity", "MIDI Mapping", "Effect Rack", "Output Manager", "OSC Browser",
    "Surface Editor", "Master View", "Learn Panel", "Plugin Manager", "Plugin Errors", "Community Browser",
    "Author Profile", "Gamepad", "About", "Shortcuts", "Settings",
}

T.run({ { "captures", function()
    dbg.window_size(1600, 1000)
    T.wait(260)      -- les listes de presets se remplissent au fil des images
    dbg.toast_clear() dbg.mouse(700, 940, false) T.wait(6)
    dbg.window_shot(OUT .. "/00_accueil.png") T.wait(3)
    dbg.open_demo("demo_vj_full") T.wait(80)
    dbg.window_shot(OUT .. "/01_demo_vj_full.png") T.wait(3)
    for _, name in ipairs(PANELS) do
        local file = name:lower():gsub("%s+", "_")
        if not ONLY or ONLY:find(file, 1, true) then
            dbg.show_panel(name, true) T.wait(14)
            dbg.window_shot(OUT .. "/p_" .. file .. ".png") T.wait(3)
            dbg.show_panel(name, false) dbg.press("Escape") T.wait(3)
        end
    end
    T.check("captures faites", true)
end } })
