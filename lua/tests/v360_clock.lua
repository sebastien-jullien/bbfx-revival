-- v360_clock.lua — BBFx suit l'horloge MIDI d'un autre logiciel (OBJ-360-723).
-- L'appareil est simulé : ses tops arrivent par rafales, une par image, comme chez un vrai pilote.

local T = require "tests.harness"

local CLOCK, START, CONTINUE, STOP, POSITION = 0xF8, 0xFA, 0xFB, 0xFC, 0xF2

--- Un appareil qui bat la mesure : ses tops tombent à l'heure exacte, l'arrivée se fait par image.
local Device = {}
Device.__index = Device
local function device(bpm) return setmetatable({ bpm = bpm, last = nil, next = nil }, Device) end

function Device:send(status, a, b)
    local now = dbg.steady()
    dbg.midi_in(0, self.last and now - self.last or 0, status, a or 0, b or 0)
    self.last = now
end

--- Envoie les tops tombés depuis l'image précédente, pendant au moins le temps de ces images à 60 par seconde.
function Device:run(frames, on_frame)
    local over, seen = dbg.steady() + frames / 60, 0
    while seen < frames or dbg.steady() < over do
        seen = seen + 1
        local now = dbg.steady()
        self.next = self.next or now
        while self.next <= now do
            dbg.midi_in(0, self.last and self.next - self.last or 0, CLOCK, 0, 0)
            self.last = self.next
            self.count = (self.count or 0) + 1
            self.next = self.next + 60 / self.bpm / 24
        end
        T.wait(1)
        if on_frame then on_frame(self) end
    end
end

--- Battement où en est l'appareil à cet instant.
function Device:beat(at) return self.base + (self.count - self.from + (at - self.last) / (60 / self.bpm / 24)) / 24 end
function Device:mark(beat) self.base, self.from = beat, (self.count or 0) + 1 end

return T.parts({
    { "Trois tempos", function()
        dbg.new()
        T.wait(4)
        dbg.midi_ports({ "Horloge d'essai" }, {})
        dbg.clock_source("midi_clock")
        for i, bpm in ipairs({ 90, 128, 174 }) do
            local d = device(bpm)
            d:run(30)
            d:send(START)
            d:mark(0)
            local worst = 0
            d:run(150)
            d:run(180, function(self)
                local shown = dbg.show_state()
                worst = math.max(worst, math.abs(shown.beat - self:beat(shown.at)) * 60 / bpm)
            end)
            T.near("CLK-00" .. i .. " tempo suivi à " .. bpm, dbg.show_state().bpm, bpm, 0.15)
            T.timed("CLK-01" .. i .. " battement à moins de 5 ms", worst < 0.005, string.format("%.1f ms", worst * 1000))
            d:send(STOP)
            T.wait(4)
            T.check("CLK-02" .. i .. " l'arrêt met en pause", dbg.show_state().paused)
            T.wait(80)      -- l'appareil se tait : le suivant prend sa place
        end
    end },

    { "Une image très longue", function()
        dbg.clock_source("midi_clock")
        local d = device(120)
        d:run(30)
        d:send(START)
        d:mark(0)
        d:run(90)
        local from = dbg.steady()
        while dbg.steady() - from < 0.9 do end      -- BBFx est occupé, l'appareil bat toujours
        d:run(20)
        local shown = dbg.show_state()
        T.near("CLK-015 le battement ne se décale pas", shown.beat, d:beat(shown.at), 0.02)
        d:send(STOP)
        T.wait(80)
    end },

    { "Arrêt, reprise, position", function()
        local d = device(120)
        d:run(30)
        d:send(START)
        d:mark(0)
        d:run(150)
        d:send(STOP)
        d:run(10)
        local held = dbg.show_state().beat
        d:run(40)
        T.near("CLK-030 à l'arrêt le battement tient", dbg.show_state().beat, held, 0.01)
        d:send(CONTINUE)
        d:mark(held)
        d:run(6)
        local after = dbg.show_state()
        T.near("CLK-031 reprendre continue de la même place", after.beat, d:beat(after.at), 0.1)
        d:send(STOP)
        d:run(4)
        d:send(POSITION, 64, 0)         -- 64 doubles croches : le battement 16
        d:send(CONTINUE)
        d:mark(16)
        d:run(8)
        local there = dbg.show_state()
        T.near("CLK-032 une position envoyée est suivie", there.beat, d:beat(there.at), 0.1)
        d:run(30)
        local bpm = dbg.show_state().bpm
        T.wait(90)                       -- le câble est débranché
        T.near("CLK-033 sans horloge, le tempo reste", dbg.show_state().bpm, bpm, 0.5)
        T.check("CLK-034 et la lecture continue", not dbg.show_state().paused)
    end },

    { "Choix gardé", function()
        T.reopen("horloge")
        T.equal("CLK-040 le projet garde le choix de l'horloge", dbg.clock_source(), "midi_clock")
        dbg.new()
        T.wait(4)
        T.equal("CLK-041 un nouveau projet a la sienne", dbg.clock_source(), "manual")
        dbg.midi_ports()
    end },
})
