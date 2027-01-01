-- recorder.lua — BBFx v2.9 Input Recorder
-- Records keyboard/joystick/audio events to .bbfx-session files

require 'helpers'
require 'logger'

local _recorder = nil
local _clock = nil      -- nom du nœud qui fait avancer l'heure de la prise : un seul pour toutes

local _beat = nil       -- dernier battement vu

local function follow()
    local animator = bbfx.Animator.instance()
    if _clock and animator:getNodeByName(_clock) then return end      -- une scène vidée l'emporte avec elle
    _clock = UID("recorder/")
    local node = bbfx.LuaAnimationNode(_clock, function(self)
        if not _recorder or not _recorder:isRecording() then return end
        _recorder:advanceTime(self:getInput("dt"):getValue())
        local beat = math.floor(self:getInput("beat"):getValue())
        if _beat and beat > _beat then _recorder:recordBeat() end
        _beat = beat
    end)
    local clock = bbfx.RootTimeNode.instance()
    for _, port in ipairs({ "dt", "beat" }) do node:addInput(port) end
    animator:addNode(node)
    for _, port in ipairs({ "dt", "beat" }) do animator:addPort(clock, port, node, port) end
end

--- Enregistre les touches, la première manette et les battements, et rend le fichier de la prise.
--- Sans nom : Documents/BBFx/recordings/<date>. `except` : codes des touches qui conduisent la prise elle-même.
function record(filename, except)
    if _recorder and _recorder:isRecording() then
        Logger.warn("[recorder] Already recording. Use stoprecord() first.")
        return
    end
    filename = filename or bbfx.userFile("recordings", ".bbfx-session")
    _recorder = bbfx.InputRecorder()
    for _, code in ipairs(except or {}) do _recorder:ignore(code) end
    _beat = nil
    _recorder:start(filename)
    if not _recorder:isRecording() then
        Logger.error("[recorder] Cannot write: " .. filename)
        return
    end
    follow()

    Logger.info("[recorder] Recording started: " .. filename)
    return filename
end

function stoprecord()
    if _recorder and _recorder:isRecording() then
        _recorder:stop()
        Logger.info("[recorder] Recording stopped")
    else
        Logger.warn("[recorder] Not recording")
    end
end

-- Access the recorder instance for manual event recording
function getRecorder()
    return _recorder
end
