-- v353_audio.lua — nœuds audio : durée de vie, noms, liens (OBJ-353-120 à 124)
local T = require 'tests.harness'

return function()
    T.clear()

    -- ── Un détecteur seul amène sa chaîne, visible (OBJ-353-123) ─────────
    dbg.create("BeatDetectorNode", "bd"); T.wait(3)
    T.check("AUD-001 le détecteur porte le nom demandé", dbg.node_type("bd") == "BeatDetectorNode")
    T.check("AUD-002 l'analyseur manquant est créé", dbg.node_type("bd_analyzer") == "AudioAnalyzerNode", table.concat(T.nodes(), ", "))
    T.check("AUD-003 la capture manquante est créée", dbg.node_type("bd_analyzer_capture") == "AudioCaptureNode", table.concat(T.nodes(), ", "))
    T.equal("AUD-004 analyseur relié au détecteur", T.link_count("bd_analyzer", "audio", "bd", "audio"), 1)
    T.equal("AUD-005 capture reliée à l'analyseur", T.link_count("bd_analyzer_capture", "audio", "bd_analyzer", "audio"), 1)
    dbg.undo(); T.wait(3)
    T.equal("AUD-006 annuler retire toute la chaîne", #T.nodes(), 0)
    dbg.redo(); T.wait(3)
    T.equal("AUD-007 rétablir la ramène", #T.nodes(), 3)
    T.graph_is_sound("AUD-008 graphe cohérent")
    T.clear()

    -- ── Chaîne du manuel : capture → analyseur → détecteur (OBJ-353-122) ─
    dbg.create("AudioCaptureNode", "mic"); T.wait(2)
    dbg.create("AudioAnalyzerNode", "ana"); T.wait(2)
    dbg.create("BeatDetectorNode", "beat"); T.wait(2)
    T.equal("AUD-010 trois nœuds, aux noms demandés", table.concat(T.nodes(), ","), "ana,beat,mic")
    T.equal("AUD-011 l'analyseur prend la capture en place", T.link_count("mic", "audio", "ana", "audio"), 1)
    T.equal("AUD-012 le détecteur prend l'analyseur en place", T.link_count("ana", "audio", "beat", "audio"), 1)
    T.check("AUD-013 relier à la main reste possible", dbg.link("mic", "audio", "ana", "audio"))
    T.equal("AUD-014 un lien déjà posé n'est pas doublé", T.link_count("mic", "audio", "ana", "audio"), 1)

    -- ── Supprimer la source pendant que les autres tournent (OBJ-353-120) ─
    T.wait(30)
    dbg.ui_delete("mic"); T.wait(30)
    T.equal("AUD-020 sans capture, le niveau retombe à zéro", dbg.get("ana", "rms"), 0)
    dbg.ui_delete("ana"); T.wait(30)
    T.check("AUD-021 le détecteur survit à la perte de l'analyseur", T.exists("beat"))
    dbg.undo(); T.wait(2); dbg.undo(); T.wait(30)
    T.equal("AUD-022 annuler les deux suppressions ramène la chaîne exacte", table.concat(T.nodes(), ","), "ana,beat,mic")
    T.equal("AUD-023 avec ses liens", T.link_count("mic", "audio", "ana", "audio") + T.link_count("ana", "audio", "beat", "audio"), 2)
    T.clear()

    -- ── Création et suppression répétées (OBJ-353-121) ───────────────────
    for _ = 1, 20 do
        dbg.create("BeatDetectorNode", "bd"); T.wait(3)
        dbg.clear(); T.wait(3)
    end
    T.equal("AUD-030 vingt chaînes créées puis retirées", #T.nodes(), 0)
    T.graph_is_sound("AUD-031 graphe cohérent")

    -- ── Un vrai signal, avant et après une réouverture (OBJ-353-120) ─────
    local function level(node)
        local top = 0
        for _ = 1, 40 do
            dbg.audio_feed(0.8, 440); T.wait(1)
            top = math.max(top, dbg.get(node, "rms"))
        end
        return top
    end
    for pass = 1, 3 do
        dbg.new(); T.wait(4)
        dbg.create("BeatDetectorNode", "bd"); T.wait(5)
        T.near("AUD-035 ouverture " .. pass .. " : l'analyseur entend le son", level("bd_analyzer"), 0.8 / math.sqrt(2), 0.1)
        T.check("AUD-036 et rend son spectre", dbg.get("bd_analyzer", "peak") > 0.5, dbg.get("bd_analyzer", "peak"))
    end
    dbg.create("AudioCaptureNode", "mic2"); dbg.create("AudioAnalyzerNode", "ana2"); T.wait(4)
    for _, l in ipairs(dbg.graph_links()) do
        local from = l:match("^(.-)%.audio %-> ana2%.audio$")
        if from and from ~= "mic2" then dbg.unlink(from, "audio", "ana2", "audio") end
    end
    dbg.link("mic2", "audio", "ana2", "audio"); T.wait(2)
    T.check("AUD-037 deux nœuds de capture entendent le même micro", level("ana2") > 0.4 and level("bd_analyzer") > 0.4,
        level("ana2") .. " et " .. level("bd_analyzer"))
    T.clear()

    -- ── Projet audio ouvert vingt fois ───────────────────────────────────
    local reference
    for i = 1, 20 do
        dbg.load("lua/demos/projects/demo_particle_garden.bbfx-project")
        T.wait(12)
        local names = table.concat(T.nodes(), ",")
        reference = reference or names
        if names ~= reference then
            T.check("AUD-040 demo_particle_garden identique à chaque ouverture", false, "ouverture " .. i .. " : " .. names)
            break
        end
        if i == 20 then T.check("AUD-040 demo_particle_garden × 20", #T.nodes() > 5, names) end
    end
    local problems = dbg.check_graph()
    T.check("AUD-041 graphe cohérent après vingt ouvertures", #problems == 0, problems[1])
    T.clear()
end
