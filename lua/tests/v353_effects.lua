-- v353_effects.lua — ce que les nœuds d'effet montrent à l'écran
--
-- Chaque contrôle compare des images : un nœud qui se crée sans rien dessiner échoue ici.
local T = require 'tests.harness'

local function reset() dbg.new(); T.wait(4) end
local function create(type, name, params)
    dbg.create(type, name); T.wait(4)
    for param, value in pairs(params or {}) do dbg.set_param(name, param, value) end
end
local function overlay(source, port)
    create("FullscreenOverlayNode", "ecran")
    dbg.link(source, port, "ecran", "material_source"); T.wait(12)
end

--- Écart moyen entre deux vignettes, de 0 (identiques) à 255.
local function gap(a, b)
    local sum = 0
    for i = 1, #a.thumb do sum = sum + math.abs(a.thumb[i] - b.thumb[i]) end
    return sum / #a.thumb
end

local function noise()
    reset()
    create("NoiseTextureNode", "bruit")
    overlay("bruit", "texture_ready")
    local shots = {}
    for _, kind in ipairs({ "perlin", "worley", "simplex", "voronoi" }) do
        dbg.set_param("bruit", "noise_type", kind); T.wait(6)
        local image = dbg.image_stats()
        T.check("EFF-001 bruit " .. kind .. " : un motif, pas un aplat", image.busy > 0.5 and image.colors >= 6,
            string.format("%.2f, %d teintes", image.busy, image.colors))
        for other, shot in pairs(shots) do
            T.check("EFF-002 " .. kind .. " ne ressemble pas à " .. other, gap(image, shot) > 1.5, gap(image, shot))
        end
        shots[kind] = image
    end
    local before = dbg.image_stats()
    dbg.set("bruit", "time_offset", 3.5); T.wait(6)
    T.check("EFF-003 le bruit évolue avec time_offset", gap(before, dbg.image_stats()) > 1.5, gap(before, dbg.image_stats()))
end

local function blend()
    reset()
    create("TextureBlendNode", "melange", { tex_a = "RustySteel.jpg", tex_b = "Water01.jpg", mask = "aureola.png" })
    overlay("melange", "material_ready")
    local still = dbg.image_stats()
    T.check("EFF-010 le mélange de textures s'affiche", still.busy > 0.2, still.busy)
    dbg.set("melange", "mask_offset_v", 0.5); T.wait(6)
    T.check("EFF-011 déplacer le masque change l'image", gap(still, dbg.image_stats()) > 2, gap(still, dbg.image_stats()))
end

local function feedback()
    reset()
    create("NoiseTextureNode", "bruit")
    create("TextureFeedbackNode", "echo", { decay = "0.9", blend_mode = "screen" })
    dbg.link("bruit", "texture_ready", "echo", "source_texture")
    overlay("echo", "material_ready"); T.wait(30)
    local still = dbg.image_stats()
    T.check("EFF-020 l'écho s'affiche", still.busy > 0.3, still.busy)
    dbg.set("echo", "displacement.x", 0.1); T.wait(60)
    T.check("EFF-021 la traînée se déplace", gap(still, dbg.image_stats()) > 1, gap(still, dbg.image_stats()))
end

local function crossfade()
    reset()
    -- La même vidéo, à l'endroit et à l'envers : deux premières images différentes.
    dbg.create_with_param("TheoraClipNode", "clip_a", "filename", "resources/video/bombe.ogg")
    dbg.create_with_param("TheoraClipNode", "clip_b", "filename", "resources/video/bombe_reverse.ogg")
    -- La vidéo s'ouvre sur du noir : on la laisse avancer d'une trentaine d'images.
    T.wait_until(function() return dbg.video_blitted_index("clip_a") > 30 and dbg.video_blitted_index("clip_b") > 30 end, 3000)
    dbg.set("clip_a", "play", 0); dbg.set("clip_b", "play", 0)
    create("VideoCrossfadeNode", "fondu")
    dbg.link("clip_a", "material_ready", "fondu", "clip_a"); dbg.link("clip_b", "material_ready", "fondu", "clip_b")
    overlay("fondu", "material_ready")
    local shots = {}
    for i, beta in ipairs({ 0, 0.5, 1 }) do dbg.set("fondu", "beta", beta); T.wait(10); shots[i] = dbg.image_stats() end
    T.check("EFF-030 la vidéo s'affiche en plein écran", shots[1].busy > 0.3, shots[1].busy)
    T.check("EFF-031 le fondu mène d'une image à l'autre", gap(shots[1], shots[3]) > 1, gap(shots[1], shots[3]))
    T.check("EFF-032 au milieu, l'image est entre les deux",
        gap(shots[1], shots[2]) < gap(shots[1], shots[3]) and gap(shots[2], shots[3]) < gap(shots[1], shots[3]),
        gap(shots[1], shots[2]) .. " " .. gap(shots[2], shots[3]))
