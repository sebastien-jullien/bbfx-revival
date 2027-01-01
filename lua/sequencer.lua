-- sequencer.lua — BBFx v2.3 Beat-Based Sequencer (Pure Lua)
-- Ported from 2006 production code, adapted to use LuaAnimationNode instead of C++ bbfx.Sequencer

require 'helpers'
require 'logger'

Sequencer = {
    map = {}
}
Sequencer.__index = Sequencer

-- Create a new sequencer
-- @param song: table with {bpm = N, bar = N, cycle = N, ...}
-- @param stepCallback: function called at each beat
function Sequencer:new(song, stepCallback)
    local o = {}
    setmetatable(o, self)
    o.song = song
    o.bpm = song.bpm or 120
    o.beatDuration = 60.0 / o.bpm -- seconds per beat
    o.currentBeat = 0
    o.accumTime = 0.0
    o.stepCallback = stepCallback
    o.scheduledNotes = {} -- {beat = N, note = Note, ending = bool, rank = N, callback = function}
    o.rank = 0            -- numéro du dernier événement demandé
    o.sequence = {}

    -- Create a LuaAnimationNode that drives the beat
    o.beatNode = bbfx.LuaAnimationNode(UID("sequencer/"), function(self)
        local dtPort = self:getInput("dt")
        if not dtPort then return end
        local dt = dtPort:getValue()

        o.accumTime = o.accumTime + dt
        while o.accumTime >= o.beatDuration do
            o.accumTime = o.accumTime - o.beatDuration
            o.currentBeat = o.currentBeat + 1

            -- Une note en erreur est dite au journal ; les autres sont jouées.
            for _, event in ipairs(o:takeDue()) do
                local ok, err = pcall(event.callback)
                if not ok then Logger.error("[sequencer] " .. tostring(err)) end
            end

            -- Call step callback
            if o.stepCallback then
                o.stepCallback()
            end
        end
    end)
    o.beatNode:addInput("dt")

    -- Register in DAG
    local animator = bbfx.Animator.instance()
    local tn = bbfx.RootTimeNode.instance()
    animator:addNode(o.beatNode)
    animator:addPort(tn, "dt", o.beatNode, "dt")

    Sequencer.map[song] = o
    return o
end

--- Retire et rend ce qui est échu : par temps, une fin avant un début, puis dans l'ordre des demandes.
function Sequencer:takeDue()
    local due, later = {}, {}
    for _, event in ipairs(self.scheduledNotes) do
        table.insert(event.beat <= self.currentBeat and due or later, event)
    end
    self.scheduledNotes = later
    table.sort(due, function(a, b)
        if a.beat ~= b.beat then return a.beat < b.beat end
        if a.ending ~= b.ending then return a.ending end
        return a.rank < b.rank
    end)
    return due
end

local function plan(sequencer, beat, note, ending, callback)
    sequencer.rank = sequencer.rank + 1
    table.insert(sequencer.scheduledNotes, { beat = beat, note = note, ending = ending, rank = sequencer.rank, callback = callback })
end

-- Schedule a note on/off at specific beats
function Sequencer:scheduleNote(time, notes)
    for _, noteEntry in pairs(notes) do
        local note = noteEntry.note
        local duration = noteEntry.duration or 1
        local speed = noteEntry.speed or 1.0
        plan(self, self.currentBeat + time, note, false, function() note:on(speed) end)
        plan(self, self.currentBeat + time + duration, note, true, function() note:off() end)
    end
end

--- Oublie ce qui attend pour cette note et, si elle est allumée, l'éteint dans `time` temps.
function Sequencer:stopNote(note, time)
    local others, lit = {}, 0
    for _, event in ipairs(self.scheduledNotes) do
        if event.note ~= note then table.insert(others, event)
        else lit = lit + (event.ending and 1 or -1) end      -- une fin sans début en attente : la note est allumée
    end
    self.scheduledNotes = others
    if lit > 0 then plan(self, self.currentBeat + time, note, true, function() note:off() end) end
end

-- Schedule a full sequence at an offset
function Sequencer:schedule(sequence, pos)
    pos = pos or 0
    for time, notes in pairs(sequence) do
        self:scheduleNote(time + pos, notes)
    end
end

-- Get current beat
function Sequencer:getTime()
    return self.currentBeat
end

-- Delete
function Sequencer:delete()
    Sequencer.map[self.song] = nil
    bbfx.Animator.instance():removeNode(self.beatNode)
end
