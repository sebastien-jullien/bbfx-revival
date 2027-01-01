-- v390_panneaux_3_b.lua — le graphe : groupes et mise en page qui s'annulent, noms tapés, noms des entrées, Ctrl+L ; les
-- sorties : bords fondus bornés, mire annulée seule (FIX-2650 à FIX-2699).

local T = require "tests.harness"

local function reset() dbg.new(); T.wait(4); dbg.timeline_paused(true) end
local function add(kind, name) dbg.create(kind, name); T.wait_until(function() return T.exists(name) end, 100); T.wait(4) end
local function select(...) dbg.select_nodes(...); T.wait(4) end
local function undo() dbg.undo(); T.wait(4) end
local function redo() dbg.redo(); T.wait(4) end
--- Ce que le projet garde du graphe : groupes, notes, nœuds repliés.
local function kept() return dbg.state_json("/extra/nodeEditor") end
local function place(name) local _, x, y = dbg.node_pos(name); return string.format("%.1f %.1f", x, y) end
local function places() return place("a") .. " | " .. place("b") .. " | " .. place("c") end
local function three() reset(); for _, name in ipairs { "a", "b", "c" } do add("LFONode", name) end end

local function groups()
    three()
    select("a", "b"); dbg.group("Un"); T.wait(2)
    local before = kept()
    select("b", "c"); dbg.group("Deux"); T.wait(2)
    local after = kept()
    local seen = 0
    for _ in after:gmatch('"b"') do seen = seen + 1 end
    T.equal("FIX-2650 un nœud n'est que dans un groupe", seen, 1)
    T.equal("FIX-2651 les deux groupes restent", #dbg.group_titles(), 2)
    undo()
    T.equal("FIX-2652 annuler rend les groupes d'avant", kept(), before)
    redo()
    T.equal("FIX-2653 rétablir les refait", kept(), after)
    dbg.group("Trois"); T.wait(2)
    T.equal("FIX-2654 grouper les mêmes nœuds remplace leur groupe", table.concat(dbg.group_titles(), " "), "Un Trois")
end

local function layout()
    three(); select("a", "b", "c")
    local before, depth = places(), dbg.undo_depth()
    dbg.distribute("vertically"); T.wait(4)
    local after = places()
    T.check("FIX-2655 répartir déplace les nœuds", after ~= before, after)
    T.equal("FIX-2656 en un seul geste", dbg.undo_depth(), depth + 1)
    undo()
    T.equal("FIX-2657 annuler les remet", places(), before)
    redo()
    T.equal("FIX-2658 rétablir les replace", places(), after)
    dbg.align("left"); T.wait(4); depth = dbg.undo_depth()
    dbg.align("left"); T.wait(4)
    T.equal("FIX-2659 aligner ce qui l'est déjà n'ajoute rien", dbg.undo_depth(), depth)
end

local function typed()
    local language = dbg.language()
    dbg.language("fr"); T.wait(2)
    three(); select("a", "b"); dbg.group("Bass"); T.wait(2)
    T.equal("FIX-2660 un nom tapé n'est pas traduit", dbg.group_titles()[1], "Bass")
    local path = T.tmp("groupes.bbfx-project")
    dbg.save(path); T.wait(2); dbg.load(path); T.ready(6)
    T.equal("FIX-2661 ni après avoir rouvert le projet", dbg.group_titles()[1], "Bass")
    local f = assert(io.open(path, "rb")); local text = f:read("a"); f:close()
    f = assert(io.open(path, "wb")); f:write((text:gsub('"typed"%s*:%s*true', '"typed": false'))); f:close()
    dbg.load(path); T.ready(6)
    T.equal("FIX-2662 celui d'un contenu livré l'est toujours", dbg.group_titles()[1], dbg.tr("Bass"))
    os.remove(path)
    dbg.language(language); T.wait(2)
end

local function names()
    reset()
    add("PostProcessNode", "image"); add("PostProcessNode", "modele")
    dbg.set_param("image", "compositor", "Vignette"); dbg.set_param("modele", "compositor", "Pixelate"); T.wait(6)
    local function shown(name) return table.concat(dbg.shown_names(name), " ") end
    local before = shown("image")
    dbg.set_param("image", "compositor", "Pixelate"); T.wait(6)
    T.check("FIX-2663 l'entrée d'un autre effet porte son nom", shown("image") == shown("modele") and shown("image") ~= before, before .. " puis " .. shown("image"))
end

local function wired()
    reset()
    add("LFONode", "onde"); add("WaveVertexShader", "vague")       -- `out` va sur `amplitude`
    select("onde", "vague")
    dbg.press("L", "ctrl"); T.wait(4)
    local links, depth = #dbg.graph_links(), dbg.undo_depth()
    T.check("FIX-2672 Ctrl+L relie deux nœuds", links > 0, table.concat(dbg.graph_links(), ", "))
    dbg.press("L", "ctrl"); T.wait(4)
    T.equal("FIX-2664 Ctrl+L sur deux nœuds déjà reliés n'ajoute rien", dbg.undo_depth(), depth)
    T.equal("FIX-2665 et garde leur lien", #dbg.graph_links(), links)
end

local function state(id) return bbfx.json.decode(dbg.output_state(id)) end

local function edges()
    reset()
    local id = dbg.output_add(320, 180); T.wait(6)
    dbg.output_blend(id, 15, 0.2, 0, 0, 9); T.wait(2)
    local path = T.tmp("bords.bbfx-project")
    dbg.save(path); T.wait(2); dbg.load(path); T.ready(6)
    local blend = state(dbg.outputs()[1].id).blend
    T.near("FIX-2666 un bord hors bornes est ramené à la moitié de l'image", blend.left, 0.5, 0.001)
    T.near("FIX-2667 un bord juste ne bouge pas", blend.right, 0.2, 0.001)
    T.near("FIX-2668 le gamma aussi a sa borne", blend.gamma, 3, 0.001)
    os.remove(path); reset()
end

local function calibration()
    reset()
    local one, two = dbg.output_add(320, 180), dbg.output_add(320, 180); T.wait(8)
    dbg.wizard_start(one); T.wait(3)
    dbg.output_blend(two, 0.1, 0.2, 0, 0, 2); T.wait(2)
    for _, at in ipairs { { 0.2, 0.1 }, { 0.9, 0.15 }, { 0.1, 0.8 }, { 0.8, 0.9 } } do dbg.output_click(one, at[1], at[2]); T.wait(3) end
    T.check("FIX-2669 la mire est finie", dbg.calibrating() == -1 and state(one).warpEnabled, dbg.calibrating())
    undo()
    T.check("FIX-2670 l'annuler rend la forme de sa sortie", not state(one).warpEnabled)
    T.near("FIX-2671 et garde ce qu'on a réglé sur l'autre pendant ce temps", state(two).blend.right, 0.2, 0.001)
    dbg.output_remove(two); dbg.output_remove(one); reset()
end

return T.parts({
    { "Groupes", groups },
    { "Mise en page", layout },
    { "Noms tapés", typed },
    { "Noms des entrées", names },
    { "Relier", wired },
    { "Bords fondus", edges },
    { "Mire", calibration },
})
