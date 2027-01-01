-- v390_mend_studio.lua — défauts d'avant la 3.9 corrigés dans le Studio : projets abîmés, annulation, copies, scènes, galerie,
-- export, fenêtres (FIX-1900 à FIX-2199).

local T = require "tests.harness"

local function write(path, text) local f = assert(io.open(path, "wb")); f:write(text); f:close() end
local function read(path) local f = io.open(path, "rb"); if not f then return nil end; local text = f:read("a"); f:close(); return text end
local function tmp(name) return (T.tmp(name):gsub("\\", "/")) end
local function reset() dbg.new(); T.wait(4); dbg.set("time", "bpm", 120); dbg.toast_clear() end
local function add(kind, name, values)
    dbg.create(kind, name); T.wait_until(function() return T.exists(name) end, 100)
    for key, value in pairs(values or {}) do dbg.set_param(name, key, value) end
    T.wait(2)
end
local function press(key, ctrl) dbg.press(key, ctrl and "ctrl" or nil); T.wait(4) end
local function away(a, b) return math.abs(a.x - b.x) + math.abs(a.y - b.y) + math.abs(a.z - b.z) end
local function names() return table.concat((T.nodes()), " ") end
--- Un nœud créé par un script, hors de l'historique.
local function script(name) bbfx.Animator.instance():addNode(bbfx.LuaAnimationNode(name, function() end)); T.wait(4) end
local function in_scene(scene, node)
    for _, name in ipairs((dbg.scene_list()[scene] or { nodes = {} }).nodes) do if name == node then return true end end
    return false
end

--- Le message est affiché : on cherche le plus long morceau fixe de sa traduction.
local function said(english)
    local best = ""
    for piece in (dbg.tr(english) .. "{}"):gmatch("(.-){}") do if #piece > #best then best = piece end end
    return dbg.toast_showing(best)
end

local function room() return dbg.gallery_state() end
local function played() return T.wait_until(function() return not room().opening end, 2400) and room().error == "" end
--- La galerie ne lance que ce qu'elle a lu.
local function gallery()
    if room().read then return end
    dbg.gallery_open(true)
    T.wait_until(function() return room().read end, 600)
    dbg.gallery_open(false); T.wait(2)
end

-- ── Projets abîmés ────────────────────────────────────────────────────────

local function ill_typed()
    for i, one in ipairs({ { "scene", "3" }, { "scripted", '"yes"' }, { "offsets", '{"px":"10"}' }, { "offsets", '{"dagPriority":3}' } }) do
        reset()
        add("SceneObjectNode", "objet"); add("MathNode", "calcul")
        local path, before = tmp("mal_type_" .. i .. ".bbfx-project"), names()
        dbg.save(path)
        dbg.json_set(path, "/graph/nodes/0/" .. one[1], one[2])
        dbg.toast_clear(); dbg.load(path); T.wait(6)
        T.equal("FIX-1900 champ « " .. one[1] .. " » abîmé " .. i .. " : la scène ouverte reste", names(), before)
        T.check("FIX-1901 champ « " .. one[1] .. " » abîmé " .. i .. " : le refus est dit", said("Cannot open {}: {}"))
        os.remove(path)
    end
    reset()
    add("SceneObjectNode", "objet")
    local path = tmp("musique_abimee.bbfx-project")
    dbg.save(path); dbg.json_set(path, "/music", '{"path":3}'); dbg.new(); T.wait(4)
    dbg.load(path); T.wait(8)
    T.check("FIX-1902 un morceau mal écrit n'empêche pas d'ouvrir le reste", T.exists("objet"))
    os.remove(path)

    local before = names()
    local ok = pcall(bbfx.scene.applyPreset, { nodes = { { id = "n", type = "MathNode", scene = 3 } }, links = {} })
    T.wait(4)
    T.check("FIX-1903 un graphe mal écrit donné par Lua est refusé", not ok)
    T.equal("FIX-1904 et rien n'a bougé", names(), before)
end

--- Un graphe peut nommer l'horloge autrement ; un choix vrai ou faux s'écrit tel quel.
local function graphs()
    reset()
    bbfx.scene.applyPreset({ nodes = { { id = "horloge", type = "RootTimeNode" }, { id = "calcul", type = "MathNode" }, { id = "eteint", type = "LFONode", settings = { enabled = false } } },
        links = { { from_node = "horloge", from_port = "dt", to_node = "calcul", to_port = "a" } } })
    T.wait(6)
    T.equal("FIX-1905 le lien part de l'horloge de BBFx", T.link_count("time", "dt", "calcul", "a"), 1)
    T.check("FIX-1906 `enabled = false` éteint le nœud", dbg.get("eteint", "enabled") == 0 and not dbg.is_enabled("eteint"), dbg.get("eteint", "enabled"))
end

-- ── Annuler ───────────────────────────────────────────────────────────────

local function links()
    reset()
    add("MathNode", "calcul"); add("LFONode", "lfo")
    dbg.set("calcul", "a", 2); T.wait(3)
    dbg.ui_link("lfo", "out", "calcul", "a"); T.wait(12)
    dbg.undo(); T.wait(4)
    T.check("FIX-1910 le lien annulé, l'entrée retrouve sa valeur", math.abs(dbg.get("calcul", "a") - 2) < 1e-4 and math.abs((dbg.get_param("calcul", "a") or 2) - 2) < 1e-4,
        tostring(dbg.get("calcul", "a")) .. " et " .. tostring(dbg.get_param("calcul", "a")))
    dbg.redo(); T.wait(4)
    T.equal("FIX-1911 rétablir remet le lien", T.link_count("lfo", "out", "calcul", "a"), 1)
    dbg.ui_link("lfo", "out", "calcul", "a"); T.wait(3); dbg.undo(); T.wait(3)
    T.equal("FIX-1912 un lien déjà là reste après l'annulation du second geste", T.link_count("lfo", "out", "calcul", "a"), 1)

    -- Un nœud rendu sous un autre nom, parce que le sien a été repris.
    dbg.ui_delete("lfo"); T.wait_until(function() return not T.exists("lfo") end, 60)
    script("lfo")
    dbg.undo(); T.wait(6)
    T.check("FIX-1913 le nœud rendu garde ses liens, celui qui a pris son nom n'en a aucun",
        T.link_count("lfo", "out", "calcul", "a") == 0 and T.link_count("lfo_2", "out", "calcul", "a") == 1, table.concat(dbg.links(), " ; "))
    dbg.redo(); T.wait(6)
    T.check("FIX-1914 et refaire retire bien celui-là", T.exists("lfo") and not T.exists("lfo_2"), names())
end

--- Ce qui habille un objet garde son ordre.
local function dressed()
    reset()
    add("SceneObjectNode", "objet", { mesh_file = "ogrehead.mesh" })
    add("MaterialNode", "dessous", { material = "Matter/Gold" }); add("MaterialNode", "dessus", { material = "Matter/Chrome" })
    dbg.ui_link("objet", "entity", "dessous", "entity"); T.wait(4); T.ready(6)
    dbg.ui_link("objet", "entity", "dessus", "entity"); T.wait(4); T.ready(6)
    dbg.set_enabled("dessus", false); T.wait(6)
    local under = dbg.object_material("objet")
    dbg.set_enabled("dessus", true); T.wait(6)
    local over = dbg.object_material("objet")
    T.check("FIX-1920 la dernière matière reliée est montrée", over ~= under and over ~= "", over .. " et " .. under)
    dbg.ui_delete("dessous"); T.wait(8); dbg.undo(); T.wait(8); T.ready(6)
    T.equal("FIX-1921 supprimer puis rendre celle du dessous ne la met pas devant", dbg.object_material("objet"), over)
    T.reopen("habille"); T.ready(20)
    -- Les matières ont changé de nom : on reconnaît celle du dessus à ce qu'elle s'en va quand son nœud s'éteint.
    over = dbg.object_material("objet")
    dbg.set_enabled("dessous", false); T.wait(6)
    local same = dbg.object_material("objet") == over
    dbg.set_enabled("dessous", true); dbg.set_enabled("dessus", false); T.wait(6)
    T.check("FIX-1922 à la réouverture non plus", same and dbg.object_material("objet") ~= over, over)
end

local function shown() return dbg.scene_mix().to end

local function scenes()
    reset()
    add("SceneObjectNode", "objet"); add("LightNode", "lampe")
    dbg.scene_make("Essai", { "objet", "lampe" }); T.wait(6); dbg.scene_show("Essai"); T.wait(30)
    T.equal("FIX-1930 la scène est à l'image", shown(), "Essai")
    dbg.select("Essai"); T.wait(2); press("Delete"); T.wait(6)
    local gone = shown()
    dbg.undo(); T.wait(8)
    T.check("FIX-1931 supprimée puis rendue, elle revient à l'image", gone == "" and shown() == "Essai" and T.exists("objet"), gone .. " puis " .. shown())
    dbg.ui_enable("Essai", false); T.wait(6); gone = shown()
    dbg.undo(); T.wait(6)
    T.check("FIX-1932 éteinte puis rallumée par l'annulation aussi", gone == "" and shown() == "Essai", gone .. " puis " .. shown())
    dbg.scene_dissolve("Essai"); T.wait(8); gone = shown()
    dbg.undo(); T.wait(8)
    T.check("FIX-1933 défaite puis refaite aussi", gone == "" and shown() == "Essai" and in_scene("Essai", "objet"), gone .. " puis " .. shown())
    dbg.redo(); T.wait(8)
    T.check("FIX-1934 rétablir la défait de nouveau", shown() == "" and T.exists("objet"), shown())

    -- Ce qui est ajouté dans une scène y revient, même si une autre est à l'image.
    reset()
    add("SceneObjectNode", "un"); add("SceneObjectNode", "deux")
    dbg.scene_make("A", { "un" }); T.wait(6); dbg.scene_make("B", { "deux" }); T.wait(6)
    dbg.scene_show("A"); T.wait(30)
    bbfx.scene.applyPreset({ nodes = { { id = "ajoute", type = "SceneObjectNode" } }, links = {} }, { add = true }); T.wait(6)
    T.check("FIX-1935 un ajout va dans la scène à l'image", in_scene("A", "ajoute"))
    dbg.undo(); T.wait(6); dbg.scene_show("B"); T.wait(30); dbg.redo(); T.wait(6)
    T.check("FIX-1936 rétabli pendant une autre scène, il revient dans la sienne", in_scene("A", "ajoute") and not in_scene("B", "ajoute"))
