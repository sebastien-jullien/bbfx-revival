-- bake_demos.lua — régénère les projets `.bbfx-project` des démos à partir de leurs builders
--
-- La source d'une démo est son `<nom>_builder.lua`. Chaque démo est ouverte par le même chemin
-- que « File → Open Demo », puis enregistrée : le projet et le menu donnent la même scène.
--
-- Depuis le dossier de l'exécutable :
--   ./bbfx-studio.exe lua/demos/projects/bake_demos.lua
-- Les projets sont écrits à côté des builders de ce dossier : les recopier ensuite dans
-- bbfx-revival/lua/demos/projects/.
--
-- Auteur : Sébastien Jullien

local FOLDER = "lua/demos/projects/"

local names = {}
for _, name in ipairs(dbg.list_files(FOLDER, "_builder.lua")) do
    if name:match("^demo_") then table.insert(names, name) end
end

local failed = 0
local function bake()
    for _ = 1, 10 do coroutine.yield() end
    for _, name in ipairs(names) do
        dbg.new()
        for _ = 1, 4 do coroutine.yield() end
        dbg.open_demo(name)
        for _ = 1, 6 do coroutine.yield() end      -- créations, liens et disposition faits
        local saved = dbg.save(FOLDER .. name .. ".bbfx-project")
        if not saved then failed = failed + 1 end
        print(string.format("[bake_demos] %s : %s", name, saved and "enregistrée" or "ÉCHEC"))
    end
    print(string.format("[bake_demos] %d démos, %d échec(s)", #names, failed))
end

local work = coroutine.create(bake)
dbg.each_frame(function()
    local ok, message = coroutine.resume(work)
    if not ok then print("[bake_demos] " .. tostring(message)); failed = failed + 1 end
    if coroutine.status(work) == "dead" then
        dbg.each_frame(nil)
        dbg.quit(failed == 0 and #names > 0 and 0 or 1)
    end
end)
