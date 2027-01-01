-- v390_effets_1_a.lua — défauts d'avant la 3.9 corrigés dans les déformations, la teinte, les traînées et la conversion des
-- vidéos (FIX-3300 à FIX-3349).

local T = require "tests.harness"

local FFMPEG = dbg.ffmpeg()
local function reset() dbg.new(); T.wait(4); dbg.toast_clear() end
local function add(kind, name, params, ports)
    dbg.create(kind, name); T.wait_until(function() return T.exists(name) end, 100)
    for key, value in pairs(params or {}) do dbg.set_param(name, key, value) end
    for port, value in pairs(ports or {}) do dbg.set(name, port, value) end
    T.wait(2); T.ready(2)
end
local function gap(a, b)
    local sum = 0
    for i = 1, #a.thumb do sum = sum + math.abs(a.thumb[i] - b.thumb[i]) end
    return sum / #a.thumb
end
local function see(frames) T.wait(frames or 6); T.ready(2); return dbg.image_stats() end
local function shown(name) return (dbg.mesh_shown(name)) end
local function wear(object, effect) dbg.link(object, "entity", effect, "entity"); T.wait(6); T.ready(2) end
local function free(object, effect) dbg.unlink(object, "entity", effect, "entity"); T.wait(6) end
--- `picture` montre la même chose que `model` : l'écart est petit à côté de ce que l'objet change à l'image.
local function same(id, picture, model, empty)
    local apart, whole = gap(picture, model), gap(model, empty)
    return T.check(id, whole > 0.3 and apart < 0.25 * whole, "écart " .. apart .. ", l'objet compte pour " .. whole)
end
local function open(path) dbg.load(path); T.wait(6); T.ready(4) end
--- Une scène éclairée et un objet ; rend l'image sans lui, puis avec lui.
local function stage(mesh)
    reset()
    add("LightNode", "lampe")
    local empty = see()
    add("SceneObjectNode", "objet", { mesh_file = mesh or "torus.mesh" })
    return empty, see()
end

-- ── Déformations ──────────────────────────────────────────────────────────

local KINDS = { "PerlinFxNode", "WaveVertexShader", "DeformNode" }

local function missing()
    for i, kind in ipairs(KINDS) do
        stage()
        add(kind, "effet"); wear("objet", "effet")
        local path = T.tmp("absent.bbfx-project")
        dbg.save(path)
        for n = 0, 4 do
            if dbg.json_get(path, "/graph/nodes/" .. n .. "/id") == '"objet"' then dbg.json_set(path, "/graph/nodes/" .. n .. "/params/mesh_file", '"absent.mesh"') end
        end
        reset(); open(path)
        T.check("FIX-330" .. i - 1 .. " " .. kind .. " : le projet s'ouvre sans le modèle", T.exists("objet") and T.exists("effet")
            and table.concat(dbg.load_problems(), "\n"):find("absent.mesh", 1, true) ~= nil, table.concat(dbg.load_problems(), " ; "))
        os.remove(path)
    end
end

local function imported()
    local empty = stage()
    local file = T.tmp("bloc.obj")
    local f = assert(io.open(file, "w"))
    f:write("v -1 -1 1\nv 1 -1 1\nv 1 1 1\nv -1 1 1\nv -1 -1 -1\nv 1 -1 -1\nv 1 1 -1\nv -1 1 -1\n"
        .. "f 1 2 3 4\nf 6 5 8 7\nf 5 1 4 8\nf 2 6 7 3\nf 4 3 7 8\nf 5 6 2 1\n")
    f:close()
    dbg.set_param("objet", "mesh_file", file)
    T.wait_until(function() return shown("objet"):find("imported", 1, true) ~= nil end, 600)
    local name, bare = shown("objet"), see(10)
    add("PerlinFxNode", "perlin", {}, { displacement = 0 }); wear("objet", "perlin")
    same("FIX-3303 un modèle importé se déforme sans disparaître", see(), bare, empty)
    T.check("FIX-3317 par une copie de lui", shown("objet") ~= name and dbg.node_error("perlin") == "", shown("objet") .. " " .. dbg.node_error("perlin"))
    T.reopen("importe"); T.ready(4)
    same("FIX-3318 et dans le projet rouvert", see(), bare, empty)
    reset(); os.remove(file)