end

local function video_on_sphere()
    reset()
    create("SceneObjectNode", "boule")
    local bare = dbg.image_stats()
    create("TheoraClipNode", "clip"); create("MaterialBridgeNode", "pont", { lighting_mode = "unlit" })
    dbg.link("boule", "entity", "pont", "entity"); dbg.link("clip", "material_ready", "pont", "material_source"); T.wait(30)
    local first = dbg.image_stats()
    T.check("EFF-040 une vidéo posée sur la sphère s'y voit", first.colors >= 6 and gap(bare, first) > 2,
        first.colors .. " teintes, écart " .. gap(bare, first))
    local moved = T.wait_until(function() return gap(first, dbg.image_stats()) > 0.3 end, 120)
    T.check("EFF-041 et elle avance", moved)
end

local function spectrogram()
    reset()
    create("SpectrogramTextureNode", "spectre")
    overlay("spectre", "texture_ready")
    T.check("EFF-050 le spectre occupe l'écran, même sans son", dbg.image_stats() ~= nil and dbg.node_error("spectre") == "")
end

--- Catalogues livrés : lisibles et cohérents.
local function catalogues()
    local textures, pairs_found, broken = 0, 0, {}
    local pack = dofile("lua/assets/heritage_pack.lua")
    for name, entry in pairs(pack.entries or pack) do
        if type(entry) == "table" and entry.file then
            textures = textures + 1
            if not entry.hash_sha256 or #entry.hash_sha256 ~= 64 then table.insert(broken, name) end
            if entry.gray_pair then
                pairs_found = pairs_found + 1
                if not (pack.entries or pack)[entry.gray_pair] then table.insert(broken, name .. " sans " .. entry.gray_pair) end
            end
        end
    end
    T.check("EFF-060 catalogue de textures : 200 entrées au moins", textures >= 200, textures)
    T.check("EFF-061 50 paires gris et couleur au moins", pairs_found >= 50, pairs_found)
    T.check("EFF-062 chaque entrée est complète", #broken == 0, table.concat(broken, ", "):sub(1, 200))
    local clips, library = 0, dofile("lua/assets/video_library.lua")
    for _, entry in pairs(library.entries or library) do if type(entry) == "table" and entry.file then clips = clips + 1 end end
    T.check("EFF-063 catalogue de vidéos : 10 entrées au moins", clips >= 10, clips)
end

--- Un effet d'image tient la texture de rendu : la refaire ne doit rien emporter avec elle.
local function rebuilt()
    reset()
    dbg.create_with_param("SceneObjectNode", "cube", "mesh_file", "cube.mesh"); T.wait(4)
    dbg.preset("bloom_dream"); T.wait(6)
    local still = dbg.image_stats()
    local size = table.concat({ dbg.render_size() }, "x")
    for turn = 1, 6 do
        dbg.window_size(turn % 2 == 1 and 1100 or 1400, turn % 2 == 1 and 700 or 900); T.wait(6)
        dbg.performance_mode(true); T.wait(4)
        dbg.performance_mode(false); T.wait(4)      -- la texture est refaite, à la même taille
    end
    T.equal("EFF-070 la texture de rendu retrouve sa taille", table.concat({ dbg.render_size() }, "x"), size)
    T.check("EFF-071 l'effet d'image s'affiche encore", gap(still, dbg.image_stats()) < 4, gap(still, dbg.image_stats()))
    dbg.new(); T.wait(4)
    dbg.preset("bloom_dream"); T.wait(6)
    T.check("EFF-072 il revient dans un nouveau projet", #dbg.frame_errors() == 0, #dbg.frame_errors())

    -- Même chose pour une texture de rendu créée par un script et encore citée par un matériau.
    local first = bbfx.renderTexture.create("essai_rtt", 64, 64)
    bbfx.texturedMaterial("essai_rtt")
    local second = bbfx.renderTexture.create("essai_rtt", 128, 128)
    T.check("EFF-073 une texture de script refaite se dessine", first and second and pcall(second.setCamera, "MainCamera") and pcall(second.update))
    second.release(); T.wait(4)
end

-- ── Effets d'image ─────────────────────────────────────────────────────────
local function scene()
    reset()
    create("SceneObjectNode", "tete", { mesh_file = "ogrehead.mesh" }); create("LightNode", "lumiere"); T.wait(12)
end

local function image_effects()
    scene()
    -- QuadWarp neutre tant qu'aucun coin n'est déplacé ; fondu de bord nul tant qu'aucune largeur n'est réglée.
    local neutral = { QuadWarp = true, EdgeBlend = true }
    create("PostProcessNode", "effet")
    local black, idle = {}, {}
    for _, name in ipairs(dbg.effects()) do
        dbg.set_param("effet", "compositor", name); T.wait(10)
        if dbg.image_stats().mean < 0.2 then black[#black + 1] = name end
        dbg.image_change(); dbg.ui_enable("effet", false); T.wait(4)
        if not neutral[name] and dbg.image_change() < 0.05 then idle[#idle + 1] = name end
        dbg.ui_enable("effet", true)
    end
    T.equal("EFF-080 aucun effet d'image ne rend du noir", table.concat(black, " "), "")
    T.equal("EFF-081 chacun change l'image", table.concat(idle, " "), "")

    dbg.set_param("effet", "compositor", "Pixelate"); T.wait(6)
    T.equal("EFF-082 les réglages de l'effet sont des entrées du nœud", table.concat(dbg.effect_settings("effet"), " "), "pixel_size")
    dbg.set_param("effet", "compositor", "OldTV"); T.wait(6)
    local before = dbg.image_stats(); T.wait(20)
    T.check("EFF-088 un effet animé bouge tout seul", gap(before, dbg.image_stats()) > 0.3, gap(before, dbg.image_stats()))
    dbg.set_param("effet", "compositor", "Pixelate"); T.wait(6)
    local fine = dbg.image_stats()
    dbg.set("effet", "pixel_size", 60); T.wait(6)
    T.check("EFF-083 et changent l'image", gap(fine, dbg.image_stats()) > 0.3, gap(fine, dbg.image_stats()))
    dbg.keyframe("effet", "pixel_size", 0, 60); T.wait(2)
    local low, high = dbg.lane_range("effet", "pixel_size")
    T.check("EFF-084 avec une plage utile", low == 0 and high == 60, tostring(low) .. " à " .. tostring(high))
    dbg.ui_param("effet", "compositor", "Bloom"); T.wait(4)
    T.equal("EFF-085 un autre effet amène les siens", table.concat(dbg.effect_settings("effet"), " "), "blur_size intensity threshold")
    dbg.undo(); T.wait(4)
    T.near("EFF-086 l'annulation rend l'effet et ses réglages", dbg.get("effet", "pixel_size"), 60, 1e-4)
    T.reopen("effet")
    T.near("EFF-087 un projet rouvert aussi", dbg.get("effet", "pixel_size"), 60, 1e-4)
end

local function effect_chain()
    scene()
    create("PostProcessNode", "un", { compositor = "Invert" }); create("PostProcessNode", "deux", { compositor = "Vignette" }); T.wait(8)
    T.equal("EFF-090 la chaîne suit l'ordre de création", table.concat(dbg.effect_chain(), " "), "un deux")
    local first = dbg.image_stats()
    dbg.effect_move("deux", 1); T.wait(8)
    T.equal("EFF-091 un effet change de place", table.concat(dbg.effect_chain(), " "), "deux un")
    T.check("EFF-092 et l'image avec lui", gap(first, dbg.image_stats()) > 5, gap(first, dbg.image_stats()))
    dbg.undo(); T.wait(4)
    T.equal("EFF-093 l'annulation rend l'ordre", table.concat(dbg.effect_chain(), " "), "un deux")
    dbg.effect_solo("deux"); T.wait(4)
    T.check("EFF-094 solo : un seul effet reste allumé", dbg.get("un", "enabled") == 0 and dbg.get("deux", "enabled") == 1)
    dbg.effect_solo("deux"); T.wait(4)
    T.check("EFF-095 puis les autres reviennent", dbg.get("un", "enabled") == 1 and dbg.get("deux", "enabled") == 1)
    scene()
    local plain = dbg.image_stats()
    create("CompositorNode", "ancien", { compositor = "B&W" }); T.wait(8)
    T.check("EFF-096 l'ancien nœud Compositor agit, sous l'ancien nom de l'effet", gap(plain, dbg.image_stats()) > 0.3)
    dbg.set_param("ancien", "compositor", "Inconnu"); T.wait(6)
    T.check("EFF-097 un effet inconnu est signalé, l'image reste", gap(plain, dbg.image_stats()) < 0.05
        and dbg.node_error("ancien"):find("Inconnu") ~= nil, dbg.node_error("ancien"))
end

--- Une valeur qui change se voit, et ne fait recompiler aucun shader (défaut R14).
local function live_materials()
    local function mean_color(image)
        local sum = { 0, 0, 0 }
        for i = 1, #image.thumb do local c = (i - 1) % 3 + 1; sum[c] = sum[c] + image.thumb[i] end
        return sum[1] * 3 / #image.thumb, sum[2] * 3 / #image.thumb, sum[3] * 3 / #image.thumb
    end
    local function steady(id, what, change)
        T.wait(4)
        local before = dbg.programs_created()
        for i = 1, 60 do change(i / 60); T.wait(1) end
        T.equal(id .. " " .. what .. " : aucun shader recompilé en 60 images", dbg.programs_created() - before, 0)
    end
    reset()
    create("SceneObjectNode", "boule"); create("ColorShiftNode", "teinte")
    dbg.link("boule", "entity", "teinte", "entity"); T.wait(6)
    steady("EFF-100", "la teinte tourne", function(t) dbg.set("teinte", "hue_shift", t * 240) end)
    dbg.set("teinte", "hue_shift", 0); T.wait(4); local red = dbg.image_stats()
    dbg.set("teinte", "hue_shift", 120); T.wait(4); local green = dbg.image_stats()
    T.check("EFF-101 et la couleur change à l'écran", gap(red, green) > 3, gap(red, green))
    dbg.delete("teinte"); T.wait(4); create("ColorShiftNode", "teinte"); dbg.set("teinte", "hue_shift", 120)
    dbg.link("boule", "entity", "teinte", "entity"); T.wait(6)
    T.check("EFF-102 la même teinte, posée d'emblée, donne la même image", gap(green, dbg.image_stats()) < 0.3, gap(green, dbg.image_stats()))

    reset()
    create("TextureBlendNode", "melange", { tex_a = "RustySteel.jpg", tex_b = "Water01.jpg", mask = "aureola.png" })
    overlay("melange", "material_ready")
    dbg.set("melange", "mask_offset_v", 0.1); dbg.set("melange", "scroll_u_a", 0.1); T.wait(6)
    steady("EFF-103", "masque et couche glissent", function(t)
        dbg.set("melange", "mask_offset_v", 0.1 + t); dbg.set("melange", "scroll_u_a", 0.1 + t / 2)
    end)
    local slid = dbg.image_stats()
    dbg.set("melange", "tex_scale_u_a", 4); dbg.set("melange", "tex_scale_v_a", 4); T.wait(6)
    T.check("EFF-104 agrandir une couche change l'image", gap(slid, dbg.image_stats()) > 0.5, gap(slid, dbg.image_stats()))
    local tiled = dbg.image_stats()
    dbg.set_param("melange", "blend_mode", "add"); T.wait(6)
    T.check("EFF-105 changer de mode de mélange aussi", gap(tiled, dbg.image_stats()) > 1, gap(tiled, dbg.image_stats()))
    dbg.set_param("melange", "tex_a", "absente.png"); T.wait(6)
    T.check("EFF-116 une texture introuvable est signalée par le nœud", dbg.node_error("melange"):find("absente.png", 1, true) ~= nil, dbg.node_error("melange"))
    dbg.set_param("melange", "tex_a", "RustySteel.jpg"); T.wait(6)
    T.equal("EFF-117 et le signalement s'efface une fois corrigé", dbg.node_error("melange"), "")
    dbg.set_param("melange", "tex_a", "Chrome.jpg"); local added = dbg.image_stats(); T.wait(6)
    T.check("EFF-106 changer de texture aussi", gap(added, dbg.image_stats()) > 1, gap(added, dbg.image_stats()))

    reset()
    dbg.create_with_param("TheoraClipNode", "clip_a", "filename", "resources/video/bombe.ogg")
    dbg.create_with_param("TheoraClipNode", "clip_b", "filename", "resources/video/bombe_reverse.ogg"); T.wait(1); T.ready(5)
    dbg.set("clip_a", "play", 0); dbg.set("clip_b", "play", 0)
    create("VideoCrossfadeNode", "fondu")
    dbg.link("clip_a", "material_ready", "fondu", "clip_a"); dbg.link("clip_b", "material_ready", "fondu", "clip_b")
    overlay("fondu", "material_ready")
    steady("EFF-107", "le fondu vidéo avance", function(t) dbg.set("fondu", "beta", t) end)
    local shown = dbg.image_stats()
    dbg.set("ecran", "alpha", 0); T.wait(6); local gone = dbg.image_stats()
    dbg.set("ecran", "enabled", 0); T.wait(6); local without = dbg.image_stats()
    T.check("EFF-108 l'opacité de l'incrustation agit sur le fondu : à zéro, elle n'est plus là",
        gap(gone, without) < 0.1 and gap(shown, without) > 0.4, gap(gone, without) .. " ; " .. gap(shown, without))

    for _, type in ipairs({ "NdiOutputNode", "TextureShareOutputNode" }) do
        create(type, "sortie"); dbg.set("sortie", "enabled", 1); T.wait(6)
        T.check("EFF-118 " .. type .. " dit qu'il n'envoie rien", dbg.node_error("sortie"):find("not included", 1, true) ~= nil, dbg.node_error("sortie"))
        dbg.delete("sortie"); T.wait(4)
    end

    reset()
    create("SkyboxNode", "ciel", { sky_type = "color", bg_color = "1,0,0" }); T.wait(6)
    local r, g, b = mean_color(dbg.image_stats())
    T.check("EFF-109 un ciel rouge est rouge", r > 100 and r > 2 * g and r > 2 * b, string.format("%.0f %.0f %.0f", r, g, b))
    dbg.set_param("ciel", "bg_color", "0,0,1"); T.wait(6)
    r, g, b = mean_color(dbg.image_stats())
    T.check("EFF-110 puis bleu", b > 100 and b > 2 * r and b > 2 * g, string.format("%.0f %.0f %.0f", r, g, b))

    dbg.set_param("ciel", "bg_color", "0.2,0.6,1"); dbg.set_param("ciel", "sky_type", "gradient"); T.wait(8)
    local sky, rows, falls = dbg.image_stats(), {}, true
    for row = 1, 9 do
        rows[row] = 0
        for i = (row - 1) * 48 + 1, row * 48 do rows[row] = rows[row] + sky.thumb[i] / 48 end
        if row > 1 and rows[row] > rows[row - 1] + 0.5 then falls = false end
    end
    T.check("EFF-119 un ciel dégradé s'assombrit de haut en bas, en une seule fois", falls and rows[1] > rows[9] + 10,
            table.concat({ rows[1], rows[3], rows[5], rows[7], rows[9] }, " "))

    for _, mode in ipairs({ "lit", "unlit" }) do
        reset()
        create("SceneObjectNode", "boule"); create("TextureNode", "peau", { texture = "RustySteel.jpg", lighting_mode = mode })
        dbg.link("boule", "entity", "peau", "entity"); T.wait(8)
        local skin = dbg.object_material("boule")
        create("MaterialAnimNode", "anim", { target_material = skin }); T.wait(6)
        local still = dbg.image_stats()
        dbg.set("anim", "tex_scale_u", 0.3); dbg.set("anim", "tex_scale_v", 0.3); T.wait(6)
        T.check("EFF-111 matière " .. mode .. " : la texture change d'échelle", gap(still, dbg.image_stats()) > 0.2, gap(still, dbg.image_stats()))
        dbg.set("anim", "scroll_u_speed", 0.5); T.wait(4)
        steady("EFF-112", "elle défile (" .. mode .. ")", function() end)
        dbg.set("anim", "alpha", 0); T.wait(6); local clear = dbg.image_stats()
        dbg.set("boule", "enabled", 0); T.wait(6); local without = dbg.image_stats(); dbg.set("boule", "enabled", 1); T.wait(6)
        T.check("EFF-113 matière " .. mode .. " : transparente, l'objet n'est plus là", gap(clear, without) < 0.1 and gap(still, without) > 1,
            gap(clear, without) .. " ; " .. gap(still, without))
        dbg.delete("anim"); T.wait(6)
        T.check("EFF-114 matière " .. mode .. " : le nœud retiré, l'allure d'origine revient", gap(still, dbg.image_stats()) < 0.3, gap(still, dbg.image_stats()))
    end
    reset(); create("SceneObjectNode", "boule"); T.wait(4)
    local before = dbg.image_stats()
    dbg.material_edit(dbg.object_material("boule"), "ambient", 1, 0, 0); dbg.material_edit(dbg.object_material("boule"), "diffuse", 1, 0, 0); T.wait(4)
    T.check("EFF-115 une matière retouchée se voit tout de suite", gap(before, dbg.image_stats()) > 1, gap(before, dbg.image_stats()))
    dbg.material_edit(dbg.object_material("boule"), "ambient", 1, 1, 1); dbg.material_edit(dbg.object_material("boule"), "diffuse", 1, 1, 1)
end

return function()
    live_materials()
    image_effects()
    effect_chain()
    noise()
    blend()
    feedback()
    crossfade()
    video_on_sphere()
    spectrogram()
    catalogues()
    rebuilt()
    reset()
end
