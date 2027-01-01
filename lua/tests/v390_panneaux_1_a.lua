-- v390_panneaux_1_a.lua — défauts d'avant la 3.9 corrigés dans les panneaux : questions l'une après l'autre, solo d'un effet,
-- favoris, plugins en ligne (FIX-2400 à FIX-2449). Ceux qui demandent un clic sont dans StudioTests.cpp.

local T = require "tests.harness"

local INSTALL, PALETTE, EXPORT, LEAVE = "Install plugin", "Command Palette", "Export", "Unsaved changes"

local function read(path) local f = io.open(path, "rb"); if not f then return nil end; local text = f:read("a"); f:close(); return text end
local function reset() dbg.new(); T.wait(4); dbg.toast_clear() end
local function asks(title) return dbg.question():find(title, 1, true) ~= nil end
local function wait_for(title) return T.wait_until(function() return asks(title) end) end
local function nothing_asked() return dbg.question() == "" and dbg.install_question() == "" end
--- Vrai si cette fenêtre reste devant pendant dix images : deux fenêtres qui se referment l'une l'autre n'y arrivent pas.
local function stays(title)
    for _ = 1, 10 do
        T.wait(1)
        if not (asks(title) and dbg.panel_visible(dbg.question())) then return false end
    end
    return true
end

local function one_by_one()
    reset()
    dbg.install_question("Premier"); dbg.install_question("Second")
    T.check("FIX-2405 deux plugins : une question s'ouvre", wait_for(INSTALL), dbg.question())
    T.wait(10)
    T.equal("FIX-2406 et parle toujours du premier", dbg.install_question(), "Premier")
    dbg.press("Escape")
    T.check("FIX-2407 le second a la sienne ensuite", T.wait_until(function() return dbg.install_question() == "Second" and asks(INSTALL) end))
    dbg.press("Escape")
    T.check("FIX-2408 puis plus rien n'est demandé", T.wait_until(nothing_asked), dbg.question())
end

local function in_turn()
    reset()
    dbg.press("P", "ctrl shift")
    T.check("FIX-2400 la palette s'ouvre", wait_for(PALETTE), dbg.question())
    dbg.install_question("Attente")
    T.check("FIX-2401 une question qui arrive la laisse à l'écran", stays(PALETTE), dbg.question())
    dbg.press("Escape")
    T.check("FIX-2402 et vient quand elle se ferme", wait_for(INSTALL), dbg.question())
    dbg.press("Escape")
    T.wait_until(nothing_asked)

    dbg.create("MathNode", "travail"); T.wait_until(function() return T.exists("travail") and dbg.project_modified() end)
    dbg.press("E", "ctrl")
    wait_for(EXPORT)
    if dbg.project_modified() then dbg.request("exit") end      -- sans travail à perdre, il quitterait pour de bon
    T.check("FIX-2403 quitter pendant qu'une fenêtre est ouverte : la question se voit et reste", wait_for(LEAVE) and stays(LEAVE), dbg.question())
    dbg.answer_leave("cancel")
    T.check("FIX-2404 annuler rend la fenêtre d'avant", wait_for(EXPORT) and stays(EXPORT), dbg.question())
    dbg.press("Escape")
    T.wait_until(nothing_asked)
end

local function while_playing()
    reset()
    dbg.performance_mode(true); T.wait(4)
    dbg.install_question("Spectacle")
    local said = dbg.tr("A plugin is waiting for your answer: the question shows when you leave this view")
    T.check("FIX-2411 pendant un spectacle, un message dit qu'un plugin attend", T.wait_until(function() return dbg.toast_showing(said) end))
    T.equal("FIX-2409 sans fenêtre sur l'image", dbg.question(), "")
    dbg.performance_mode(false)
    T.check("FIX-2410 la question vient en sortant", wait_for(INSTALL), dbg.question())
    dbg.press("Escape")
    T.wait_until(nothing_asked)
    dbg.show_panel("Gallery", true); T.wait(4)
    dbg.install_question("Galerie")
    T.check("FIX-2413 sur la galerie, elle se voit tout de suite", wait_for(INSTALL), dbg.question())
    dbg.press("Escape")
    T.wait_until(nothing_asked)
    dbg.show_panel("Gallery", false); T.wait(4)
end

local function favourites()
    local names = { "essai_a", "essai_b", "essai_c", "essai_d" }
    local path = dbg.favorite("Mesh", names[1])
    dbg.favorite("Mesh", names[2]); dbg.favorite("Mesh", names[3])
    local before = read(path) or ""
    T.check("FIX-2420 trois favoris dans le fichier", before:find("essai_a", 1, true) and before:find("essai_b", 1, true) and before:find("essai_c", 1, true), before)
    local draft = path .. ".part"               -- un dossier à la place du brouillon : le disque refuse l'écriture
    T.make_folder(draft)
    dbg.favorite("Mesh", names[4])
    T.equal("FIX-2421 une écriture refusée laisse le fichier d'avant", read(path), before)
    T.shell('rmdir "' .. (T.linux and draft or draft:gsub("/", "\\")) .. '"')
    for _, name in ipairs(names) do dbg.favorite("Mesh", name) end
    T.check("FIX-2423 retirés, ils quittent le fichier", not (read(path) or ""):find("essai_", 1, true))
end

local function solo()
    local function build()
        reset()
        for _, name in ipairs { "un", "deux", "trois" } do
            dbg.create("PostProcessNode", name); T.wait_until(function() return T.exists(name) end)
            dbg.set_param(name, "compositor", "Invert")
        end
        dbg.set("trois", "enabled", 0); T.wait(4)
    end
    local function lit()
        local out = {}
        for _, name in ipairs { "un", "deux", "trois" } do if dbg.get(name, "enabled") == 1 then out[#out + 1] = name end end
        return table.concat(out, " ")
    end
    local function press(name) dbg.effect_solo(name); T.wait(4) end
    build()
    press("un"); press("deux")
    T.equal("FIX-2430 d'un solo à l'autre, un seul effet reste allumé", lit(), "deux")
    press("deux")
    T.equal("FIX-2431 l'éteindre rend l'état d'avant le premier", lit(), "un deux")
    press("un"); dbg.undo(); T.wait(4)
    T.equal("FIX-2432 l'annulation rend tout", lit(), "un deux")
    press("deux")
    T.equal("FIX-2433 le solo suivant répond", lit(), "deux")
    build()
    press("un")
    T.equal("FIX-2434 un autre projet aux mêmes noms commence sans solo", lit(), "un")
    press("un")
    T.equal("FIX-2435 et retrouve son propre état", lit(), "un deux")
end

return T.parts({
    { "Questions une à une", one_by_one },
    { "Une fenêtre à la fois", in_turn },
    { "Pendant un spectacle", while_playing },
    { "Favoris", favourites },
    { "Solo d'un effet", solo },
})
