-- v361_rate.lua — la cadence, contrôlée à chaque recette : avec des sorties ouvertes, dans chaque show, dans chaque démo.
-- À passer seule, en Release. BBFX_RATE : fichier où noter les mesures.

local T = require "tests.harness"

local notes = os.getenv("BBFX_RATE") and assert(io.open(os.getenv("BBFX_RATE"), "w"))
local function note(text)
    print("  MESURE " .. text)
    if notes then notes:write(text, "\n") notes:flush() end
end

--- Images par seconde et milieu des durées, sur `frames` images.
local function pace(frames)
    dbg.perf_clear()
    local from = dbg.steady()
    T.wait(frames)
    local seconds = dbg.steady() - from
    return frames / seconds, dbg.perf_report()
end

local parts = {
    { "Une sortie de plus ne ralentit pas les autres", function()
        dbg.new() T.wait(20)
        dbg.create("SceneObjectNode", "objet") T.wait(30)
        local rates, opened = {}, {}
        for count = 0, 2 do
            if count > 0 then opened[count] = dbg.output_add(1280, 720) end
            T.wait(60)
            local rate, report = pace(300)
            rates[count] = rate
            note(string.format("%d sortie(s) : %.1f images/s, calcul %.2f ms, carte %.2f ms", count, rate, report.cpu.median, report.gpu.median))
        end
        T.timed("CAD-001 une sortie", rates[1] >= rates[0] * 0.9, string.format("%.1f contre %.1f images/s", rates[1], rates[0]))
        T.timed("CAD-002 deux sorties", rates[2] >= rates[0] * 0.9, string.format("%.1f contre %.1f images/s", rates[2], rates[0]))
        for _, id in pairs(opened) do dbg.output_remove(id) end
        T.wait(10)
    end },
}

-- Un pas de grains remis à part à la carte coupe l'image en deux : 2,3 à 4,1 ms de carte au lieu de 1,5. La plus
-- courte de huit mesures est jugée : elle ne dépend pas des autres programmes.
parts[#parts + 1] = { "Des grains en direct", function()
    dbg.new() T.wait(20)
    dbg.setting("adaptiveScale", 0)
    dbg.create("GpuParticleNode", "poussiere", { count = "20000" }) T.wait(60)
    local whole = {}
    for i = 1, 8 do
        local _, report = pace(120)
        whole[i] = report.gpu.median
    end
    table.sort(whole)
    note(string.format("20 000 grains : carte de %.2f à %.2f ms", whole[1], whole[8]))
    T.timed("CAD-021 des grains en direct : l'image part à la carte d'un seul tenant", whole[1] <= 2, string.format("%.2f ms", whole[1]))
end }

-- Le temps de calcul, pas l'intervalle : il dépend de BBFx, pas des autres programmes du PC.
for rank, key in ipairs({ "ignition", "cathedrale", "neon", "xray", "nuee", "organique", "regie", "facade", "lumiere" }) do
    parts[#parts + 1] = { "Show " .. key, function()
        dbg.new() T.wait(10)
        dbg.setting("adaptiveScale", 0)
        dbg.gallery_play("show", key)
        T.wait_until(function() local m = dbg.music_info() return m.path ~= "" and m.playing and m.seconds > 0.05 end, 3000)
        local cpu, gpu = 0, 0
        for _, bar in ipairs({ 8, 24, 40, 56 }) do
            dbg.seek(bar * 4) T.wait(60)
            local _, report = pace(180)
            cpu, gpu = math.max(cpu, report.cpu.median), math.max(gpu, report.gpu.median)
        end
        note(string.format("%s : calcul %.2f ms, carte %.2f ms au plus fort", key, cpu, gpu))
        T.timed(string.format("CAD-%03d %s tient en 16 ms", 10 + rank, key), math.max(cpu, gpu) <= 16, string.format("%.2f et %.2f ms", cpu, gpu))
    end }
end

