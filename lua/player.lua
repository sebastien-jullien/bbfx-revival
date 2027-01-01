-- player.lua — BBFx v2.9 Input Player (Replay)
-- Replays a .bbfx-session file, injecting events into the DAG

require 'helpers'
require 'logger'

local _player = nil
local _clock = nil      -- nom du nœud qui lit la prise : un seul pour toutes

local function follow()
    local animator = bbfx.Animator.instance()
    if _clock and animator:getNodeByName(_clock) then return end      -- une scène vidée l'emporte avec elle
    _clock = UID("player/")
    local node = bbfx.LuaAnimationNode(_clock, function(self)
        if not _player or not _player:isPlaying() then return end
        local inputs = bbfx.InputManager.instance()
        for _, ev in ipairs(_player:getNextEvents(self:getInput("dt"):getValue())) do
            inputs:play(ev.type, ev.code, ev.state, ev.value)
            if ev.type == "key" then Logger.info("[replay] Key " .. ev.code .. " " .. ev.state .. " at t=" .. string.format("%.3f", ev.time)) end
        end
        if not _player:isPlaying() then inputs:releasePlayed() end      -- la prise est finie : rien ne reste enfoncé
    end)
    node:addInput("dt")
    animator:addNode(node)
    animator:addPort(bbfx.RootTimeNode.instance(), "dt", node, "dt")
end

function replay(filename)
    if _player and _player:isPlaying() then
        Logger.warn("[player] Already replaying. Use stopreplay() first.")
        return
    end
    _player = bbfx.InputPlayer()
    _player:play(filename or "session.bbfx-session")
    if not _player:isPlaying() then
        Logger.error("[player] Cannot read: " .. (filename or "session.bbfx-session"))
        return
    end
    follow()

    Logger.info("[player] Replay started: " .. (filename or "session.bbfx-session"))
end

function stopreplay()
    if _player and _player:isPlaying() then
        _player:stop()
        bbfx.InputManager.instance():releasePlayed()
        Logger.info("[player] Replay stopped")
    else
        Logger.warn("[player] Not replaying")
    end
end
