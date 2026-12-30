-- catalogue.lua — photographie les modèles et les matières, et relève ce que chaque contenu dit de lui.
--
-- Appelé par catalogue.ps1, qui en fait une page. Rien n'est écrit à la main : un contenu ajouté y paraît tout seul.
-- BBFX_CATALOGUE : dossier de travail ; BBFX_MODELS et BBFX_MATTERS : noms, séparés par des points-virgules.

package.path = "lua/?.lua;" .. package.path
local T = require "tests.harness"

local OUT = assert(os.getenv("BBFX_CATALOGUE"), "BBFX_CATALOGUE is not set")

local function names(variable)
    local list = {}
    for name in (os.getenv(variable) or ""):gmatch("[^;]+") do table.insert(list, name) end
    return list
end

--- Une ligne par contenu, colonnes séparées par des tabulations : sorte, clé, titre, famille, phrase, chiffres.
local file = assert(io.open(OUT .. "/contents.tsv", "w"))
local function row(...)
    local cells = {}
    for i, cell in ipairs({ ... }) do cells[i] = tostring(cell or ""):gsub("%s+", " ") end
    file:write(table.concat(cells, "\t"), "\n")
end

T.run({ { "catalogue", function()
    dbg.gallery_open(true)
    T.wait_until(function() return dbg.gallery_state().read end, 600)
    local state = dbg.gallery_state()
    dbg.gallery_open(false)
    for _, kind in ipairs({ "show", "scene", "effect" }) do
        for _, key in ipairs(state[kind .. "s"]) do
            local one = dbg.gallery_describe(kind, key)
            row(kind, key, one.title, dbg.tr(one.family or ""), dbg.tr(one.about or ""), one.facts)
        end
    end

    dbg.new()
    T.wait(10)
    dbg.hdr(true)
    dbg.performance_mode(true)
    dbg.create("EnvironmentNode", "studio")
    dbg.create("SceneObjectNode", "sujet")
    dbg.create("LightNode", "cle")
    dbg.create("ShotNode", "plan")
    T.wait(6)
    dbg.set_param("studio", "surroundings", "studio_softbox")
    dbg.set_param("cle", "light_type", "point")
    for port, value in pairs { ["position.x"] = -90, ["position.y"] = 110, ["position.z"] = 120, power = 1.4, reach = 600 } do dbg.set("cle", port, value) end
    dbg.set("studio", "strength", 0.55)
    dbg.set("sujet", "rotation.y", 28)

    local function picture(kind, name, title)
        T.wait(14)
        T.check(name, (dbg.node_error("sujet") or "") == "", dbg.node_error("sujet"))
        dbg.screenshot(string.format("%s/%s_%s.png", OUT, kind, name:gsub("[ /]", "_")))
        T.wait(2)
        row(kind, name:gsub("[ /]", "_"), title, "", "", "")
    end
    for _, name in ipairs(names("BBFX_MODELS")) do
        dbg.set_param("sujet", "mesh_file", name .. ".mesh")
        picture("model", name, name .. ".mesh")
    end
    dbg.set_param("sujet", "mesh_file", "sphere.mesh")
    for _, name in ipairs(names("BBFX_MATTERS")) do
        dbg.set_param("sujet", "material", name)
        picture("matter", name, name:gsub("^Matter/", ""))
    end
    file:close()
end } })
