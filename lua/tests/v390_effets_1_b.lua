-- v390_effets_1_b.lua — défauts d'avant la 3.9 corrigés dans les effets : spectre, échos, traînées, déformations, shaders,
-- mélange d'images (FIX-3350 à FIX-3399).

local T = require "tests.harness"

local function reset() dbg.new(); T.wait(4); dbg.set("time", "bpm", 120); dbg.toast_clear() end
local function add(kind, name, values)
    dbg.create(kind, name); T.wait_until(function() return T.exists(name) end, 100)
    for key, value in pairs(values or {}) do dbg.set_param(name, key, value) end
    T.wait(2)
end
local function gap(a, b)
    local sum = 0
    for i = 1, #a do sum = sum + math.abs(a[i] - b[i]) end
    return sum / math.max(#a, 1)
end
local function shot() return dbg.image_stats().thumb end
--- Joue depuis le battement 8 à cette cadence, pendant ce nombre d'images.
local function play(rate, count) dbg.replay(8, rate); T.frames(count) end

-- ── Spectre ───────────────────────────────────────────────────────────────

--- La colonne de l'instant, du grave à l'aigu ou l'inverse : 64 valeurs.
local function newest()
    local all, out = dbg.texture_cells(dbg.get_param("spectre", "texture_out"), 64, 64), {}
    for y = 0, 63 do out[y + 1] = all[(y * 64 + 63) * 4 + 1] end
    return out
end
--- Écart entre une image et la bande régulière lue par `note`, dans le sens qui convient le mieux.
local function fits(shown, plain, note)
    local up, down = 0, 0
    for y = 0, 63 do
        local at = math.floor(note(y / 63) * 63 + 0.5)
        up = up + math.abs(shown[y + 1] - plain[at + 1])
        down = down + math.abs(shown[64 - y] - plain[64 - at])
    end
    return math.min(up, down) / 64
end
--- Colonnes déjà peintes, sur 64.
local function painted()
    local all, count = dbg.texture_cells(dbg.get_param("spectre", "texture_out"), 64, 1), 0
    for x = 0, 63 do if all[x * 4 + 1] > 0.02 then count = count + 1 end end
    return count
end

local function spectrum()
    reset()
    add("SpectrogramTextureNode", "spectre", { intensity_scale = "linear", frequency_scale = "linear" })
    play(60, 20); local plain = newest()
    dbg.set_param("spectre", "frequency_scale", "log"); play(60, 20)
    local wide = newest()
    dbg.set_param("spectre", "low_notes", "narrow"); play(60, 20)
    local narrow = newest()
    local function open(y) return (10 ^ y - 1) / 9 end
    local function tight(y) return math.log(1 + 9 * y, 10) end
    T.check("FIX-3350 en log, les graves prennent plus de hauteur", fits(wide, plain, open) < 0.5 * fits(wide, plain, tight), fits(wide, plain, open) .. " " .. fits(wide, plain, tight))
    T.check("FIX-3351 `narrow` garde le dessin d'avant la 3.9", fits(narrow, plain, tight) < 0.5 * fits(narrow, plain, open), fits(narrow, plain, tight) .. " " .. fits(narrow, plain, open))
    play(30, 30); local slow = painted()
    play(60, 60); local fast = painted()
    T.near("FIX-3352 une seconde de son a la même largeur à 30 et à 60 images par seconde", slow, fast, 2)
    play(60, 8)
    T.check("FIX-3353 un départ efface ce qui passait avant", painted() < fast - 4, painted() .. " " .. fast)
    dbg.replay()
end

-- ── Traînées et échos ─────────────────────────────────────────────────────

local function trails()
    for i, effect in ipairs {
        { name = "FeedbackZoom", values = { zoom = 0, rotation = 0, decay = 0.2 } },
        { name = "MotionTrailFB", values = { trail_decay = 0.3 } },
    } do
        reset()
        add("SceneObjectNode", "objet", { mesh_file = "ogrehead.mesh" }); add("LightNode", "lampe"); T.ready(8)
        add("PostProcessNode", "trace", { compositor = effect.name }); T.wait(4)
        for port, value in pairs(effect.values) do dbg.set("trace", port, value) end
        local function fading(rate)
            dbg.set("objet", "visible", 1); play(rate, rate // 2)
            dbg.set("objet", "visible", 0); T.frames(rate // 5)
            return shot()
        end
        local slow, fast = fading(30), fading(60)
        T.near("FIX-" .. 3353 + i .. " " .. effect.name .. " : même traînée à 30 et à 60 images par seconde", gap(slow, fast), 0, 1.5)
        dbg.replay(); T.wait(300)
        local rested = shot()
        dbg.set_enabled("trace", false); T.wait(4)
        T.near("FIX-" .. 3355 + i .. " " .. effect.name .. " : elle s'efface tout à fait", gap(rested, shot()), 0, 0.05)
    end
end

local function echoes()
    reset()
    add("GrayscaleNode", "image", { source_texture = "RustySteel.jpg" }); T.ready(6)
    add("TextureFeedbackNode", "echo", { decay = "0.9" })
    dbg.link("image", "texture_ready", "echo", "source_texture"); T.wait(6)
    for _, mode in ipairs { "additive", "screen", "max" } do
        dbg.set_param("echo", "blend_mode", mode)
        dbg.set("image", "intensity", mode == "additive" and 0.05 or 0.3)
        local function after(rate) play(rate, rate); return dbg.texture_cells(dbg.get_param("echo", "texture_out"), 8, 8) end
        local slow, fast = after(30), after(60)
        T.near("FIX-3358 écho en " .. mode .. " : même clarté à 30 et à 60 images par seconde", gap(slow, fast), 0, 0.012)
    end
    dbg.replay()
    reset()
    add("SpectrogramTextureNode", "spectre", { width = "1024", height = "128" }); add("TextureFeedbackNode", "echo")
    add("TextureBlendNode", "melange", { tex_a = "", tex_b = "" })
    dbg.link("spectre", "texture_ready", "echo", "source_texture")
    dbg.link("spectre", "texture_ready", "melange", "tex_a_source"); dbg.link("spectre", "texture_ready", "melange", "tex_b_source"); T.wait(8)
    local w, h = dbg.texture_size(dbg.get_param("echo", "texture_out"))
    T.near("FIX-3359 l'écho garde les proportions de son image", w / math.max(h, 1), 8, 0.05)
    w, h = dbg.texture_size(dbg.get_param("melange", "texture_out"))
    T.near("FIX-3376 le mélange aussi", w / math.max(h, 1), 8, 0.05)
end

-- ── Déformations ──────────────────────────────────────────────────────────

local function deformed(kind, name)
    reset()
    add("SceneObjectNode", "objet", { mesh_file = "ogrehead.mesh" }); add("LightNode", "lampe"); T.ready(8)
    add(kind, name); dbg.link("objet", "entity", name, "entity"); T.wait(6)
end
--- Écart à l'image d'un changement de réglage, et celui d'une image ordinaire.
local function change(name, port, value)
    dbg.replay(1000); T.frames(5)
    local a = shot(); T.frames(1)
    local b = shot(); dbg.set(name, port, value); T.frames(1)
    local c = shot(); dbg.replay()
    return gap(b, c), gap(a, b)
end

local function shapes()
    deformed("PerlinFxNode", "bruit")
    dbg.set_enabled("objet", true); dbg.set("bruit", "density", 0); T.wait(4)
    local flat = shot(); dbg.set("objet", "visible", 0); T.wait(4)
    T.check("FIX-3360 largeur des bosses à 0 : l'objet reste à l'image", gap(flat, shot()) > 0.5, gap(flat, shot()))
    deformed("PerlinFxNode", "bruit")
    local jump, usual = change("bruit", "timeDensity", 1.70)
    T.check("FIX-3361 Perlin change de vitesse sans saut", jump < 3 * usual + 0.3, jump .. " " .. usual)
    local function noise(kind) dbg.set_param("bruit", "noise", kind); play(60, 10); return shot() end
    dbg.set("bruit", "displacement", 0.6); dbg.set("bruit", "density", 30)
    T.check("FIX-3374 le bruit d'avant reste au choix", gap(noise("smooth"), noise("creased")) > 0.05)
    -- Caché puis remontré, il a la même allure que s'il était resté visible.
    play(60, 60); local kept = shot()
    play(60, 10); dbg.set("objet", "visible", 0); T.frames(40); dbg.set("objet", "visible", 1); T.frames(10)
    T.near("FIX-3375 le temps passe aussi pour un objet caché", gap(kept, shot()), 0, 0.3)
    dbg.replay()

    deformed("WaveVertexShader", "vague")
    jump, usual = change("vague", "speed", 3.03)
    T.check("FIX-3362 la vague change de vitesse sans saut", jump < 3 * usual + 0.3, jump .. " " .. usual)
    -- Sous le bord de l'image, seule la crête y monte.
    dbg.set("vague", "amplitude", 0); dbg.set("objet", "visible", 0); T.wait(4)
    local empty = shot(); dbg.set("objet", "visible", 1)
    local y = 0
    repeat y = y - 10; dbg.set("objet", "position.y", y); T.wait(3) until gap(empty, shot()) < 0.01 or y < -1000
    dbg.set("vague", "frequency", 0); dbg.set("vague", "amplitude", 60)
    T.check("FIX-3368 un objet déformé qui entre dans l'image s'y voit", T.wait_until(function() return gap(empty, shot()) > 0.2 end, 300))
end

-- ── Shaders ───────────────────────────────────────────────────────────────

local function shaders()
    reset()
    add("SceneObjectNode", "objet", { mesh_file = "ogrehead.mesh" }); add("LightNode", "lampe"); T.ready(8)
    dbg.create_with_shader("fumee", "passthrough.vert", "fbm_warp.frag"); T.wait_until(function() return T.exists("fumee") end)
    dbg.link("objet", "entity", "fumee", "entity"); T.wait(6)
    local jump, usual = change("fumee", "speed", 1.52)
    T.check("FIX-3363 un shader change de vitesse sans saut", jump < 3 * usual + 0.3, jump .. " " .. usual)
    T.check("FIX-3377 la valeur donnée au shader n'est pas un réglage", not dbg.has_input("fumee", "time_speed"))

    local folder = T.tmp("shaders"):gsub("\\", "/"); T.make_folder(folder)
    local function write(name, text) local f = assert(io.open(folder .. "/" .. name, "wb")); f:write("#version 330 core\n" .. text); f:close() end
    write("essai_place.vert", "uniform mat4 worldViewProj;\nuniform vec3 offset;\nin vec4 vertex;\nvoid main() { gl_Position = worldViewProj * (vertex + vec4(offset * 0.01, 0.0)); }\n")
    write("essai_place.frag", "uniform vec3 offset;\nuniform float enabled;\nout vec4 fragColor;\nvoid main() { fragColor = vec4(offset, 1.0); }\n")
    write("essai_oeil.frag", "uniform vec3 cameraPosition;\nout vec4 fragColor;\nvoid main() { fragColor = vec4(abs(cameraPosition) * 0.003, 1.0); }\n")
    dbg.resource_folder(folder)
    dbg.set_enabled("fumee", false)
    dbg.create_with_shader("place", "essai_place.vert", "essai_place.frag"); T.wait_until(function() return T.exists("place") end)
    dbg.link("objet", "entity", "place", "entity"); T.wait(4)
    local before = shot(); dbg.set("place", "offset.y", 1); T.wait(4)
    T.check("FIX-3364 un réglage à trois valeurs, écrit dans les deux programmes, arrive", gap(before, shot()) > 0.5, gap(before, shot()))
    T.check("FIX-3365 un réglage nommé `enabled` n'éteint pas le nœud", dbg.get("place", "enabled") == 1)
    T.check("FIX-3366 et le nœud le dit", dbg.node_error("place"):find("enabled", 1, true) ~= nil, dbg.node_error("place"))
    dbg.set_enabled("place", false); T.wait(4)
    local dark = shot(); dbg.set("objet", "visible", 0); T.wait(4); local empty = shot(); dbg.set("objet", "visible", 1)
    dbg.create_with_shader("oeil", "passthrough.vert", "essai_oeil.frag"); T.wait_until(function() return T.exists("oeil") end)
    dbg.link("objet", "entity", "oeil", "entity"); T.wait(6)
    T.check("FIX-3367 un shader sait où est la caméra", gap(empty, shot()) > 0.5 and gap(dark, shot()) > 0.2, gap(empty, shot()))
end

-- ── Images ────────────────────────────────────────────────────────────────

local function pictures()
    reset()
    add("GrayscaleNode", "gris", { source_texture = "nulle_part.png" }); T.wait(6)
    T.check("FIX-3369 une image introuvable est nommée", dbg.node_error("gris"):find("nulle_part.png", 1, true) ~= nil, dbg.node_error("gris"))
    dbg.set_param("gris", "source_texture", "RustySteel.jpg")
    T.check("FIX-3378 une autre image efface l'erreur", T.wait_until(function() return dbg.node_error("gris") == "" and dbg.get("gris", "texture_ready") == 1 end, 200))

    add("TextureBlendNode", "melange", { tex_a = "RustySteel.jpg", tex_b = "RustySteel.jpg", mask = "gradient.png" }); T.ready(6)
    local function mix() return dbg.texture_cells(dbg.get_param("melange", "texture_out"), 8, 8) end
    local alone = mix()
    add("SpectrogramTextureNode", "spectre"); dbg.link("spectre", "texture_ready", "melange", "tex_a_source"); T.wait(6)
    local linked = mix()
    dbg.set_enabled("spectre", false); T.wait(6)
    T.check("FIX-3370 une source éteinte rend la couche à son réglage", gap(alone, linked) > 0.02 and gap(alone, mix()) < 0.01, gap(alone, linked) .. " " .. gap(alone, mix()))
    dbg.set_param("melange", "tex_b", "nulle_part.png"); T.wait(6)
    T.equal("FIX-3372 `material_ready` tombe quand une image manque", dbg.get("melange", "material_ready"), 0)
    dbg.set_param("melange", "tex_b", "RustySteel.jpg"); T.wait(6)
    T.check("FIX-3371 revenir à l'image d'avant efface l'erreur", dbg.node_error("melange") == "" and dbg.get("melange", "material_ready") == 1, dbg.node_error("melange"))
end

local function scripted()
    reset()
    add("SceneObjectNode", "objet", { mesh_file = "ogrehead.mesh" }); add("LightNode", "lampe"); T.ready(8)
    bbfx.compositor.enable("ASCII"); T.wait(6); local fresh = shot(); bbfx.compositor.disable("ASCII")
    add("PostProcessNode", "texte", { compositor = "ASCII" }); dbg.set("texte", "char_size", 32); dbg.set("texte", "brightness", 0.1); T.wait(6)
    dbg.delete("texte"); T.wait(6)
    bbfx.compositor.enable("ASCII"); T.wait(6)
    T.near("FIX-3373 un effet allumé par un script a ses propres réglages", gap(fresh, shot()), 0, 0.1)
    bbfx.compositor.disable("ASCII")
end

--- Une image posée sur l'objet d'office se raccorde derrière lui, déformé ou non.
local function seam()
    --- Blanche, avec une bande noire loin du raccord si `banded`.
    local function sheet(name, banded)
        local path, row = T.tmp(name .. ".bmp"), {}
        for x = 0, 63 do row[x + 1] = string.rep(banded and x > 22 and x < 41 and "\0" or "\255", 3) end
        local pixels = table.concat(row):rep(64)
        local f = assert(io.open(path, "wb"))
        f:write("BM" .. string.pack("<I4I2I2I4I4i4i4I2I2I4I4i4i4I4I4", 54 + #pixels, 0, 0, 54, 40, 64, 64, 1, 24, 0, #pixels, 0, 0, 0, 0) .. pixels)
        f:close()
        return bbfx.images.load(path).getTextureName()
    end
    local plain, banded = sheet("raccord_blanc"), sheet("raccord_bande", true)
    reset()
    add("LightNode", "lampe"); add("SceneObjectNode", "objet"); add("TextureNode", "image", { texture = plain })
    dbg.link("objet", "entity", "image", "entity"); T.ready(10)
    --- Plus grand écart d'une case entre l'image à bande et l'image blanche, l'objet tourné de `turn` degrés.
    local function most(turn)
        dbg.set("objet", "rotation.y", turn)
        dbg.set_param("image", "texture", plain); T.ready(10); local white = shot()
        dbg.set_param("image", "texture", banded); T.ready(10); local seen, most = shot(), 0
        for i = 1, #seen do most = math.max(most, math.abs(seen[i] - white[i])) end
        return most
    end
    local one, other = most(90), most(-90)
    T.check("FIX-3380 la bande se voit d'un côté", math.max(one, other) > 40, one .. " et " .. other)
    T.check("FIX-3381 et rien n'est rejoué au raccord", math.min(one, other) < 3, one .. " et " .. other)
    local behind = one < other and 90 or -90
    add("PerlinFxNode", "perlin"); dbg.link("objet", "entity", "perlin", "entity"); dbg.set("perlin", "displacement", 0); T.ready(10)
    T.check("FIX-3382 déformé non plus", most(behind) < 3, most(behind))
    T.equal("FIX-3383 sans erreur", dbg.node_error("perlin") or "", "")
end

return T.parts({
    { "Spectre", spectrum },
    { "Traînées", trails },
    { "Échos", echoes },
    { "Déformations", shapes },
    { "Shaders", shaders },
    { "Images", pictures },
    { "Raccord", seam },
    { "Effets d'un script", scripted },
})
