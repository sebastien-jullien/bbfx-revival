-- sync.lua — BBFx v2.3 Time Synchronization
-- Ported from 2006 production code (prog/workspace/bbfx/bbfx/src/lua/0.1/sync.lua)

require 'sequencer'
require 'logger'

Sync = {}

-- Create a new synchronized sequencer
-- @param song: {bpm = 120, bar = 4, cycle = 16, {bar=4, cycle=4}, ...}
function Sync:new(song)
    local o = {}
    setmetatable(o, {__index = Sync})
    o.sequencer = Sequencer:new(song, function() o:step() end)
    o.beat = 0
    o.nextBar = 1
    o.nextCycle = 1
    o.song = song
    o.map = o:createMap()
    return o
end

--- Temps qui restent jusqu'au prochain temps, à la prochaine mesure ou au prochain cycle ; nil après la fin du morceau.
function Sync:untilNext(flag)
    if flag == "beat" then return 1 end
    self:follow()
    local bar = self.nextBar
    if flag == "cycle" then bar = self.map.bar[self.nextCycle] elseif flag ~= "bar" then return nil end
    local beat = bar and self.map.beat[bar]
    return beat and beat - self.sequencer:getTime()
end

-- Schedule a chord state event
function Sync:scheduleState(flag, chord, state)
    local wait = self:untilNext(flag)
    if wait then chord:send(state, self, wait) end
end

-- Schedule a single note
function Sync:scheduleNote(flag, note, duration, speed)
    local wait = self:untilNext(flag)
    if wait then self.sequencer:scheduleNote(wait, {{note = note, duration = duration, speed = speed}}) end
end

--- La carte du morceau : `beat`, le temps où commence chaque mesure ; `bar`, la mesure qui suit chaque cycle. La fin du
--- morceau y est aussi. Un morceau sans partie en compte une.
function Sync:createMap()
    local map, beat = {beat = {}, bar = {}}, 0
    for _, part in ipairs(self.song[1] and self.song or {{}}) do
        for _ = 1, part.cycle or self.song.cycle or 16 do
            table.insert(map.beat, beat)
            beat = beat + (part.bar or self.song.bar or 4)
        end
        table.insert(map.bar, #map.beat + 1)
    end
    table.insert(map.beat, beat)
    return map
end

--- Place `nextBar` et `nextCycle` après le temps en cours.
function Sync:follow()
    local now, map = self.sequencer:getTime(), self.map
    self.beat = now
    while map.beat[self.nextBar] and map.beat[self.nextBar] <= now do self.nextBar = self.nextBar + 1 end
    while map.bar[self.nextCycle] and map.bar[self.nextCycle] < self.nextBar do self.nextCycle = self.nextCycle + 1 end
end

-- Beat step callback
function Sync:step()
    self:follow()
    self.sequencer.beatDuration = 60.0 / (self:getEffectiveBPM() or self.sequencer.bpm)
end

-- v2.7: Auto-mode — use BPM from audio analysis
function Sync:setAutoMode(audio)
    self._audioSource = audio
    if audio then
        Logger.info("[Sync] Auto BPM mode enabled")
    else
        Logger.info("[Sync] Auto BPM mode disabled — using fixed BPM")
    end
end

function Sync:getEffectiveBPM()
    if self._audioSource and self._audioSource:isRunning() then
        local bpm = self._audioSource:getBPM()
        if bpm > 0 then return bpm end
    end
    return self.song.bpm
end
