-- v361_repaired.lua — défauts relevés en écrivant la documentation de la 3.6.1 (OBJ-361-701 à 707)
--
-- Chaque constat est refait comme l'utilisateur l'a rencontré, puis vérifié à l'écran ou par la mesure.
local T = require 'tests.harness'

local function reset() dbg.new(); T.wait(4) end
local function create(type, name, params)
    dbg.create(type, name); T.wait(4)
    for param, value in pairs(params or {}) do dbg.set_param(name, param, value) end
    T.ready(4)
end
local function gap(a, b)
    local sum = 0
    for i = 1, #a.thumb do sum = sum + math.abs(a.thumb[i] - b.thumb[i]) end
    return sum / #a.thumb
end
--- Plus grand écart entre deux places d'un objet à l'image.
local function moved(a, b)
    local most = 0
    for key, value in pairs(a) do if type(value) == "number" then most = math.max(most, math.abs(value - b[key])) end end
    return most
end
local function put(name, values) for port, value in pairs(values) do dbg.set(name, port, value) end end

-- ── Horloge du projet ───────────────────────────────────────────────────────
local function clock()
    reset()
    dbg.create("RootTimeNode", "horloge"); T.wait(4)
    dbg.undo(); T.wait(4)
    dbg.redo(); T.wait(4)
    dbg.undo(); T.wait(4)
    local before = dbg.get("time", "total"); T.wait(10)
    T.check("REL-001 annuler la création d'une horloge laisse celle du programme", dbg.get("time", "total") > before)
end

-- ── Attache d'un objet à un autre ───────────────────────────────────────────
local function carried()
    reset()
    create("SceneObjectNode", "socle", { mesh_file = "cube.mesh" })
    create("SceneObjectNode", "bras", { mesh_file = "knot.mesh" })
    create("SceneObjectNode", "main", { mesh_file = "torus.mesh" })
    put("socle", { ["position.x"] = 20, ["rotation.y"] = 40, ["scale.x"] = 0.5, ["scale.y"] = 0.5, ["scale.z"] = 0.5 })
    put("bras", { ["position.x"] = -30, ["position.y"] = 12, ["rotation.z"] = 25, ["scale.x"] = 0.2, ["scale.y"] = 0.2, ["scale.z"] = 0.2 })
    put("main", { ["position.y"] = 45, ["rotation.x"] = 15, ["rotation.y"] = -70 })
    T.wait(4)
    local free, hand = dbg.shown_place("bras"), dbg.shown_place("main")
    local x = dbg.get("bras", "position.x")
    dbg.reparent("bras", "socle"); T.wait(4)
    T.near("REL-010 un objet attaché ne bouge pas à l'image", moved(free, dbg.shown_place("bras")), 0, 0.01)
    T.check("REL-011 son réglage nomme celui qui le porte", dbg.get_param("bras", "parent_node") == "socle", dbg.get_param("bras", "parent_node"))
    dbg.reparent("main", "bras"); T.wait(4)
    T.near("REL-012 un troisième niveau non plus", moved(hand, dbg.shown_place("main")), 0, 0.01)
    dbg.reparent("socle", "main"); T.wait(4)
    T.check("REL-013 une boucle est refusée", dbg.get_param("socle", "parent_node") == "", dbg.get_param("socle", "parent_node"))
    dbg.set("socle", "position.y", 30); T.wait(4)
    T.near("REL-014 porté, il suit", dbg.shown_place("bras").y - free.y, 30, 0.01)
    T.near("REL-015 jusqu'au bout de la chaîne", dbg.shown_place("main").y - hand.y, 30, 0.01)
    dbg.set("socle", "visible", 0); T.wait(4)
    T.check("REL-016 un objet caché cache ce qu'il porte", not dbg.shown_place("main").visible and not dbg.shown_place("bras").visible)
    dbg.set("socle", "visible", 1); T.wait(4)

    -- Réouverture : même image, mêmes liens.
    local places = { bras = dbg.shown_place("bras"), main = dbg.shown_place("main") }
    T.reopen("attache"); T.ready(6)
    for name, place in pairs(places) do
        T.near("REL-017 " .. name .. " retrouve sa place à la réouverture", moved(place, dbg.shown_place(name) or { x = 1e9 }), 0, 0.01)
    end
    dbg.set("socle", "position.y", 0); T.wait(4)
    T.near("REL-018 et suit encore", dbg.shown_place("main").y - hand.y, 0, 0.01)

    -- Annulation, renommage, collage, suppression.
    dbg.reparent("main", ""); T.wait(4)
    T.near("REL-019 détaché, il reste en place", moved(hand, dbg.shown_place("main")), 0, 0.01)
    dbg.undo(); T.wait(4)
    T.check("REL-020 annuler le rattache", dbg.get_param("main", "parent_node") == "bras" and moved(hand, dbg.shown_place("main")) < 0.01)
    dbg.rename("socle", "pied"); T.wait(4)
    T.check("REL-021 renommer le porteur garde l'attache", dbg.get_param("bras", "parent_node") == "pied" and moved(free, dbg.shown_place("bras")) < 0.01)
    dbg.ui_delete("pied"); T.wait(6)
    T.check("REL-022 sans son porteur, l'objet reste dans la scène", dbg.shown_place("bras").visible)
    dbg.undo(); T.wait(6)
    T.near("REL-023 le porteur rendu, il reprend sa place", moved(free, dbg.shown_place("bras")), 0, 0.01)

    -- Le réglage seul suffit : c'est lui que lit l'objet.
    reset()
    create("SceneObjectNode", "a"); create("SceneObjectNode", "b")
    dbg.set("a", "position.x", 50); dbg.set_param("b", "parent_node", "a"); T.wait(4)
    T.near("REL-024 écrire le réglage attache", dbg.shown_place("b").x, 50, 0.01)
    dbg.set_param("a", "parent_node", "b"); T.wait(4)
    T.near("REL-025 deux objets qui se portent l'un l'autre sont libres", dbg.shown_place("b").x, 0, 0.01)

    -- Une rotation faite aux poignées ne s'accumule pas, et s'annule.
    reset()
    create("SceneObjectNode", "seul", { mesh_file = "ogrehead.mesh" })
    dbg.select("seul"); T.wait(3)
    local straight = dbg.shown_place("seul")
    dbg.handle_drag("rotate", 1, 60, 0); T.wait(4)
    local turned = dbg.shown_place("seul"); T.wait(20)
    T.check("REL-026 tourné aux poignées, l'objet garde son angle", moved(straight, turned) > 0.3 and moved(turned, dbg.shown_place("seul")) < 0.001,
        moved(straight, turned) .. " puis " .. moved(turned, dbg.shown_place("seul")))
    dbg.undo(); T.wait(4)
    T.near("REL-027 annuler le redresse", moved(straight, dbg.shown_place("seul")), 0, 0.001)
end

-- ── Images et matières reliées à un objet ───────────────────────────────────
local function dressed()
    local function material(name) return dbg.object_material(name) or "" end
    for _, kind in ipairs({ { "TextureNode", { texture = "Water01.jpg" } }, { "MaterialNode", { material = "Matter/Gold" } }, { "MaterialBridgeNode", { material_in = "Water01.jpg" } } }) do
        reset()
        create("SceneObjectNode", "objet", { mesh_file = "ogrehead.mesh", material = "Matter/Chrome" })
        create("LightNode", "lampe")
        create(kind[1], "habit", kind[2])
        local own, bare = material("objet"), dbg.image_stats()
        dbg.link("objet", "entity", "habit", "entity"); T.ready(6)
        local worn, seen = material("objet"), dbg.image_stats()
        T.check("REL-030 " .. kind[1] .. " habille l'objet", worn ~= own and gap(bare, seen) > 0.5, worn .. ", écart " .. gap(bare, seen))
        T.reopen("habit"); T.ready(8)
        T.check("REL-031 " .. kind[1] .. " : l'image est la même à la réouverture", gap(seen, dbg.image_stats()) < 0.3, material("objet") .. ", écart " .. gap(seen, dbg.image_stats()))
        dbg.set_param("objet", "mesh_file", "knot.mesh"); T.ready(6)
        T.equal("REL-032 " .. kind[1] .. " habille encore un autre maillage", material("objet"):match("^%a+"), worn:match("^%a+"))
        dbg.ui_delete("objet"); T.wait(6); dbg.undo(); T.ready(8)
        T.equal("REL-033 " .. kind[1] .. " habille l'objet rendu par l'annulation", material("objet"):match("^%a+"), worn:match("^%a+"))
        dbg.ui_enable("habit", false); T.ready(4)
        T.equal("REL-034 éteint, l'objet reprend sa matière", material("objet"), own)
        dbg.ui_enable("habit", true); T.ready(4)
        dbg.unlink("objet", "entity", "habit", "entity"); T.ready(4)
        T.equal("REL-035 délié aussi", material("objet"), own)
    end

    -- Le dernier relié se voit, quel que soit son genre.
    reset()
    create("SceneObjectNode", "objet"); create("LightNode", "lampe")
    create("MaterialNode", "matiere", { material = "Matter/Gold" }); create("TextureNode", "image", { texture = "Water01.jpg" })
    dbg.link("objet", "entity", "matiere", "entity"); T.ready(4)
    dbg.link("objet", "entity", "image", "entity"); T.ready(6)
    T.check("REL-036 une image reliée après une matière se voit", material("objet"):find("^TexNode_") ~= nil, material("objet"))
    T.reopen("rang"); T.ready(8)
    T.check("REL-037 et encore à la réouverture", material("objet"):find("^TexNode_") ~= nil, material("objet"))
    dbg.set("matiere", "roughness", 0.9); T.ready(6)
    T.check("REL-038 régler la matière d'en dessous ne la remet pas devant", material("objet"):find("^TexNode_") ~= nil, material("objet"))
    dbg.ui_enable("image", false); T.ready(4)
    T.check("REL-039 sans l'image, la matière revient", material("objet"):find("^MatNode_") ~= nil, material("objet"))

    -- Un shader posé sur un objet qui a sa matière survit à la réouverture.
    reset()
    create("SceneObjectNode", "objet", { mesh_file = "ogrehead.mesh", material = "Matter/Chrome" })
    create("LightNode", "lampe"); create("ShaderFxNode", "effet")
    dbg.link("objet", "entity", "effet", "entity"); T.ready(6)
    local with = material("objet")
    T.reopen("shader"); T.ready(8)
    T.check("REL-040 un shader relié est encore là à la réouverture", with ~= "Matter/Chrome" and material("objet") ~= "Matter/Chrome", with .. " puis " .. material("objet"))
end