-- Les scènes de vrais panneaux de la 3.9 (OBJ-390-501), jouées depuis la galerie.
for rank, key in ipairs({ "amber_columns", "backlit_diamonds", "dancer_on_light", "lit_path", "strip_arcs", "trio_in_haze" }) do
    parts[#parts + 1] = { "Scène " .. key, function()
        dbg.new() T.wait(10)
        dbg.setting("adaptiveScale", 0)
        dbg.gallery_play("scene", key)
        T.wait_until(function() return #dbg.light.patch().lines > 0 and not dbg.gallery_state().opening end, 3000) T.ready(120)
        local _, report = pace(180)
        note(string.format("%s : calcul %.2f ms, carte %.2f ms", key, report.cpu.median, report.gpu.median))
        T.timed(string.format("CAD-%03d %s tient en 16 ms", 60 + rank, key), math.max(report.cpu.median, report.gpu.median) <= 16, string.format("%.2f et %.2f ms", report.cpu.median, report.gpu.median))
        dbg.gallery_escape() T.wait(3)
    end }
end

-- Les dix démos de File > Technical Examples, jugées comme les shows (OBJ-362-301).
for rank, key in ipairs({ "demo_studio_base", "demo_mesh_morph", "demo_particle_garden", "demo_texture_set", "demo_video_wall",
                          "demo_audio_reactive", "demo_shader_lab", "demo_vj_full", "demo_projection_mapping", "demo_anim_joystick" }) do
    parts[#parts + 1] = { "Démo " .. key, function()
        dbg.new() T.wait(10)
        dbg.setting("adaptiveScale", 0)
        dbg.open_demo(key) T.wait(12)
        T.wait_until(function() return not dbg.waiting() end, 6000)
        T.wait(60)
        local cpu, gpu = 0, 0
        for _ = 1, 3 do
            local _, report = pace(180)
            cpu, gpu = math.max(cpu, report.cpu.median), math.max(gpu, report.gpu.median)
            T.wait(60)
        end
        note(string.format("%s : calcul %.2f ms, carte %.2f ms au plus fort", key, cpu, gpu))
        T.timed(string.format("CAD-%03d %s tient en 16 ms", 30 + rank, key), math.max(cpu, gpu) <= 16, string.format("%.2f et %.2f ms", cpu, gpu))
    end }
end

-- L'assistant pendant un spectacle (OBJ-370-407) : la même partie, sans lui puis pendant une réponse qui regarde tout.
parts[#parts + 1] = { "Un show pendant une réponse", function()
    dbg.new() T.wait(10)
    dbg.setting("adaptiveScale", 0)
    dbg.gallery_play("show", "ignition")
    T.wait_until(function() local m = dbg.music_info() return m.path ~= "" and m.playing and m.seconds > 0.05 end, 3000)
    local function measured() dbg.seek(96) T.wait(60) return pace(240) end
    local alone, quiet = measured()
    local steps = {}
    for i = 1, 40 do
        steps[#steps + 1] = { tool = ({ "state", "nodes", "picture", "performance" })[i % 4 + 1], args = {} }
        steps[#steps + 1] = { say = "Une phrase de plus, avec un [lien](panel:Inspector).\n\n" }
        steps[#steps + 1] = { wait = 4 }
    end
    dbg.assistant.play(steps)
    dbg.seek(96) T.wait(50)
    dbg.assistant.ask("Regarde tout") T.wait(10)
    local talking, busy = pace(240)
    T.check("CAD-040 la réponse durait encore", dbg.assistant.state().answering or #dbg.assistant.state().heard >= 40, #dbg.assistant.state().heard)
    dbg.assistant.stop()
    note(string.format("Ignition : %.1f images/s sans l'assistant, %.1f pendant une réponse ; calcul %.2f et %.2f ms", alone, talking, quiet.cpu.median, busy.cpu.median))
    T.timed("CAD-040 même cadence pendant une réponse", talking >= alone * 0.95, string.format("%.1f contre %.1f images/s", talking, alone))
end }

-- Une photo demandée par l'assistant (OBJ-370-303) : la plus longue attente entre deux images, sans photo puis avec dix.
-- La meilleure de trois mesures est jugée : elle ne dépend pas des autres programmes.
parts[#parts + 1] = { "Des photos en plein show", function()
    dbg.new() T.wait(10)
    dbg.setting("adaptiveScale", 0)
    dbg.gallery_play("show", "ignition")
    T.wait_until(function() local m = dbg.music_info() return m.path ~= "" and m.playing and m.seconds > 0.05 end, 3000)
    dbg.assistant.settings { other_programs = true } T.wait(3)
    local function longest(act)
        local best = math.huge
        for _ = 1, 3 do
            dbg.seek(96) T.wait(90)
            local worst, last = 0, dbg.steady()
            for i = 1, 200 do
                if act and i % 20 == 0 then act() end
                T.wait(1)
                local now = dbg.steady()
                worst, last = math.max(worst, now - last), now
            end
            best = math.min(best, worst * 1000)
        end
        return best
    end
    local alone, taken, asked = longest(), 0, {}
    local shooting = longest(function() asked[#asked + 1] = dbg.tool("picture", {}) end)
    T.wait(30)
    for _, id in ipairs(asked) do local reply = dbg.tool_reply(id) if reply and reply.ok then taken = taken + 1 end end
    dbg.assistant.settings { other_programs = false }
    note(string.format("plus longue attente : %.1f ms sans photo, %.1f avec dix ; %d photos rendues", alone, shooting, taken))
    T.check("CAD-042 chaque photo est rendue", taken == #asked, taken)
    T.timed("CAD-042 une photo ne fait perdre aucune image", shooting <= math.max(alone * 1.5, 25), string.format("%.1f contre %.1f ms", shooting, alone))
end }

parts[#parts + 1] = { "Lire un grand graphe", function()
    dbg.new() T.wait(20)
    for i = 1, 200 do dbg.create("LFONode", "onde" .. i) end
    T.wait_until(function() return T.exists("onde200") end, 1200) T.wait(30)
    dbg.assistant.settings { other_programs = true } T.wait(3)
    local best = math.huge
    for _ = 1, 10 do
        local from = dbg.steady()
        local id = dbg.tool("nodes", {})
        local took = (dbg.steady() - from) * 1000
        if dbg.tool_reply(id) then best = math.min(best, took) end
        T.wait(5)
    end
    dbg.assistant.settings { other_programs = false }
    note(string.format("liste de 200 nœuds : %.2f ms", best))
    T.timed("CAD-041 lire 200 nœuds prend moins de 2 ms", best < 2, string.format("%.2f ms", best))
    T.clear()
end }

return T.parts(parts)
