-- v353_startup.lua — démarrage, arrêt brutal et récupération (EPIC-246, 248)
--
-- Chaque étape est un lancement du Studio ; l'étape est donnée par BBFX_STEP et les fichiers
-- d'essai vont dans BBFX_STEP_DIR. L'enchaînement est fait par bbfx-tests.ps1.

package.path = "lua/?.lua;" .. package.path
local T = require "tests.harness"

local step = os.getenv("BBFX_STEP") or ""
local folder = (os.getenv("BBFX_STEP_DIR") or "."):gsub("\\", "/")
local settings = (os.getenv("BBFX_USER_DIR") or "."):gsub("\\", "/")
local named = folder .. "/Été à Orléans — scène.bbfx-project"
local function plain(path) return (path:gsub("\\", "/")) end

local function read(path) local f = io.open(path, "rb"); if not f then return nil end; local s = f:read("a"); f:close(); return s end

local function work()
    dbg.new(); T.wait(6)
    dbg.create("MathNode", "travail")
    T.wait(3)
    dbg.set("travail", "a", 42)
end

local steps = {}

-- Travail jamais enregistré, puis arrêt brutal.
function steps.unnamed_crash()
    work()
    dbg.autosave()
    dbg.crash()
end

-- La question reste sans réponse : la copie attend, même si l'on travaille et que l'on ferme.
function steps.unnamed_wait()
    local copy = dbg.recoverable()
    local before = read(copy)
    T.check("STA-007 la question est posée", T.wait_until(dbg.popup_open, 20) and before ~= nil)
    dbg.press("Escape"); T.wait(3)
    dbg.new(); T.wait(6)
    dbg.create("MathNode", "autre"); T.wait(3)
    dbg.autosave()
    T.equal("STA-008 une nouvelle copie ne remplace pas celle qui attend", read(copy), before)

    -- Un second Studio ouvert en même temps a sa propre séance ; il tombe, et son travail attend aussi.
    local script = folder .. "/second.lua"
    local f = assert(io.open(script, "w"))
    f:write([[
        local step = 0
        dbg.each_frame(function()
            step = step + 1
            if step == 30 then print("PROPOSE", dbg.recoverable()); dbg.new() end
            if step == 60 then dbg.create("MathNode", "du_second") end
            if step == 80 then dbg.autosave(); dbg.crash() end
        end)
    ]])
    f:close()
    T.other_studio(os.getenv("BBFX_USER_DIR"), script, folder .. "/second.log")
    local log = read(folder .. "/second.log") or ""
    T.check("STA-009 un second Studio ne propose pas ce qui attend dans le premier", log:find("PROPOSE%s*\r?\n") ~= nil, log:match("PROPOSE[^\n]*"))
    local left = 0
    for _, name in ipairs(dbg.list_files(settings .. "/settings", ".json")) do if name:find("session-", 1, true) then left = left + 1 end end
    T.equal("STA-009 il a laissé sa séance", left, 1)
    os.remove(script)
end

-- Deux travaux attendent : le plus récent d'abord, puis l'autre.
function steps.second_recover()
    local own = dbg.recoverable()
    T.check("STA-015 le travail du second Studio est proposé", own:find("untitled%.%d+%.bbfx%-project$") ~= nil and read(own):find('"du_second"', 1, true) ~= nil, own)
    T.check("STA-016 la fenêtre est affichée", T.wait_until(dbg.popup_open, 20))
    dbg.recover(false); T.wait(6)
    T.check("STA-017 puis celui du premier", dbg.recoverable():find("untitled.bbfx-project", 1, true) ~= nil and T.wait_until(dbg.popup_open, 30), dbg.recoverable())
    dbg.press("Escape")
end

