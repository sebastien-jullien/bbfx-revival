-- v390_construction.lua — compiler, lancer, livrer : les défauts corrigés dans la fabrication de BBFx (FIX-3800 à FIX-3899).
--
-- La recette dit où est le dépôt (BBFX_REPO) ; lancé sans elle, le programme le cherche trois dossiers plus haut. Le paquet
-- lui-même est essayé par l'étape « package ».

local T = require "tests.harness"

local REPO = ((os.getenv("BBFX_REPO") or "../../.."):gsub("\\", "/"))
local function read(path) local f = assert(io.open(path, "rb")); local text = f:read("a"); f:close(); return text end
local function repo(path) return read(REPO .. "/" .. path) end
local function tmp(name) return (T.tmp(name):gsub("\\", "/")) end

local function versions()
    local wanted = repo("CMakeLists.txt"):match("cmake_minimum_required%(VERSION ([%d.]+)%)")
    T.check("FIX-3800 la version de CMake demandée se lit", wanted ~= nil)
    for name, path in pairs { ["find-cmake.ps1"] = "tools/find-cmake.ps1", ["le README"] = "README.md",
                              ["la page « Compiler »"] = "docs/documentation/developpeurs/compiler.md", ["la page des dépendances"] = "docs/dependencies.md" } do
        T.check("FIX-3801 " .. name .. " demande la même", repo(path):find(wanted, 1, true) ~= nil, wanted)
    end
    local major, minor = wanted:match("(%d+)%.(%d+)")
    T.check("FIX-3802 elle connaît copy_directory_if_different", tonumber(major) > 3 or tonumber(minor) >= 26, wanted)
end

local function presets()
    local text = repo("CMakePresets.json")
    T.check("FIX-3803 aucun préréglage ne nomme une version de Visual Studio", not text:find('"generator": "Visual Studio', 1, true))
    local tests = text:match('"testPresets"%s*:%s*(%b[])') or ""
    local _, all = tests:gsub('"configurePreset"', "")
    local _, strict = tests:gsub('"noTestsAction": "error"', "")
    T.check("FIX-3804 sans aucun essai, ctest échoue", all > 0 and strict == all, strict .. " sur " .. all)
end

--- Chaque bibliothèque demandée à vcpkg est cherchée par CMake sous un nom qui la rappelle, ou servie par une autre.
local function libraries()
    local cmake = repo("CMakeLists.txt"):lower():gsub("[^%a%d]", "")
    local other = { drlibs = "dr_flac", stb = "stb_image", dbus = false }       -- dbus : demandé pour SDL, sans systemd
    local unused = {}
    for name in repo("vcpkg.json"):gmatch('\n    { "name": "([^"]+)"') do
        local seen = other[name]
        if seen == nil then seen = name:gsub("^lib", "") end
        if seen and not cmake:find((seen:lower():gsub("[^%a%d]", "")), 1, true) then unused[#unused + 1] = name end
    end
    T.check("FIX-3805 chaque bibliothèque demandée est employée", #unused == 0, table.concat(unused, ", "))
end

--- « --build » appartient au lanceur : le programme le dit et continue. « --list-plugins » s'arrête avant la fenêtre.
local function build_option()
    local folder, log = tmp("lance"), tmp("lance.log")
    local ok = T.other_studio(folder, '--build" "--list-plugins', log)
    local said = read(log)
    T.check("FIX-3810 « --build » donné au programme ne l'arrête pas", ok == true, said:sub(1, 200))
    T.check("FIX-3811 il renvoie au lanceur", said:find("belongs to the launcher", 1, true) ~= nil, said:sub(1, 200))
    T.check("FIX-3812 et la suite de la ligne est lue", said:find("example.plasma-wave", 1, true) ~= nil, said:sub(-400))
    os.remove(log); T.remove_folder(folder)
end

return T.parts({
    { "Version de CMake", versions },
    { "Préréglages", presets },
    { "Bibliothèques", libraries },
    { "Option --build", build_option },
})