end

--- Un nœud dont le code vient d'un script : l'annulation le rend sans son code, et le dit.
local function scripted()
    reset()
    script("ecrit")
    dbg.ui_delete("ecrit"); T.wait_until(function() return not T.exists("ecrit") end, 60)
    dbg.toast_clear(); dbg.undo(); T.wait(6)
    T.check("FIX-1940 rendu, son code manque et BBFx le dit", T.exists("ecrit") and said("Node '{}': its code belongs to the script that created it, the project does not have it"))
    local path = tmp("ecrit.bbfx-project")
    dbg.save(path); dbg.new(); T.wait(4); dbg.load(path); T.wait(6); dbg.save(path)
    local marked = false
    for i = 0, 6 do
        local ok, id = pcall(dbg.json_get, path, "/graph/nodes/" .. i .. "/id")
        if ok and id == '"ecrit"' then marked = dbg.json_get(path, "/graph/nodes/" .. i .. "/scripted") == "true" end
    end
    T.check("FIX-1941 la marque reste d'un enregistrement à l'autre", marked)
    os.remove(path)
end

-- ── Copier, grouper ───────────────────────────────────────────────────────

local function copies()
    reset()
    add("SceneObjectNode", "bras"); add("SceneObjectNode", "main", { parent_node = "bras" })
    dbg.set("bras", "position.x", 30); dbg.set("main", "position.y", 12); T.wait(4)
    dbg.select_nodes("bras", "main"); T.wait(2); press("D", true); T.wait(6)
    T.equal("FIX-1950 la main copiée est portée par le bras copié", dbg.get_param("main_copy", "parent_node"), "bras_copy")
    local from, arm = dbg.shown_place("main_copy"), dbg.shown_place("bras_copy")
    local above = dbg.shown_place("main").y - dbg.shown_place("bras").y        -- le bras met à son échelle ce qu'il porte
    T.check("FIX-1951 à la même place sur lui", above > 1 and math.abs(from.y - arm.y - above) < 0.01, string.format("%.3f et %.3f", from.y - arm.y, above))
    dbg.set("bras_copy", "position.x", dbg.get("bras_copy", "position.x") + 50); T.wait(4)
    T.near("FIX-1952 et le suit", dbg.shown_place("main_copy").x - from.x, 50, 0.01)

    -- La même main, prise seule dans une scène : son bras vient avec elle, et rien ne se déplace.
    local place = dbg.shown_place("main")
    dbg.scene_make("Essai", { "main" }); T.wait(8)
    T.check("FIX-1953 l'objet qui porte vient dans la scène avec celui qu'il porte", in_scene("Essai", "bras") and in_scene("Essai", "main"))
    T.near("FIX-1954 sans changer de place", away(place, dbg.shown_place("main")), 0, 0.01)

    -- Copier la scène copie l'attache.
    dbg.select("Essai"); T.wait(2); press("D", true); T.wait(8)
    T.equal("FIX-1955 dans une scène copiée, l'attache suit", dbg.get_param("main_copy_2", "parent_node") or dbg.get_param("main_copy_1", "parent_node"),
        T.exists("bras_copy_2") and "bras_copy_2" or "bras_copy_1")

    -- Un nœud dont le plugin manque se copie avec le type qu'il attend.
    reset()
    add("MathNode", "calcul")
    local path = tmp("plugin_absent.bbfx-project")
    dbg.save(path)
    local at = dbg.json_get(path, "/graph/nodes/0/id") == '"calcul"' and 0 or 1
    dbg.json_set(path, "/graph/nodes/" .. at .. "/type", '"TypeDUnPluginAbsent"')
    dbg.load(path); T.wait(6)
    dbg.select("calcul"); T.wait(2); press("D", true); T.wait(6)
    T.check("FIX-1956 un nœud au type absent se copie", T.exists("calcul_copy"), names())
    dbg.save(path)
    local _, count = read(path):gsub('"TypeDUnPluginAbsent"', "")
    T.equal("FIX-1957 et chacun garde le type attendu dans le fichier", count, 2)
    os.remove(path)
end

--- Un effet dont un objet en porte un autre.
local function carried()
    reset()
    local folder = dbg.user_folder("presets")
    write(folder .. "/essai_porte.lua", [[
        local fx = require("show").new("Essai porté", { about = "Un bras et sa main" })
        fx:add("SceneObjectNode", "bras", { position = { 40, 0, 0 } })
        fx:add("SceneObjectNode", "main", { parent_node = "bras", position = { 0, 15, 0 } })
        return fx:pack("Objects", {}) ]])
    T.wait(4)
    dbg.preset("essai_porte"); T.wait(10)
    local arm, hand
    for _, name in ipairs((T.nodes())) do
        if name:find("bras$") then arm = name elseif name:find("main$") then hand = name end
    end
    T.equal("FIX-1960 dans un effet, le porteur reçoit le même préfixe", hand and dbg.get_param(hand, "parent_node"), arm)
    if arm and hand then
        local place, under = dbg.shown_place(hand), dbg.shown_place(arm)
        T.check("FIX-1961 la main est posée sur son bras", math.abs(place.x - under.x) < 0.01 and place.y > under.y + 1 and math.abs(under.x - 40) < 0.01, string.format("%.2f, %.2f au-dessus de %.2f, %.2f", place.x, place.y, under.x, under.y))
    end
    os.remove(folder .. "/essai_porte.lua")

    local pack = { name = "essai", nodes = { { name = "bras", type = "SceneObjectNode", settings = {} }, { name = "main", type = "SceneObjectNode", settings = { parent_node = "bras" } } }, links = {} }
    local show = require("show").new("Essai inclus", { about = "Le même, repris dans un show" })
    show:include("essai", nil, pack)
    T.check("FIX-1962 repris dans un show, il nomme son bras de là", show.nodes[2].settings.parent_node == "essai/bras" and pack.nodes[2].settings.parent_node == "bras", show.nodes[2].settings.parent_node)

    -- Un effet abîmé le dit, sans annoncer qu'il est arrivé.
    write(folder .. "/essai_abime.lua", "return { version = 3, nodes = 12 }")
    T.wait(4); dbg.toast_clear(); dbg.preset("essai_abime"); T.wait(10)
    T.check("FIX-1963 un effet abîmé dit pourquoi", dbg.toast_showing("essai_abime") and not said("{} was added to the open project. Space: play."))
    os.remove(folder .. "/essai_abime.lua")
end

-- ── Galerie ───────────────────────────────────────────────────────────────

