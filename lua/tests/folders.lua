-- folders.lua — crée, efface et copie un dossier d'essai, sous Windows comme sous Linux.
--
--   local folders = dofile "lua/tests/folders.lua"
--   folders.remove(path); folders.make(path); folders.copy(from, to); folders.zip(folder, file)
local folders = {}
local linux = package.config:sub(1, 1) == "/"

local function run(command)
    local done = os.execute(command)
    return done == true or done == 0
end

local function back(path) return (path:gsub("/", "\\")) end

--- Dossier créé, avec ceux qui le contiennent.
function folders.make(path)
    return run(linux and 'mkdir -p "' .. path .. '"' or 'mkdir "' .. back(path) .. '" 2>NUL')
end

--- Dossier effacé, avec ce qu'il contient.
function folders.remove(path)
    return run(linux and 'rm -rf "' .. path .. '"' or 'rmdir /S /Q "' .. back(path) .. '" 2>NUL')
end

--- Contenu d'un dossier copié dans un autre, qui existe déjà.
function folders.copy(from, to)
    return run(linux and 'cp -R "' .. from .. '"/. "' .. to .. '"/' or 'xcopy /E /I /Y "' .. back(from) .. '" "' .. back(to) .. '" >NUL')
end

--- Contenu d'un dossier mis dans un ZIP. Sous Linux, demande le programme `zip`.
function folders.zip(from, file)
    if linux then return run('cd "' .. from .. '" && zip -qr "' .. file .. '" . >/dev/null 2>&1') end
    return run('powershell -NoProfile -Command "Compress-Archive -Path \'' .. back(from) .. "\\*' -DestinationPath '" .. back(file) .. '\' -Force"')
end

return folders
