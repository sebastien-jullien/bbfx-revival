-- v353_package.lua — le dossier livré, lancé seul (EPIC-260)
--
-- Lancé par bbfx-tests.ps1 depuis un autre dossier, sans les outils de développement, sur un
-- dossier du programme en lecture seule. Les essais eux-mêmes ne sont pas livrés : ils viennent du dépôt.

package.path = (os.getenv("BBFX_REPO") or "."):gsub("\\", "/") .. "/bbfx-revival/lua/?.lua;" .. package.path
local T = require "tests.harness"

local function exists(path) local f = io.open(path, "rb"); if f then f:close() end; return f ~= nil end

local function delivered()
    T.check("PKG-001 le Studio se place dans son dossier", exists("resources.cfg") and exists("lua/helpers.lua"))
    T.check("PKG-002 sans les essais", not exists("lua/tests/harness.lua"))
    for _, copy in ipairs({ "bombe_clean.ogg", "bombe_original.ogg.bak", "bombe_reverse_q63.ogg", "bombe_with_dups.ogg.bak", "theora.dll" }) do
        T.check("PKG-004 sans la copie de travail " .. copy, not exists("resources/video/" .. copy))
    end
    T.check("PKG-003 licence et historique livrés", exists("LICENSE") and exists("CHANGELOG.md"))
    T.check("PKG-010 le Studio s'ouvre sur une scène montée", #T.nodes() > 0)
    dbg.new(); T.wait(10)
    T.check("PKG-010 Nouveau rend une scène vide, avec son horloge", #T.nodes() == 0 and dbg.node_type("time") ~= "")
    for _, preset in ipairs({ "perlin_pulse", "neon_geometry" }) do
        dbg.new(); T.wait(4); dbg.load_preset(preset); T.wait(20)
        T.check("PKG-011 preset " .. preset, #T.nodes() > 0 and #dbg.frame_errors() == 0)
    end
    dbg.open_template("full_performance"); T.wait(30)
    T.check("PKG-012 modèle de projet", #T.nodes() > 3)
    dbg.request("demo", "demo_texture_set"); T.wait(4)
    if dbg.asking_to_leave() then dbg.answer_leave("discard") end
    T.wait(60)
    T.check("PKG-013 démo visible", #T.nodes() > 3 and dbg.image_stats().busy > 0.05, dbg.image_stats().busy)
    T.check("PKG-014 plugins livrés trouvés", #bbfx.plugin.list() >= 3, #bbfx.plugin.list())
    local project = dbg.user_folder("projects") .. "/livré.bbfx-project"
    dbg.save(project); T.wait(2)
    T.check("PKG-020 un projet s'enregistre", exists(project))
    T.check("PKG-021 un export se fait", dbg.export_start(dbg.user_folder("exports") .. "/livre", 160, 90, 30, 1), dbg.export_error())
    T.wait_until(function() return not dbg.exporting() end, 200)
    T.equal("PKG-022 jusqu'au bout", dbg.export_frames(), 30)
    T.equal("PKG-099 aucune erreur pendant ce temps", #dbg.frame_errors(), 0)
end

T.run({ { "paquet", delivered } })
