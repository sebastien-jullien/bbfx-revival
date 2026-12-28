-- v353_tempo.lua — un seul tempo, juste (EPIC-250)

local T = require "tests.harness"
local time = bbfx.RootTimeNode.instance()

--- Le tempo est le même partout : nœud de temps, sortie du nœud, bbfx.tempo et projet.
local function everywhere(id, bpm)
    T.near(id .. " : nœud de temps", time:getBPM(), bpm, 0.01)
    T.near(id .. " : bbfx.tempo", bbfx.tempo.getBPM(), bpm, 0.01)
    T.near(id .. " : projet", tonumber(dbg.state_json("/timeline/bpm")), bpm, 0.01)
end

return function()
    dbg.new(); T.wait(4)

    time:setBPM(90)
    T.wait(100)
    everywhere("TMP-001 90 depuis Lua, cent images plus tard", 90)

    -- ── Changer de tempo en lecture (OBJ-353-421) ────────────────────────
    local jump, back = 0, false
    for _, bpm in ipairs({ 120, 60, 180 }) do
        time:setBPM(bpm)
        for _ = 1, 20 do
            local beat, total = dbg.get("time", "beat"), dbg.get("time", "total")
            T.wait(1)
            local step, seconds = dbg.get("time", "beat") - beat, dbg.get("time", "total") - total
            jump = math.max(jump, math.abs(step - seconds * bpm / 60))
            back = back or step <= 0
        end
    end
    T.check("TMP-010 120 → 60 → 180 : le battement avance sans saut", jump < 1e-3 and not back, jump)

    -- ── Sept façons de changer le tempo (OBJ-353-422) ────────────────────
    -- La septième, la saisie dans la timeline, est l'essai d'interface U-222.
    dbg.set("time", "bpm", 101); T.wait(2)
    everywhere("TMP-020 port bpm (inspecteur, liens)", 101)
    bbfx.tempo.setManualBPM(102); T.wait(2)
    everywhere("TMP-021 bbfx.tempo", 102)
    dbg.press("+"); T.wait(3)
    everywhere("TMP-022 touche +", 103)
    dbg.create("OscInputNode", "osc"); T.wait(3)
    bbfx.osc.send("127.0.0.1:9000", "/bbfx/bpm", 104.0)
    T.wait_until(function() return time:getBPM() == 104 end, 300)
    everywhere("TMP-023 message /bbfx/bpm", 104)
    dbg.open_template("techno"); T.wait(10)
    everywhere("TMP-024 modèle de projet", 135)
    local path = T.tmp("tempo_unique.bbfx-project")
    dbg.new(); T.wait(4); time:setBPM(77); T.wait(1); dbg.save(path); time:setBPM(140)
    dbg.load(path); T.wait(6)
    everywhere("TMP-025 projet ouvert", 77)
    os.remove(path)

    -- ── Une image qui bloque (OBJ-353-424) ───────────────────────────────
    time:setBPM(120); T.wait(2)
    -- Le battement d'une image date de son début : il est compris entre la fin de l'image d'avant et maintenant.
    local function sample()
        local before = dbg.steady()
        T.wait(1)
        return dbg.get("time", "beat"), before, dbg.steady()
    end
    local beat, before, clock = sample()
    while dbg.steady() - clock < 2 do end
    T.wait(1)
    T.check("TMP-030 le pas donné aux animations reste à 0,1 s au plus", dbg.get("time", "dt") <= 0.1001, dbg.get("time", "dt"))
    T.wait(2)
    local last, from, to = sample()
    local least, most = (from - clock) * 2, (to - before) * 2
    T.check("TMP-031 le battement suit le chronomètre", last - beat >= least - 0.05 and last - beat <= most + 0.05,
            string.format("%.3f battements, entre %.3f et %.3f au chronomètre", last - beat, least, most))
end
