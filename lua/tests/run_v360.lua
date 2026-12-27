-- run_v360.lua — tests de la 3.6
--
-- Depuis build/windows-debug/Debug :
--   ./bbfx-studio.exe lua/tests/run_v360.lua
-- La variable d'environnement BBFX_TESTS limite aux suites citées : « gallery,score ».

package.path = "lua/?.lua;" .. package.path
local T = require 'tests.harness'

local all = { "music", "score", "scene", "export", "light", "many", "clips", "pack", "matrix", "gallery", "remote", "clock", "take", "loading", "speed" }
local wanted = os.getenv("BBFX_TESTS")
local suites = {}
for _, name in ipairs(all) do
    if not wanted or ("," .. wanted .. ","):find("," .. name .. ",", 1, true) then
        local ok, suite = pcall(require, "tests.v360_" .. name)
        table.insert(suites, { name, ok and suite or function() error(suite, 0) end })
    end
end
T.run(suites)
