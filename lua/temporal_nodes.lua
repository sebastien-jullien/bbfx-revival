-- temporal_nodes.lua — BBFx v2.5 Temporal Animation Nodes
-- DelayNode, RampNode, LFONode, EnvelopeFollowerNode as LuaAnimationNode

require 'helpers'

-- ============================================================
-- LFONode — periodic signal generator
-- Ports: dt(in), frequency(in), amplitude(in), offset(in),
--        waveform(in), phase(in), out(out)
-- ============================================================

--- `moment` × `freq`, décalé pour continuer d'où on était quand la fréquence change. Un retour en arrière ou un saut
--- oublie le décalage : à fréquence tenue, le même moment rend la même valeur. `onBeat` : l'onde rejoint le battement dès
--- que la fréquence est tenue, en avançant de moitié plus vite ou moins vite.
local function pace()
    local before, was, shift = math.huge, 0.0, 0.0
    return function(moment, freq, onBeat)
        if moment < before or moment > before + 4.0 then shift = 0.0
        elseif was ~= freq then shift = shift + before * (was - freq)
        elseif onBeat then
            shift = shift - math.floor(shift + 0.5)
            local most = 0.5 * (moment - before) * math.abs(freq)
            shift = math.abs(shift) <= most and 0.0 or shift - (shift > 0 and most or -most)
        end
        before, was = moment, freq
        return moment * freq + shift
    end, function() before = math.huge end
end

LFONode = {}
LFONode.SIN    = 0
LFONode.TRI    = 1
LFONode.SQUARE = 2
LFONode.SAW    = 3

