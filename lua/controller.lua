-- controller.lua — BBFx v2.3 Value Controller (AnimationNode-based)
-- Ported from 2006 production code, adapted to v2.2 AnimationNode pattern

require 'helpers'

Controller = {}

--- Inscrit le nœud et le relie à ce qu'on a donné ; une extrémité absente reste à relier à la main.
local function wire(node, inputPort, outputPort)
    local animator = bbfx.Animator.instance()
    animator:addNode(node)
    if inputPort then animator:addPort(inputPort:getNode(), inputPort:getName(), node, "in") end
    if outputPort then animator:addPort(node, "out", outputPort:getNode(), outputPort:getName()) end
    return node
end

-- Linear mapping: output = min + input * (max - min)
function Controller.linear(inputPort, outputPort, min, max)
    min = min or 0.0
    max = max or 1.0
    local node = bbfx.LuaAnimationNode(UID("ctrl_linear/"), function(self)
        local inp = self:getInput("in")
        local out = self:getOutput("out")
        if inp and out then
            local v = inp:getValue()
            out:setValue(min + v * (max - min))
        end
    end)
    node:addInput("in")
    node:addOutput("out")
    return wire(node, inputPort, outputPort)
end

-- Smooth mapping: exponential smoothing (factor: part of the way covered in a sixtieth of a second)
function Controller.smooth(inputPort, outputPort, factor)
    factor = factor or 0.1
    local currentVal = 0.0
    local node = bbfx.LuaAnimationNode(UID("ctrl_smooth/"), function(self)
        local inp = self:getInput("in")
        local out = self:getOutput("out")
        if inp and out then
            local target = inp:getValue()
            currentVal = target + (currentVal - target) * (1.0 - factor) ^ (self:getInput("dt"):getValue() * 60)
            out:setValue(currentVal)
        end
    end)
    node:addInput("dt")
    node:addInput("in")
    node:addOutput("out")
    return wire(node, inputPort, outputPort)
end

-- Slide mapping: ramp towards target at fixed speed
function Controller.slide(inputPort, outputPort, min, max, speed)
    min = min or 0.0
    max = max or 1.0
    speed = speed or 1.0
    local currentVal = min
    local node = bbfx.LuaAnimationNode(UID("ctrl_slide/"), function(self)
        local dtPort = self:getInput("dt")
        local inp = self:getInput("in")
        local out = self:getOutput("out")
        if inp and out and dtPort then
            local dt = dtPort:getValue()
            local target = inp:getValue() * (max - min) + min
            if currentVal < target then
                currentVal = math.min(currentVal + speed * dt, target)
            elseif currentVal > target then
                currentVal = math.max(currentVal - speed * dt, target)
            end
            out:setValue(currentVal)
        end
    end)
    node:addInput("dt")
    node:addInput("in")
    node:addOutput("out")
    return wire(node, inputPort, outputPort)
end
