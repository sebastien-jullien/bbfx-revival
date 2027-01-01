-- run_v390.lua — tests de la 3.9.0
--
-- Depuis build/windows-debug/Debug :
--   ./bbfx-studio.exe lua/tests/run_v390.lua
-- La variable d'environnement BBFX_TESTS limite aux suites citées : « field », « bodies », « library », « dmx », « fixture », « layers », « desk », « tools », « welcome », « tape », « mend_core », « mend_nodes », « mend_panels », « mend_plugins », « mend_studio ».

package.path = "lua/?.lua;" .. package.path
local T = require 'tests.harness'

local wanted = os.getenv("BBFX_TESTS")
local suites = {}
for _, name in ipairs({ "field", "bodies", "library", "dmx", "fixture", "layers", "desk", "tools", "welcome", "tape", "mend_core",
    "mend_nodes", "mend_panels", "mend_plugins", "mend_studio", "mend_stage", "mend_console", "construction",
    "contenus_avant", "effets_1_a", "effets_1_b", "lumiere_contenus", "lumiere_depart", "lumiere_essais",
    "lumiere_motifs", "lumiere_rendu", "noeuds_2_a", "noeuds_2_b", "noeuds_3", "noyau_2_a", "noyau_2_b", "panneaux_1_a",
    "panneaux_1_b", "panneaux_2_a", "panneaux_2_b", "panneaux_3_a", "panneaux_3_b", "panneaux_4_a", "panneaux_4_b",
    "panneaux_4_c", "plugins_1_a", "plugins_1_b", "plugins_3_a", "plugins_3_b", "reseau_a", "reseau_b", "shaders_1",
    "son_video_1_a", "son_video_1_b" }) do
    if not wanted or ("," .. wanted .. ","):find("," .. name .. ",", 1, true) then
        local ok, suite = pcall(require, "tests.v390_" .. name)
        table.insert(suites, { name, ok and suite or function() error(suite, 0) end })
    end
end
T.run(suites)