function LFONode:new(params)
    params = params or {}
    local frequency = params.frequency or 1.0
    local amplitude = params.amplitude or 1.0
    local offset    = params.offset    or 0.0
    local waveform  = params.waveform  or LFONode.SIN
    local phase     = params.phase     or 0.0

    local t = 0.0  -- accumulated time (in seconds)
    local onward, restart = pace()
    local beats, lastFrac = 0, 0.0   -- battements comptés sur une entrée `beatFrac` qui n'est pas celle de l'horloge

    local node = bbfx.LuaAnimationNode(params.name or UID("lfo/"), function(self)
        local dtPort   = self:getInput("dt")
        local freqPort = self:getInput("frequency")
        local ampPort  = self:getInput("amplitude")
        local offPort  = self:getInput("offset")
        local wfPort   = self:getInput("waveform")
        local phPort   = self:getInput("phase")
        local outPort  = self:getOutput("out")
        if not (dtPort and outPort) then return end

        local dt   = dtPort:getValue()
        local freq = freqPort:getValue()
        local amp  = ampPort:getValue()
        local off  = offPort:getValue()
        local wf   = math.floor(wfPort:getValue() + 0.5)
        local ph   = phPort:getValue()

        -- v3.2: beat sync mode (D6 — corrigé : l'ancien code calculait un `tp`
        -- local à la branche beat-sync puis l'écrasait inconditionnellement ligne
        -- suivante → beat_sync/beatFrac n'avaient AUCUN effet).
        local bsPort = self:getInput("beat_sync")
        local bfPort = self:getInput("beatFrac")
        local beatSync = bsPort and bsPort:getValue() >= 0.5

        local tp
        if beatSync and bfPort then
            -- freq = cycles par battement. Le numéro du battement compte aussi : 0,5 fait un cycle en deux
            -- battements, 1,5 n'a pas fini le sien à la fin du battement.
            local time = bbfx.RootTimeNode.instance()
            local beat = time and time:getBeat() or 0.0
            local frac = bfPort:getValue()
            local source = bbfx.Animator.instance():getSource(bfPort)
            local other = source and time and source:getName() ~= time:getName()   -- relié à autre chose que l'horloge
            if not source then                                                     -- écrit à la main
                local apart = math.abs(frac - beat % 1.0)
                other = frac ~= 0.0 and math.min(apart, 1.0 - apart) > 0.02
            end
            if other then
                if frac < lastFrac - 0.5 then beats = beats + 1 end
                beat = beats + frac
            end
            lastFrac = frac
            t = t + dt  -- on continue d'accumuler (lecture externe cohérente)
            tp = (onward(beat, freq, true) + ph) % 1.0
        else
            -- Mode libre : phase en fonction du temps accumulé (Hz).
            t = t + dt
            tp = (onward(t, freq) + ph) % 1.0
        end

        local v
        if wf == LFONode.TRI then
            v = (tp < 0.5) and (tp * 4.0 - 1.0) or (3.0 - tp * 4.0)
        elseif wf == LFONode.SQUARE then
            v = (tp < 0.5) and 1.0 or -1.0
        elseif wf == LFONode.SAW then
            v = tp * 2.0 - 1.0
        else  -- SIN (default)
            v = math.sin(tp * 2.0 * math.pi)
        end

        outPort:setValue(off + amp * v)
    end)
    -- Une partie rejouée (export) repart de cet instant.
    node:setRestartFunction(function(seconds) t = seconds beats, lastFrac = 0, 0.0 restart() end)

    node:addInput("dt")
    node:addInput("frequency")
    node:addInput("amplitude")
    node:addInput("offset")
    node:addInput("waveform")
    node:addInput("phase")
    node:addInput("beat_sync")
    node:addInput("beatFrac")
    node:addOutput("out")

    -- Set default values on input ports
    node:getInput("frequency"):setValue(frequency)
    node:getInput("amplitude"):setValue(amplitude)
    node:getInput("offset"):setValue(offset)
    node:getInput("waveform"):setValue(waveform)
    node:getInput("waveform"):asChoice()
    node:getInput("phase"):setValue(phase)

    local animator = bbfx.Animator.instance()
    animator:addNode(node)

    -- Return wrapper for external access
    local wrapper = { _node = node }
    setmetatable(wrapper, { __index = function(t, k)
        return rawget(t, k) or LFONode[k]
    end})
    return wrapper
end

-- ============================================================
-- RampNode — linear interpolation toward target at fixed rate
-- Ports: dt(in), target(in), rate(in), out(out)
-- ============================================================

RampNode = {}

function RampNode:new(params)
    params = params or {}
    local rate_default = params.rate or 1.0
    local current = params.initial or 0.0
    local fresh = false      -- une partie rejouée (export) part de la valeur visée

    local node = bbfx.LuaAnimationNode(params.name or UID("ramp/"), function(self)
        local dtPort     = self:getInput("dt")
        local targetPort = self:getInput("target")
        local ratePort   = self:getInput("rate")
        local outPort    = self:getOutput("out")
        if not (dtPort and targetPort and outPort) then return end

        local dt     = dtPort:getValue()
        local target = targetPort:getValue()
        local rate   = ratePort:getValue()

        -- `beat_sync` : la vitesse est donnée par battement et non par seconde.
        local bsPort = self:getInput("beat_sync")
        local time = bbfx.RootTimeNode.instance()
        if bsPort and bsPort:getValue() >= 0.5 and time then
            dt = math.max(0.0, time:getBeat() - time:getPreviousBeat())
        end

        local diff = target - current
        local step = rate * dt
        if fresh then
            current, fresh = target, false
        elseif diff > 0 then
            current = math.min(current + step, target)
        else
            current = math.max(current - step, target)
        end

        outPort:setValue(current)
    end)
    node:setRestartFunction(function() fresh = true end)

    node:addInput("dt")
    node:addInput("target")
    node:addInput("rate")
    node:addInput("beat_sync")
    node:addOutput("out")

    node:getInput("rate"):setValue(rate_default)
    node:getInput("target"):setValue(current)

    local animator = bbfx.Animator.instance()
    animator:addNode(node)

    local wrapper = { _node = node }
    setmetatable(wrapper, { __index = function(t, k)
        return rawget(t, k) or RampNode[k]
    end})
    return wrapper
end

-- ============================================================
-- DelayNode — delays signal by delay_time seconds, one minute at most
-- Ports: dt(in), in(in), delay_time(in), out(out)
-- ============================================================

DelayNode = {}
local DELAY_LONGEST = 60.0      -- secondes gardées, quel que soit le nombre d'images par seconde

function DelayNode:new(params)
    params = params or {}
    local delay_default = params.delay_time or 0.0

    local times, values = {}, {}              -- ce qui a été reçu, du rang `first` au rang `last`
    local first, last, at, now = 1, 0, 0, 0.0 -- `at` : la valeur rendue, la plus récente qui soit assez ancienne

    local node = bbfx.LuaAnimationNode(params.name or UID("delay/"), function(self)
        local dtPort    = self:getInput("dt")
        local inPort    = self:getInput("in")
        local dPort     = self:getInput("delay_time")
        local outPort   = self:getOutput("out")
        if not (dtPort and inPort and dPort and outPort) then return end

        local dt         = dtPort:getValue()
        local val        = inPort:getValue()
        local delay_time = dPort:getValue()

        now = now + dt
        if last < first or dt > 0.0 then last = last + 1 end      -- en pause, la dernière valeur est remplacée
        times[last], values[last] = now, val

        -- La plus récente des valeurs trop vieilles reste : c'est elle qu'un retard d'une minute demande.
        while first < last and times[first + 1] <= now - DELAY_LONGEST do
            times[first], values[first] = nil, nil
            first = first + 1
        end

        local wanted = now - math.max(0.0, math.min(delay_time, DELAY_LONGEST))
        at = math.max(at, first - 1)
        while at < last and times[at + 1] <= wanted do at = at + 1 end
        while at >= first and times[at] > wanted do at = at - 1 end
        outPort:setValue(at >= first and values[at] or 0.0)
    end)
    node:setRestartFunction(function() times, values, first, last, at, now = {}, {}, 1, 0, 0, 0.0 end)

    node:addInput("dt")
    node:addInput("in")
    node:addInput("delay_time")
    node:addOutput("out")

    node:getInput("delay_time"):setValue(delay_default)

    local animator = bbfx.Animator.instance()
    animator:addNode(node)

    local wrapper = { _node = node }
    setmetatable(wrapper, { __index = function(t, k)
        return rawget(t, k) or DelayNode[k]
    end})
    return wrapper
end

-- ============================================================
-- EnvelopeFollowerNode — attack/release envelope
-- Ports: dt(in), in(in, trigger 0..1), attack(in, seconds),
--        release(in, seconds), out(out, 0..1)
-- ============================================================

EnvelopeFollowerNode = {}

function EnvelopeFollowerNode:new(params)
    params = params or {}
    local attack_default  = params.attack  or 0.1
    local release_default = params.release or 0.5

    local current = 0.0

    local node = bbfx.LuaAnimationNode(params.name or UID("envelope/"), function(self)
        local dtPort      = self:getInput("dt")
        local inPort      = self:getInput("in")
        local attackPort  = self:getInput("attack")
        local releasePort = self:getInput("release")
        local outPort     = self:getOutput("out")
        if not (dtPort and inPort and attackPort and releasePort and outPort) then return end

        local dt      = dtPort:getValue()
        local trigger = inPort:getValue()
        local attack  = math.max(attackPort:getValue(), 0.001)
        local release = math.max(releasePort:getValue(), 0.001)

        if trigger > current then
            -- Attack phase: rise toward trigger
            local rate = 1.0 / attack
            current = math.min(current + rate * dt, trigger)
        else
            -- Release phase: fall toward the signal, never below it
            local rate = 1.0 / release
            current = math.max(current - rate * dt, trigger, 0.0)
        end

        outPort:setValue(current)
    end)
    node:setRestartFunction(function() current = 0.0 end)

    node:addInput("dt")
    node:addInput("in")
    node:addInput("attack")
    node:addInput("release")
    node:addOutput("out")

    node:getInput("attack"):setValue(attack_default)
    node:getInput("release"):setValue(release_default)

    local animator = bbfx.Animator.instance()
    animator:addNode(node)

    local wrapper = { _node = node }
    setmetatable(wrapper, { __index = function(t, k)
        return rawget(t, k) or EnvelopeFollowerNode[k]
    end})
    return wrapper
end
