-- v353_outputs.lua — sorties : taille, plein écran et écran sans rien perdre (OBJ-353-530, 531)
local T = require 'tests.harness'

--- Réglages de la sortie, sans sa taille, son écran ni son plein écran.
local function settings(id)
    return (dbg.output_state(id):gsub('"width":%d+', ""):gsub('"height":%d+', "")
        :gsub('"monitorIndex":%-?%d+', ""):gsub('"fullscreen":%a+', ""))
end
local function position(rect) return rect:match("^(%-?%d+,%-?%d+),") end
local function size(rect) return rect:match(",(%d+,%d+)$") end

return function()
    dbg.new(); T.wait(4)
    local screens = dbg.screens()
    local id = dbg.output_add(800, 600)
    local zone = dbg.zone_add("scène", 0.1, 0.1, 0.5, 0.5)
    dbg.zone_assign(zone, id)
    dbg.output_warp(id, 0.05, 0.02, 0.95, 0, 0, 1, 1, 0.98)
    dbg.output_blend(id, 0.1, 0.2, 0, 0, 1.8)
    dbg.output_share(id, "Essai BBFx"); T.wait(5)
    local before = settings(id)
    T.check("OUT-001 la sortie est réglée", before:find('"warpEnabled":true', 1, true) and before:find('"blendEnabled":true', 1, true)
        and before:find("Essai BBFx", 1, true) and before:find('"zoneId":' .. zone, 1, true), before)
    T.equal("OUT-002 fenêtre à la taille demandée", size(dbg.output_rect(id)), "800,600")

    for i, s in ipairs({ { 1280, 720 }, { 1920, 1080 }, { 640, 480 } }) do
        dbg.output_size(id, s[1], s[2]); T.wait(5)
        T.equal("OUT-01" .. i .. " taille " .. s[1] .. "×" .. s[2] .. " : les réglages restent", settings(id), before)
        T.equal("OUT-02" .. i .. " la fenêtre suit", size(dbg.output_rect(id)), s[1] .. "," .. s[2])
    end

    dbg.output_cover(id); T.wait(5)
    T.equal("OUT-030 plein écran : tout l'écran principal", dbg.output_rect(id), screens[1])
    T.equal("OUT-031 les réglages restent", settings(id), before)
    dbg.output_size(id, 1280, 720); T.wait(5)
    T.equal("OUT-032 changer de taille garde le plein écran", dbg.output_rect(id), screens[1])

    for i, screen in ipairs(screens) do
        dbg.output_monitor(id, i - 1); T.wait(5)
        T.equal("OUT-040 écran " .. i .. " : couvert en entier", dbg.output_rect(id), screen)
        T.equal("OUT-041 écran " .. i .. " : les réglages restent", settings(id), before)
    end
    dbg.output_monitor(id, 9); T.wait(3)
    T.equal("OUT-042 un écran absent est refusé", dbg.output_rect(id), screens[#screens])

    -- Plein écran, écran et liens retrouvés dans un projet.
    local other = dbg.output_add(320, 240); T.wait(3)
    dbg.output_remove(other); other = dbg.output_add(320, 240); T.wait(3)
    local saved, second = dbg.output_state(id), dbg.output_state(other)
    T.reopen("sorties")
    T.equal("OUT-050 projet rouvert : la même sortie", dbg.output_state(id), saved)
    T.equal("OUT-051 et l'autre, sous son numéro", dbg.output_state(other), second)
    T.wait_until(function() return dbg.output_rect(id) == screens[#screens] end, 60)
    T.equal("OUT-052 en plein écran, sur son écran", dbg.output_rect(id), screens[#screens])
    T.check("OUT-053 une sortie ajoutée reçoit un numéro libre", dbg.output_add(320, 240) > other)

    -- Une sortie supprimée rend sa zone : elle ne désigne plus une sortie absente.
    local third = dbg.output_add(320, 240); T.wait(3)
    local freed = dbg.zone_add("rendue", 0, 0, 0.5, 0.5)
    dbg.zone_assign(freed, third)
    T.equal("OUT-054 la zone part sur la sortie", dbg.zone_output(freed), third)
    dbg.output_remove(third); T.wait(3)
    T.equal("OUT-055 sortie supprimée : la zone est libre", dbg.zone_output(freed), -1)

    dbg.output_cover(id); T.wait(5)
    T.equal("OUT-060 quitter le plein écran rend la taille choisie", size(dbg.output_rect(id)), "1280,720")
    T.equal("OUT-061 dans le coin de son écran", position(dbg.output_rect(id)), position(screens[#screens]))
    T.wait(3)
    dbg.new(); T.wait(4)
    if #screens < 2 then print("[outputs] un seul écran branché : le passage d'un écran à l'autre n'est pas vérifié") end
end