local function tried()
    gallery(); reset()
    add("MathNode", "travail")
    local path = tmp("mon_projet.bbfx-project")
    dbg.save(path); T.wait(3)
    dbg.gallery_play("effect", "crystal_storm"); T.wait(2)
    T.check("FIX-1970 un effet s'essaie", played() and not T.exists("travail"), room().error)
    dbg.gallery_escape(); T.wait(4)
    dbg.toast_clear(); dbg.gallery_add("effect", "crystal_storm"); T.wait(20); T.ready(10)
    T.check("FIX-1971 gardé, il arrive dans le projet d'avant l'essai", dbg.project_path() == path and T.exists("travail") and #(T.nodes()) > 3, dbg.project_path() .. " : " .. names())
    T.check("FIX-1972 et BBFx le dit une fois là", said("{} was added to the open project. Space: play."))

    -- Ouvrir un projet pendant un show rend la main.
    dbg.save(path); T.wait(2)
    dbg.gallery_play("show", "ignition"); T.wait(2)
    T.check("FIX-1973 un show se joue", played() and room().staged, room().error)
    dbg.gallery_controls(); T.wait(2)
    dbg.load(path); T.wait(8)
    local s = room()
    T.check("FIX-1974 ouvrir un projet pendant un show retire l'écran du show", not s.staged and s.title == "" and T.exists("travail"), s.title)
    dbg.performance_mode(true); T.wait(4)
    local on = dbg.performance_mode()
    dbg.performance_mode(false); T.wait(4)
    T.check("FIX-1975 et le mode Performance redevient le sien", on and not dbg.performance_mode())

    dbg.performance_mode(true); T.wait(4)
    dbg.gallery_explain("show", "ignition"); T.wait(20)
    T.check("FIX-1976 « Comment c'est fait » quitte le mode Performance, son guide se voit", not dbg.performance_mode() and room().guide ~= nil)
    dbg.load(path); T.wait(8)
    T.check("FIX-1977 le guide se referme avec le projet dont il parlait", room().guide == nil)
    reset(); os.remove(path)
end

--- La visite : une étape faite se relit, une étape sans scène dit quoi faire, un export arrêté ne compte pas.
local function guided()
    gallery(); dbg.new(); T.wait(4)
    dbg.gallery_tour(); T.wait(10)
    dbg.guide_do()
    T.check("FIX-1980 la première étape se fait et la page se tourne", T.wait_until(function() return room().guide.page == 2 end, 2400))
    dbg.guide_turn(-1); T.wait(240)
    T.check("FIX-1981 rouverte par « Back », elle reste ouverte", room().guide.page == 1 and room().guide.done, room().guide.page)

    dbg.new(); T.wait(4); dbg.gallery_tour(); T.wait(10)
    dbg.guide_turn(2); T.wait(4)
    dbg.toast_clear(); dbg.guide_do(); T.wait(6)
    T.check("FIX-1982 relier sans scène dit quoi faire", said("Add a scene first: go back one step") and not room().guide.done)

    dbg.guide_turn(3); T.wait(4)
    local folder = dbg.user_folder("exports") .. "/bbfx_test_visite_" .. os.time()
    dbg.export_start(folder, 160, 90, 30, 20); T.wait_until(function() return dbg.export_frames() > 3 end, 1200)
    dbg.export_stop(); T.wait(10)
    T.check("FIX-1983 un export arrêté ne valide pas l'étape", room().guide.page == 6 and not room().guide.done, room().guide.page)
    T.remove_folder(folder)
    dbg.gallery_tour(false); reset()
end

--- Le spectacle écrit pour un morceau ne remplace pas ce qu'on a fait pendant l'écoute.
local function composed()
    gallery(); reset()
    dbg.gallery_compose("resources/pack/music/neon.ogg"); T.wait(2)
    dbg.gallery_open(false); dbg.gallery_escape(); T.wait(4)
    add("MathNode", "travail")
    T.check("FIX-1985 le projet commencé pendant l'écoute n'est pas remplacé sans question", T.wait_until(function() return dbg.asking_to_leave() end, 6000) and T.exists("travail"))
    dbg.answer_leave("cancel"); T.wait(4)
    T.check("FIX-1986 refuser le garde", T.exists("travail") and not room().staged)
    reset()
end

-- ── Export, clavier, modèles ──────────────────────────────────────────────

local function sounds()
    reset()
    dbg.music_load("resources/pack/music/regie.ogg"); T.wait_until(function() return dbg.music_info().analyzed end, 900)
    local folder = dbg.user_folder("exports") .. "/bbfx_test_son_" .. os.time()
    T.make_folder(folder); write(folder .. "/sound.wav", "le son de quelqu'un")
    T.check("FIX-1990 un dossier qui tient déjà un sound.wav est refusé",
        not dbg.export_part { target = folder, width = 160, height = 90, fps = 30, from = 0, to = 2 } and dbg.export_error() == dbg.tr("This folder already holds a file named sound.wav: choose another one."), dbg.export_error())
    T.equal("FIX-1991 et le fichier est intact", read(folder .. "/sound.wav"), "le son de quelqu'un")
    T.remove_folder(folder)
    reset()
end

local function keys()
    reset()
    dbg.performance_mode(true); T.wait(6)
    for _, key in ipairs({ { "F1" }, { "E", true }, { ",", true } }) do
        dbg.toast_clear(); press(key[1], key[2])
        T.check("FIX-1995 " .. key[1] .. " en mode Performance dit de le quitter d'abord", said("Leave Performance mode first (F5)"))
    end
    dbg.performance_mode(false); T.wait(6)
    T.check("FIX-1996 rien ne surgit en le quittant", not dbg.popup_open())
end

local function star()
    reset()
    dbg.hdr(true); add("SceneObjectNode", "etoile", { mesh_file = "star3d.mesh" })
    T.wait_until(function() return dbg.mesh_normals("star3d.mesh") end, 300)
    local new = dbg.mesh_normals("star3d.mesh") or 0
    dbg.hdr(false); T.wait(3)
    local old = dbg.mesh_normals("star3d.mesh") or 0
    dbg.hdr(true); T.wait(3)
    T.check("FIX-1997 les flancs de l'étoile prennent la lumière, et le rendu classique garde les siens", new > 0.95 and old < 0.75, new .. " puis " .. old)
end

-- ── Projets écrits par d'autres, ou par d'autres versions ─────────────────

local function rewritten()
    reset()
    local path = tmp("a_la_main.bbfx-project")
    local function open() dbg.load(path); T.wait(6) end
    local function rank(id)
        for i = 0, 9 do
            local ok, got = pcall(dbg.json_get, path, "/graph/nodes/" .. i .. "/id")
            if ok and got == '"' .. id .. '"' then return i end
        end
        return 0
    end
    write(path, '{"version":"3.8.0","graph":{"nodes":[{"id":"calc","type":"MathNode","settings":{"a":7}}],"links":[]}}')
    open()
    T.near("FIX-2000 un nœud écrit en forme courte prend ses réglages", dbg.get("calc", "a") or 0, 7, 0.001)
    dbg.set("calc", "a", 2); T.wait(3); dbg.save(path)
    T.equal("FIX-2001 la forme courte n'est pas réécrite", dbg.json_get(path, "/graph/nodes/" .. rank("calc") .. "/settings"), nil)
    open()
    T.near("FIX-2002 le réglage retouché revient", dbg.get("calc", "a") or 0, 2, 0.001)
    dbg.json_set(path, "/graph/nodes/" .. rank("calc") .. "/settings", '{"a":7}')
    open()
    T.near("FIX-2003 un fichier enregistré par la 3.8.0 garde aussi la retouche", dbg.get("calc", "a") or 0, 2, 0.001)

    -- La version d'un fichier ne devient jamais un morceau de chemin.
    for i, one in ipairs({ { '"3.9/beta"', "3.9beta" }, { '"x/../../evasion"', "x....evasion" }, { "3", "3" } }) do
        dbg.json_set(path, "/version", one[1])
        local saved = dbg.save(path)
        local backup = path .. "." .. one[2] .. ".bak"
        T.check("FIX-2004 version écrite " .. one[1] .. " : l'enregistrement réussit, l'ancien est gardé à côté", saved and read(backup) ~= nil)
        os.remove(backup)
    end
    dbg.json_set(path, "/version", "3"); open()
    T.check("FIX-2005 une version écrite comme un nombre s'ouvre", T.exists("calc"))

    write(path, '{"version":"3.5.2","graph":{"nodes":[{"id":"time","type":"RootTimeNode"}],"links":[]},"timeline":{"bpm":98}}')
    open()
    T.near("FIX-2006 un ancien projet dont l'horloge n'a pas d'entrées s'ouvre à son tempo", dbg.get("time", "bpm"), 98, 0.001)

    reset(); add("MathNode", "calcul")
    write(path, '{"graph":{"nodes":[],"links":[]},"futur":' .. ("["):rep(100000) .. ("]"):rep(100000) .. "}")
    dbg.toast_clear(); open()
    T.check("FIX-2007 un fichier imbriqué cent mille fois est refusé, la scène reste", T.exists("calcul") and said("Cannot open {}: {}"))
    os.remove(path)
end

--- Ce qui est retiré d'un projet ne revient pas à sa réouverture ; ce qui vient d'une version plus récente reste.
local function removed()
    reset()
    local path = tmp("retire.bbfx-project")
    dbg.hdr(true)
    dbg.music_load("resources/pack/music/regie.ogg"); T.wait_until(function() return dbg.music_info().analyzed end, 900)
    dbg.listen(true); T.wait(3); dbg.save(path)
    dbg.json_set(path, "/render/reglage_futur", "3")
    dbg.json_set(path, "/extra/materials", '{"Ancienne":{"diffuse":[1,0,0,1]}}')
    dbg.load(path); T.wait(8); T.wait_until(function() return dbg.music_info().analyzed end, 900)
    dbg.listen(false); T.wait(3); dbg.save(path)
    T.equal("FIX-2010 l'écoute du micro éteinte ne revient pas", dbg.json_get(path, "/music/live"), nil)
    T.equal("FIX-2011 un réglage d'image d'une version plus récente reste", dbg.json_get(path, "/render/reglage_futur"), "3")
    dbg.listen(true); dbg.music_load(""); T.wait(8); dbg.save(path)
    T.equal("FIX-2012 un morceau retiré ne revient pas avec l'écoute du micro", dbg.json_get(path, "/music/path"), nil)
    dbg.listen(false); os.remove(path); reset()
end

-- ── Exports ───────────────────────────────────────────────────────────────

local function folder(name) return dbg.user_folder("exports") .. "/bbfx_test_" .. name .. "_" .. os.time() end
local function finished() return T.wait_until(function() return not dbg.exporting() end, 9000) end

local function exports()
    reset()
    -- Un morceau jamais entendu : un octet de plus à la fin lui donne une autre empreinte.
    local track, place = tmp("neuf_" .. os.time() .. ".ogg"), folder("morceau")
    write(track, read("resources/pack/music/regie.ogg") .. "\0")
    dbg.music_load(track); T.wait_until(function() return dbg.music_info().loading end, 60)
    T.check("FIX-2020 pendant l'analyse, l'export est refusé avec sa raison",
        not dbg.export_part { target = place, fps = 30, from = 0, to = 1 } and dbg.export_error() == dbg.tr("The track is still being read: try again in a few seconds."), dbg.export_error())
    T.wait_until(function() return dbg.music_info().analyzed end, 6000)
    T.check("FIX-2021 l'analyse finie, il part", dbg.export_part { target = place, fps = 30, width = 160, height = 90, from = 0, to = 1 }, dbg.export_error())
    finished(); T.remove_folder(place)

    -- Un saut demandé avant une pause ne part pas au milieu du film.
    bbfx.score.write({ { name = "Un", bars = 4 }, { name = "Deux", bars = 4 } }); T.wait(4)
    dbg.music_play(); dbg.seek(5); T.wait(3); bbfx.score.jump(2); T.wait(1); dbg.music_pause(); T.wait(2)
    T.check("FIX-2022 le saut attend bien la fin de la mesure", dbg.score_pending())
    place = folder("saut")
    local most = 0
    dbg.export_part { target = place, fps = 30, width = 160, height = 90, from = 0, to = 12 }
    T.wait_until(function() most = math.max(most, dbg.show_state().beat); return not dbg.exporting() end, 9000)
    T.check("FIX-2023 le film reste dans la partie demandée", most <= 12.5, most)
    T.remove_folder(place); reset(); os.remove(track)

    -- Sans morceau, ce que le micro croit entendre ne change pas la durée du film.
    add("BeatDetectorNode", "oreille"); dbg.set_enabled("oreille", false); T.wait(4)
    dbg.hear_tempo(97); T.wait(4)
    T.near("FIX-2024 en direct, une estimation change le tempo", dbg.get("time", "bpm"), 97, 0.01)
    place = folder("tempo")
    dbg.export_part { target = place, fps = 30, width = 160, height = 90, from = 0, to = 4 }; T.wait(4)
    dbg.hear_tempo(140); T.wait(6)
    T.near("FIX-2025 pendant un export, non", dbg.get("time", "bpm"), 97, 0.01)
    finished(); T.remove_folder(place)

    if T.linux then          -- /dev/full : un disque plein, à la dixième image
        place = folder("plein"); T.make_folder(place)
        T.shell('ln -s /dev/full "' .. place .. '/frame_000010.png"')
        dbg.export_part { target = place, fps = 30, width = 160, height = 90, from = 0, to = 2 }; finished()
        T.check("FIX-2026 disque plein : l'export s'arrête et le dit, les images gardées sont entières", dbg.export_error() ~= "" and dbg.export_frames() == 9, dbg.export_error())
        T.remove_folder(place)
    end
    reset()
end

--- Fermer BBFx pendant un export vidéo ne laisse rien à côté.
local function left()
    if dbg.ffmpeg() == "" then return T.check("FIX-2027 sans ffmpeg, partie passée", true) end
    local other, script = T.tmp("studio_export"), T.tmp("quitte.lua")
    T.remove_folder(other); T.make_folder(other)
    local film = (T.tmp("film_coupe.mp4"):gsub("\\", "/"))
    os.remove(film); os.remove(film .. ".sound.wav")
    write(script, [[
        local film = "]] .. film .. [["
        local steps = coroutine.create(function()
            for _ = 1, 20 do coroutine.yield() end
            dbg.music_load("resources/pack/music/regie.ogg")
            while not dbg.music_info().analyzed do coroutine.yield() end
            assert(dbg.export_part { target = film, fps = 30, width = 320, height = 180, from = 0, to = 64 }, dbg.export_error())
            while dbg.export_frames() < 20 do coroutine.yield() end
            local sound = io.open(film .. ".sound.wav", "rb")
            print("SON", sound ~= nil)
            if sound then sound:close() end
            dbg.quit(0)
        end)
        dbg.each_frame(function()
            local ok, why = coroutine.resume(steps)
            if not ok then print("ERREUR", why); dbg.quit(1) end
        end)
    ]])
    T.other_studio(other, script, other .. ".log")
    local log = read(other .. ".log") or ""
    T.check("FIX-2028 le second Studio exportait bien, avec le son à côté", log:find("SON%s+true") ~= nil, log:sub(-300))
    local left = {}
    for _, more in ipairs { "", ".sound.wav", ".part.mp4", ".log" } do if read(film .. more) then left[#left + 1] = "film" .. more end end
    T.equal("FIX-2029 fermé en route, il ne laisse ni film ni son", table.concat(left, " "), "")
end

-- ── Image ─────────────────────────────────────────────────────────────────

--- Une couleur moyenne entre deux colonnes de l'image réduite (0 à 15), toutes lignes.
local function light(stats, from, to)
    local sum, n = 0, 0
    for row = 0, 8 do for column = from, to do
        for c = 1, 3 do sum, n = sum + stats.thumb[(row * 16 + column) * 3 + c], n + 1 end
    end end
    return sum / n
end

--- Deux scènes dont la première garde des traînées : ni coupure au départ, ni vieille image au retour.
local function trails()
    for _, hdr in ipairs({ true, false }) do
        local said_ = hdr and " (haute dynamique)" or " (classique)"
        reset(); dbg.hdr(hdr); dbg.timeline_paused(true)
        add("SceneObjectNode", "objet", { mesh_file = "cube_1m.mesh", material = "Matter/Neon Cyan" })
        for _, axis in ipairs({ "x", "y", "z" }) do dbg.set("objet", "scale." .. axis, 60) end
        dbg.set("objet", "position.x", -60)
        add("PostProcessNode", "trainees", { compositor = "FeedbackZoom" })
        dbg.scene_make("Rouge", { "objet", "trainees" }); T.wait(6)
        add("SceneObjectNode", "autre"); dbg.scene_make("Bleu", { "autre" }); T.wait(6)
        bbfx.score.write({ { name = "Un", bars = 2, scene = "Rouge" }, { name = "Deux", bars = 2, scene = "Bleu", transition = "crossfade", beats = 4 } }); T.wait(2)
        dbg.replay(4); T.ready(20); T.wait_until(function() return dbg.show_state().beat >= 7.6 end, 600)
        dbg.image_change(); T.wait(1)
        local usual, first = dbg.image_change(), 0
        T.wait_until(function() local gap = dbg.image_change(); first = math.max(first, gap); T.frames(1); return dbg.show_state().beat >= 8.2 end, 120)
        T.check("FIX-2040 au départ du fondu, les traînées restent" .. said_, first < usual * 3 + 2, string.format("%.2f, d'ordinaire %.2f", first, usual))
        dbg.replay()

        -- Le fondu suit la musique : il ne finit que si elle avance.
        bbfx.score.write({}); dbg.scene_show("Bleu"); dbg.timeline_paused(false)
        T.check("FIX-2041 l'autre scène est seule à l'image" .. said_, T.wait_until(function() return dbg.scene_mix().from == "" and dbg.scene_mix().to == "Bleu" end, 900), dbg.scene_mix().to)
        dbg.timeline_paused(true); T.wait(20)
        dbg.set("objet", "position.x", 60); T.wait(4)
        bbfx.score.write({ { name = "Un", bars = 2, scene = "Rouge", transition = "cut" } }); dbg.seek(0); T.wait(3)
        dbg.scene_show("Rouge"); T.wait(3)
        local s = dbg.image_stats()
        T.check("FIX-2041 au retour, plus rien de l'image d'avant" .. said_, light(s, 1, 4) < light(s, 11, 14) * 0.25, string.format("%.1f à gauche, %.1f à droite", light(s, 1, 4), light(s, 11, 14)))
    end
    dbg.hdr(true); reset()
end

--- Le même halo et le même flou en 1080p et en 4K ; la première image d'un export ne garde rien de la précédente.
local function sizes()
    reset(); dbg.hdr(true)
    add("SceneObjectNode", "boule", { mesh_file = "sphere.mesh", material = "Matter/Neon Cyan" })
    dbg.look("bloom", 1); dbg.look("bloom_radius", 1); T.ready(20)
    local places = {}
    for y = 1, 9 do for x = 1, 15 do places[#places + 1] = { x / 16, y / 10 } end end
    local function picture(wide, high)
        local place = folder("taille_" .. high)
        dbg.export_part { target = place, width = wide, height = high, fps = 30, from = 40, to = 40.08 }; finished()
        local colors = dbg.pixels(places, place .. "/frame_000001.png")
        T.remove_folder(place)
        return colors
    end
    local function gap(a, b)
        local sum = 0
        for i = 1, #a do for c = 1, 3 do sum = sum + math.abs(a[i][c] - b[i][c]) end end
        return sum / #a / 3
    end
    local small, large = picture(1920, 1080), picture(3840, 2160)
    T.check("FIX-2050 le halo est le même en 1080p et en 4K", gap(small, large) < 2.5, string.format("écart moyen %.2f sur 255", gap(small, large)))

    dbg.look("bloom", 0.35); dbg.look("bloom_radius", 0.65); dbg.look("auto_exposure", 1)
    local function first(before)
        dbg.set("boule", "scale.x", before); dbg.set("boule", "scale.y", before); T.wait(90)
        dbg.set("boule", "scale.x", 1); dbg.set("boule", "scale.y", 1)
        local place = folder("exposition_" .. before)
        dbg.export_part { target = place, width = 320, height = 180, fps = 30, from = 0, to = 0.2 }; finished()
        local bytes = read(place .. "/frame_000001.png")
        T.remove_folder(place)
        return bytes
    end
    local bright, dark = first(20), first(0.01)
    T.check("FIX-2051 la première image d'un export ne dépend pas de ce qui était montré", bright ~= nil and bright == dark)
    dbg.reset_look(); reset()
end

--- Tables de couleurs : l'extension en majuscules, le domaine, et ce qui ne va pas.
local function tables()
    local id, dir = "essais.tables", tmp("plugin_tables")
    T.make_folder(dir)
    write(dir .. "/manifest.json", bbfx.json.encode({
        id = id, name = id, version = "1.0.0", type = "Node", bbfx_version = ">=3.5", author = { name = "Essais" },
        description = "Essai", category = "Custom", license = "MIT", entry = "init.lua", tags = { "essai" }, permissions = {},
    }))
    write(dir .. "/init.lua", "return {}")
    local rows = {}
    for b = 0, 1 do for g = 0, 1 do for r = 0, 1 do rows[#rows + 1] = (1 - r) .. " " .. (1 - g) .. " " .. (1 - b) end end end
    local body = "LUT_3D_SIZE 2\n" .. table.concat(rows, "\n") .. "\n"
    write(dir .. "/essai_a.cube", body); write(dir .. "/ESSAI_B.CUBE", body)
    write(dir .. "/essai_c.cube", "DOMAIN_MIN 0 0 0\nDOMAIN_MAX 2 2 2\n" .. body)
    write(dir .. "/essai_d.cube", "LUT_1D_SIZE 2\n0 0 0\n1 1 1\n")
    write(dir .. "/essai_e.dds", "DDS " .. string.pack("<I4I4I4I4I4I4I4", 124, 0x81007, 4, 4, 8, 0, 0) .. ("\0"):rep(44) .. string.pack("<I4I4c4", 32, 4, "DXT1") .. ("\0"):rep(20) .. string.pack("<I4", 0x1000) .. ("\0"):rep(16)
        .. string.pack("<I2I2I4", 0xF800, 0x001F, 0))
    if bbfx.plugin.info(id) then bbfx.plugin.uninstall(id) end
    local done = bbfx.plugin.install(dir); T.remove_folder(dir)
    if not T.check("FIX-2060 les tables sont là", done.ok and bbfx.plugin.enable(id), done.error) then return end
    reset(); dbg.hdr(true)
    add("SceneObjectNode", "boule", { mesh_file = "sphere.mesh", material = "Matter/Gold" }); add("LightNode", "lampe")
    dbg.look("table_amount", 1); T.ready(20)
    local function mean(file) dbg.look_table(file); T.wait(8); return dbg.image_stats().mean end
    local none, a, b, c = mean(""), mean("essai_a.cube"), mean("ESSAI_B.CUBE"), mean("essai_c.cube")
    T.check("FIX-2061 une table en majuscules sert comme l'autre", math.abs(a - b) < 1 and math.abs(a - none) > 20, string.format("%.1f sans, %.1f, %.1f", none, a, b))
    T.check("FIX-2062 son domaine compte", math.abs(a - c) > 4, string.format("%.1f et %.1f", a, c))
    T.check("FIX-2063 une table à une dimension dit pourquoi elle ne sert pas", dbg.table_problem("essai_d.cube") == dbg.tr("it has a single dimension, only 3D tables are read") and dbg.table_problem("essai_a.cube") == "", dbg.table_problem("essai_d.cube"))
    dbg.reset_look(); reset()
    -- Une image compressée choisie comme forme : le nœud dit pourquoi elle ne va pas.
    add("GpuParticleNode", "grains", { birth = "shape", shape = "picture", shape_picture = "essai_e.dds" }); T.ready(60); T.wait(30)
    T.check("FIX-2066 une image compressée choisie comme forme dit quoi faire", (dbg.node_error("grains") or ""):find(dbg.tr("this compressed picture cannot be read as a shape: save it as PNG"), 1, true) ~= nil, dbg.node_error("grains"))
    reset(); bbfx.plugin.uninstall(id)
end

--- Un relevé dont l'intensité a une virgule, ou manque par endroits.
local function measured()
    for i, one in ipairs({ { "12", "255" }, { "-40", "-3" }, { "12", "255", "nan" } }) do
        local path = tmp("intensite_" .. i .. ".ply")
        local rows = { "ply", "format ascii 1.0", "element vertex 4000", "property float x", "property float y", "property float z", "property float scalar_Intensity", "end_header" }
        for k = 1, 4000 do
            local left, u, v = k % 2 == 0, (k * 0.61803398875) % 1, (k * 0.75487766625) % 1
            rows[#rows + 1] = string.format("%.4f %.4f 0 %s", (left and -1 or 0.1) + u * 0.9, v - 0.5, k == 77 and one[3] or left and one[1] or one[2])
        end
        write(path, table.concat(rows, "\n") .. "\n")
        reset(); dbg.hdr(true); dbg.performance_mode(true)
        add("GpuParticleNode", "grains", { birth = "shape", shape = "cloud", look = "points", color_by = "shape" })
        for key, value in pairs({ opacity = 1, life = 0, speed = 0, hold = 10, shape_size = 160, sound = 0 }) do
            if dbg.has_input("grains", key) then dbg.set("grains", key, value) else dbg.set_param("grains", key, tostring(value)) end
        end
        dbg.set_param("grains", "count", "20000"); dbg.set_param("grains", "cloud", path)
        T.ready(200); T.wait(60)
        local s = dbg.image_stats()
        local left, right = light(s, 2, 6), light(s, 9, 13)
        T.check("FIX-2065 intensités de " .. one[1] .. " à " .. one[2] .. (one[3] and ", avec un trou" or "") .. " : le sombre reste sombre", right > 4 and right > left * 2 and (dbg.node_error("grains") or "") == "",
            string.format("%.1f et %.1f %s", left, right, dbg.node_error("grains") or ""))
        dbg.performance_mode(false); os.remove(path)
    end

end

-- ── Séance, projet quitté ─────────────────────────────────────────────────

local SETTINGS = os.getenv("BBFX_USER_DIR"):gsub("\\", "/") .. "/settings"
local function session() return bbfx.json.decode(read(SETTINGS .. "/session.json") or "{}") end

--- Ouvrir un projet ne laisse rien du précédent.
local function followed()
    reset()
    local one, two = tmp("premier.bbfx-project"), tmp("second.bbfx-project")
    dbg.save(two); add("MathNode", "travail"); dbg.save(one); T.wait(2)
    add("MathNode", "retouche"); dbg.autosave(); T.wait(2)
    T.check("FIX-2070 la copie de secours est à côté du projet", read(one .. ".autosave") ~= nil and session().autosave ~= "", session().autosave)
    T.equal("FIX-2071 la séance s'écrit sans laisser de brouillon", #dbg.list_files(SETTINGS, ".part"), 0)
    dbg.load(two); T.wait(6)
    T.check("FIX-2072 ouvrir un autre projet la retire : elle n'est pas de lui", read(one .. ".autosave") == nil and session().autosave == "", session().autosave)
    os.remove(one); os.remove(two)

    local out = dbg.output_add(320, 180); T.wait(6)
    local zone = dbg.zone_add("mur", 0, 0, 0.5, 0.5); dbg.zone_assign(zone, out)
    dbg.surface_width(20); dbg.surface_picture("fond.png"); T.wait(2)
    T.check("FIX-2073 la sortie suit sa zone", dbg.output_state(out):find('"zoneId":' .. zone, 1, true) ~= nil)
    dbg.wizard_start(out); T.wait(4)
    T.equal("FIX-2074 le calibrage est en cours", dbg.calibrating(), 0)
    dbg.new(); T.wait(6)
    local state = dbg.output_state(out)
    T.check("FIX-2075 projet neuf : la sortie n'a plus de zone", state == "" or state:find('"zoneId":-1', 1, true) ~= nil, state:sub(1, 200))
    T.equal("FIX-2076 le calibrage est fini", dbg.calibrating(), -1)
    local path = tmp("neuf.bbfx-project")
    dbg.save(path)
    local map = bbfx.json.decode(read(path)).extra.surfaceMap
    T.check("FIX-2077 ni la taille ni l'image de fond du plan d'avant", dbg.surface_width() == 10 and (map.backgroundImage or "") == "", dbg.surface_width() .. " m, " .. tostring(map.backgroundImage))
    os.remove(path); dbg.output_remove(out); reset()
end

--- Un nom de fichier mal codé ne fait tomber ni l'image ni la question de l'enregistrement.
local function miscoded()
    reset()
    local before = #dbg.frame_errors()
    dbg.surface_picture("/photos/caf\xE9.png"); T.wait(420)
    local ok, modified = pcall(dbg.project_modified)
    T.check("FIX-2080 un nom mal codé n'arrête rien", ok and modified and #dbg.frame_errors() == before, tostring(modified) .. ", " .. #dbg.frame_errors() - before .. " erreurs")
    dbg.surface_picture(""); reset()
end

--- Le widget d'un plugin : ce qu'il change s'annule d'un coup, et ses textes restent entiers.
local function widgets()
    reset()
    add("ShotNode", "plan"); dbg.show_panel("Inspector", true); dbg.select("plan")
    local path = tmp("widget.bbfx-project")
    dbg.save(path)
    local values, texts = {}, {}
    bbfx.ui.registerInspectorWidget("radius", function(_, _, value)
        bbfx.ui.text("essai")
        if #values > 0 then return true, table.remove(values, 1) end
        return false, value
    end)
    bbfx.ui.registerPanel("Essai de textes", function()
        local _, long = bbfx.ui.inputText("un", ("é"):rep(200))
        local _, short = bbfx.ui.inputText("deux", "abc", -1)
        texts = { long, short }
    end)
    T.wait(4)
    local depth, was = dbg.undo_depth(), dbg.get("plan", "radius")
    T.check("FIX-2081 rien n'est encore changé", not dbg.project_modified())
    values = { 110, 120, 130 }; T.wait(10)
    T.near("FIX-2082 le widget change la valeur", dbg.get("plan", "radius"), 130, 1e-3)
    T.check("FIX-2083 le projet est à enregistrer", dbg.project_modified())
    T.equal("FIX-2084 en un seul geste", dbg.undo_depth(), depth + 1)
    dbg.undo(); T.wait(3)
    T.near("FIX-2085 que Ctrl+Z annule", dbg.get("plan", "radius"), was, 1e-4)
    T.check("FIX-2086 un texte long n'est pas coupé, une longueur négative ne fait rien tomber", texts[1] == ("é"):rep(200) and texts[2] == "abc", #(texts[1] or "") .. " octets, " .. tostring(texts[2]))
    bbfx.ui.unregisterPanel("Essai de textes"); bbfx.ui._unregisterAllForPlugin("")
    os.remove(path); reset()
end

-- ── Prises ────────────────────────────────────────────────────────────────

--- Une prise écrite à la main : les entrées et les sorties qu'elle connaît au départ (« nœud.prise »), puis ses gestes.
local function take(name, values, heard, rows)
    local path = tmp(name .. ".bbfx-session")
    local function listed(ports)
        local out = {}
        for _, port in ipairs(ports) do local node, p = port:match("^(.-)%.(.+)$"); out[#out + 1] = string.format('{"node":"%s","port":"%s","value":0}', node, p) end
        return "[" .. table.concat(out, ",") .. "]"
    end
    write(path, '{"bbfx_session":2,"version":"3.9.0","beat":0,"bpm":120,"playing":true,"values":' .. listed(values) .. ',"heard":' .. listed(heard)
        .. ',"faders":[0,0,0,0,0,0,0,0],"pads":[],"chords":[],"crossfading":false,"crossfader":0,"scene":"","shot":"","shotBeat":0}\n' .. table.concat(rows, "\n") .. "\n")
    return path
end

local function heard_take()
    reset()
    add("MusicNode", "musique")
    local rows = {}
    for i = 0, 7 do rows[#rows + 1] = string.format('{"t":%.1f,"b":%.1f,"sound":"%s"}', 0.1 + i * 0.3, 0.2 + i * 0.6, (i % 2 == 0 and "0" or "o"):rep(64)) end
    rows[#rows + 1] = '{"t":2.8,"b":5.6,"end":true}'
    local path = take("micro", {}, {}, rows)
    dbg.take_play(path); T.wait(2)
    local low, kick = 0, 0
    T.check("FIX-2090 la prise se rejoue", dbg.take_state().playing)
    T.wait_until(function() low, kick = math.max(low, dbg.get("musique", "low")), math.max(kick, dbg.get("musique", "kick")); return not dbg.take_state().playing end, 900)
    T.check("FIX-2091 le son du micro d'une prise conduit le nœud Musique", low > 0.3 and kick > 0.3, string.format("graves %.2f, grosse caisse %.2f", low, kick))

    -- Le micro noté une fois, puis un morceau : c'est le morceau qui conduit.
    dbg.music_load("resources/pack/music/regie.ogg"); T.wait_until(function() return dbg.music_info().analyzed end, 900)
    dbg.timeline_paused(true); dbg.seek(0); T.wait(3)
    path = take("micro_puis_morceau", {}, {}, { '{"t":0.05,"b":0.1,"sound":"' .. ("0"):rep(64) .. '"}', '{"t":4,"b":8,"end":true}' })
    dbg.take_play(path)
    local least, most = 1, 0
    T.wait(20)
    T.wait_until(function() local e = dbg.heard().energy; least, most = math.min(least, e), math.max(most, e); return not dbg.take_state().playing end, 900)
    T.check("FIX-2092 le morceau passe devant le micro de la prise", most - least > 0.02, string.format("de %.3f à %.3f", least, most))
    os.remove(path); reset()
end

local function tracks()
    reset()
    add("MathNode", "calcul"); add("MathNode", "suite"); dbg.save(tmp("pistes.bbfx-project"))
    -- Joué de 0 à 4, pause, saut à 64, reprise.
    local rows = {}
    for i = 0, 20 do rows[#rows + 1] = string.format('{"t":%.2f,"b":%.2f,"set":["calcul","a",%.3f]}', 0.1 + i * 0.09, 0.2 + i * 0.18, math.sin(i / 2) * 4) end
    for _, row in ipairs({ '{"t":2.1,"b":4,"play":false}', '{"t":2.5,"b":4,"jump":64}', '{"t":2.6,"b":64,"play":true}', '{"t":3,"b":65,"end":true}' }) do rows[#rows + 1] = row end
    local path = take("pause_saut", { "calcul.a" }, {}, rows)
    dbg.take_tracks(path); T.wait(4)
    local keys = dbg.keyframe_beats("calcul", "a") or {}
    T.check("FIX-2093 les gestes d'avant une pause et un saut sont dans la piste", #keys > 4, #keys)
    T.near("FIX-2094 à leur place", dbg.lane_value("calcul", "a", 0.2 + 6 * 0.18), math.sin(3) * 4, 0.4)
    dbg.undo(); T.wait(3)

    -- Rien à convertir : la timeline ne bouge pas, et BBFx dit pourquoi, en un seul message.
    add("MidiInputNode", "clavier")
    path = take("clavier", {}, { "clavier.note" }, { '{"t":0.1,"b":0.2,"heard":["clavier","note",60]}', '{"t":0.2,"type":"key","code":103,"state":"press"}', '{"t":1,"b":2,"end":true}' })
    local depth = dbg.undo_depth()
    dbg.toast_clear(); dbg.take_tracks(path); T.wait(4)
    T.check("FIX-2095 une prise sans geste ne change pas la timeline", #dbg.lanes() == 0 and dbg.undo_depth() == depth, #dbg.lanes())
    T.check("FIX-2096 et dit ce qui ne devient pas une piste", said("Nothing in this take becomes a track.") and said("Key presses do not become tracks.") and dbg.toast_showing((dbg.tr("What {} received does not become a track."):gsub("{}", "clavier"))))

    -- Une piste coupée rejoue ; deux conversions ne doublent pas les actions.
    path = take("scene", { "calcul.a" }, {}, { '{"t":0.1,"b":0.2,"set":["calcul","a",3]}', '{"t":0.5,"b":1,"chord":["Refrain",true]}', '{"t":1,"b":2,"chord":["Refrain",false]}', '{"t":2,"b":4,"end":true}' })
    dbg.take_tracks(path); T.wait(4)
    local saved = tmp("pistes.bbfx-project"); dbg.save(saved)
    local function actions() local _, n = read(saved):gsub('"chord_on:Refrain"', ""); local _, m = read(saved):gsub('"chord_off:Refrain"', ""); return n + m end
    local once = actions()
    dbg.take_tracks(path); T.wait(4); dbg.save(saved)
    T.check("FIX-2097 convertir deux fois ne double pas les accords", once == 2 and actions() == 2, once .. " puis " .. actions())
    local index
    for i, lane in ipairs(dbg.lanes()) do if lane.node == "calcul" then index = i end end
    if T.check("FIX-2098 la piste du réglage est là", index ~= nil) then
        dbg.lane_mute("calcul", "a", true); T.wait(2)
        dbg.toast_clear(); dbg.take_tracks(path); T.wait(4)
        dbg.set("calcul", "a", 0); dbg.seek(0); dbg.timeline_paused(false); T.wait_until(function() return dbg.show_state().beat > 1 end, 300)
        T.near("FIX-2099 une piste coupée rejoue le nouveau geste", dbg.get("calcul", "a"), 3, 0.05)
        dbg.timeline_paused(true)
    end
    os.remove(path); os.remove(saved); reset()
end

--- Un nœud renommé pendant la relecture suit la prise, et réentend son appareil à la fin.
local function renamed()
    reset()
    add("MidiInputNode", "clavier"); add("MathNode", "calcul")
    local path = take("renomme", { "calcul.a" }, { "clavier.note" },
        { '{"t":0.1,"b":0.2,"heard":["clavier","note",60]}', '{"t":1.5,"b":3,"set":["calcul","a",7]}', '{"t":1.6,"b":3.2,"heard":["clavier","note",64]}', '{"t":4,"b":8,"end":true}' })
    dbg.take_play(path); T.wait_until(function() return dbg.get("clavier", "note") == 60 end, 120)
    T.near("FIX-2100 la prise donne la note", dbg.get("clavier", "note"), 60, 0.01)
    dbg.rename("clavier", "piano"); dbg.rename("calcul", "resultat"); T.wait(2)
    T.wait_until(function() return dbg.take_state().time > 2 end, 300)
    T.check("FIX-2101 renommés, les nœuds suivent encore la prise", dbg.get("piano", "note") == 64 and dbg.get("resultat", "a") == 7, dbg.get("piano", "note") .. " et " .. dbg.get("resultat", "a"))
    dbg.take_stop(); T.wait(3)
    dbg.midi_inject(1, 0x90, 72, 100); T.wait(3)
    T.near("FIX-2102 la prise finie, il entend de nouveau son clavier", dbg.get("piano", "note"), 72, 0.01)
    os.remove(path); reset()
end

-- ── Zones, messages, vignettes ────────────────────────────────────────────

--- Un accord rappelle la caméra que voyait le public : place, direction, focale.
local function aimed()
    reset()
    local path = tmp("accords.bbfx-project")
    add("SceneObjectNode", "objet"); dbg.save(path)
    dbg.json_set(path, "/chords", '[{"name":"A","startBeat":0,"endBeat":4,"hue":0.1}]')
    for _, staged in ipairs({ false, true }) do
        local where = staged and " (dans une scène)" or ""
        dbg.load(path); T.wait(6)
        if staged then dbg.scene_make("Essai", { "objet" }); T.wait(6); dbg.scene_show("Essai", 0); T.wait(20) end
        dbg.zone_add("mur", 0, 0, 1, 1)
        dbg.move_view(0, 20, 160, 0, -5); T.wait(3)
        local a = dbg.view_now()
        dbg.scene_capture("A"); T.wait(2)
        dbg.move_view(180, 90, -60, 110, -25); T.wait(3)
        local b = dbg.view_now()
        dbg.trigger_action("chord:A"); T.wait(4)
        local c = dbg.view_now()
        local function turn(u, v) return math.abs(u.dx - v.dx) + math.abs(u.dy - v.dy) + math.abs(u.dz - v.dz) end
        T.check("FIX-2110 les deux vues sont différentes" .. where, turn(a, b) > 0.3 and away(a, b) > 20, string.format("%.2f, %.1f", turn(a, b), away(a, b)))
        T.check("FIX-2111 l'accord rend la place et la direction captées" .. where, turn(a, c) < 0.02 and away(a, c) < 0.1 and math.abs(a.lens - c.lens) < 0.1, string.format("direction %.3f, place %.2f, focale %.2f", turn(a, c), away(a, c), a.lens - c.lens))
        dbg.trigger_action("chord:A"); T.wait(4)
        T.check("FIX-2112 relâché, la vue d'avant revient" .. where, turn(b, dbg.view_now()) < 0.02 and away(b, dbg.view_now()) < 0.1, turn(b, dbg.view_now()))
    end
    os.remove(path); reset()
end

local function messages()
    dbg.toast_clear()
    dbg.toast(("un message très long "):rep(20)); T.wait(4)
    local name, left, right = dbg.front_window()
    T.check("FIX-2115 un message long reste dans l'écran", name:find("##toast", 1, true) == 1 and left >= 0 and right - left < 1100, string.format("%s de %.0f à %.0f", name, left, right))
    dbg.gallery_open(true); T.wait(6); dbg.toast_clear(); dbg.toast("devant"); T.wait(3)
    T.check("FIX-2116 il passe devant la galerie", (dbg.front_window()):find("##toast", 1, true) == 1, (dbg.front_window()))
    dbg.gallery_open(false); T.wait(2)
    dbg.toast_clear(); dbg.toast("Disque plein", "error")
    for i = 1, 8 do dbg.toast("nouvelle " .. i) end
    T.check("FIX-2117 huit nouvelles ne chassent pas une erreur", dbg.toast_showing("Disque plein") and dbg.toast_showing("nouvelle 8") and not dbg.toast_showing("nouvelle 1"))
    dbg.toast_clear()
end

local function thumbnails()
    reset()
    local id, none = dbg.thumbnail("nulle_part_du_tout.png")
    T.equal("FIX-2120 une image absente montre le damier", id, none)
    T.check("FIX-2121 une image livrée arrive", T.wait_until(function() local a, b = dbg.thumbnail("rustedmetal.jpg"); return a ~= b end, 300))
    add("NoiseTextureNode", "bruit"); T.wait(6)
    local name = dbg.get_param("bruit", "texture_out")
    local first = dbg.thumbnail(name)
    dbg.set_param("bruit", "resolution", "512"); T.wait(12)
    local second, broken = dbg.thumbnail(name)
    T.check("FIX-2122 une texture qui change de taille garde sa vignette", first ~= 0 and second ~= broken and second == dbg.texture_id(name), first .. " puis " .. second)
    reset()
end

--- Le nom choisi pour un fichier, le morceau retrouvé, les titres traduits.
local function titles()
    for given, wanted in pairs({ ["/x/Concert 31.12"] = "/x/Concert 31.12.bbfx-project", ["/x/a.bbfx-project"] = "/x/a.bbfx-project", ["/x/a.BBFX-PROJECT"] = "/x/a.BBFX-PROJECT", ["/x.y/a"] = "/x.y/a.bbfx-project" }) do
        T.equal("FIX-2125 « " .. given .. " »", dbg.named_as(given, "bbfx-project"), wanted)
    end
    T.equal("FIX-2126 une des extensions proposées suffit", dbg.named_as("a.webm", "mp4;mov;webm"), "a.webm")
    T.equal("FIX-2127 « Tous les fichiers » n'ajoute rien", dbg.named_as("a", ""), "a")

    reset()
    local track, path = tmp("morceau.ogg"), tmp("morceau.bbfx-project")
    write(track, read("resources/pack/music/regie.ogg"))
    dbg.music_load(track); T.wait_until(function() return dbg.music_info().analyzed end, 900)
    dbg.save(path); dbg.new(); T.wait(4)
    local moved = tmp("morceau_deplace.ogg"); os.rename(track, moved)
    dbg.load(path); T.wait(8)
    T.equal("FIX-2128 le morceau déplacé est annoncé", #dbg.load_problems(), 1)
    dbg.choose_file(moved); dbg.find_track(); T.wait(8)
    T.equal("FIX-2129 retrouvé, il ne manque plus rien", #dbg.load_problems(), 0)
    dbg.new(); T.wait(4); os.remove(moved); os.remove(path)

    dbg.show_open("ignition"); T.wait(8); T.ready(200)
    local expected = (dbg.tr("show: {}"):gsub("{}", ""))
    T.check("FIX-2130 le titre de la fenêtre dit « show » dans la langue de l'interface", dbg.window_title():find(expected, 1, true) ~= nil and not dbg.window_title():find("{}", 1, true), dbg.window_title())
    reset()
end

-- ── Fermer, déposer, récupérer ────────────────────────────────────────────

--- Un fichier déposé sur la fenêtre ; `english` : le message attendu.
local function dropped(path, english)
    dbg.toast_clear(); dbg.drop_file(path); T.wait(8)
    return english == nil or said(english)
end

--- Un film en route : fermer pose une question, et rien n'est perdu sans une réponse.
local function leaving()
    reset(); add("SceneObjectNode", "objet"); T.ready(60)
    local place = folder("film_en_route")
    dbg.toast_clear()
    dbg.export_part { target = place, width = 160, height = 90, fps = 30, from = 0, to = 4000 }
    T.check("FIX-2131 l'export tourne", T.wait_until(function() return dbg.export_frames() > 2 end, 900), dbg.export_error())
    T.check("FIX-2132 un fichier déposé attend la fin du film", dropped(tmp("autre.bbfx-project"), "A film is being exported: drop this file again once it is done"))
    dbg.request("exit"); T.wait(6)
    T.check("FIX-2133 fermer pendant un export pose la question", dbg.asking_to_leave() and dbg.exporting() and dbg.question():find(dbg.tr("Stop the export?"), 1, true) ~= nil, dbg.question())
    dbg.answer_leave("cancel"); T.wait(6)
    T.check("FIX-2134 « Continuer l'export » : le film continue", dbg.exporting() and not dbg.asking_to_leave() and not dbg.popup_open())
    dbg.request("exit"); T.wait(6)
    dbg.export_stop(); T.wait(8)
    T.check("FIX-2135 le film fini pendant la question, elle s'en va seule", not dbg.asking_to_leave() and not dbg.popup_open(), dbg.question())
    T.remove_folder(place)
end

--- Une ouverture ratée laisse le projet ouvert, avec sa copie de secours.
local function failed()
    reset()
    local path, bad = tmp("en_cours.bbfx-project"), tmp("illisible.bbfx-project")
    add("MathNode", "travail"); dbg.save(path)
    dbg.create("MathNode", "en_plus"); T.wait(4); dbg.autosave()
    T.check("FIX-2136 une copie de secours existe", read(path .. ".autosave") ~= nil)
    write(bad, "{ pas du JSON")
    dbg.request("open", bad); T.wait(4)
    dbg.answer_leave("discard"); T.wait(8)
    T.check("FIX-2137 le projet illisible laisse le travail ouvert", T.exists("en_plus") and dbg.project_modified())
    T.check("FIX-2138 et sa copie de secours", read(path .. ".autosave") ~= nil)
    dbg.new(); T.wait(6)
    T.check("FIX-2139 quitté pour de bon, la copie s'en va", read(path .. ".autosave") == nil)

    -- Le mode Performance met à l'abri ce qui le précède, puis ne relit le projet que s'il a changé.
    dbg.load(path); T.wait(6)
    dbg.create("MathNode", "avant_spectacle"); T.wait(30)
    dbg.performance_mode(true); T.wait(4)
    local first = read(path .. ".autosave")
    T.check("FIX-2140 en entrant en mode Performance, le travail est à l'abri", first ~= nil and first:find('"avant_spectacle"', 1, true) ~= nil)
    os.remove(path .. ".autosave")
    dbg.autosave_due(); T.wait(4)
    T.check("FIX-2141 rien n'a changé : le projet n'est pas relu en plein spectacle", read(path .. ".autosave") == nil)
    dbg.create("MathNode", "en_spectacle"); T.wait(6)
    dbg.autosave_due(); T.wait(4)
    local second = read(path .. ".autosave")
    T.check("FIX-2142 un geste annulable, lui, est gardé", second ~= nil and second:find('"en_spectacle"', 1, true) ~= nil)
    dbg.performance_mode(false); T.wait(4)
    reset(); os.remove(path); os.remove(bad); os.remove(path .. ".autosave")
end

local function drops()
    reset()
    T.check("FIX-2143 un fichier inconnu le dit", dropped(tmp("lettre.docx"), "BBFx cannot open {}. It takes music, videos, 3D models and projects."))
    dbg.gallery_open(true); T.wait(6)
    dropped(tmp("lettre.docx"))
    T.check("FIX-2144 et ne ferme pas la galerie", room().shown)
    dbg.gallery_open(false); T.wait(4)

    local path = tmp("MAJUSCULES.BBFX-PROJECT")
    add("MathNode", "depose"); dbg.save(tmp("depose.bbfx-project")); write(path, read(tmp("depose.bbfx-project")))
    dbg.new(); T.wait(6)
    dropped(path); T.wait(8)
    T.check("FIX-2145 une extension en majuscules s'ouvre comme une autre", T.exists("depose"))
    dbg.create("MathNode", "change"); T.wait(4)
    dbg.request("new"); T.wait(6)
    T.check("FIX-2146 pendant une question, le fichier déposé attend", dropped(path, "Answer the question on the screen first, then drop the file again") and dbg.asking_to_leave())
    dbg.answer_leave("cancel"); T.wait(6)
    dbg.performance_mode(true); T.wait(6)
    T.check("FIX-2147 un plugin déposé en mode Performance dit de le quitter", dropped(tmp("plugin.zip"), "Leave Performance mode first (F5)"))
    dbg.performance_mode(false); T.wait(6)
    reset(); os.remove(path); os.remove(tmp("depose.bbfx-project"))

    for given, wanted in pairs({ ["Drop / Break"] = "Drop - Break", ["a:b*c?"] = "a-b-c-", ["fin. "] = "fin", [" . "] = "scene", ["Été"] = "Été" }) do
        T.equal("FIX-2148 une scène « " .. given .. " » donne un nom de fichier", dbg.file_name(given), wanted)
    end
end

-- ── Liaisons MIDI, panneaux et touches ────────────────────────────────────

local function bindings()
    reset(); dbg.midi_clear_bindings()
    add("MathNode", "cible"); dbg.midi_learn_port("cible", "a"); dbg.midi_inject(1, 0xB0, 20, 64); T.wait(4)
    local mine = dbg.midi_bindings_json()
    T.equal("FIX-2149 une liaison apprise", dbg.midi_bindings(), 1)
    T.check("FIX-2150 un mapping mal fait est refusé", not pcall(dbg.midi_replace, '"rien"') and not pcall(dbg.midi_bindings_json, '{"x":1}'))
    T.equal("FIX-2151 et garde les liaisons d'avant", dbg.midi_bindings_json(), mine)
    dbg.midi_replace('{"midi": []}'); T.wait(3)
    T.equal("FIX-2152 un profil range la même liste sous « midi »", dbg.midi_bindings(), 0)
    dbg.midi_learn_port("cible", "b"); dbg.midi_inject(1, 0xB0, 21, 64); T.wait(4)
    dbg.undo(); T.wait(3)
    T.equal("FIX-2153 Ctrl+Z rend les liaisons d'avant, et garde celle apprise depuis", dbg.midi_bindings(), 2)
    dbg.midi_clear_bindings(); reset()
end

local function panels()
    reset(); dbg.performance_mode(true); T.wait(6)
    local before = bbfx.json.encode(dbg.panels())
    for _, key in ipairs({ { "F2" }, { "F4" }, { "F6" }, { "F9" }, { "O", "ctrl shift" }, { "X", "ctrl shift" }, { "L", "ctrl shift" } }) do
        dbg.toast_clear(); dbg.press(key[1], key[2]); T.wait(4)
        T.check("FIX-2154 " .. key[1] .. " en mode Performance dit de le quitter d'abord", said("Leave Performance mode first (F5)"))
    end
    T.equal("FIX-2155 aucun panneau n'a changé derrière l'image", bbfx.json.encode(dbg.panels()), before)
    dbg.performance_mode(false); T.wait(6)
    for _, name in ipairs({ "Music", "Look", "Network", "Performance Meter", "Assistant" }) do
        local found = dbg.palette_find("Toggle " .. name)
        T.check("FIX-2156 la palette ouvre « " .. name .. " »", #found > 0, #found)
    end
end

--- Un projet qui pose deux questions : la seconde attend la réponse à la première.
local function questions()
    reset(); dbg.camera.pretend(true); T.wait(4)
    local path = tmp("deux_questions.bbfx-project")
    dbg.create("LuaAnimationNode", "code"); dbg.create("LiveCameraNode", "camera"); T.wait(6)
    dbg.camera.answer(false); T.wait(4)
    dbg.save(path)
    local source = bbfx.json.encode("deux_questions = 1 -- " .. os.time() .. os.clock())
    write(path, (read(path):gsub('"id"%s*:%s*"code"', function(id) return id .. ', "source": ' .. source end)))
    dbg.new(); T.wait(6)
    dbg.load(path); T.wait(20)
    local first = dbg.question()
    T.check("FIX-2157 une seule question à la fois", first ~= "" and dbg.asking_about_code() and dbg.camera.state().asking, first)
    dbg.allow_code(); T.wait(8)
    if dbg.question() == first then dbg.camera.answer(false); T.wait(8) end
    local second = dbg.question()
    T.check("FIX-2158 la seconde vient après la réponse à la première", first ~= second, first .. " puis " .. second)
    dbg.new(); T.wait(8)
    T.check("FIX-2159 un autre projet n'hérite d'aucune question", dbg.question() == "", dbg.question())
    dbg.camera.pretend(false); os.remove(path); reset()
end

--- Le masque d'un passage manque : celui d'office prend sa place, et aucune image ne saute.
local function masked()
    reset(); dbg.timeline_paused(true)
    add("SceneObjectNode", "rouge", { material = "Matter/Neon Cyan" }); dbg.scene_make("Rouge", { "rouge" }); T.wait(6)
    add("SceneObjectNode", "bleu"); dbg.scene_make("Bleu", { "bleu" }); T.wait(6)
    local shown = {}
    for _, mask in ipairs({ "", "masque_absent.png" }) do
        dbg.set_param("Bleu", "mask", mask); T.wait(4)
        bbfx.score.write({ { name = "Un", bars = 2, scene = "Rouge" }, { name = "Deux", bars = 2, scene = "Bleu", transition = "mask", beats = 4 } }); T.wait(2)
        dbg.replay(4); T.ready(20); T.wait_until(function() return dbg.show_state().beat >= 10 end, 600)
        shown[#shown + 1] = dbg.image_stats().thumb
        dbg.replay(); T.wait(4)
    end
    local gap = 0
    for i = 1, #shown[1] do gap = math.max(gap, math.abs(shown[1][i] - shown[2][i])) end
    T.check("FIX-2160 un masque absent laisse la place à celui d'office", gap < 6, gap)
    T.equal("FIX-2161 sans une seule erreur d'image", #dbg.frame_errors(), 0)
    bbfx.score.write({}); dbg.timeline_paused(false); reset()
end

return T.parts({
    { "Champs abîmés", ill_typed },
    { "Graphes écrits", graphs },
    { "Liens annulés", links },
    { "Matières annulées", dressed },
    { "Scènes annulées", scenes },
    { "Nœud d'un script", scripted },
    { "Copies", copies },
    { "Objets portés", carried },
    { "Essai d'un contenu", tried },
    { "Visite relue", guided },
    { "Spectacle écrit", composed },
    { "Son d'un export", sounds },
    { "Touches", keys },
    { "Étoile", star },
    { "Projets réécrits", rewritten },
    { "Ce qui est retiré", removed },
    { "Exports sûrs", exports },
    { "Fermer en exportant", left },
    { "Traînées de scène", trails },
    { "Halo et exposition", sizes },
    { "Tables de couleurs", tables },
    { "Intensités", measured },
    { "Projet quitté", followed },
    { "Nom mal codé", miscoded },
    { "Widget d'un plugin", widgets },
    { "Micro d'une prise", heard_take },
    { "Prise en pistes", tracks },
    { "Nœud renommé", renamed },
    { "Caméra d'un accord", aimed },
    { "Messages brefs", messages },
    { "Vignettes", thumbnails },
    { "Noms et titres", titles },
    { "Fermer pendant un film", leaving },
    { "Ouverture ratée", failed },
    { "Fichiers déposés", drops },
    { "Liaisons MIDI", bindings },
    { "Panneaux en spectacle", panels },
    { "Une question à la fois", questions },
    { "Masque absent", masked },
})