function steps.unnamed_recover()
    T.check("STA-001 récupération proposée pour un projet jamais enregistré", dbg.recoverable() ~= "", dbg.recoverable())
    T.check("STA-002 la fenêtre est affichée", T.wait_until(dbg.popup_open, 20))
    dbg.press("Escape"); T.wait(3)
    dbg.recover(); T.wait(6)
    T.check("STA-003 le travail est revenu", T.exists("travail") and dbg.get("travail", "a") == 42)
    T.equal("STA-004 toujours sans nom", dbg.project_path(), "")
    T.check("STA-005 à enregistrer", dbg.project_modified())
    dbg.save(named)
    T.equal("STA-006 après l'enregistrement, plus rien à récupérer", dbg.recoverable(), "")
end

-- Projet enregistré, modifié, sauvé automatiquement ; son fichier disparaît, puis arrêt brutal.
function steps.named_crash()
    T.equal("STA-010 le dernier projet s'ouvre au démarrage, chemin accentué compris", plain(dbg.project_path()), named)
    T.check("STA-011 son contenu est là", T.exists("travail"))
    dbg.set("travail", "a", 43)
    dbg.autosave()
    T.check("STA-012 sauvegarde automatique à côté du projet", read(named .. ".autosave") ~= nil)
    os.remove(named)
    dbg.crash()
end

