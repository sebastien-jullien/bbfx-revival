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
for rank, key in ipairs({ "ignition", "cathedrale", "neon", "xray", "nuee", "organique", "regie", "facade" }) do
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

-- Les dix démos de File > Technical Examples, jugées comme les shows (OBJ-362-301).
for rank, key in ipairs({ "demo_studio_base", "demo_mesh_morph", "demo_particle_garden", "demo_texture_set", "demo_video_wall",
                          "demo_audio_reactive", "demo_shader_lab", "demo_vj_full", "demo_projection_mapping", "demo_anim_joystick" }) do
    parts[#parts + 1] = { "Démo " .. key, function()
        dbg.new() T.wait(10)
        dbg.setting("adaptiveScale", 0)
        dbg.open_demo(key) T.wait(12)
        T.wait_until(function() return not dbg.waiting() end, 1200)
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

return T.parts(parts)