end

local function off()
    local empty, bare = stage()
    add("PerlinFxNode", "perlin", {}, { displacement = 0.6 })
    dbg.set_enabled("perlin", false); T.wait(2); wear("objet", "perlin")
    same("FIX-3304 relier une déformation éteinte laisse l'objet", see(), bare, empty)
    T.reopen("eteinte")
    same("FIX-3305 le projet rouvert aussi", see(), bare, empty)
    dbg.set_enabled("perlin", true); T.wait(20)
    T.check("FIX-3319 allumée, elle déforme", shown("objet") ~= "torus.mesh" and gap(see(), bare) > 0.05, shown("objet"))
    dbg.set_enabled("perlin", false)
    same("FIX-3306 éteinte, l'objet reprend sa forme", see(), bare, empty)
    dbg.set("objet", "position.x", 60)
    T.check("FIX-3307 et bouge de nouveau", gap(see(), bare) > 0.2, gap(see(), bare))
end

--- La forme reçue par `mesh_source` est celle qui se déforme.
local function received()
    stage("geosphere4500.mesh")
    add("SceneObjectNode", "modele", { mesh_file = "torus.mesh" })
    local _, points = dbg.mesh_shown("modele")
    dbg.delete("modele"); T.wait(4)
    dbg.set_param("objet", "mesh_file", "torus.mesh"); T.wait(6); T.ready(4)
    add("PerlinFxNode", "perlin"); wear("objet", "perlin")
    T.equal("FIX-3308 la copie a la forme montrée", (select(2, dbg.mesh_shown("objet"))), points)
end

local function two()
    local empty, bare = stage("sphere.mesh")
    add("WaveVertexShader", "vague", {}, { amplitude = 40, frequency = 0.05, speed = 0 }); wear("objet", "vague")
    local waved = see(10)
    free("objet", "vague")
    add("PerlinFxNode", "perlin", {}, { displacement = 0 }); wear("objet", "perlin")
    local still = see()
    wear("objet", "vague")
    same("FIX-3309 deux déformations : la dernière reliée", see(10), waved, empty)
    dbg.set_enabled("vague", false)
    same("FIX-3310 éteinte, l'autre prend la suite", see(), still, empty)
    dbg.set_enabled("perlin", false)
    same("FIX-3311 les deux éteintes, l'objet", see(), bare, empty)
    dbg.set_enabled("perlin", true); dbg.set_enabled("vague", true); T.wait(6)
    dbg.ui_delete("perlin"); T.wait(6); dbg.undo(); T.wait(10)
    same("FIX-3312 annuler le retrait de la première garde l'ordre", see(10), waved, empty)
end

local function stranger()
    local _, bare = stage()
    add("PerlinFxNode", "perlin"); wear("lampe", "perlin")
    T.check("FIX-3313 une lampe reliée ne fait rien apparaître", gap(see(), bare) < 0.1, gap(see(), bare))
    T.equal("FIX-3314 et le nœud dit pourquoi", dbg.node_error("perlin"), dbg.tr("Only a 3D object can be deformed"))
    free("lampe", "perlin")
    T.equal("FIX-3320 déliée, il n'a plus rien à dire", dbg.node_error("perlin"), "")
end

local function walking()
    for i, kind in ipairs({ "PerlinFxNode", "DeformNode" }) do
        local empty = stage("ninja.mesh")
        add("AnimationStateNode", "marche"); wear("objet", "marche"); T.wait(20)
        add(kind, "effet", {}, kind == "PerlinFxNode" and { displacement = 0 } or { amount = 0, sound = 0, hits = 0 }); wear("objet", "effet")
        dbg.image_change(); T.wait(20)
        T.check("FIX-331" .. 4 + i .. " " .. kind .. " : un personnage déformé marche encore", dbg.image_change() > 0.02)
        dbg.set("marche", "speed", 0); T.wait(6)
        local worn = see()
        dbg.set_enabled("effet", false)
        same("FIX-332" .. i .. " " .. kind .. " : dans la même pose que sans elle", worn, see(), empty)
    end
