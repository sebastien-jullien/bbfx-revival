-- run_v353.lua — tests de la 3.5.3
--
-- Depuis build/windows-debug/Debug :
--   ./bbfx-studio.exe lua/tests/run_v353.lua
-- La variable d'environnement BBFX_TESTS limite aux suites citées : « presets,audio ».

package.path = "lua/?.lua;" .. package.path
local T = require 'tests.harness'

local all = { "presets", "audio", "video", "types", "projects", "contents", "tempo", "graph", "studio", "performance", "shortcuts", "controllers", "outputs", "ui", "effects", "plugins", "delivery", "show", "reported" }
local wanted = os.getenv("BBFX_TESTS")
if wanted == "nomic" then all = { "nomic" } end   -- à part : demande un pilote audio inexistant
local suites = {}
for _, name in ipairs(all) do
    if not wanted or ("," .. wanted .. ","):find("," .. name .. ",", 1, true) then
        local ok, suite = pcall(require, "tests.v353_" .. name)
        table.insert(suites, { name, ok and suite or function() error(suite, 0) end })
    end
end
T.run(suites)
