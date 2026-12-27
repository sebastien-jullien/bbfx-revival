-- run_v361.lua — tests de la 3.6.1, version corrective
--
-- Depuis build/windows-debug/Debug :
--   ./bbfx-studio.exe lua/tests/run_v361.lua
-- La variable d'environnement BBFX_TESTS limite aux suites citées : « safety,files ».

package.path = "lua/?.lua;" .. package.path
local T = require 'tests.harness'

local wanted = os.getenv("BBFX_TESTS")
local suites = {}
for _, name in ipairs({ "safety", "files", "projection", "arrivals", "rate", "repaired" }) do
    if not wanted or ("," .. wanted .. ","):find("," .. name .. ",", 1, true) then
        local ok, suite = pcall(require, "tests.v361_" .. name)
        table.insert(suites, { name, ok and suite or function() error(suite, 0) end })
    end
end
T.run(suites)