function steps.named_recover()
    T.equal("STA-020 récupération proposée alors que le projet a disparu", plain(dbg.recoverable()), named .. ".autosave")
    T.check("STA-021 le Studio a démarré sur une scène", #T.nodes() > 0)
    dbg.recover(); T.wait(6)
    T.equal("STA-022 le projet reprend son nom", plain(dbg.project_path()), named)
    T.check("STA-023 avec la dernière modification", T.exists("travail") and dbg.get("travail", "a") == 43)
    T.check("STA-024 à enregistrer", dbg.project_modified())
    dbg.press("S", "ctrl"); T.wait(4)
    T.check("STA-025 Ctrl+S le réécrit", read(named) ~= nil and not dbg.project_modified())
    T.check("STA-026 la sauvegarde automatique est retirée", read(named .. ".autosave") == nil)
end

-- Fermeture normale : rien à proposer au démarrage suivant.
function steps.clean()
    T.equal("STA-030 rien à récupérer après une fermeture normale", dbg.recoverable(), "")
    T.equal("STA-031 le dernier projet est rouvert", plain(dbg.project_path()), named)
end

-- Plugin livré activé, projet qui s'en sert, et plugin de scène activé.
function steps.plugin_on()
    dbg.new(); T.wait(6)
    T.check("STA-070 plugin livré activé", bbfx.plugin.enable("example.lsystem-tree"))
    dbg.load_preset("example.lsystem-tree.tree"); T.wait(6)
    T.check("STA-071 son preset est en place", T.exists("tree_tree") and T.exists("tree_object"))
    dbg.save(folder .. "/plugin.bbfx-project")
    local path = bbfx.authoring.exportScenePreset({ id = "essais.autre-scene", name = "Autre scène" },
        { nodes = { { id = "autre", type = "MathNode" } }, links = {} })
    T.check("STA-072 plugin de scène activé", path and bbfx.plugin.enable("essais.autre-scene"))
    T.wait(4)
    T.check("STA-073 il a remplacé la scène", T.exists("autre") and not T.exists("tree_tree"))
    dbg.load(folder .. "/plugin.bbfx-project"); T.wait(4)
end

-- Au lancement suivant, les plugins reviennent avant le projet, et le projet reste maître.
function steps.plugin_back()
    T.equal("STA-080 le plugin livré est actif", bbfx.plugin.info("example.lsystem-tree").state, "ENABLED")
    T.equal("STA-081 le plugin de scène aussi", bbfx.plugin.info("essais.autre-scene").state, "ENABLED")
    T.equal("STA-082 le nœud du plugin est revenu", dbg.node_type("tree_tree"), "example.lsystem-tree.LSystemTree")
    T.wait(4)
    T.equal("STA-083 l'arbre est affiché", (dbg.mesh_shown("tree_object")), "tree_tree_tree")
    T.check("STA-084 la scène ouverte n'a pas été remplacée", not T.exists("autre"))
    T.equal("STA-085 rien ne manque au projet", #dbg.load_problems(), 0)
end

-- `--default` ouvre la scène d'accueil sans toucher aux réglages.
function steps.default()
    T.check("STA-040 scène d'accueil ouverte", dbg.project_path() == "" and #T.nodes() > 0)
    local token = '"githubToken": "([^"]*)"'
    local before, now = read(folder .. "/settings_before.json"), read(settings .. "/settings/settings.json")
    T.equal("STA-041 dernier projet et projets récents intacts", (now:gsub(token, "")), (before:gsub(token, "")))
    local old, stored = before:match(token), now:match(token)
    if T.keeps_secrets() then
        T.check("STA-042 jeton d'une version d'avant : chiffré au lancement", old ~= "" and stored:sub(1, 6) == T.vault, stored)
        T.equal("STA-043 sans être perdu", bbfx.github.decodeToken(stored), "gho_essai_ancien")
    else
        T.check("STA-042 sans trousseau, aucun jeton lisible ne reste dans les réglages", T.linux and old ~= "" and stored == "", stored)
    end
end

-- Dernier projet disparu, sans sauvegarde automatique.
function steps.missing()
    T.check("STA-050 le Studio démarre sur la scène d'accueil", dbg.project_path() == "" and #T.nodes() > 0)
    T.equal("STA-051 rien à récupérer", dbg.recoverable(), "")
    T.check("STA-052 et dit que le dernier projet est introuvable", dbg.toast_showing(plain(named):match("[^/\\\\]+$")), dbg.window_title())
end

-- Réglages abîmés, puis réglages hors des bornes de leur fenêtre.
function steps.broken_settings()
    local kept = read(settings .. "/settings/settings.json.damaged")
    T.check("STA-096 le fichier illisible est gardé à côté", kept ~= nil and kept:find('"lastProjectPath"', 1, true) ~= nil)
    T.check("STA-097 et c'est dit", dbg.toast_showing("settings.json.damaged"))
end

function steps.wild_settings()
    local font = dbg.font_size()
    T.check("STA-098 une police de 140 est ramenée à la plus grande permise", font > 10 and font <= 60, font)
end

-- Un nom inconnu après `--show` : la scène d'accueil, et le dire.
function steps.unknown_show()
    T.check("STA-090 le Studio démarre sur la scène d'accueil", dbg.project_path() == "" and #T.nodes() > 0)
    T.check("STA-091 et dit quel nom il ne connaît pas", dbg.toast_showing("ignitoin"))
end

-- `--fullscreen` puis fermeture : la fenêtre garde la taille et la place qu'elle avait.
function steps.fullscreen()
    local function place()
        local j = bbfx.json.decode(read(settings .. "/settings/settings.json"))
        return string.format("%s x %s en %s, %s", j.windowWidth, j.windowHeight, j.windowX, j.windowY)
    end
    local f = io.open(folder .. "/window.txt", "r")
    if f then
        T.equal("STA-093 fermée en plein écran, la fenêtre reprend sa taille et sa place", place(), f:read("a"))
        f:close(); os.remove(folder .. "/window.txt")
    else
        f = assert(io.open(folder .. "/window.txt", "w")); f:write(place()); f:close()
        T.wait(60)
        T.check("STA-092 le plein écran est noté avant la fermeture", place() ~= "")
    end
end

-- Un show ouvert ne raccourcit pas la liste des projets récents.
function steps.recent()
    local path = folder .. "/recent.bbfx-project"
    T.wait(20)
    dbg.save(path); T.wait(4)
    local all = read(settings .. "/settings/settings.json")
    T.check("STA-095 enregistrer pendant un show garde les autres projets récents", all:find("recent.bbfx-project", 1, true) ~= nil and all:find("plugin.bbfx-project", 1, true) ~= nil)
end

-- Dernier projet illisible.
function steps.broken()
    T.check("STA-060 le Studio démarre sur la scène d'accueil", dbg.project_path() == "" and #T.nodes() > 0)
    T.check("STA-061 et dit pourquoi", dbg.toast_showing("Cannot open"))
end

T.run({ { "démarrage : " .. step, steps[step] or function() error("étape inconnue : " .. step, 0) end } })