end

-- ── Teinte ────────────────────────────────────────────────────────────────

local function red(stats) local r, others = 0, 0; for i = 1, #stats.thumb, 3 do r = r + stats.thumb[i]; others = others + stats.thumb[i + 1] + stats.thumb[i + 2] end; return r - others / 2 end

local function tinted()
    local empty, bare = stage("ninja.mesh")
    add("ColorShiftNode", "teinte", {}, { hue_shift = 0 }); wear("objet", "teinte")
    T.check("FIX-3323 l'objet est teinté", red(see()) > red(bare) + 20, red(see()) .. " " .. red(bare))
    dbg.set_enabled("teinte", false)
    same("FIX-3324 éteinte, chaque partie retrouve sa couleur", see(), bare, empty)
end

local function apart()
    stage("sphere.mesh")
    dbg.set_param("objet", "material", "Matter/Gold"); dbg.set("objet", "position.x", -60)
    add("SceneObjectNode", "voisin", { mesh_file = "sphere.mesh", material = "Matter/Gold" }, { ["position.x"] = 60 })
    local bare = see(10)
    --- Écart sur une moitié de l'image : colonnes de 0 à 15.
    local function half(a, b, from)
        local sum = 0
        for row = 0, 8 do for column = from, from + 6 do for c = 1, 3 do local i = (row * 16 + column) * 3 + c; sum = sum + math.abs(a.thumb[i] - b.thumb[i]) end end end
        return sum / (9 * 7 * 3)
    end
    add("ColorShiftNode", "teinte", {}, { hue_shift = 240 }); wear("objet", "teinte")
    local one = see(10)
    local left, right = half(one, bare, 0), half(one, bare, 9)
    T.check("FIX-3325 seul l'objet relié change", math.max(left, right) > 1 and math.min(left, right) < 0.25 * math.max(left, right), left .. " " .. right)
    wear("voisin", "teinte")
    local both = see(10)
    T.check("FIX-3326 relié à son tour, l'autre aussi", math.min(half(both, bare, 0), half(both, bare, 9)) > 1)
    free("voisin", "teinte")
    T.check("FIX-3327 délié, il reprend sa couleur", gap(see(10), one) < 0.2, gap(see(), one))
    free("objet", "teinte")
    T.check("FIX-3328 et le premier aussi", gap(see(10), bare) < 0.2, gap(see(), bare))
    dbg.set_param("teinte", "scope", "every_object"); wear("objet", "teinte")
    local all = see(10)
    T.check("FIX-3329 comme avant la 3.9 : toute la matière", math.min(half(all, bare, 0), half(all, bare, 9)) > 1)
end

--- Un projet d'avant garde l'image qu'il avait.
local function older()
    stage()
    add("ColorShiftNode", "teinte")
    local path = T.tmp("ancien.bbfx-project")
    dbg.save(path); dbg.json_set(path, "/version", '"3.8.0"')
    reset(); open(path)
    T.equal("FIX-3330 un projet de la 3.8 teinte toute la matière", dbg.get_param("teinte", "scope"), "every_object")
    os.remove(path)
end

--- La matière réécrite par son nœud garde la teinte, et sa vraie couleur est rendue.
local function rewritten()
    local empty = stage("sphere.mesh")
    add("NoiseTextureNode", "bruit"); dbg.link("bruit", "texture_ready", "objet", "material_source"); T.wait(10)
    dbg.set("objet", "screen", 1); local lit = see(10)
    add("ColorShiftNode", "teinte", {}, { hue_shift = 0 }); wear("objet", "teinte")
    T.check("FIX-3331 un écran se teinte", red(see()) > red(lit) + 20, red(see()) .. " " .. red(lit))
    dbg.set("objet", "screen", 0); T.wait(6)
    T.check("FIX-3332 et garde sa teinte quand sa matière change", red(see()) > red(lit) + 20, red(see()) .. " " .. red(lit))
    dbg.set("objet", "screen", 1); T.wait(6); dbg.set_enabled("teinte", false)
    same("FIX-3333 éteinte, il reprend son image", see(), lit, empty)
