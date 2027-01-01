-- v390_panneaux_1_b.lua — défauts d'avant la 3.9 corrigés dans les panneaux : Rack d'effets, liaisons, console, palette,
-- navigateur de plugins (FIX-2450 à FIX-2499).

local T = require "tests.harness"

local function add(kind, name)
    dbg.create(kind, name); T.wait_until(function() return T.exists(name) end, 100)
end
local function reset() dbg.new(); T.wait(4); dbg.toast_clear() end
--- La touche reliée à ce nœud, telle que le projet la garde ; nil s'il n'en a pas.
local function key_of(node) return dbg.state_json("/extra/effectRack/keyBindings/" .. node) end
local function press(...) dbg.press(...); T.wait(3) end
local function learn(node, key) dbg.rack_learn_key(node); press(key) end

local function taken()
    reset(); add("MathNode", "flash")
    for _, key in ipairs { "Space", "+", "F6" } do
        dbg.toast_clear(); learn("flash", key)
        T.check("FIX-2450 " .. key .. " a déjà un rôle : elle est refusée", key_of("flash") == nil and dbg.rack_learning())
        T.check("FIX-2451 et un message le dit", dbg.toast_showing((dbg.tr("{} already has a role in BBFx: choose another key"):gsub("{} ?", ""))))
    end
    press("M")
    T.check("FIX-2452 l'apprentissage continue jusqu'à une touche libre", key_of("flash") ~= nil and not dbg.rack_learning())
    local depth = dbg.undo_depth()
    press("M")
    T.equal("FIX-2453 la touche reliée éteint le nœud", dbg.get("flash", "enabled"), 0)
    press("M")
    T.equal("FIX-2454 puis le rallume", dbg.get("flash", "enabled"), 1)
    T.equal("FIX-2455 sans entrer dans l'historique", dbg.undo_depth(), depth)
end

local function let_go()
    reset(); add("MathNode", "flash")
    dbg.rack_learn_key("flash"); press("S", "ctrl shift"); press("S", "ctrl shift")
    T.check("FIX-2456 un raccourci ne se relie pas", key_of("flash") == nil)
    dbg.show_panel("Effect Rack", true); T.wait(4)
    dbg.rack_learn_key("flash"); T.wait(2)
    dbg.show_panel("Effect Rack", false); T.wait(4)
    T.check("FIX-2457 le Rack refermé n'attend plus de touche", not dbg.rack_learning())
    dbg.rack_learn_key("flash"); dbg.delete("flash")
    T.wait_until(function() return not T.exists("flash") end, 100); T.wait(2)
    T.check("FIX-2458 le nœud supprimé non plus", not dbg.rack_learning())
end

local function renamed()
    reset(); add("MathNode", "flash")
    learn("flash", "G"); dbg.delete("flash"); T.wait_until(function() return not T.exists("flash") end, 100)
    add("MathNode", "eclat"); learn("eclat", "H")
    dbg.rename("eclat", "flash"); T.wait(4)
    press("H")
    T.equal("FIX-2459 un nœud renommé garde sa touche, même si un disparu portait ce nom", dbg.get("flash", "enabled"), 0)
    press("G")
    T.equal("FIX-2460 l'ancienne touche ne fait plus rien", dbg.get("flash", "enabled"), 0)
end

local function mapping()
    reset(); dbg.learn_clear(); add("MathNode", "calcul")
    local function bound() return dbg.state_json("/extra/learnBindings") or "" end
    dbg.learn_start("calcul", "a"); T.wait(2)
    dbg.midi_inject(0, 0xB0, 21, 64); T.wait(4)
    local learned = bound()
    T.check("FIX-2461 une liaison s'apprend", learned:find("calcul", 1, true) ~= nil, learned)
    dbg.gamepad_profile("resources/mappings/xbox_dj_setup.bbfx-gamepad-mapping"); T.wait(4)
    T.check("FIX-2462 un mapping de manette change les liaisons", bound() ~= learned)
    dbg.undo(); T.wait(3)
    T.equal("FIX-2463 Ctrl+Z rend celles d'avant", bound(), learned)
    dbg.undo(); T.wait(3)
    T.check("FIX-2464 et défait l'apprentissage", bound():find("calcul", 1, true) == nil, bound())
    dbg.redo(); T.wait(3)
    T.equal("FIX-2465 rétablir le refait", bound(), learned)
    dbg.learn_clear()
end

local function console()
    local function run(line) dbg.console_run(line); T.wait(4); return dbg.console_run() end
    T.equal("FIX-2466 une expression montre sa valeur", run("1+1"), "--> 2")
    T.equal("FIX-2467 « return » aussi", run("return 4"), "--> 4")
    run("console_essai = 3")
    T.equal("FIX-2468 une instruction s'exécute", console_essai, 3)
    T.check("FIX-2469 une erreur se dit", run("1 +"):find("error", 1, true) ~= nil)
    console_essai = nil
end

local function found()
    T.equal("FIX-2470 un nom en deux mots s'écrit dans une adresse", dbg.in_address("Jean Dupont & Cie"), "Jean%20Dupont%20%26%20Cie")
    T.check("FIX-2471 la palette trouve le mot de sa colonne de droite", #dbg.palette_find(dbg.tr("Shows")) > 0)
end

return T.parts({
    { "Touches prises", taken },
    { "Apprentissage abandonné", let_go },
    { "Nœud renommé", renamed },
    { "Mapping annulable", mapping },
    { "Console", console },
    { "Adresse et palette", found },
})
