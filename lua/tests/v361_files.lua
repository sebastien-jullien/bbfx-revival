-- v361_files.lua — les fichiers de l'utilisateur : abîmés, partagés entre deux Studios, ou au moment d'un arrêt brutal
local T = require 'tests.harness'

local function write(path, text) local f = assert(io.open(path, "wb")); f:write(text); f:close() end
local function read(path) local f = assert(io.open(path, "rb")); local text = f:read("a"); f:close(); return text end
local USER = ((os.getenv("BBFX_USER_DIR") or "."):gsub("\\", "/"))

--- Avant la 3.6.0, un nombre impossible s'écrivait « null » : le projet refusait ensuite de s'ouvrir.
local function damaged()
    local file = T.tmp("abime.bbfx-project")
    dbg.new(); T.wait(6)
    dbg.create("SceneObjectNode", "objet"); dbg.create("MathNode", "calcul"); T.wait(4)
    dbg.set("calcul", "a", 7); T.wait(3)
    dbg.save(file)
    local text, count = read(file):gsub('"chords"%s*:%s*%[%s*{', '"chords": [{ "snapshot": [{"node":"objet","port":"position.x","value":null},'
        .. '{"node":"objet","port":"position.y","value":3}],', 1)
    T.equal("FIL-001 fichier abîmé comme en 3.5.3", count, 1)
    write(file, text)
    dbg.new(); T.wait(6)
    T.check("FIL-002 il s'ouvre", dbg.load(file)); T.wait(10)
    T.check("FIL-003 avec ses nœuds et leurs valeurs", T.exists("objet") and T.exists("calcul") and dbg.get("calcul", "a") == 7)
    dbg.save(file)
    local saved = read(file)
    T.check("FIL-004 la valeur manquante est oubliée, les autres gardées", not saved:find('"value"%s*:%s*null') and saved:find('"position.y"', 1, true) ~= nil)
    T.equal("FIL-005 aucun brouillon ne reste", #dbg.list_files(file:match("^(.*)/"), "abime.bbfx-project.tmp"), 0)
end

--- Deux Studios sans nom écrivaient la même copie automatique.
local function twoStudios()
    local folder = USER .. "/documents/autosave"
    local function copies() return #dbg.list_files(folder, ".bbfx-project") end
    dbg.new(); T.wait(6)
    dbg.create("MathNode", "premier"); T.wait(4)
    dbg.autosave(); T.wait(3)
    local first = read(folder .. "/untitled.bbfx-project")
    local before = copies()
    T.check("FIL-010 le premier Studio a sa copie", first:find('"premier"', 1, true) ~= nil)
    dbg.own_session(false)
    dbg.create("MathNode", "second"); T.wait(4)
    dbg.autosave(); T.wait(3)
    dbg.own_session(true)
    T.equal("FIL-011 celle du premier n'a pas changé", read(folder .. "/untitled.bbfx-project"), first)
    T.equal("FIL-012 le second a la sienne", copies(), before + 1)
end

--- Une erreur au milieu du dessin : l'image suivante doit pouvoir commencer.
local function brokenFrame()
    dbg.break_frame(); T.wait(10)
    T.equal("FIL-020 l'erreur est notée une fois", dbg.forget_errors("broken on purpose"), 1)
    dbg.create("MathNode", "apres"); T.wait(6)
    T.check("FIL-021 le Studio continue", T.exists("apres") and #dbg.frame_errors() == 0, table.concat(dbg.frame_errors(), " ; "))
end

--- Un arrêt brutal garde l'état du programme, pour savoir ensuite où il s'est arrêté.
local function crash()
    for i, kind in ipairs({ "address", "abort" }) do
        local other = T.tmp("studio_qui_tombe_" .. kind)
        local win = other:gsub("/", "\\")
        write(T.tmp("tombe.lua"), "dbg.fault('" .. kind .. "')")
        os.execute('rmdir /S /Q "' .. win .. '" 2>nul')
        os.execute('mkdir "' .. win .. '\\settings\\crashes"')
        for old = 1, 7 do write(other .. "/settings/crashes/2020-01-0" .. old .. "_00-00-00.dmp", "ancien") end
        os.execute('"set "BBFX_USER_DIR=' .. win .. '" && .\\bbfx-studio.exe "' .. T.tmp("tombe.lua") .. '" > "' .. win .. '.log" 2>&1"')
        local kept = dbg.list_files(other .. "/settings/crashes", ".dmp")
        table.sort(kept)
        T.equal("FIL-03" .. i * 3 - 3 .. " un arrêt brutal laisse son état (" .. kind .. "), les quatre derniers sont gardés avec lui", #kept, 5)
        local state = read(other .. "/settings/crashes/" .. (kept[#kept] or "") .. ".dmp")
        T.check("FIL-03" .. i * 3 - 2 .. " lisible, et sans rien d'énorme", state:sub(1, 4) == "MDMP" and #state > 20000 and #state < 50000000, #state)
        T.check("FIL-03" .. i * 3 - 1 .. " le journal dit où", read(other .. ".log"):find("Its state is kept in", 1, true) ~= nil, read(other .. ".log"):sub(-300))
    end
end

return function()
    damaged(); twoStudios(); brokenFrame(); crash()
    dbg.new(); T.wait(6)
end