end

-- ── Traînées ──────────────────────────────────────────────────────────────

--- Un effet rallumé ne ressort pas l'image d'il y a une minute.
local function trails()
    for i, other in ipairs({ false, true }) do
        for j, effect in ipairs({ "MotionTrail", "FeedbackZoom" }) do
            stage("sphere.mesh")
            local before = see(20)
            if other then add("PostProcessNode", "voisin", { compositor = "Vignette" }) end
            add("PostProcessNode", "trace", { compositor = effect }); T.wait(20)
            dbg.set_enabled("trace", false)
            dbg.set("objet", "position.x", 70)
            local moved = see(30)
            dbg.set_enabled("trace", true); T.wait(2)
            local again, worst = dbg.image_stats(), 0
            -- L'effet rallumé peut déjà agir sur l'image d'à présent : on ne regarde que là où l'objet était et n'est plus.
            local around = {}
            for k = 1, #moved.thumb do around[k] = moved.thumb[k] end
            table.sort(around)
            local empty = around[#around // 2]
            for k = 1, #moved.thumb do
                if math.abs(before.thumb[k] - empty) > 20 and math.abs(moved.thumb[k] - empty) < 2 then worst = math.max(worst, math.abs(again.thumb[k] - moved.thumb[k])) end
            end
            T.check("FIX-33" .. 32 + i * 2 + j - 1 .. " " .. effect .. (other and ", un autre effet allumé" or "") .. " : rien de l'ancienne image", worst < 4, worst)
        end
    end
end

-- ── Conversion des vidéos ─────────────────────────────────────────────────

--- Largeur, hauteur et images par seconde, lues dans l'en-tête du fichier.
local function header(path)
    local f = assert(io.open(path, "rb")); local head = f:read(4096); f:close()
    local at = assert(head:find("\128theora", 1, true), "en-tête Theora absent") + 14
    local function number(from, bytes) local n = 0; for i = 0, bytes - 1 do n = n * 256 + head:byte(at + from + i) end return n end
    return number(0, 3), number(3, 3), number(8, 4) / number(12, 4)
end

local function bring(path)
    local before = {}
    for _, v in ipairs(dbg.videos()) do before[v] = true end
    dbg.video_import(path); T.wait(5)
    T.wait_until(function() return not dbg.video_busy() end, 60000); T.wait(5)
    for _, v in ipairs(dbg.videos()) do if not before[v] then return v end end
end

local function converted()
    if FFMPEG == "" then return T.check("FIX-3338 sans ffmpeg, partie passée", true) end
    local wide = T.tmp("large.mpg")
    os.remove(wide)
    T.shell(string.format('"%s" -y -v error -f lavfi -i "testsrc=s=720x576:r=25" -t 1 -vf setsar=64/45 -c:v mpeg2video "%s"', FFMPEG, wide))
    local made = bring(wide)
    local width, height = 0, 0
    if made then width, height = header(made); os.remove(made) end
    T.equal("FIX-3338 des points plus larges que hauts gardent leurs proportions", width .. "x" .. height, "1024x576")
    os.remove(wide)
    local uneven = bring("lua/tests/data/v390/irregulier.webm")
    local rate = 0
    if uneven then _, _, rate = header(uneven); os.remove(uneven) end
    T.check("FIX-3339 une capture de navigateur ne passe pas soixante images par seconde", rate > 0 and rate <= 60, rate)
end

return T.parts({
    { "Modèle absent", missing },
    { "Modèle importé", imported },
    { "Déformation éteinte", off },
    { "Forme montrée", received },
    { "Deux déformations", two },
    { "Autre chose qu'un objet", stranger },
    { "Personnage", walking },
    { "Teinte", tinted },
    { "Même matière", apart },
    { "Projet d'avant", older },
    { "Matière réécrite", rewritten },
    { "Traînées", trails },
    { "Vidéos", converted },
})
