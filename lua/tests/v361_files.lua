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
    T.equal("FIL-005 aucun brouillon ne reste", #dbg.list_files(file:match("^(.*)/"), "abime.bbfx-project.part"), 0)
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
        local kind_of = T.linux and ".txt" or ".dmp"
        write(T.tmp("tombe.lua"), "dbg.fault('" .. kind .. "')")
        T.remove_folder(other)
        T.make_folder(other .. "/settings/crashes")
        for old = 1, 7 do write(other .. "/settings/crashes/2020-01-0" .. old .. "_00-00-00" .. kind_of, "ancien") end
        T.other_studio(other, T.tmp("tombe.lua"), other .. ".log")
        local kept = dbg.list_files(other .. "/settings/crashes", kind_of)
        table.sort(kept)
        T.equal("FIL-03" .. i * 3 - 3 .. " un arrêt brutal laisse son état (" .. kind .. "), les quatre derniers sont gardés avec lui", #kept, 5)
        local state = read(other .. "/settings/crashes/" .. (kept[#kept] or "") .. kind_of)
        -- Windows : une copie de la mémoire ; Linux : la suite des appels, par leurs noms.
        local readable = T.linux and state:find("bbfx-studio", 1, true) and #state > 1000 or state:sub(1, 4) == "MDMP" and #state > 20000
        T.check("FIL-03" .. i * 3 - 2 .. " lisible, et sans rien d'énorme", readable and #state < 50000000, #state)
        T.check("FIL-03" .. i * 3 - 1 .. " le journal dit où", read(other .. ".log"):find("Its state is kept in", 1, true) ~= nil, read(other .. ".log"):sub(-300))
    end
end

--- Un dossier se lit dans le même ordre partout, et les matières qui s'appellent l'une l'autre se trouvent.
local function sameEverywhere()
    local folder = T.tmp("ordre")
    T.remove_folder(folder); T.make_folder(folder)
    for _, name in ipairs({ "c.txt", "_z.txt", "B.txt", "a.txt" }) do write(folder .. "/" .. name, name) end
    T.equal("FIL-040 par ordre alphabétique, sans regarder les majuscules", table.concat(bbfx.fs.listDir(folder), " "), "a.txt B.txt c.txt _z.txt")
    T.remove_folder(folder)
    local log, wrong = read(os.getenv("BBFX_USER_DIR") .. "/settings/bbfx.log"), {}
    for line in log:gmatch("[^\r\n]+") do if line:find("ScriptCompiler", 1, true) then wrong[#wrong + 1] = line end end
    T.check("FIL-041 le journal d'OGRE se lit", #log > 1000, #log)
    T.check("FIL-042 toutes les matières ont été comprises", #wrong == 0, wrong[1])
    T.equal("FIL-043 un nombre s'écrit avec un point, quelle que soit la langue du PC", os.setlocale(nil, "numeric"), "C")
end

return function()
    damaged(); twoStudios(); brokenFrame(); crash(); sameEverywhere()
    dbg.new(); T.wait(6)
end
