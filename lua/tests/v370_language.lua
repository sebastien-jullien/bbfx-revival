-- v370_language.lua — l'interface en français et en anglais (OBJ-370-101 à 123)
--
-- Les textes sont dans resources/lang/fr.json, l'anglais pour clé. tools/lang/check.py contrôle ce fichier ;
-- ici, c'est le programme qui parle.
local T = require 'tests.harness'
local repo = os.getenv("BBFX_REPO") and os.getenv("BBFX_REPO"):gsub("\\", "/")
if repo then package.path = repo .. "/tools/lang/?.lua;" .. package.path end

local function read(path) local f = assert(io.open(path, "rb")); local text = f:read("a"); f:close(); return text end
local function write(path, text) local f = assert(io.open(path, "wb")); f:write(text); f:close() end
local function tmp(name) return (T.tmp(name):gsub("\\", "/")) end
local function has(list, wanted) for _, one in ipairs(list) do if one == wanted then return true end end return false end
local FRENCH = "resources/lang/fr.json"

local function in_language(code, action)
    local before = dbg.language()
    dbg.language(code); T.wait(2)
    local ok, err = pcall(action)
    dbg.language(before); T.wait(2)
    if not ok then error(err, 0) end
end

return T.parts {
    { "Choisir la langue", function()
        T.check("LNG-001 français et anglais sont proposés", has(dbg.languages(), "fr Français") and has(dbg.languages(), "en English"), table.concat(dbg.languages(), ", "))
        T.equal("LNG-002 un système français a le français", dbg.language_for("fr-FR,en-US"), "fr")
        T.equal("LNG-002 un système anglais a l'anglais", dbg.language_for("en-GB"), "en")
        T.equal("LNG-002 un système allemand a l'anglais", dbg.language_for("de-DE"), "en")
        T.equal("LNG-002 un système allemand puis français a le français", dbg.language_for("de-DE,fr-CA"), "fr")
        dbg.create("MathNode", "calc"); T.wait(4)
        in_language("fr", function()
            T.equal("LNG-003 le changement vaut tout de suite", dbg.tr("Settings"), "Réglages")
            T.check("LNG-003 sans toucher au projet", T.exists("calc"))
        end)
        T.equal("LNG-003 et dans l'autre sens", dbg.tr("Settings"), "Settings")
        local ok = pcall(dbg.language, "xx")
        T.check("LNG-003 une langue inconnue est refusée", not ok)
    end },

    { "Un fichier par langue", function()
        local folder = tmp("langues")
        T.make_folder(folder)
        write(folder .. "/it.json", '{ "language": "Italiano", "texts": { "Save": "Salva", "%d nodes": "%s nodi" } }')
        write(folder .. "/faux.json", "ceci n'est pas du JSON")
        dbg.language_folder(folder)
        T.check("LNG-010 un fichier ajouté apparaît dans la liste", has(dbg.languages(), "it Italiano"), table.concat(dbg.languages(), ", "))
        dbg.language("it")
        T.equal("LNG-010 et ses textes servent", dbg.tr("Save"), "Salva")
        T.equal("LNG-011 sans traduction, l'anglais", dbg.tr("Settings"), "Settings")
        T.equal("LNG-012 un texte dont les % diffèrent est écarté", dbg.tr("%d nodes"), "%d nodes")
        dbg.language("en"); dbg.language_folder("resources/lang")
        T.remove_folder(folder)
        T.check("LNG-010 les langues livrées reviennent", has(dbg.languages(), "fr Français"))
    end },

    { "La même identité dans les deux langues", function()
        local texts = bbfx.json.decode(read(FRENCH)).texts
        local count, other = 0, {}
        in_language("fr", function()
            for english in pairs(texts) do
                count = count + 1
                if not dbg.same_id(english) then other[#other + 1] = english end
            end
        end)
        T.check("LNG-020 " .. count .. " libellés gardent leur identité", count > 1500 and #other == 0, other[1])
        dbg.show_panel("Inspector", true); T.wait(6)
        local before = { dbg.panel_rect("Inspector") }
        in_language("fr", function()
            T.wait(6)
            T.equal("LNG-021 un panneau garde sa place", table.concat({ dbg.panel_rect("Inspector") }, " "), table.concat(before, " "))
        end)
    end },

    { "Tous les caractères", function()
        in_language("fr", function() T.equal("LNG-030 la police a tous ceux du français", dbg.missing_glyphs(read(FRENCH)), "") end)
        T.equal("LNG-030 et les guillemets, œ, É, ’", dbg.missing_glyphs("œŒ É « » ’ … – ° × ç Ç ñ ÿ Ÿ"), "")
    end },

    { "Les nœuds", function()
        in_language("fr", function()
            T.equal("LNG-040 une sorte de nœud", dbg.node_name("LightNode"), "Lumière")
            T.equal("LNG-040 une entrée", dbg.port_name("SceneObjectNode", "position.x"), "Place X")
            T.equal("LNG-040 une entrée d'une longue suite", dbg.port_name("ArtnetOutputNode", "ch12"), "Canal 12")
            T.equal("LNG-040 un réglage d'un effet d'image", dbg.port_name("PostProcessNode", "bloom_radius"), "Taille du halo")
            T.equal("LNG-040 un choix", dbg.choice_name("LightNode", "directional"), "Soleil")
            T.check("LNG-040 une aide", dbg.port_help("BeatTriggerNode", "decay"):find("secondes", 1, true) ~= nil)
            -- Toutes les sortes, avec tout ce qu'elles ont : le nom vient de la liste du programme, pas d'un relevé.
            local bare, own = {}, bbfx.json.decode(read(FRENCH))
            for _, kind in ipairs(dbg.types()) do
                if not own.nodes[kind] or not own.nodes[kind].name then bare[#bare + 1] = kind end
            end
            T.check("LNG-041 chaque sorte de nœud a un nom français", #dbg.types() >= 70 and #bare == 0, table.concat(bare, ", "))
        end)
        T.equal("LNG-040 en anglais, le nom technique", dbg.node_name("LightNode"), "LightNode")
    end },

    { "Un projet ne change pas avec la langue", function()
        local first, one, two = tmp("premier.bbfx-project"), tmp("anglais.bbfx-project"), tmp("francais.bbfx-project")
        dbg.open_template("beat_machine"); T.ready(); T.wait(10)
        dbg.save(first)
        dbg.load(first); T.ready(); T.wait(10)
        dbg.save(one)
        in_language("fr", function()
            dbg.load(first); T.ready(); T.wait(10)
            T.equal("LNG-050 ouvert en français, rien ne manque", #dbg.load_problems(), 0)
            dbg.save(two)
        end)
        -- Ligne à ligne, sauf la durée de la dernière image et l'heure d'enregistrement.
        local function lines(path)
            local out = {}
            for line in read(path):gmatch("[^\r\n]+") do out[#out + 1] = line:gsub('"dt": [%d%.e%-]+', '"dt": 0'):gsub('("[cm][ro][ed][%a]+": "%d+%-%d+%-%d+T)[%d:]+', '%1') end
            return out
        end
        local english, french, other = lines(one), lines(two), {}
        for i = 1, math.max(#english, #french) do
            if english[i] ~= french[i] then other[#other + 1] = tostring(english[i]) .. " / " .. tostring(french[i]) end
        end
        T.check("LNG-050 enregistré en français, le même contenu", #english == #french and #other == 0, #other .. " lignes : " .. table.concat(other, " | ", 1, math.min(#other, 6)))
        T.check("LNG-051 aucun mot français dans le fichier", not read(two):find("Lumi\195\168re", 1, true) and not read(two):find("D\195\169formation", 1, true))
        os.remove(first); os.remove(one); os.remove(two)
        dbg.new(); T.wait(4)
    end },

    { "Chercher avec les mots des deux langues", function()
        in_language("fr", function()
            T.wait_until(function() return dbg.gallery_state().read end, 600)
            for _, pair in ipairs({ { "fire", "feu" }, { "light", "lumière" }, { "galaxy", "galaxie" } }) do
                local english, french = dbg.gallery_find(pair[1]), dbg.gallery_find(pair[2])
                T.check("LNG-060 « " .. pair[1] .. " » trouve des contenus", #english > 0)
                if pair[1] ~= "light" then
                    -- Une recherche prend aussi les mots qui commencent de même : « feu » trouve « feuille ».
                    local shown, lost = ", " .. table.concat(french, ", ") .. ", ", {}
                    for _, title in ipairs(english) do if not shown:find(", " .. title .. ", ", 1, true) then lost[#lost + 1] = title end end
                    T.equal("LNG-060 « " .. pair[2] .. " » trouve les mêmes", table.concat(lost, ", "), "")
                else
                    T.check("LNG-060 « " .. pair[2] .. " » aussi", #french > 0)
                end
            end
            for _, word in ipairs({ "lumière", "lumiere", "light", "LightNode" }) do
                T.check("LNG-061 « " .. word .. " » trouve LightNode", has(dbg.find_types(word), "LightNode"), table.concat(dbg.find_types(word), ", "))
            end
            T.check("LNG-062 une commande se trouve en français", has(dbg.palette_find("réglages"), "Settings..."), table.concat(dbg.palette_find("réglages"), ", "))
            T.check("LNG-062 et en anglais", has(dbg.palette_find("settings"), "Settings..."))
        end)
        T.check("LNG-063 en anglais, la recherche reste la même", has(dbg.find_types("light"), "LightNode") and #dbg.gallery_find("fire") > 0)
    end },

    { "Les descriptions des contenus", function()
        if not repo then return T.check("LNG-070 le dépôt est à côté", true) end
        local contents = require "contents"
        local known = bbfx.json.decode(read(repo .. "/tools/lang/contents.json"))
        local files, old, bare, texts = contents.files(repo), {}, {}, bbfx.json.decode(read(FRENCH)).texts
        for _, one in ipairs(contents.all(files, repo)) do
            if table.concat(one.texts, "|") ~= table.concat(known[one.file] or {}, "|") then old[#old + 1] = one.file end
            for _, text in ipairs(one.texts) do if not texts[text] then bare[#bare + 1] = text end end
        end
        T.check("LNG-070 le relevé des contenus est à jour (tools/lang/read_contents.lua)", #files >= 190 and #old == 0, table.concat(old, ", "))
        T.check("LNG-071 chaque texte des contenus a sa traduction", #bare == 0, bare[1])
    end },

    { "Les traductions d'un plugin", function()
        local id = "essais.langue"
        if bbfx.plugin.info(id) then bbfx.plugin.uninstall(id) end
        local dir = tmp("plugin_langue")
        T.make_folder(dir); T.make_folder(dir .. "/lang")
        write(dir .. "/manifest.json", bbfx.json.encode({
            id = id, name = id, version = "1.0.0", type = "Node", bbfx_version = ">=3.5", author = { name = "Essais" },
            description = "Essai", category = "Custom", license = "MIT", entry = "init.lua", tags = { "essai" }, permissions = {},
        }))
        write(dir .. "/init.lua", "return {}")
        write(dir .. "/lang/fr.json", '{ "texts": { "Petal count": "Nombre de pétales" }, "nodes": { "EssaiFlower": { "name": "Fleur", "names": { "petals": "Pétales" } } } }')
        local done = bbfx.plugin.install(dir)
        T.remove_folder(dir)
        T.check("LNG-080 le plugin d'essai s'installe", done.ok, done.error)
        in_language("fr", function()
            T.equal("LNG-080 éteint, il ne traduit rien", dbg.tr("Petal count"), "Petal count")
            bbfx.plugin.enable(id)
            T.equal("LNG-081 activé, ses textes servent", dbg.tr("Petal count"), "Nombre de pétales")
            T.equal("LNG-081 et le nom de ses nœuds", dbg.node_name("EssaiFlower") .. " " .. dbg.port_name("EssaiFlower", "petals"), "Fleur Pétales")
            T.equal("LNG-081 ceux de BBFx restent", dbg.tr("Settings"), "Réglages")
        end)
        T.equal("LNG-081 en anglais, l'anglais", dbg.tr("Petal count"), "Petal count")
        bbfx.plugin.disable(id)
        in_language("fr", function() T.equal("LNG-082 arrêté, ils partent avec lui", dbg.tr("Petal count"), "Petal count") end)
        bbfx.plugin.uninstall(id)
    end },

    { "Les parties d'un morceau, par leur nom à l'écran", function()
        dbg.new(); T.wait(3)
        dbg.score_edit("insert", 0, 0, 4, "Chorus")
        T.check("LNG-085 en anglais, « Refrain » n'est rien", dbg.section_point("Chorus") ~= nil and dbg.section_point("Refrain") == nil)
        in_language("fr", function()
            T.check("LNG-085 en français, « Refrain » est « Chorus »", dbg.section_point("Refrain") ~= nil and dbg.section_point("Refrain") == dbg.section_point("Chorus"))
            dbg.score_edit("insert", 0, 16, 4, "verse 2")
            T.check("LNG-085 « couplet 2 » est « verse 2 », sans majuscule", dbg.section_point("couplet 2") ~= nil and dbg.section_point("couplet 2") == dbg.section_point("verse 2"))
            dbg.score_edit("insert", 0, 8, 4, "Refrain")
            dbg.trigger_set_action(0, 15, "chord:Refrain")
            dbg.trigger_fire(0, 15); T.wait(3)
            T.check("LNG-087 « chord:Refrain » joue l'accord « Chorus »", dbg.chord_active("Chorus") and not dbg.chord_active("Refrain"))
            dbg.trigger_fire(0, 15); T.wait(3)
            T.check("LNG-087 et l'éteint", not dbg.chord_active("Chorus"))
            T.check("LNG-086 une section nommée « Refrain » passe avant", dbg.section_point("Refrain") ~= dbg.section_point("Chorus"))
        end)
        dbg.new(); T.wait(3)
    end },

    { "Aucun texte oublié dans les panneaux", function()
        dbg.open_demo("demo_vj_full"); T.ready(); T.wait(10)
        in_language("fr", function()
            dbg.untranslated(true)
            local left = {}
            local function look(where)
                for _, text in ipairs(dbg.untranslated(true)) do left[#left + 1] = where .. " : " .. text end
            end
            T.wait(4); look("plan de travail")
            for _, name in ipairs(dbg.list()) do dbg.select(name); T.wait(2) end
            look("Inspecteur")
            for _, name in ipairs(dbg.panels()) do
                dbg.show_panel(name, true); T.wait(3); look(name)
                dbg.show_panel(name, false); dbg.press("Escape"); T.wait(2)
            end
            for page = 1, 5 do dbg.gallery_page(page); T.wait(4); look("galerie " .. page) end
            dbg.gallery_open(false); T.wait(2)
            dbg.performance_mode(true); T.wait(4); look("mode Performance"); dbg.performance_mode(false); T.wait(2)
            dbg.untranslated(false)
            T.check("LNG-090 chaque texte affiché a sa traduction", #dbg.panels() >= 25 and #left == 0, table.concat(left, " | ", 1, math.min(#left, 8)))
        end)
        dbg.new(); T.wait(4)
    end },
}