-- ── Projection : le haut est en haut ────────────────────────────────────────
local SIDE = 256
local function gradient(path)       -- le rouge monte de gauche à droite, le vert de haut en bas
    local rows = {}
    for y = SIDE - 1, 0, -1 do
        local row = {}
        for x = 0, SIDE - 1 do row[#row + 1] = string.char(90, 60 + y // 2, 60 + x // 2) end
        rows[#rows + 1] = table.concat(row)
    end
    local pixels = table.concat(rows)
    local f = assert(io.open(path, "wb"))
    f:write("BM" .. string.pack("<I4I2I2I4I4i4i4I2I2I4I4i4i4I4I4", 54 + #pixels, 0, 0, 54, 40, SIDE, SIDE, 1, 24, 0, #pixels, 0, 0, 0, 0) .. pixels)
    f:close()
end
local function wall()       -- l'image commune et une sortie qui la montre
    reset()
    local picture = T.tmp("mur.bmp")
    gradient(picture)
    create("FullscreenOverlayNode", "fond", { material = bbfx.texturedMaterial(bbfx.images.load(picture).getTextureName()) })
    local id = dbg.output_add(320, 180); T.wait(8)
    return id
end
local function light(id, x, y) local r, g, b = dbg.output_color(id, x, y); return r + g + b end
--- Moyenne de neuf points voisins : l'image finale a un grain très fin, qui bouge à chaque image.
local function calm_light(id, x, y)
    local sum = 0
    for _, dx in ipairs({ -0.02, 0, 0.02 }) do for _, dy in ipairs({ -0.02, 0, 0.02 }) do sum = sum + light(id, x + dx, y + dy) / 9 end end
    return sum
end
local function state(id) return bbfx.json.decode(dbg.output_state(id)) end
local function edit_file(path, change)
    local f = assert(io.open(path, "rb")); local text = f:read("a"); f:close()
    f = assert(io.open(path, "wb")); f:write(change(text)); f:close()
end

local function projected()
    local id = wall()
    local bare = {}
    for i, y in ipairs({ 0.1, 0.5, 0.9 }) do bare[i] = calm_light(id, 0.5, y) end
    dbg.output_warp(id, 0, 0, 1, 0, 0, 1, 1, 1); T.wait(3)
    for i, y in ipairs({ 0.1, 0.5, 0.9 }) do T.near("REL-049 une déformation à plat ne change rien, à " .. y, calm_light(id, 0.5, y), bare[i], 4) end
    dbg.output_warp(id, 0, 0.2, 1, 0.2, 0, 1, 1, 1); T.wait(3)
    T.near("REL-049 tout le haut descendu : le milieu suit", calm_light(id, 0.5, 0.6), bare[2], 4)
    dbg.output_warp(id, 0.4, 0.4, 1, 0, 0, 1, 1, 1); T.wait(3)
    T.check("REL-050 le coin du haut à gauche se déplace en haut à gauche", light(id, 0.15, 0.05) == 0 and light(id, 0.15, 0.95) > 100,
        light(id, 0.15, 0.05) .. " en haut, " .. light(id, 0.15, 0.95) .. " en bas")
    dbg.output_warp_reset(id)
    dbg.output_blend(id, 0, 0, 0.3, 0, 2.2); T.wait(3)
    T.check("REL-051 le bord fondu du haut est en haut", light(id, 0.5, 0.02) < 30 and light(id, 0.5, 0.98) > 200, light(id, 0.5, 0.02) .. " et " .. light(id, 0.5, 0.98))
    dbg.output_remove(id); id = dbg.output_add(320, 180); T.wait(8)       -- sans coins : ils passent avant la grille
    local _, before = dbg.output_color(id, 0.01, 0.01)
    dbg.output_gridwarp(id, 0, 0, 0.5, 0.5); T.wait(3)
    local _, high = dbg.output_color(id, 0.01, 0.01)
    local _, low = dbg.output_color(id, 0.01, 0.99)
    T.check("REL-052 la première ligne de la grille est en haut", high > before + 30 and low > high + 20, before .. " puis " .. high .. " en haut, " .. low .. " en bas")
    dbg.output_gridwarp_reset(id)

    -- Un projet d'avant garde l'image qu'il projetait : ses hauts étaient en bas.
    dbg.output_warp(id, 0.4, 0.4, 1, 0, 0, 1, 1, 1); dbg.output_blend(id, 0, 0, 0.2, 0, 2.2); T.wait(3)
    local old = T.tmp("projection.bbfx-project")
    create("WarpNode", "calage"); create("BlendNode", "bords")
    dbg.set_enabled("calage", false); dbg.set_enabled("bords", false); T.wait(3)
    dbg.save(old)
    local marks = 0
    edit_file(old, function(text)
        text = text:gsub('"version"%s*:%s*"' .. dbg.version():gsub("%p", "%%%0") .. '"', '"version": "3.6.0"')
        text, marks = text:gsub('"from"%s*:%s*"top"%s*,', "")
        return text
    end)
    dbg.new(); T.wait(4); dbg.load(old); T.ready(10)
    local again = state(id)
    T.check("REL-053 un ancien projet projette la même image", marks >= 3 and light(id, 0.15, 0.95) == 0 and light(id, 0.15, 0.1) > 0, marks .. " marques, " .. light(id, 0.15, 0.1) .. " en haut, " .. light(id, 0.15, 0.95) .. " en bas")
    T.near("REL-054 son coin du haut devient celui du bas", again.warp.bl_y, 0.6, 0.001)
    T.near("REL-055 son bord du haut aussi", again.blend.bottom, 0.2, 0.001)
    T.equal("REL-056 et ses nœuds comptent encore depuis le bas", dbg.get_param("calage", "counted_from") .. dbg.get_param("bords", "counted_from"), "bottombottom")
    create("WarpNode", "neuf")
    T.equal("REL-057 un nœud neuf compte depuis le haut", dbg.get_param("neuf", "counted_from"), "top")
    dbg.set("neuf", "output_id", id)
    dbg.set("neuf", "tr_x", 0.6); dbg.set("neuf", "tr_y", 0.4); T.wait(4)
    T.check("REL-058 et déplace le bon coin", light(id, 0.85, 0.05) == 0 and light(id, 0.7, 0.7) > 0, light(id, 0.85, 0.05) .. " en haut, " .. light(id, 0.7, 0.7) .. " en bas")
    os.remove(old)
    dbg.output_remove(id); reset()
end

-- ── Mire de calibrage : de vrais clics dans la fenêtre de la sortie ─────────
local function calibration()
    local id = wall()
    T.check("REL-059 le pilote compile les programmes quand on les lui donne", dbg.compiler_threads() <= 0, dbg.compiler_threads())
    dbg.wizard_start(id); T.wait(3)
    for i, at in ipairs({ { 0.2, 0.1 }, { 0.9, 0.15 }, { 0.1, 0.8 }, { 0.8, 0.9 } }) do
        dbg.output_click(id, at[1], at[2]); T.wait(3)
        T.equal("REL-060 clic " .. i .. " reçu", dbg.calibrating(), i < 4 and i or -1)
    end
    local warp = state(id)
    T.check("REL-061 les quatre coins sont posés", warp.warpEnabled and math.abs(warp.warp.tl_x - 0.2) < 0.01 and math.abs(warp.warp.br_y - 0.9) < 0.01, dbg.output_state(id))
    T.check("REL-062 et l'image y est", light(id, 0.1, 0.05) == 0 and light(id, 0.5, 0.5) > 0)
    dbg.undo(); T.wait(3)
    T.check("REL-063 annuler rend l'image d'avant", not state(id).warpEnabled and state(id).warp.tl_x == 0 and light(id, 0.02, 0.02) > 0)
    dbg.redo(); T.wait(3)
    T.check("REL-064 rétablir la repose", state(id).warpEnabled and math.abs(state(id).warp.tl_x - 0.2) < 0.01)
    dbg.wizard_start(id); T.wait(3)
    dbg.output_click(id, 0.5, 0.5); T.wait(3)
    dbg.output_escape(id); T.wait(3)
    T.check("REL-065 Échap dans la fenêtre de la sortie arrête la mire", dbg.calibrating() == -1 and math.abs(state(id).warp.tl_x - 0.2) < 0.01, dbg.calibrating())
    dbg.wizard_start(id); T.wait(2); dbg.output_remove(id); T.wait(4)
    T.equal("REL-066 retirer la sortie aussi", dbg.calibrating(), -1)
    reset()
end

-- ── Une zone et sa propre caméra ────────────────────────────────────────────
local function own_view()
    reset()
    create("SceneObjectNode", "tete", { mesh_file = "ogrehead.mesh" }); create("LightNode", "lampe")
    local id, other = dbg.output_add(320, 180), dbg.output_add(200, 200)
    local zone = dbg.zone_add("mur", 0, 0, 1, 1)
    dbg.zone_assign(zone, id); T.wait(8)
    local shared, beside, common = light(id, 0.5, 0.5), light(other, 0.5, 0.5), dbg.image_stats()
    dbg.zone_camera(zone, true, 0, 0, 200, 180, 0, 45); T.wait(6)
    local empty = light(id, 0.5, 0.5)
    T.check("REL-070 une caméra qui tourne le dos ne voit plus l'objet", empty < shared / 3, shared .. " puis " .. empty)
    T.near("REL-071 l'image commune ne change pas", gap(common, dbg.image_stats()), 0, 0.5)
    T.near("REL-072 l'autre sortie non plus", light(other, 0.5, 0.5), beside, 12)
    dbg.zone_camera(zone, true, 0, 0, 120, 0, 0, 45); T.wait(6)
    local seen = light(id, 0.5, 0.5)
    T.check("REL-073 tournée vers lui, elle le montre", seen > empty + 15, seen)
    T.reopen("vue"); T.ready(10)
    T.near("REL-074 la vue est gardée dans le projet", light(id, 0.5, 0.5), seen, 6)
    dbg.zone_camera(zone, false, 0, 0, 120, 0, 0, 45); T.wait(6)
    T.near("REL-075 décochée, l'image commune revient", light(id, 0.5, 0.5), shared, 6)
    dbg.output_remove(id); dbg.output_remove(other); dbg.zone_remove(zone)
    reset()
end

-- ── Vue 3D : poignées à la souris, vue étroite, dépôts ──────────────────────
local function drag(x0, y0, dx, dy)
    dbg.mouse(x0, y0, false); T.wait(3)
    dbg.mouse(x0, y0, true); T.wait(2)
    for i = 1, 10 do dbg.mouse(x0 + dx * i / 10, y0 + dy * i / 10, true); T.wait(1) end
    dbg.mouse(x0 + dx, y0 + dy, false); T.wait(3)
end
local function turned(name) local o = dbg.handle_offset(name); return o.rx, o.ry, o.rz end
local function sized(name) local o = dbg.handle_offset(name); return o.sx, o.sy, o.sz end
local function show(...) return string.format(string.rep("%.2f ", select("#", ...)), ...) end

local function handles()
    reset()
    dbg.editor_camera(true)
    create("SceneObjectNode", "bloc", { mesh_file = "cube.mesh" }); create("LightNode", "lampe")
    dbg.set("bloc", "scale.x", 0.1); dbg.set("bloc", "scale.y", 0.1); dbg.set("bloc", "scale.z", 0.1)
    T.wait(3); dbg.select("bloc"); T.wait(3)
    local eye = dbg.ui_state()
    local radius = 0.1 * math.sqrt(eye.eye_x ^ 2 + eye.eye_y ^ 2 + eye.eye_z ^ 2)       -- celui des cercles
    local slant = radius * math.sqrt(0.5)
    -- Le point saisi, le geste, puis l'angle attendu autour de son axe.
    dbg.press("E"); T.wait(3)
    for axis, one in ipairs({
        { "REL-080 le cercle rouge tourne autour de X", { 0, slant, slant } },
        { "REL-081 le vert autour de Y", { slant, 0, slant } },
        { "REL-082 le bleu autour de Z", { slant, slant, 0 } },
    }) do
        local p, a = one[2], ({ { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } })[axis]
        local x, y = dbg.on_view(p[1], p[2], p[3])
        -- Où va ce point quand l'objet tourne : le geste suit cette direction, de 40 pixels.
        local x1, y1 = dbg.on_view(p[1] + 0.05 * (a[2] * p[3] - a[3] * p[2]), p[2] + 0.05 * (a[3] * p[1] - a[1] * p[3]), p[3] + 0.05 * (a[1] * p[2] - a[2] * p[1]))
        local far = math.sqrt((x1 - x) ^ 2 + (y1 - y) ^ 2)
        drag(x, y, 40 * (x1 - x) / far, 40 * (y1 - y) / far)
        local got = { turned("bloc") }
        local others = 0
        for i = 1, 3 do if i ~= axis then others = math.max(others, math.abs(got[i])) end end
        T.check(one[1], math.abs(got[axis] - 40) < 4 and others < 0.5, show(got[1], got[2], got[3]))
        dbg.undo(); T.wait(3)
        T.near(one[1] .. ", et l'annulation le remet", (select(axis, turned("bloc"))), 0, 0.01)
    end

    dbg.press("T"); T.wait(3)
    local x, y = dbg.on_view(0, 0, 0)
    drag(x, y, 50, 0)
    local sx, sy, sz = sized("bloc")
    T.check("REL-083 le cube du centre change les trois tailles", sx > 1.2 and math.abs(sx - sy) < 1e-4 and math.abs(sx - sz) < 1e-4, show(sx, sy, sz))
    dbg.undo(); T.wait(2)
    x, y = dbg.on_view(radius * 0.7, 0, 0)
    drag(x, y, 50, 0)
    sx, sy, sz = sized("bloc")
    T.check("REL-084 un trait n'en change qu'une", sx > 1.2 and math.abs(sy - 1) < 1e-4 and math.abs(sz - 1) < 1e-4, show(sx, sy, sz))
    dbg.undo(); T.wait(2)

    -- La touche R tourne, même si la barre montre l'outil de déplacement ; ensuite la barre reprend la main.
    dbg.press("A"); T.wait(2)
    x, y = dbg.on_view(0, 0, 0)
    dbg.mouse(x, y, false); T.wait(3)
    dbg.press("R"); T.wait(2); dbg.press("Y"); T.wait(2)
    for i = 1, 10 do dbg.mouse(x + 3 * i, y, false); T.wait(1) end
    local mx, my, mz = turned("bloc")
    T.check("REL-085 la touche R tourne", math.abs(my) > 20 and math.abs(dbg.handle_offset("bloc").x) < 1e-3, show(mx, my, mz, dbg.handle_offset("bloc").x))
    dbg.press("Escape"); T.wait(3)
    x, y = dbg.on_view(radius * 0.7, 0, 0)
    drag(x, y, 40, 0)
    T.check("REL-086 puis la barre déplace", dbg.handle_offset("bloc").x > 1, dbg.handle_offset("bloc").x)
    dbg.undo(); T.wait(2)
    reset()
end

local function narrow()
    reset()
    dbg.editor_camera(true)
    create("SceneObjectNode", "gauche", { mesh_file = "cube.mesh" }); create("SceneObjectNode", "droite", { mesh_file = "cube.mesh" })
    create("LightNode", "lampe")
    local x0, y0, x1, y1 = dbg.view_rect()
    local across = dbg.on_view(1, 0, 0) - dbg.on_view(-1, 0, 0)         -- pixels pour deux unités
    local reach = 0.32 * (x1 - x0) / (across / 2)                       -- loin du centre, mais à l'écran
    for _, one in ipairs({ { "gauche", -reach }, { "droite", reach } }) do
        dbg.set(one[1], "position.x", one[2])
        for _, axis in ipairs({ "x", "y", "z" }) do dbg.set(one[1], "scale." .. axis, reach / 600) end
    end
    T.wait(4)
    for _, name in ipairs({ "gauche", "droite" }) do
        dbg.select(""); T.wait(2)
        local x, y = dbg.on_view(dbg.get(name, "position.x"), 0, 0)
        dbg.mouse(x, y, false); T.wait(3); dbg.mouse(x, y, true); T.wait(1); dbg.mouse(x, y, false); T.wait(3)
        T.equal("REL-087 un clic choisit l'objet vu sous la souris, à " .. name .. " (vue " .. math.floor(x1 - x0) .. " × " .. math.floor(y1 - y0) .. ")", dbg.selected(), name)
    end
    -- Un dépôt pose l'objet là où est la souris, au sol comme dans le ciel.
    for _, part in ipairs({ { 0.2, 0.85, "au sol" }, { 0.8, 0.1, "dans le ciel" }, { 0.5, 0.5, "au centre" } }) do
        local x, y = x0 + part[1] * (x1 - x0), y0 + part[2] * (y1 - y0)
        local sx, sy = dbg.on_view(dbg.drop_place(x, y))
        T.check("REL-088 un objet déposé " .. part[3] .. " arrive sous la souris", math.abs(sx - x) < 2 and math.abs(sy - y) < 2, show(sx - x, sy - y))
    end
    reset()
end

-- ── Mode Performance : touches tenues, roue, fondu, pads ────────────────────
local function count(list) local n = 0; for _ in pairs(list) do n = n + 1 end; return n end
local function played()
    reset()
    create("SceneObjectNode", "sphere", { mesh_file = "ogrehead.mesh" }); create("SceneObjectNode", "bloc", { mesh_file = "cube.mesh" })
    dbg.set_enabled("bloc", false); T.wait(2)
    dbg.performance_mode(true); T.wait(4)
    dbg.trigger_set_action(0, 0, "enable:bloc"); dbg.trigger_momentary(0, 0, true)
    dbg.hold_key("1", true); T.wait(5)
    T.check("REL-090 une touche tenue garde un pad momentané allumé", dbg.trigger_active(0, 0) and dbg.is_enabled("bloc"))
    dbg.hold_key("1", true); T.wait(3)
    T.check("REL-091 sa répétition n'y change rien", dbg.trigger_active(0, 0) and dbg.is_enabled("bloc"))
    dbg.hold_key("1", false); T.wait(3)
    T.check("REL-092 lâchée, le pad s'éteint et rend l'état d'avant", not dbg.trigger_active(0, 0) and not dbg.is_enabled("bloc"))
    dbg.trigger_momentary(0, 0, false)
    dbg.press("1"); T.wait(3)
    T.check("REL-093 un pad ordinaire reste allumé au relâchement", dbg.trigger_active(0, 0))
    dbg.press("1"); T.wait(3)
    T.check("REL-094 et s'éteint à l'appui suivant", not dbg.trigger_active(0, 0))

    -- La roue : PANIC retire ce qu'elle a lancé, l'annulation le rend.
    local calm = count(T.nodes())
    dbg.wheel_add("perlin_pulse"); dbg.wheel_fire(0)
    T.check("REL-095 la roue lance un preset", T.wait_until(function() return count(T.nodes()) > calm end, 300)); T.wait(5)
    dbg.panic_all(); T.wait(8)
    T.equal("REL-096 PANIC le retire", count(T.nodes()), calm)
    dbg.undo(); T.wait(8)
    T.check("REL-097 l'annulation le rend", count(T.nodes()) > calm, count(T.nodes()))
    dbg.panic_all(); T.wait(8)
    T.equal("REL-098 et PANIC le retire encore", count(T.nodes()), calm)

    -- La roue et le fondu sont gardés dans le projet.
    dbg.set("sphere", "position.x", 0); T.wait(2); dbg.crossfade_capture("A")
    dbg.set("sphere", "position.x", 40); T.wait(2); dbg.crossfade_capture("B")
    dbg.crossfade_set(0.5); T.wait(4)
    T.near("REL-099 au milieu du fondu", dbg.get("sphere", "position.x"), 20, 0.5)
    T.reopen("fondu"); T.ready(10); dbg.performance_mode(true); T.wait(4)
    T.equal("REL-100 la roue est gardée dans le projet", table.concat(dbg.wheel(), " "), "perlin_pulse")
    T.near("REL-101 le fondu aussi, à sa place", dbg.crossfade_pos(), 0.5, 1e-3)
    dbg.crossfade_set(1.0); T.wait(4)
    T.near("REL-102 et il joue encore ses deux côtés", dbg.get("sphere", "position.x"), 40, 0.5)

    -- Un preset tenu par un côté du fondu se retire encore après la réouverture.
    dbg.new(); T.wait(4); create("SceneObjectNode", "sphere", { mesh_file = "ogrehead.mesh" })
    dbg.performance_mode(true); T.wait(3)
    calm = count(T.nodes())
    dbg.crossfade_preset("B", "perlin_pulse"); T.wait_until(function() return count(T.nodes()) > calm end, 300); T.wait(8)
    dbg.crossfade_set(1.0); T.wait(3)
    T.reopen("fondu"); T.ready(10); dbg.performance_mode(true); T.wait(4)
    T.check("REL-103 le preset du fondu revient avec le projet", count(T.nodes()) > calm)
    dbg.panic_all(); T.wait(8)
    T.equal("REL-104 et PANIC le retire", count(T.nodes()), calm)

    -- Un preset sans objet habille celui qui est choisi dans le graphe.
    dbg.performance_mode(false); dbg.new(); T.wait(4)
    create("SceneObjectNode", "un", { mesh_file = "cube.mesh" }); create("SceneObjectNode", "deux", { mesh_file = "ogrehead.mesh" })
    dbg.select_nodes("deux"); T.wait(4)
    dbg.performance_mode(true); T.wait(3)
    dbg.trigger_set_action(0, 1, "preset:material_cycle")
    dbg.trigger_fire(0, 1); T.wait(20)
    local on = ""
    for _, link in ipairs(dbg.graph_links()) do on = on .. (link:match("^(%w+)%.entity %-> ") or "") end
    T.check("REL-105 un pad de preset vise l'objet choisi", on:find("deux") and not on:find("un"), table.concat(dbg.graph_links(), ", "))
    dbg.performance_mode(false); T.wait(3)
    reset()
end

-- ── Graphe : une valeur, un lien ; le menu agit sur tout le choix ───────────
local function wired()
    reset()
    for _, name in ipairs({ "source_a", "source_b", "but" }) do create("MathNode", name) end
    dbg.ui_link("source_a", "out", "but", "a"); T.wait(2); dbg.ui_link("source_b", "out", "but", "a"); T.wait(2)
    T.check("REL-110 un nouveau lien remplace celui de la même valeur",
        T.link_count("source_a", "out", "but", "a") == 0 and T.link_count("source_b", "out", "but", "a") == 1, table.concat(dbg.graph_links(), ", "))
    dbg.undo(); T.wait(2)
    T.check("REL-111 l'annulation rend l'ancien",
        T.link_count("source_a", "out", "but", "a") == 1 and T.link_count("source_b", "out", "but", "a") == 0, table.concat(dbg.graph_links(), ", "))
    dbg.redo(); T.wait(2)
    T.equal("REL-112 et refaire le retire", T.link_count("source_a", "out", "but", "a"), 0)
    create("SceneObjectNode", "un"); create("SceneObjectNode", "deux"); create("PerlinFxNode", "onde"); T.wait(2)
    dbg.ui_link("un", "entity", "onde", "entity"); T.wait(2); dbg.ui_link("deux", "entity", "onde", "entity"); T.wait(2)
    T.check("REL-113 un effet garde ses deux objets", T.link_count("un", "entity", "onde", "entity") == 1 and T.link_count("deux", "entity", "onde", "entity") == 1)

    dbg.select_nodes("source_a", "source_b", "but"); T.wait(2)
    dbg.set_enabled("but", false); T.wait(2)
    dbg.ui_enable_selection(false); T.wait(2)
    T.check("REL-114 éteindre agit sur tout le choix", not dbg.is_enabled("source_a") and not dbg.is_enabled("source_b") and not dbg.is_enabled("but"))
    dbg.undo(); T.wait(2)
    T.check("REL-115 une annulation rend chacun comme il était", dbg.is_enabled("source_a") and dbg.is_enabled("source_b") and not dbg.is_enabled("but"))
    reset()
end

-- ── Nœuds : chacun fait ce que dit son nom ──────────────────────────────────
local function corner(stats) return { stats.thumb[1], stats.thumb[2], stats.thumb[3] } end
local function apart(a, b) return math.max(math.abs(a[1] - b[1]), math.abs(a[2] - b[2]), math.abs(a[3] - b[3])) end

--- Le masque compte dans tous les modes et s'inverse vraiment.
local function blended()
    reset()
    create("TextureBlendNode", "melange", { tex_a = "RustySteel.jpg", tex_b = "Water01.jpg", mask = "aureola.png" })
    create("FullscreenOverlayNode", "plan")
    dbg.link("melange", "material_ready", "plan", "material_source"); T.wait(10); T.ready(20)
    local function shot(mode, inverted)
        dbg.set_param("melange", "blend_mode", mode); dbg.set_param("melange", "mask_invert", tostring(inverted)); T.wait(6)
        return dbg.image_stats()
    end
    local b = shot("alpha", true)
    local a = shot("alpha", false)
    -- Au coin de l'écran, ce masque est transparent.
    T.check("REL-120 inverser le masque montre B là où il est transparent", apart(corner(a), corner(b)) > 8, apart(corner(a), corner(b)))
    for i, mode in ipairs({ "add", "multiply", "screen" }) do
        local plain, turned = shot(mode, false), shot(mode, true)
        T.near("REL-12" .. i .. " en « " .. mode .. " », rien ne change hors du masque", apart(corner(plain), corner(a)), 0, 1.5)
        T.check("REL-12" .. i .. " et le masque inversé change là", apart(corner(turned), corner(a)) > 8 and gap(plain, turned) > 2,
            string.format("%.1f %.1f", apart(corner(turned), corner(a)), gap(plain, turned)))
        T.check("REL-12" .. i .. " le mélange se voit dans le masque", gap(plain, a) > 1, gap(plain, a))
    end
    T.near("REL-124 et tout revient", gap(shot("alpha", false), a), 0, 0.5)
end

--- Chaque place d'une banque d'images se relie à part.
local function banked()
    reset()
    create("MultiTextureBankNode", "banque", { presets = "RustySteel.jpg|Water01.jpg;clouds.jpg|BumpyMetal.jpg", slot_count = "2" })
    create("FullscreenOverlayNode", "plan"); T.wait(4)
    local function shown(slot)
        dbg.link("banque", slot, "plan", "material_source"); T.wait(8); T.ready(20)
        local seen = dbg.image_stats()
        dbg.unlink("banque", slot, "plan", "material_source"); T.wait(3)
        return seen
    end
    local first, second = shown("slot_0"), shown("slot_1")
    T.check("REL-125 deux places montrent deux images", gap(first, second) > 8, gap(first, second))
    dbg.set("banque", "next_preset", 1); T.wait(4); dbg.set("banque", "next_preset", 0); T.wait(4)
    T.check("REL-126 et suivent le jeu choisi", gap(second, shown("slot_1")) > 8)
    T.equal("REL-127 une place vide le dit", dbg.get("banque", "slot_3"), 0)
    create("TextureBlendNode", "melange", { mask = "aureola.png" })
    dbg.link("banque", "slot_1", "melange", "tex_a_source"); T.wait(6); T.ready(20)
    dbg.link("melange", "material_ready", "plan", "material_source"); T.wait(8)
    local mixed = dbg.image_stats()
    dbg.unlink("banque", "slot_1", "melange", "tex_a_source"); dbg.link("banque", "slot_0", "melange", "tex_a_source"); T.wait(8); T.ready(20)
    T.check("REL-128 un mélange prend l'image de la place reliée", gap(mixed, dbg.image_stats()) > 8)
end

--- Le spectre du son qu'écoute l'analyseur.
local function spectrum()
    reset()
    create("AudioCaptureNode", "micro"); create("AudioAnalyzerNode", "analyse"); create("SpectrogramTextureNode", "spectre")
    create("FullscreenOverlayNode", "plan")
    dbg.link("micro", "audio", "analyse", "audio"); dbg.link("spectre", "texture_ready", "plan", "material_source"); T.wait(10)
    local pattern = dbg.image_stats()
    dbg.link("analyse", "rms", "spectre", "audio")
    for _ = 1, 270 do dbg.audio_feed(0, 440); T.wait(1) end
    local silent = dbg.image_stats()
    T.check("REL-129 relié à un analyseur, il quitte le signal d'essai", gap(pattern, silent) > 3 and silent.mean < pattern.mean, pattern.mean .. " puis " .. silent.mean)
    for _ = 1, 60 do dbg.audio_feed(0.8, 2000); T.wait(1) end
    T.check("REL-130 et montre le son", gap(silent, dbg.image_stats()) > 0.3, gap(silent, dbg.image_stats()))
end

--- Ce qui bat, compte et se déclenche.
local function paced()
    reset()
    create("LFONode", "onde"); dbg.set("onde", "waveform", 3); dbg.set("onde", "frequency", 0.75); dbg.set("onde", "amplitude", 1); dbg.set("onde", "beat_sync", 1)
    T.wait(40)      -- une fréquence changée rejoint le battement sans saut
    local worst = 0
    for _ = 1, 90 do
        T.wait(1)
        local wanted = (dbg.get("time", "beat") * 0.75) % 1 * 2 - 1
        local far = math.abs(dbg.get("onde", "out") - wanted)
        worst = math.max(worst, math.min(far, 2 - far))
    end
    T.near("REL-131 calé au battement, 0,75 cycle par battement ne saute pas", worst, 0, 0.02)

    create("SceneObjectNode", "un"); create("SceneObjectNode", "deux"); create("LFONode", "seule"); create("LFONode", "reliee")
    for _, name in ipairs({ "seule", "reliee" }) do
        dbg.link("time", "dt", name, "dt")
        dbg.set(name, "waveform", 3); dbg.set(name, "frequency", 0.05); dbg.set(name, "amplitude", 1)
    end
    dbg.link("un", "entity", "reliee", "entity"); dbg.link("deux", "entity", "reliee", "entity"); T.wait(4)
    local a, b = dbg.get("seule", "out"), dbg.get("reliee", "out"); T.wait(60)
    T.near("REL-132 relié à deux objets, un LFO garde son allure", dbg.get("reliee", "out") - b, dbg.get("seule", "out") - a, 0.005)
    create("LuaAnimationNode", "code")
    dbg.link("un", "entity", "code", "entity"); dbg.link("deux", "entity", "code", "entity")
    T.check("REL-133 un code qui demande son objet", dbg.write_code("code", "local o = node:getTargetSceneNode()\nif o then o:setPosition(Ogre.Vector3(12, 34, 0)) end"))
    T.wait(4)
    T.check("REL-133 est appelé pour chacun", dbg.shown_place("un").y == 34 and dbg.shown_place("deux").y == 34,
        dbg.node_error("code") .. " " .. dbg.shown_place("un").y .. " " .. dbg.shown_place("deux").y)

    create("TriggerNode", "seuil"); dbg.link("onde", "enabled", "seuil", "dt"); dbg.unlink("onde", "enabled", "seuil", "dt")
    local gates = {}
    for place = 0, 4 do
        for _, value in ipairs({ 0.2, 0.8 }) do dbg.set("seuil", "mode", place); dbg.set("seuil", "in", value); T.wait(2); gates[#gates + 1] = dbg.get("seuil", "gate") end
    end
    T.check("REL-134 la porte suit le côté attendu", table.concat(gates, " "):gsub("%.0", "") == "0 1 1 0 0 1 0 1 1 0", table.concat(gates, " "))
    T.equal("REL-135 et le réglage montré suit l'entrée", dbg.get_param("seuil", "mode"), "below")
    -- Ce qu'il retient d'avant un départ remis à neuf changerait la première image d'un export.
    dbg.set("seuil", "mode", 0); dbg.set("seuil", "in", 0.8); dbg.set_param("seuil", "hold_time", "5"); T.wait(3)
    dbg.replay(8); T.frames(3)
    T.equal("REL-139 un déclencheur repart de zéro avec la partie : au-dessus dès le départ, il part", dbg.get("seuil", "trigger"), 1)
    dbg.set_param("seuil", "hold_time", "0"); dbg.set("seuil", "in", 0.2); T.frames(3)
    dbg.replay()
    create("BeatTriggerNode", "mesure", { subdivision = "bar" })
    dbg.unlink("time", "beat", "mesure", "beat"); dbg.unlink("time", "beatFrac", "mesure", "beatFrac"); T.wait(2)
    dbg.set("mesure", "beat", 6); dbg.set("mesure", "beatFrac", 0.5); T.wait(2)
    T.near("REL-136 la phase est celle de la mesure", dbg.get("mesure", "phase"), 0.625, 1e-4)
    dbg.set_param("mesure", "subdivision", "half"); T.wait(2)
    T.near("REL-137 puis celle du demi-battement", dbg.get("mesure", "phase"), 0, 1e-4)
    create("MathNode", "calcul"); dbg.set("calcul", "a", 6); dbg.set("calcul", "b", 7); dbg.set("calcul", "operation", 2); T.wait(2)
    T.check("REL-138 l'opération montrée est celle qui calcule", dbg.get_param("calcul", "operation") == "multiply" and dbg.get("calcul", "out") == 42, dbg.get_param("calcul", "operation"))
end

--- Images, particules, effets, vidéo.
local function shown_right()
    reset()
    create("TextureCycleNode", "images", { textures = "RustySteel.jpg;Water01.jpg" }); T.wait(6); T.ready(20)
    T.equal("REL-140 une image montrée est prête", dbg.get("images", "texture_ready"), 1)

    reset()
    create("SceneObjectNode", "boule"); dbg.create_with_shader("effet", "passthrough.vert", "fbm_warp.frag"); create("MathNode", "heure")
    dbg.link("boule", "entity", "effet", "entity"); dbg.set("heure", "a", 5); T.wait(20)
    local function moves() local before = dbg.image_stats(); T.wait(40); return gap(before, dbg.image_stats()) end
    local free = moves()
    T.check("REL-141 un shader avance seul", free > 0.5, free)
    dbg.link("heure", "out", "effet", "time"); T.wait(10)
    T.check("REL-142 relié, son temps est celui qu'on lui donne", moves() < free / 10, moves())
    local held = dbg.image_stats(); dbg.set("heure", "a", 9); T.wait(6)
    T.check("REL-143 et il le suit", gap(held, dbg.image_stats()) > 0.5, gap(held, dbg.image_stats()))

    reset()
    create("ParticleNode", "grains"); T.wait(20)
    local own = dbg.particles("grains").rate
    dbg.set("grains", "lifetime", 0.2); dbg.set("grains", "speed", 4); dbg.set("grains", "emission_rate", 80); T.wait(30)
    T.check("REL-144 le débit demandé", dbg.particles("grains").rate == 80 and dbg.particles("grains").count > 0, dbg.particles("grains").count)
    dbg.set("grains", "emission_rate", 0)
    T.check("REL-145 à 0, plus aucune particule ne naît", T.wait_until(function() return dbg.particles("grains").count == 0 end, 600), dbg.particles("grains").count)
    dbg.set("grains", "emission_rate", -1); T.wait(3)
    T.near("REL-146 à -1, le débit du modèle revient", dbg.particles("grains").rate, own, 1e-3)
    T.check("REL-147 avec ses particules", T.wait_until(function() return dbg.particles("grains").count > 0 end, 240))

    reset()
    create("PostProcessNode", "image", { compositor = "Invert" }); T.wait(4)
    local on = dbg.image_stats()
    dbg.set_param("image", "enabled", "false"); T.wait(4)
    local off = dbg.image_stats()
    dbg.set("image", "enabled", 1); T.wait(4)
    T.check("REL-148 décoché, l'effet se rallume par son entrée", gap(on, off) > 5 and gap(on, dbg.image_stats()) < 1, gap(on, off) .. " " .. gap(on, dbg.image_stats()))
    T.equal("REL-149 et la case le dit", dbg.get_param("image", "enabled"), true)
    local function pins() return table.concat(dbg.shown_pins("image"), " ") end
    local function inputs() local t = {}; for _, one in ipairs(dbg.effect_settings("image")) do t[#t + 1] = one end; table.insert(t, "enabled"); table.sort(t); return table.concat(t, " ") end
    local before = pins()
    dbg.set_param("image", "compositor", "Bloom"); T.wait(6)
    T.check("REL-150 le graphe montre les entrées du nouvel effet", pins() ~= before and pins() == inputs(), pins() .. " | " .. inputs())

    reset()
    create("BillboardLayerNode", "panneau")
    local low, high = dbg.input_range("panneau", "rotation.z")
    T.check("REL-151 un panneau tourne d'un tour, en radians", math.abs(high - 2 * math.pi) < 0.01 and low == -high, tostring(low) .. " " .. tostring(high))

    create("TheoraClipNode", "clip", { filename = "resources/pack/video/lava.ogg" })
    T.wait_until(function() return dbg.video_time("clip") >= 0 end, 200); dbg.set("clip", "play", 0); T.wait(4)
    dbg.set("clip", "time_control", 2); T.wait(6)
    local at = dbg.video_time("clip")
    dbg.set("clip", "time_control", 0); T.wait(6)
    T.check("REL-152 une vidéo revient à son début", math.abs(at - 2) < 0.2 and dbg.video_time("clip") < 0.2, at .. " puis " .. dbg.video_time("clip"))
    reset()
end

--- Une lampe éteinte ne garde pas sa dernière valeur.
local function lamps()
    reset()
    dbg.dmx.reach("local")                             -- rien ne sort de ce PC, et aucun logiciel de lumière ouvert ne l'entend
    if not os.getenv("BBFX_DMX_PORT") then dbg.dmx.port(47610) end
    create("ArtnetInputNode", "lampes", { universe = "1" }); create("ArtnetOutputNode", "console", { dest_ip = "127.0.0.1", universe = "1" })
    dbg.light.allow(true)
    dbg.set("console", "ch1", 1); dbg.set("console", "ch2", 0.5)
    local function lit(first, second) return T.wait_until(function()
        return math.abs(dbg.get("lampes", "ch1") - first) < 0.01 and math.abs(dbg.get("lampes", "ch2") - second) < 0.01 end, 120) end
    if not T.check("REL-153 les lampes reçoivent leurs valeurs", lit(1, 0.5), dbg.get("lampes", "ch1")) then return end
    dbg.set("console", "enabled", 0)
    T.check("REL-154 éteindre le nœud les éteint", lit(0, 0), dbg.get("lampes", "ch1"))
    dbg.set("console", "enabled", 1)
    T.check("REL-155 le rallumer les rend", lit(1, 0.5), dbg.get("lampes", "ch1"))
    dbg.delete("console")
    T.check("REL-156 le supprimer aussi les éteint", lit(0, 0), dbg.get("lampes", "ch1"))
    dbg.light.allow(false)
    reset()
end

--- Un sol nu ne se fait pas d'ombre à lui-même : la lampe qui a une ombre l'éclaire comme celle qui n'en a pas.
local function own_shade()
    reset()
    dbg.hdr(true); dbg.performance_mode(true); dbg.editor_camera(false)
    create("SceneObjectNode", "sol", { mesh_file = "support_cube.mesh", material = "BBFx/PlainMatter" })
    for axis, size in pairs({ x = 14, y = 0.1, z = 14 }) do dbg.set("sol", "scale." .. axis, size) end
    create("CameraNode", "oeil"); dbg.set("oeil", "orbit_speed", 0); dbg.set("oeil", "position.y", 200); dbg.set("oeil", "position.z", 160)
    create("LightNode", "lampe")
    local function light(shadow)
        dbg.set_param("lampe", "shadow", shadow and "1" or "0")
        dbg.replay(8); T.wait(12)
        local mean = dbg.image_stats().mean
        dbg.replay()
        return mean
    end
    local function same(id, title)
        local bare, shaded = light(false), light(true)
        T.check(id .. " " .. title, math.abs(bare - shaded) < 2.5, string.format("clarté %.1f sans ombre, %.1f avec", bare, shaded))
    end
    dbg.set_param("lampe", "light_type", "directional")
    for axis, value in pairs({ x = 0.8, y = -0.4, z = 0.3 }) do dbg.set("lampe", "direction." .. axis, value) end
    same("REL-259", "soleil rasant, portée d'office")
    dbg.set("lampe", "reach", 900)
    same("REL-260", "soleil rasant, portée de 900")
    dbg.set_param("lampe", "light_type", "spot"); dbg.set("lampe", "reach", 0); dbg.set("lampe", "power", 8)
    for place, value in pairs({ ["position.x"] = -240, ["position.y"] = 80, ["position.z"] = 0, ["direction.x"] = 240, ["direction.y"] = -80, ["direction.z"] = 0.01 }) do dbg.set("lampe", place, value) end
    same("REL-261", "projecteur rasant")
    -- Et l'ombre d'un objet, elle, se voit toujours.
    create("SceneObjectNode", "bloc", { mesh_file = "support_cube.mesh", material = "BBFx/PlainMatter" })
    for axis, size in pairs({ x = 1.2, y = 2.5, z = 1.2 }) do dbg.set("bloc", "scale." .. axis, size) end
    local bare, shaded = light(false), light(true)
    T.check("REL-262 l'ombre d'un objet reste", bare - shaded > 4, string.format("clarté %.1f sans ombre, %.1f avec", bare, shaded))
    -- À l'export, l'ombre est là sur chaque image. Sans la remise de `drawShadows`, une image sur cinq mille environ
    -- se dessinait sans elle : l'essai garde la règle, et il a été compté à part sur trente mille images. Sous un toit
    -- et sans lumière d'ambiance, tout est noir : une image sans ombre pèse alors bien plus lourd que les autres.
    create("EnvironmentNode", "nuit", { ambient = "0,0,0" }); dbg.set("nuit", "strength", 0); dbg.set("nuit", "background", 0)
    dbg.set_param("lampe", "light_type", "directional"); dbg.set("lampe", "reach", 900)
    for axis, value in pairs({ x = 0.1, y = -1, z = 0.05 }) do dbg.set("lampe", "direction." .. axis, value) end
    dbg.set("bloc", "position.y", 90); dbg.set("bloc", "scale.x", 14); dbg.set("bloc", "scale.y", 0.1); dbg.set("bloc", "scale.z", 14)
    dbg.set("oeil", "position.y", 60); dbg.set("oeil", "position.z", 260)
    local bright, dark = light(false), light(true)
    T.check("REL-263 sous un toit, tout est dans l'ombre", bright > 100 and dark < 10, string.format("clarté %.1f sans ombre, %.1f avec", bright, dark))
    local place = dbg.user_folder("exports") .. "/ombre_" .. os.time()
    dbg.export_part { target = place, width = 160, height = 90, fps = 60, from = 8, to = 48 }
    T.wait_until(function() return not dbg.exporting() end, 3600)
    local count, least, most = 0, math.huge, 0
    while true do
        local file = io.open(string.format("%s/frame_%06d.png", place, count + 1), "rb")
        if not file then break end
        local size = file:seek("end"); file:close()
        count, least, most = count + 1, math.min(least, size), math.max(most, size)
    end
    T.check("REL-263 l'ombre est sur toutes les images exportées", count > 1000 and most < least * 1.5, string.format("%d images, de %d à %d octets", count, least, most))
    dbg.editor_camera(true); dbg.performance_mode(false)
    reset()
end

--- Presets personnels.
local function own_presets()
    reset()
    local folder = dbg.user_folder("presets")
    local function write(name, text) local f = assert(io.open(folder .. "/" .. name .. ".lua", "w")); f:write(text); f:close() end
    write("rel_couleur", [[
        local ParamSpec = require "paramspec"
        return { name = "rel_couleur", version = 1, category = "My presets",
            params = ParamSpec.declare({ ParamSpec.color("diffuse", {0.1, 0.6, 0.9}), ParamSpec.vec3("position", {11, 22, 33}) }),
            build = function(params) return { type = "LightNode", params = params } end } ]])
    write("fire", [[ return { name = "fire", version = 1, category = "My presets", build = function() return { type = "MathNode", params = { a = 5, operation = "multiply" } } end } ]])
    T.wait(4)
    dbg.preset("rel_couleur"); T.wait(6)
    T.check("REL-157 une couleur d'un preset arrive au nœud", math.abs((dbg.get("rel_couleur", "diffuse.g") or 0) - 0.6) < 1e-3 and math.abs((dbg.get("rel_couleur", "diffuse.b") or 0) - 0.9) < 1e-3, tostring(dbg.get("rel_couleur", "diffuse.g")))
    T.near("REL-158 un vecteur aussi", dbg.get("rel_couleur", "position.y") or 0, 22, 1e-3)
    local seen = {}
    for _, name in ipairs(dbg.presets()) do seen[name] = true end
    T.check("REL-159 un preset personnel du même nom qu'un livré se voit à côté", seen["fire"] and seen["fire (mine)"])
    reset(); dbg.preset("fire (mine)"); T.wait(6)
    local mine = ""
    for _, name in ipairs(T.nodes()) do if name:find("fire", 1, true) then mine = name end end
    T.check("REL-160 et se pose", mine ~= "" and dbg.node_type(mine) == "MathNode", mine)
    T.equal("REL-161 un choix écrit par son nom vaut pour le calcul", mine ~= "" and dbg.get(mine, "operation"), 2)
    os.remove(folder .. "/rel_couleur.lua"); os.remove(folder .. "/fire.lua")
    reset()
end

--- La vague déforme l'objet relié, et lui seul.
local function waved()
    reset()
    create("SceneObjectNode", "bloc", { mesh_file = "cube.mesh" }); create("SceneObjectNode", "anneau", { mesh_file = "torus.mesh" }); create("LightNode", "lampe")
    put("anneau", { ["position.x"] = 90 }); T.wait(4)
    local _, corners = dbg.mesh_shown("bloc")
    local plain = dbg.mesh_shown("bloc")
    create("WaveVertexShader", "vague"); dbg.link("time", "dt", "vague", "dt"); T.wait(2)
    dbg.link("bloc", "entity", "vague", "entity"); T.wait(6)
    local mesh, count = dbg.mesh_shown("bloc")
    T.check("REL-162 un cube relié à une vague reste un cube", count == corners and mesh ~= plain, mesh .. " " .. count .. " points au lieu de " .. corners)
    dbg.image_change(); T.wait(20)
    T.check("REL-163 et il ondule", dbg.image_change() > 0.02)
    dbg.link("anneau", "entity", "vague", "entity"); T.wait(6)
    T.check("REL-164 deux objets à la fois", (dbg.mesh_shown("anneau")) ~= "torus.mesh" and (dbg.mesh_shown("bloc")) ~= plain, (dbg.mesh_shown("anneau")))
    dbg.set_param("bloc", "mesh_file", "sphere.mesh"); T.wait(8); T.ready(20)
    local _, points = dbg.mesh_shown("bloc")
    create("SceneObjectNode", "boule", { mesh_file = "sphere.mesh" }); T.wait(4)
    T.equal("REL-165 changer de modèle change la forme déformée", points, (select(2, dbg.mesh_shown("boule"))))
    dbg.set_enabled("vague", false); T.wait(4)
    T.check("REL-166 éteinte, elle rend les objets", dbg.mesh_shown("anneau") == "torus.mesh" and dbg.mesh_shown("bloc") == "sphere.mesh", dbg.mesh_shown("anneau") .. " " .. dbg.mesh_shown("bloc"))
    reset()
end

-- ── Effets d'image et matières ──────────────────────────────────────────────
--- Écart entre deux vignettes, pour les colonnes demandées.
local function part(a, b, from, to)
    local sum, count = 0, 0
    for row = 0, 8 do
        for column = from, to do
            for c = 1, 3 do local i = (row * 16 + column) * 3 + c; sum = sum + math.abs(a.thumb[i] - b.thumb[i]); count = count + 1 end
        end
    end
    return sum / count
end

--- Écart moyen sur les seuls points nommés.
local function within(a, b, cells)
    local sum = 0
    for _, i in ipairs(cells) do sum = sum + math.abs(a.thumb[i] - b.thumb[i]) end
    return sum / math.max(#cells, 1)
end

local function pictured()
    for _, mode in ipairs({ "nouveau rendu", "rendu classique" }) do
        reset(); dbg.hdr(mode == "nouveau rendu"); T.wait(4)
        create("SceneObjectNode", "pres", { mesh_file = "ogrehead.mesh" }); create("SceneObjectNode", "loin", { mesh_file = "ogrehead.mesh" }); create("LightNode", "lampe")
        put("pres", { ["position.x"] = -45 }); put("lampe", { ["position.x"] = 60, ["position.y"] = 100, ["position.z"] = 160 })
        put("loin", { ["position.x"] = 620, ["position.z"] = -1500, ["scale.x"] = 5, ["scale.y"] = 5, ["scale.z"] = 5 }); T.wait(8)

        -- Le flou suit la distance, pas la hauteur dans l'image.
        local sharp = dbg.image_stats()
        -- La place de chaque tête à l'image, quelle que soit la forme de la fenêtre.
        local function place(name)
            dbg.set(name, "visible", 0); T.wait(4)
            local without, cells = dbg.image_stats(), {}
            dbg.set(name, "visible", 1); T.wait(4)
            for i = 1, #sharp.thumb do if math.abs(sharp.thumb[i] - without.thumb[i]) > 6 then cells[#cells + 1] = i end end
            return cells
        end
        local close, away = place("pres"), place("loin")
        create("PostProcessNode", "flou", { compositor = "DOF" })
        put("flou", { focus = 0.46, range = 0.43, blur_amount = 25 }); T.wait(6)
        local near = dbg.image_stats()
        T.check("REL-170 " .. mode .. " : net de près, flou au loin", within(sharp, near, away) > 3 * within(sharp, near, close), within(sharp, near, away) .. " " .. within(sharp, near, close))
        dbg.set("flou", "focus", 0.89); dbg.set("flou", "range", 0.1); T.wait(6)
        local far = dbg.image_stats()
        T.check("REL-171 " .. mode .. " : et l'inverse", within(sharp, far, close) > 3 * within(sharp, far, away), within(sharp, far, close) .. " " .. within(sharp, far, away))
        dbg.delete("flou"); T.wait(4)

        -- Ce qui bouge laisse une traînée, qui s'efface.
        create("PostProcessNode", "trace", { compositor = "MotionTrail" }); T.wait(30)
        T.check("REL-172 " .. mode .. " : une image immobile ne change pas", gap(sharp, dbg.image_stats()) < 0.1, gap(sharp, dbg.image_stats()))
        dbg.set("pres", "position.x", 60); T.wait(3)
        local moving = dbg.image_stats(); T.wait(120)
        local rested = dbg.image_stats()
        dbg.set_enabled("trace", false); T.wait(4)
        local bare = dbg.image_stats()
        T.check("REL-173 " .. mode .. " : ce qui part laisse une traînée", part(moving, bare, 2, 6) > 1, part(moving, bare, 2, 6))
        T.near("REL-174 " .. mode .. " : elle s'efface tout à fait", gap(rested, bare), 0, 0.05)
    end

    -- Un autre effet après la traînée n'y revient pas.
    reset()
    create("SceneObjectNode", "bloc", { mesh_file = "cube.mesh" }); create("LightNode", "lampe")
    create("PostProcessNode", "trace", { compositor = "MotionTrail" }); create("PostProcessNode", "negatif", { compositor = "Invert" }); T.wait(40)
    local both = dbg.image_stats()
    dbg.set_enabled("trace", false); T.wait(4)
    T.near("REL-175 une traînée garde sa propre image, pas celle des effets suivants", gap(both, dbg.image_stats()), 0, 0.1)

    -- Plus une place est claire, plus son caractère est plein.
    reset(); dbg.hdr(false)
    create("FullscreenOverlayNode", "plan", { material = "BaseWhite" }); T.wait(4)
    create("PostProcessNode", "texte", { compositor = "ASCII" }); dbg.set("texte", "char_size", 32)
    local shapes, count, before, rising = {}, 0, -1, true
    for level = 0, 9 do
        dbg.set("texte", "brightness", (level + 0.5) / 10); T.wait(3)
        local mean = dbg.image_stats().mean
        rising = rising and mean >= before - 0.5; before = mean
        local key = string.format("%.0f", mean)
        if not shapes[key] then shapes[key] = true; count = count + 1 end
    end
    T.check("REL-176 chaque clarté a son caractère, de plus en plus plein", rising and count >= 7, count)

    -- Matières proposées pour un objet.
    reset()
    local offered, wrong, missing = {}, {}, {}
    for _, name in ipairs(dbg.material_names()) do offered[name] = true end
    for name in pairs(offered) do if name:find("^Ogre/Compositor") or name:find("^Core/") or name:find("^bbfx/") then wrong[#wrong + 1] = name end end
    for _, name in ipairs({ "BBFx/Vignette", "BBFx/DOF", "BBFx/Veil", "BBFx/Shadow", "BBFx/SwarmMatter", "BBFx/TextMatter", "BBFx/SkyAround" }) do
        if offered[name] then wrong[#wrong + 1] = name end
    end
    T.check("REL-177 les matières du programme ne sont pas proposées", #wrong == 0, table.concat(wrong, ", "))
    for _, name in ipairs({ "BaseWhite", "BBFx/Chrome", "BBFx/Hologram", "BBFx/PlainMatter", "Matter/Gold", "Examples/Chrome", "Ogre/Skin", "BBFx/StormySkyBox", "Model/Bull Head" }) do
        if not offered[name] then missing[#missing + 1] = name end
    end
    T.check("REL-178 celles des objets le sont toutes", #missing == 0, table.concat(missing, ", "))
    create("SceneObjectNode", "tete", { mesh_file = "ogrehead.mesh" }); create("LightNode", "lampe"); put("lampe", { ["position.x"] = 60, ["position.y"] = 100, ["position.z"] = 160 })
    local yellow = {}
    for _, name in ipairs({ "BBFx/Chrome", "BBFx/Reflective" }) do
        dbg.set_param("tete", "material", name); T.wait(6)
        local seen, spare = dbg.image_stats(), 0
        for i = 1, #seen.thumb, 3 do spare = math.max(spare, math.min(seen.thumb[i], seen.thumb[i + 1]) - 2 * seen.thumb[i + 2]) end
        if spare > 20 or seen.colors < 6 then yellow[#yellow + 1] = name .. " " .. spare .. " " .. seen.colors end
    end
    T.check("REL-179 Chrome et Reflective reflètent une image", #yellow == 0, table.concat(yellow, ", "))
    reset()
end

-- ── Plugins, projets, images et micro ───────────────────────────────────────
--- Pose un plugin d'essai. `needs` : ceux dont il a besoin.
local function plugin(id, needs, init)
    if bbfx.plugin.info(id) then bbfx.plugin.uninstall(id) end
    local dir = T.tmp("plugin_" .. id:gsub("%p", "_"))
    T.make_folder(dir)
    local manifest = {
        id = id, name = id, version = "1.0.0", type = "Node", bbfx_version = ">=3.5", author = { name = "Essais" }, description = "Essai",
        category = "Custom", license = "MIT", entry = "init.lua", tags = { "essai" }, permissions = { "ui" },
    }
    if needs then manifest.dependencies = needs end
    for name, text in pairs({ ["manifest.json"] = bbfx.json.encode(manifest), ["init.lua"] = init or "return {}" }) do
        local f = assert(io.open(dir .. "/" .. name, "wb")); f:write(text); f:close()
    end
    local result = bbfx.plugin.install(dir)
    T.remove_folder(dir)
    return result.ok
end

local function state(id) local info = bbfx.plugin.info(id); return info and info.state or "absent" end

local function needing()
    plugin("essais.socle"); plugin("essais.etage", { "essais.socle" }); plugin("essais.toit", { "essais.etage" })
    T.check("REL-180 un plugin démarre avec ceux dont il a besoin", bbfx.plugin.enable("essais.toit")
        and state("essais.socle") == "ENABLED" and state("essais.etage") == "ENABLED" and state("essais.toit") == "ENABLED")
    bbfx.plugin.reload("essais.socle")
    T.check("REL-181 en relire un garde les autres en marche", state("essais.socle") == "ENABLED" and state("essais.toit") == "ENABLED", state("essais.toit"))
    bbfx.plugin.disable("essais.socle")
    T.check("REL-182 il s'arrête avec eux", state("essais.etage") == "DISABLED" and state("essais.toit") == "DISABLED", state("essais.toit"))
    bbfx.plugin.uninstall("essais.socle")
    T.check("REL-183 s'il en manque un, il ne démarre pas et dit lequel", not bbfx.plugin.enable("essais.etage")
        and (bbfx.plugin.info("essais.etage").last_error or ""):find("needs the plugin essais.socle, which is not installed", 1, true),
        bbfx.plugin.info("essais.etage").last_error)
    plugin("essais.socle", { "essais.etage" })
    T.check("REL-184 deux plugins peuvent avoir besoin l'un de l'autre", bbfx.plugin.enable("essais.etage") and state("essais.socle") == "ENABLED")
    bbfx.plugin.disable("essais.etage")
    T.equal("REL-185 et s'arrêtent ensemble", state("essais.socle"), "DISABLED")
    for _, id in ipairs({ "essais.toit", "essais.etage", "essais.socle" }) do bbfx.plugin.uninstall(id) end
end

local function kept()
    reset()
    local path = T.tmp("dates.bbfx-project")
    create("TheoraClipNode", "clip"); dbg.set_param("clip", "filename", "resources/video/bombe.ogg"); T.wait(4)
    dbg.create_with_shader("habit", "passthrough.vert", "fbm_warp.frag"); T.wait(4)
    dbg.save(path); T.wait(4)
    local function document() local f = assert(io.open(path, "rb")); local text = f:read("a"); f:close(); return bbfx.json.decode(text), text end
    local first = document()
    T.check("REL-186 un projet neuf porte sa date de création", first.created and first.created == first.modified, first.created)
    T.check("REL-187 il cite sa vidéo et ses shaders", table.concat(first.media.videos, ",") == "resources/video/bombe.ogg"
        and table.concat(first.media.shaders, ","):find("fbm_warp.frag", 1, true), table.concat(first.media.videos, ",") .. " / " .. table.concat(first.media.shaders, ","))
    -- Comme s'il datait de l'an dernier.
    local _, text = document()
    local f = assert(io.open(path, "wb")); f:write((text:gsub('"created": "[^"]*"', '"created": "2025-01-02T03:04:05Z"'))); f:close()
    dbg.load(path); T.wait(20)
    dbg.save(path); T.wait(4)
    local second = document()
    T.equal("REL-188 sa date de création reste d'un enregistrement à l'autre", second.created, "2025-01-02T03:04:05Z")
    T.check("REL-189 celle du dernier enregistrement avance", second.modified and second.modified >= first.modified, second.modified)
    reset()

    -- Une image livrée que rien n'a montrée, dessinée par un script.
    local shown, invented = false, false
    bbfx.ui.registerPanel("Images", function()
        shown = bbfx.ui.image("Chrome.jpg", 32, 32) or shown
        invented = bbfx.ui.image("absente_partout.png", 32, 32) or invented
    end)
    T.wait(40)
    T.check("REL-190 bbfx.ui.image montre une image que rien n'a encore chargée", shown and not invented, tostring(shown) .. " " .. tostring(invented))
    bbfx.ui.unregisterPanel("Images")

    -- Micro branché après la création du nœud.
    create("AudioCaptureNode", "oreille"); T.wait(4)
    dbg.mic("off")
    T.check("REL-191 sans micro, le nœud n'écoute pas", not dbg.mic())
    dbg.mic("plugged"); T.wait(4)
    T.check("REL-192 le micro branché ensuite s'entend sans refaire le nœud", dbg.mic())
    reset()
end

--- Une vitesse changée pendant que ça joue : le mouvement continue d'où il est, loin dans le morceau aussi.
local function carried_on()
    local function far(a, b)
        local most = 0
        for i = 1, #a do most = math.max(most, math.abs(a[i] - b[i])) end
        return most
    end
    local movers = {
        { "LightRigNode", "speed", { power = "8", sweep = "50", chase = "1" }, "la rampe" },
        { "RibbonNode", "speed", { path = "knot", width = "6" }, "le ruban" },
        { "SculptNode", "speed", {}, "la sculpture" },
        { "SwarmNode", "wave_speed", { layout = "grid", wave = "40", copy_size = "4" }, "la vague de la nuée" },
        { "SwarmNode", "spin", { layout = "grid", copy_size = "4" }, "les tours de la nuée" },
        { "SwarmNode", "noise_speed", { layout = "grid", noise = "40", copy_size = "4" }, "le bruit de la nuée" },
        { "TextNode", "wave_speed", { text = "SPEED", wave = "3", size = "40" }, "la vague du texte" },
    }
    for _, one in ipairs(movers) do
        local type, port, params, name = table.unpack(one)
        reset(); dbg.hdr(true); dbg.performance_mode(true)
        create(type, "mobile", params)
        if type == "LightRigNode" then create("SceneObjectNode", "fond", { mesh_file = "sphere.mesh" }) end
        dbg.set("mobile", port, 1)
        --- L'image 6 après le battement 1000 : vitesse tenue, ou changée d'un rien (13,7 tours de plus depuis le début du morceau).
        local function picture(speed, frame)
            dbg.set("mobile", port, 1); T.wait(2)
            dbg.replay(1000); T.wait(5)
            if speed then dbg.set("mobile", port, speed) end
            T.frames(frame or 1)      -- compte exact : deux images ne se comparent qu'au même instant
            local thumb = dbg.image_stats().thumb
            dbg.replay()
            return thumb
        end
        local held, changed, later = picture(), picture(1.0137), picture(nil, 6)
        if name:find("vague") or name == "la rampe" then      -- à 1 tour par battement, puis 1,5 : calé de nouveau en deux battements
            local late = far(picture(1.5, 60), (function() dbg.set("mobile", port, 1.5); T.wait(2); dbg.replay(1000); T.frames(65)
                local thumb = dbg.image_stats().thumb; dbg.replay(); return thumb end)())
            T.check("REL-205 " .. name .. " rejoint le battement", late <= 2, late)
        end
        T.check("REL-200 " .. name .. " bouge", far(held, later) >= 12, far(held, later))
        T.check("REL-201 " .. name .. " ne saute pas quand sa vitesse change", far(held, changed) * 4 <= far(held, later), far(held, changed) .. " / " .. far(held, later))
    end

    -- L'oscillateur : sa valeur se lit.
    reset()
    create("LFONode", "onde"); dbg.set("onde", "beat_sync", 1); dbg.set("onde", "frequency", 0.1)
    dbg.replay(1000); T.wait(3)
    local before = dbg.get("onde", "out")
    dbg.set("onde", "frequency", 0.1137); T.wait(1)
    local after = dbg.get("onde", "out")
    T.wait(150)
    local wanted = math.sin((dbg.get("time", "beat") * 0.1137 % 1) * 2 * math.pi)
    T.near("REL-204 puis rejoint le battement", dbg.get("onde", "out"), wanted, 0.02)
    dbg.replay()
    T.check("REL-202 l'oscillateur ne saute pas quand sa fréquence change", math.abs(after - before) < 0.1, before .. " -> " .. after)

    -- La caméra qui tourne.
    reset(); dbg.hdr(true)
    create("SceneObjectNode", "sujet", { mesh_file = "lion_head.mesh" })
    create("CameraNode", "vue"); dbg.set("vue", "orbit_speed", 0.5)
    dbg.editor_camera(false)
    local function seen(speed)
        dbg.set("vue", "orbit_speed", 0.5); T.wait(2)
        dbg.replay(1000); T.wait(5)
        if speed then dbg.set("vue", "orbit_speed", speed) end
        T.wait(1)
        local thumb = dbg.image_stats().thumb
        dbg.replay()
        return thumb
    end
    local held, changed = seen(), seen(0.5031)
    T.check("REL-203 la caméra ne saute pas quand sa vitesse change", far(held, changed) <= 6, far(held, changed))
    dbg.editor_camera(true)
    reset()
end

--- La même partie exportée deux fois : les mêmes fichiers, au point près.
local function replayed()
    reset(); dbg.hdr(true)
    create("GpuParticleNode", "poussiere", { count = "20000" })
    create("ParticleNode", "etincelles")
    create("RibbonNode", "ruban", { path = "drift" })
    create("SceneObjectNode", "buste", { mesh_file = "lion_head.mesh" })
    create("DeformNode", "fonte", { kind = "melt" }); dbg.link("buste", "entity", "fonte", "entity")
    create("TheoraClipNode", "film", { filename = "resources/video/bombe.ogg" })
    create("BillboardLayerNode", "panneau"); dbg.link("film", "material_ready", "panneau", "material_source")
    create("PostProcessNode", "parasites", { compositor = "Glitch" }); dbg.set("parasites", "intensity", 0.6)
    create("CameraNode", "vue"); dbg.editor_camera(false)
    create("LFONode", "onde"); dbg.link("onde", "out", "buste", "position.y")
    T.ready(9)
    --- Les images 1, 20 et 45 de trois battements exportés. `aside` : un dessin de plus au début.
    local function export(name, width, height, to, aside)
        local place = dbg.user_folder("exports") .. "/rejoue_" .. os.time() .. "_" .. name
        dbg.export_part { target = place, width = width or 320, height = height or 180, fps = 30, from = 40, to = to or 43 }
        if aside then T.wait(1); dbg.image_stats() end
        T.wait_until(function() return not dbg.exporting() end, 6000)
        T.equal("REL-210 l'export « " .. name .. " » se termine sans faute", dbg.export_error(), "")
        local pictures = {}
        for i, n in ipairs({ 1, 20, 45 }) do
            local file = io.open(string.format("%s/frame_%06d.png", place, n), "rb")
            pictures[i] = file and file:read("a") or ""
            if file then file:close() end
        end
        return pictures
    end
    local once = export("premier"); T.wait(37)       -- entre les deux, le direct continue
    local twice = export("second")
    for i, n in ipairs({ 1, 20, 45 }) do
        T.check("REL-211 deux exports : même image " .. n, #once[i] > 1000 and once[i] == twice[i], #once[i] .. " et " .. #twice[i] .. " octets")
    end
    T.check("REL-212 et l'image bouge d'un moment à l'autre", once[1] ~= once[2] and once[2] ~= once[3])
    -- Un dessin fait à part (l'aperçu d'une matière, par exemple) ne prend pas un pas des particules. La première image
    -- d'un export ne dure rien : c'est juste après elle qu'un pas se perdait.
    local after = export("troisieme", nil, nil, nil, true)
    T.equal("REL-216 un dessin de plus pendant l'export n'y change rien", (after[1] == once[1]) and (after[2] == once[2]) and (after[3] == once[3]), true)
    dbg.editor_camera(true)

    -- Les grains de la carte : chaque pas relit le précédent en entier. Une relecture incomplète ne touche
    -- qu'une image sur plusieurs milliers : d'où huit exports, avec leur mise en place de 240 images.
    reset(); dbg.hdr(true)
    create("GpuParticleNode", "poussiere", { count = "20000" })
    create("CameraNode", "vue"); dbg.editor_camera(false); T.ready(9)
    local first, alike = nil, 0
    for n = 1, 8 do
        local pictures = export("grains" .. n, 160, 90, 41.5)
        first = first or pictures
        if #pictures[1] > 1000 and pictures[1] == first[1] and pictures[2] == first[2] then alike = alike + 1 end
        T.wait(n * 7 % 20 + 3)
    end
    T.equal("REL-215 huit exports de grains de la carte : les mêmes images", alike, 8)
    dbg.editor_camera(true)

    -- Ce qui avance tout seul repart du même point : une houle, une onde, la vidéo d'une bibliothèque. Une bibliothèque
    -- de textures ne compte pas pour des battements passés le saut jusqu'au départ.
    reset()
    create("SceneObjectNode", "tete", { mesh_file = "ogrehead.mesh" }); dbg.set("tete", "position.x", -60)
    create("SceneObjectNode", "boule", { mesh_file = "sphere.mesh" }); dbg.set("boule", "position.x", 60)
    create("PerlinFxNode", "houle"); dbg.set("houle", "displacement", 0.25); dbg.link("tete", "entity", "houle", "entity")
    create("WaveVertexShader", "ondulation"); dbg.set("ondulation", "amplitude", 20); dbg.link("boule", "entity", "ondulation", "entity")
    create("LightNode", "lampe"); dbg.set("lampe", "position.z", 150); T.ready(9)
    local calm = export("houle1"); T.wait(37)
    local again = export("houle2")
    T.check("REL-264 deux exports d'objets déformés : les mêmes images", #calm[1] > 1000 and calm[1] == again[1] and calm[2] == again[2] and calm[3] == again[3])
    T.check("REL-264 et ils bougent", calm[1] ~= calm[2] and calm[2] ~= calm[3])
    reset()
    create("VideoLibraryNode", "videos", { clips = "resources/pack/video/lava.ogg" })
    create("FullscreenOverlayNode", "ecran"); dbg.link("videos", "material_ready", "ecran", "material_source"); T.ready(9)
    dbg.set("videos", "play", 1); T.wait(20)
    local reel = export("videos1"); T.wait(37)
    local rerun = export("videos2")
    T.check("REL-265 deux exports d'une vidéo de bibliothèque : les mêmes images", #reel[1] > 1000 and reel[1] == rerun[1] and reel[2] == rerun[2] and reel[3] == rerun[3])
    T.check("REL-265 et la vidéo joue", reel[1] ~= reel[2] and reel[2] ~= reel[3])
    -- Certains programmes n'écrivent pas une image qui se répète : l'heure inscrite dans le fichier la compte.
    reset(); dbg.tempo(120)
    local film = T.tmp("trous.ogv")
    T.shell('"' .. dbg.ffmpeg() .. '" -y -v error -f lavfi -i color=red:s=64x48:r=25:d=3 -f lavfi -i color=blue:s=64x48:r=25:d=3 -f lavfi -i color=red:s=64x48:r=25:d=1 '
        .. '-filter_complex "[0][1][2]concat=n=3,mpdecimate=max=0" -fps_mode vfr -c:v libtheora -q:v 9 "' .. film .. '"')
    create("TheoraClipNode", "film", { filename = film, loop = "true" })
    create("FullscreenOverlayNode", "ecran"); dbg.link("film", "material_ready", "ecran", "material_source"); T.ready(9)
    for beat, red in pairs({ [3] = true, [9] = false, [14] = true }) do     -- 1,5 s, 4,5 s, puis 7 s : elle a recommencé
        dbg.replay(beat); T.frames(6)
        local color = dbg.image_stats().thumb
        T.check("REL-267 une vidéo sans ses images répétées montre la bonne image au battement " .. beat, (color[1] > color[3]) == red and math.abs(color[1] - color[3]) > 100, color[1] .. " et " .. color[3])
    end
    dbg.replay(); reset(); os.remove(film)
    create("TextureCycleNode", "diapos", { textures = "BumpyMetal.jpg;RustySteel.jpg;Chrome.jpg", mode = "bpm_synced", auto_advance_bpm = "0.045" }); T.ready(9)
    dbg.timeline_paused(true); dbg.seek(2); T.wait(4)   -- un pas au battement 22, avant la mise en place de l'export
    local before = dbg.get("diapos", "next_index")
    export("diapos", 160, 90, 40.5)
    T.equal("REL-266 le saut jusqu'au départ n'avance pas les textures", dbg.get("diapos", "next_index"), before)
    dbg.timeline_paused(false)

    -- Un faisceau dans la brume : un voile uni, sans trame.
    reset(); dbg.hdr(true)
    dbg.preset("cathedral_light"); T.ready(9); T.wait(20)
    local air = dbg.image_stats()
    T.check("REL-213 le faisceau se voit", air.busy > 0.05 and air.mean > 1, string.format("%.3f, clarté %.1f", air.busy, air.mean))
    T.check("REL-214 et ne montre pas de trame", air.grain < 0.7, string.format("%.3f", air.grain))
    reset()
end

-- ── Un projet d'avant garde son image, un shader reste sur son objet ─────────
local OLD = "lua/tests/data/v352/"

--- Image moyenne d'un ancien projet : six relevés pendant un export, donc à pas fixe. Le moment montré est le même quelle
--- que soit la vitesse du PC ; la 3.6.0 a été relevée de la même façon.
local function steady_image(name)
    dbg.replay(0)       -- à pas fixe dès l'ouverture : sur un PC lent, des images au tempo auraient déjà changé avant l'export
    dbg.load(OLD .. name .. ".bbfx-project"); T.wait(4)
    T.wait_until(function() return not dbg.waiting() end, 6000)
    dbg.export_part { target = dbg.user_folder("exports") .. "/avant_" .. os.time() .. "_" .. name, width = 320, height = 180, fps = 60, from = 0, to = 6 }
    local sum, taken = {}, 0
    while dbg.exporting() and taken < 6 do
        local n = dbg.export_frames()
        if n >= 80 and (n - 80) % 12 == 0 then
            for i, v in ipairs(dbg.image_stats().thumb) do sum[i] = (sum[i] or 0) + v / 6 end
            taken = taken + 1
        end
        T.wait(1)
    end
    dbg.export_stop(); T.wait(2)
    return { thumb = sum }, taken
end

local function old_projects()
    local seen = 0
    -- Écart admis : 0,5. Davantage là où la 3.6.0 tirait ses particules au hasard, et pour des images qui défilent, qu'un
    -- export fait maintenant repartir de la première. Une image vide est à plus de 40.
    local margins = { demo_audio_reactive = 4, demo_particle_garden = 6, demo_texture_set = 2.5 }
    for line in io.lines(OLD .. "images_360.csv") do
        local name, cells = line:match("^project ([^;]+);.*;([^;]*)$")
        local wanted = { thumb = {} }
        for v in cells:gmatch("[^,]+") do table.insert(wanted.thumb, tonumber(v)) end
        reset()
        local shown, taken = steady_image(name)
        local far = taken == 6 and gap(wanted, shown) or 999
        T.check("REL-220 " .. name .. " : la même image que dans la 3.6.0", far <= (margins[name] or 0.5), far)
        seen = seen + 1
    end
    T.equal("REL-221 les dix anciens projets", seen, 10)

    dbg.load(OLD .. "demo_vj_full.bbfx-project"); T.ready(10)
    T.equal("REL-222 la vague d'un ancien projet montre encore sa tête d'ogre", dbg.get_param("wave", "model"), "ogre_head")
    dbg.load(OLD .. "demo_particle_garden.bbfx-project"); T.ready(30)
    T.equal("REL-223 un débit à 0 n'y arrête rien", dbg.get_param("fire", "rate_zero"), "ignored")
    T.check("REL-224 ses flammes brûlent", dbg.particles("fire").count > 20, dbg.particles("fire").count)
    reset()
    create("ParticleNode", "grains"); create("WaveVertexShader", "vague")
    T.equal("REL-225 un nœud neuf a le sens nouveau", dbg.get_param("grains", "rate_zero") .. " " .. dbg.get_param("vague", "model"), "stops linked")
end

--- Les démos dont des particules sont conduites par le battement.
local function demo_particles()
    for demo, nodes in pairs({ demo_particle_garden = { fire = 40, galaxy = 40, snowfall = 40, magicdust = 40, neontrail = 30 },
                               demo_audio_reactive = { sparks = 40 }, demo_studio_base = { swarm = 15 }, demo_vj_full = { galaxy = 40 } }) do
        reset()
        dbg.open_demo(demo); T.wait(6); T.ready(150)
        for node, least in pairs(nodes) do
            local alive = dbg.particles(node)
            T.check("REL-230 " .. demo .. " : " .. node .. " lance ses particules", alive and alive.count >= least, alive and alive.count)
        end
        T.equal("REL-231 " .. demo .. " : aucune image absente", table.concat(dbg.blank_pictures(), " "), "")
    end
end

local function shader_stays()
    -- Tout ce que montrent les presets d'avant a une image.
    for _, name in ipairs({ "datamosh", "glitch_fx", "motion_trail", "pixel_sort", "cellular_life", "fbm_clouds", "fluid_dreams", "fluid_fire",
                            "hexagonal_grid", "julia_explorer", "moire_pattern", "waveform_display" }) do
        reset()
        dbg.preset(name); T.wait(6); T.ready(10)
        T.equal("REL-240 " .. name .. " : aucune image absente", table.concat(dbg.blank_pictures(), " "), "")
        -- Au même moment quelle que soit la vitesse du PC : une image qui vit passe aussi par des instants presque vides.
        -- « cellular_life » n'allume qu'un quart de ses cases, sur un cinquième de l'image.
        local alive, seen, least = 0, {}, name == "cellular_life" and 0.02 or 0.05
        dbg.replay(0)
        for i = 1, 8 do
            T.frames(5)
            local busy = dbg.image_stats().busy
            if busy > least then alive = alive + 1 end
            seen[i] = string.format("%.3f", busy)
        end
        dbg.replay()
        T.check("REL-241 " .. name .. " : une image vivante, la moitié du temps au moins", alive >= 4, table.concat(seen, " "))
    end

    reset()
    create("SceneObjectNode", "boule", { material = "Examples/Rockwall" })
    dbg.create_with_shader("effet", "passthrough.vert", "datamosh.frag"); T.wait(6)
    dbg.link("boule", "entity", "effet", "entity"); T.wait(6)
    local worn = dbg.object_material("boule")
    T.check("REL-242 l'objet porte le shader", worn:find("effet", 1, true) == 1, worn)
    local stone = dbg.image_stats()
    dbg.set_param("boule", "material", "WoodPallet"); T.ready(6)
    T.equal("REL-243 changer sa matière ne le retire pas", dbg.object_material("boule"), worn)
    local wood = dbg.image_stats()
    T.check("REL-244 et le shader lit la nouvelle image", gap(stone, wood) > 2, gap(stone, wood))
    create("TextureNode", "image", { texture = "WeirdEye.png" }); dbg.link("boule", "entity", "image", "entity"); T.ready(8)
    T.equal("REL-245 relier une image non plus", dbg.object_material("boule"), worn)
    T.check("REL-246 et le shader lit cette image", gap(wood, dbg.image_stats()) > 2, gap(wood, dbg.image_stats()))
    dbg.set_enabled("effet", false); T.wait(4)
    local below = dbg.object_material("boule")
    T.check("REL-247 éteint, il découvre l'image reliée", below:find("WeirdEye", 1, true) ~= nil, below)
    dbg.set_enabled("effet", true); T.wait(4)
    T.equal("REL-248 rallumé, il revient", dbg.object_material("boule"), worn)
    dbg.set_param("boule", "mesh_file", "cube.mesh"); T.ready(8)
    T.equal("REL-249 un autre modèle le garde", dbg.object_material("boule"), worn)

    dbg.create_with_shader("second", "passthrough.vert", "pixel_sort.frag"); T.wait(6)
    dbg.link("boule", "entity", "second", "entity"); T.wait(6)
    local two = dbg.object_material("boule")
    T.check("REL-250 le dernier shader relié l'emporte", two:find("second", 1, true) == 1, two)
    dbg.delete("second"); T.wait(6)
    T.equal("REL-251 retiré, l'autre reprend l'objet", dbg.object_material("boule"), worn)
    dbg.delete("effet"); T.wait(6)
    T.equal("REL-252 sans shader, l'objet montre son image", dbg.object_material("boule"), below)
    dbg.undo(); T.wait(6)
    T.check("REL-253 annuler le remet", dbg.object_material("boule"):find("effet", 1, true) == 1, dbg.object_material("boule"))

    -- Sans image, le shader part d'un blanc, jamais du damier de secours.
    reset()
    create("SceneObjectNode", "nue")
    dbg.create_with_shader("effet", "passthrough.vert", "motion_trail.frag"); T.wait(6)
    dbg.link("nue", "entity", "effet", "entity"); T.wait(6)
    T.equal("REL-254 un objet sans image n'affiche pas l'image de secours", table.concat(dbg.blank_pictures(), " "), "")
end

-- ── Démos lancées par un script ─────────────────────────────────────────────
local function script_demos()
    reset()
    dofile("lua/demos/demo_gamepad.lua"); T.wait(10); T.ready(4)
    dbg.gamepad_plug(true); T.wait(6)
    T.check("REL-255 la démo de manette attend un geste", math.abs(dbg.get("head", "rotation.y")) < 1, dbg.get("head", "rotation.y"))
    dbg.gamepad_move("leftStickX", 1); T.wait(6)
    T.check("REL-256 le stick tourne la tête", dbg.get("head", "rotation.y") > 100, dbg.get("head", "rotation.y"))
    dbg.gamepad_move("rightTrigger", 1); dbg.gamepad_move("buttonA", 1); T.wait(6)
    T.check("REL-257 la gâchette la déforme, le bouton A fait un éclair", dbg.get("perlin", "displacement") > 0.25
        and dbg.mesh_shown("head") ~= "ogrehead.mesh" and dbg.get("lamp", "power") > 3, dbg.mesh_shown("head"))
    for _, name in ipairs({ "leftStickX", "rightTrigger", "buttonA" }) do dbg.gamepad_move(name, 0) end
    T.wait(4); dbg.gamepad_plug(false); T.wait(6)

    for name, object in pairs({ demo_multi_output = "head", demo_projection_mapping = "torus" }) do
        reset()
        dofile("lua/demos/" .. name .. ".lua"); T.wait(10); T.ready(4)
        local first = dbg.get(object, "rotation.y"); T.wait(30)
        T.check("REL-258 " .. name .. " : l'objet bouge, déformé", dbg.get(object, "rotation.y") ~= first
            and dbg.mesh_shown(object) ~= "ogrehead.mesh" and dbg.mesh_shown(object) ~= "torus.mesh", dbg.mesh_shown(object))
    end
    reset()
end

return T.parts({
    { "horloge", clock },
    { "attache", carried },
    { "habits", dressed },
    { "projection", projected },
    { "mire", calibration },
    { "vue de zone", own_view },
    { "poignées", handles },
    { "vue étroite", narrow },
    { "performance", played },
    { "liens", wired },
    { "mélange", blended },
    { "banque", banked },
    { "spectre", spectrum },
    { "rythme", paced },
    { "images", shown_right },
    { "lampes", lamps },
    { "ombre propre", own_shade },
    { "presets à soi", own_presets },
    { "vague", waved },
    { "effets d'image", pictured },
    { "plugins liés", needing },
    { "gardé", kept },
    { "vitesses", carried_on },
    { "rejoué", replayed },
    { "Anciens projets, même image", old_projects },
    { "Particules des démos", demo_particles },
    { "Shader par-dessus la matière", shader_stays },
    { "Démos par script", script_demos },
})
